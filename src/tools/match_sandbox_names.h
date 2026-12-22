// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include "model/match_engine.h"
#include "model/match_recorder.h"
#include "tools/match_sandbox_recorder.h"

/** English labels of engine states for the match sandbox's debug windows. */
namespace SandboxNames
{
inline const char* phase(TeamPhase phase)
{
  using enum TeamPhase;
  switch (phase)
  {
    case STOPPAGE:
      return "Stoppage";
    case SET_PIECE:
      return "Set piece";
    case DEFENSIVE_BLOCK:
      return "Defensive block";
    case DEFENSIVE_TRANSITION:
      return "Defensive transition";
    case ATTACKING_TRANSITION:
      return "Attacking transition";
    case POSSESSION:
      return "Possession";
    case FINAL_THIRD:
      return "Final third";
  }
  return "?";
}

inline const char* intent(PlayerIntent intent)
{
  using enum PlayerIntent;
  switch (intent)
  {
    case HOLD_SHAPE:
      return "Hold shape";
    case CARRY_BALL:
      return "Carry ball";
    case OFFER_SUPPORT:
      return "Offer support";
    case RECEIVE_PASS:
      return "Receive pass";
    case RUN_IN_BEHIND:
      return "Run in behind";
    case ATTACK_BOX:
      return "Attack box";
    case OVERLAP:
      return "Overlap";
    case PRESS_BALL:
      return "Press ball";
    case COVER_PRESS:
      return "Cover press";
    case BLOCK_PASSING_LANE:
      return "Block passing lane";
    case MARK_OPPONENT:
      return "Mark opponent";
    case CLAIM_LOOSE_BALL:
      return "Claim loose ball";
    case RECOVER_SHAPE:
      return "Recover shape";
    case GOALKEEP:
      return "Goalkeep";
  }
  return "?";
}

inline const char* job(SandboxRecorder::Job job)
{
  using enum SandboxRecorder::Job;
  switch (job)
  {
    case NONE:
      return "no job";
    // The planner's two players nearest the ball, for either side: pressers
    // when the other side has it, the receiver or ball-winner otherwise.
    case PRESSER_1:
      return "to ball 1";
    case PRESSER_2:
      return "to ball 2";
    case RUNNER_1:
      return "runner 1";
    case RUNNER_2:
      return "runner 2";
    case RUNNER_3:
      return "runner 3";
    case MIDFIELD_ARRIVAL:
      return "late midfield arrival";
    case FAR_POST:
      return "far-post runner";
    case OVERLAP:
      return "overlapping full-back";
    case SUPPORTER_1:
      return "supporter 1";
    case SUPPORTER_2:
      return "supporter 2";
    case SUPPORTER_3:
      return "supporter 3";
    case COVER_OUTLET:
      return "cover outlet";
  }
  return "?";
}

inline const char* choice(ScenarioAction action)
{
  using enum ScenarioAction;
  switch (action)
  {
    case NONE:
      return "none";
    case SHOT:
      return "SHOT";
    case PASS:
      return "PASS";
    case CARRY:
      return "CARRY";
    case SHIELD:
      return "SHIELD";
    case CLEAR:
      return "CLEAR";
  }
  return "?";
}

inline const char* passIntent(PassIntent intent)
{
  using enum PassIntent;
  switch (intent)
  {
    case RECYCLE:
      return "recycle";
    case PROGRESSIVE:
      return "progressive";
    case THROUGH_BALL:
      return "through ball";
    case CROSS:
      return "cross";
    case CUTBACK:
      return "cutback";
    case SWITCH_PLAY:
      return "switch";
    case PRESSURE_RELEASE:
      return "pressure release";
    case SET_PIECE:
      return "set piece";
  }
  return "?";
}

inline const char* action(MatchActionKind kind)
{
  using enum MatchActionKind;
  switch (kind)
  {
    case PASS:
      return "PASS";
    case SHOT:
      return "SHOT";
    case CLEARANCE:
      return "CLEARANCE";
    case KNOCK_DOWN:
      return "KNOCK-DOWN";
    case TAKE_ON:
      return "TAKE-ON";
    case TACKLE:
      return "TACKLE";
  }
  return "?";
}

inline const char* duel(MatchDuelResult result)
{
  using enum MatchDuelResult;
  switch (result)
  {
    case NONE:
      return "";
    case WON:
      return "won";
    case POKED_LOOSE:
      return "poked loose";
    case LOST:
      return "lost";
    case FOUL:
      return "foul";
  }
  return "?";
}

}  // namespace SandboxNames
