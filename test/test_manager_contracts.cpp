// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Managers' contracts: package talks, bonuses, compensation, renewals,
// coaches lured away by bigger clubs and persistence.

#include <gtest/gtest.h>
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "global/global.h"
#include "global/logger.h"
#include "global/runtime_paths.h"
#include "model/game.h"
#include "model/inbox.h"
#include "model/manager_career.h"
#include "model/manager_contracts.h"
#include "model/season_history.h"

namespace
{
constexpr std::uint64_t WORLD_SEED = 20250702;
constexpr std::int64_t WAGE = 10'000;

struct SlotCleanup
{
  explicit SlotCleanup(int offset)
      : slot(1'700'000 + (getpid() % 100'000) * 10 + offset)
  {
  }
  SlotCleanup(const SlotCleanup&) = delete;
  SlotCleanup& operator=(const SlotCleanup&) = delete;
  ~SlotCleanup() { RuntimePaths::removeSave(slot); }

  int slot;
};

std::unique_ptr<GameController> makeWorld(int slot)
{
  Logger::init();
  auto controller = std::make_unique<GameController>();
  controller->newGame(slot, WORLD_SEED);
  return controller;
}

ManagerSetup setupFor(ManagerBackground background)
{
  ManagerSetup setup;
  setup.first_name = "Ada";
  setup.last_name = "Rossetti";
  setup.nationality = Language::IT;
  setup.background = background;
  return setup;
}

std::vector<TeamID> clubsByReputation(const GameController& controller)
{
  std::vector<TeamID> clubs;
  for (const auto& team : controller.getTeams())
    if (team.get().getId() != FREE_AGENTS_TEAM_ID)
      clubs.push_back(team.get().getId());
  std::ranges::sort(
      clubs,
      [&](TeamID a, TeamID b)
      {
        const auto ra = controller.getTeamById(a)->get().getReputation();
        const auto rb = controller.getTeamById(b)->get().getReputation();
        return ra != rb ? ra < rb : a < b;
      });
  return clubs;
}

ManagerContract contractUntil(const GameDateValue& expires)
{
  ManagerContract contract;
  contract.weekly_wage = WAGE;
  contract.start = GameDateValue(2025, 7, 1);
  contract.expires = expires;
  contract.release_compensation =
      ManagerContractModel::standardRelease(WAGE, 3);
  contract.terms = ManagerContractModel::standardTerms(WAGE);
  ManagerContractModel::setObjective(contract.terms, 3, 20, 2025);
  return contract;
}

ContractTalk talkAt(std::int64_t wage)
{
  ContractTalk talk;
  talk.weekly_wage = wage;
  talk.max_wage = wage * 5 / 4;
  talk.objective_bonus =
      ManagerContractModel::standardTerms(wage).objective_bonus;
  talk.release_compensation = ManagerContractModel::standardRelease(wage, 2);
  return talk;
}

ContractDemand demandFor(const ContractTalk& talk, std::int64_t wage)
{
  ContractDemand demand;
  demand.weekly_wage = wage;
  demand.years = talk.years;
  demand.objective_bonus = talk.objective_bonus;
  demand.release_compensation =
      ManagerContractModel::standardRelease(wage, talk.years);
  return demand;
}

bool inboxHas(const Inbox& inbox, const std::string& title_key)
{
  return std::ranges::any_of(inbox.getMessages(),
                             [&](const InboxMessage& message)
                             { return message.title_key == title_key; });
}

std::int64_t staffLedger(const GameController& controller, TeamID club,
                         const GameDateValue& date)
{
  std::int64_t total = 0;
  for (const FinanceTransaction& entry :
       controller.getTeamById(club)->get().getFinances().getLedger())
    if (entry.category == FinanceCategory::Staff && entry.date == date)
      total += entry.amount;
  return total;
}
}  // namespace

// ---- Rules -----------------------------------------------------------------

TEST(ManagerContractModelTest, SeveranceFollowsTheWeeksLeftUpToTheCap)
{
  const ManagerContract contract = contractUntil(GameDateValue(2027, 6, 30));
  using namespace ManagerContractModel;
  EXPECT_EQ(severance(contract, GameDateValue(2025, 9, 1)), WAGE * 52);
  const GameDateValue spring(2027, 4, 1);
  EXPECT_EQ(severanceWeeks(contract, spring), 12);
  EXPECT_EQ(severance(contract, spring), WAGE * 12);
  EXPECT_EQ(severance(contract, GameDateValue(2027, 7, 1)), 0);
}

TEST(ManagerContractModelTest, ResigningCostsAShareOfTheContract)
{
  const ManagerContract contract = contractUntil(GameDateValue(2027, 6, 30));
  using ManagerContractModel::resignationCompensation;
  EXPECT_EQ(resignationCompensation(contract, GameDateValue(2025, 9, 1)),
            WAGE * 13)
      << "capped at thirteen weeks";
  EXPECT_EQ(resignationCompensation(contract, GameDateValue(2027, 4, 1)),
            WAGE * 12 / 4);
  EXPECT_EQ(resignationCompensation(contract, GameDateValue(2027, 6, 1)), 0)
      << "the last weeks are free";
}

TEST(ManagerContractModelTest, ObjectiveBonusNeedsTheRightSeasonAndFinish)
{
  ManagerContract contract = contractUntil(GameDateValue(2027, 6, 30));
  using namespace ManagerContractModel;
  EXPECT_EQ(contract.terms.objective, BoardObjective::TopFour);
  EXPECT_TRUE(objectiveMet(contract.terms, 4, 2025));
  EXPECT_FALSE(objectiveMet(contract.terms, 5, 2025));
  EXPECT_FALSE(objectiveMet(contract.terms, 1, 2026));
  EXPECT_FALSE(objectiveMet(contract.terms, 0, 2025));
  EXPECT_EQ(objectivePayout(contract, 2025), contract.terms.objective_bonus);
  contract.start = GameDateValue(2026, 2, 1);
  EXPECT_EQ(objectivePayout(contract, 2025),
            contract.terms.objective_bonus / 2);
}

TEST(ManagerContractModelTest, TheBoardWeighsTheWholePackage)
{
  using ManagerContractModel::answerDemand;
  ContractTalk talk = talkAt(WAGE);
  EXPECT_EQ(answerDemand(talk, demandFor(talk, talk.max_wage)),
            OfferReply::Accepted);

  // The same wage with a much bigger bonus is over the ceiling...
  talk = talkAt(WAGE);
  ContractDemand demand = demandFor(talk, talk.max_wage);
  demand.objective_bonus += WAGE * 52;
  EXPECT_EQ(answerDemand(talk, demand), OfferReply::Improved);
  EXPECT_LE(talk.weekly_wage, WAGE * 5 / 4);
  // ...as it is with half the release clause.
  talk = talkAt(WAGE);
  demand = demandFor(talk, talk.max_wage);
  demand.release_compensation /= 2;
  EXPECT_NE(answerDemand(talk, demand), OfferReply::Accepted);
  // A smaller wage makes room for the clause.
  talk = talkAt(WAGE);
  demand = demandFor(talk, WAGE);
  demand.release_compensation /= 2;
  EXPECT_EQ(answerDemand(talk, demand), OfferReply::Accepted);
  EXPECT_EQ(talk.release_compensation, demand.release_compensation);
}

TEST(ManagerContractModelTest, OutrageousDemandsEndTheTalks)
{
  ContractTalk talk = talkAt(WAGE);
  const ContractDemand demand = demandFor(talk, WAGE * 10);
  EXPECT_EQ(ManagerContractModel::answerDemand(talk, demand),
            OfferReply::Improved);
  EXPECT_LE(talk.weekly_wage, talk.max_wage);
  EXPECT_EQ(ManagerContractModel::answerDemand(talk, demand),
            OfferReply::Withdrawn);
}

// ---- Career ----------------------------------------------------------------

TEST(ManagerContractFlow, BonusesRenewalsAndResignation)
{
  const SlotCleanup slot{0};
  auto controller = makeWorld(slot.slot);
  ManagerCareer career(controller->getGameData());
  const GameDateValue start(2025, 7, 1);
  career.createProfile(setupFor(ManagerBackground::ProfessionalPlayer), start);
  const std::vector<TeamID> clubs = clubsByReputation(*controller);
  const TeamID club = clubs[clubs.size() / 2];
  const TeamID rival = clubs.front();
  career.startJob(club, contractUntil(GameDateValue(2026, 6, 30)), start);
  Inbox inbox;

  // A win pays on the day and is remembered against that club.
  const GameDateValue match_day(2025, 9, 14);
  const std::int64_t ledger = staffLedger(*controller, club, match_day);
  career.onMatchPlayed({club, rival, 2, 0, true, 1.5f, 1.0f, club, match_day});
  career.onMatchPlayed({rival, club, 1, 1, false, 1.5f, 1.0f, club, match_day});
  EXPECT_EQ(career.getProfile().career_earnings, WAGE / 10);
  EXPECT_EQ(staffLedger(*controller, club, match_day), ledger - WAGE / 10);
  ASSERT_EQ(career.getOpponents().size(), 1u);
  const ManagerOpponentRecord& record = career.getOpponents().front();
  EXPECT_EQ(record.team_id, rival);
  EXPECT_EQ(record.played, 2);
  EXPECT_EQ(record.won, 1);
  EXPECT_EQ(record.drawn, 1);
  EXPECT_EQ(record.goals_for, 3);
  EXPECT_EQ(record.goals_against, 1);

  // Requests: too early, not trusted, then a proposal.
  EXPECT_EQ(career.requestRenewal(GameDateValue(2025, 8, 1), 90.0f),
            RenewalAnswer::SignedRecently);
  const GameDateValue december(2025, 12, 10);
  EXPECT_EQ(career.requestRenewal(december, 30.0f),
            RenewalAnswer::NotConvinced);
  ASSERT_EQ(career.requestRenewal(december, 80.0f), RenewalAnswer::Opened);
  EXPECT_EQ(career.requestRenewal(december, 80.0f), RenewalAnswer::AlreadyOpen);
  EXPECT_GE(career.getRenewal().talk.weekly_wage, WAGE);
  EXPECT_TRUE(career.declineRenewal(december));
  EXPECT_EQ(career.requestRenewal(december, 80.0f), RenewalAnswer::Cooldown);

  const GameDateValue march(2026, 3, 10);
  ASSERT_EQ(career.requestRenewal(march, 80.0f), RenewalAnswer::Opened);
  const std::int64_t wage = career.getRenewal().talk.weekly_wage;
  ASSERT_TRUE(career.acceptRenewal(march, inbox));
  EXPECT_FALSE(career.getRenewal().active);
  const ManagerContract& signed_contract = career.getProfile().contract;
  EXPECT_EQ(signed_contract.weekly_wage, wage);
  EXPECT_TRUE(GameDateValue(2026, 6, 30) < signed_contract.expires);
  EXPECT_EQ(signed_contract.terms.objective, BoardObjective::TopFour);

  // Season end: fourth place meets the objective.
  const std::int64_t earned = career.getProfile().career_earnings;
  const std::int64_t due = signed_contract.terms.objective_bonus;
  EXPECT_FALSE(career.onSeasonEnd(
      GameDateValue(2026, 7, 1), club, 3, 80.0f, [](TeamID) { return 4; }, {},
      inbox));
  EXPECT_EQ(career.getProfile().career_earnings - earned, due);
  EXPECT_TRUE(inboxHas(inbox, "INBOX_CONTRACT_BONUS_TITLE"));

  // Walking out costs money, but never more than he has.
  const GameDateValue leaving(2026, 9, 1);
  const std::int64_t cost = career.resignationCost(leaving);
  EXPECT_GT(cost, 0);
  const std::int64_t before = career.getProfile().career_earnings;
  EXPECT_LE(cost, before);
  EXPECT_EQ(career.leaveJob(DepartureReason::Resigned, leaving, inbox), -cost);
  EXPECT_EQ(career.getProfile().career_earnings, before - cost);
  EXPECT_EQ(career.requestRenewal(leaving, 80.0f), RenewalAnswer::NoJob);
}

TEST(ManagerContractFlow, TheBoardProposesInTheFinalSeasonAndRefusalCounts)
{
  const SlotCleanup slot{1};
  auto controller = makeWorld(slot.slot);
  ManagerCareer career(controller->getGameData());
  const GameDateValue start(2025, 7, 1);
  career.createProfile(setupFor(ManagerBackground::ProfessionalPlayer), start);
  const std::vector<TeamID> clubs = clubsByReputation(*controller);
  const TeamID club = clubs[clubs.size() / 2];
  career.startJob(club, contractUntil(GameDateValue(2026, 6, 30)), start);
  Inbox inbox;
  const auto position = [](TeamID) { return 0; };
  career.onDayAdvanced(GameDateValue(2025, 11, 1), club, 80.0f, 3, position,
                       inbox);
  EXPECT_FALSE(career.getRenewal().active) << "too early in the season";
  career.onDayAdvanced(GameDateValue(2026, 1, 1), club, 80.0f, 3, position,
                       inbox);
  ASSERT_TRUE(career.getRenewal().active);
  EXPECT_FALSE(career.getRenewal().requested);
  EXPECT_TRUE(inboxHas(inbox, "INBOX_RENEWAL_OFFER_TITLE"));
  ASSERT_TRUE(career.declineRenewal(GameDateValue(2026, 1, 2)));
  EXPECT_TRUE(career.onSeasonEnd(
      GameDateValue(2026, 7, 1), club, 3, 80.0f, [](TeamID) { return 3; }, {},
      inbox))
      << "a manager who refused to renew leaves when the contract ends";
}

TEST(ManagerContractFlow, ComputerManagersSignContractsAndMoveClubs)
{
  const SlotCleanup slot{2};
  auto controller = makeWorld(slot.slot);
  ManagerCareer career(controller->getGameData());
  GameDateValue date(2025, 9, 1);
  career.ensureClubManagers(date, FREE_AGENTS_TEAM_ID);
  for (const AiManager& manager : career.getAiManagers())
  {
    if (manager.team_id == FREE_AGENTS_TEAM_ID) continue;
    ASSERT_GT(manager.contract.weekly_wage, 0) << manager.name();
    ASSERT_GT(manager.contract.terms.objective_position, 0);
    ASSERT_TRUE(date < manager.contract.expires);
  }

  // Sacking pays what the contract says.
  const std::vector<TeamID> clubs = clubsByReputation(*controller);
  Inbox inbox;
  const TeamID sacking = clubs.back();
  const std::int64_t due = ManagerContractModel::severance(
      career.clubManager(sacking)->contract, date);
  const std::int64_t ledger = staffLedger(*controller, sacking, date);
  ASSERT_TRUE(career.dismissClubManager(sacking, date, inbox));
  EXPECT_EQ(staffLedger(*controller, sacking, date), ledger - due);

  // Vacancies at the big clubs: some of them go for another club's coach.
  int moves = 0;
  for (int week = 0; week < 60; ++week)
  {
    std::vector<std::pair<std::uint32_t, TeamID>> before;
    for (const AiManager& manager : career.getAiManagers())
      before.emplace_back(manager.id, manager.team_id);
    for (std::size_t i = 0; i < 15; ++i)
      career.dismissClubManager(clubs[clubs.size() - 1 - i], date, inbox);
    for (int day = 0; day < 7; ++day)
    {
      date.nextDay();
      career.onDayAdvanced(
          date, FREE_AGENTS_TEAM_ID, 50.0f, 0, [](TeamID) { return 0; }, inbox);
    }
    for (const auto& [id, club] : before)
    {
      const auto now =
          std::ranges::find(career.getAiManagers(), id, &AiManager::id);
      if (now != career.getAiManagers().end() && club != FREE_AGENTS_TEAM_ID &&
          now->team_id != FREE_AGENTS_TEAM_ID && now->team_id != club &&
          !career.clubManager(club))
        ++moves;
    }
    if (moves != 0) break;
  }
  EXPECT_GT(moves, 0) << "bigger clubs lure coaches away";
}

TEST(ManagerContractFlow, ContractsAndRecordsSurviveSaveAndLoad)
{
  const SlotCleanup slot{3};
  auto controller = makeWorld(slot.slot);
  controller->createManager(setupFor(ManagerBackground::ProfessionalPlayer));
  const std::vector<TeamID> clubs = clubsByReputation(*controller);
  const TeamID club = clubs[clubs.size() / 2];
  controller->selectManagedTeam(club);
  ManagerCareer& career = controller->getGame()->getCareer();
  const GameDateValue today = controller->getCurrentDate();
  career.onMatchPlayed(
      {club, clubs.front(), 3, 1, true, 1.5f, 1.0f, club, today});
  ASSERT_EQ(career.requestRenewal(today + 100, 90.0f), RenewalAnswer::Opened);
  ASSERT_TRUE(controller->saveGame());

  GameController reloaded;
  ASSERT_TRUE(reloaded.loadGame(slot.slot));
  const ManagerCareer& after = reloaded.getGame()->getCareer();
  const ManagerContractTerms& saved = career.getProfile().contract.terms;
  const ManagerContractTerms& loaded = after.getProfile().contract.terms;
  EXPECT_EQ(loaded.objective, saved.objective);
  EXPECT_EQ(loaded.objective_position, saved.objective_position);
  EXPECT_EQ(loaded.objective_bonus, saved.objective_bonus);
  EXPECT_EQ(loaded.win_bonus, saved.win_bonus);
  EXPECT_EQ(loaded.severance_weeks, saved.severance_weeks);
  ASSERT_NE(reloaded.getContractRenewal(), nullptr);
  EXPECT_EQ(after.getRenewal().talk.weekly_wage,
            career.getRenewal().talk.weekly_wage);
  EXPECT_EQ(after.getRenewal().expires, career.getRenewal().expires);
  ASSERT_EQ(after.getOpponents().size(), 1u);
  EXPECT_EQ(after.getOpponents().front().goals_for, 3);
  ASSERT_EQ(after.getAiManagers().size(), career.getAiManagers().size());
  for (std::size_t i = 0; i < career.getAiManagers().size(); ++i)
  {
    const AiManager& expected = career.getAiManagers()[i];
    const AiManager& actual = after.getAiManagers()[i];
    ASSERT_EQ(actual.contract.weekly_wage, expected.contract.weekly_wage);
    if (expected.team_id == FREE_AGENTS_TEAM_ID) continue;
    ASSERT_EQ(actual.contract.expires, expected.contract.expires);
    ASSERT_EQ(actual.contract.terms.objective_bonus,
              expected.contract.terms.objective_bonus);
  }

  // Every club of the league has a manager to show, the human included.
  const auto managers = reloaded.getLeagueManagers(
      reloaded.getTeamById(club)->get().getLeagueId());
  EXPECT_EQ(
      std::ranges::count_if(managers, &GameController::ClubManagerView::human),
      1);
}
