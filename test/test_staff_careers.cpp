// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include <gtest/gtest.h>
#include <sqlite3.h>
#include <unistd.h>

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "global/global.h"
#include "global/logger.h"
#include "global/runtime_paths.h"
#include "model/inbox.h"
#include "model/scouting.h"
#include "model/staff.h"
#include "model/staff_careers.h"
#include "model/world_rng.h"

namespace
{
using Result = GameController::StaffActionResult;
using StaffCareers::TalkReply;

constexpr std::uint64_t WORLD_SEED = 20250702;
constexpr LeagueID FOREIGN_LEAGUE = 3;
constexpr TeamID CLUB = 42;

int uniqueSlot(int offset)
{
  return 300'000 + (getpid() % 100'000) * 10 + offset;
}

struct SlotCleanup
{
  explicit SlotCleanup(int saveSlot) : slot(saveSlot) {}
  SlotCleanup(const SlotCleanup&) = delete;
  SlotCleanup& operator=(const SlotCleanup&) = delete;

  int slot;
  ~SlotCleanup() { RuntimePaths::removeSave(slot); }
};

/** Career at the most reputable club, which employs several scouts. */
std::unique_ptr<GameController> makeCareer(int slot)
{
  Logger::init();
  auto controller = std::make_unique<GameController>();
  controller->newGame(slot, WORLD_SEED);
  TeamID best = 0;
  int reputation = -1;
  for (const auto& team : controller->getTeams())
  {
    if (int{team.get().getReputation()} <= reputation) continue;
    reputation = team.get().getReputation();
    best = team.get().getId();
  }
  controller->selectManagedTeam(best);
  return controller;
}

StaffMember coach(StaffID id, StaffRole role, std::uint8_t level)
{
  StaffMember member;
  member.id = id;
  member.team_id = CLUB;
  member.role = role;
  member.attributes.fill(level);
  member.wage = 1000;
  member.contract_years = 2;
  return member;
}

void setAttribute(StaffMember& member, StaffAttribute attribute,
                  std::uint8_t value)
{
  member.attributes[static_cast<std::size_t>(std::to_underlying(attribute))] =
      value;
}

StaffRoster& rosterOf(const GameController& controller)
{
  return controller.getGameData()->getStaff();
}

/** Own member with room for a longer contract and, as a colleague is
 * released first, for a rise within the staff budget. */
StaffID ownMember(GameController& controller)
{
  const TeamID club = controller.getManagedTeam()->get().getId();
  StaffID lowest = 0;
  StaffID highest = 0;
  for (const StaffMember* member : controller.getStaff(club))
  {
    if (lowest == 0 || member->id < lowest) lowest = member->id;
    highest = std::max(highest, member->id);
  }
  EXPECT_EQ(controller.releaseStaff(highest), Result::Ok);
  rosterOf(controller).find(lowest)->contract_years = 1;
  return lowest;
}

using MemberState =
    std::tuple<TeamID, std::uint32_t, int, int, int, int, std::int32_t>;

std::map<StaffID, MemberState> snapshot(const StaffRoster& roster)
{
  std::map<StaffID, MemberState> result;
  for (const auto& [id, member] : roster.all())
    result.try_emplace(id, member.team_id, member.wage,
                       int{member.contract_years}, int{member.lead_areas},
                       int{member.duties}, int{member.talk_rounds},
                       member.talk_day);
  return result;
}
}  // namespace

TEST(StaffCareersTest, SpecialityIsTheBestCoachingAttribute)
{
  StaffMember member = coach(1, StaffRole::AttackingCoach, 60);
  EXPECT_EQ(StaffCareers::speciality(member), CoachingArea::Attacking)
      << "his own job wins a tie";
  setAttribute(member, StaffAttribute::SetPieces, 75);
  EXPECT_EQ(StaffCareers::speciality(member), CoachingArea::SetPieces);
  EXPECT_GT(StaffCareers::areaQuality(member, CoachingArea::SetPieces), 0.75f);
  EXPECT_FLOAT_EQ(StaffCareers::areaQuality(member, CoachingArea::Defending),
                  0.60f);
  setAttribute(member, StaffAttribute::Tactical, 95);
  EXPECT_EQ(StaffCareers::speciality(member), CoachingArea::SetPieces);
  EXPECT_FALSE(StaffCareers::speciality(coach(2, StaffRole::Physio, 80)));
}

TEST(StaffCareersTest, LeadsChangeTheEffectsAndOverloadCosts)
{
  StaffRoster roster;
  roster.add(coach(1, StaffRole::AssistantManager, 40));
  StaffMember expert = coach(2, StaffRole::AttackingCoach, 50);
  setAttribute(expert, StaffAttribute::Fitness, 90);
  roster.add(expert);
  roster.add(coach(3, StaffRole::Physio, 90));

  const StaffEffects before = roster.effects(CLUB);
  ASSERT_TRUE(StaffCareers::setLead(roster, CLUB, CoachingArea::Fitness, 2));
  const StaffEffects after = roster.effects(CLUB);
  EXPECT_GT(after.coaching_fitness, before.coaching_fitness);
  EXPECT_LT(after.injury_prevention, before.injury_prevention)
      << "a better fitness coach means fewer injuries";

  // One lead per area; only coaches of the club qualify.
  ASSERT_TRUE(StaffCareers::setLead(roster, CLUB, CoachingArea::Fitness, 1));
  EXPECT_EQ(StaffCareers::leadOf(roster, CLUB, CoachingArea::Fitness)->id, 1U);
  EXPECT_FALSE(StaffCareers::setLead(roster, CLUB, CoachingArea::Fitness, 3));
  EXPECT_FALSE(
      StaffCareers::setLead(roster, CLUB + 1, CoachingArea::Fitness, 2));
  EXPECT_EQ(StaffCareers::leadOf(roster, CLUB, CoachingArea::Fitness)->id, 1U);
  ASSERT_TRUE(StaffCareers::setLead(roster, CLUB, CoachingArea::Fitness, 0));
  EXPECT_EQ(StaffCareers::leadOf(roster, CLUB, CoachingArea::Fitness), nullptr);

  // A third area makes him worse at all of them.
  StaffCareers::setLead(roster, CLUB, CoachingArea::Fitness, 2);
  StaffCareers::setLead(roster, CLUB, CoachingArea::Attacking, 2);
  const float two = roster.effects(CLUB).coaching_fitness;
  StaffCareers::setLead(roster, CLUB, CoachingArea::SetPieces, 2);
  EXPECT_LT(roster.effects(CLUB).coaching_fitness, two);
}

TEST(StaffCareersTest, DutiesHaveOneNamedHolder)
{
  StaffRoster roster;
  roster.add(coach(1, StaffRole::AssistantManager, 40));
  StaffMember scout = coach(2, StaffRole::Scout, 40);
  setAttribute(scout, StaffAttribute::JudgingAbility, 88);
  roster.add(scout);
  constexpr Duty DUTY = Duty::ScoutingAssignments;
  EXPECT_EQ(StaffCareers::dutyHolder(roster, CLUB, DUTY), nullptr);
  ASSERT_TRUE(StaffCareers::setDutyHolder(roster, CLUB, DUTY, 1));
  ASSERT_TRUE(StaffCareers::setDutyHolder(roster, CLUB, DUTY, 2));
  const StaffMember* holder = StaffCareers::dutyHolder(roster, CLUB, DUTY);
  ASSERT_NE(holder, nullptr);
  EXPECT_EQ(holder->id, 2U);
  EXPECT_EQ(StaffCareers::dutySkill(*holder, DUTY), 88);
  EXPECT_EQ(StaffCareers::dutyHolder(roster, CLUB, Duty::Friendlies), nullptr);
  EXPECT_FALSE(StaffCareers::setDutyHolder(roster, CLUB, DUTY, 99));
}

TEST(StaffCareersTest, TalksCounterThenEndAndResumeAfterTheCooldown)
{
  const SlotCleanup slot{uniqueSlot(0)};
  auto controller = makeCareer(slot.slot);
  const TeamID club = controller->getManagedTeam()->get().getId();
  const StaffID id = ownMember(*controller);
  const StaffCareers::Demand first = controller->getStaffDemand(id);
  ASSERT_TRUE(first.talking);

  // 80% of the demand is below any floor but no insult.
  const std::uint32_t low = first.wage * 8 / 10;
  auto answer = controller->proposeStaffContract(id, low, 3);
  ASSERT_EQ(answer.status, Result::Ok);
  EXPECT_EQ(answer.reply, TalkReply::Countered);
  const StaffCareers::Demand second = controller->getStaffDemand(id);
  EXPECT_LE(second.wage, first.wage);
  EXPECT_EQ(second.rounds_left, first.rounds_left - 1);
  EXPECT_EQ(controller->proposeStaffContract(id, low, 3).reply,
            TalkReply::Countered);
  EXPECT_EQ(controller->proposeStaffContract(id, low, 3).reply,
            TalkReply::EndedTalks);
  EXPECT_EQ(controller->proposeStaffContract(id, first.wage, 3).status,
            Result::TalksEnded);

  const GameData& data = *controller->getGameData();
  const std::int32_t later = dayOrdinal(controller->getCurrentDate()) +
                             StaffCareers::TALKS_COOLDOWN_DAYS;
  EXPECT_TRUE(
      StaffCareers::demandFor(data, *data.getStaff().find(id), club, later)
          .talking);

  // An insulting offer ends the talks at once; the demand is accepted.
  rosterOf(*controller).find(id)->talk_rounds = 0;
  EXPECT_EQ(controller->proposeStaffContract(id, first.wage / 3, 3).reply,
            TalkReply::EndedTalks);
  rosterOf(*controller).find(id)->talk_rounds = 0;
  EXPECT_EQ(controller->proposeStaffContract(id, first.wage, 1).status,
            Result::InvalidTerms);
  EXPECT_EQ(controller->proposeStaffContract(id, first.wage, 3).reply,
            TalkReply::Accepted);
  EXPECT_EQ(rosterOf(*controller).find(id)->contract_years, 3);
  EXPECT_EQ(rosterOf(*controller).find(id)->wage, first.wage);
}

TEST(StaffCareersTest, HiringFromAnotherClubPaysCompensation)
{
  const SlotCleanup slot{uniqueSlot(1)};
  auto controller = makeCareer(slot.slot);
  const Team& club = controller->getManagedTeam()->get();
  // Make room, then take a modest physio of another club.
  for (const StaffMember* member : controller->getStaff(club.getId()))
  {
    if (member->role == StaffRole::Physio)
    {
      ASSERT_EQ(controller->releaseStaff(member->id), Result::Ok);
      break;
    }
  }
  const auto candidates =
      controller->getApproachableStaff(StaffRole::Physio, 0, 40);
  ASSERT_FALSE(candidates.empty());
  EXPECT_LE(candidates.size(), 40U);
  const StaffID id = candidates.back()->id;
  const TeamID seller_id = candidates.back()->team_id;
  ASSERT_NE(seller_id, club.getId());
  const Team& seller = controller->getTeamById(seller_id)->get();
  const StaffCareers::Demand demand = controller->getStaffDemand(id);
  ASSERT_GT(demand.compensation, 0);
  const std::int64_t buyer_cash = club.getFinances().getBalance();
  const std::int64_t seller_cash = seller.getFinances().getBalance();

  const auto answer =
      controller->proposeStaffContract(id, demand.wage, demand.years);
  ASSERT_EQ(answer.status, Result::Ok);
  ASSERT_EQ(answer.reply, TalkReply::Accepted);
  const StaffMember* signed_member = rosterOf(*controller).find(id);
  EXPECT_EQ(signed_member->team_id, club.getId());
  EXPECT_EQ(signed_member->wage, demand.wage);
  EXPECT_EQ(club.getFinances().getBalance(), buyer_cash - demand.compensation);
  EXPECT_EQ(seller.getFinances().getBalance(),
            seller_cash + demand.compensation);
}

TEST(StaffCareersTest, ApproachesAreMatchedAcceptedOrExpire)
{
  const SlotCleanup slot{uniqueSlot(2)};
  auto controller = makeCareer(slot.slot);
  GameData& data = *controller->getGameData();
  StaffRoster& roster = data.getStaff();
  const TeamID club = controller->getManagedTeam()->get().getId();
  const auto staff = controller->getStaff(club);
  ASSERT_GE(staff.size(), 3U);
  TeamID suitor = 0;
  for (const auto& team : controller->getTeams())
  {
    if (team.get().getId() != club) suitor = team.get().getId();
  }
  const std::int32_t today = dayOrdinal(controller->getCurrentDate());
  const auto approach = [&](StaffID id)
  {
    roster.mutableApproaches().push_back(
        StaffApproach{.staff_id = id,
                      .club_id = suitor,
                      .wage = roster.find(id)->wage + 500,
                      .years = 3,
                      .compensation = 10'000,
                      .deadline = today + StaffCareers::APPROACH_DAYS});
  };
  const StaffID kept = staff[0]->id;
  const StaffID sold = staff[1]->id;
  const StaffID ignored = staff[2]->id;

  approach(sold);
  const Team& managed = controller->getManagedTeam()->get();
  const std::int64_t cash = managed.getFinances().getBalance();
  EXPECT_EQ(controller->answerStaffApproach(sold, false), Result::Ok);
  EXPECT_EQ(roster.find(sold)->team_id, suitor);
  EXPECT_EQ(managed.getFinances().getBalance(), cash + 10'000);
  EXPECT_TRUE(controller->getStaffApproaches().empty());

  approach(kept);
  const std::uint32_t wage = roster.find(kept)->wage;
  EXPECT_EQ(controller->answerStaffApproach(kept, true), Result::Ok);
  EXPECT_EQ(roster.find(kept)->team_id, club);
  EXPECT_EQ(roster.find(kept)->wage, wage + 500);
  EXPECT_EQ(controller->answerStaffApproach(kept, true), Result::NotAvailable);

  approach(ignored);
  Inbox inbox;
  // Any day but the first, which would also run the monthly market.
  GameDateValue date = controller->getCurrentDate();
  date.day = 2;
  StaffCareers::onDayAdvanced(data, date, club, inbox);
  EXPECT_EQ(roster.find(ignored)->team_id, club) << "the deadline is ahead";
  roster.mutableApproaches().front().deadline = today;
  StaffCareers::onDayAdvanced(data, date, club, inbox);
  EXPECT_EQ(roster.find(ignored)->team_id, suitor);
  EXPECT_TRUE(roster.getApproaches().empty());
}

TEST(StaffCareersTest, AiClubsMoveStaffDeterministically)
{
  const SlotCleanup first_slot{uniqueSlot(3)};
  const SlotCleanup second_slot{uniqueSlot(4)};
  auto first = makeCareer(first_slot.slot);
  auto second = makeCareer(second_slot.slot);
  const TeamID managed = first->getManagedTeam()->get().getId();
  const auto before = snapshot(rosterOf(*first));
  Inbox inbox;
  int moves = 0;
  for (std::uint8_t month = 8; month <= 12; ++month)
  {
    const GameDateValue date(2025, month, 1);
    for (const GameController* controller : {first.get(), second.get()})
      StaffCareers::onDayAdvanced(*controller->getGameData(), date, managed,
                                  inbox);
  }
  const auto after = snapshot(rosterOf(*first));
  EXPECT_EQ(after, snapshot(rosterOf(*second)));
  for (const auto& [id, state] : before)
  {
    const TeamID from = std::get<0>(state);
    const TeamID to = std::get<0>(after.at(id));
    if (from == managed)
      EXPECT_EQ(to, managed) << "the manager decides about his own staff";
    if (from != to && from != FREE_AGENTS_TEAM_ID && to != FREE_AGENTS_TEAM_ID)
      ++moves;
  }
  EXPECT_GT(moves, 0) << "AI clubs hire staff from each other";
  EXPECT_LE(rosterOf(*first).getApproaches().size(), 1U);
}

TEST(StaffCareersTest, StateSurvivesSaveAndLoad)
{
  const SlotCleanup slot{uniqueSlot(5)};
  auto controller = makeCareer(slot.slot);
  const TeamID club = controller->getManagedTeam()->get().getId();
  StaffRoster& roster = rosterOf(*controller);
  StaffID lead = 0;
  for (const StaffMember* member : controller->getStaff(club))
  {
    if (StaffCareers::isCoach(member->role)) lead = member->id;
  }
  ASSERT_NE(lead, 0U);
  ASSERT_TRUE(controller->setCoachingLead(CoachingArea::SetPieces, lead));
  ASSERT_TRUE(controller->setDutyHolder(Duty::TrainingSchedule, lead));
  roster.find(lead)->talk_rounds = 2;
  roster.find(lead)->talk_day = 12'345;
  roster.mutableApproaches().push_back(StaffApproach{.staff_id = lead,
                                                     .club_id = 1,
                                                     .wage = 4321,
                                                     .years = 3,
                                                     .compensation = 99'000,
                                                     .deadline = 20'400});
  // A brief on a trip and a decision on a shortlisted player.
  const ScoutBrief brief{.role = PlayerRole::ST,
                         .min_age = 18,
                         .max_age = 24,
                         .max_fee = 9'000'000};
  ASSERT_EQ(controller->startScoutAssignment(controller->getScouts().front().id,
                                             ScoutTargetKind::League,
                                             FOREIGN_LEAGUE, 20, brief),
            ScoutAssignError::None);
  const TeamID foreign_club =
      controller->getLeagueById(FOREIGN_LEAGUE)->get().getTeamIDs().front();
  const PlayerID player =
      controller->getPlayersForTeam(foreign_club).front().get().getId();
  ASSERT_TRUE(controller->addToShortlist(player));
  ASSERT_TRUE(controller->decideShortlisted(player, ShortlistStage::Target));
  ASSERT_TRUE(controller->saveGame());

  GameController reloaded;
  ASSERT_TRUE(reloaded.loadGame(slot.slot));
  EXPECT_EQ(snapshot(rosterOf(reloaded)), snapshot(roster));
  ASSERT_NE(reloaded.getCoachingLead(CoachingArea::SetPieces), nullptr);
  EXPECT_EQ(reloaded.getCoachingLead(CoachingArea::SetPieces)->id, lead);
  EXPECT_EQ(reloaded.getNamedDutyHolder(Duty::TrainingSchedule)->id, lead);
  EXPECT_EQ(rosterOf(reloaded).find(lead)->attributes,
            roster.find(lead)->attributes);
  ASSERT_EQ(rosterOf(reloaded).getApproaches().size(), 1U);
  const StaffApproach& approach = rosterOf(reloaded).getApproaches().front();
  EXPECT_EQ(approach.wage, 4321U);
  EXPECT_EQ(approach.compensation, 99'000);
  EXPECT_EQ(approach.deadline, 20'400);
  EXPECT_EQ(reloaded.getScoutAssignments().back().brief, brief);
  EXPECT_EQ(reloaded.getShortlist().back().stage, ShortlistStage::Target);
}

TEST(StaffCareersTest, OlderSavesGetDefaults)
{
  const SlotCleanup slot{uniqueSlot(6)};
  ASSERT_TRUE(makeCareer(slot.slot)->saveGame());
  sqlite3* db = nullptr;
  ASSERT_EQ(sqlite3_open(RuntimePaths::savePath(slot.slot).c_str(), &db),
            SQLITE_OK);
  // Older rows also lack the last attribute (set pieces).
  EXPECT_EQ(sqlite3_exec(db,
                         "DROP TABLE StaffApproaches; "
                         "UPDATE Staff SET attributes = rtrim(rtrim("
                         "attributes, '0123456789'), ','); "
                         "ALTER TABLE Staff DROP COLUMN lead_areas; "
                         "ALTER TABLE Staff DROP COLUMN duties; "
                         "ALTER TABLE Staff DROP COLUMN talk_rounds; "
                         "ALTER TABLE Staff DROP COLUMN talk_day; "
                         "ALTER TABLE ScoutShortlist DROP COLUMN stage; "
                         "ALTER TABLE ScoutAssignments DROP COLUMN brief_role; "
                         "DELETE FROM schema_migrations WHERE number >= 17; "
                         "UPDATE save_meta SET schema_version = 16;",
                         nullptr, nullptr, nullptr),
            SQLITE_OK);
  sqlite3_close(db);
  GameController legacy;
  ASSERT_TRUE(legacy.loadGame(slot.slot));
  EXPECT_TRUE(rosterOf(legacy).getApproaches().empty());
  for (const auto& [id, member] : rosterOf(legacy).all())
  {
    EXPECT_EQ(member.lead_areas, 0);
    EXPECT_EQ(member.duties, 0);
    EXPECT_GT(member.attribute(StaffAttribute::SetPieces), 0);
  }
}

TEST(ScoutBriefTest, OnlyFittingPlayersAreReported)
{
  const SlotCleanup slot{uniqueSlot(7)};
  auto controller = makeCareer(slot.slot);
  const std::uint32_t scout = controller->getScouts().front().id;
  EXPECT_EQ(controller->startScoutAssignment(scout, ScoutTargetKind::League,
                                             FOREIGN_LEAGUE, 30,
                                             {.min_age = 30, .max_age = 20}),
            ScoutAssignError::InvalidBrief);
  ASSERT_EQ(controller->startScoutAssignment(
                scout, ScoutTargetKind::League, FOREIGN_LEAGUE, 30,
                {.role = PlayerRole::ST, .min_age = 17, .max_age = 30}),
            ScoutAssignError::None);
  for (int day = 0; day < 30; ++day) controller->advanceDay();
  int filed = 0;
  for (const ScoutReport& report : controller->getScoutReports())
  {
    if (report.scout_id != scout) continue;
    const Player& player =
        controller->getGameData()->getPlayer(report.player_id)->get();
    EXPECT_EQ(player.getRole(), PlayerRole::ST);
    EXPECT_GE(player.getAge(), 17);
    // Birthdays may pass between the report and the end of the trip.
    EXPECT_LE(player.getAge(), 31);
    ++filed;
  }
  EXPECT_GT(filed, 0);
}

TEST(ScoutBriefTest, CompetitionsNeedEntrants)
{
  const SlotCleanup slot{uniqueSlot(8)};
  auto controller = makeCareer(slot.slot);
  const std::uint32_t scout = controller->getScouts().front().id;
  EXPECT_EQ(controller->startScoutAssignment(
                scout, ScoutTargetKind::Competition, 249, 10),
            ScoutAssignError::InvalidTarget);
  const auto competitions = controller->getScoutableCompetitions();
  ASSERT_FALSE(competitions.empty());
  EXPECT_GT(controller->getScoutAssignmentCost(ScoutTargetKind::Competition,
                                               competitions.front().first, 10),
            0);
  EXPECT_EQ(
      controller->startScoutAssignment(scout, ScoutTargetKind::Competition,
                                       competitions.front().first, 10),
      ScoutAssignError::None);
}

TEST(ShortlistWorkflowTest, StagesFollowScoutingAndDecisions)
{
  const SlotCleanup slot{uniqueSlot(9)};
  auto controller = makeCareer(slot.slot);
  const auto& players = controller->getPlayersForTeam(
      controller->getLeagueById(FOREIGN_LEAGUE)->get().getTeamIDs().front());
  const PlayerID player = players.front().get().getId();
  ASSERT_TRUE(controller->addToShortlist(player));
  const auto stage = [&] { return controller->getShortlist().front().stage; };
  EXPECT_EQ(stage(), ShortlistStage::New);
  EXPECT_FALSE(controller->decideShortlisted(player, ShortlistStage::Assessed))
      << "only scouting makes a player assessed";

  const auto result = controller->scoutShortlist(30);
  EXPECT_EQ(result.sent, 1);
  EXPECT_EQ(result.waiting, 0);
  EXPECT_EQ(stage(), ShortlistStage::Scouting);
  EXPECT_EQ(controller->scoutShortlist(30).sent, 0) << "already watched";

  ASSERT_TRUE(controller->decideShortlisted(player, ShortlistStage::Passed));
  controller->advanceDay();
  EXPECT_EQ(stage(), ShortlistStage::Passed);
  ASSERT_TRUE(controller->decideShortlisted(player, ShortlistStage::New));
  EXPECT_EQ(stage(), ShortlistStage::Scouting) << "the trip still runs";
}
