// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Board requests: rules, promises, coaching courses, computer managers and
// persistence.

#include <gtest/gtest.h>
#include <unistd.h>

#include <memory>
#include <utility>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "global/global.h"
#include "global/logger.h"
#include "global/runtime_paths.h"
#include "model/board_requests.h"
#include "model/calendar.h"
#include "model/game.h"
#include "model/team.h"

namespace
{
constexpr std::uint64_t WORLD_SEED = 20250702;

struct SlotCleanup
{
  explicit SlotCleanup(int saveSlot) : slot(saveSlot) {}
  SlotCleanup(const SlotCleanup&) = delete;
  SlotCleanup& operator=(const SlotCleanup&) = delete;
  ~SlotCleanup() { RuntimePaths::removeSave(slot); }

  int slot;
};

int uniqueSlot(int offset)
{
  return 720'000 + (getpid() % 100'000) * 10 + offset;
}

/** A career at the first club, which has plenty of cash. */
std::unique_ptr<GameController> richCareer(int slot)
{
  Logger::init();
  auto controller = std::make_unique<GameController>();
  controller->newGame(slot, WORLD_SEED);
  ManagerSetup setup;
  setup.first_name = "Ada";
  setup.last_name = "Rossetti";
  controller->createManager(setup);
  const TeamID club = controller->getLeagueById(1)->get().getTeamIDs().front();
  controller->selectManagedTeam(club);
  controller->getGameData()->getTeam(club)->get().getFinances().record(
      controller->getCurrentDate(), FinanceCategory::Investment, 2'000'000'000);
  return controller;
}

Game& gameOf(GameController& controller) { return *controller.getGame(); }

void setConfidence(Game& game, float confidence)
{
  WorldSimulation& world = game.getWorld();
  world.adjustBoardConfidence(confidence - world.getBoardState().confidence);
}

BoardAsk moneyAsk(std::int64_t amount)
{
  BoardAsk ask;
  ask.kind = BoardRequestKind::TransferBudget;
  ask.amount = amount;
  ask.cost = amount;
  return ask;
}

BoardAnswerInputs inputsWith(float trust)
{
  BoardAnswerInputs inputs;
  inputs.trust = trust;
  inputs.income = 100'000'000.0;
  inputs.affordable = 1'000'000'000;
  inputs.expected_position = 6;
  inputs.target_position = 8;
  return inputs;
}
}  // namespace

// ---------------------------------------------------------------------------
// Rules
// ---------------------------------------------------------------------------

TEST(BoardRequestRules, AnswersFollowTrustCashAndPrice)
{
  using namespace BoardRequestModel;
  const BoardAsk ask = moneyAsk(8'000'000);
  const BoardAnswer yes = answer(ask, inputsWith(80.0f));
  EXPECT_EQ(yes.verdict, BoardVerdict::Approved);
  EXPECT_EQ(yes.offered, ask.amount);

  const BoardAnswer condition = answer(ask, inputsWith(40.0f));
  EXPECT_EQ(condition.verdict, BoardVerdict::Conditional);
  EXPECT_EQ(condition.promise, BoardPromiseKind::LeaguePosition);
  EXPECT_LT(condition.promise_value, 6);
  EXPECT_GE(condition.promise_value, 1);

  BoardAnswerInputs careful = inputsWith(48.0f);
  careful.tight_owner = true;
  const BoardAnswer less = answer(ask, careful);
  EXPECT_EQ(less.verdict, BoardVerdict::CounterOffer);
  EXPECT_LT(less.offered, ask.amount);
  EXPECT_GT(less.offered, 0);

  EXPECT_EQ(answer(ask, inputsWith(10.0f)).reason, BoardReason::LowTrust);

  BoardAnswerInputs poor = inputsWith(90.0f);
  poor.affordable = 1'000'000;
  EXPECT_EQ(answer(ask, poor).reason, BoardReason::CannotAfford);
  poor.affordable = 5'000'000;
  EXPECT_EQ(answer(ask, poor).verdict, BoardVerdict::CounterOffer);
  EXPECT_EQ(answer(ask, poor).offered, 5'000'000);
}

TEST(BoardRequestRules, DearerAsksNeedMoreTrust)
{
  using BoardRequestModel::requiredTrust;
  EXPECT_LT(requiredTrust(moneyAsk(4'000'000), 1e8, 0),
            requiredTrust(moneyAsk(15'000'000), 1e8, 0));
}

TEST(BoardRequestRules, TrustPartsAndLatePromises)
{
  using namespace BoardRequestModel;
  EXPECT_LT(financeTrust(-1, 100, 200), 0.0f);
  EXPECT_GT(financeTrust(1'000'000, 100, 200), 0.0f);
  EXPECT_GT(supporterTrust(90.0f), supporterTrust(20.0f));
  EXPECT_FLOAT_EQ(promiseTrust(NEUTRAL_PROMISE_SCORE), 0.0f);
  EXPECT_LT(licenceTrust(CoachingLicence::B, CoachingLicence::Pro), 0.0f);
  EXPECT_FLOAT_EQ(licenceTrust(CoachingLicence::Pro, CoachingLicence::B), 0.0f);
  EXPECT_EQ(promiseSeason(GameDateValue(2025, 10, 1)), 2025);
  EXPECT_EQ(promiseSeason(GameDateValue(2026, 2, 1)), 2025);
  EXPECT_EQ(promiseSeason(GameDateValue(2026, 5, 1)), 2026);
}

TEST(BoardRequestRules, CoursesRewardTimeOffExperienceAndRetakes)
{
  using namespace BoardRequestModel;
  const auto level = CoachingLicence::A;
  EXPECT_LT(courseDays(level, true), courseDays(level, false));
  EXPECT_GT(passChance(level, 0, true, 0), passChance(level, 0, false, 0));
  EXPECT_GT(passChance(level, 300, false, 0), passChance(level, 0, false, 0));
  EXPECT_GT(passChance(level, 0, false, 1), passChance(level, 0, false, 0));
  EXPECT_LT(passChance(CoachingLicence::Pro, MAX_EXPERIENCE_DAYS, true, 9),
            1.0f);
  EXPECT_FLOAT_EQ(coachingMultiplier(CoachingLicence::B), 1.0f);
  EXPECT_GT(coachingMultiplier(CoachingLicence::Pro), 1.0f);
}

// ---------------------------------------------------------------------------
// Career
// ---------------------------------------------------------------------------

TEST(BoardRequestFlow, ApprovedMoneyIsGrantedOnceAndCoolsDown)
{
  const SlotCleanup slot{uniqueSlot(1)};
  auto controller = richCareer(slot.slot);
  setConfidence(gameOf(*controller), 100.0f);
  const Finances& finances = controller->getManagedTeam()->get().getFinances();
  const std::int64_t before = finances.getTransferBudget();
  const BoardRequestRecord record =
      controller->submitBoardRequest(BoardRequestKind::TransferBudget, 0);
  ASSERT_EQ(record.verdict, BoardVerdict::Approved);
  EXPECT_EQ(record.state, BoardRequestState::Granted);
  EXPECT_EQ(finances.getTransferBudget(), before + record.offered);

  const BoardRequestRecord again =
      controller->submitBoardRequest(BoardRequestKind::TransferBudget, 0);
  EXPECT_EQ(again.reason, BoardReason::Cooldown);
  EXPECT_EQ(finances.getTransferBudget(), before + record.offered);
  EXPECT_EQ(controller->getBoardDesk().history.size(), 1u);
}

TEST(BoardRequestFlow, StaffGrantRaisesTheStaffBudget)
{
  const SlotCleanup slot{uniqueSlot(2)};
  auto controller = richCareer(slot.slot);
  setConfidence(gameOf(*controller), 100.0f);
  const std::int64_t before = controller->getBoardDesk().staff_budget;
  const BoardRequestRecord record =
      controller->submitBoardRequest(BoardRequestKind::StaffBudget, 1);
  ASSERT_EQ(record.state, BoardRequestState::Granted);
  const auto desk = controller->getBoardDesk();
  EXPECT_EQ(desk.staff_budget, before + record.offered);
  EXPECT_TRUE(
      controller->staffBudgetAllows(desk.staff_budget - desk.staff_wages));
  EXPECT_FALSE(
      controller->staffBudgetAllows(desk.staff_budget - desk.staff_wages + 1));
}

TEST(BoardRequestFlow, ConditionsBecomePromisesThatMoveTrust)
{
  const SlotCleanup slot{uniqueSlot(3)};
  auto controller = richCareer(slot.slot);
  Game& game = gameOf(*controller);
  BoardRequests& desk = game.getBoardRequests();
  const TeamID club = game.getManagedTeamId();
  // Works are never bargained down: between refusal and approval lies a
  // condition. Trust rises until the board first talks.
  BoardRequestKind kind = BoardRequestKind::TrainingGround;
  for (const auto candidate :
       {BoardRequestKind::TrainingGround, BoardRequestKind::MedicalCentre,
        BoardRequestKind::StadiumExpansion})
  {
    kind = candidate;
    if (!desk.obstacle(game.boardAccess(), club, kind, 0)) break;
  }
  const BoardRequests fresh = desk;
  BoardRequestRecord record;
  for (int confidence_pct = 5; confidence_pct < 100; confidence_pct += 5)
  {
    desk = fresh;
    setConfidence(game, static_cast<float>(confidence_pct));
    record = desk.submit(game.boardAccess(), kind, 0);
    if (record.verdict != BoardVerdict::Refused) break;
  }
  ASSERT_EQ(record.verdict, BoardVerdict::Conditional);
  ASSERT_EQ(record.state, BoardRequestState::Pending);
  EXPECT_TRUE(controller->getFacilityProjects().empty());
  EXPECT_EQ(controller->submitBoardRequest(kind, 0).reason,
            BoardReason::OfferOpen);
  ASSERT_TRUE(controller->acceptBoardOffer(record.id));
  EXPECT_FALSE(controller->acceptBoardOffer(record.id));
  EXPECT_EQ(controller->getFacilityProjects().size(), 1u);
  ASSERT_EQ(desk.promisesOf(club).size(), 1u);
  const BoardPromise promise = desk.promisesOf(club).front();
  EXPECT_EQ(promise.kind, BoardPromiseKind::CashBalance);

  const auto first = [](TeamID) { return 1; };
  const auto nobody = [](TeamID) { return 0; };
  const BoardRequests untouched = desk;
  const float before = game.getWorld().getBoardState().confidence;
  // Not due yet.
  desk.onSeasonEnd(game.boardAccess(),
                   static_cast<std::uint16_t>(promise.due_year - 1), first,
                   nobody);
  EXPECT_EQ(desk.promisesOf(club).front().state, BoardPromiseState::Open);
  desk.onSeasonEnd(game.boardAccess(), promise.due_year, first, nobody);
  EXPECT_EQ(desk.promisesOf(club).front().state, BoardPromiseState::Kept);
  EXPECT_GT(game.getWorld().getBoardState().confidence, before);
  EXPECT_GT(desk.trust(game.boardAccess(), club).promises, 0.0f);

  // The same promise with the money gone.
  desk = untouched;
  setConfidence(game, before);
  Finances& finances =
      controller->getGameData()->getTeam(club)->get().getFinances();
  finances.record(controller->getCurrentDate(), FinanceCategory::Adjustment,
                  -finances.getBalance() - 1);
  desk.onSeasonEnd(game.boardAccess(), promise.due_year, first, nobody);
  EXPECT_EQ(desk.promisesOf(club).front().state, BoardPromiseState::Broken);
  EXPECT_LT(game.getWorld().getBoardState().confidence, before);
  EXPECT_LT(desk.trust(game.boardAccess(), club).promises, 0.0f);
  EXPECT_EQ(
      desk.obstacle(game.boardAccess(), club, BoardRequestKind::WageBudget, 0),
      BoardReason::BrokenPromise);
}

TEST(BoardRequestFlow, SameSituationSameAnswer)
{
  const SlotCleanup slot{uniqueSlot(4)};
  auto controller = richCareer(slot.slot);
  Game& game = gameOf(*controller);
  const BoardRequests untouched = game.getBoardRequests();
  for (const float confidence : {25.0f, 40.0f, 55.0f})
  {
    BoardRequests one = untouched;
    BoardRequests two = untouched;
    setConfidence(game, confidence);
    // Whatever the first answer moved is put back before the second.
    const std::int64_t budget =
        controller->getManagedTeam()->get().getFinances().getTransferBudget();
    const auto a =
        one.submit(game.boardAccess(), BoardRequestKind::TransferBudget, 2);
    controller->getGameData()
        ->getTeam(game.getManagedTeamId())
        ->get()
        .getFinances()
        .setTransferBudget(budget);
    setConfidence(game, confidence);
    const auto b =
        two.submit(game.boardAccess(), BoardRequestKind::TransferBudget, 2);
    EXPECT_EQ(a.verdict, b.verdict);
    EXPECT_EQ(a.reason, b.reason);
    EXPECT_EQ(a.offered, b.offered);
    EXPECT_EQ(a.promise_value, b.promise_value);
  }
}

TEST(BoardRequestFlow, LicencesAreEarnedByCoursesNotByWaiting)
{
  const SlotCleanup slot{uniqueSlot(5)};
  auto controller = richCareer(slot.slot);
  Game& game = gameOf(*controller);
  BoardRequests& desk = game.getBoardRequests();
  game.getCareer().addEarnings(1'000'000);
  const CoachingLicence held = game.getCareer().getProfile().licence;
  const LicenceCourseQuote quote = desk.courseQuote(game.boardAccess());
  EXPECT_FALSE(quote.obstacle.has_value());
  EXPECT_EQ(std::to_underlying(quote.target), std::to_underlying(held) + 1);
  ASSERT_FALSE(controller->enrolLicenceCourse().has_value());
  EXPECT_EQ(controller->enrolLicenceCourse(), BoardReason::OnCourse);

  // Sit exams by moving the desk's date; failures allow a retake.
  BoardRequests::Access access = game.boardAccess();
  int attempts = 1;
  for (; attempts < 12 && game.getCareer().getProfile().licence == held;
       ++attempts)
  {
    if (!desk.course())
    {
      EXPECT_EQ(desk.enrolPrivately(access), BoardReason::Cooldown);
      access.today =
          SeasonCalendar::addDays(access.today, BoardRequestModel::RETAKE_DAYS);
      if (desk.enrolPrivately(access)) break;
    }
    access.today = desk.course()->end - 1;
    desk.onDay(access);
    EXPECT_EQ(game.getCareer().getProfile().licence, held)
        << "no licence before the exam";
    access.today = desk.course()->end;
    desk.onDay(access);
  }
  EXPECT_GT(game.getCareer().getProfile().licence, held);
  EXPECT_EQ(game.getCareer().getProfile().licence_days, 0);
}

TEST(BoardRequestFlow, ComputerManagersAskUnderTheSameRules)
{
  const SlotCleanup slot{uniqueSlot(6)};
  auto controller = richCareer(slot.slot);
  Game& game = gameOf(*controller);
  const auto total = [&]
  {
    std::int64_t sum = 0;
    for (const auto& team : controller->getTeams())
      sum += team.get().getFinances().getTransferBudget() +
             52 * team.get().getFinances().getWageBudget();
    return sum;
  };
  const std::int64_t before = total();
  BoardRequests::Access access = game.boardAccess();
  access.today = GameDateValue(2025, 8, 1);
  game.getBoardRequests().onDay(access);
  EXPECT_GT(total(), before);
  for (const BoardPromise& promise : game.getBoardRequests().allPromises())
  {
    EXPECT_NE(promise.team_id, game.getManagedTeamId());
    EXPECT_NE(promise.manager_id, 0u);
  }
}

TEST(BoardRequestFlow, TheDeskSurvivesASaveAndALeaverTakesHisWordWithHim)
{
  const SlotCleanup slot{uniqueSlot(7)};
  auto controller = richCareer(slot.slot);
  setConfidence(gameOf(*controller), 100.0f);
  ASSERT_EQ(
      controller->submitBoardRequest(BoardRequestKind::StaffBudget, 0).state,
      BoardRequestState::Granted);
  ASSERT_FALSE(controller->enrolLicenceCourse().has_value());
  const auto before = controller->getBoardDesk();
  ASSERT_TRUE(controller->saveGame());

  GameController reloaded;
  ASSERT_TRUE(reloaded.loadGame(slot.slot));
  const auto after = reloaded.getBoardDesk();
  EXPECT_EQ(after.staff_budget, before.staff_budget);
  ASSERT_EQ(after.history.size(), 1u);
  EXPECT_EQ(after.history.front().offered, before.history.front().offered);
  EXPECT_EQ(after.licence.savings, before.licence.savings);
  ASSERT_TRUE(after.course.has_value());
  EXPECT_EQ(after.course->end, before.course->end);
  EXPECT_FLOAT_EQ(after.trust.total(), before.trust.total());
  EXPECT_EQ(
      reloaded.submitBoardRequest(BoardRequestKind::StaffBudget, 0).reason,
      BoardReason::Cooldown);

  ASSERT_TRUE(reloaded.resignFromClub());
  EXPECT_FALSE(reloaded.getBoardDesk().has_club);
  EXPECT_TRUE(reloaded.getBoardDesk().course.has_value())
      << "a private course goes on without a club";
}
