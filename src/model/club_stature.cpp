// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "model/club_stature.h"

#include <algorithm>
#include <cmath>

#include "model/continental.h"
#include "model/season_history.h"

namespace
{
/** Gains are full this far below the maximum, and never under the floor. */
constexpr float FULL_GAIN_HEADROOM = 30.0f;
constexpr float MIN_GAIN_SHARE = 0.25f;
}  // namespace

namespace ClubStature
{
std::unordered_map<TeamID, Honours> collect(
    std::span<const SeasonHistoryEntry> history)
{
  std::unordered_map<TeamID, Honours> clubs;
  const auto gain = [&clubs](TeamID team_id, int points)
  {
    if (team_id != 0) clubs[team_id].gained += points;
  };
  for (const SeasonHistoryEntry& entry : history)
  {
    if (entry.competition_type == MatchType::LEAGUE)
    {
      // A promoted champion is rewarded once, by his promotion.
      if (!std::ranges::contains(entry.promoted, entry.champion_id))
        gain(entry.champion_id, LEAGUE_TITLE);
      for (const TeamID team_id : entry.promoted) gain(team_id, PROMOTION);
      for (const TeamID team_id : entry.relegated)
        clubs[team_id].lost += RELEGATION;
    }
    else if (entry.competition_type == MatchType::CUP)
      gain(entry.champion_id, DOMESTIC_CUP);
    else if (entry.competition_type == MatchType::CONTINENTAL)
    {
      const auto* rules = Continental::rules(entry.competition_id);
      const int tier = rules ? std::max<int>(rules->tier, 1) : 1;
      const int title = std::max(CONTINENTAL_TITLE >> (tier - 1), 1);
      gain(entry.champion_id, title);
      gain(entry.runner_up_id, title / 2);
    }
  }
  return clubs;
}

std::uint8_t apply(std::uint8_t reputation, const Honours& honours)
{
  int delta = honours.lost;
  if (honours.gained > 0)
  {
    const float share = std::clamp(
        static_cast<float>(MAX_REPUTATION - reputation) / FULL_GAIN_HEADROOM,
        MIN_GAIN_SHARE, 1.0f);
    delta += std::max(1, static_cast<int>(std::lround(
                             static_cast<float>(honours.gained) * share)));
  }
  else if (reputation >= ELITE_REPUTATION)
    delta -= 1;
  return static_cast<std::uint8_t>(
      std::clamp(reputation + delta, static_cast<int>(MIN_REPUTATION),
                 static_cast<int>(MAX_REPUTATION)));
}
}  // namespace ClubStature
