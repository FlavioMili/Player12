// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// The drawn active footballer answers the stick before the next step of the
// match does, without jumping when the step arrives, and is back where the
// match has him once let go.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>

#include "gui/scenes/match_play_prediction.h"
#include "model/match_tuning.h"
#include "model/player.h"

namespace
{
constexpr float FRAME = 1.0F / 60.0F;
constexpr PlayerID MAN = 7;

Player footballer()
{
  return {MAN,
          1,
          "Test",
          "Player",
          PlayerRole::CM,
          Language::EN,
          1,
          0,
          25,
          3,
          180,
          Foot::Right,
          std::map<std::string, float>{}};
}

MatchRenderSnapshot standing(const Player& player, float alpha)
{
  MatchRenderSnapshot snapshot;
  snapshot.interpolationAlpha = alpha;
  MatchRenderPlayer& drawn = snapshot.players.emplace_back();
  drawn.player = &player;
  drawn.previousPosition = PitchPoint{50.0F, 34.0F};
  drawn.currentPosition = PitchPoint{50.0F, 34.0F};
  return snapshot;
}
}  // namespace

TEST(MatchPlayPredictionTest, StickShowsBeforeTheMatchSteps)
{
  const Player player = footballer();
  MatchPlayPrediction prediction;
  MatchPlayPrediction::Man man{.player = MAN, .input = {}, .maxSpeed = 8.0F};
  man.input.moveY = 1.0F;
  float last = 34.0F;
  for (int frame = 1; frame <= 5; ++frame)
  {
    MatchRenderSnapshot snapshot =
        standing(player, static_cast<float>(frame) / 6.0F);
    prediction.apply(snapshot, man, FRAME);
    const float now = snapshot.players[0].currentPosition.y;
    EXPECT_GE(now, last);
    EXPECT_LT(now - last, 0.1F);
    last = now;
  }
  EXPECT_GT(last, 34.005F);
}

TEST(MatchPlayPredictionTest, BallAtHisFeetGoesWithHim)
{
  const Player player = footballer();
  MatchPlayPrediction prediction;
  MatchPlayPrediction::Man man{.player = MAN, .input = {}, .maxSpeed = 8.0F};
  man.input.moveX = 1.0F;
  MatchRenderSnapshot snapshot;
  for (int frame = 1; frame <= 5; ++frame)
  {
    snapshot = standing(player, static_cast<float>(frame) / 6.0F);
    snapshot.ball.possessedBy = &player;
    snapshot.ball.currentPosition = PitchPoint{50.5F, 34.0F};
    snapshot.ball.previousPosition = PitchPoint{50.5F, 34.0F};
    prediction.apply(snapshot, man, FRAME);
  }
  EXPECT_NEAR(
      snapshot.ball.currentPosition.x - snapshot.players[0].currentPosition.x,
      0.5F, 0.02F);
}

TEST(MatchPlayPredictionTest, LetGoHeIsWhereTheMatchHasHim)
{
  const Player player = footballer();
  MatchPlayPrediction prediction;
  MatchPlayPrediction::Man man{.player = MAN, .input = {}, .maxSpeed = 8.0F};
  man.input.moveX = 1.0F;
  MatchRenderSnapshot snapshot = standing(player, 0.9F);
  prediction.apply(snapshot, man, FRAME);
  EXPECT_GT(snapshot.players[0].currentPosition.x, 50.0F);
  for (int frame = 0; frame < 60; ++frame)
  {
    snapshot = standing(player, 0.5F);
    prediction.apply(snapshot, {}, FRAME);
  }
  EXPECT_NEAR(snapshot.players[0].currentPosition.x, 50.0F, 0.011F);
}
