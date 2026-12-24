// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <vector>

#include "gui/render/match_render_snapshot.h"
#include "model/match_engine.h"

/**
 * Shows the active footballer where he is now instead of a step ago.
 *
 * The match advances in fixed steps and is drawn sliding from the previous
 * one to the current one, so a turn of the stick would only show after the
 * step that reads it and the one after. For the footballer in the user's
 * hands (and the ball at his feet) the picture runs ahead of the match: from
 * where the last step left him along the stick as it is held at this moment.
 * Nothing is fed back: what happens on the pitch stays the engine's.
 */
class MatchPlayPrediction
{
 public:
  struct Man
  {
    /** 0 when nobody is controlled or play has stopped. */
    PlayerID player = 0;
    /** The device state right now, as the engine would be given it. */
    MatchPlayerInput input;
    /** Top speed in m/s. */
    float maxSpeed = 0.0F;
    /** An opponent is on the ball. */
    bool defending = false;
  };

  /** Moves the drawn positions of `snapshot`; `seconds` since the last call
   * (0 while the match is paused). */
  void apply(MatchRenderSnapshot& snapshot, const Man& man, float seconds);
  void clear();

 private:
  /** How far a figure is drawn from where the match has him. */
  struct Lead
  {
    PlayerID player = 0;
    float x = 0.0F;
    float y = 0.0F;
    float turn = 0.0F;
  };
  std::vector<Lead> leads;
  float ballX = 0.0F;
  float ballY = 0.0F;
};
