// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// The people round the touchline (touchline plan, stage 2): each side's subs
// and staff seated in its dugout, and its manager in his technical area.
// Their bodies are MatchPlayers, so they walk, get knocked, stumble and fall
// as players do (the Binturong body), and players run into them
// (collidePlayers). Only a side with the Binturong body has them. The match
// officials (stage 3) are bodies here too: the referee on his diagonal, his
// assistants along the touchlines, the fourth official between the
// technical areas. They referee nothing (the engine still decides).

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <utility>

#include "model/match_derived_stats.h"
#include "model/match_engine.h"
#include "model/match_engine_internal.h"
#include "model/match_ground.h"
#include "model/match_tuning.h"

using namespace MatchEngineInternal;

namespace
{
/** Facing the pitch from the bottom touchline (radians). */
constexpr float FACING_PITCH = -0.5F * std::numbers::pi_v<float>;

/** Which side of the lap (0 top, 1 right, 2 bottom, 3 left) is nearest to a
 * point inside its rectangle from `low` to `high`. */
int nearestLapSide(Vector2F p, Vector2F low, Vector2F high)
{
  const std::array<float, 4> gaps{std::abs(p.y - low.y), std::abs(high.x - p.x),
                                  std::abs(high.y - p.y),
                                  std::abs(p.x - low.x)};
  return static_cast<int>(std::ranges::min_element(gaps) - gaps.begin());
}

/**
 * The next point on the way from `at` to `goal` (metres, `goal` beside the
 * bottom touchline) round the pitch's edge, inside the boards: a lap of a
 * rectangle 2 m outside the touchlines and 3 m outside the goal lines
 * (clear of the nets), the shorter way round.
 */
Vector2F roundThePitch(const MatchPitch& pitch, Vector2F at, Vector2F goal)
{
  constexpr float X0 = -3.0F;
  const float X1 = pitch.length + 3.0F;
  constexpr float Y0 = -2.0F;
  const float Y1 = pitch.width + 2.0F;
  // Where along the lap (clockwise from the top-left corner: top, right,
  // bottom, left), from the nearest point on it.
  const auto along = [&](Vector2F p)
  {
    const float x = std::clamp(p.x, X0, X1);
    const float y = std::clamp(p.y, Y0, Y1);
    const int side = nearestLapSide({.x = x, .y = y}, {.x = X0, .y = Y0},
                                    {.x = X1, .y = Y1});
    const float top = X1 - X0;
    const float right = Y1 - Y0;
    switch (side)
    {
      case 0:
        return x - X0;
      case 1:
        return top + (y - Y0);
      case 2:
        return top + right + (X1 - x);
      default:
        return (2.0F * top) + right + (Y1 - y);
    }
  };
  const float lap = 2.0F * ((X1 - X0) + (Y1 - Y0));
  const std::array<std::pair<float, Vector2F>, 4> corners{{
      {0.0F, {.x = X0, .y = Y0}},
      {X1 - X0, {.x = X1, .y = Y0}},
      {(X1 - X0) + (Y1 - Y0), {.x = X1, .y = Y1}},
      {(2.0F * (X1 - X0)) + (Y1 - Y0), {.x = X0, .y = Y1}},
  }};
  const float from = along(at);
  const float to = along(goal);
  float ahead = to - from;
  if (ahead < 0.0F)
  {
    ahead += lap;
  }
  const bool clockwise = ahead <= 0.5F * lap;
  // The first corner between him and the goal that way, else the goal.
  float best = lap;
  Vector2F next = goal;
  for (const auto& [where, corner] : corners)
  {
    float gap = clockwise ? where - from : from - where;
    if (gap < 0.0F)
    {
      gap += lap;
    }
    const float total = clockwise ? ahead : lap - ahead;
    if (gap > 0.05F && gap < total && gap < best)
    {
      best = gap;
      next = corner;
    }
  }
  // Out to the lap first if he is still on the pitch side of it.
  if (at.x > X0 + 0.5F && at.x < X1 - 0.5F && at.y > Y0 + 0.5F &&
      at.y < Y1 - 0.5F)
  {
    const float x = std::clamp(at.x, X0, X1);
    const float y = std::clamp(at.y, Y0, Y1);
    const std::array<std::pair<float, Vector2F>, 4> outs{{
        {std::abs(y - Y0), {.x = x, .y = Y0}},
        {std::abs(X1 - x), {.x = X1, .y = y}},
        {std::abs(Y1 - y), {.x = x, .y = Y1}},
        {std::abs(x - X0), {.x = X0, .y = y}},
    }};
    const auto [outGap, outSpot] =
        std::ranges::min(outs, {}, &std::pair<float, Vector2F>::first);
    // Already near the goal along the bottom: straight to it.
    if (std::hypot(goal.x - at.x, goal.y - at.y) > 3.0F && outGap > 0.5F)
    {
      return outSpot;
    }
  }
  return next;
}

/** Turns his body toward `angle` at his turn rate. */
void turnToward(MatchPlayer& body, float angle, float dt)
{
  constexpr float PI = std::numbers::pi_v<float>;
  float difference = angle - body.facingAngle;
  while (difference > PI)
  {
    difference -= 2.0F * PI;
  }
  while (difference < -PI)
  {
    difference += 2.0F * PI;
  }
  body.targetAngle = angle;
  body.facingAngle +=
      std::clamp(difference, -body.turnRate * dt, body.turnRate * dt);
  if (body.facingAngle > PI)
  {
    body.facingAngle -= 2.0F * PI;
  }
  else if (body.facingAngle < -PI)
  {
    body.facingAngle += 2.0F * PI;
  }
}

/** Where a role's body goes on a side's touchline: the manager at his spot,
 * the others on the next of the `seats` along the bench; nothing when the
 * bench is full. */
std::optional<Vector2F> dugoutPlace(const MatchGround::Layout& ground,
                                    bool home, TouchlineRole role, int& seats)
{
  using T = MatchTuning::TouchlinePeople;
  const MatchGround::Rect& dugout = ground.dugouts[home ? 0 : 1];
  // Along the bench from the dugout's halfway end, backs to the stand.
  const float end = home ? dugout.x1 : dugout.x0;
  const float inward = home ? -1.0F : 1.0F;
  if (role == TouchlineRole::MANAGER)
  {
    return Vector2F{.x = end + (inward * T::FIRST_SEAT_METRES),
                    .y = dugout.y0 - T::MANAGER_SPOT_OUT_METRES};
  }
  const float seatY = ground.standY - MatchTuning::Body::RADIUS_METRES;
  const Vector2F at{.x = end + (inward * (T::FIRST_SEAT_METRES +
                                          T::SEAT_SPACING_METRES *
                                              static_cast<float>(seats++))),
                    .y = seatY};
  // A full bench: nobody beyond its far end.
  if (at.x < dugout.x0 || at.x > dugout.x1)
  {
    return std::nullopt;
  }
  return at;
}

/** A body knocked about moves as a player's does. */
template <typename Fall, typename Stumble, typename Coast>
void stepKnockedAbout(const MatchPlayer& body, const Fall& fall,
                      const Stumble& stumble, const Coast& coast)
{
  if (body.fallen)
  {
    fall();
  }
  else if (body.stumbleSeconds > 0.0F)
  {
    stumble();
  }
  else
  {
    coast();
  }
}

/** One step of a walk-out or walk-off, to `goal` through the tunnel. */
template <typename Route, typename Drive>
void stepWalk(MatchPlayer& body, TouchlinePerson& person, Vector2F goal,
              float dt, const Route& route, const Drive& drive)
{
  using T = MatchTuning::TouchlinePeople;
  person.seated = false;
  const Vector2F at = asVector(body.position);
  const Vector2F next = route(at, goal);
  const Vector2F way{.x = next.x - at.x, .y = next.y - at.y};
  const float gap = std::hypot(way.x, way.y);
  const bool lastLeg = next.x == goal.x && next.y == goal.y;
  if (lastLeg && gap <= MatchTuning::WalkOut::ARRIVED_METRES)
  {
    // There: facing the dugouts' stand (the line-up).
    drive(body, {.x = 0.0F, .y = 0.0F}, 0.0F);
    turnToward(body, -FACING_PITCH, dt);
    return;
  }
  const float speed =
      std::min(T::WALK_SPEED, lastLeg ? gap * 2.0F : T::WALK_SPEED);
  body.movementTarget = asPoint(next);
  drive(body, {.x = way.x / gap * speed, .y = way.y / gap * speed}, speed);
}

/** The walk round the pitch's edge ends once near the point in `front`. */
void finishWalkingRound(TouchlinePerson& person, Vector2F at, Vector2F front)
{
  if (std::hypot(front.x - at.x, front.y - at.y) <= 1.5F)
  {
    person.walkingRound = false;
  }
}

/** One step of a sent-off player's way to the tunnel. */
template <typename Route, typename Drive>
void stepSentOff(MatchPlayer& body, TouchlinePerson& person,
                 const MatchPitch& pitch, const Route& route,
                 const Drive& drive)
{
  using T = MatchTuning::TouchlinePeople;
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  const MatchGround::Layout& G = pitch.ground;
  const Vector2F at = asVector(body.position);
  const bool on = at.x > -R && at.x < pitch.length + R && at.y > -R &&
                  at.y < pitch.width + R;
  const Vector2F front{.x = G.halfway, .y = pitch.width + 1.5F};
  if (!on && person.walkingRound)
  {
    finishWalkingRound(person, at, front);
  }
  const float file = body.isHomeTeam ? -1.0F : 1.0F;
  const Vector2F tunnel{
      .x = G.halfway + (file * MatchTuning::WalkOut::FILE_METRES),
      .y = G.standY + MatchTuning::WalkOut::WAIT_METRES};
  Vector2F next{};
  if (on && person.walkingRound)
  {
    next = asVector(person.seat);
  }
  else if (person.walkingRound)
  {
    next = roundThePitch(pitch, at, front);
  }
  else
  {
    next = route(at, tunnel);
  }
  const Vector2F way{.x = next.x - at.x, .y = next.y - at.y};
  const float gap = std::max(std::hypot(way.x, way.y), 1e-4F);
  body.movementTarget = asPoint(next);
  drive(body,
        {.x = way.x / gap * T::WALK_SPEED, .y = way.y / gap * T::WALK_SPEED},
        T::WALK_SPEED);
}

/** Moves a manager's spot with the play: level with it along his technical
 * area, up at its front edge while the ball is near it or just after his
 * side's shout, else a little in front of his dugout. */
void followPlay(TouchlinePerson& person, const MatchGround::Rect& area,
                const MatchGround::Rect& dugout, Vector2F ballAt, bool playing,
                float shoutRemaining)
{
  using T = MatchTuning::TouchlinePeople;
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  const float dx = std::max({area.x0 - ballAt.x, 0.0F, ballAt.x - area.x1});
  const float dy = std::max(area.y0 - ballAt.y, 0.0F);
  const bool forward =
      (playing && std::hypot(dx, dy) <= T::MANAGER_BALL_NEAR_METRES) ||
      shoutRemaining > MatchTuning::Touchline::SHOUT_DURATION_SECONDS -
                           T::MANAGER_SHOUT_SECONDS;
  const Vector2F spot = asVector(person.seat);
  const float y =
      forward ? area.y0 + R : dugout.y0 - T::MANAGER_SPOT_OUT_METRES;
  const float x = std::clamp(ballAt.x, area.x0 + R, area.x1 - R);
  person.seat = asPoint(
      {.x = std::abs(x - spot.x) >= T::MANAGER_FOLLOW_METRES ? x : spot.x,
       .y = y});
}

/** The next point on a walk to or from a dugout, `routed` being the way to
 * `goal` through the tunnel. */
Vector2F dugoutTarget(const MatchGround::Rect& dugout, Vector2F at,
                      Vector2F goal, Vector2F routed, bool goalInDugout)
{
  using T = MatchTuning::TouchlinePeople;
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  // Beside a dugout's open end: clear of its front, and of the boards'
  // end at the edge of the technical area, 1 m further out.
  constexpr float END_CLEAR = R + 0.05F;
  if (routed.x != goal.x || routed.y != goal.y)
  {
    return routed;
  }
  const float middleY = 0.5F * (dugout.y0 + dugout.y1);
  const bool inDugout =
      at.x > dugout.x0 && at.x < dugout.x1 && at.y > dugout.y0;
  const auto nearerEnd = [&]() -> Vector2F
  {
    const bool nearLeft =
        std::abs(at.x - dugout.x0) < std::abs(at.x - dugout.x1);
    return {.x = nearLeft ? dugout.x0 - END_CLEAR : dugout.x1 + END_CLEAR,
            .y = middleY};
  };
  if (goalInDugout)
  {
    return !inDugout && std::abs(at.y - middleY) > 2.0F * T::ARRIVED_METRES
               ? nearerEnd()
               : routed;
  }
  if (inDugout && std::abs(at.y - middleY) > 0.3F)
  {
    // Out along the bench to the nearer open end first.
    return {.x = std::clamp(at.x, dugout.x0 + 0.5F, dugout.x1 - 0.5F),
            .y = middleY};
  }
  if (inDugout)
  {
    return nearerEnd();
  }
  if (at.y > dugout.y0 - 0.2F && at.x > dugout.x0 - 2.0F * R - 0.5F &&
      at.x < dugout.x1 + 2.0F * R + 0.5F)
  {
    // Out of its end, beside it: forward, clear of its front, first.
    return {.x = at.x < 0.5F * (dugout.x0 + dugout.x1) ? dugout.x0 - END_CLEAR
                                                       : dugout.x1 + END_CLEAR,
            .y = dugout.y0 - 1.5F};
  }
  return routed;
}

/** At the end of his walk: the manager watches the ball, a sub coming on
 * faces the pitch, anyone else sits down. */
void settleAtGoal(MatchPlayer& body, TouchlinePerson& person, bool manager,
                  bool comingOnNow, PitchPoint ball, float dt)
{
  body.velocity = {.x = 0.0F, .y = 0.0F};
  if (manager)
  {
    turnToward(body,
               std::atan2(ball.y - body.position.y, ball.x - body.position.x),
               dt);
  }
  else if (comingOnNow)
  {
    turnToward(body, FACING_PITCH, dt);
  }
  else
  {
    person.seated = true;
  }
}

/** `spot` kept inside the lines, where an official stands. */
Vector2F insideLines(const MatchPitch& pitch, Vector2F spot)
{
  using O = MatchTuning::Officials;
  return {.x = std::clamp(spot.x, O::INSIDE_LINES_METRES,
                          pitch.length - O::INSIDE_LINES_METRES),
          .y = std::clamp(spot.y, O::INSIDE_LINES_METRES,
                          pitch.width - O::INSIDE_LINES_METRES)};
}

/** An assistant referee's spot on the top or the bottom touchline. */
template <typename Players>
Vector2F assistantSpot(const MatchPitch& pitch, const Players& players,
                       MatchState state, bool top, Vector2F ballAt,
                       Vector2F restartAt)
{
  using O = MatchTuning::Officials;
  using P = MatchTuning::Pitch;
  const MatchGround::Layout& G = pitch.ground;
  const float CENTRE_Y = 0.5F * pitch.width;
  // His half: the top one the left (the home side defends it: home
  // attacks +x), the bottom one the right.
  if (state == MatchState::PENALTY && (restartAt.x < G.halfway) == top)
  {
    // A penalty in his half: on the goal line where the area meets it.
    return {.x = top ? 0.0F : pitch.length,
            .y = CENTRE_Y +
                 ((top ? -1.0F : 1.0F) * P::PENALTY_AREA_HALF_WIDTH_METRES)};
  }
  // Level with the second-last defender, or the ball if it is nearer his
  // goal line; never out of his half.
  float last = top ? pitch.length : 0.0F;
  float secondLast = last;
  for (const MatchPlayer& player : players)
  {
    if (!active(player) || player.isHomeTeam != top)
    {
      continue;
    }
    const float x = player.position.x;
    if (top ? x < last : x > last)
    {
      secondLast = last;
      last = x;
    }
    else if (top ? x < secondLast : x > secondLast)
    {
      secondLast = x;
    }
  }
  const float level =
      top ? std::min(secondLast, ballAt.x) : std::max(secondLast, ballAt.x);
  const float x = top ? std::clamp(level, 0.0F, G.halfway)
                      : std::clamp(level, G.halfway, pitch.length);
  // A throw-in on his touchline near him (within the clearance he keeps
  // from players): behind the thrower, not beside him.
  const bool throwInNearHim = state == MatchState::THROW_IN &&
                              (restartAt.y < CENTRE_Y) == top &&
                              std::abs(x - restartAt.x) <= O::CLEARANCE_METRES;
  const float out = throwInNearHim
                        ? MatchTuning::DeadBall::THROW_IN_STAND_BEHIND_METRES +
                              O::ASSISTANT_BEHIND_THROWER_METRES
                        : O::ASSISTANT_OUT_METRES;
  return {.x = x, .y = top ? -out : pitch.width + out};
}

/** The height of the referee's diagonal at `x` along the pitch. */
float diagonalY(const MatchPitch& pitch, float x)
{
  using O = MatchTuning::Officials;
  const float x0 = O::DIAGONAL_END_X_METRES;
  const float x1 = pitch.length - O::DIAGONAL_END_X_METRES;
  const float share = std::clamp((x - x0) / (x1 - x0), 0.0F, 1.0F);
  const float low = pitch.width - O::DIAGONAL_END_Y_METRES;
  return low + ((O::DIAGONAL_END_Y_METRES - low) * share);
}

Vector2F rotate(Vector2F v, float angle)
{
  return {.x = (v.x * std::cos(angle)) - (v.y * std::sin(angle)),
          .y = (v.x * std::sin(angle)) + (v.y * std::cos(angle))};
}

/** To the side of a free kick, where the referee sees the wall: of the two,
 * the one with more pitch round it. */
Vector2F freeKickSpot(const MatchPitch& pitch, const MatchPlayer* taker,
                      Vector2F restartAt)
{
  using O = MatchTuning::Officials;
  const float CENTRE_Y = 0.5F * pitch.width;
  const Vector2F goal{.x = taker && taker->isHomeTeam ? pitch.length : 0.0F,
                      .y = CENTRE_Y};
  Vector2F toGoal{.x = goal.x - restartAt.x, .y = goal.y - restartAt.y};
  const float gap = std::max(std::hypot(toGoal.x, toGoal.y), 1e-3F);
  toGoal = {.x = toGoal.x / gap * O::FREE_KICK_METRES,
            .y = toGoal.y / gap * O::FREE_KICK_METRES};
  const Vector2F a = rotate(toGoal, O::FREE_KICK_ANGLE_RADIANS);
  const Vector2F b = rotate(toGoal, -O::FREE_KICK_ANGLE_RADIANS);
  const Vector2F one{.x = restartAt.x + a.x, .y = restartAt.y + a.y};
  const Vector2F two{.x = restartAt.x + b.x, .y = restartAt.y + b.y};
  return insideLines(
      pitch,
      std::abs(one.y - CENTRE_Y) <= std::abs(two.y - CENTRE_Y) ? one : two);
}

/** Outside the area by the end of the arc (user): a clear view of the
 * kicker, the defenders and the attackers. The end he is nearer. */
Vector2F penaltySpot(const MatchPitch& pitch, Vector2F at, Vector2F restartAt)
{
  using O = MatchTuning::Officials;
  using P = MatchTuning::Pitch;
  const float CENTRE_Y = 0.5F * pitch.width;
  const float goalX = restartAt.x < pitch.ground.halfway ? 0.0F : pitch.length;
  const float outward = goalX == 0.0F ? 1.0F : -1.0F;
  const float areaDepth = P::PENALTY_AREA_DEPTH_METRES;
  const float spotDepth = P::PENALTY_SPOT_METRES;
  const float arc = MatchTuning::Timing::KICK_OPPONENT_DISTANCE_METRES;
  const float arcEnd = std::sqrt(std::max(
      (arc * arc) - ((areaDepth - spotDepth) * (areaDepth - spotDepth)), 0.0F));
  const float side = at.y < CENTRE_Y ? -1.0F : 1.0F;
  return {.x = goalX + (outward * (areaDepth + O::PENALTY_BEYOND_AREA_METRES)),
          .y = CENTRE_Y + (side * (arcEnd + O::PENALTY_BEYOND_ARC_METRES))};
}

/** In play: on the referee's diagonal by the ball, 15-25 m from it. */
Vector2F openPlaySpot(const MatchPitch& pitch, Vector2F ballAt)
{
  using O = MatchTuning::Officials;
  const float x0 = O::DIAGONAL_END_X_METRES;
  const float x1 = pitch.length - O::DIAGONAL_END_X_METRES;
  const Vector2F onLine{.x = std::clamp(ballAt.x, x0, x1),
                        .y = diagonalY(pitch, ballAt.x)};
  Vector2F away{.x = onLine.x - ballAt.x, .y = onLine.y - ballAt.y};
  float apart = std::hypot(away.x, away.y);
  if (apart < 1e-3F)
  {
    // On the diagonal itself: away from the assistant on that half.
    away = {.x = 0.0F, .y = ballAt.x < pitch.ground.halfway ? 1.0F : -1.0F};
    apart = 1.0F;
  }
  const float keep = std::clamp(apart, O::NEAREST_TO_BALL_METRES,
                                O::FURTHEST_FROM_BALL_METRES);
  return insideLines(pitch, {.x = ballAt.x + (away.x / apart * keep),
                             .y = ballAt.y + (away.y / apart * keep)});
}

/** The referee's usual spot for the state of play (on his diagonal: play
 * between him and the assistant on that half); nothing when he stays where
 * he is. */
std::optional<Vector2F> refereeSpot(const MatchPitch& pitch, MatchState state,
                                    const MatchPlayer* taker, Vector2F at,
                                    Vector2F ballAt, Vector2F restartAt)
{
  using O = MatchTuning::Officials;
  const MatchGround::Layout& G = pitch.ground;
  const float CENTRE_Y = 0.5F * pitch.width;
  using enum MatchState;
  switch (state)
  {
    case KICK_OFF:
    {
      // In the half of the side not kicking off (home's half is the left).
      const float into = !taker || taker->isHomeTeam ? 1.0F : -1.0F;
      return Vector2F{.x = G.halfway + (into * O::KICK_OFF_INTO_HALF_METRES),
                      .y = CENTRE_Y + O::KICK_OFF_BELOW_CENTRE_METRES};
    }
    case GOAL_KICK:
    {
      const float into = taker && !taker->isHomeTeam ? 1.0F : -1.0F;
      const float x = G.halfway + (into * O::GOAL_KICK_FROM_HALFWAY_METRES);
      return Vector2F{.x = x, .y = diagonalY(pitch, x)};
    }
    case CORNER_KICK:
    {
      const float goalX = restartAt.x < G.halfway ? 0.0F : pitch.length;
      const float inward = goalX == 0.0F ? 1.0F : -1.0F;
      const float across = restartAt.y < CENTRE_Y ? 1.0F : -1.0F;
      return insideLines(
          pitch, {.x = goalX + (inward * O::CORNER_OUT_METRES),
                  .y = CENTRE_Y + (across * (pitch.goal.halfWidth +
                                             O::CORNER_PAST_FAR_POST_METRES))});
    }
    case FREE_KICK:
      return freeKickSpot(pitch, taker, restartAt);
    case PENALTY:
      return penaltySpot(pitch, at, restartAt);
    case GOAL:
      return Vector2F{.x = G.halfway,
                      .y = CENTRE_Y + O::GOAL_BELOW_CENTRE_METRES};
    case PLAYING:
    case THROW_IN:
      return openPlaySpot(pitch, ballAt);
    default:
      return std::nullopt;
  }
}

/** Out of the way (user): near his usual spot, where the nearest player is
 * furthest off, without dithering between near-equal spots. */
template <typename Players>
Vector2F clearestSpot(const MatchPitch& pitch, const Players& players,
                      Vector2F usual, Vector2F at)
{
  using O = MatchTuning::Officials;
  const auto clearance = [&](Vector2F spot)
  {
    float nearest = O::CLEAR_SPOT_METRES;
    for (const MatchPlayer& player : players)
    {
      if (!active(player))
      {
        continue;
      }
      const Vector2F them = asVector(player.position);
      nearest = std::min(nearest, std::hypot(them.x - spot.x, them.y - spot.y));
    }
    return nearest;
  };
  const auto score = [&](Vector2F spot)
  {
    return clearance(spot) -
           (O::CLEAR_SPOT_MOVE_COST *
            (std::hypot(spot.x - usual.x, spot.y - usual.y) +
             0.5F * std::hypot(spot.x - at.x, spot.y - at.y)));
  };
  Vector2F best = usual;
  float bestScore = score(best);
  constexpr int DIRECTIONS = 12;
  for (const float ring :
       {0.5F * O::CLEAR_SPOT_SEARCH_METRES, O::CLEAR_SPOT_SEARCH_METRES})
  {
    for (int step = 0; step < DIRECTIONS; ++step)
    {
      const float angle = 2.0F * std::numbers::pi_v<float> *
                          static_cast<float>(step) /
                          static_cast<float>(DIRECTIONS);
      const Vector2F spot =
          insideLines(pitch, {.x = usual.x + (ring * std::cos(angle)),
                              .y = usual.y + (ring * std::sin(angle))});
      const float value = score(spot);
      if (value > bestScore)
      {
        bestScore = value;
        best = spot;
      }
    }
  }
  // Where he is, if no worse: he stays put rather than shuffle.
  if (const Vector2F here = insideLines(pitch, at); score(here) >= bestScore)
  {
    best = here;
  }
  return best;
}

/** When a player first comes within the clearance of an official at `at`
 * going at `velocity` (the look-ahead and more if never; 0 if he already is
 * and they are not parting). */
template <typename Players>
float secondsToContact(const Players& players, Vector2F at, Vector2F velocity)
{
  using O = MatchTuning::Officials;
  float first = O::LOOK_AHEAD_SECONDS + 1.0F;
  for (const MatchPlayer& player : players)
  {
    if (!active(player))
    {
      continue;
    }
    const Vector2F them = asVector(player.position);
    const Vector2F rel{.x = them.x - at.x, .y = them.y - at.y};
    const Vector2F closing{.x = player.velocity.x - velocity.x,
                           .y = player.velocity.y - velocity.y};
    const float along = (rel.x * closing.x) + (rel.y * closing.y);
    if (along >= 0.0F)
    {
      continue;  // parting
    }
    const float c = (rel.x * rel.x) + (rel.y * rel.y) -
                    (O::CLEARANCE_METRES * O::CLEARANCE_METRES);
    if (c <= 0.0F)
    {
      first = 0.0F;
      continue;
    }
    const float a = (closing.x * closing.x) + (closing.y * closing.y);
    const float discriminant = (along * along) - (a * c);
    if (discriminant < 0.0F)
    {
      continue;  // passes clear
    }
    first = std::min(first, (-along - std::sqrt(discriminant)) / a);
  }
  return first;
}

/** Every official keeps out of the players' way (user). Of the speeds and
 * directions he could take, the nearest to `desired` that keeps everyone
 * (going on as they are) clear of him through the look-ahead; failing that,
 * the one that keeps them off longest. Nothing when `desired` is clear. */
template <typename Players>
std::optional<Vector2F> dodgeVelocity(const Players& players, Vector2F at,
                                      Vector2F desired, bool assistant,
                                      bool topLine)
{
  using O = MatchTuning::Officials;
  const auto cost = [&](Vector2F velocity)
  {
    const float when = secondsToContact(players, at, velocity);
    const float threat =
        when <= O::LOOK_AHEAD_SECONDS
            ? O::THREAT_COST * (O::LOOK_AHEAD_SECONDS + 1.0F - when)
            : 0.0F;
    return std::hypot(velocity.x - desired.x, velocity.y - desired.y) + threat;
  };
  Vector2F best = desired;
  float bestCost = cost(desired);
  if (!(secondsToContact(players, at, desired) <= O::LOOK_AHEAD_SECONDS))
  {
    return std::nullopt;
  }
  // An assistant keeps off the pitch: he steps along or back from his
  // touchline, never in over it.
  const float inward = topLine ? 1.0F : -1.0F;
  const auto consider = [&](Vector2F velocity)
  {
    if (assistant && velocity.y * inward > 0.0F)
    {
      return;
    }
    const float value = cost(velocity);
    if (value < bestCost)
    {
      bestCost = value;
      best = velocity;
    }
  };
  consider({.x = 0.0F, .y = 0.0F});
  constexpr int DIRECTIONS = 16;
  for (const float pace : O::DODGE_SPEEDS)
  {
    for (int step = 0; step < DIRECTIONS; ++step)
    {
      const float angle = 2.0F * std::numbers::pi_v<float> *
                          static_cast<float>(step) /
                          static_cast<float>(DIRECTIONS);
      consider({.x = pace * std::cos(angle), .y = pace * std::sin(angle)});
    }
  }
  return best;
}
}  // namespace

void MatchEngine::setUpTouchline()
{
  using T = MatchTuning::TouchlinePeople;
  const MatchGround::Layout& G = pitch.ground;
  static_assert(T::STAND_IN_ATTRIBUTE == MatchTuning::Player::DEFAULT_ATTRIBUTE,
                "staff (no player) load the stand-in stats");
  touchlineSetUp = true;
  touchlineBodies.clear();
  touchlinePeople.clear();
  // A training pitch has no touchline, dugouts or officials round it; only
  // a coach who serves balls in, when its Laws restart play that way.
  const bool training = pitch.surface == PitchSurface::TRAINING;
  if (training && restartsByServe())
  {
    MatchPlayer& body = touchlineBodies.emplace_back();
    body.onPitch = false;
    loadAttributes(body, nullptr);
    body.position = pitch.serveStation;
    body.movementTarget = body.position;
    body.tacticalTarget = body.position;
    const Vector2F inward = serveInward();
    body.facingAngle = std::atan2(inward.y, inward.x);
    body.targetAngle = body.facingAngle;
    TouchlinePerson& person = touchlinePeople.emplace_back();
    person.role = TouchlineRole::SERVER;
    person.seat = body.position;
  }
  for (const bool home : {true, false})
  {
    if (training || bodyOf(home) != BodyId::BINTURONG)
    {
      continue;
    }
    int seats = 0;
    const auto add = [&](TouchlineRole role, const Player* player)
    {
      const std::optional<Vector2F> at = dugoutPlace(G, home, role, seats);
      if (!at)
      {
        return;
      }
      MatchPlayer& body = touchlineBodies.emplace_back();
      body.player = player;
      body.isHomeTeam = home;
      body.onPitch = false;
      // A sub's own stats; staff, the stand-ins (every stat 50).
      loadAttributes(body, player);
      body.position = asPoint(*at);
      body.movementTarget = body.position;
      body.tacticalTarget = body.position;
      body.facingAngle = FACING_PITCH;
      body.targetAngle = FACING_PITCH;
      TouchlinePerson& person = touchlinePeople.emplace_back();
      person.role = role;
      person.seat = body.position;
      person.seated = role != TouchlineRole::MANAGER;
    };
    add(TouchlineRole::ASSISTANT, nullptr);
    add(TouchlineRole::GOALKEEPER_COACH, nullptr);
    add(TouchlineRole::PHYSIO, nullptr);
    for (const Player* sub : home ? homeBench : awayBench)
    {
      add(TouchlineRole::SUBSTITUTE, sub);
    }
    add(TouchlineRole::MANAGER, nullptr);
  }
  // The officials (stage 3), with either side on the Binturong body: the
  // stand-ins, the referee and his assistants reaching their top speed.
  if (!training &&
      (bodyOf(true) == BodyId::BINTURONG || bodyOf(false) == BodyId::BINTURONG))
  {
    const auto addOfficial = [this](TouchlineRole role, bool topLine)
    {
      MatchPlayer& body = touchlineBodies.emplace_back();
      body.onPitch = false;
      loadAttributes(body, nullptr);
      if (role != TouchlineRole::FOURTH_OFFICIAL)
      {
        body.maxSpeed = MatchTuning::Officials::TOP_SPEED;
      }
      TouchlinePerson& person = touchlinePeople.emplace_back();
      person.role = role;
      person.topLine = topLine;
      // On their spots for the kick-off (the teams are placed too, until
      // they walk out: stage 4).
      body.position = asPoint(officialSpot(body, person));
      body.movementTarget = body.position;
      body.tacticalTarget = body.position;
      person.seat = body.position;
      body.facingAngle = topLine ? -FACING_PITCH : FACING_PITCH;
      body.targetAngle = body.facingAngle;
    };
    addOfficial(TouchlineRole::REFEREE, false);
    addOfficial(TouchlineRole::ASSISTANT_REFEREE, true);
    addOfficial(TouchlineRole::ASSISTANT_REFEREE, false);
    addOfficial(TouchlineRole::FOURTH_OFFICIAL, false);
  }
  previousTouchlinePositions.clear();
  previousTouchlineFacingAngles.clear();
  touchlineStepStart.clear();
  for (const MatchPlayer& body : touchlineBodies)
  {
    previousTouchlinePositions.push_back(body.position);
    previousTouchlineFacingAngles.push_back(body.facingAngle);
    touchlineStepStart.push_back(body.position);
  }
}

void MatchEngine::updateTouchline(float dt)
{
  const Vector2F ballAt = asVector(ball.position);
  for (std::size_t index = 0; index < touchlineBodies.size(); ++index)
  {
    updateTouchlinePerson(index, ballAt, dt);
  }
}

void MatchEngine::updateTouchlinePerson(std::size_t index, Vector2F ballAt,
                                        float dt)
{
  using T = MatchTuning::TouchlinePeople;
  const auto route = [this](Vector2F at, Vector2F goal)
  { return routeViaTunnel(at, goal); };
  const auto drive =
      [this, dt](MatchPlayer& body, Vector2F desired, float speed)
  {
    moveControlledBinturong(body, desired, speed, T::WALK_SPEED, 0.0F, dt,
                            nullptr);
  };
  MatchPlayer& body = touchlineBodies[index];
  TouchlinePerson& person = touchlinePeople[index];
  // Knocked about: as a player is, off his seat.
  if (body.fallen || body.stumbleSeconds > 0.0F || body.collisionPause > 0.0F)
  {
    person.seated = false;
    stepKnockedAbout(
        body, [this, &body, &dt] { fallenBinturong(body, dt); },
        [this, &body, &dt] { stumbleBinturong(body, dt); },
        [this, &body, &dt] { coastBinturong(body, dt); });
    return;
  }

  // A walk-out or walk-off (stage 4): waiting in the tunnel, or walking
  // to where it has him (through the tunnel); else his usual place.
  const auto [waits, walkTarget] =
      walk.phase != WalkPhase::NONE
          ? touchlineWalk(index)
          : std::pair<bool, std::optional<Vector2F>>{};
  if (waits)
  {
    body.velocity = {.x = 0.0F, .y = 0.0F};
    return;
  }
  if (walkTarget)
  {
    stepWalk(body, person, *walkTarget, dt, route, drive);
    return;
  }

  // Sent off (stage 6): off at the nearest point of the boundary (his
  // `seat`), round the pitch's edge to the tunnel, through the gap in the
  // boards, and in he stays.
  if (person.role == TouchlineRole::SENT_OFF)
  {
    if (deepInTunnel(body.position))
    {
      body.velocity = {.x = 0.0F, .y = 0.0F};
      return;
    }
    stepSentOff(body, person, pitch, route, drive);
    return;
  }

  if (person.role == TouchlineRole::SERVER)
  {
    updateServer(body, person, dt);
    return;
  }

  if (isOfficial(person.role))
  {
    const Vector2F spot = officialSpot(body, person);
    person.seat = asPoint(spot);
    moveOfficial(body, person, routeViaTunnel(asVector(body.position), spot),
                 dt);
    return;
  }

  updateTeamArea(body, person, ballAt, dt);
}

void MatchEngine::updateTeamArea(MatchPlayer& body, TouchlinePerson& person,
                                 Vector2F ballAt, float dt)
{
  using T = MatchTuning::TouchlinePeople;
  const MatchGround::Layout& G = pitch.ground;
  const std::size_t side = body.isHomeTeam ? 0 : 1;
  const auto drive =
      [this, dt](MatchPlayer& walker, Vector2F desired, float speed)
  {
    moveControlledBinturong(walker, desired, speed, T::WALK_SPEED, 0.0F, dt,
                            nullptr);
  };
  const bool manager = person.role == TouchlineRole::MANAGER;
  if (manager)
  {
    followPlay(person, G.technicalAreas[side], G.dugouts[side], ballAt,
               state == MatchState::PLAYING, shouts[side].remainingSeconds);
  }
  // A sub coming on (stage 5): up from the bench to wait on the touchline.
  const bool comingOnNow = person.role == TouchlineRole::SUBSTITUTE &&
                           (comingOn(body.player) != nullptr);
  if (comingOnNow)
  {
    person.seated = false;
  }
  else if (!manager && person.seated)
  {
    body.velocity = {.x = 0.0F, .y = 0.0F};
    turnToward(body, FACING_PITCH, dt);
    return;
  }

  // To his seat (into the dugout by its nearer open end when he is out
  // in front of it), his spot, or where he waits to come on; out of the
  // dugout the same way; round the pitch's edge when just substituted.
  const Vector2F at = asVector(body.position);
  const Vector2F goal = comingOnNow
                            ? substituteWaitSpot(body.isHomeTeam, body.player)
                            : asVector(person.seat);
  const MatchGround::Rect& area = G.technicalAreas[side];
  // Round the pitch's edge (inside the boards) to the front of his
  // technical area; from there to his seat.
  const Vector2F front{.x = 0.5F * (area.x0 + area.x1),
                       .y = pitch.width + 1.5F};
  if (person.walkingRound)
  {
    finishWalkingRound(person, at, front);
  }
  Vector2F target = routeViaTunnel(at, goal);
  if (person.walkingRound)
  {
    target = roundThePitch(pitch, at, front);
  }
  else
  {
    target = dugoutTarget(G.dugouts[side], at, goal, target,
                          !manager && !comingOnNow);
  }
  const Vector2F way{.x = target.x - at.x, .y = target.y - at.y};
  const float gap = std::hypot(way.x, way.y);
  const bool home = target.x == goal.x && target.y == goal.y;
  if (home && gap <= T::ARRIVED_METRES)
  {
    settleAtGoal(body, person, manager, comingOnNow, ball.position, dt);
    return;
  }
  // A walk, easing in to stop on it.
  const float speed =
      std::min(T::WALK_SPEED, home ? gap * 2.0F : T::WALK_SPEED);
  const Vector2F desired{.x = way.x / gap * speed, .y = way.y / gap * speed};
  body.movementTarget = asPoint(target);
  drive(body, desired, speed);
}

Vector2F MatchEngine::officialSpot(const MatchPlayer& body,
                                   const TouchlinePerson& person)
{
  const MatchGround::Layout& G = pitch.ground;
  const Vector2F at = asVector(body.position);
  const Vector2F ballAt = asVector(ball.position);
  const Vector2F restartAt =
      asVector(deadBall.active ? deadBall.spot : ball.position);
  const MatchPlayer* taker = restartTaker();

  if (person.role == TouchlineRole::FOURTH_OFFICIAL)
  {
    return {.x = G.fourthOfficialX, .y = G.fourthOfficialY};
  }

  if (person.role == TouchlineRole::ASSISTANT_REFEREE)
  {
    return assistantSpot(pitch, players, state, person.topLine, ballAt,
                         restartAt);
  }

  // The referee.
  const std::optional<Vector2F> usual =
      refereeSpot(pitch, state, taker, at, ballAt, restartAt);
  if (!usual)
  {
    return at;
  }
  return clearestSpot(pitch, players, *usual, at);
}

void MatchEngine::moveOfficial(MatchPlayer& body, const TouchlinePerson& person,
                               Vector2F spot, float dt)
{
  using O = MatchTuning::Officials;
  const bool referee = person.role == TouchlineRole::REFEREE;
  const bool assistant = person.role == TouchlineRole::ASSISTANT_REFEREE;
  const float topSpeed = person.role == TouchlineRole::FOURTH_OFFICIAL
                             ? MatchTuning::TouchlinePeople::WALK_SPEED
                             : O::TOP_SPEED;
  // The referee watches the ball; the others face the pitch.
  float facing = person.topLine ? -FACING_PITCH : FACING_PITCH;
  if (referee)
  {
    facing = std::atan2(ball.position.y - body.position.y,
                        ball.position.x - body.position.x);
  }
  const Vector2F at = asVector(body.position);
  const Vector2F way{.x = spot.x - at.x, .y = spot.y - at.y};
  const float gap = std::hypot(way.x, way.y);
  body.movementTarget = asPoint(spot);
  const bool there = gap <= O::DEAD_BAND_METRES;
  // As fast as lets him pull up on it.
  float speed =
      there ? 0.0F
            : std::min(topSpeed, std::sqrt(2.0F * O::ARRIVE_BRAKING * gap));
  Vector2F desired =
      there ? Vector2F{}
            : Vector2F{.x = way.x / gap * speed, .y = way.y / gap * speed};
  bool dodging = false;
  if (const std::optional<Vector2F> dodge =
          dodgeVelocity(players, at, desired, assistant, person.topLine))
  {
    dodging = true;
    desired = *dodge;
    speed = std::hypot(dodge->x, dodge->y);
  }
  if (there && !dodging)
  {
    // There: he pulls up and faces the play.
    moveControlledBinturong(body, {.x = 0.0F, .y = 0.0F}, 0.0F, topSpeed, 0.0F,
                            dt, nullptr);
    turnToward(body, facing, dt);
    return;
  }
  const float before = body.facingAngle;
  moveControlledBinturong(body, desired, speed, topSpeed, 0.0F, dt, nullptr);
  // An assistant side-steps along his line facing the pitch, unless he
  // has to sprint.
  if (assistant && speed < MatchTuning::Officials::TOP_SPEED * 0.5F)
  {
    body.facingAngle = before;
    turnToward(body, facing, dt);
  }
}

void MatchEngine::leaveTouchline(const Player* player)
{
  if (player == nullptr)
  {
    return;
  }
  for (std::size_t index = 0; index < touchlineBodies.size(); ++index)
  {
    if (touchlineBodies[index].player != player)
    {
      continue;
    }
    const auto at = static_cast<std::ptrdiff_t>(index);
    touchlineBodies.erase(touchlineBodies.begin() + at);
    touchlinePeople.erase(touchlinePeople.begin() + at);
    if (index < previousTouchlinePositions.size())
    {
      previousTouchlinePositions.erase(previousTouchlinePositions.begin() + at);
    }
    if (index < previousTouchlineFacingAngles.size())
    {
      previousTouchlineFacingAngles.erase(
          previousTouchlineFacingAngles.begin() + at);
    }
    if (index < touchlineStepStart.size())
    {
      touchlineStepStart.erase(touchlineStepStart.begin() + at);
    }
    return;
  }
}

bool MatchEngine::onTouchline(const MatchPlayer& body) const
{
  return !touchlineBodies.empty() && &body >= touchlineBodies.data() &&
         &body < touchlineBodies.data() + touchlineBodies.size();
}

float MatchEngine::touchlineGetUpSeconds(const MatchPlayer& body) const
{
  // No ball to win: up once he has stopped, gingerly.
  using C = MatchTuning::Collision;
  return alongStatScale(body.derivedStat(DerivedStat::AGILITY),
                        C::GINGERLY_SECONDS_AT_AGILITY_1,
                        C::GINGERLY_SECONDS_AT_AGILITY_99);
}

void MatchEngine::updateServer(MatchPlayer& body, const TouchlinePerson& person,
                               float dt)
{
  using S = MatchTuning::Serve;
  using T = MatchTuning::TouchlinePeople;
  // His serve: a step in to the ball over its last moments, after a whistle
  // or at the end of a goal's stop; back to his station after it.
  const bool afterGoal = state == MatchState::GOAL && restartsByServe();
  const bool serving =
      (state == MatchState::SERVE && serveRemaining <= S::STEP_SECONDS) ||
      (afterGoal && goalCelebrationRemaining <= S::STEP_SECONDS);
  const bool centreRestart = pitch.laws.resetBetweenRestarts;
  const bool steppingIn =
      centreRestart ? state == MatchState::SERVE && centreServeElapsed > 0.0F
                    : serving;
  const Vector2F inward = serveInward();
  const float step = steppingIn ? S::STEP_METRES : 0.0F;
  const Vector2F spot{.x = person.seat.x + (inward.x * step),
                      .y = person.seat.y + (inward.y * step)};
  const Vector2F at = asVector(body.position);
  const Vector2F way{.x = spot.x - at.x, .y = spot.y - at.y};
  if (const float gap = std::hypot(way.x, way.y); gap > T::ARRIVED_METRES)
  {
    // Easing in to stop on it.
    const float speed = std::min(T::WALK_SPEED, gap * 2.0F);
    body.movementTarget = asPoint(spot);
    moveControlledBinturong(
        body, {.x = way.x / gap * speed, .y = way.y / gap * speed}, speed,
        T::WALK_SPEED, 0.0F, dt, nullptr);
  }
  else
  {
    body.velocity = {.x = 0.0F, .y = 0.0F};
  }
  // He watches the ball; waiting to serve, the player he serves to.
  PitchPoint look = ball.position;
  if (centreRestart && state == MatchState::SERVE)
  {
    look = pitch.at(0.5F, 0.5F);
  }
  else if (state == MatchState::SERVE || (afterGoal && serving))
  {
    const bool side = state == MatchState::SERVE
                          ? serveHome
                          : serveSideFor(!goalScoredByHome);
    if (const MatchPlayer* receiver = serveReceiverOn(side, serveStart()))
    {
      look = receiver->position;
    }
  }
  turnToward(
      body, std::atan2(look.y - body.position.y, look.x - body.position.x), dt);
}
