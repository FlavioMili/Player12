// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Staff features of GameController: contract talks, approaches from and to
// other clubs, coaching leads, named duty holders and the shortlist workflow.

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "model/continental.h"
#include "model/staff_careers.h"
#include "model/world_rng.h"

namespace
{
/** Weeks of the new wage the club's cash must cover. */
constexpr std::int64_t SIGNING_WAGE_WEEKS = 12;
}  // namespace

std::vector<const StaffMember*> GameController::getApproachableStaff(
    std::optional<StaffRole> role, int min_rating, size_t limit) const
{
  std::vector<const StaffMember*> result;
  const auto club = getManagedTeam();
  if (!club || !gamedata || !game) return result;
  const TeamID club_id = club->get().getId();
  const std::int32_t today = dayOrdinal(game->getCurrentDate());
  for (const auto& [id, member] : std::as_const(*gamedata).getStaff().all())
  {
    if (member.team_id == FREE_AGENTS_TEAM_ID || member.team_id == club_id ||
        (role && member.role != *role) ||
        StaffModel::rating(member) < min_rating ||
        !StaffCareers::demandFor(*gamedata, member, club_id, today).interested)
      continue;
    result.push_back(&member);
  }
  std::ranges::sort(result,
                    [](const StaffMember* a, const StaffMember* b)
                    {
                      const auto rating_a = StaffModel::rating(*a);
                      const auto rating_b = StaffModel::rating(*b);
                      return rating_a != rating_b ? rating_a > rating_b
                                                  : a->id < b->id;
                    });
  if (result.size() > limit) result.resize(limit);
  return result;
}

StaffCareers::Demand GameController::getStaffDemand(StaffID staff_id) const
{
  const auto club = getManagedTeam();
  if (!club || !gamedata || !game) return {};
  const StaffMember* member =
      std::as_const(*gamedata).getStaff().find(staff_id);
  if (member == nullptr) return {};
  return StaffCareers::demandFor(*gamedata, *member, club->get().getId(),
                                 dayOrdinal(game->getCurrentDate()));
}

GameController::StaffTalkResult GameController::proposeStaffContract(
    StaffID staff_id, uint32_t wage, uint8_t years)
{
  using enum StaffActionResult;
  const auto team = managedClub();
  if (!team || !gamedata || !game) return {.status = NoClub};
  StaffRoster& roster = gamedata->getStaff();
  StaffMember* member = roster.find(staff_id);
  if (member == nullptr) return {.status = UnknownStaff};
  const TeamID club_id = team->get().getId();
  const bool own = member->team_id == club_id;
  if (wage == 0 || years < 1 || years > StaffCareers::MAX_CONTRACT_YEARS ||
      (own && years <= member->contract_years))
    return {.status = InvalidTerms};
  if (!own && roster.roleCount(club_id, member->role) >=
                  StaffModel::ROLE_LIMITS[static_cast<size_t>(
                      std::to_underlying(member->role))])
    return {.status = RoleFull};
  const GameDateValue today = game->getCurrentDate();
  const StaffCareers::Demand demand =
      StaffCareers::demandFor(*gamedata, *member, club_id, dayOrdinal(today));
  if (!demand.interested) return {.status = NotInterested};
  if (!demand.talking) return {.status = TalksEnded};
  if (team->get().getFinances().getBalance() <
      demand.compensation + SIGNING_WAGE_WEEKS * static_cast<int64_t>(wage))
    return {.status = CannotAfford};
  if (const std::int64_t rise =
          static_cast<std::int64_t>(wage) -
          (own ? static_cast<std::int64_t>(member->wage) : 0);
      rise > 0 && !staffBudgetAllows(rise))
    return {.status = OverStaffBudget};

  const StaffCareers::TalkReply reply = StaffCareers::propose(
      *gamedata, *member, club_id, wage, years, dayOrdinal(today));
  if (reply == StaffCareers::TalkReply::Accepted)
  {
    if (own)
    {
      member->wage = wage;
      member->contract_years = years;
      roster.invalidate();
    }
    else
    {
      StaffCareers::moveTo(*gamedata, *member, club_id, wage, years,
                           demand.compensation, today);
    }
  }
  return {.status = Ok, .reply = reply};
}

std::vector<StaffApproach> GameController::getStaffApproaches() const
{
  std::vector<StaffApproach> result;
  const auto club = getManagedTeam();
  if (!club || !gamedata) return result;
  const StaffRoster& roster = std::as_const(*gamedata).getStaff();
  for (const StaffApproach& approach : roster.getApproaches())
  {
    const StaffMember* member = roster.find(approach.staff_id);
    if (member != nullptr && member->team_id == club->get().getId())
      result.push_back(approach);
  }
  return result;
}

GameController::StaffActionResult GameController::answerStaffApproach(
    StaffID staff_id, bool keep)
{
  using enum StaffActionResult;
  const auto team = managedClub();
  if (!team || !gamedata || !game) return NoClub;
  const std::vector<StaffApproach> approaches = getStaffApproaches();
  const auto found =
      std::ranges::find(approaches, staff_id, &StaffApproach::staff_id);
  if (found == approaches.end()) return NotAvailable;
  if (!keep)
    return StaffCareers::acceptApproach(*gamedata, staff_id,
                                        game->getCurrentDate())
               ? Ok
               : NotAvailable;
  if (team->get().getFinances().getBalance() <
      SIGNING_WAGE_WEEKS * static_cast<int64_t>(found->wage))
    return CannotAfford;
  const StaffMember* member = gamedata->getStaff().find(staff_id);
  if (const std::int64_t rise = static_cast<std::int64_t>(found->wage) -
                                static_cast<std::int64_t>(member->wage);
      rise > 0 && !staffBudgetAllows(rise))
    return OverStaffBudget;
  return StaffCareers::matchApproach(*gamedata, staff_id) ? Ok : NotAvailable;
}

const StaffMember* GameController::getCoachingLead(CoachingArea area) const
{
  const auto club = getManagedTeam();
  return club && gamedata
             ? StaffCareers::leadOf(std::as_const(*gamedata).getStaff(),
                                    club->get().getId(), area)
             : nullptr;
}

bool GameController::setCoachingLead(CoachingArea area, StaffID staff_id)
{
  const auto club = managedClub();
  return club && gamedata &&
         StaffCareers::setLead(gamedata->getStaff(), club->get().getId(), area,
                               staff_id);
}

const StaffMember* GameController::getNamedDutyHolder(Duty duty) const
{
  const auto club = getManagedTeam();
  return club && gamedata
             ? StaffCareers::dutyHolder(std::as_const(*gamedata).getStaff(),
                                        club->get().getId(), duty)
             : nullptr;
}

const StaffMember* GameController::getDutyDelegate(Duty duty) const
{
  if (const StaffMember* named = getNamedDutyHolder(duty)) return named;
  return getDelegate();
}

bool GameController::setDutyHolder(Duty duty, StaffID staff_id)
{
  const auto club = managedClub();
  return club && gamedata &&
         StaffCareers::setDutyHolder(gamedata->getStaff(), club->get().getId(),
                                     duty, staff_id);
}

// ========== Shortlist workflow and competitions ==========

bool GameController::decideShortlisted(PlayerID player_id, ShortlistStage stage)
{
  return game &&
         game->getWorld().getScouting().decideShortlisted(player_id, stage);
}

GameController::ShortlistScouting GameController::scoutShortlist(uint16_t days)
{
  ShortlistScouting result;
  if (!game) return result;
  std::vector<PlayerID> targets;
  for (const ShortlistEntry& entry : getShortlist())
  {
    // "Scouting" without a trip under way means he was recalled.
    const bool open = entry.stage < ShortlistStage::Assessed ||
                      (entry.stage == ShortlistStage::Target &&
                       getScoutingKnowledge(entry.player_id) <
                           ScoutingTuning::ASSESSED_KNOWLEDGE);
    const bool watched = std::ranges::any_of(
        getScoutAssignments(),
        [&entry](const ScoutAssignment& assignment)
        {
          return !assignment.finished &&
                 assignment.kind == ScoutTargetKind::Player &&
                 assignment.target_id == entry.player_id;
        });
    if (open && !watched) targets.push_back(entry.player_id);
  }
  const std::vector<ScoutSummary> scouts = getScoutSummaries();
  for (auto scout_it = scouts.begin();
       scout_it != scouts.end() && !targets.empty(); ++scout_it)
  {
    const ScoutSummary& scout = *scout_it;
    if (scout.status == ScoutStatus::OnAssignment) continue;
    const auto best = std::ranges::max_element(
        targets, {},
        [&](PlayerID player_id)
        {
          return getScoutEffectiveness(scout.profile.id,
                                       ScoutTargetKind::Player, player_id)
              .multiplier;
        });
    if (const ScoutAssignError error = startScoutAssignment(
            scout.profile.id, ScoutTargetKind::Player, *best, days);
        error != ScoutAssignError::None)
    {
      result.error = error;
      break;
    }
    ++result.sent;
    targets.erase(best);
  }
  result.waiting = static_cast<int>(targets.size());
  return result;
}

std::vector<std::pair<LeagueID, std::string>>
GameController::getScoutableCompetitions() const
{
  std::vector<std::pair<LeagueID, std::string>> result;
  const ContinentalCompetitions* continental = getContinental();
  if (continental == nullptr) return result;
  for (const auto& season : continental->getSeasons())
  {
    if (season.entrants.empty() ||
        std::ranges::contains(result, season.competition_id,
                              &std::pair<LeagueID, std::string>::first))
      continue;
    if (const auto* rules = Continental::rules(season.competition_id))
      result.emplace_back(season.competition_id, rules->name_key);
  }
  return result;
}
