// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Collisions (Notes and plans/match_engine_collision_plan.md): two players
// running into each other. Each moves in a straight line through a movement
// step; a pair's first contact in the step is found on those lines, both are
// wound back to it, the hit is applied (momentum, no bounce along the line
// between their centres), and both are wound forward through the rest of the
// step at their new velocities. Contact changes velocity, never position.
// Pairs with an Aardvark body in them keep today's separation
// (separatePlayers).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

#include "model/match_derived_stats.h"
#include "model/match_engine.h"
#include "model/match_engine_internal.h"
#include "model/match_tuning.h"

using namespace MatchEngineInternal;

namespace
{
/** A relative speed along the line between them below this (m/s) is not
 * closing: a pair just hit leaves with none. */
constexpr float CLOSING_TOLERANCE = 1e-3F;

float dot(Vector2F first, Vector2F second)
{
  return (first.x * second.x) + (first.y * second.y);
}

Vector2F add(Vector2F first, Vector2F second)
{
  return {.x = first.x + second.x, .y = first.y + second.y};
}

Vector2F scaled(Vector2F vector, float factor)
{
  return {.x = vector.x * factor, .y = vector.y * factor};
}

/** When in [from, until] two bodies moving in straight lines first touch
 * (centres `reach` apart while closing): `gap` is the second's centre less
 * the first's at time 0, `closing` the second's velocity less the first's.
 * Touching and closing at `from`: then. */
std::optional<float> contactTime(Vector2F gap, Vector2F closing, float from,
                                 float until, float reach)
{
  const Vector2F atFrom = add(gap, scaled(closing, from));
  if (const float apart = length(atFrom); apart <= reach)
  {
    if (apart <= EPSILON)
    {
      return from;
    }
    if (dot(atFrom, closing) / apart < -CLOSING_TOLERANCE)
    {
      return from;
    }
    return std::nullopt;
  }
  const float a = dot(closing, closing);
  if (a <= EPSILON)
  {
    return std::nullopt;
  }
  const float b = 2.0F * dot(gap, closing);
  const float c = dot(gap, gap) - (reach * reach);
  const float discriminant = (b * b) - (4.0F * a * c);
  if (discriminant < 0.0F)
  {
    return std::nullopt;
  }
  const float time = (-b - std::sqrt(discriminant)) / (2.0F * a);
  if (time < from || time > until)
  {
    return std::nullopt;
  }
  return time;
}
}  // namespace

void MatchEngine::judgeKnock(MatchPlayer& player, CollisionSide& side,
                             float remaining)
{
  using C = MatchTuning::Collision;
  // Where his Balance sits from 1 (0) to 99 (1).
  const float balance =
      std::clamp((player.derivedStat(DerivedStat::BALANCE) - STAT_1_RATING) /
                     (STAT_99_RATING - STAT_1_RATING),
                 0.0F, 1.0F);
  const auto line = [balance](float at1, float at99)
  { return at1 + ((at99 - at1) * balance); };
  // Already off balance, he goes over more easily.
  const float drop =
      player.stumbleSeconds > 0.0F ? C::STUMBLING_LINE_DROP : 0.0F;
  side.stumbleLine =
      line(C::STUMBLE_LINE_AT_BALANCE_1, C::STUMBLE_LINE_AT_BALANCE_99) - drop;
  side.fallLine =
      line(C::FALL_LINE_AT_BALANCE_1, C::FALL_LINE_AT_BALANCE_99) - drop;
  // The worse measure, wobbled on a bell curve (Box-Muller): unpredictable
  // for a poor Balance, nearly always as expected for a good one.
  const float uniform = std::max(randomFloat(0.0F, 1.0F), 1e-7F);
  const float angle = randomFloat(0.0F, 1.0F);
  const float bell = std::sqrt(-2.0F * std::log(uniform)) *
                     std::cos(2.0F * std::numbers::pi_v<float> * angle);
  side.score = std::max(side.endsUp, side.sudden) +
               bell * line(C::WOBBLE_AT_BALANCE_1, C::WOBBLE_AT_BALANCE_99);
  if (side.score < side.stumbleLine)
  {
    // Kept his feet and balance: a pause by the jolt, from the moment of
    // contact (the rest of this step he already carries on).
    side.outcome = 0;
    side.pause = C::PAUSE_SECONDS_PER_JOLT * length(side.jolt);
    player.collisionPause =
        std::max(player.collisionPause, side.pause - remaining);
    return;
  }
  side.outcome = side.score >= side.fallLine ? 2 : 1;
  if (side.endsUp >= side.sudden)
  {
    ++stats.collisionKnocksByEndsUp;
  }
  if (length(side.jolt) < 1.0F)
  {
    ++stats.collisionKnocksSmallJolt;
  }
  if (side.outcome == 1)
  {
    // A stumble can slip into a fall: his footing went.
    const float slip =
        balance < 0.5F ? C::SLIP_AT_BALANCE_1 +
                             ((C::SLIP_AT_BALANCE_50 - C::SLIP_AT_BALANCE_1) *
                              balance / 0.5F)
                       : C::SLIP_AT_BALANCE_50 +
                             ((C::SLIP_AT_BALANCE_99 - C::SLIP_AT_BALANCE_50) *
                              (balance - 0.5F) / 0.5F);
    if (randomFloat(0.0F, 1.0F) < slip)
    {
      side.outcome = 2;
      side.slipped = true;
      ++stats.collisionSlips;
    }
  }
  if (side.outcome == 2)
  {
    knockOver(player, side);
    return;
  }
  // A stumble: longer the nearer he came to falling.
  const float share =
      std::clamp((side.score - side.stumbleLine) /
                     std::max(side.fallLine - side.stumbleLine, EPSILON),
                 0.0F, 1.0F);
  side.stumble =
      C::STUMBLE_SHORTEST_SECONDS +
      (C::STUMBLE_LONGEST_SECONDS - C::STUMBLE_SHORTEST_SECONDS) * share;
  player.stumbleSeconds =
      std::max(player.stumbleSeconds, side.stumble - remaining);
  ++stats.collisionStumbles;
}

void MatchEngine::knockOver(MatchPlayer& player, CollisionSide& side)
{
  using C = MatchTuning::Collision;
  constexpr float PI = std::numbers::pi_v<float>;
  ++stats.collisionFalls;
  const float jolt = length(side.jolt);
  // A big hit, by chance rising with the jolt: he stays down a while.
  const float bigShare =
      std::clamp((jolt - C::BIG_HIT_JOLT_FROM) /
                     (C::BIG_HIT_JOLT_CERTAIN - C::BIG_HIT_JOLT_FROM),
                 0.0F, 1.0F);
  side.bigHit = bigShare > 0.0F && randomFloat(0.0F, 1.0F) < bigShare;
  if (side.bigHit)
  {
    side.downAtLeast =
        C::BIG_HIT_DOWN_AT_FROM +
        (C::BIG_HIT_DOWN_AT_CERTAIN - C::BIG_HIT_DOWN_AT_FROM) * bigShare;
    ++stats.collisionBigHits;
  }
  // Which way he lies: knocked (the jolt) mostly forward or back against
  // his facing, along his slide; mostly sideways, across it (and he rolls
  // along it). Stopped dead, the knock stands for his slide.
  constexpr float STILL = 0.1F;
  const float speed = length(side.after);
  const Vector2F slide = speed > STILL ? side.after : side.jolt;
  const float slideLength = length(slide);
  const float slideAngle =
      slideLength > EPSILON ? std::atan2(slide.y, slide.x) : player.facingAngle;
  const Vector2F facing{.x = std::cos(player.facingAngle),
                        .y = std::sin(player.facingAngle)};
  const float facingLength = std::max(length(facing), EPSILON);
  const float alignment =
      jolt > EPSILON ? std::abs(dot(side.jolt, facing)) / (jolt * facingLength)
                     : 1.0F;
  side.lyingAcross =
      alignment < std::cos(C::LIE_ALONG_WITHIN_DEGREES * PI / 180.0F);
  // Across his slide: a quarter turn from it, in metres.
  float lying = slideAngle;
  if (side.lyingAcross)
  {
    const Vector2F along{.x = std::cos(slideAngle), .y = std::sin(slideAngle)};
    lying = std::atan2(along.x, -along.y);
  }

  player.fallen = true;
  player.lyingAngle = lying;
  player.lyingAcross = side.lyingAcross;
  player.fellOnFront = dot(side.jolt, facing) >= 0.0F;
  player.rolledMetres = 0.0F;
  player.downSeconds = 0.0F;
  player.bigHitSeconds = side.downAtLeast;
  player.fallJolt = jolt;
  player.rollSeconds = 0.0F;
  player.rollDirection = 0.0F;
  player.rollPauseSeconds = randomFloat(C::ROLL_PAUSE_SHORTEST_SECONDS,
                                        C::ROLL_PAUSE_LONGEST_SECONDS);
  player.gettingUp = false;
  player.getUpSeconds = 0.0F;
  player.slideAngle = slideAngle;
  player.stumbleSeconds = 0.0F;
  player.collisionPause = 0.0F;
  player.isPressing = false;
  player.isMakingRun = false;

  loseBallOnFall(player);
}

void MatchEngine::standUp(MatchPlayer& player)
{
  player.fallen = false;
  player.gettingUp = false;
  player.getUpSeconds = 0.0F;
  player.rollSeconds = 0.0F;
  player.bigHitSeconds = 0.0F;
  player.downSeconds = 0.0F;
  player.velocity = {.x = 0.0F, .y = 0.0F};
  player.facingAngle = player.slideAngle;
  player.targetAngle = player.slideAngle;
}

bool MatchEngine::collidesByMomentum(const MatchPlayer& first,
                                     const MatchPlayer& second) const
{
  return bodyOf(first.isHomeTeam) == BodyId::BINTURONG &&
         bodyOf(second.isHomeTeam) == BodyId::BINTURONG;
}

void MatchEngine::rememberStepStart()
{
  // Only the momentum collisions read these (collidePlayers, later in the
  // same step), and only with a Binturong body in the match.
  if (!anyBinturongBody())
  {
    return;
  }
  const std::size_t count = std::min(players.size(), stepStartPositions.size());
  for (std::size_t index = 0; index < count; ++index)
  {
    stepStartPositions[index] = players[index].position;
  }
  touchlineStepStart.resize(touchlineBodies.size());
  for (std::size_t index = 0; index < touchlineBodies.size(); ++index)
  {
    touchlineStepStart[index] = touchlineBodies[index].position;
  }
}

namespace
{
/** The most bodies a step's collisions take in. */
constexpr std::size_t MOST_COLLIDERS = 64;

/** Each body's straight line through the step, in metres: where it would be
 * at time 0 (its anchor) and its velocity. A hit replaces both, so the line
 * still gives where he is at any time in the step. */
struct Path
{
  Vector2F anchor{};
  Vector2F velocity{};
  /** 1 / his weight (kg); 0 for an immovable obstacle (a player parked off
   * the pitch). */
  float inverseMass = 0.0F;
  bool takesPart = false;
  bool hit = false;
};

/** The players, then the touchline's bodies a player could reach. */
struct Colliders
{
  std::array<MatchPlayer*, MOST_COLLIDERS> bodies{};
  std::array<std::size_t, MOST_COLLIDERS> touchlineIndex{};
  std::size_t playerCount = 0;
  std::size_t count = 0;

  /** Round the touchline, not one of the players. */
  bool onLine(std::size_t index) const { return index >= playerCount; }
};

Vector2F pointOnLine(const Path& path, float time)
{
  return add(path.anchor, scaled(path.velocity, time));
}

/** Whether any player with a Binturong body could reach `body` this step. */
template <typename Binturong>
bool playerInReach(const std::vector<MatchPlayer>& players,
                   const Colliders& colliders, const MatchPlayer& body,
                   const MatchPitch& pitch, const Binturong& binturong)
{
  bool near = false;
  for (std::size_t slot = 0; slot < colliders.playerCount && !near; ++slot)
  {
    const MatchPlayer& player = players[slot];
    near = active(player) && binturong(player.isHomeTeam) &&
           !deepInTunnel(pitch, player.position) &&
           length(player.position - body.position) <=
               MatchTuning::TouchlinePeople::COLLISION_RANGE_METRES;
  }
  return near;
}

/** The touchline's bodies (touchline plan stage 2) a player could reach this
 * step: their slots follow the players'. */
template <typename Binturong>
void addTouchlineColliders(Colliders& colliders,
                           const std::vector<MatchPlayer>& players,
                           std::vector<MatchPlayer>& touchlineBodies,
                           const std::vector<TouchlinePerson>& people,
                           std::size_t stepStarts, const MatchPitch& pitch,
                           const Binturong& binturong)
{
  for (std::size_t index = 0; index < touchlineBodies.size(); ++index)
  {
    if (colliders.count >= MOST_COLLIDERS)
    {
      break;
    }
    const MatchPlayer& body = touchlineBodies[index];
    // The officials collide with no one (user): they keep out of the way.
    if (body.fallen || index >= stepStarts ||
        deepInTunnel(pitch, body.position) || isOfficial(people[index].role) ||
        !playerInReach(players, colliders, body, pitch, binturong))
    {
      continue;
    }
    colliders.bodies[colliders.count] = &touchlineBodies[index];
    colliders.touchlineIndex[colliders.count] = index;
    ++colliders.count;
  }
}

/** Someone round the touchline: a stand-in's weight, a sub's own. */
Path touchlinePath(const MatchPlayer& player, PitchPoint stepStart, float dt)
{
  Path path;
  const Vector2F start = asVector(stepStart);
  const Vector2F end = asVector(player.position);
  path.takesPart = true;
  path.anchor = start;
  path.velocity =
      scaled({.x = end.x - start.x, .y = end.y - start.y}, 1.0F / dt);
  path.inverseMass =
      1.0F / ((player.player != nullptr)
                  ? std::max(bodyMassKilograms(
                                 player.heightMetres,
                                 player.derivedStat(DerivedStat::STRENGTH)),
                             1.0F)
                  : MatchTuning::TouchlinePeople::STAND_IN_MASS_KILOGRAMS);
  return path;
}

/** A player's line through the step, if he takes part. */
template <typename Binturong, typename InDive>
Path playerPath(const MatchPlayer& player, PitchPoint stepStart,
                const MatchPitch& pitch, float dt, const Binturong& binturong,
                const InDive& inDive)
{
  Path path;
  // A diving keeper is out of it (keepers in traffic: a later plan), and a
  // fallen player: others hurdle him.
  path.takesPart = (player.player != nullptr) && binturong(player.isHomeTeam) &&
                   !player.fallen && !deepInTunnel(pitch, player.position) &&
                   !(player.onPitch && player.isGoalkeeper && inDive(player));
  if (!path.takesPart)
  {
    return path;
  }
  const Vector2F end = asVector(player.position);
  if (!player.onPitch)
  {
    path.anchor = end;
    return path;
  }
  const Vector2F start = asVector(stepStart);
  path.velocity =
      scaled({.x = end.x - start.x, .y = end.y - start.y}, 1.0F / dt);
  path.anchor = start;
  path.inverseMass =
      1.0F /
      std::max(bodyMassKilograms(player.heightMetres,
                                 player.derivedStat(DerivedStat::STRENGTH)),
               1.0F);
  return path;
}

/** The first contact in what is left of the step, if any, and who. */
struct Contact
{
  std::optional<float> time;
  std::size_t first = 0;
  std::size_t second = 0;
};

Contact firstContact(const std::array<Path, MOST_COLLIDERS>& paths,
                     const Colliders& colliders, float now, float dt)
{
  Contact earliest;
  for (std::size_t first = 0; first < colliders.count; ++first)
  {
    if (!paths[first].takesPart)
    {
      continue;
    }
    for (std::size_t second = first + 1; second < colliders.count; ++second)
    {
      // Two immovable never meet; round the touchline, only players run into
      // them.
      if (!paths[second].takesPart ||
          (paths[first].inverseMass == 0.0F &&
           paths[second].inverseMass == 0.0F) ||
          (colliders.onLine(first) && colliders.onLine(second)))
      {
        continue;
      }
      const Vector2F gap{.x = paths[second].anchor.x - paths[first].anchor.x,
                         .y = paths[second].anchor.y - paths[first].anchor.y};
      const Vector2F closing{
          .x = paths[second].velocity.x - paths[first].velocity.x,
          .y = paths[second].velocity.y - paths[first].velocity.y};
      const std::optional<float> time = contactTime(
          gap, closing, now, dt, MatchTuning::Body::DIAMETER_METRES);
      if (time.has_value() &&
          (!earliest.time.has_value() || *time < *earliest.time))
      {
        earliest = {.time = time, .first = first, .second = second};
      }
    }
  }
  return earliest;
}

/** Where the two were at contact, and the change of velocity each took. */
struct Impact
{
  Vector2F oneAt{};
  Vector2F twoAt{};
  std::array<Vector2F, 2> jolts{};
};

/** The hit: along the line between their centres both leave at the same
 * speed (momentum kept, by weight: no bounce); across it each keeps his own
 * (they slide past). */
Impact applyHit(Path& one, Path& two, std::size_t firstIndex, float now)
{
  const Vector2F oneAt = pointOnLine(one, now);
  const Vector2F twoAt = pointOnLine(two, now);
  Vector2F line{.x = twoAt.x - oneAt.x, .y = twoAt.y - oneAt.y};
  if (const float apart = length(line); apart > EPSILON)
  {
    line = scaled(line, 1.0F / apart);
  }
  else
  {
    line = Vector2F{.x = 0.0F, .y = firstIndex % 2 == 0 ? 1.0F : -1.0F};
  }
  const float oneAlong = dot(one.velocity, line);
  const float twoAlong = dot(two.velocity, line);
  const float common =
      (oneAlong * two.inverseMass + twoAlong * one.inverseMass) /
      (one.inverseMass + two.inverseMass);
  const std::array<Vector2F, 2> jolts{scaled(line, common - oneAlong),
                                      scaled(line, common - twoAlong)};
  one.velocity = add(one.velocity, jolts[0]);
  two.velocity = add(two.velocity, jolts[1]);
  one.anchor = add(oneAt, scaled(one.velocity, -now));
  two.anchor = add(twoAt, scaled(two.velocity, -now));
  one.hit = one.inverseMass > 0.0F;
  two.hit = two.inverseMass > 0.0F;
  return {.oneAt = oneAt, .twoAt = twoAt, .jolts = jolts};
}

void noteSide(MatchEngine::CollisionSide& entry, const MatchPlayer& player,
              Vector2F jolt, Vector2F after)
{
  entry.player = (player.player != nullptr) ? player.player->getId() : 0;
  entry.jolt = jolt;
  entry.after = after;
}

bool gettingIntoPosition(const MatchPlayer& man)
{
  using enum PlayerIntent;
  return man.intent == HOLD_SHAPE || man.intent == OFFER_SUPPORT ||
         man.intent == RECOVER_SHAPE;
}

/** Why the way round did not stop two players getting into position. */
std::size_t positioningReason(const MatchPlayer& player,
                              const MatchPlayer& other, std::size_t mine,
                              std::size_t theirs)
{
  constexpr float AT_SPOT_METRES = 2.0F;
  const auto atSpot = [](const MatchPlayer& man)
  { return distance(man.position, man.tacticalTarget) <= AT_SPOT_METRES; };
  const bool givingWay =
      player.givingWayTo == static_cast<std::int8_t>(theirs) ||
      other.givingWayTo == static_cast<std::int8_t>(mine) ||
      player.rightOfWayOver == static_cast<std::int8_t>(theirs) ||
      other.rightOfWayOver == static_cast<std::int8_t>(mine);
  if (atSpot(player) || atSpot(other))
  {
    return 0;
  }
  if (givingWay)
  {
    return 5;
  }
  if (player.wayRoundOf == static_cast<std::int8_t>(theirs) ||
      other.wayRoundOf == static_cast<std::int8_t>(mine))
  {
    return 1;
  }
  if (player.wayRoundBlockedBy == static_cast<std::int8_t>(theirs) ||
      other.wayRoundBlockedBy == static_cast<std::int8_t>(mine))
  {
    return 2;
  }
  if (player.wayRoundOf >= 0 || other.wayRoundOf >= 0)
  {
    return 3;
  }
  return 4;
}

unsigned speedBand(float speed)
{
  if (speed < 1.0F)
  {
    return 0U;
  }
  if (speed < 3.0F)
  {
    return 1U;
  }
  if (speed < 5.0F)
  {
    return 2U;
  }
  return 3U;
}

/** How the two were moving: one nearly still, the same way, across, or
 * against each other. */
std::size_t knockMotion(Vector2F before, Vector2F otherBefore)
{
  const float speedA = length(before);
  const float speedB = length(otherBefore);
  const float cosine = speedA > EPSILON && speedB > EPSILON
                           ? dot(before, otherBefore) / (speedA * speedB)
                           : 1.0F;
  if (speedA < 0.5F || speedB < 0.5F)
  {
    return 0;
  }
  if (cosine >= 0.7071F)
  {
    return 1;
  }
  if (cosine > -0.7071F)
  {
    return 2;
  }
  return 3;
}

/** A chase for a loose ball in a knock: what the other was doing. */
void countChaseKnock(MatchStats& stats, const MatchPlayer& player,
                     const MatchPlayer& other)
{
  const bool chasing = player.intent == PlayerIntent::CLAIM_LOOSE_BALL;
  const bool otherChasing = other.intent == PlayerIntent::CLAIM_LOOSE_BALL;
  if (!chasing && !otherChasing)
  {
    return;
  }
  std::size_t with = 0;
  if (chasing && otherChasing)
  {
    with = player.isHomeTeam == other.isHomeTeam
               ? PLAYER_INTENT_COUNT
               : static_cast<std::size_t>(
                     std::to_underlying(PlayerIntent::CLAIM_LOOSE_BALL));
  }
  else
  {
    with = static_cast<std::size_t>(
        std::to_underlying(chasing ? other.intent : player.intent));
  }
  ++stats.collisionChaseKnocksWith[with];
  if (chasing)
  {
    ++stats.collisionChaseKnocksOnChaser;
  }
}

/** The breakdowns of one player's knock by another player. */
void countKnockBreakdown(MatchStats& stats, const MatchPlayer& player,
                         const MatchPlayer& other, std::size_t mine,
                         std::size_t theirs, Vector2F before,
                         Vector2F otherBefore)
{
  ++stats.collisionKnocksByIntent[static_cast<std::size_t>(
      std::to_underlying(player.intent))];
  ++stats.collisionKnocksByIntentPair
        [static_cast<std::size_t>(std::to_underlying(player.intent))]
        [static_cast<std::size_t>(std::to_underlying(other.intent))];
  // Two players getting into position: why the way round did not stop it.
  if (gettingIntoPosition(player) && gettingIntoPosition(other))
  {
    const std::size_t reason = positioningReason(player, other, mine, theirs);
    ++stats.positioningKnocksByReason
          [reason][player.isHomeTeam == other.isHomeTeam ? 0 : 1];
    ++stats.positioningKnocksBySpeed[speedBand(length(before))]
                                    [speedBand(length(otherBefore))];
    ++stats.positioningKnocksByMotion[knockMotion(before, otherBefore)];
  }
  countChaseKnock(stats, player, other);
}

void countHit(MatchStats& stats, const std::array<Vector2F, 2>& jolts)
{
  ++stats.collisions;
  const float hardest = std::max(length(jolts[0]), length(jolts[1]));
  if (hardest >= 2.0F)
  {
    ++stats.collisionsJoltTwo;
  }
  if (hardest >= 4.0F)
  {
    ++stats.collisionsJoltFour;
  }
}

/** Eases one overlapping pair apart. */
void easePair(MatchPlayer& one, MatchPlayer& two, const Path& onePath,
              const Path& twoPath, std::size_t first)
{
  const float inverseTotal = onePath.inverseMass + twoPath.inverseMass;
  if (inverseTotal <= 0.0F)
  {
    return;
  }
  const Vector2F gap = two.position - one.position;
  const float apart = length(gap);
  const float overlap = MatchTuning::Body::DIAMETER_METRES - apart;
  if (overlap <= 0.0F)
  {
    return;
  }
  Vector2F line{};
  if (apart > EPSILON)
  {
    line = scaled(gap, 1.0F / apart);
  }
  else
  {
    line = Vector2F{.x = 0.0F, .y = first % 2 == 0 ? 1.0F : -1.0F};
  }
  const float easing =
      MatchTuning::Collision::OVERLAP_EASING_PER_SECOND * overlap;
  // Only what they lack of it: a pair already parting fast enough is left
  // alone.
  const float parting = dot(two.velocity, line) - dot(one.velocity, line);
  const float needed = easing - parting;
  if (needed <= 0.0F)
  {
    return;
  }
  one.velocity = add(
      one.velocity, scaled(line, -needed * onePath.inverseMass / inverseTotal));
  two.velocity = add(two.velocity,
                     scaled(line, needed * twoPath.inverseMass / inverseTotal));
}

/** Bodies still overlapping (a pile-up, a player placed on another) are
 * eased apart by a separating speed, shared by weight; never moved. */
void easeOverlaps(const std::array<Path, MOST_COLLIDERS>& paths,
                  const Colliders& colliders)
{
  for (std::size_t first = 0; first < colliders.count; ++first)
  {
    if (!paths[first].takesPart)
    {
      continue;
    }
    for (std::size_t second = first + 1; second < colliders.count; ++second)
    {
      if (!paths[second].takesPart ||
          (colliders.onLine(first) && colliders.onLine(second)))
      {
        continue;
      }
      easePair(*colliders.bodies[first], *colliders.bodies[second],
               paths[first], paths[second], first);
    }
  }
}

/** Wound forward to the end of the step: the hit players only (everyone
 * else's line ends where his body left him), each moved by `move`. */
template <typename Move>
void windForward(const std::array<Path, MOST_COLLIDERS>& paths,
                 const Colliders& colliders, float dt, const Move& move)
{
  for (std::size_t index = 0; index < colliders.count; ++index)
  {
    if (!paths[index].hit)
    {
      continue;
    }
    MatchPlayer& player = *colliders.bodies[index];
    const PitchPoint end = asPoint(pointOnLine(paths[index], dt));
    player.position = move(player.position, end);
    player.velocity = paths[index].velocity;
  }
}
}  // namespace

void MatchEngine::collidePlayers(float dt)
{
  lastCollisions.clear();
  if (const bool anyMomentum = bodyOf(true) == BodyId::BINTURONG ||
                               bodyOf(false) == BodyId::BINTURONG;
      anyMomentum && dt > 0.0F)
  {
    collideByMomentum(dt);
  }
  separatePlayers();
}

void MatchEngine::collideByMomentum(float dt)
{
  using C = MatchTuning::Collision;
  const auto binturong = [this](bool homeTeam)
  { return bodyOf(homeTeam) == BodyId::BINTURONG; };
  const auto inDive = [this](const MatchPlayer& player)
  { return keeperInDive(player); };

  Colliders colliders;
  colliders.playerCount = std::min(players.size(), stepStartPositions.size());
  for (std::size_t index = 0; index < colliders.playerCount; ++index)
  {
    colliders.bodies[index] = &players[index];
  }
  colliders.count = colliders.playerCount;
  addTouchlineColliders(colliders, players, touchlineBodies, touchlinePeople,
                        touchlineStepStart.size(), pitch, binturong);
  std::array<Path, MOST_COLLIDERS> paths{};
  for (std::size_t index = 0; index < colliders.count; ++index)
  {
    const MatchPlayer& player = *colliders.bodies[index];
    paths[index] =
        colliders.onLine(index)
            ? touchlinePath(player,
                            touchlineStepStart[colliders.touchlineIndex[index]],
                            dt)
            : playerPath(player, stepStartPositions[index], pitch, dt,
                         binturong, inDive);
  }

  // The first contact in what is left of the step, again and again (a
  // player knocked on may meet a third), until the step is clear.
  float now = 0.0F;
  for (int contact = 0; contact < C::MAX_CONTACTS_PER_STEP; ++contact)
  {
    const Contact next = firstContact(paths, colliders, now, dt);
    if (!next.time.has_value())
    {
      break;
    }
    now = *next.time;
    const Impact impact =
        applyHit(paths[next.first], paths[next.second], next.first, now);
    const Vector2F oneAt = impact.oneAt;
    const Vector2F twoAt = impact.twoAt;
    const std::array<Vector2F, 2>& jolts = impact.jolts;

    CollisionHit record;
    record.step = stepCounter;
    record.atSeconds = now;
    record.where = asPoint(scaled(add(oneAt, twoAt), 0.5F));
    const std::array<std::size_t, 2> indices{next.first, next.second};
    const bool bothPlayers =
        !colliders.onLine(next.first) && !colliders.onLine(next.second);
    for (std::size_t side = 0; side < 2; ++side)
    {
      MatchPlayer& player = *colliders.bodies[indices[side]];
      CollisionSide& entry = record.sides[side];
      noteSide(entry, player, jolts[side], paths[indices[side]].velocity);
      if (paths[indices[side]].inverseMass == 0.0F)
      {
        continue;
      }
      const float jolt = length(jolts[side]);
      entry.endsUp =
          length(entry.after) /
          std::max(directionTopSpeedBinturong(player, entry.after), EPSILON);
      entry.sudden = jolt / std::max(hardestBrakingBinturong(player) *
                                         C::SUDDEN_WINDOW_SECONDS,
                                     EPSILON);
      judgeKnock(player, entry, dt - now);
      // The knock breakdowns are the players' own.
      if (entry.outcome > 0 && bothPlayers)
      {
        const std::size_t otherSide = 1 - side;
        const Vector2F before{.x = entry.after.x - entry.jolt.x,
                              .y = entry.after.y - entry.jolt.y};
        const Vector2F otherAfter = paths[indices[otherSide]].velocity;
        const Vector2F otherBefore{.x = otherAfter.x - jolts[otherSide].x,
                                   .y = otherAfter.y - jolts[otherSide].y};
        ++stats.collisionKnocksBySituation[knockSituation(
            indices[side], indices[otherSide], before, otherBefore,
            scaled(add(oneAt, twoAt), 0.5F),
            getSimulatedSeconds() + static_cast<double>(now))];
        countKnockBreakdown(stats, player, players[indices[otherSide]],
                            indices[side], indices[otherSide], before,
                            otherBefore);
      }
    }
    // Who ran into whom, and when: a re-hit is read against it.
    for (std::size_t side = 0; side < 2 && bothPlayers; ++side)
    {
      players[indices[side]].lastContactSlot =
          static_cast<std::int8_t>(indices[1 - side]);
      players[indices[side]].lastContactAt =
          getSimulatedSeconds() + static_cast<double>(now);
    }
    lastCollisions.push_back(record);
    countHit(stats, jolts);
  }

  windForward(paths, colliders, dt, [this](PitchPoint from, PitchPoint to)
              { return moveBody(from, to); });
  easeOverlaps(paths, colliders);
}

namespace
{
/** A fallen body in metres: its centre, the way it lies (a unit vector),
 * and half the length of its straight part (its ends are rounded). */
struct LyingBody
{
  Vector2F centre{};
  Vector2F along{};
  float half = 0.0F;
};

LyingBody lyingBody(const MatchPitch& /*pitch*/, const MatchPlayer& player)
{
  const Vector2F along{.x = std::cos(player.lyingAngle),
                       .y = std::sin(player.lyingAngle)};
  const float alongLength = std::max(length(along), EPSILON);
  return {
      .centre = asVector(player.position),
      .along = scaled(along, 1.0F / alongLength),
      .half = std::max(0.0F, 0.5F * player.heightMetres -
                                 0.5F * MatchTuning::Body::DIAMETER_METRES)};
}

/** The nearest point of the body's middle line to `point` (metres). */
Vector2F nearestOnBody(const LyingBody& body, Vector2F point)
{
  const Vector2F offset{.x = point.x - body.centre.x,
                        .y = point.y - body.centre.y};
  const float along =
      std::clamp(dot(offset, body.along), -body.half, body.half);
  return add(body.centre, scaled(body.along, along));
}

/** When (0-1) a point moving `start` + `move` * t first comes `reach` from
 * the body's middle line, closing; touching and closing at the start: 0. */
std::optional<float> bodyContactTime(const LyingBody& body, Vector2F start,
                                     Vector2F move, float reach)
{
  const Vector2F nearest = nearestOnBody(body, start);
  if (const Vector2F gap{.x = start.x - nearest.x, .y = start.y - nearest.y};
      length(gap) <= reach)
  {
    if (dot(gap, move) < 0.0F)
    {
      return 0.0F;
    }
    return std::nullopt;
  }
  const Vector2F across{.x = -body.along.y, .y = body.along.x};
  const Vector2F offset{.x = start.x - body.centre.x,
                        .y = start.y - body.centre.y};
  const float a0 = dot(offset, body.along);
  const float b0 = dot(offset, across);
  const float da = dot(move, body.along);
  const float db = dot(move, across);
  std::optional<float> first;
  const auto take = [&first](float time)
  {
    if (time >= 0.0F && time <= 1.0F && (!first || time < *first))
    {
      first = time;
    }
  };
  // Its flat sides.
  for (const float side : {reach, -reach})
  {
    if (std::abs(db) <= EPSILON || (b0 - side) * db >= 0.0F)
    {
      continue;
    }
    const float time = (side - b0) / db;
    if (std::abs(a0 + (da * time)) <= body.half)
    {
      take(time);
    }
  }
  // Its rounded ends.
  for (const float end : {body.half, -body.half})
  {
    const Vector2F rel{.x = a0 - end, .y = b0};
    const Vector2F moving{.x = da, .y = db};
    const float a = dot(moving, moving);
    if (a <= EPSILON)
    {
      continue;
    }
    const float b = 2.0F * dot(rel, moving);
    const float c = dot(rel, rel) - (reach * reach);
    const float discriminant = (b * b) - (4.0F * a * c);
    if (discriminant < 0.0F)
    {
      continue;
    }
    take((-b - std::sqrt(discriminant)) / (2.0F * a));
  }
  return first;
}
}  // namespace

std::optional<std::pair<std::size_t, float>> MatchEngine::fallenBodyInPath(
    float seconds) const
{
  using C = MatchTuning::Collision;
  if (!anyoneFallen || state != MatchState::PLAYING ||
      ((getPossessionAttachment() != nullptr) && !hasTouchClaim()))
  {
    return std::nullopt;
  }
  const Vector2F start = asVector(ball.position);
  const Vector2F move = scaled(ball.velocity, seconds);
  const float startHeight = ball.z;
  const float reach = (0.5F * MatchTuning::Body::DIAMETER_METRES) +
                      MatchTuning::Units::BALL_RADIUS_METRES;
  std::optional<std::pair<std::size_t, float>> first;
  for (std::size_t slot = 0; slot < players.size(); ++slot)
  {
    const MatchPlayer& player = players[slot];
    if (!active(player) || !player.fallen)
    {
      continue;
    }
    const std::optional<float> time =
        bodyContactTime(lyingBody(pitch, player), start, move, reach);
    if (!time.has_value())
    {
      continue;
    }
    // Over him, it goes on.
    if (startHeight + ball.velocityZ * seconds * *time >
        C::FALLEN_BALL_BELOW_METRES)
    {
      continue;
    }
    if (!first || *time < first->second)
    {
      first = std::pair{slot, *time};
    }
  }
  return first;
}

void MatchEngine::bounceOffFallen(MatchPlayer& player)
{
  using C = MatchTuning::Collision;
  // Off the surface where it meets him (it may have been sent another way
  // on the way there: then it is not coming into him).
  const LyingBody body = lyingBody(pitch, player);
  const Vector2F at = asVector(ball.position);
  const Vector2F nearest = nearestOnBody(body, at);
  Vector2F normal{.x = at.x - nearest.x, .y = at.y - nearest.y};
  const float apart = length(normal);
  const float speed = length(ball.velocity);
  if (apart > EPSILON)
  {
    normal = scaled(normal, 1.0F / apart);
  }
  else if (speed > EPSILON)
  {
    normal = scaled(ball.velocity, -1.0F / speed);
  }
  else
  {
    return;
  }
  const float into = dot(ball.velocity, normal);
  if (into >= 0.0F)
  {
    return;
  }
  const Vector2F alongSurface = add(ball.velocity, scaled(normal, -into));
  ball.velocity = add(scaled(alongSurface, C::FALLEN_ALONG_KEPT_SHARE),
                      scaled(normal, -into * C::FALLEN_BOUNCE_BACK_SHARE));
  noteFallenDeflection(player);
}

const Player* MatchEngine::lastTouchForRestart() const
{
  if ((getPossessionState().deflectedBy != nullptr) &&
      getPossessionState().pathSince ==
          getPossessionState().deflectedPathSince &&
      getLastPossessionAttachment() == getPossessionState().deflectedAfter)
  {
    return getPossessionState().deflectedBy;
  }
  return getLastPossessionAttachment();
}

std::size_t MatchEngine::knockSituation(std::size_t slot, std::size_t otherSlot,
                                        Vector2F before, Vector2F otherBefore,
                                        Vector2F where, double at) const
{
  // Constants of the breakdown only (a measure, not a rule).
  constexpr double REHIT_SECONDS = 1.0;
  constexpr float BALL_METRES = 2.0F;
  constexpr float AIMED_METRES = 1.5F;
  constexpr float SAME_TARGET_METRES = 2.0F;
  constexpr float SAME_WAY_COSINE = 0.7071F;
  constexpr float SLOW_SPEED = 1.0F;
  const MatchPlayer& player = players[slot];
  const MatchPlayer& other = players[otherSlot];
  if (player.lastContactSlot == static_cast<std::int8_t>(otherSlot) &&
      at - player.lastContactAt <= REHIT_SECONDS)
  {
    return 0;
  }
  if (const Vector2F ballAt = asVector(ball.position);
      length({.x = ballAt.x - where.x, .y = ballAt.y - where.y}) <= BALL_METRES)
  {
    return 1;
  }
  if (distance(player.tacticalTarget, other.position) <= AIMED_METRES)
  {
    return 2;
  }
  if (player.overtaking == static_cast<std::int8_t>(otherSlot))
  {
    return 3;
  }
  const float speed = length(before);
  const float otherSpeed = length(otherBefore);
  const bool sameWay =
      speed > EPSILON && otherSpeed > EPSILON &&
      dot(before, otherBefore) / (speed * otherSpeed) >= SAME_WAY_COSINE;
  if (sameWay && distance(player.tacticalTarget, other.tacticalTarget) <=
                     SAME_TARGET_METRES)
  {
    return 4;
  }
  if (speed < SLOW_SPEED || otherSpeed < SLOW_SPEED)
  {
    return 5;
  }
  if (!sameWay)
  {
    return 6;
  }
  return 7;
}

bool MatchEngine::bounceOffDummies(MatchPlayer& player, Vector2F before)
{
  using C = MatchTuning::Collision;
  constexpr float R = MatchTuning::Body::RADIUS_METRES;
  for (const PitchKit::Dummy& dummy : kit.dummies)
  {
    // Touching it (the keep-out holds him at its radius plus his), to a
    // millimetre.
    const float reach = PitchKit::dummyShape(dummy.kind).radius + R;
    Vector2F normal{.x = player.position.x - dummy.at.x,
                    .y = player.position.y - dummy.at.y};
    const float apart = length(normal);
    if (apart > reach + 0.001F || apart <= EPSILON)
    {
      continue;
    }
    normal = scaled(normal, 1.0F / apart);
    const float into = dot(before, normal);
    if (into >= 0.0F)
    {
      continue;
    }
    // Off it as the ball is: into it reversed, a share kept; along it kept.
    const Vector2F after = add(
        before,
        scaled(normal, -(1.0F + MatchTuning::Dummy::BODY_RESTITUTION) * into));
    const Vector2F jolt{.x = after.x - before.x, .y = after.y - before.y};
    player.velocity = after;
    ++dummyBodyHits;
    // The Binturong body judges the jolt as a collision's: kept his feet
    // (a pause), a stumble or a fall, by his Balance.
    if (bodyOf(player.isHomeTeam) == BodyId::BINTURONG &&
        (player.player != nullptr))
    {
      CollisionSide side;
      side.player = player.player->getId();
      side.jolt = jolt;
      side.after = after;
      side.endsUp =
          length(after) /
          std::max(directionTopSpeedBinturong(player, after), EPSILON);
      side.sudden = length(jolt) / std::max(hardestBrakingBinturong(player) *
                                                C::SUDDEN_WINDOW_SECONDS,
                                            EPSILON);
      judgeKnock(player, side, 0.0F);
    }
    return true;
  }
  return false;
}
