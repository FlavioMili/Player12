// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "model/staff_careers.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <utility>

#include "database/gamedata.h"
#include "global/global.h"
#include "model/finances.h"
#include "model/inbox.h"
#include "model/team.h"
#include "model/world_rng.h"

namespace
{
using Attr = StaffAttribute;

constexpr std::uint64_t PATIENCE_KEY_B = 4;
constexpr std::uint64_t MOVES_KEY_B = 5;
constexpr std::uint64_t TERMS_KEY_B = 6;

/** Wage raise that makes an employed member listen. [P] */
constexpr double MOVE_RAISE = 1.15;
/** Extra wage per reputation point a club is below his current one. [P] */
constexpr double STEP_DOWN_RAISE = 0.015;
/** Reputation points below his current club he never accepts. [P] */
constexpr int MAX_STEP_DOWN = 25;
/** Wage a member adds per season away from the length he wants. [P] */
constexpr double YEARS_MISMATCH = 0.03;
/** Offers under this share of the demand end the talks at once. [P] */
constexpr double INSULT_SHARE = 0.6;
constexpr int SHORT_CONTRACT_AGE = 58;

// Monthly business of AI clubs. [P]
constexpr double REPLACE_CHANCE = 0.05;
constexpr int REPLACE_MARGIN = 10;
constexpr double POACH_CHANCE = 0.08;
constexpr int POACH_REPUTATION_GAP = 5;
constexpr int POACH_RATING_MARGIN = 4;
constexpr float LEVEL_CEILING = 12.0f;
/** The cash must cover this many times the cost of a move. */
constexpr std::int64_t CASH_COVER = 4;
constexpr std::int64_t SIGNING_WEEKS = 12;

std::size_t index(StaffRole role)
{
  return static_cast<std::size_t>(std::to_underlying(role));
}

std::uint32_t roundWage(double wage)
{
  return static_cast<std::uint32_t>(std::lround(std::max(250.0, wage) / 50.0) *
                                    50);
}

float unit(std::uint8_t value) { return static_cast<float>(value) / 100.0f; }

int reputationOf(const GameData& gamedata, TeamID club_id)
{
  const auto team = gamedata.getTeam(club_id);
  return team && club_id != FREE_AGENTS_TEAM_ID
             ? static_cast<int>(team->get().getReputation())
             : 0;
}

double personality(const GameData& gamedata, StaffID id, std::uint64_t key)
{
  return WorldRng::hashUniform(gamedata.getWorldSeed(), RngDomain::Staff, id,
                               key);
}

std::uint8_t preferredYears(const GameData& gamedata, const StaffMember& member)
{
  const double roll = personality(gamedata, member.id, TERMS_KEY_B);
  if (member.age >= SHORT_CONTRACT_AGE)
    return static_cast<std::uint8_t>(roll < 0.5 ? 1 : 2);
  return static_cast<std::uint8_t>(2 + std::min(2, static_cast<int>(roll * 3)));
}

/** First wage he asks of a club. */
double openingWage(const GameData& gamedata, const StaffMember& member,
                   TeamID club_id)
{
  if (member.team_id == club_id) return StaffModel::renewalWage(member);
  if (member.team_id == FREE_AGENTS_TEAM_ID)
    return StaffModel::marketWage(member);
  const int step_down = std::max(0, reputationOf(gamedata, member.team_id) -
                                        reputationOf(gamedata, club_id));
  return std::max(static_cast<double>(member.wage) * MOVE_RAISE,
                  static_cast<double>(StaffModel::marketWage(member))) *
         (1.0 + STEP_DOWN_RAISE * step_down);
}

/** Share of his opening wage he settles for (0.86-0.96). */
double floorShare(const GameData& gamedata, const StaffMember& member)
{
  return 0.86 + 0.10 * personality(gamedata, member.id, PATIENCE_KEY_B);
}

/** Talks from before the cooldown are forgotten. */
int roundsUsed(const StaffMember& member, std::int32_t today)
{
  return member.talk_day == 0 ||
                 today - member.talk_day >= StaffCareers::TALKS_COOLDOWN_DAYS
             ? 0
             : member.talk_rounds;
}

using RoleCounts = std::array<int, STAFF_ROLE_COUNT>;

std::vector<StaffID> sortedIds(const StaffRoster& roster)
{
  std::vector<StaffID> ids;
  ids.reserve(roster.all().size());
  for (const auto& [id, member] : roster.all()) ids.push_back(id);
  std::ranges::sort(ids);
  return ids;
}

/** One month of staff business at the AI clubs. */
class MonthlyMarket
{
 public:
  MonthlyMarket(GameData& data, const GameDateValue& today, TeamID managed_team,
                Inbox& news)
      : gamedata(data),
        roster(data.getStaff()),
        date(today),
        ordinal(dayOrdinal(today)),
        managed(managed_team),
        inbox(news),
        ids(sortedIds(roster))
  {
    for (const StaffID id : ids)
    {
      const StaffMember& member = *roster.find(id);
      if (member.team_id != FREE_AGENTS_TEAM_ID)
        ++counts[member.team_id][index(member.role)];
    }
  }

  void run()
  {
    std::vector<TeamID> clubs;
    for (const auto& [team_id, team] : gamedata.getTeams())
    {
      if (team_id != FREE_AGENTS_TEAM_ID && team_id != managed)
        clubs.push_back(team_id);
    }
    std::ranges::sort(clubs);
    for (const TeamID club_id : clubs)
    {
      WorldRng rng = WorldRng::stream(
          gamedata.getWorldSeed(), RngDomain::Staff,
          mixHash(static_cast<std::uint64_t>(ordinal), club_id), MOVES_KEY_B);
      fillVacancies(club_id, rng);
      if (rng.chance(REPLACE_CHANCE)) replaceWeakest(club_id, rng);
      if (rng.chance(POACH_CHANCE)) poach(club_id, rng);
    }
  }

 private:
  float ceiling(TeamID club_id) const
  {
    return StaffModel::typicalLevel(
               static_cast<std::uint8_t>(reputationOf(gamedata, club_id))) +
           LEVEL_CEILING;
  }

  bool affordable(TeamID club_id, std::int64_t cost, std::uint32_t wage) const
  {
    const auto team = gamedata.getTeam(club_id);
    return team && team->get().getFinances().getBalance() >=
                       CASH_COVER * cost +
                           SIGNING_WEEKS * static_cast<std::int64_t>(wage);
  }

  /** Best member on the market a club would hire for a role. */
  StaffMember* bestAvailable(TeamID club_id, StaffRole role)
  {
    StaffMember* best = nullptr;
    const float limit = ceiling(club_id);
    for (const StaffID id : ids)
    {
      StaffMember* member = roster.find(id);
      if (member == nullptr || member->team_id != FREE_AGENTS_TEAM_ID ||
          member->role != role)
        continue;
      const int rating = StaffModel::rating(*member);
      if (static_cast<float>(rating) > limit ||
          !affordable(club_id, 0, StaffModel::marketWage(*member)))
        continue;
      if (best == nullptr || rating > StaffModel::rating(*best)) best = member;
    }
    return best;
  }

  StaffMember* weakest(TeamID club_id, StaffRole role)
  {
    StaffMember* result = nullptr;
    for (const StaffID id : ids)
    {
      StaffMember* member = roster.find(id);
      if (member == nullptr || member->team_id != club_id ||
          member->role != role)
        continue;
      if (result == nullptr ||
          StaffModel::rating(*member) < StaffModel::rating(*result))
        result = member;
    }
    return result;
  }

  void sign(StaffMember& member, TeamID club_id, std::uint32_t wage,
            std::int64_t compensation, WorldRng& rng)
  {
    if (member.team_id != FREE_AGENTS_TEAM_ID)
      --counts[member.team_id][index(member.role)];
    ++counts[club_id][index(member.role)];
    StaffCareers::moveTo(gamedata, member, club_id, wage,
                         static_cast<std::uint8_t>(rng.uniformInt(2, 4)),
                         compensation, date);
  }

  void letGo(StaffMember& member)
  {
    --counts[member.team_id][index(member.role)];
    StaffCareers::dismiss(gamedata, member, date);
  }

  void fillVacancies(TeamID club_id, WorldRng& rng)
  {
    const auto target = StaffModel::roleCounts(
        static_cast<std::uint8_t>(reputationOf(gamedata, club_id)));
    for (std::size_t role = 0; role < STAFF_ROLE_COUNT; ++role)
    {
      while (counts[club_id][role] < static_cast<int>(target[role]))
      {
        StaffMember* pick =
            bestAvailable(club_id, static_cast<StaffRole>(role));
        if (pick == nullptr) break;
        sign(*pick, club_id, StaffModel::marketWage(*pick), 0, rng);
      }
    }
  }

  void replaceWeakest(TeamID club_id, WorldRng& rng)
  {
    const auto role = static_cast<StaffRole>(
        rng.uniformInt(0, static_cast<int>(STAFF_ROLE_COUNT) - 1));
    StaffMember* old = weakest(club_id, role);
    StaffMember* candidate = bestAvailable(club_id, role);
    if (old == nullptr || candidate == nullptr ||
        StaffModel::rating(*candidate) <
            StaffModel::rating(*old) + REPLACE_MARGIN ||
        !affordable(club_id, StaffModel::severance(*old),
                    StaffModel::marketWage(*candidate)))
      return;
    letGo(*old);
    sign(*candidate, club_id, StaffModel::marketWage(*candidate), 0, rng);
  }

  void poach(TeamID club_id, WorldRng& rng)
  {
    const auto role = static_cast<StaffRole>(
        rng.uniformInt(0, static_cast<int>(STAFF_ROLE_COUNT) - 1));
    const int reputation = reputationOf(gamedata, club_id);
    const auto target = static_cast<int>(StaffModel::roleCounts(
        static_cast<std::uint8_t>(reputation))[index(role)]);
    if (target == 0) return;
    StaffMember* old = weakest(club_id, role);
    const int needed =
        old == nullptr ? 1 : StaffModel::rating(*old) + POACH_RATING_MARGIN;
    const float limit = ceiling(club_id);
    StaffMember* best = nullptr;
    for (const StaffID id : ids)
    {
      StaffMember* member = roster.find(id);
      if (member == nullptr || member->role != role ||
          member->team_id == FREE_AGENTS_TEAM_ID || member->team_id == club_id)
        continue;
      const int rating = StaffModel::rating(*member);
      if (rating < needed || static_cast<float>(rating) > limit ||
          reputationOf(gamedata, member->team_id) + POACH_REPUTATION_GAP >
              reputation)
        continue;
      if (best == nullptr || rating > StaffModel::rating(*best)) best = member;
    }
    if (best == nullptr) return;
    const std::uint32_t wage = roundWage(openingWage(gamedata, *best, club_id));
    const std::int64_t compensation = StaffModel::severance(*best);
    const bool replaces = counts[club_id][index(role)] >= target;
    const std::int64_t cost =
        compensation +
        (replaces && old != nullptr ? StaffModel::severance(*old) : 0);
    if (!affordable(club_id, cost, wage)) return;
    if (best->team_id == managed)
    {
      approach(*best, club_id, wage, compensation);
      return;
    }
    if (replaces && old != nullptr) letGo(*old);
    sign(*best, club_id, wage, compensation, rng);
  }

  void approach(const StaffMember& member, TeamID club_id, std::uint32_t wage,
                std::int64_t compensation)
  {
    // One approach at a time: the manager is never raided in one month.
    if (!roster.getApproaches().empty()) return;
    roster.mutableApproaches().push_back(
        StaffApproach{.staff_id = member.id,
                      .club_id = club_id,
                      .wage = wage,
                      .years = 3,
                      .compensation = compensation,
                      .deadline = ordinal + StaffCareers::APPROACH_DAYS});
    InboxMessage message;
    message.date = date;
    message.category = InboxCategory::Contract;
    message.title_key = "INBOX_STAFF_APPROACH_TITLE";
    message.body_key = "INBOX_STAFF_APPROACH_BODY";
    message.args = {member.name(),
                    gamedata.getTeam(club_id)->get().getName(),
                    std::string("@") + StaffModel::roleKey(member.role),
                    formatMoney(wage),
                    formatMoney(compensation),
                    std::to_string(StaffCareers::APPROACH_DAYS)};
    message.team_id = club_id;
    inbox.add(std::move(message));
  }

  GameData& gamedata;
  StaffRoster& roster;
  GameDateValue date;
  std::int32_t ordinal;
  TeamID managed;
  Inbox& inbox;
  std::vector<StaffID> ids;
  std::map<TeamID, RoleCounts> counts;
};

/** Settles overdue approaches and drops those that lost their subject. */
void settleApproaches(GameData& gamedata, const GameDateValue& date,
                      TeamID managed_team_id, Inbox& inbox)
{
  StaffRoster& roster = gamedata.getStaff();
  if (roster.getApproaches().empty()) return;
  const std::int32_t today = dayOrdinal(date);
  std::erase_if(roster.mutableApproaches(),
                [&](const StaffApproach& approach)
                {
                  const StaffMember* member =
                      std::as_const(roster).find(approach.staff_id);
                  return member == nullptr ||
                         member->team_id != managed_team_id ||
                         !gamedata.getTeam(approach.club_id);
                });
  std::vector<StaffApproach> overdue;
  std::ranges::copy_if(roster.getApproaches(), std::back_inserter(overdue),
                       [today](const StaffApproach& approach)
                       { return today >= approach.deadline; });
  for (const StaffApproach& approach : overdue)
  {
    const std::string name =
        std::as_const(roster).find(approach.staff_id)->name();
    if (!StaffCareers::acceptApproach(gamedata, approach.staff_id, date))
      continue;
    InboxMessage message;
    message.date = date;
    message.category = InboxCategory::Contract;
    message.title_key = "INBOX_STAFF_POACHED_TITLE";
    message.body_key = "INBOX_STAFF_POACHED_BODY";
    message.args = {name, gamedata.getTeam(approach.club_id)->get().getName(),
                    formatMoney(approach.compensation)};
    message.team_id = approach.club_id;
    inbox.add(std::move(message));
  }
}
}  // namespace

namespace StaffCareers
{
// ---------------------------------------------------------------------------
// Specialities and responsibilities
// ---------------------------------------------------------------------------

StaffAttribute attributeOf(CoachingArea area)
{
  using enum CoachingArea;
  switch (area)
  {
    case Fitness:
      return Attr::Fitness;
    case Attacking:
      return Attr::Attacking;
    case Defending:
      return Attr::Defending;
    case Goalkeeping:
      return Attr::Goalkeeping;
    case SetPieces:
      return Attr::SetPieces;
    case Youth:
      return Attr::YouthDevelopment;
    case Tactics:
    case COUNT:
      break;
  }
  return Attr::Tactical;
}

StaffRole naturalRole(CoachingArea area)
{
  using enum CoachingArea;
  switch (area)
  {
    case Fitness:
      return StaffRole::FitnessCoach;
    case Attacking:
      return StaffRole::AttackingCoach;
    case Defending:
      return StaffRole::DefendingCoach;
    case Goalkeeping:
      return StaffRole::GoalkeepingCoach;
    case Youth:
      return StaffRole::YouthCoach;
    case Tactics:
    case SetPieces:
    case COUNT:
      break;
  }
  return StaffRole::AssistantManager;
}

bool isCoach(StaffRole role)
{
  using enum StaffRole;
  switch (role)
  {
    case AssistantManager:
    case AttackingCoach:
    case DefendingCoach:
    case FitnessCoach:
    case GoalkeepingCoach:
    case YouthCoach:
    case HeadOfYouth:
      return true;
    case Physio:
    case SportsScientist:
    case Scout:
    case COUNT:
      break;
  }
  return false;
}

bool canLead(const StaffMember& member, CoachingArea area)
{
  return area < CoachingArea::COUNT && isCoach(member.role);
}

std::optional<CoachingArea> speciality(const StaffMember& member)
{
  if (!isCoach(member.role)) return std::nullopt;
  std::optional<CoachingArea> best;
  int best_value = -1;
  for (std::size_t i = 0; i < COACHING_AREA_COUNT; ++i)
  {
    const auto area = static_cast<CoachingArea>(i);
    if (area == CoachingArea::Tactics) continue;
    const int value = member.attribute(attributeOf(area));
    // On a tie his own job wins.
    if (value > best_value ||
        (value == best_value && naturalRole(area) == member.role))
    {
      best = area;
      best_value = value;
    }
  }
  return best;
}

float areaQuality(const StaffMember& member, CoachingArea area)
{
  const float quality = unit(member.attribute(attributeOf(area)));
  return speciality(member) == area ? std::min(1.0f, quality * SPECIALITY_BONUS)
                                    : quality;
}

float leadQuality(const StaffMember& member, CoachingArea area)
{
  int led = 0;
  for (std::size_t i = 0; i < COACHING_AREA_COUNT; ++i)
    led += member.leads(static_cast<CoachingArea>(i)) ? 1 : 0;
  const auto extra = static_cast<float>(std::max(0, led - COMFORTABLE_AREAS));
  return std::max(0.0f, areaQuality(member, area) - OVERLOAD_PENALTY * extra);
}

bool setLead(StaffRoster& roster, TeamID club_id, CoachingArea area,
             StaffID staff_id)
{
  if (area >= CoachingArea::COUNT || club_id == FREE_AGENTS_TEAM_ID)
    return false;
  if (staff_id != 0)
  {
    const StaffMember* member = std::as_const(roster).find(staff_id);
    if (member == nullptr || member->team_id != club_id ||
        !canLead(*member, area))
      return false;
  }
  const auto bit = 1U << std::to_underlying(area);
  for (const StaffMember* member : roster.clubStaff(club_id))
  {
    const unsigned others = member->lead_areas & ~bit;
    roster.find(member->id)->lead_areas = static_cast<std::uint8_t>(
        member->id == staff_id ? others | bit : others);
  }
  roster.invalidate();
  return true;
}

const StaffMember* leadOf(const StaffRoster& roster, TeamID club_id,
                          CoachingArea area)
{
  const StaffMember* lead = nullptr;
  for (const StaffMember* member : roster.clubStaff(club_id))
  {
    if (member->leads(area) && canLead(*member, area) &&
        (lead == nullptr || member->id < lead->id))
      lead = member;
  }
  return lead;
}

std::uint8_t dutySkill(const StaffMember& member, Duty duty)
{
  switch (duty)
  {
    case Duty::TrainingSchedule:
      return member.attribute(Attr::Fitness);
    case Duty::ContractRenewals:
    case Duty::ScoutingAssignments:
      return member.attribute(Attr::JudgingAbility);
    case Duty::YouthContracts:
      return member.attribute(Attr::JudgingPotential);
    case Duty::LineupFixes:
    case Duty::Substitutions:
    case Duty::Friendlies:
    case Duty::COUNT:
      break;
  }
  return member.attribute(Attr::Tactical);
}

bool setDutyHolder(StaffRoster& roster, TeamID club_id, Duty duty,
                   StaffID staff_id)
{
  if (duty >= Duty::COUNT || club_id == FREE_AGENTS_TEAM_ID) return false;
  if (staff_id != 0)
  {
    const StaffMember* member = std::as_const(roster).find(staff_id);
    if (member == nullptr || member->team_id != club_id) return false;
  }
  const auto bit = 1U << std::to_underlying(duty);
  for (const StaffMember* member : roster.clubStaff(club_id))
  {
    const unsigned others = member->duties & ~bit;
    roster.find(member->id)->duties = static_cast<std::uint16_t>(
        member->id == staff_id ? others | bit : others);
  }
  return true;
}

const StaffMember* dutyHolder(const StaffRoster& roster, TeamID club_id,
                              Duty duty)
{
  if (duty >= Duty::COUNT) return nullptr;
  const auto bit = 1U << std::to_underlying(duty);
  for (const StaffMember* member : roster.clubStaff(club_id))
  {
    if ((member->duties & bit) != 0U) return member;
  }
  return nullptr;
}

const char* areaKey(CoachingArea area)
{
  using enum CoachingArea;
  switch (area)
  {
    case Fitness:
      return "STAFF_AREA_FITNESS";
    case Attacking:
      return "STAFF_AREA_ATTACKING";
    case Defending:
      return "STAFF_AREA_DEFENDING";
    case Goalkeeping:
      return "STAFF_AREA_GOALKEEPING";
    case SetPieces:
      return "STAFF_AREA_SET_PIECES";
    case Youth:
      return "STAFF_AREA_YOUTH";
    case Tactics:
    case COUNT:
      break;
  }
  return "STAFF_AREA_TACTICS";
}

// ---------------------------------------------------------------------------
// Contract talks
// ---------------------------------------------------------------------------

Demand demandFor(const GameData& gamedata, const StaffMember& member,
                 TeamID club_id, std::int32_t today)
{
  Demand demand;
  const bool employed_elsewhere =
      member.team_id != FREE_AGENTS_TEAM_ID && member.team_id != club_id;
  if (employed_elsewhere)
  {
    demand.interested = reputationOf(gamedata, member.team_id) -
                            reputationOf(gamedata, club_id) <=
                        MAX_STEP_DOWN;
    demand.compensation = StaffModel::severance(member);
  }
  const int used = std::min(MAX_TALK_ROUNDS, roundsUsed(member, today));
  demand.rounds_left = MAX_TALK_ROUNDS - used;
  demand.talking = demand.rounds_left > 0;
  // Each round brings him closer to what he would settle for.
  const double opening = openingWage(gamedata, member, club_id);
  const double progress =
      static_cast<double>(used) / static_cast<double>(MAX_TALK_ROUNDS);
  demand.wage = roundWage(
      opening * (1.0 - (1.0 - floorShare(gamedata, member)) * progress));
  demand.years = preferredYears(gamedata, member);
  return demand;
}

TalkReply propose(const GameData& gamedata, StaffMember& member, TeamID club_id,
                  std::uint32_t wage, std::uint8_t years, std::int32_t today)
{
  const Demand demand = demandFor(gamedata, member, club_id, today);
  if (!demand.interested || !demand.talking) return TalkReply::EndedTalks;
  // For his own club only the added seasons count.
  const int offered = member.team_id == club_id
                          ? std::max(1, years - member.contract_years)
                          : int{years};
  const double mismatch =
      YEARS_MISMATCH * std::abs(offered - static_cast<int>(demand.years));
  const double floor = openingWage(gamedata, member, club_id) *
                       floorShare(gamedata, member) * (1.0 + mismatch);
  // The wage he names himself is always enough.
  if (wage >= demand.wage || static_cast<double>(wage) >= floor)
  {
    member.talk_rounds = 0;
    member.talk_day = 0;
    return TalkReply::Accepted;
  }
  const int used = MAX_TALK_ROUNDS - demand.rounds_left;
  const bool insulted = static_cast<double>(wage) <
                        INSULT_SHARE * static_cast<double>(demand.wage);
  member.talk_rounds =
      static_cast<std::uint8_t>(insulted ? MAX_TALK_ROUNDS : used + 1);
  member.talk_day = today;
  return member.talk_rounds >= MAX_TALK_ROUNDS ? TalkReply::EndedTalks
                                               : TalkReply::Countered;
}

// ---------------------------------------------------------------------------
// Moves between clubs
// ---------------------------------------------------------------------------

void moveTo(GameData& gamedata, StaffMember& member, TeamID club_id,
            std::uint32_t wage, std::uint8_t years, std::int64_t compensation,
            const GameDateValue& date)
{
  if (compensation > 0)
  {
    if (const auto buyer = gamedata.getTeam(club_id))
      buyer->get().getFinances().record(date, FinanceCategory::Staff,
                                        -compensation);
    if (const auto seller = gamedata.getTeam(member.team_id);
        seller && member.team_id != FREE_AGENTS_TEAM_ID)
      seller->get().getFinances().record(date, FinanceCategory::Staff,
                                         compensation);
  }
  StaffRoster& roster = gamedata.getStaff();
  std::erase_if(roster.mutableApproaches(),
                [&member](const StaffApproach& approach)
                { return approach.staff_id == member.id; });
  member.resetPost();
  member.team_id = club_id;
  member.wage = wage;
  member.contract_years = years;
  roster.invalidate();
}

void dismiss(GameData& gamedata, StaffMember& member, const GameDateValue& date)
{
  if (const auto club = gamedata.getTeam(member.team_id);
      club && member.team_id != FREE_AGENTS_TEAM_ID)
    club->get().getFinances().record(date, FinanceCategory::Staff,
                                     -StaffModel::severance(member));
  moveTo(gamedata, member, FREE_AGENTS_TEAM_ID, StaffModel::marketWage(member),
         0, 0, date);
}

bool matchApproach(GameData& gamedata, StaffID staff_id)
{
  StaffRoster& roster = gamedata.getStaff();
  std::vector<StaffApproach>& approaches = roster.mutableApproaches();
  const auto found =
      std::ranges::find(approaches, staff_id, &StaffApproach::staff_id);
  StaffMember* member = roster.find(staff_id);
  if (found == approaches.end() || member == nullptr) return false;
  member->wage = std::max(member->wage, found->wage);
  member->contract_years = std::max(member->contract_years, found->years);
  approaches.erase(found);
  roster.invalidate();
  return true;
}

bool acceptApproach(GameData& gamedata, StaffID staff_id,
                    const GameDateValue& date)
{
  StaffRoster& roster = gamedata.getStaff();
  const auto& approaches = roster.getApproaches();
  const auto found =
      std::ranges::find(approaches, staff_id, &StaffApproach::staff_id);
  StaffMember* member = roster.find(staff_id);
  if (found == approaches.end() || member == nullptr) return false;
  const StaffApproach approach = *found;  // moveTo() drops the entry.
  moveTo(gamedata, *member, approach.club_id, approach.wage, approach.years,
         approach.compensation, date);
  return true;
}

void onDayAdvanced(GameData& gamedata, const GameDateValue& date,
                   TeamID managed_team_id, Inbox& inbox)
{
  settleApproaches(gamedata, date, managed_team_id, inbox);
  if (date.day == 1)
    MonthlyMarket(gamedata, date, managed_team_id, inbox).run();
}
}  // namespace StaffCareers
