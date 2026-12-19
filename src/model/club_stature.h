// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <span>
#include <unordered_map>

#include "global/types.h"

struct SeasonHistoryEntry;

/**
 * @namespace ClubStature
 * @brief How a season's honours move a club's reputation. League finish
 * against expectation is judged separately, with the prize money.
 */
namespace ClubStature
{
/** Reputation points before diminishing returns. [P] */
inline constexpr int LEAGUE_TITLE = 2;
inline constexpr int DOMESTIC_CUP = 1;
inline constexpr int CONTINENTAL_TITLE = 4; /*!< Halved per lower cup tier. */
inline constexpr int PROMOTION = 2;
inline constexpr int RELEGATION = -4;
/** A club this big loses a point in a season without any honour. [P] */
inline constexpr std::uint8_t ELITE_REPUTATION = 80;
inline constexpr std::uint8_t MIN_REPUTATION = 15;
inline constexpr std::uint8_t MAX_REPUTATION = 99;

/** What one club achieved or suffered in a season. */
struct Honours
{
  int gained = 0; /*!< Points for trophies, finals and promotion. */
  int lost = 0;   /*!< Points for relegation (negative). */
};

/** Honours of every club named in one season's @p history. */
std::unordered_map<TeamID, Honours> collect(
    std::span<const SeasonHistoryEntry> history);

/** New reputation. Gains shrink as a club nears the top. */
std::uint8_t apply(std::uint8_t reputation, const Honours& honours);
}  // namespace ClubStature
