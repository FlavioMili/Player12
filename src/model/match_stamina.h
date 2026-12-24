// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <algorithm>

#include "model/match_tuning.h"

// Apart from match_rules.h, which most of the game includes: this is the one
// rule there that needs the match tuning.
namespace MatchRules
{
/**
 * Match condition drained per second for a player moving at `speedRatio`
 * of their fresh top speed. `endurance` is the Stamina attribute in [0, 1].
 */
inline float staminaDrainPerSecond(float speedRatio, float endurance,
                                   float pressingIntensity)
{
  using P = MatchTuning::Fatigue;
  const float ratio = std::clamp(speedRatio, 0.0F, 1.5F);
  const float sprint = std::max(0.0F, ratio - P::SPRINT_THRESHOLD) /
                       (1.0F - P::SPRINT_THRESHOLD);
  const float work =
      P::IDLE_DRAIN + (ratio * ratio * P::RUNNING_DRAIN) +
      (sprint * P::SPRINT_DRAIN) +
      (std::clamp(pressingIntensity, 0.0F, 1.0F) * P::PRESSING_DRAIN);
  return work * (P::ENDURANCE_BASE -
                 std::clamp(endurance, 0.0F, 1.0F) * P::ENDURANCE_RELIEF);
}
}  // namespace MatchRules
