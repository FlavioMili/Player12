// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include <gtest/gtest.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "global/logger.h"
#include "global/runtime_paths.h"
#include "model/match.h"
#include "model/match_engine.h"
#include "model/player.h"
#include "model/player_habits.h"
#include "model/staff.h"
#include "model/tactics.h"
#include "model/team.h"
#include "model/world_rng.h"

namespace
{
constexpr std::uint64_t WORLD_SEED = 20250702;
constexpr std::int32_t DAY = 20'000;

struct SlotCleanup
{
  explicit SlotCleanup(int saveSlot) : slot(saveSlot) {}
  SlotCleanup(const SlotCleanup&) = delete;
  SlotCleanup& operator=(const SlotCleanup&) = delete;

  int slot;
  ~SlotCleanup() { RuntimePaths::removeSave(slot); }
};

int uniqueSlot() { return 5'000'000 + getpid() % 100'000 * 10; }

Player makePlayer(PlayerID id, PlayerRole role, int age = 25,
                  TeamID team_id = 1)
{
  return Player(id, team_id, "First", std::to_string(id), role, Language::EN,
                100'000, 0, static_cast<std::uint8_t>(age), 3, 180, Foot::Right,
                {{"Pace", 70.0f},
                 {"Shooting", 70.0f},
                 {"Passing", 70.0f},
                 {"Dribbling", 70.0f},
                 {"Defending", 70.0f},
                 {"Physicality", 70.0f},
                 {"Stamina", 70.0f},
                 {"Vision", 70.0f},
                 {"Goalkeeping", 70.0f}});
}

void setProfessionalism(Player& player, std::uint8_t value)
{
  PlayerTraits traits = player.getTraits();
  traits.professionalism = value;
  player.setTraits(traits);
}

constexpr std::uint8_t id(PlayerRole role) { return std::to_underlying(role); }
constexpr std::uint8_t id(PlayerHabit habit)
{
  return std::to_underlying(habit);
}

StatsConfig matchConfig()
{
  StatsConfig config;
  config.possible_stats = {"Pace",      "Shooting",  "Passing",
                           "Dribbling", "Defending", "Physicality",
                           "Stamina",   "Vision",    "Goalkeeping"};
  config.role_focus["Goalkeeper"] = {.stats = {"Goalkeeping"},
                                     .weights = {1.0}};
  config.role_focus["Defender"] = {.stats = {"Defending"}, .weights = {1.0}};
  config.role_focus["Midfielder"] = {.stats = {"Passing"}, .weights = {1.0}};
  config.role_focus["Striker"] = {.stats = {"Shooting"}, .weights = {1.0}};
  return config;
}

/** A 4-4-2 of equal players, all with @p habits. */
Team makeTeam(TeamID team_id, HabitSet habits,
              std::vector<std::unique_ptr<Player>>& pool)
{
  using enum PlayerRole;
  static constexpr std::array ROLES = {GK, LB, CB, CB, RB, CM,
                                       CM, LM, RM, ST, ST};
  static constexpr std::array<Vector2F, 11> POSITIONS = {{{0.04f, 0.50f},
                                                          {0.18f, 0.12f},
                                                          {0.18f, 0.38f},
                                                          {0.18f, 0.62f},
                                                          {0.18f, 0.88f},
                                                          {0.43f, 0.35f},
                                                          {0.43f, 0.65f},
                                                          {0.43f, 0.12f},
                                                          {0.43f, 0.88f},
                                                          {0.78f, 0.38f},
                                                          {0.78f, 0.62f}}};
  Team team(team_id, 1, "Team", 50'000'000, {}, Strategy{}, Lineup{});
  for (std::size_t index = 0; index < ROLES.size(); ++index)
  {
    auto player = std::make_unique<Player>(
        makePlayer(static_cast<PlayerID>(team_id * 100U + index), ROLES[index],
                   25, team_id));
    player->mutableSkillset().habits = habits;
    if (ROLES[index] == GK)
      team.getLineup().setGoalkeeper(player.get());
    else
      team.getLineup().addOutfieldPlayer(player.get(), POSITIONS[index]);
    pool.push_back(std::move(player));
  }
  return team;
}
}  // namespace

TEST(PlayerHabits, OppositesNeverCoexist)
{
  HabitSet set;
  EXPECT_TRUE(set.add(PlayerHabit::ShootsFromDistance));
  EXPECT_FALSE(set.add(PlayerHabit::AvoidsLongShots));
  EXPECT_TRUE(set.add(PlayerHabit::DivesIntoTackles));
  EXPECT_EQ(set.count(), 2);
  // Unknown bits and contradictions of a damaged save are dropped.
  const HabitSet repaired = HabitSet::fromMask(0xFFFFFFFFU);
  EXPECT_EQ(repaired.count(), static_cast<int>(PLAYER_HABIT_COUNT / 2));
  set.remove(PlayerHabit::ShootsFromDistance);
  EXPECT_TRUE(set.add(PlayerHabit::AvoidsLongShots));
}

TEST(PlayerHabits, GenerationIsDeterministicAndRare)
{
  int with_habits = 0;
  constexpr int PLAYERS = 2'000;
  for (int index = 1; index <= PLAYERS; ++index)
  {
    const auto role = static_cast<PlayerRole>(1 + index % 11);
    Player first = makePlayer(static_cast<PlayerID>(index), role);
    Player second = makePlayer(static_cast<PlayerID>(index), role);
    HabitModel::draw(first, WORLD_SEED);
    HabitModel::draw(second, WORLD_SEED);
    const PlayerSkillset& skills = first.getSkillset();
    ASSERT_EQ(skills.habits, second.getSkillset().habits);
    ASSERT_EQ(skills.versatility, second.getSkillset().versatility);
    ASSERT_TRUE(skills.drawn);
    ASSERT_LE(skills.habits.count(), 3);
    if (skills.habits.has(PlayerHabit::CutsInside) ||
        skills.habits.has(PlayerHabit::HugsTheLine))
    {
      ASSERT_TRUE(HabitModel::suits(role, PlayerHabit::CutsInside));
    }
    if (!skills.habits.empty()) ++with_habits;
  }
  EXPECT_GT(with_habits, PLAYERS / 5);
  EXPECT_LT(with_habits, PLAYERS * 4 / 5);

  Player keeper = makePlayer(1, PlayerRole::GK);
  HabitModel::draw(keeper, WORLD_SEED);
  EXPECT_TRUE(keeper.getSkillset().habits.empty());
}

TEST(PlayerHabits, LearningAPositionTakesMonthsAndDependsOnThePlayer)
{
  using enum SkillTrainingKind;
  constexpr float AVERAGE_COACH = 0.5f;
  const auto weekly = [](const Player& player, PlayerRole role, float coaching)
  {
    return HabitModel::weeklyProgress(player, LearnPosition, id(role),
                                      coaching);
  };
  Player player = makePlayer(1, PlayerRole::RB);
  const float base = weekly(player, PlayerRole::RM, AVERAGE_COACH);
  // Months, even in the best case.
  EXPECT_GT(1.0f / base, 12.0f);
  EXPECT_LT(1.0f / base, 52.0f);
  EXPECT_LT(weekly(player, PlayerRole::ST, AVERAGE_COACH), base);
  EXPECT_GT(weekly(player, PlayerRole::RM, 1.0f), base);
  EXPECT_GT(
      weekly(makePlayer(2, PlayerRole::RB, 18), PlayerRole::RM, AVERAGE_COACH),
      base);
  player.mutableSkillset().versatility = 95;
  EXPECT_GT(weekly(player, PlayerRole::RM, AVERAGE_COACH), base);
  player.mutableSkillset().versatility = 50;
  setProfessionalism(player, 95);
  EXPECT_GT(weekly(player, PlayerRole::RM, AVERAGE_COACH), base);

  Player ideal = makePlayer(3, PlayerRole::RB, 18);
  ideal.mutableSkillset().versatility = 100;
  setProfessionalism(ideal, 100);
  EXPECT_GT(1.0f / weekly(ideal, PlayerRole::RM, 1.0f), 4.0f);
}

TEST(PlayerHabits, ChecksExplainWhatCannotBeTaught)
{
  using enum SkillTrainingKind;
  using Error = SkillTrainingError;
  Player player = makePlayer(1, PlayerRole::CB);
  const auto check = [&player](SkillTrainingKind kind, std::uint8_t target)
  { return HabitModel::check(player, kind, target, DAY); };
  EXPECT_EQ(check(LearnPosition, id(PlayerRole::CB)), Error::AlreadyKnows);
  EXPECT_EQ(check(LearnPosition, id(PlayerRole::GK)), Error::GoalkeeperBarrier);
  EXPECT_EQ(check(LearnPosition, id(PlayerRole::UNKNOWN)),
            Error::InvalidTarget);
  EXPECT_EQ(check(LearnPosition, id(PlayerRole::CDM)), Error::None);
  EXPECT_EQ(check(LearnHabit, id(PlayerHabit::CutsInside)),
            Error::WrongPosition);
  EXPECT_EQ(check(UnlearnHabit, id(PlayerHabit::StaysOnFeet)),
            Error::DoesNotHave);

  PlayerSkillset& skills = player.mutableSkillset();
  skills.habits.add(PlayerHabit::StaysOnFeet);
  EXPECT_EQ(check(LearnHabit, id(PlayerHabit::DivesIntoTackles)),
            Error::OppositeHabit);
  EXPECT_EQ(check(LearnHabit, id(PlayerHabit::StaysOnFeet)),
            Error::AlreadyKnows);
  EXPECT_EQ(check(UnlearnHabit, id(PlayerHabit::StaysOnFeet)), Error::None);
  skills.cooldown_until = DAY + 1;
  EXPECT_EQ(check(UnlearnHabit, id(PlayerHabit::StaysOnFeet)),
            Error::CoolingDown);
  skills.cooldown_until = 0;
  skills.habits.add(PlayerHabit::StaysBack);
  skills.habits.add(PlayerHabit::RarelyDribbles);
  skills.habits.add(PlayerHabit::PlaysSafePasses);
  EXPECT_EQ(check(LearnHabit, id(PlayerHabit::AvoidsLongShots)),
            Error::TooManyHabits);
}

TEST(PlayerHabits, RefusalAndSuccessFollowPersonality)
{
  Player model = makePlayer(1, PlayerRole::CM);
  setProfessionalism(model, 90);
  Player difficult = makePlayer(2, PlayerRole::CM, 32);
  setProfessionalism(difficult, 10);
  difficult.mutableDynamics().morale = 20.0f;
  EXPECT_LT(HabitModel::refusalChance(model),
            HabitModel::refusalChance(difficult));
  EXPECT_LE(HabitModel::refusalChance(difficult), 0.6f);
  EXPECT_GT(
      HabitModel::successChance(model, SkillTrainingKind::LearnHabit, 0.8f),
      HabitModel::successChance(difficult, SkillTrainingKind::LearnHabit,
                                0.2f));
  EXPECT_LT(
      HabitModel::successChance(model, SkillTrainingKind::LearnHabit, 1.0f),
      1.0f);
}

TEST(PlayerHabits, ScoutsReportHabitsAsTheyLearnMore)
{
  HabitSet habits;
  habits.add(PlayerHabit::GetsForward);
  habits.add(PlayerHabit::StaysOnFeet);
  EXPECT_TRUE(HabitModel::reportedHabits(habits, 10).empty());
  EXPECT_EQ(
      HabitModel::reportedHabits(habits, HabitModel::SOME_HABITS_KNOWLEDGE)
          .count(),
      1);
  EXPECT_EQ(
      HabitModel::reportedHabits(habits, HabitModel::ALL_HABITS_KNOWLEDGE),
      habits);
}

TEST(PlayerHabits, TaughtPositionRaisesTheSlotRating)
{
  using enum PlayerRole;
  const StatsConfig config = matchConfig();
  Player player = makePlayer(1, CM);
  const float before = MatchdaySquad::slotScore(player, RB, config);
  auto& familiarity = player.mutableSkillset().familiarity;
  familiarity[id(RB)] = 50.0f;
  const float halfway = MatchdaySquad::slotScore(player, RB, config);
  familiarity[id(RB)] = PlayerSkillset::FULL_FAMILIARITY;
  EXPECT_GT(halfway, before);
  EXPECT_FLOAT_EQ(MatchdaySquad::slotScore(player, RB, config),
                  MatchdaySquad::slotScore(player, CM, config));
  EXPECT_TRUE(player.getSkillset().knows(RB));
}

TEST(PlayerHabits, TaughtPositionIsPlayedInTheMatch)
{
  using enum PlayerRole;
  const StatsConfig config = matchConfig();
  std::vector<std::unique_ptr<Player>> pool;
  const Team away = makeTeam(2, HabitSet{}, pool);
  const Player keeper = makePlayer(501, GK);
  constexpr Vector2F RIGHT_BACK{.x = 0.18f, .y = 0.88f};
  // The role a midfielder at right-back plays like.
  const auto role_with = [&](float familiarity)
  {
    Player convert = makePlayer(500, CM);
    convert.mutableSkillset().familiarity[id(RB)] = familiarity;
    Lineup lineup;
    lineup.setGoalkeeper(&keeper);
    lineup.addOutfieldPlayer(&convert, RIGHT_BACK);
    const MatchEngine engine(lineup, away.getLineup(), Strategy{}, Strategy{},
                             config, 7);
    const auto found =
        std::ranges::find(engine.getPlayers(), &convert, &MatchPlayer::player);
    if (found == engine.getPlayers().end()) return UNKNOWN;
    // His rating is judged by the same role.
    EXPECT_EQ(engine.findPlayerStats(500)->role, found->role);
    return found->role;
  };
  EXPECT_EQ(role_with(0.0f), CM);
  // Still learning: he keeps playing like a midfielder.
  EXPECT_EQ(role_with(99.0f), CM);
  EXPECT_EQ(role_with(PlayerSkillset::FULL_FAMILIARITY), RB);

  // Elsewhere he is the midfielder he always was.
  Player player = makePlayer(1, CM);
  player.mutableSkillset().familiarity[id(RB)] =
      PlayerSkillset::FULL_FAMILIARITY;
  EXPECT_EQ(HabitModel::playedRole(player, RB), RB);
  EXPECT_EQ(HabitModel::playedRole(player, LB), CM);
}

TEST(PlayerHabits, EffectsAreBoundedAndNoneWithoutHabits)
{
  constexpr HabitEffects::Situation LONG_RANGE{.metres_to_goal = 25.0f,
                                               .natural_wide_forward = true};
  RoleProfile profile;
  HabitEffects::apply(profile, HabitSet{}, LONG_RANGE);
  EXPECT_EQ(profile.shotBias, 0.0f);
  EXPECT_EQ(profile.runBias, 0.0f);
  EXPECT_EQ(profile.cutInside, 0.0f);
  EXPECT_EQ(HabitEffects::carryBias(HabitSet{}), 0.0f);
  EXPECT_EQ(HabitEffects::engage(HabitSet{}), 0.0f);
  EXPECT_EQ(HabitEffects::goInBar(HabitSet{}), 0.0f);

  HabitSet shooter;
  shooter.add(PlayerHabit::ShootsFromDistance);
  HabitEffects::apply(profile, shooter, LONG_RANGE);
  EXPECT_FLOAT_EQ(profile.shotBias, HabitEffects::SHOT_BIAS);
  // Close to goal it is just a chance like any other.
  RoleProfile close_range;
  HabitEffects::apply(close_range, shooter, {.metres_to_goal = 10.0f});
  EXPECT_EQ(close_range.shotBias, 0.0f);

  // A full-back ordered never to overlap still does not.
  HabitSet forward;
  forward.add(PlayerHabit::GetsForward);
  RoleProfile ordered;
  ordered.overlapBias = -1.0f;
  HabitEffects::apply(ordered, forward, LONG_RANGE);
  EXPECT_EQ(ordered.overlapBias, -1.0f);
  // And staying back is a habit, not that order.
  HabitSet back;
  back.add(PlayerHabit::StaysBack);
  RoleProfile free;
  free.overlapBias = -0.8f;
  HabitEffects::apply(free, back, LONG_RANGE);
  EXPECT_GT(free.overlapBias, -1.0f);
}

TEST(PlayerHabits, MatchCarriesHabitsAndStaysDeterministic)
{
  const StatsConfig config = matchConfig();
  HabitSet habits;
  habits.add(PlayerHabit::RunsWithBall);
  habits.add(PlayerHabit::GetsForward);
  std::vector<std::unique_ptr<Player>> pool;
  const Team home = makeTeam(1, habits, pool);
  const Team away = makeTeam(2, HabitSet{}, pool);
  const auto play = [&]
  {
    MatchEngine engine(home.getLineup(), away.getLineup(), home.getStrategy(),
                       away.getStrategy(), config, 111'777);
    for (const MatchPlayer& player : engine.getPlayers())
    {
      EXPECT_EQ(player.habits, player.isHomeTeam ? habits : HabitSet{});
    }
    constexpr int STEPS = 600;
    for (int step = 0; step < STEPS; ++step) engine.update(0.1f);
    std::vector<std::pair<float, float>> positions;
    for (const MatchPlayer& player : engine.getPlayers())
      positions.emplace_back(player.position.x, player.position.y);
    return positions;
  };
  EXPECT_EQ(play(), play());
}

TEST(PlayerHabits, CareerTeachesSavesAndRestores)
{
  Logger::init();
  const SlotCleanup slot{uniqueSlot()};
  GameController controller;
  controller.newGame(slot.slot, WORLD_SEED);
  controller.selectManagedTeam(controller.getTeams().front().get().getId());
  const TeamID managed = controller.getManagedTeam()->get().getId();
  auto& data = *controller.getGameData();

  PlayerID learner = 0;
  PlayerID pupil = 0;
  for (const auto& player : controller.getPlayersForTeam(managed))
  {
    ASSERT_TRUE(player.get().getSkillset().drawn);
    if (player.get().getRole() != PlayerRole::CM &&
        player.get().getRole() != PlayerRole::CB)
      continue;
    if (learner == 0)
      learner = player.get().getId();
    else if (pupil == 0)
      pupil = player.get().getId();
  }
  ASSERT_NE(learner, 0u);
  ASSERT_NE(pupil, 0u);
  const TeamID other = controller.getTeams()[1].get().getId();
  const PlayerID outsider =
      controller.getPlayersForTeam(other).front().get().getId();
  EXPECT_EQ(
      controller.startSkillTraining(outsider, SkillTrainingKind::LearnPosition,
                                    id(PlayerRole::CDM)),
      SkillTrainingError::NotYourPlayer);

  // Both are easy to work with; the start day decides about the rest.
  const auto begin =
      [&](PlayerID player_id, SkillTrainingKind kind, std::uint8_t target)
  {
    Player& player = data.getPlayers().at(player_id);
    setProfessionalism(player, 90);
    player.mutableDynamics().injury_days = 0;
    player.mutableSkillset().habits = {};
    for (std::int32_t day = DAY; day < DAY + 20; ++day)
    {
      player.mutableSkillset().cooldown_until = 0;
      if (SkillTrainingSystem::start(data, player, kind, target, day) ==
          SkillTrainingError::None)
        return true;
    }
    return false;
  };
  ASSERT_TRUE(
      begin(learner, SkillTrainingKind::LearnPosition, id(PlayerRole::CDM)));
  ASSERT_TRUE(begin(pupil, SkillTrainingKind::LearnHabit,
                    id(PlayerHabit::TriesKillerBalls)));
  EXPECT_EQ(controller.startSkillTraining(
                pupil, SkillTrainingKind::LearnPosition, id(PlayerRole::CDM)),
            SkillTrainingError::AlreadyTraining);

  SkillTrainingSystem::onWeek(data, DAY + 27, managed);
  const PlayerSkillset saved = data.getPlayers().at(learner).getSkillset();
  EXPECT_GT(saved.training.progress, 0.0f);
  EXPECT_LT(saved.training.progress, 0.5f);
  const HabitSet outsider_habits =
      data.getPlayers().at(outsider).getSkillset().habits;

  ASSERT_TRUE(controller.saveGame());
  {
    GameController reloaded;
    ASSERT_TRUE(reloaded.loadGame(slot.slot));
    const PlayerSkillset& restored =
        reloaded.getGameData()->getPlayers().at(learner).getSkillset();
    EXPECT_EQ(restored.training.kind, SkillTrainingKind::LearnPosition);
    EXPECT_EQ(restored.training.target, id(PlayerRole::CDM));
    EXPECT_FLOAT_EQ(restored.training.progress, saved.training.progress);
    EXPECT_EQ(restored.versatility, saved.versatility);
    EXPECT_EQ(restored.familiarity, saved.familiarity);
    EXPECT_EQ(
        reloaded.getGameData()->getPlayers().at(outsider).getSkillset().habits,
        outsider_habits);
  }

  // The position is learnt in the end; the habit sticks or does not.
  bool learnt = false;
  bool finished = false;
  for (int week = 5; week < 120; ++week)
  {
    for (const SkillTrainingEvent& event :
         SkillTrainingSystem::onWeek(data, DAY + week * 7, managed))
    {
      if (event.player_id == learner) learnt = event.success;
      if (event.player_id != pupil) continue;
      finished = true;
      EXPECT_EQ(event.success,
                data.getPlayers().at(pupil).getSkillset().habits.has(
                    PlayerHabit::TriesKillerBalls));
    }
    if (learnt && finished) break;
  }
  EXPECT_TRUE(learnt);
  EXPECT_TRUE(finished);
  EXPECT_TRUE(
      data.getPlayers().at(learner).getSkillset().knows(PlayerRole::CDM));
  EXPECT_FALSE(controller.stopSkillTraining(learner));
}
