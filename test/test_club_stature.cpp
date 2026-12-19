// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include <gtest/gtest.h>

#include <vector>

#include "model/club_stature.h"
#include "model/season_history.h"

namespace
{
SeasonHistoryEntry entry(MatchType type, TeamID champion)
{
  SeasonHistoryEntry result;
  result.competition_type = type;
  result.champion_id = champion;
  return result;
}
}  // namespace

TEST(ClubStature, CollectsTrophiesPromotionAndRelegation)
{
  SeasonHistoryEntry top = entry(MatchType::LEAGUE, 1);
  top.relegated = {2};
  SeasonHistoryEntry second = entry(MatchType::LEAGUE, 3);
  second.promoted = {3, 4};
  const std::vector<SeasonHistoryEntry> season = {top, second,
                                                  entry(MatchType::CUP, 1)};

  auto honours = ClubStature::collect(season);

  EXPECT_EQ(honours[1].gained,
            ClubStature::LEAGUE_TITLE + ClubStature::DOMESTIC_CUP);
  EXPECT_EQ(honours[2].lost, ClubStature::RELEGATION);
  // A promoted champion is rewarded once.
  EXPECT_EQ(honours[3].gained, ClubStature::PROMOTION);
  EXPECT_EQ(honours[4].gained, ClubStature::PROMOTION);
}

TEST(ClubStature, GainsShrinkNearTheTopAndIdleGiantsFade)
{
  const ClubStature::Honours treble{.gained = 7, .lost = 0};
  EXPECT_EQ(ClubStature::apply(50, treble), 57);
  EXPECT_EQ(ClubStature::apply(93, treble), 95);
  EXPECT_EQ(ClubStature::apply(99, treble), ClubStature::MAX_REPUTATION);
  // Any honour is worth at least a point.
  EXPECT_EQ(ClubStature::apply(95, {.gained = 1, .lost = 0}), 96);

  EXPECT_EQ(ClubStature::apply(85, {}), 84);
  EXPECT_EQ(ClubStature::apply(60, {}), 60);
  EXPECT_EQ(ClubStature::apply(16, {.gained = 0, .lost = -4}),
            ClubStature::MIN_REPUTATION);
}
