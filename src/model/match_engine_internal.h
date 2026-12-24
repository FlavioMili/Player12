// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

// Small helpers shared by the match engine's source files: the engine body
// (match_engine.cpp) and the brains (match_brain_*.cpp). Not part of the
// engine's interface; include only from those files.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <random>
#include <string_view>

#include "model/match_engine.h"
#include "model/match_ground.h"
#include "model/match_tuning.h"
#include "model/player.h"

// The kinematics kernel runs 8 players at a time where the processor
// supports it; every variant does the same IEEE arithmetic.
#if defined(__x86_64__) && defined(__linux__) && defined(__GNUC__)
#define FM_KERNEL_CLONES __attribute__((target_clones("avx2", "default")))
#else
#define FM_KERNEL_CLONES
#endif

namespace MatchEngineInternal
{
constexpr float EPSILON = 0.00001F;

constexpr float TWO_PI = 2.0F * std::numbers::pi_v<float>;
/** Share of the drag-free horizontal travel a lofted ball really covers. */
constexpr float AIR_TRAVEL_SHARE = 0.88F;
constexpr double HIGHLIGHT_LEAD =
    static_cast<double>(MatchTuning::Playback::HIGHLIGHT_LEAD_SECONDS);
constexpr double HIGHLIGHT_TAIL =
    static_cast<double>(MatchTuning::Playback::HIGHLIGHT_TAIL_SECONDS);
constexpr double HIGHLIGHT_MERGE_GAP =
    static_cast<double>(MatchTuning::Playback::MERGE_GAP_SECONDS);
constexpr double PREDICTION_HORIZON =
    static_cast<double>(MatchTuning::Playback::PREDICTION_HORIZON_SECONDS);
constexpr double STEP_SECONDS =
    static_cast<double>(MatchTuning::Timing::FIXED_STEP_SECONDS);
constexpr auto RUN_TIMING_EPOCH_STEPS =
    static_cast<std::uint32_t>(MatchTuning::Passing::RUN_TIMING_EPOCH_SECONDS /
                               MatchTuning::Timing::FIXED_STEP_SECONDS);

/** Where an angle between body and run (0 forward to pi backward) falls
 * among the eight directions (MatchTuning::Player::DIRECTION_*): the
 * direction below it (0-3), and how far on toward the next (0-1). */
struct DirectionMix
{
  std::size_t below = 0;
  float onward = 0.0F;
};
inline DirectionMix directionMix(float angle)
{
  constexpr float STEP = 0.25F * std::numbers::pi_v<float>;
  const float steps = std::clamp(angle / STEP, 0.0F, 4.0F);
  const std::size_t below =
      std::min<std::size_t>(static_cast<std::size_t>(steps), 3);
  return {.below = below, .onward = steps - static_cast<float>(below)};
}
/** A direction figure at a mix, blended between its two directions. */
template <typename Table>
inline float directionValue(const Table& table, DirectionMix mix)
{
  return static_cast<float>(table[mix.below]) +
         ((static_cast<float>(table[mix.below + 1]) -
           static_cast<float>(table[mix.below])) *
          mix.onward);
}

/** A spot kept on the pitch: where a player means to be, receive or put
 * the ball. */
inline float clampToPitchX(const MatchPitch& pitch, float x)
{
  return std::clamp(x, MatchTuning::Pitch::PLAYER_EDGE_END_METRES,
                    pitch.length - MatchTuning::Pitch::PLAYER_EDGE_END_METRES);
}
inline float clampToPitchY(const MatchPitch& pitch, float y)
{
  return std::clamp(y, MatchTuning::Pitch::PLAYER_EDGE_SIDE_METRES,
                    pitch.width - MatchTuning::Pitch::PLAYER_EDGE_SIDE_METRES);
}
inline PitchPoint clampToPitch(const MatchPitch& pitch, PitchPoint at)
{
  return PitchPoint{clampToPitchX(pitch, at.x), clampToPitchY(pitch, at.y)};
}

/** A body kept where it can physically be: inside the advertising boards. */
inline float clampToBoardsX(const MatchPitch& pitch, float x)
{
  return std::clamp(x, pitch.bodyMinX, pitch.bodyMaxX);
}
inline float clampToBoardsY(const MatchPitch& pitch, float y)
{
  return std::clamp(y, pitch.bodyMinY, pitch.bodyMaxY);
}
inline PitchPoint clampToBoards(const MatchPitch& pitch, PitchPoint at)
{
  return PitchPoint{clampToBoardsX(pitch, at.x), clampToBoardsY(pitch, at.y)};
}

/** A step's direction away from a point it must stay a radius off: along
 * its offset (dx, dy) from that point, else along where it started, else
 * the fallback. */
inline Vector2F awayFrom(float dx, float dy, float gap, float fromX,
                         float fromY, float fromGap, Vector2F fallback)
{
  if (gap > 1e-4F)
  {
    return {.x = dx / gap, .y = dy / gap};
  }
  if (fromGap > 1e-4F)
  {
    return {.x = fromX / fromGap, .y = fromY / fromGap};
  }
  return fallback;
}

/** A body at a goal frame, in its local metres: u behind the goal line, v
 * across from its centre, and which of them the frame moved. */
struct FrameSpot
{
  float u = 0.0F;
  float v = 0.0F;
  bool movedU = false;
  bool movedV = false;
};

/** Kept off the side nets (at v = -W and W), post to back net (depth D),
 * on the side it started on (v0). */
inline void keepOffSideNets(float W, float D, float v0, FrameSpot& at)
{
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  for (const float side : {-W, W})
  {
    if (at.u < 0.0F || at.u > D)
    {
      continue;
    }
    const float keep = v0 > side || (v0 == side && side > 0.0F) ? 1.0F : -1.0F;
    if ((at.v - side) * keep < R)
    {
      at.v = side + keep * R;
      at.movedV = true;
    }
  }
}

/** Kept off the back net, on the side it started on (u0). */
inline void keepOffBackNet(float W, float D, float u0, FrameSpot& at)
{
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  if (std::abs(at.v) <= W)
  {
    const float keep = u0 >= D ? 1.0F : -1.0F;
    if ((at.u - D) * keep < R)
    {
      at.u = D + keep * R;
      at.movedU = true;
    }
  }
}

/** Kept round the posts and the back corners. */
inline void keepRoundPosts(float W, float D, float u0, float v0, FrameSpot& at)
{
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  for (const float cornerU : {0.0F, D})
  {
    for (const float cornerV : {-W, W})
    {
      const float du = at.u - cornerU;
      const float dv = at.v - cornerV;
      const float gap = std::sqrt((du * du) + (dv * dv));
      if (gap >= R)
      {
        continue;
      }
      const float fromU = u0 - cornerU;
      const float fromV = v0 - cornerV;
      const float fromGap = std::sqrt((fromU * fromU) + (fromV * fromV));
      // On it: back out the way he came (or out of the goal).
      const Vector2F away =
          awayFrom(du, dv, gap, fromU, fromV, fromGap, {.x = -1.0F, .y = 0.0F});
      at.u = cornerU + away.x * R;
      at.v = cornerV + away.y * R;
      at.movedU = true;
      at.movedV = true;
    }
  }
}

/**
 * A body moving from `from` to `to` kept out of the goal frames: the posts,
 * side nets and back net are thin walls he cannot cross (the goal is open
 * at the front, under the bar), and he stays on the side of each he started
 * on, his footprint clear of it. An axis left alone is returned exactly.
 */
inline PitchPoint keepOutOfGoalFrames(const MatchPitch& pitch, PitchPoint from,
                                      PitchPoint to)
{
  using P = MatchTuning::Pitch;
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  const float W = pitch.goal.halfWidth + (0.5F * pitch.goal.post);
  const float D = pitch.goal.netDepth;
  // Local metres at the nearer goal: u behind its line, v across from its
  // centre.
  const bool right = to.x > pitch.atX(P::CENTRE);
  const float lineX = right ? pitch.length : 0.0F;
  const float behind = right ? 1.0F : -1.0F;
  const float u0 = (from.x - lineX) * behind;
  const float v0 = from.y - pitch.atY(P::CENTRE);
  const float u = (to.x - lineX) * behind;
  const float v = to.y - pitch.atY(P::CENTRE);
  // Nowhere near this frame, before or after: nothing to meet.
  if (std::max(u0, u) < -R || std::min(u0, u) > D + R ||
      std::min(v0, v) > W + R || std::max(v0, v) < -(W + R))
  {
    return to;
  }
  FrameSpot spot{.u = u, .v = v};
  keepOffSideNets(W, D, v0, spot);
  keepOffBackNet(W, D, u0, spot);
  keepRoundPosts(W, D, u0, v0, spot);
  return PitchPoint{spot.movedU ? lineX + (spot.u * behind) : to.x,
                    spot.movedV ? pitch.atY(P::CENTRE) + spot.v : to.y};
}

/**
 * A body's step from `from` to `to` (metres) kept off one thin upright wall
 * at `plane` across one axis (a wall along x when `alongX`), standing from
 * `low` to `high` along it: he stays on the side he started on, his
 * footprint clear of it, unless he passes beyond an end. Returns whether
 * it moved him.
 */
inline bool keepOffWall(bool alongX, float plane, float low, float high,
                        Vector2F from, Vector2F& to)
{
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  const float across0 = alongX ? from.y : from.x;
  float& across1 = alongX ? to.y : to.x;
  const float along0 = alongX ? from.x : from.y;
  const float along1 = alongX ? to.x : to.y;
  const float keep = across0 < plane ? -1.0F : 1.0F;
  const float face = plane + (keep * R);
  if ((across1 - face) * keep >= 0.0F)
  {
    return false;
  }
  // Where along the wall his path reaches its face (where he starts, if he
  // is already over it).
  const float span = across1 - across0;
  const float t = (across0 - face) * keep > 0.0F && std::abs(span) > 1e-6F
                      ? (face - across0) / span
                      : 0.0F;
  if (const float along = along0 + ((along1 - along0) * t);
      along < low || along > high)
  {
    return false;
  }
  across1 = face;
  return true;
}

/** A body's step to `to` (metres) kept off a wall's free end at `end`:
 * round it, his footprint clear. Returns whether it moved him. */
inline bool keepOffWallEnd(Vector2F end, Vector2F from, Vector2F& to)
{
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  const float dx = to.x - end.x;
  const float dy = to.y - end.y;
  const float gap = std::sqrt((dx * dx) + (dy * dy));
  if (gap >= R)
  {
    return false;
  }
  const float fromX = from.x - end.x;
  const float fromY = from.y - end.y;
  const float fromGap = std::sqrt((fromX * fromX) + (fromY * fromY));
  // On it: back out the way he came.
  const Vector2F away =
      awayFrom(dx, dy, gap, fromX, fromY, fromGap, {.x = 0.0F, .y = -1.0F});
  to = {.x = end.x + (away.x * R), .y = end.y + (away.y * R)};
  return true;
}

/**
 * A body moving from `from` to `to` (metres) kept where it can
 * physically be round the pitch (MatchGround): inside the stands' front
 * walls, off the boards, the dugout fronts and the tunnel walls. The gaps
 * in the boards let him through to the technical areas, the dugouts (at
 * their open ends) and down the tunnel. An axis left alone is returned
 * exactly.
 */
inline PitchPoint keepOffGround(const MatchPitch& pitch, PitchPoint from,
                                PitchPoint to)
{
  using P = MatchTuning::Pitch;
  const MatchGround::Layout& G = pitch.ground;
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  // A walled pitch: the walls, and nothing beyond them (no furniture). A
  // body stays on the side of the walls it is on: the players inside, a
  // coach at his station outside (a radius off them).
  if (pitch.edge == PitchEdge::WALLS)
  {
    if (from.x >= pitch.bodyMinX && from.x <= pitch.bodyMaxX &&
        from.y >= pitch.bodyMinY && from.y <= pitch.bodyMaxY)
    {
      return PitchPoint{std::clamp(to.x, pitch.bodyMinX, pitch.bodyMaxX),
                        std::clamp(to.y, pitch.bodyMinY, pitch.bodyMaxY)};
    }
    PitchPoint out = to;
    if (from.y > pitch.bodyMaxY)
    {
      out.y = std::max(out.y, pitch.width + R);
    }
    else if (from.y < pitch.bodyMinY)
    {
      out.y = std::min(out.y, -R);
    }
    else if (from.x > pitch.bodyMaxX)
    {
      out.x = std::max(out.x, pitch.length + R);
    }
    else
    {
      out.x = std::min(out.x, -R);
    }
    return out;
  }
  // Inside the boards, before and after: nothing to meet.
  if (const auto insideBoards =
          [&pitch](PitchPoint at)
      {
        return at.x >= pitch.bodyMinX && at.x <= pitch.bodyMaxX &&
               at.y >= pitch.bodyMinY && at.y <= pitch.bodyMaxY;
      };
      insideBoards(from) && insideBoards(to))
  {
    return to;
  }
  const Vector2F start{.x = from.x, .y = from.y};
  const Vector2F wanted{.x = to.x, .y = to.y};
  // The stands' front walls (and the tunnel's far end) all round.
  Vector2F end{
      .x = std::clamp(wanted.x, -P::STAND_END_METRES + R,
                      pitch.length + P::STAND_END_METRES - R),
      .y = std::clamp(wanted.y, -P::STAND_SIDE_METRES + R, G.tunnel.y1 - R)};
  bool moved = end.x != wanted.x || end.y != wanted.y;
  // The boards: whole along the top and the ends, open along the bottom.
  moved |= keepOffWall(true, -P::BOARDS_SIDE_METRES, -P::BOARDS_END_METRES,
                       pitch.length + P::BOARDS_END_METRES, start, end);
  for (const float plane :
       {-P::BOARDS_END_METRES, pitch.length + P::BOARDS_END_METRES})
  {
    moved |= keepOffWall(false, plane, -P::BOARDS_SIDE_METRES, G.boardsY, start,
                         end);
  }
  for (const MatchGround::Span& span : G.bottomBoards)
  {
    moved |= keepOffWall(true, G.boardsY, span.from, span.to, start, end);
    moved |= keepOffWallEnd({.x = span.from, .y = G.boardsY}, start, end);
    moved |= keepOffWallEnd({.x = span.to, .y = G.boardsY}, start, end);
  }
  // The dugouts' fronts (their backs are the stand wall).
  for (const MatchGround::Rect& dugout : G.dugouts)
  {
    moved |= keepOffWall(true, dugout.y0, dugout.x0, dugout.x1, start, end);
    moved |= keepOffWallEnd({.x = dugout.x0, .y = dugout.y0}, start, end);
    moved |= keepOffWallEnd({.x = dugout.x1, .y = dugout.y0}, start, end);
  }
  // The bottom stand's front wall, open at the tunnel mouth, and the
  // tunnel's sides.
  for (const MatchGround::Span& span : G.bottomStandWall)
  {
    moved |= keepOffWall(true, G.standY, span.from, span.to, start, end);
  }
  for (const float side : {G.tunnel.x0, G.tunnel.x1})
  {
    moved |= keepOffWall(false, side, G.tunnel.y0, G.tunnel.y1, start, end);
    moved |= keepOffWallEnd({.x = side, .y = G.tunnel.y0}, start, end);
  }
  if (!moved)
  {
    return to;
  }
  return PitchPoint{end.x != wanted.x ? end.x : to.x,
                    end.y != wanted.y ? end.y : to.y};
}

/** Deep in the tunnel (touchline plan stage 4): out of sight and out of
 * play. */
inline bool deepInTunnel(const MatchPitch& pitch, PitchPoint at)
{
  return at.y > pitch.ground.standY + MatchTuning::WalkOut::IN_METRES;
}

/** Where a walker may mean to go: inside the boards, or the tunnel and
 * its walkway. */
inline PitchPoint clampToReach(const MatchPitch& pitch, PitchPoint at)
{
  const MatchGround::Layout& G = pitch.ground;
  const float x = at.x;
  if (const float y = at.y; x >= G.tunnel.x0 && x <= G.tunnel.x1 &&
                            y >= G.boardsY - 1.0F && y <= G.tunnel.y1)
  {
    return at;
  }
  return clampToBoards(pitch, at);
}

/**
 * The next point on a body's way from `at` to `target` (metres) through
 * the tunnel: out along it and through the gap in the boards before
 * crossing the pitch, or to the gap and straight in. Otherwise the target.
 */
inline Vector2F routeViaTunnel(const MatchPitch& pitch, Vector2F at,
                               Vector2F target)
{
  const MatchGround::Layout& G = pitch.ground;
  constexpr float MARGIN = 0.6F;
  const auto inLane = [&G](Vector2F p)
  { return p.x > G.tunnel.x0 && p.x < G.tunnel.x1 && p.y > G.boardsY - 0.5F; };
  const auto inTunnel = [&G](Vector2F p) { return p.y > G.standY - 0.2F; };
  const float laneX =
      std::clamp(at.x, G.tunnel.x0 + MARGIN, G.tunnel.x1 - MARGIN);
  // Coming out: up the tunnel, then through the gap.
  if (inTunnel(at) && !inTunnel(target))
  {
    return {.x = laneX, .y = G.standY - 1.0F};
  }
  if (inLane(at) && target.y < G.boardsY - 0.5F)
  {
    return {.x = laneX, .y = G.boardsY - 1.5F};
  }
  // Going in: to the gap first, unless already lined up with it.
  if (inTunnel(target) && !inLane(at))
  {
    const float x =
        std::clamp(target.x, G.tunnel.x0 + MARGIN, G.tunnel.x1 - MARGIN);
    const bool lined = std::abs(at.x - x) < 0.5F && at.y > G.boardsY - 3.0F;
    if (!lined)
    {
      return {.x = x, .y = G.boardsY - 1.5F};
    }
  }
  return target;
}

/**
 * Where a player at `at` (metres) leaves the pitch: the nearest point of
 * the boundary, a little over it (beside the goal, not through it).
 */
inline Vector2F nearestExit(const MatchPitch& pitch, Vector2F at)
{
  const float out = MatchTuning::Body::RADIUS_METRES + 0.3F;
  const std::array<std::pair<float, Vector2F>, 4> exits{{
      {at.y, {.x = at.x, .y = -out}},
      {pitch.width - at.y, {.x = at.x, .y = pitch.width + out}},
      {at.x, {.x = -out, .y = at.y}},
      {pitch.length - at.x, {.x = pitch.length + out, .y = at.y}},
  }};
  Vector2F exit =
      std::ranges::min(exits, {}, &std::pair<float, Vector2F>::first).second;
  if (const float CLEAR_OF_POST = pitch.goal.halfWidth + 1.5F;
      (exit.x < 0.0F || exit.x > pitch.length) &&
      std::abs(exit.y - (0.5F * pitch.width)) < CLEAR_OF_POST)
  {
    exit.y = 0.5F * pitch.width +
             (exit.y < 0.5F * pitch.width ? -CLEAR_OF_POST : CLEAR_OF_POST);
  }
  return exit;
}

/** A body's step from `from` to `to`, where it can physically go: round
 * the pitch (keepOffGround) and out of the goal frames. */
inline PitchPoint moveBody(const MatchPitch& pitch, PitchPoint from,
                           PitchPoint to)
{
  // A pitch without goals has no frames to meet.
  if (!pitch.goal.present())
  {
    return keepOffGround(pitch, from, to);
  }
  return keepOutOfGoalFrames(pitch, from, keepOffGround(pitch, from, to));
}

inline float length(Vector2F vector)
{
  return std::sqrt((vector.x * vector.x) + (vector.y * vector.y));
}

/**
 * atan2 approximation (max error ~0.0015 rad) for per-step facing updates;
 * the facing angle is presentation state only.
 */
inline float fastAtan2(float y, float x)
{
  const float absX = std::abs(x);
  const float absY = std::abs(y);
  if (absX < 1e-12F && absY < 1e-12F)
  {
    return 0.0F;
  }
  const float ratio = std::min(absX, absY) / std::max(absX, absY);
  const float squared = ratio * ratio;
  float angle =
      (((-0.0464964749F * squared + 0.15931422F) * squared - 0.327622764F) *
       squared * ratio) +
      ratio;
  if (absY > absX)
  {
    angle = 1.57079637F - angle;
  }
  if (x < 0.0F)
  {
    angle = 3.14159274F - angle;
  }
  return y < 0.0F ? -angle : angle;
}

constexpr float INVERSE_FATIGUE_RANGE =
    1.0F / (1.0F - MatchTuning::Player::MINIMUM_STAMINA);

/** Distance in metres between two points. */
inline float distance(PitchPoint first, PitchPoint second)
{
  return length(first - second);
}

inline Vector2F normalized(Vector2F vector)
{
  const float magnitude = length(vector);
  if (magnitude <= EPSILON)
  {
    return {.x = 0.0F, .y = 0.0F};
  }
  return {.x = vector.x / magnitude, .y = vector.y / magnitude};
}

/** Unit direction on the ground (metric) from one point to another. */
inline Vector2F metricDirection(PitchPoint from, PitchPoint to)
{
  return normalized(to - from);
}

inline float uniform01(std::mt19937& engine)  // NOSONAR: seeded, reproducible
{
  // Portable mapping of the 32-bit output to [0, 1) (24 bits of mantissa).
  return static_cast<float>(engine() >> 8U) * 0x1p-24F;
}

/** Standard normal sample (Box-Muller) from portable uniforms. */
inline float gaussian(std::mt19937& engine)  // NOSONAR: seeded, reproducible
{
  const float first = std::max(uniform01(engine), 1e-7F);
  const float second = uniform01(engine);
  return std::sqrt(-2.0F * std::log(first)) * std::cos(TWO_PI * second);
}

inline bool stateClockRuns(MatchState state)
{
  using enum MatchState;
  return state != KICK_OFF && state != HALF_TIME && state != FULL_TIME &&
         state != PENALTY_SHOOTOUT;
}

inline bool active(const MatchPlayer& player)
{
  return player.player != nullptr && player.onPitch;
}

inline bool isHighlightTrigger(MatchEventType type)
{
  using enum MatchEventType;
  return type == SHOT || type == GOAL || type == OWN_GOAL || type == PENALTY ||
         type == YELLOW_CARD || type == SECOND_YELLOW || type == RED_CARD ||
         type == PENALTY_SHOOTOUT;
}

/** Whether a point lies in the penalty area defended by the given side. */
inline bool inPenaltyArea(const MatchPitch& pitch, PitchPoint position,
                          bool defendingHome)
{
  if (const float HALF_WIDTH =
          MatchTuning::Pitch::PENALTY_AREA_HALF_WIDTH_METRES;
      std::abs(position.y - pitch.atY(MatchTuning::Pitch::CENTRE)) > HALF_WIDTH)
  {
    return false;
  }
  return defendingHome
             ? position.x <= MatchTuning::Pitch::PENALTY_AREA_DEPTH_METRES
             : position.x >=
                   pitch.length - MatchTuning::Pitch::PENALTY_AREA_DEPTH_METRES;
}

inline bool isDefensiveRole(PlayerRole role)
{
  using enum PlayerRole;
  return role == CB || role == LB || role == RB || role == CDM;
}

inline bool isAttackingRole(PlayerRole role)
{
  using enum PlayerRole;
  return role == ST || role == LW || role == RW || role == CAM;
}

/** Coarse role group used to pick like-for-like substitutes. */
inline int roleGroup(PlayerRole role)
{
  using enum PlayerRole;
  if (role == GK)
  {
    return 0;
  }
  if (role == CB || role == LB || role == RB)
  {
    return 1;
  }
  if (isAttackingRole(role))
  {
    return 3;
  }
  return 2;
}

/** True when he can stand in for a @p wanted: his line of the side is the
 * same, or he was fully taught the position. */
inline bool coversGroupOf(const Player& player, PlayerRole wanted)
{
  return roleGroup(player.getRole()) == roleGroup(wanted) ||
         player.getSkillset().knows(wanted);
}

/** Stable insertion sort of the first `count` entries (tiny fixed arrays). */
template <typename Array, typename Less>
inline void insertionSort(Array& values, std::size_t count, Less less)
{
  for (std::size_t index = 1; index < count; ++index)
  {
    auto value = values[index];
    std::size_t slot = index;
    while (slot > 0 && less(value, values[slot - 1]))
    {
      values[slot] = values[slot - 1];
      --slot;
    }
    values[slot] = value;
  }
}

inline std::uint64_t splitMix64(std::uint64_t value)
{
  value += 0x9e3779b97f4a7c15ULL;
  value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
  value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
  return value ^ (value >> 31U);
}

inline std::string_view stateName(MatchState state)
{
  switch (state)
  {
    using enum MatchState;
    case KICK_OFF:
      return "kick_off";
    case PLAYING:
      return "playing";
    case THROW_IN:
      return "throw_in";
    case GOAL_KICK:
      return "goal_kick";
    case CORNER_KICK:
      return "corner_kick";
    case FREE_KICK:
      return "free_kick";
    case PENALTY:
      return "penalty";
    case GOAL:
      return "goal";
    case PENALTY_SHOOTOUT:
      return "penalty_shootout";
    case HALF_TIME:
      return "half_time";
    case FULL_TIME:
      return "full_time";
    case SERVE:
      return "serve";
  }
  return "unknown";
}

inline std::string_view teamPhaseName(TeamPhase phase)
{
  switch (phase)
  {
    using enum TeamPhase;
    case STOPPAGE:
      return "stoppage";
    case SET_PIECE:
      return "set_piece";
    case DEFENSIVE_BLOCK:
      return "defensive_block";
    case DEFENSIVE_TRANSITION:
      return "defensive_transition";
    case ATTACKING_TRANSITION:
      return "attacking_transition";
    case POSSESSION:
      return "possession";
    case FINAL_THIRD:
      return "final_third";
  }
  return "unknown";
}

inline std::string_view intentName(PlayerIntent intent)
{
  switch (intent)
  {
    using enum PlayerIntent;
    case HOLD_SHAPE:
      return "hold_shape";
    case CARRY_BALL:
      return "carry_ball";
    case OFFER_SUPPORT:
      return "offer_support";
    case RECEIVE_PASS:
      return "receive_pass";
    case RUN_IN_BEHIND:
      return "run_in_behind";
    case ATTACK_BOX:
      return "attack_box";
    case OVERLAP:
      return "overlap";
    case PRESS_BALL:
      return "press_ball";
    case COVER_PRESS:
      return "cover_press";
    case BLOCK_PASSING_LANE:
      return "block_passing_lane";
    case MARK_OPPONENT:
      return "mark_opponent";
    case CLAIM_LOOSE_BALL:
      return "claim_loose_ball";
    case RECOVER_SHAPE:
      return "recover_shape";
    case GOALKEEP:
      return "goalkeep";
  }
  return "unknown";
}

inline std::string_view passIntentName(PassIntent intent)
{
  switch (intent)
  {
    using enum PassIntent;
    case RECYCLE:
      return "recycle";
    case PROGRESSIVE:
      return "progressive";
    case THROUGH_BALL:
      return "through_ball";
    case CROSS:
      return "cross";
    case CUTBACK:
      return "cutback";
    case SWITCH_PLAY:
      return "switch_play";
    case PRESSURE_RELEASE:
      return "pressure_release";
    case SET_PIECE:
      return "set_piece";
  }
  return "unknown";
}

inline std::string_view scenarioActionName(ScenarioAction action)
{
  switch (action)
  {
    using enum ScenarioAction;
    case SHOT:
      return "shot";
    case PASS:
      return "pass";
    case CARRY:
      return "carry";
    case SHIELD:
      return "shield";
    case CLEAR:
      return "clear";
    case NONE:
      return "none";
  }
  return "unknown";
}
}  // namespace MatchEngineInternal

// The engine's own pitch, under the helpers' names: inside a MatchEngine
// member these are what an unqualified call finds.
inline float MatchEngine::distance(PitchPoint first, PitchPoint second) const
{
  return MatchEngineInternal::distance(first, second);
}
inline Vector2F MatchEngine::metricDirection(PitchPoint from,
                                             PitchPoint to) const
{
  return MatchEngineInternal::metricDirection(from, to);
}
inline MatchBall MatchEngine::freshBall() const
{
  MatchBall fresh;
  const PitchPoint centre =
      pitch.at(MatchTuning::Pitch::CENTRE, MatchTuning::Pitch::CENTRE);
  fresh.position = centre;
  fresh.dribbleGoal = centre;
  fresh.possession.passTarget = centre;
  fresh.possession.shotTargetY = centre.y;
  return fresh;
}
inline float MatchEngine::clampToPitchX(float x) const
{
  return MatchEngineInternal::clampToPitchX(pitch, x);
}
inline float MatchEngine::clampToPitchY(float y) const
{
  return MatchEngineInternal::clampToPitchY(pitch, y);
}
inline PitchPoint MatchEngine::clampToPitch(PitchPoint at) const
{
  return MatchEngineInternal::clampToPitch(pitch, at);
}
inline float MatchEngine::clampToBoardsX(float x) const
{
  return MatchEngineInternal::clampToBoardsX(pitch, x);
}
inline float MatchEngine::clampToBoardsY(float y) const
{
  return MatchEngineInternal::clampToBoardsY(pitch, y);
}
inline PitchPoint MatchEngine::clampToBoards(PitchPoint at) const
{
  return MatchEngineInternal::clampToBoards(pitch, at);
}
inline PitchPoint MatchEngine::clampToReach(PitchPoint at) const
{
  return MatchEngineInternal::clampToReach(pitch, at);
}
inline PitchPoint MatchEngine::keepOutOfGoalFrames(PitchPoint from,
                                                   PitchPoint to) const
{
  return MatchEngineInternal::keepOutOfGoalFrames(pitch, from, to);
}
inline PitchPoint MatchEngine::keepOffGround(PitchPoint from,
                                             PitchPoint to) const
{
  return MatchEngineInternal::keepOffGround(pitch, from, to);
}
inline PitchPoint MatchEngine::moveBody(PitchPoint from, PitchPoint to) const
{
  const PitchPoint moved = MatchEngineInternal::moveBody(pitch, from, to);
  // Training dummies (plan section 21): nobody goes through one.
  return kit.dummies.empty() ? moved : keepOutOfDummies(moved);
}
inline bool MatchEngine::deepInTunnel(PitchPoint at) const
{
  return MatchEngineInternal::deepInTunnel(pitch, at);
}
inline Vector2F MatchEngine::routeViaTunnel(Vector2F at, Vector2F target) const
{
  return MatchEngineInternal::routeViaTunnel(pitch, at, target);
}
inline Vector2F MatchEngine::nearestExit(Vector2F at) const
{
  return MatchEngineInternal::nearestExit(pitch, at);
}
inline bool MatchEngine::inPenaltyArea(PitchPoint position,
                                       bool defendingHome) const
{
  return MatchEngineInternal::inPenaltyArea(pitch, position, defendingHome);
}
