// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <functional>
#include <span>
#include <vector>

#include "global/stats_config.h"
#include "model/player_habits.h"
#include "tools/lab_report.h"

/** What each trait changes on the pitch (fm_lab traits). */
namespace Lab
{
struct TraitOptions
{
  /** Matches per trait, and as many without any. */
  int matches = 100;
  std::uint64_t seed = 1;
  float rating = 65.0F;
  unsigned threads = 1;
  /** Traits to measure; none: all of them. */
  std::vector<PlayerHabit> habits;
};

/**
 * Plays the same matches with and without each trait. The side that has it
 * alternates between home and away and gives it to every outfield player it
 * suits. The table holds that side's change against the matches without,
 * with "*" where the 95% interval of the change excludes zero.
 */
TextTable traitTable(
    const TraitOptions& options, const StatsConfig& config,
    const std::function<void(std::size_t, std::size_t)>& progress = nullptr);
}  // namespace Lab
