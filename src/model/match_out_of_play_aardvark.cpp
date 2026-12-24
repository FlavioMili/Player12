// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// The Aardvark out of play: the ball leaving play and the restarts as
// inherited with the engine - goals (and who scored), the woodwork, corners,
// goal kicks and throw-ins, the ball in the net, and every restart set up
// and released. Kept frozen so the versions being developed can be compared
// with it (see match_out_of_play.h). Every function here is a MatchEngine
// member with the "Aardvark" suffix, declared in
// match_out_of_play_aardvark_members.h; the engine reaches them through
// match_out_of_play_dispatch.cpp.
//
// Do not change behaviour here.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

#include "model/match_engine.h"
#include "model/match_engine_internal.h"
#include "model/match_tuning.h"
#include "model/player.h"

using namespace MatchEngineInternal;

namespace
{
/** Where, and how high, the ball crossed the line x = lineX this substep. */
std::pair<float, float> goalLineCrossing(PitchPoint from, float fromZ,
                                         PitchPoint to, float toZ, float lineX)
{
  const float span = to.x - from.x;
  const float t = std::abs(span) > EPSILON
                      ? std::clamp((lineX - from.x) / span, 0.0F, 1.0F)
                      : 1.0F;
  return {from.y + ((to.y - from.y) * t), fromZ + ((toZ - fromZ) * t)};
}

/** Whether a ball crossing the goal line there strikes a post or the bar. */
bool hitsFrame(float lateralMetres, float height, float halfGoal, float bar)
{
  constexpr float RADIUS = MatchTuning::Units::BALL_RADIUS_METRES;
  const bool hitsPost =
      std::abs(lateralMetres - halfGoal) <
          RADIUS + MatchTuning::Shooting::WOODWORK_BAND_METRES &&
      height < bar + RADIUS;
  const bool hitsBar = lateralMetres < halfGoal + RADIUS &&
                       std::abs(height - bar) <
                           RADIUS + MatchTuning::Shooting::WOODWORK_BAND_METRES;
  return hitsPost || hitsBar;
}

/** Names the player, and his side, on an event when there is one. */
void creditEvent(MatchEvent& event, const MatchPlayer* player)
{
  if (player != nullptr)
  {
    event.hasTeam = true;
    event.isHomeTeam = player->isHomeTeam;
    event.primaryPlayerId = player->player->getId();
  }
}

/** A shot parried or deflected in stays the shooter's goal; only a
 * defender's own deliberate touch makes it an own goal. */
const MatchPlayer* scorerOf(const MatchPlayer* last, const MatchPlayer* shooter,
                            bool homeTeam)
{
  if ((shooter != nullptr) && shooter->isHomeTeam == homeTeam &&
      ((last == nullptr) || last->isHomeTeam != homeTeam))
  {
    return shooter;
  }
  return last;
}

/** The team counts of how a goal was scored. */
void countGoalKind(MatchStats& stats, const MatchPossessionState& possession,
                   bool homeTeam, bool credited)
{
  // Own goals from a restart still count as set-piece goals.
  if (possession.shotFromSetPiece)
  {
    ++(homeTeam ? stats.homeSetPieceGoals : stats.awaySetPieceGoals);
  }

  if (!possession.isShot || !credited)
  {
    return;
  }
  if (possession.shotIsHeader)
  {
    ++(homeTeam ? stats.homeHeadedGoals : stats.awayHeadedGoals);
  }
  if (possession.shotIsPenalty)
  {
    ++(homeTeam ? stats.homePenaltyGoals : stats.awayPenaltyGoals);
  }
}

/** Every goal is an attempt on target; a knock-down or a ball bundled in
 * without a recorded shot (`unrecorded`) is logged as one here. */
void countScoringAttempt(PlayerMatchStats& entry, MatchStats& stats,
                         bool homeTeam, bool unrecorded)
{
  if (unrecorded)
  {
    ++entry.shots;
    ++(homeTeam ? stats.homeShots : stats.awayShots);
  }
  ++entry.shotsOnTarget;
  ++(homeTeam ? stats.homeOnTarget : stats.awayOnTarget);
}
}  // namespace

bool MatchEngine::ballInPlayAtAardvark(PitchPoint at) const
{
  // Out once its centre is over a line; on a walled pitch only a goal line
  // (through a goal mouth) can be crossed.
  if (pitch.edge == PitchEdge::WALLS)
  {
    return at.x > 0.0F && at.x < pitch.length;
  }
  return at.x > 0.0F && at.x < pitch.atX(1.0F) && at.y > 0.0F &&
         at.y < pitch.atY(1.0F);
}

void MatchEngine::checkOutOfBoundsAardvark()
{
  if (ball.position.x <= 0.0F || ball.position.x >= pitch.atX(1.0F))
  {
    const bool rightGoalLine = ball.position.x >= pitch.atX(1.0F);
    const float lineX = rightGoalLine ? pitch.atX(1.0F) : 0.0F;
    const auto [crossingY, crossingHeight] = goalLineCrossing(
        substepBallPosition, substepBallZ, ball.position, ball.z, lineX);
    const float lateralMetres =
        std::abs(crossingY - pitch.atY(MatchTuning::Pitch::CENTRE));
    constexpr float RADIUS = MatchTuning::Units::BALL_RADIUS_METRES;
    const float HALF_GOAL = pitch.goal.halfWidth;
    const float BAR = pitch.goal.crossbar;
    if (lateralMetres < HALF_GOAL - RADIUS && crossingHeight < BAR - RADIUS &&
        !getPossessionState().fromThrowIn)
    {
      // Any ball that crosses the line inside the frame is a goal.
      ball.position.y = crossingY;
      scoreGoalAardvark(rightGoalLine);
      return;
    }
    if (getPossessionState().isShot &&
        hitsFrame(lateralMetres, crossingHeight, HALF_GOAL, BAR))
    {
      const MatchPlayer* shooter =
          findMatchPlayer(getPossessionHistory().lastShooter);
      creditEvent(logEvent(MatchEventType::WOODWORK), shooter);
      endDeflectedShotFlight();
      ball.position.x =
          rightGoalLine ? pitch.length - MatchTuning::Pitch::OFF_WOODWORK_METRES
                        : MatchTuning::Pitch::OFF_WOODWORK_METRES;
      ball.position.y = crossingY;
      ball.velocity = {
          .x = -ball.velocity.x * MatchTuning::Shooting::WOODWORK_REBOUND,
          .y = ball.velocity.y + randomFloat(-3.0F, 3.0F)};
      resetRuleContactAttempts();
      ball.velocityZ = std::abs(ball.velocityZ) * 0.3F;
      return;
    }

    const bool lastTouchHome = isHomePlayer(lastTouchForRestart());
    // Home defends the left goal, away the right one.
    if (!rightGoalLine && lastTouchHome)
    {
      setupCornerAardvark(
          false, ball.position.y < pitch.atY(MatchTuning::Pitch::CENTRE));
    }
    else if (!rightGoalLine)
    {
      setupGoalKickAardvark(true);
    }
    else if (!lastTouchHome && (lastTouchForRestart() != nullptr))
    {
      setupCornerAardvark(
          true, ball.position.y < pitch.atY(MatchTuning::Pitch::CENTRE));
    }
    else
    {
      setupGoalKickAardvark(false);
    }
    return;
  }

  if (ball.position.y <= 0.0F || ball.position.y >= pitch.atY(1.0F))
  {
    const bool receivingHome = !isHomePlayer(lastTouchForRestart());
    setupThrowInAardvark(receivingHome);
  }
}

void MatchEngine::scoreGoalAardvark(bool homeTeam)
{
  const MatchPlayer* last = findMatchPlayer(getLastPossessionAttachment());
  const MatchPlayer* shooter =
      findMatchPlayer(getPossessionHistory().lastShooter);
  const MatchPlayer* scorer = scorerOf(last, shooter, homeTeam);
  const bool ownGoal = (scorer != nullptr) && scorer->isHomeTeam != homeTeam;

  if (homeTeam)
  {
    ++homeScore;
  }
  else
  {
    ++awayScore;
  }
  slidersStale = true;
  ++stoppageLogs[static_cast<std::size_t>(period - 1)].goals;
  countGoalKind(stats, getPossessionState(), homeTeam,
                (scorer != nullptr) && !ownGoal);
  if ((scorer != nullptr) && !ownGoal)
  {
    countScoringAttempt(statsOf(*scorer), stats, homeTeam, scorer != shooter);
  }
  PlayerID assisterId = 0;
  if ((scorer != nullptr) && !ownGoal)
  {
    ++statsOf(*scorer).goals;
    if (const MatchPlayer* assister =
            findMatchPlayer(getPossessionHistory().shotAssistCandidate);
        (assister != nullptr) && assister != scorer &&
        assister->isHomeTeam == homeTeam)
    {
      ++statsOf(*assister).assists;
      assisterId = assister->player->getId();
    }
  }
  else if (scorer != nullptr)
  {
    ++statsOf(*scorer).ownGoals;
  }
  for (const auto& player : players)
  {
    if (active(player) && player.isHomeTeam != homeTeam)
    {
      ++playerStats[player.statsIndex].goalsConceded;
    }
  }

  MatchEvent& event =
      logEvent(ownGoal ? MatchEventType::OWN_GOAL : MatchEventType::GOAL);
  // The team fields describe the primary player's side, so an own goal is
  // reported for the defender's team (it counts for the other side).
  event.hasTeam = true;
  event.isHomeTeam = homeTeam;
  event.primaryPlayerId = 0;
  creditEvent(event, scorer);
  event.secondaryPlayerId = assisterId;
  event.position = (scorer != nullptr) ? scorer->position : ball.position;
  event.xg = getPossessionState().isShot ? getPossessionState().shotXG : 0.0F;

  goalScoredByHome = homeTeam;
  goalCelebrationRemaining = getGoalCelebrationDuration();
  beginStoppage();
  state = MatchState::GOAL;
  clearPossession();
  noteGoalSide(homeTeam);
  pendingAdvantage.active = false;
  restartTakerIndex.reset();
  restartLineUp.reset();
  restartIsSetPiece = false;
  // Everyone walks back to the kick-off formation during the celebration.
  for (auto& player : players)
  {
    if (active(player))
    {
      player.movementTarget = kickOffPosition(player);
    }
  }
  updateTeamPhases();
}

void MatchEngine::updateBallInNetAardvark(float dt)
{
  integrateBall(dt);
  const float netDepth = pitch.goal.netDepth;
  if (getPossessionState().shotByHome)
  {
    ball.position.x =
        std::clamp(ball.position.x, pitch.length, pitch.length + netDepth);
  }
  else
  {
    ball.position.x = std::clamp(ball.position.x, -netDepth, 0.0F);
  }
  ball.position.y =
      std::clamp(ball.position.y,
                 pitch.atY(MatchTuning::Pitch::CENTRE) - pitch.goal.halfWidth,
                 pitch.atY(MatchTuning::Pitch::CENTRE) + pitch.goal.halfWidth);
  // The ball settles into the net instead of bouncing out of the goal mouth.
  ball.velocityZ = 0.0F;
  ball.z = 0.0F;
  ball.spin = {};
}

void MatchEngine::setupThrowInAardvark(bool homeTeam)
{
  beginStoppage();
  restartIsSetPiece = false;
  ball.position.x =
      std::clamp(ball.position.x, MatchTuning::Pitch::PLAYER_EDGE_END_METRES,
                 pitch.length - MatchTuning::Pitch::PLAYER_EDGE_END_METRES);
  ball.position.y =
      ball.position.y < pitch.atY(MatchTuning::Pitch::CENTRE)
          ? MatchTuning::Pitch::PLAYER_EDGE_SIDE_METRES
          : pitch.width - MatchTuning::Pitch::PLAYER_EDGE_SIDE_METRES;
  ball.z = 0.0F;
  ball.velocityZ = 0.0F;
  MatchPlayer* taker =
      chooseRestartTaker(MatchState::THROW_IN, homeTeam, ball.position);
  setRestartTaker(taker);
  // The taker walks to the touchline spot during the stoppage.
  if (taker != nullptr)
  {
    taker->movementTarget = ball.position;
  }
  ball.velocity = {.x = 0.0F, .y = 0.0F};
  assignRestartOwner((taker != nullptr) ? taker->player : nullptr);
  clearFlightState();
  state = MatchState::THROW_IN;
  setPieceTimer = MatchTuning::Timing::THROW_IN_DELAY_SECONDS;
  updateTeamPhases();
  MatchEvent& event = logEvent(MatchEventType::THROW_IN);
  event.hasTeam = true;
  event.isHomeTeam = homeTeam;
  event.position = ball.position;
  if ((taker != nullptr) && (taker->player != nullptr))
  {
    event.primaryPlayerId = taker->player->getId();
  }
}

void MatchEngine::setupGoalKickAardvark(bool homeTeam)
{
  beginStoppage();
  restartIsSetPiece = false;
  ball.position = PitchPoint{
      homeTeam ? MatchTuning::DeadBall::GOAL_AREA_DEPTH_METRES
               : pitch.length - MatchTuning::DeadBall::GOAL_AREA_DEPTH_METRES,
      pitch.atY(MatchTuning::Pitch::CENTRE)};
  ball.z = 0.0F;
  ball.velocityZ = 0.0F;
  MatchPlayer* taker =
      chooseRestartTaker(MatchState::GOAL_KICK, homeTeam, ball.position);
  setRestartTaker(taker);
  if (taker != nullptr)
  {
    taker->movementTarget = ball.position;
  }
  ball.velocity = {.x = 0.0F, .y = 0.0F};
  assignRestartOwner((taker != nullptr) ? taker->player : nullptr);
  clearFlightState();
  state = MatchState::GOAL_KICK;
  setPieceTimer = MatchTuning::Timing::GOAL_KICK_DELAY_SECONDS;
  updateTeamPhases();
  MatchEvent& event = logEvent(MatchEventType::GOAL_KICK);
  event.hasTeam = true;
  event.isHomeTeam = homeTeam;
  event.position = ball.position;
}

void MatchEngine::setupCornerAardvark(bool homeTeam, bool topCorner)
{
  beginStoppage();
  restartIsSetPiece = true;
  ball.position = PitchPoint{
      homeTeam ? pitch.length - MatchTuning::Pitch::CORNER_SPOT_METRES
               : MatchTuning::Pitch::CORNER_SPOT_METRES,
      topCorner ? MatchTuning::Pitch::CORNER_SPOT_METRES
                : pitch.width - MatchTuning::Pitch::CORNER_SPOT_METRES};
  ball.z = 0.0F;
  ball.velocityZ = 0.0F;
  // Left and right follow the formation: the corner on the side of the
  // team's left-sided positions (low y) is its left corner.
  MatchPlayer* taker = chooseRestartTaker(MatchState::CORNER_KICK, homeTeam,
                                          ball.position, topCorner);
  setRestartTaker(taker);
  if (taker != nullptr)
  {
    placeTakerAardvark(*taker, ball.position);
  }
  ball.velocity = {.x = 0.0F, .y = 0.0F};
  assignRestartOwner((taker != nullptr) ? taker->player : nullptr);
  clearFlightState();
  arrangeSetPiece(homeTeam, ball.position);
  state = MatchState::CORNER_KICK;
  setPieceTimer = MatchTuning::Timing::CORNER_DELAY_SECONDS;
  updateTeamPhases();
  if (homeTeam)
  {
    ++stats.homeCorners;
  }
  else
  {
    ++stats.awayCorners;
  }
  MatchEvent& event = logEvent(MatchEventType::CORNER);
  event.hasTeam = true;
  event.isHomeTeam = homeTeam;
  event.position = ball.position;
  if ((taker != nullptr) && (taker->player != nullptr))
  {
    event.primaryPlayerId = taker->player->getId();
  }
}

void MatchEngine::setupFreeKickAardvark(bool homeTeam, PitchPoint foulPos)
{
  beginStoppage();
  pendingAdvantage.active = false;
  ball.position = PitchPoint{
      std::clamp(foulPos.x, MatchTuning::Pitch::RESTART_END_MARGIN_METRES,
                 pitch.length - MatchTuning::Pitch::RESTART_END_MARGIN_METRES),
      std::clamp(foulPos.y, MatchTuning::Pitch::RESTART_SIDE_MARGIN_METRES,
                 pitch.width - MatchTuning::Pitch::RESTART_SIDE_MARGIN_METRES)};
  ball.z = 0.0F;
  ball.velocityZ = 0.0F;
  const PitchPoint goal =
      pitch.at(homeTeam ? 1.0F : 0.0F, MatchTuning::Pitch::CENTRE);
  const float goalMetres = distance(ball.position, goal);
  // Free kicks in the attacking third are set pieces taken by the specialist.
  restartIsSetPiece =
      goalMetres <= MatchTuning::SetPiece::CROSSING_FREE_KICK_METRES;
  MatchPlayer* taker =
      chooseRestartTaker(MatchState::FREE_KICK, homeTeam, ball.position);
  setRestartTaker(taker);
  if ((taker != nullptr) && restartIsSetPiece)
  {
    placeTakerAardvark(*taker, ball.position);
  }
  else if (taker != nullptr)
  {
    taker->movementTarget = ball.position;
  }
  ball.velocity = {.x = 0.0F, .y = 0.0F};
  assignRestartOwner((taker != nullptr) ? taker->player : nullptr);
  clearFlightState();
  if (restartIsSetPiece)
  {
    arrangeSetPiece(homeTeam, ball.position);
  }
  state = MatchState::FREE_KICK;
  setPieceTimer = restartIsSetPiece
                      ? MatchTuning::Timing::SET_PIECE_FREE_KICK_DELAY_SECONDS
                      : MatchTuning::Timing::FREE_KICK_DELAY_SECONDS;
  updateTeamPhases();
  MatchEvent& event = logEvent(MatchEventType::FREE_KICK);
  event.hasTeam = true;
  event.isHomeTeam = homeTeam;
  event.position = ball.position;
  if ((taker != nullptr) && (taker->player != nullptr))
  {
    event.primaryPlayerId = taker->player->getId();
  }
}

void MatchEngine::setupPenaltyAardvark(bool homeTeam)
{
  beginStoppage();
  restartIsSetPiece = true;
  pendingAdvantage.active = false;
  const auto spot = PitchPoint{
      homeTeam ? pitch.length - MatchTuning::Pitch::PENALTY_SPOT_METRES
               : MatchTuning::Pitch::PENALTY_SPOT_METRES,
      pitch.atY(MatchTuning::Pitch::CENTRE)};
  MatchPlayer* taker =
      chooseRestartTaker(MatchState::PENALTY, homeTeam, ball.position);
  setRestartTaker(taker);
  if (taker != nullptr)
  {
    // He decides his kick before he walks up and runs up.
    decidePenalty(*taker);
  }
  ball.position = spot;
  ball.z = 0.0F;
  ball.velocityZ = 0.0F;
  ball.velocity = {.x = 0.0F, .y = 0.0F};
  assignRestartOwner((taker != nullptr) ? taker->player : nullptr);
  if (taker != nullptr)
  {
    placeTakerAardvark(*taker, spot);
  }
  // Everyone else waits outside the area; the keeper stands on his line.
  const float edge =
      homeTeam
          ? (pitch.length - MatchTuning::Pitch::PENALTY_AREA_DEPTH_METRES) -
                MatchTuning::SetPiece::PENALTY_WAIT_OFFSET_METRES
          : MatchTuning::Pitch::PENALTY_AREA_DEPTH_METRES +
                MatchTuning::SetPiece::PENALTY_WAIT_OFFSET_METRES;
  for (auto& player : players)
  {
    if (!active(player) || &player == taker)
    {
      continue;
    }
    if (player.isGoalkeeper && player.isHomeTeam != homeTeam)
    {
      // Law 14: the defending keeper stays on his goal line.
      player.movementTarget = PitchPoint{
          homeTeam ? pitch.length - MatchTuning::Pitch::PLAYER_EDGE_END_METRES
                   : MatchTuning::Pitch::PLAYER_EDGE_END_METRES,
          pitch.atY(MatchTuning::Pitch::CENTRE)};
      player.position = player.movementTarget;
      continue;
    }
    if (player.isGoalkeeper)
    {
      continue;
    }
    const bool inside =
        homeTeam ? player.position.x > edge : player.position.x < edge;
    if (inside)
    {
      player.movementTarget.x = edge;
    }
  }
  clearFlightState();
  if (homeTeam)
  {
    ++stats.homePenalties;
  }
  else
  {
    ++stats.awayPenalties;
  }
  ++stoppageLogs[static_cast<std::size_t>(period - 1)].penalties;
  state = MatchState::PENALTY;
  setPieceTimer = MatchTuning::Timing::PENALTY_DELAY_SECONDS;
  updateTeamPhases();
  MatchEvent& event = logEvent(MatchEventType::PENALTY);
  event.hasTeam = true;
  event.isHomeTeam = homeTeam;
  event.position = spot;
  if ((taker != nullptr) && (taker->player != nullptr))
  {
    event.primaryPlayerId = taker->player->getId();
  }
}

void MatchEngine::placeTakerAardvark(MatchPlayer& taker, PitchPoint spot)
{
  taker.position = PitchPoint{clampToPitchX(spot.x), clampToPitchY(spot.y)};
  taker.movementTarget = taker.position;
  taker.velocity = {.x = 0.0F, .y = 0.0F};
  // Anyone standing on the spot steps aside for the taker.
  for (auto& other : players)
  {
    if (!active(other) || &other == &taker)
    {
      continue;
    }
    const float dx = other.position.x - taker.position.x;
    const float dy = other.position.y - taker.position.y;
    const float gap = std::sqrt((dx * dx) + (dy * dy));
    if (gap >= MatchTuning::Player::MINIMUM_BODY_SEPARATION_METRES)
    {
      continue;
    }
    const float towardCentre =
        taker.position.y < pitch.atY(MatchTuning::Pitch::CENTRE) ? 1.0F : -1.0F;
    const Vector2F away = gap > EPSILON
                              ? Vector2F{.x = dx / gap, .y = dy / gap}
                              : Vector2F{.x = 0.0F, .y = towardCentre};
    const float push =
        MatchTuning::Player::MINIMUM_BODY_SEPARATION_METRES - gap;
    other.position.x = clampToPitchX(other.position.x + (away.x * push));
    other.position.y = clampToPitchY(other.position.y + (away.y * push));
  }
}

void MatchEngine::takeRestartKickAardvark(
    MatchPlayer& taker, const std::optional<RestartLineUp>& linedUp,
    MatchState restartState, bool userPass)
{
  if (linedUp ? linedUp->userAction != MatchInputAction::NONE : userPass)
  {
    const MatchInputAction action =
        linedUp && linedUp->userAction != MatchInputAction::NONE
            ? linedUp->userAction
            : controlInput.action;
    playControlledPass(taker, action);
    controlInput.action = MatchInputAction::NONE;
    controlActionRemaining = 0.0F;
    ++controlledActions[taker.isHomeTeam ? 0 : 1];
  }
  else if (linedUp)
  {
    playRestart(taker, linedUp->play);
  }
  else
  {
    takeSetPiece(taker, restartState);
  }
}

void MatchEngine::completeRestartAardvark()
{
  // Restart setup functions own placement and waiting; this function owns the
  // actual release. Preserve the restart state until the kick is executed:
  // passBall uses it for offside exemptions and set-piece classification.
  const MatchState restartState = state;
  MatchPlayer* taker = restartTaker();
  const bool userPass = userRestartPassRequested();
  // A Binturong body's taker lines the ball up first: he moves until it is
  // inside his comfort gap, out of his dead zone (restart lining-up).
  if ((taker != nullptr) && active(*taker) &&
      linesUpRestart(*taker, restartState) &&
      !lineUpRestart(*taker, restartState, userPass))
  {
    return;
  }
  const std::optional<RestartLineUp> linedUp = restartLineUp;
  restartTakerIndex.reset();
  restartLineUp.reset();
  if ((taker == nullptr) || !active(*taker))
  {
    clearPossession();
    ball.velocity = {.x = 0.0F, .y = 0.0F};
    ball.velocityZ = 0.0F;
    clearFlightState();
    restartIsSetPiece = false;
    state = MatchState::PLAYING;
    updateTeamPhases();
    return;
  }

  // The taker has walked to the spot; line him up exactly on the ball
  // (one who lined it up kicks it from where he stands).
  if (linedUp)
  {
    noteRestartKick(*taker, *linedUp, restartState);
  }
  if (restartState != MatchState::KICK_OFF && !linedUp)
  {
    taker->position = ball.position;
    taker->velocity = {.x = 0.0F, .y = 0.0F};
  }
  if (restartState == MatchState::PENALTY)
  {
    if (!linedUp)
    {
      ball.position = taker->position;
    }
    takeShot(*taker, MatchTuning::Shooting::PENALTY_XG);
    state = MatchState::PLAYING;
    restartIsSetPiece = false;
    updateTeamPhases();
    return;
  }

  // Corners, free kicks near goal and throw-ins in the attacking third open
  // a set-piece phase for the side taking them.
  if (const float restartDepth = taker->isHomeTeam
                                     ? pitch.fractionX(ball.position)
                                     : 1.0F - pitch.fractionX(ball.position);
      restartIsSetPiece ||
      (restartState == MatchState::THROW_IN &&
       restartDepth >= MatchTuning::Rules::HOME_FINAL_THIRD_START))
  {
    setPiecePhaseRemaining = MatchTuning::SetPiece::SET_PIECE_PHASE_SECONDS;
    setPieceHome = taker->isHomeTeam;
    setPieceBallInBox = false;
    setPieceBoxCleared = false;
  }
  takeRestartKickAardvark(*taker, linedUp, restartState, userPass);
  if (state == restartState)
  {
    state = MatchState::PLAYING;
  }
  restartIsSetPiece = false;
  updateTeamPhases();
}
