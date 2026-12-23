// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include "model/match_context.h"

struct StatsConfig;
struct MatchSimulationInput;
struct MatchSimulationResult;

/**
 * Statistical match model for fixtures nobody watches.
 *
 * Plays a match minute by minute from the two lineups (attributes, positions
 * and condition) and fills the same result as the full engine: score, scorers
 * and cards with their minutes, team totals, minutes, ratings, fatigue and
 * injuries. There is no ball and nobody moves, so a match costs a fraction
 * of a millisecond instead of a tenth of a second.
 *
 * Every number in match_fast.cpp was fitted to seasons played by the full
 * engine with its default (Aardvark) components. Refit them when that engine's
 * balance changes; see docs/development/match-engine.md.
 *
 * Not modelled: tactics, team talks and individual instructions. Computer
 * clubs all play neutral tactics, and the clubs that use them (the human
 * manager's) are played by the full engine.
 *
 * Deterministic per seed on every platform and safe to call from any thread.
 */
namespace FastMatch
{
MatchSimulationResult run(const MatchSimulationInput& input,
                          const MatchContext& context,
                          const StatsConfig& config);
}  // namespace FastMatch
