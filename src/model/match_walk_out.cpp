// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Walk-outs and walk-offs (touchline plan, stage 4): nobody is placed at the
// start or the end of a half. At the match's start everyone comes out of the
// tunnel (the officials, then the teams side by side, captains first, then
// the staff), the teams line up on the halfway line facing the dugouts'
// stand and the away side files along the officials and the home line
// shaking hands; then everyone goes to the kick-off as after a goal. At
// half-time everyone walks into the tunnel and the break runs once they are
// all in; the second half's walk-out goes straight to the kick-off.

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

#include "model/lineup.h"
#include "model/match_engine.h"
#include "model/match_engine_internal.h"
#include "model/match_ground.h"
#include "model/match_tuning.h"

using namespace MatchEngineInternal;

namespace
{
using W = MatchTuning::WalkOut;

/** Facing the bottom touchline's stand (radians). */
constexpr float FACING_STAND = 0.5F * std::numbers::pi_v<float>;

/** Where a body waits in the tunnel: its file (home left, away right,
 * officials in the middle). */
Vector2F waitSpot(const MatchPitch& pitch, float file)
{
  return {.x = pitch.ground.halfway + (file * W::FILE_METRES),
          .y = pitch.ground.standY + W::WAIT_METRES};
}

float metresBetween(Vector2F a, Vector2F b)
{
  return std::hypot(a.x - b.x, a.y - b.y);
}

/** Which file of the tunnel a touchline body takes. */
float tunnelFile(TouchlineRole role, bool home)
{
  if (isOfficial(role))
  {
    return 0.0F;
  }
  return home ? -1.0F : 1.0F;
}

/** A side's slots in teamsheet order, its captain first (the vice-captain
 * when he is not on; else the teamsheet's order). */
template <typename Players>
std::vector<std::size_t> teamsheetOrder(const Players& players,
                                        const SetPieceDesignations& duties,
                                        bool home)
{
  std::vector<std::size_t> slots;
  for (std::size_t slot = 0; slot < players.size(); ++slot)
  {
    if (active(players[slot]) && players[slot].isHomeTeam == home)
    {
      slots.push_back(slot);
    }
  }
  for (const SetPieceDuty duty :
       {SetPieceDuty::Captain, SetPieceDuty::ViceCaptain})
  {
    const PlayerID id =
        duties[static_cast<std::size_t>(std::to_underlying(duty))];
    const auto found = std::ranges::find_if(
        slots, [&](std::size_t slot)
        { return id != 0 && players[slot].player->getId() == id; });
    if (found == slots.end())
    {
      continue;
    }
    std::rotate(slots.begin(), found, found + 1);
    break;
  }
  return slots;
}

/** An official's place in the line-up, from the left: top assistant,
 * referee, bottom assistant, fourth official. */
float officialPlace(const TouchlinePerson& person)
{
  if (person.role == TouchlineRole::REFEREE)
  {
    return 1.0F;
  }
  if (person.role == TouchlineRole::FOURTH_OFFICIAL)
  {
    return 3.0F;
  }
  return person.topLine ? 0.0F : 2.0F;
}

/** A body knocked about moves as a player's does; false when it is not. */
template <typename Fall, typename Stumble, typename Coast>
bool stepKnockedAbout(const MatchPlayer& body, const Fall& fall,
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
  else if (body.collisionPause > 0.0F)
  {
    coast();
  }
  else
  {
    return false;
  }
  return true;
}

/** Where a player is heading in a walk-out or walk-off. */
struct WalkerAim
{
  Vector2F target{};
  bool waits = false;
  bool facesStand = false;
};

/** An away player in the handshake: along the lane in front of the line, a
 * hand at a time, then to his kick-off position. */
template <typename KickOffSpot>
WalkerAim handshakeAim(WalkState& walk, std::size_t slot, Vector2F at, float dt,
                       const KickOffSpot& kickOffSpot)
{
  WalkerAim aim{.target = walk.playerSpot[slot], .facesStand = true};
  const auto walker = std::ranges::find(walk.walkers, slot);
  if (walker == walk.walkers.end())
  {
    return aim;
  }
  if (const auto rank = static_cast<float>(walker - walk.walkers.begin());
      walk.seconds < rank * W::HANDSHAKE_START_SECONDS)
  {
    return aim;
  }
  aim.facesStand = false;
  if (walk.through[slot])
  {
    aim.target = kickOffSpot();
    return aim;
  }
  const float laneY = walk.playerSpot[slot].y + W::HANDSHAKE_LANE_METRES;
  std::size_t& hand = walk.nextHand[slot];
  aim.target = {.x = walk.hands[hand], .y = laneY};
  if (!(metresBetween(at, aim.target) <= W::ARRIVED_METRES))
  {
    return aim;
  }
  walk.handPause[slot] += dt;
  if (walk.handPause[slot] >= W::HANDSHAKE_PAUSE_SECONDS)
  {
    walk.handPause[slot] = 0.0F;
    if (++hand >= walk.hands.size())
    {
      walk.through[slot] = true;
    }
  }
  return aim;
}

/** Where the player in `slot` is heading in this phase. */
template <typename KickOffSpot>
WalkerAim walkerAim(WalkState& walk, const MatchPitch& pitch,
                    const MatchPlayer& player, std::size_t slot, float dt,
                    const KickOffSpot& kickOffSpot)
{
  const Vector2F at = asVector(player.position);
  const bool lineUp = walk.lineUp;
  const float file = player.isHomeTeam ? -1.0F : 1.0F;
  WalkerAim aim{.target = at};
  using enum WalkPhase;
  switch (walk.phase)
  {
    case OFF:
      aim.waits = MatchEngineInternal::deepInTunnel(pitch, player.position);
      aim.target = waitSpot(pitch, file);
      break;
    case IN:
      aim.waits = true;
      break;
    case OUT:
      aim.waits = walk.seconds < walk.playerRelease[slot];
      aim.target = lineUp ? walk.playerSpot[slot] : kickOffSpot();
      aim.facesStand =
          lineUp && metresBetween(at, aim.target) <= W::ARRIVED_METRES;
      break;
    case LINED_UP:
      aim.target = walk.playerSpot[slot];
      aim.facesStand = true;
      break;
    case HANDSHAKE:
      aim = handshakeAim(walk, slot, at, dt, kickOffSpot);
      break;
    case NONE:
      break;
  }
  return aim;
}

/** Whether everyone is on his line-up spot (the officials too). */
template <typename Players, typename Bodies, typename People>
bool everyoneLinedUp(const WalkState& walk, const Players& players,
                     const Bodies& bodies, const People& people)
{
  bool lined = true;
  for (std::size_t slot = 0; slot < players.size(); ++slot)
  {
    if (active(players[slot]) &&
        metresBetween(asVector(players[slot].position), walk.playerSpot[slot]) >
            W::ARRIVED_METRES)
    {
      lined = false;
    }
  }
  for (std::size_t index = 0; index < bodies.size(); ++index)
  {
    if (isOfficial(people[index].role) &&
        metresBetween(asVector(bodies[index].position),
                      walk.touchlineSpot[index]) > W::ARRIVED_METRES)
    {
      lined = false;
    }
  }
  return lined;
}

/** The nearest team-mate who can take over a restart from `leaver`. */
template <typename Players, typename Leaving>
MatchPlayer* nearestTeammate(Players& players, const MatchPlayer& leaver,
                             bool home, PitchPoint ball, const Leaving& leaving)
{
  MatchPlayer* nearest = nullptr;
  float best = std::numeric_limits<float>::max();
  for (MatchPlayer& other : players)
  {
    if (!active(other) || other.isHomeTeam != home || &other == &leaver ||
        leaving(other))
    {
      continue;
    }
    const float gap = distance(other.position, ball);
    if (gap < best)
    {
      best = gap;
      nearest = &other;
    }
  }
  return nearest;
}

/** Out of the hands of a taker leaving: the ball drops where he held it;
 * false when nobody was holding it. */
bool dropCarriedBall(DeadBallReturn& deadBall)
{
  if (!deadBall.active || (deadBall.phase != DeadBallReturn::Phase::CARRIED &&
                           deadBall.phase != DeadBallReturn::Phase::LIFTED))
  {
    return false;
  }
  deadBall.phase = DeadBallReturn::Phase::LOOSE;
  deadBall.seconds = 0.0F;
  return true;
}

/** The player coming on takes over the waiting body's place and movement. */
template <typename Stand>
void takeOverBody(MatchPlayer& player, const MatchPlayer& sub,
                  const Stand& stand)
{
  player.position = sub.position;
  player.velocity = sub.velocity;
  player.facingAngle = sub.facingAngle;
  player.targetAngle = sub.targetAngle;
  player.movementTarget = sub.position;
  player.tacticalTarget = sub.position;
  if (player.fallen)
  {
    stand(player);
  }
  player.stumbleSeconds = 0.0F;
  player.collisionPause = 0.0F;
}

/** On to the next phase of a walk-out or walk-off once its own is done. */
template <typename AllIn, typename LinedUp, typename AllOut,
          typename AllThrough, typename Finish>
void advanceWalk(WalkState& walk, bool timedOut, const AllIn& allIn,
                 const LinedUp& linedUp, const AllOut& allOut,
                 const AllThrough& allThrough, const Finish& finish)
{
  const auto enter = [&walk](WalkPhase phase)
  {
    walk.phase = phase;
    walk.seconds = 0.0F;
  };
  using enum WalkPhase;
  switch (walk.phase)
  {
    case OFF:
      if (const bool in = allIn(); in || timedOut)
      {
        enter(IN);
      }
      break;
    case OUT:
      if (walk.lineUp)
      {
        if (const bool lined = linedUp(); lined || timedOut)
        {
          enter(LINED_UP);
        }
      }
      // Second half: on once every player is out through the boards.
      else if (const bool out = allOut(); out || timedOut)
      {
        finish();
      }
      break;
    case LINED_UP:
      if (walk.seconds >= W::LINED_UP_SECONDS)
      {
        enter(HANDSHAKE);
      }
      break;
    case HANDSHAKE:
      if (const bool done = allThrough(); done || timedOut)
      {
        finish();
      }
      break;
    case IN:
    case NONE:
      break;
  }
}

template <typename Positions>
void recordPosition(Positions& positions, std::size_t slot, PitchPoint at)
{
  if (slot < positions.size())
  {
    positions[slot] = at;
  }
}
}  // namespace

bool MatchEngine::walksOut() const
{
  return outOfPlayId == OutOfPlayId::BINTURONG &&
         bodyOf(true) == BodyId::BINTURONG &&
         bodyOf(false) == BodyId::BINTURONG;
}

void MatchEngine::beginWalkOut(bool homeKickingOff, bool lineUp)
{
  // The kick-off's own set-up, without placing anyone: the ball stays
  // where it is (the taker fetches it once everyone is out).
  restartIsSetPiece = false;
  pendingAdvantage.active = false;
  restartTakerIndex.reset();
  restartLineUp.reset();
  deadBall = {};
  clearPossession();
  clearShooterHistory();
  state = MatchState::KICK_OFF;
  kickOffWalkIn = false;
  setPieceTimer = MatchTuning::Timing::KICKOFF_DELAY_SECONDS;
  walk.phase = WalkPhase::OUT;
  walk.seconds = 0.0F;
  walk.lineUp = lineUp;
  walk.homeKicksOff = homeKickingOff;

  const std::vector<std::size_t> home =
      teamsheetOrder(players, designations[0], true);
  const std::vector<std::size_t> away =
      teamsheetOrder(players, designations[1], false);

  // Out one after another: the officials, the teams side by side, the staff.
  walk.playerRelease.assign(players.size(), 0.0F);
  walk.touchlineRelease.assign(touchlineBodies.size(), 0.0F);
  walk.playerSpot.assign(players.size(), {});
  walk.touchlineSpot.assign(touchlineBodies.size(), {});
  float next = 0.0F;
  std::vector<std::size_t> officials;
  for (const TouchlineRole role :
       {TouchlineRole::REFEREE, TouchlineRole::ASSISTANT_REFEREE,
        TouchlineRole::FOURTH_OFFICIAL})
  {
    for (std::size_t index = 0; index < touchlinePeople.size(); ++index)
    {
      if (touchlinePeople[index].role == role)
      {
        walk.touchlineRelease[index] = next;
        next += W::RELEASE_SECONDS;
        officials.push_back(index);
      }
    }
  }
  for (std::size_t rank = 0; rank < std::max(home.size(), away.size()); ++rank)
  {
    if (rank < home.size())
    {
      walk.playerRelease[home[rank]] = next;
    }
    if (rank < away.size())
    {
      walk.playerRelease[away[rank]] = next;
    }
    next += W::RELEASE_SECONDS;
  }
  std::array<float, 2> staff{next, next};
  for (std::size_t index = 0; index < touchlinePeople.size(); ++index)
  {
    if (isOfficial(touchlinePeople[index].role))
    {
      continue;
    }
    float& side = staff[touchlineBodies[index].isHomeTeam ? 0 : 1];
    walk.touchlineRelease[index] = side;
    side += W::RELEASE_SECONDS;
  }

  // The line-up: the officials in the middle (assistant, referee,
  // assistant, fourth official from the left), each team out from them,
  // its captain nearest.
  const float lineY = pitch.width - W::LINE_IN_METRES;
  for (const std::size_t index : officials)
  {
    const float place = officialPlace(touchlinePeople[index]);
    walk.touchlineSpot[index] = {
        .x = pitch.ground.halfway +
             ((place - 1.5F) * W::OFFICIAL_SPACING_METRES),
        .y = lineY};
  }
  const float teamStart =
      (1.5F * W::OFFICIAL_SPACING_METRES) + W::TEAM_FROM_OFFICIALS_METRES;
  for (std::size_t rank = 0; rank < home.size(); ++rank)
  {
    walk.playerSpot[home[rank]] = {
        .x = pitch.ground.halfway - teamStart -
             (static_cast<float>(rank) * W::PLAYER_SPACING_METRES),
        .y = lineY};
  }
  for (std::size_t rank = 0; rank < away.size(); ++rank)
  {
    walk.playerSpot[away[rank]] = {
        .x = pitch.ground.halfway + teamStart +
             (static_cast<float>(rank) * W::PLAYER_SPACING_METRES),
        .y = lineY};
  }

  // The handshake: the away side walks, along the officials then the home
  // line (right to left).
  walk.walkers = away;
  walk.hands.clear();
  for (const std::size_t index : officials)
  {
    walk.hands.push_back(walk.touchlineSpot[index].x);
  }
  for (const std::size_t slot : home)
  {
    walk.hands.push_back(walk.playerSpot[slot].x);
  }
  std::ranges::sort(walk.hands, std::greater<>());
  walk.nextHand.assign(players.size(), 0);
  walk.handPause.assign(players.size(), 0.0F);
  walk.through.assign(players.size(), false);

  for (MatchPlayer& player : players)
  {
    if (!active(player))
    {
      continue;
    }
    player.intent = PlayerIntent::HOLD_SHAPE;
    player.isPressing = false;
    player.isMakingRun = false;
    player.facingRequested = false;
  }
  for (TouchlinePerson& person : touchlinePeople)
  {
    person.seated = false;
  }
  updateTeamPhases();
}

void MatchEngine::startInTunnel()
{
  // Before a ball is kicked: everyone starts in the dressing room's end of
  // the tunnel, out of sight.
  const auto wait = [this](MatchPlayer& body, float file)
  {
    body.position = asPoint(waitSpot(pitch, file));
    body.velocity = {.x = 0.0F, .y = 0.0F};
    body.movementTarget = body.position;
    body.tacticalTarget = body.position;
    body.facingAngle = -FACING_STAND;
    body.targetAngle = body.facingAngle;
  };
  for (MatchPlayer& player : players)
  {
    if (active(player))
    {
      wait(player, player.isHomeTeam ? -1.0F : 1.0F);
    }
  }
  for (std::size_t index = 0; index < touchlineBodies.size(); ++index)
  {
    wait(touchlineBodies[index], tunnelFile(touchlinePeople[index].role,
                                            touchlineBodies[index].isHomeTeam));
    if (index < touchlineStepStart.size())
    {
      touchlineStepStart[index] = touchlineBodies[index].position;
    }
  }
  beginWalkOut(true, true);
}

void MatchEngine::beginWalkOff()
{
  walk.phase = WalkPhase::OFF;
  walk.seconds = 0.0F;
  // A change under way at the whistle: made in the tunnel instead (one
  // already coming on is made).
  std::erase_if(
      pendingSubstitutions, [](const PendingSubstitution& pending)
      { return pending.stage == PendingSubstitution::Stage::ENTERING; });
  for (PendingSubstitution& pending : pendingSubstitutions)
  {
    pending.stage = PendingSubstitution::Stage::WAITING;
  }
  for (MatchPlayer& player : players)
  {
    player.facingRequested = false;
    player.intent = PlayerIntent::HOLD_SHAPE;
  }
  for (TouchlinePerson& person : touchlinePeople)
  {
    person.seated = false;
  }
}

std::pair<bool, std::optional<Vector2F>> MatchEngine::touchlineWalk(
    std::size_t index) const
{
  const MatchPlayer& body = touchlineBodies[index];
  const TouchlinePerson& person = touchlinePeople[index];
  const float file = tunnelFile(person.role, body.isHomeTeam);
  // Sent off: into the tunnel, and he stays in.
  if (person.role == TouchlineRole::SENT_OFF)
  {
    if (deepInTunnel(body.position))
    {
      return {true, std::nullopt};
    }
    return {false, waitSpot(pitch, file)};
  }
  using enum WalkPhase;
  switch (walk.phase)
  {
    case OFF:
      // In: once deep in the tunnel he stays there.
      if (deepInTunnel(body.position))
      {
        return {true, std::nullopt};
      }
      return {false, waitSpot(pitch, file)};
    case IN:
      return {true, std::nullopt};
    case OUT:
    case LINED_UP:
    case HANDSHAKE:
    {
      if (const float release = index < walk.touchlineRelease.size()
                                    ? walk.touchlineRelease[index]
                                    : 0.0F;
          walk.phase == OUT && walk.seconds < release)
      {
        return {true, std::nullopt};
      }
      // The officials to the line-up; everyone else to his usual place.
      if (walk.lineUp && isOfficial(person.role) &&
          index < walk.touchlineSpot.size())
      {
        return {false, walk.touchlineSpot[index]};
      }
      return {false, std::nullopt};
    }
    case NONE:
      break;
  }
  return {false, std::nullopt};
}

void MatchEngine::updateWalk(float dt)
{
  walk.seconds += dt;
  rememberStepStart();
  std::array<std::uint8_t, 32> batch{};
  std::size_t batched = 0;
  for (std::size_t slot = 0; slot < players.size() && slot < batch.size();
       ++slot)
  {
    MatchPlayer& player = players[slot];
    if (!active(player))
    {
      continue;
    }
    const Vector2F at = asVector(player.position);
    const auto kickOffSpot = [this, &player]
    { return asVector(kickOffPosition(player)); };
    const WalkerAim aim = walkerAim(walk, pitch, player, slot, dt, kickOffSpot);
    if (aim.waits)
    {
      player.velocity = {.x = 0.0F, .y = 0.0F};
      continue;
    }
    player.movementTarget = asPoint(routeViaTunnel(at, aim.target));
    player.tacticalTarget = player.movementTarget;
    player.targetVelocity = {.x = 0.0F, .y = 0.0F};
    player.routeWaypoints = 0;
    player.arriveAtSpeed = false;
    player.urgentMovement = false;
    player.facingRequested = aim.facesStand;
    player.facingRequest = FACING_STAND;
    if (!stepKnockedAbout(
            player, [this, &player, &dt] { fallenBinturong(player, dt); },
            [this, &player, &dt] { stumbleBinturong(player, dt); },
            [this, &player, &dt] { coastBinturong(player, dt); }))
    {
      batch[batched++] = static_cast<std::uint8_t>(slot);
    }
  }
  movePlayers(batch.data(), batched, dt, true);
  updateTouchline(dt);
  collidePlayers(dt);
  advanceWalkPhase();
}

void MatchEngine::advanceWalkPhase()
{
  // On to the next phase.
  const bool timedOut = walk.seconds >= W::PHASE_LIMIT_SECONDS;
  advanceWalk(
      walk, timedOut,
      [this]
      {
        const bool playersIn = std::ranges::all_of(
            players, [this](const MatchPlayer& player)
            { return !active(player) || deepInTunnel(player.position); });
        return playersIn && std::ranges::all_of(
                                touchlineBodies, [this](const MatchPlayer& body)
                                { return deepInTunnel(body.position); });
      },
      [this]
      {
        return everyoneLinedUp(walk, players, touchlineBodies, touchlinePeople);
      },
      [this]
      {
        return std::ranges::all_of(
            players, [this](const MatchPlayer& player)
            { return player.position.y < pitch.ground.boardsY - 0.5F; });
      },
      [this]
      {
        return std::ranges::all_of(
            walk.walkers, [this](std::size_t slot)
            { return !active(players[slot]) || walk.through[slot]; });
      },
      [this] { finishWalkOut(); });
}

// --- Substitutions on foot (stage 5) ----------------------------------------

bool MatchEngine::performSubstitution(MatchPlayer& outgoing,
                                      const Player* inPlayer,
                                      SubstitutionReason reason)
{
  // Without walk-outs, or in the tunnel at half-time: at once.
  if (const bool inTunnel =
          state == MatchState::HALF_TIME && walk.phase == WalkPhase::IN;
      !walksOut() || inTunnel)
  {
    MatchPlayer before = outgoing;
    const bool done = applySubstitution(outgoing, inPlayer, reason);
    if (done && walksOut())
    {
      benchSubstitutedPlayer(before);
    }
    return done;
  }
  if ((inPlayer == nullptr) || !active(outgoing) ||
      !canSubstitute(outgoing.isHomeTeam))
  {
    return false;
  }
  const std::size_t slot = slotOf(outgoing);
  for (const PendingSubstitution& pending : pendingSubstitutions)
  {
    if (pending.slot == slot || pending.incoming == inPlayer)
    {
      return false;
    }
  }
  // He is no longer on the bench to be picked; the change is under way.
  std::erase(outgoing.isHomeTeam ? homeBench : awayBench, inPlayer);
  PendingSubstitution& pending = pendingSubstitutions.emplace_back();
  pending.slot = slot;
  pending.incoming = inPlayer;
  pending.reason = reason;
  pending.stage = PendingSubstitution::Stage::WAITING;
  updateSubstitutions(0.0F);
  return true;
}

Vector2F MatchEngine::substituteWaitSpot(bool home,
                                         const Player* incoming) const
{
  // On the touchline at halfway, his side of the fourth official, 1 m in
  // from the edge of his technical area (agreed). Several waiting (user):
  // a queue along the touchline away from halfway, in the order the
  // changes were made, closing up as each goes on.
  std::size_t place = 0;
  for (const PendingSubstitution& pending : pendingSubstitutions)
  {
    if (pending.incoming == incoming)
    {
      break;
    }
    if (pending.stage != PendingSubstitution::Stage::ENTERING &&
        pending.slot < players.size() &&
        players[pending.slot].isHomeTeam == home)
    {
      ++place;
    }
  }
  const float along = W::SUB_QUEUE_SPACING_METRES * static_cast<float>(place);
  const float x =
      home
          ? pitch.ground.technicalAreas[0].x1 + W::SUB_FROM_AREA_METRES - along
          : pitch.ground.technicalAreas[1].x0 - W::SUB_FROM_AREA_METRES + along;
  return {.x = x, .y = pitch.width + W::SUB_OUT_METRES};
}

const PendingSubstitution* MatchEngine::leavingFrom(std::size_t slot) const
{
  for (const PendingSubstitution& pending : pendingSubstitutions)
  {
    if (pending.slot == slot &&
        pending.stage == PendingSubstitution::Stage::LEAVING)
    {
      return &pending;
    }
  }
  return nullptr;
}

const PendingSubstitution* MatchEngine::comingOn(const Player* player) const
{
  for (const PendingSubstitution& pending : pendingSubstitutions)
  {
    if (pending.incoming == player &&
        pending.stage != PendingSubstitution::Stage::ENTERING)
    {
      return &pending;
    }
  }
  return nullptr;
}

bool MatchEngine::substitutionHoldsRestart() const
{
  // Any change under way at a stoppage: until its sub is on.
  return std::ranges::any_of(pendingSubstitutions,
                             [this](const PendingSubstitution& pending)
                             {
                               return pending.stage !=
                                          PendingSubstitution::Stage::WAITING ||
                                      state != MatchState::PLAYING;
                             });
}

void MatchEngine::updateSubstitutions(float dt)
{
  for (std::size_t index = 0; index < pendingSubstitutions.size();)
  {
    if (updateSubstitution(index, dt))
    {
      ++index;
    }
  }
}

void MatchEngine::dropSubstitution(std::size_t index)
{
  pendingSubstitutions.erase(pendingSubstitutions.begin() +
                             static_cast<std::ptrdiff_t>(index));
}

void MatchEngine::sitBackDown(bool home, const Player* incoming)
{
  (home ? homeBench : awayBench).push_back(incoming);
}

void MatchEngine::handOverRestart(const MatchPlayer& leaver)
{
  if (restartTaker() != &leaver)
  {
    return;
  }
  setRestartTaker(
      nearestTeammate(players, leaver, leaver.isHomeTeam, ball.position,
                      [this](const MatchPlayer& other)
                      { return leavingFrom(slotOf(other)) != nullptr; }));
  if (!dropCarriedBall(deadBall) && getPossessionAttachment() == leaver.player)
  {
    clearPossession();
  }
}

void MatchEngine::putBodyAt(MatchPlayer& body, PitchPoint at)
{
  if (body.fallen)
  {
    standUp(body);
  }
  body.position = at;
  body.velocity = {.x = 0.0F, .y = 0.0F};
  body.stumbleSeconds = 0.0F;
  body.collisionPause = 0.0F;
}

bool MatchEngine::updateSubstitution(std::size_t index, float dt)
{
  using Stage = PendingSubstitution::Stage;
  const bool waiting = pendingSubstitutions[index].stage == Stage::WAITING;
  // Asked for in play and still waiting at half-time: made in the tunnel.
  if (waiting && state == MatchState::HALF_TIME && walk.phase == WalkPhase::IN)
  {
    substituteInTunnel(index);
    return false;
  }
  // Play has stopped: off he goes, at the nearest point of the boundary.
  if (waiting && state != MatchState::PLAYING &&
      state != MatchState::HALF_TIME && walk.phase == WalkPhase::NONE &&
      !startLeaving(index))
  {
    return false;
  }
  // Sent off on his way: the change lapses; the sub sits down again.
  const PendingSubstitution& pending = pendingSubstitutions[index];
  const MatchPlayer& player = players[pending.slot];
  if (pending.stage != Stage::WAITING && !active(player))
  {
    if (pending.stage == Stage::LEAVING)
    {
      sitBackDown(player.isHomeTeam, pending.incoming);
    }
    dropSubstitution(index);
    return false;
  }
  return changeOverAtLine(index, dt) && !finishEntering(index);
}

void MatchEngine::substituteInTunnel(std::size_t index)
{
  const PendingSubstitution made = pendingSubstitutions[index];
  MatchPlayer& player = players[made.slot];
  const bool home = player.isHomeTeam;
  dropSubstitution(index);
  const MatchPlayer before = player;
  if (!active(player) || !applySubstitution(player, made.incoming, made.reason))
  {
    sitBackDown(home, made.incoming);
    return;
  }
  benchSubstitutedPlayer(before);
  if (made.moveToSlot)
  {
    executeCommand(*made.moveToSlot);
  }
}

bool MatchEngine::startLeaving(std::size_t index)
{
  PendingSubstitution& pending = pendingSubstitutions[index];
  const MatchPlayer& player = players[pending.slot];
  if (const bool home = player.isHomeTeam;
      !active(player) || !canSubstitute(home))
  {
    // No longer possible (sent off meanwhile, or no window left): the
    // sub stays on the bench.
    sitBackDown(home, pending.incoming);
    dropSubstitution(index);
    return false;
  }
  pending.exit = nearestExit(asVector(player.position));
  pending.stage = PendingSubstitution::Stage::LEAVING;
  if (deadBall.fetcherIndex == pending.slot)
  {
    deadBall.fetcherIndex.reset();
  }
  // The player going off takes no restart: another does.
  handOverRestart(player);
  return true;
}

bool MatchEngine::changeOverAtLine(std::size_t index, float dt)
{
  PendingSubstitution& pending = pendingSubstitutions[index];
  MatchPlayer& player = players[pending.slot];
  // Over the line, the sub at his spot: the sub takes his slot (each
  // keeps his own body).
  MatchPlayer* sub = nullptr;
  for (MatchPlayer& body : touchlineBodies)
  {
    if (body.player == pending.incoming)
    {
      sub = &body;
    }
  }
  const Vector2F waitSpot =
      substituteWaitSpot(player.isHomeTeam, pending.incoming);
  // Safety net (user): a change holding up play over a minute is done at
  // once, the player going off put over the line and the sub on his spot.
  if (pending.stage != PendingSubstitution::Stage::WAITING)
  {
    pending.seconds += dt;
  }
  if (pending.stage != PendingSubstitution::Stage::LEAVING)
  {
    return true;
  }
  if (pending.seconds >= W::SUBSTITUTION_LIMIT_SECONDS)
  {
    putBodyAt(player, asPoint(pending.exit));
    if (sub != nullptr)
    {
      putBodyAt(*sub, asPoint(waitSpot));
    }
  }
  const bool subReady =
      (sub == nullptr) || std::hypot(sub->position.x - waitSpot.x,
                                     sub->position.y - waitSpot.y) <= 1.0F;
  // Wholly over the lines: his body's edge past them.
  const float edge = 0.5F * MatchTuning::Body::DIAMETER_METRES;
  const Vector2F at = asVector(player.position);
  const bool outside = at.x < -edge || at.x > pitch.length + edge ||
                       at.y < -edge || at.y > pitch.width + edge;
  return !subReady || !outside || bringOn(index, sub);
}

bool MatchEngine::bringOn(std::size_t index, MatchPlayer* sub)
{
  PendingSubstitution& pending = pendingSubstitutions[index];
  MatchPlayer& player = players[pending.slot];
  const MatchPlayer leaving = player;
  pending.stage = PendingSubstitution::Stage::ENTERING;
  if (sub != nullptr)
  {
    takeOverBody(player, *sub, [this](MatchPlayer& body) { standUp(body); });
    recordPosition(previousPlayerPositions, pending.slot, player.position);
    recordPosition(stepStartPositions, pending.slot, player.position);
  }
  if (!applySubstitution(player, pending.incoming, pending.reason))
  {
    // Refused at the last (should not happen): he stays on.
    player = leaving;
    sitBackDown(leaving.isHomeTeam, pending.incoming);
    dropSubstitution(index);
    return false;
  }
  benchSubstitutedPlayer(leaving);
  // On to the pitch: to his place in the shape (at a kick-off, his
  // kick-off position); a restart's own targets take over from there.
  player.movementTarget = state == MatchState::KICK_OFF
                              ? kickOffPosition(player)
                              : player.basePosition;
  player.tacticalTarget = player.movementTarget;
  PendingSubstitution& entering = pendingSubstitutions[index];
  if (entering.moveToSlot)
  {
    const MatchCommandRecord move = *entering.moveToSlot;
    entering.moveToSlot.reset();
    executeCommand(move);
  }
  return true;
}

bool MatchEngine::finishEntering(std::size_t index)
{
  const PendingSubstitution& entering = pendingSubstitutions[index];
  if (entering.stage != PendingSubstitution::Stage::ENTERING)
  {
    return false;
  }
  MatchPlayer& coming = players[entering.slot];
  // Overdue coming on: put on his place.
  if (entering.seconds >= W::SUBSTITUTION_LIMIT_SECONDS)
  {
    putBodyAt(coming, clampToPitch(coming.movementTarget));
  }
  // Wholly inside the lines: the change is made.
  const float edge = 0.5F * MatchTuning::Body::DIAMETER_METRES;
  if (const Vector2F at = asVector(coming.position);
      at.x <= edge || at.x >= pitch.length - edge || at.y <= edge ||
      at.y >= pitch.width - edge)
  {
    return false;
  }
  dropSubstitution(index);
  return true;
}

void MatchEngine::benchSubstitutedPlayer(const MatchPlayer& body)
{
  using T = MatchTuning::TouchlinePeople;
  const bool home = body.isHomeTeam;
  const MatchGround::Rect& dugout = pitch.ground.dugouts[home ? 0 : 1];
  // The first free seat from the dugout's halfway end.
  const float end = home ? dugout.x1 : dugout.x0;
  const float inward = home ? -1.0F : 1.0F;
  float seatX = end + (inward * T::FIRST_SEAT_METRES);
  for (int seat = 0; seat < 64; ++seat)
  {
    seatX = end + inward * (T::FIRST_SEAT_METRES +
                            T::SEAT_SPACING_METRES * static_cast<float>(seat));
    bool taken = false;
    for (std::size_t index = 0; index < touchlinePeople.size(); ++index)
    {
      if (touchlineBodies[index].isHomeTeam == home &&
          touchlinePeople[index].role != TouchlineRole::MANAGER &&
          !isOfficial(touchlinePeople[index].role) &&
          std::abs(touchlinePeople[index].seat.x - seatX) < 0.1F)
      {
        taken = true;
      }
    }
    if (!taken)
    {
      break;
    }
  }
  MatchPlayer& bench = touchlineBodies.emplace_back(body);
  bench.onPitch = false;
  bench.isGoalkeeper = false;
  bench.intent = PlayerIntent::HOLD_SHAPE;
  bench.facingRequested = false;
  TouchlinePerson& person = touchlinePeople.emplace_back();
  person.role = TouchlineRole::SUBSTITUTE;
  person.seat =
      asPoint({.x = seatX,
               .y = pitch.ground.standY - MatchTuning::Body::RADIUS_METRES});
  person.seated = false;
  // Off at the boundary: round the pitch's edge to his technical area. In
  // the tunnel (a half-time change): out with the staff.
  person.walkingRound = !deepInTunnel(body.position);
  previousTouchlinePositions.push_back(body.position);
  previousTouchlineFacingAngles.push_back(body.facingAngle);
  touchlineStepStart.push_back(body.position);
}

// --- Sendings-off on foot (stage 6) ------------------------------------------

void MatchEngine::sendToTunnel(const MatchPlayer& body)
{
  // He walks from where he is, as he is moving: off at the nearest point of
  // the boundary (`seat`), then round the pitch's edge to the tunnel.
  MatchPlayer& off = touchlineBodies.emplace_back(body);
  off.onPitch = false;
  off.isGoalkeeper = false;
  off.isPressing = false;
  off.isMakingRun = false;
  off.facingRequested = false;
  off.intent = PlayerIntent::HOLD_SHAPE;
  TouchlinePerson& person = touchlinePeople.emplace_back();
  person.role = TouchlineRole::SENT_OFF;
  person.seat = asPoint(nearestExit(asVector(body.position)));
  person.walkingRound = true;
  previousTouchlinePositions.push_back(body.position);
  previousTouchlineFacingAngles.push_back(body.facingAngle);
  touchlineStepStart.push_back(body.position);
}

bool MatchEngine::sentOffStillOn() const
{
  // Until his body is wholly over a line.
  const float edge = MatchTuning::Body::RADIUS_METRES;
  for (std::size_t index = 0; index < touchlinePeople.size(); ++index)
  {
    if (touchlinePeople[index].role != TouchlineRole::SENT_OFF)
    {
      continue;
    }
    const Vector2F at = asVector(touchlineBodies[index].position);
    if (at.x > -edge && at.x < pitch.length + edge && at.y > -edge &&
        at.y < pitch.width + edge)
    {
      return true;
    }
  }
  return false;
}

void MatchEngine::finishWalkOut()
{
  walk.phase = WalkPhase::NONE;
  walk.seconds = 0.0F;
  for (MatchPlayer& player : players)
  {
    player.facingRequested = false;
  }
  // As after a goal: everyone to his kick-off position, the taker to the
  // ball, the kick-off once all are there (kickOffReadyBinturong).
  kickOffAfterGoalBinturong(walk.homeKicksOff);
}
