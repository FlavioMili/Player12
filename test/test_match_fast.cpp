// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "global/stats_config.h"
#include "model/match_scheduler.h"
#include "model/player.h"

namespace
{
constexpr TeamID HOME_ID = 1;
constexpr TeamID AWAY_ID = 2;

StatsConfig statsConfig()
{
  StatsConfig config;
  config.possible_stats = {"Pace",      "Shooting",    "Passing",
                           "Dribbling", "Defending",   "Physicality",
                           "Stamina",   "Goalkeeping", "Vision"};
  config.role_focus["Goalkeeper"] = {.stats = {"Goalkeeping"},
                                     .weights = {1.0}};
  config.role_focus["Defender"] = {.stats = {"Defending"}, .weights = {1.0}};
  config.role_focus["Midfielder"] = {.stats = {"Passing"}, .weights = {1.0}};
  config.role_focus["Striker"] = {.stats = {"Shooting"}, .weights = {1.0}};
  return config;
}

/** Two 4-4-2 squads of eighteen, every attribute at the given level. */
class Fixture
{
 public:
  Fixture(float homeLevel, float awayLevel)
  {
    input.home_id = HOME_ID;
    input.away_id = AWAY_ID;
    input.model = MatchModel::FAST;
    fill(input.home_lineup, HOME_ID, homeLevel);
    fill(input.away_lineup, AWAY_ID, awayLevel);
  }

  MatchSimulationResult play(std::uint32_t seed)
  {
    input.seed = seed;
    return MatchSimulation::run(input, config);
  }

  MatchSimulationInput input;
  StatsConfig config = statsConfig();

 private:
  const Player* add(TeamID team, PlayerRole role, float level)
  {
    std::map<std::string, float> stats;
    for (const std::string& name : config.possible_stats) stats[name] = level;
    if (role != PlayerRole::GK) stats["Goalkeeping"] = 10.0F;
    const auto id = static_cast<PlayerID>(players.size() + 1);
    players.push_back(std::make_unique<Player>(
        id, team, "Test", "Player", role, Language::EN, 1000, 0, 25, 2, 180,
        Foot::Right, std::move(stats)));
    return players.back().get();
  }

  void fill(Lineup& lineup, TeamID team, float level)
  {
    using enum PlayerRole;
    struct Spot
    {
      PlayerRole role;
      Vector2F position;
    };
    static constexpr std::array<Spot, 10> SPOTS = {{
        {.role = LB, .position = {.x = 0.2F, .y = 0.12F}},
        {.role = CB, .position = {.x = 0.2F, .y = 0.38F}},
        {.role = CB, .position = {.x = 0.2F, .y = 0.62F}},
        {.role = RB, .position = {.x = 0.2F, .y = 0.88F}},
        {.role = LM, .position = {.x = 0.43F, .y = 0.12F}},
        {.role = CM, .position = {.x = 0.43F, .y = 0.38F}},
        {.role = CM, .position = {.x = 0.43F, .y = 0.62F}},
        {.role = RM, .position = {.x = 0.43F, .y = 0.88F}},
        {.role = ST, .position = {.x = 0.78F, .y = 0.38F}},
        {.role = ST, .position = {.x = 0.78F, .y = 0.62F}},
    }};
    lineup.setGoalkeeper(add(team, GK, level));
    for (const Spot& spot : SPOTS)
      lineup.addOutfieldPlayer(add(team, spot.role, level), spot.position);
    std::vector<const Player*> bench;
    for (const PlayerRole role : {GK, CB, LB, CM, LM, ST, ST})
      bench.push_back(add(team, role, level - 5.0F));
    lineup.setReserves(bench);
  }

  std::vector<std::unique_ptr<Player>> players;
};

std::string describe(const MatchSimulationResult& result)
{
  std::string text =
      std::format("{}-{} {} {} {}", result.home_goals, result.away_goals,
                  result.report.eventsToJson(), result.report.playersToJson(),
                  result.report.statsToJson());
  for (const PlayerMatchConsequence& line : result.consequences)
    text += std::format(" {}:{}:{}:{}", line.player_id, line.minutes_played,
                        line.end_condition, line.injured);
  return text;
}

/** The side's goals, own goals against it and sendings off in the events. */
struct EventTally
{
  int scored = 0;
  int conceded_own = 0;
  int reds = 0;
};

EventTally tallyEvents(const MatchReport& report, bool home)
{
  EventTally tally;
  for (const MatchReportEvent& event : report.events)
  {
    using enum MatchEventKind;
    if (event.kind == GOAL && event.home == home) ++tally.scored;
    if (event.kind == OWN_GOAL && event.home != home) ++tally.conceded_own;
    if ((event.kind == RED_CARD || event.kind == SECOND_YELLOW) &&
        event.home == home)
      ++tally.reds;
    EXPECT_TRUE(event.assist == 0 || event.assist != event.player);
  }
  return tally;
}

/** The side's players' lines must agree with its events and totals. */
void expectLinesAgree(const MatchReport& report, TeamID team,
                      const TeamMatchStats& stats, const EventTally& tally,
                      std::uint32_t seed)
{
  int starters = 0;
  int minutes = 0;
  int line_goals = 0;
  int line_reds = 0;
  const int full = report.extra_time ? 120 : 90;
  for (const PlayerMatchLine& line : report.players)
  {
    if (line.team_id != team) continue;
    starters += line.started ? 1 : 0;
    minutes += line.minutes;
    line_goals += line.goals;
    line_reds += line.red_cards;
    EXPECT_LE(line.minutes, full) << seed;
    EXPECT_GE(line.rating, 3.0F) << seed;
    EXPECT_LE(line.rating, 10.0F) << seed;
  }
  EXPECT_EQ(starters, 11) << seed;
  EXPECT_EQ(line_goals, tally.scored) << seed;
  EXPECT_EQ(line_reds, tally.reds) << seed;
  EXPECT_EQ(stats.red_cards, tally.reds) << seed;
  EXPECT_LE(minutes, (11 * full) + 16) << seed;
  EXPECT_GE(stats.shots, stats.shots_on_target) << seed;
  EXPECT_GE(stats.shots_on_target, tally.scored) << seed;
  EXPECT_GE(stats.passes_attempted, stats.passes_completed) << seed;
}

/** The score, the events, the players' lines and the totals must agree. */
void expectConsistent(const MatchSimulationResult& result, std::uint32_t seed)
{
  const MatchReport& report = result.report;
  for (const bool home : {true, false})
  {
    const TeamID team = home ? HOME_ID : AWAY_ID;
    const TeamMatchStats& stats = home ? report.home_stats : report.away_stats;
    const EventTally tally = tallyEvents(report, home);
    EXPECT_EQ(tally.scored + tally.conceded_own,
              home ? result.home_goals : result.away_goals)
        << seed;
    expectLinesAgree(report, team, stats, tally, seed);
  }
  EXPECT_FLOAT_EQ(report.home_stats.possession + report.away_stats.possession,
                  100.0F)
      << seed;
  for (const PlayerMatchConsequence& line : result.consequences)
  {
    EXPECT_GE(line.end_condition, 0.0F) << seed;
    EXPECT_LE(line.end_condition, 100.0F) << seed;
  }
}
}  // namespace

TEST(FastMatchTest, TheSeedDecidesTheMatch)
{
  Fixture fixture(68.0F, 64.0F);
  EXPECT_EQ(describe(fixture.play(7)), describe(fixture.play(7)));
  EXPECT_NE(describe(fixture.play(7)), describe(fixture.play(8)));
}

TEST(FastMatchTest, ReportsAgreeWithTheScore)
{
  Fixture fixture(68.0F, 64.0F);
  for (std::uint32_t seed = 1; seed <= 300; ++seed)
    expectConsistent(fixture.play(seed), seed);
}

TEST(FastMatchTest, SeasonsLookLikeFootball)
{
  Fixture fixture(66.0F, 66.0F);
  constexpr std::uint32_t MATCHES = 3000;
  double home = 0.0;
  double away = 0.0;
  double yellows = 0.0;
  int draws = 0;
  for (std::uint32_t seed = 1; seed <= MATCHES; ++seed)
  {
    const MatchSimulationResult result = fixture.play(seed);
    home += result.home_goals;
    away += result.away_goals;
    draws += result.home_goals == result.away_goals ? 1 : 0;
    yellows += result.report.home_stats.yellow_cards +
               result.report.away_stats.yellow_cards;
  }
  const double goals = (home + away) / MATCHES;
  EXPECT_GT(goals, 2.3);
  EXPECT_LT(goals, 3.5);
  EXPECT_GT(home, 1.1 * away);
  EXPECT_LT(home, 1.45 * away);
  EXPECT_NEAR(static_cast<double>(draws) / MATCHES, 0.25, 0.05);
  EXPECT_NEAR(yellows / MATCHES, 3.6, 0.9);
}

TEST(FastMatchTest, TheBetterTeamWinsMoreOften)
{
  const auto wins = [](float homeLevel, float awayLevel)
  {
    Fixture fixture(homeLevel, awayLevel);
    fixture.input.context_override = MatchContext{.homeAdvantageScale = 0.0F};
    int count = 0;
    for (std::uint32_t seed = 1; seed <= 1000; ++seed)
    {
      const MatchSimulationResult result = fixture.play(seed);
      count += result.home_goals > result.away_goals ? 1 : 0;
    }
    return count;
  };
  const int level = wins(66.0F, 66.0F);
  EXPECT_GT(wins(76.0F, 60.0F), level + 100);
  EXPECT_LT(wins(60.0F, 76.0F), level - 100);
}

TEST(FastMatchTest, KnockoutTiesAlwaysHaveAWinner)
{
  Fixture fixture(66.0F, 66.0F);
  fixture.input.knockout.required = true;
  fixture.input.knockout.homeAggregate = 1;
  fixture.input.knockout.awayAggregate = 2;
  int shootouts = 0;
  for (std::uint32_t seed = 1; seed <= 400; ++seed)
  {
    const MatchSimulationResult result = fixture.play(seed);
    ASSERT_TRUE(result.tie_winner_home) << seed;
    const int aggregate = (result.home_goals + 1) - (result.away_goals + 2);
    if (aggregate != 0)
    {
      EXPECT_EQ(*result.tie_winner_home, aggregate > 0) << seed;
      EXPECT_FALSE(result.penalties) << seed;
      continue;
    }
    ++shootouts;
    EXPECT_TRUE(result.extra_time) << seed;
    ASSERT_TRUE(result.penalties) << seed;
    EXPECT_NE(result.penalties->first, result.penalties->second) << seed;
  }
  EXPECT_GT(shootouts, 0);
}

TEST(FastMatchTest, ShortSidesAndBadSettingsStillPlay)
{
  Fixture fixture(66.0F, 66.0F);
  Lineup short_side;
  const auto& outfield = fixture.input.away_lineup.getOutfieldPlayers();
  for (std::size_t slot = 0; slot < 7; ++slot)
    short_side.addOutfieldPlayer(outfield[slot].player,
                                 outfield[slot].position);
  fixture.input.away_lineup = short_side;
  constexpr float NOT_A_NUMBER = std::numeric_limits<float>::quiet_NaN();
  fixture.input.context_override =
      MatchContext{.goalRateScale = NOT_A_NUMBER,
                   .refereeStrictnessMean = -5.0F,
                   .refereeStrictnessSd = NOT_A_NUMBER,
                   .homeAdvantageScale = 1000.0F};
  for (std::uint32_t seed = 1; seed <= 50; ++seed)
  {
    const MatchSimulationResult result = fixture.play(seed);
    EXPECT_FALSE(result.report.players.empty());
    EXPECT_LT(result.home_goals + result.away_goals, 40) << seed;
  }
}

TEST(FastMatchTest, TheFullEngineCanBeForced)
{
  Fixture fixture(66.0F, 66.0F);
  fixture.input.seed = 11;
  const std::vector inputs = {fixture.input};
  MatchScheduler scheduler(1);
  const std::string fast =
      describe(scheduler.run(inputs, fixture.config).front());
  scheduler.setFullEngineOnly(true);
  const std::string full =
      describe(scheduler.run(inputs, fixture.config).front());
  EXPECT_EQ(fast,
            describe(MatchSimulation::run(fixture.input, fixture.config)));
  EXPECT_EQ(full, describe(MatchSimulation::runFullEngine(fixture.input,
                                                          fixture.config)));
  EXPECT_NE(fast, full);
}
