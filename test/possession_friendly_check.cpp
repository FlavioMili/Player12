// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Offline public-API scenarios: friendly takeover and delivery eligibility.
#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <numbers>
#include <utility>
#include <vector>

#include "model/match_engine.h"
#include "model/match_pitch.h"
#include "model/player.h"
#include "tools/lab_fixtures.h"

namespace
{
// Tests play on a match pitch, placed by fractions of it.
const MatchPitch& PITCH = MatchPitch::matchSize();

constexpr float HALF_TURN = std::numbers::pi_v<float>;

void useBinturong(MatchEngine& engine)
{
  engine.setBrain(true, BrainId::BINTURONG);
  engine.setBrain(false, BrainId::BINTURONG);
  engine.setBody(true, BodyId::BINTURONG);
  engine.setBody(false, BodyId::BINTURONG);
}

// Fill the first free of the two places.
void takePlace(PlayerID id, PlayerID& first, PlayerID& second)
{
  if (first == 0u)
  {
    first = id;
  }
  else if (second == 0u)
  {
    second = id;
  }
}

void removeAllExcept(MatchEngine& engine, std::initializer_list<PlayerID> kept)
{
  for (const auto& p : engine.getPlayers())
  {
    if ((p.player != nullptr) &&
        std::ranges::find(kept, p.player->getId()) == kept.end())
    {
      engine.removeBeforeKickOff(p.player->getId());
    }
  }
}

MatchScenario takeoverScenario(bool delivery, float sign, PlayerID owner,
                               PlayerID friendId, PitchPoint at)
{
  MatchScenario scenario;
  scenario.carrierId = delivery ? 0 : owner;
  scenario.ballPosition = at;
  scenario.players = {
      {.playerId = owner, .position = at, .makingRun = false},
      {.playerId = friendId,
       .position = PitchPoint{at.x + ((delivery ? sign : 1.0F) * 0.70F), at.y},
       .makingRun = false}};
  if (delivery)
  {
    scenario.players[0].position.x += sign * 10.0F;
    scenario.players[1].position.x += sign * 1.3F;
  }
  return scenario;
}

void checkReceiverSelected(const MatchEngine& engine, PlayerID friendId,
                           int& failures)
{
  for (const auto& p : engine.getPlayers())
  {
    if ((p.player != nullptr) && p.player->getId() == friendId &&
        p.intent != PlayerIntent::RECEIVE_PASS)
    {
      std::cerr << "FAIL: nearer non-receiver was not selected to "
                   "receive\n";
      ++failures;
    }
  }
}

// Returns whether the second player touched the ball.
bool playTakeover(MatchEngine& engine, bool delivery, PossessionId policy,
                  PlayerID friendId, int& failures)
{
  bool touched = false;
  for (int step = 0; step < (delivery ? 7 : 4); ++step)
  {
    engine.advance(0.1F);
    if (delivery && step == 0 && policy == PossessionId::BINTURONG)
    {
      checkReceiverSelected(engine, friendId, failures);
    }
    if (const auto* stats = engine.findPlayerStats(friendId))
    {
      touched = touched || stats->touches > 0;
    }
  }
  return touched;
}

void checkNoContest(const MatchEngine& engine, int& failures)
{
  if (const auto& stats = engine.getStats();
      (stats.homeTackles != 0) || (stats.awayTackles != 0))
  {
    ++failures;
  }
  for (const auto& p : engine.getPlayerStats())
  {
    if (p.interceptions != 0)
    {
      ++failures;
    }
  }
}

// False when the drill cannot be started.
bool checkTakeover(const Lineup& home, const Lineup& away,
                   const StatsConfig& config, bool mirror, bool delivery,
                   PossessionId policy, int& failures)
{
  MatchEngine engine(home, away, Strategy{}, Strategy{}, config, 27,
                     HandshakeId::BINTURONG, policy);
  useBinturong(engine);
  engine.setBallPhysics(BallPhysicsId::BINTURONG);
  PlayerID owner = 0;
  PlayerID friendId = 0;
  for (const auto& p : engine.getPlayers())
  {
    if ((p.player != nullptr) && !p.isGoalkeeper && p.isHomeTeam != mirror)
    {
      takePlace(p.player->getId(), owner, friendId);
    }
  }
  removeAllExcept(engine, {owner, friendId});
  const float sign = mirror ? -1.0F : 1.0F;
  const PitchPoint at = PITCH.at(0.5F, 0.5F);
  const MatchScenario scenario =
      takeoverScenario(delivery, sign, owner, friendId, at);
  if (!engine.startDrill(scenario))
  {
    return false;
  }
  for (const auto& p : scenario.players)
  {
    const bool turned = (!delivery && p.playerId == friendId) ||
                        (p.playerId == owner && mirror) || (delivery && mirror);
    engine.setDrillTarget(p.playerId, p.position, false, {}, 0, 0,
                          turned ? HALF_TURN : 0.0F);
    engine.keepBall(p.playerId, true, 0);
  }
  // Hold the original carrier still, so this checks physical permission,
  // independently of which player the tactical planner would send.
  engine.setControlledPlayer(owner);
  if (delivery)
  {
    engine.feedBall(at, {.x = sign * 8.0F, .y = 0}, 0, owner);
  }
  const bool touched =
      playTakeover(engine, delivery, policy, friendId, failures);
  std::cout << "Friendly " << (delivery ? "delivery" : "controlled takeover")
            << " mirror " << mirror << " policy "
            << static_cast<int>(std::to_underlying(policy)) << " touched "
            << touched << '\n';
  if (touched != (policy == PossessionId::BINTURONG))
  {
    ++failures;
  }
  checkNoContest(engine, failures);
  return true;
}

struct ReleaseCast
{
  PlayerID passer = 0;
  PlayerID collector = 0;
  PlayerID defender = 0;
  PlayerID defender2 = 0;
};

ReleaseCast pickReleaseCast(const MatchEngine& engine, bool mirror)
{
  ReleaseCast cast;
  for (const auto& p : engine.getPlayers())
  {
    if ((p.player != nullptr) && !p.isGoalkeeper)
    {
      const bool attacking = p.isHomeTeam != mirror;
      auto& first = attacking ? cast.passer : cast.defender;
      auto& second = attacking ? cast.collector : cast.defender2;
      takePlace(p.player->getId(), first, second);
    }
  }
  return cast;
}

float mirrored(float value, bool mirror)
{
  return mirror ? 1.0F - value : value;
}

MatchScenario releaseScenario(const ReleaseCast& cast, bool mirror,
                              bool offside)
{
  const auto x = [mirror](float value) { return mirrored(value, mirror); };
  MatchScenario scenario;
  scenario.carrierId = cast.passer;
  scenario.players = {{.playerId = cast.passer,
                       .position = PITCH.at(x(0.55F), 0.5F),
                       .makingRun = false},
                      {.playerId = cast.collector,
                       .position = PITCH.at(x(0.72F), 0.5F),
                       .makingRun = false},
                      {.playerId = cast.defender,
                       .position = PITCH.at(x(offside ? 0.68F : 0.80F), 0.1F),
                       .makingRun = false},
                      {.playerId = cast.defender2,
                       .position = PITCH.at(x(offside ? 0.68F : 0.80F), 0.9F),
                       .makingRun = false}};
  return scenario;
}

void faceEachOther(MatchEngine& engine, const MatchScenario& scenario,
                   PlayerID collector, bool mirror)
{
  for (const auto& p : scenario.players)
  {
    const float towardsPasser = mirror ? 0.0F : HALF_TURN;
    const float towardsGoal = mirror ? HALF_TURN : 0.0F;
    engine.setDrillTarget(
        p.playerId, p.position, false, {}, 0, 0,
        p.playerId == collector ? towardsPasser : towardsGoal);
  }
}

bool hasOffside(const MatchEngine& engine)
{
  return (engine.getStats().homeOffsides != 0) ||
         (engine.getStats().awayOffsides != 0);
}

// Play the pass out; captured and touched report what was seen.
void followRelease(MatchEngine& engine, PlayerID collector, bool offside,
                   bool& captured, bool& touched, int& failures)
{
  for (int step = 0; step < 100; ++step)
  {
    engine.advance(0.1F);
    if (const auto& possession = engine.getPossessionState(); possession.isPass)
    {
      if (const bool recorded =
              std::ranges::find(possession.passOffsidePlayers, collector) !=
              possession.passOffsidePlayers.end();
          recorded != offside)
      {
        ++failures;
      }
      captured = true;
    }
    if (const auto* stats = engine.findPlayerStats(collector))
    {
      touched = stats->touches > 0;
    }
    if (hasOffside(engine) || touched)
    {
      break;
    }
  }
}

// False when the drill cannot be started.
bool checkRelease(const Lineup& home, const Lineup& away,
                  const StatsConfig& config, bool mirror, bool offside,
                  int& failures)
{
  MatchEngine engine(home, away, Strategy{}, Strategy{}, config, 37,
                     HandshakeId::BINTURONG, PossessionId::BINTURONG);
  useBinturong(engine);
  const ReleaseCast cast = pickReleaseCast(engine, mirror);
  removeAllExcept(engine,
                  {cast.passer, cast.collector, cast.defender, cast.defender2});
  const MatchScenario scenario = releaseScenario(cast, mirror, offside);
  if (!engine.startDrill(scenario))
  {
    return false;
  }
  faceEachOther(engine, scenario, cast.collector, mirror);
  engine.forcePassTo(cast.passer, PITCH.at(mirrored(0.82F, mirror), 0.5F),
                     ForcedPassStyle::GROUND, std::nullopt, 8.0F);
  bool captured = false;
  bool touched = false;
  followRelease(engine, cast.collector, offside, captured, touched, failures);
  const bool whistled =
      (engine.getStats().homeOffsides + engine.getStats().awayOffsides) == 1;
  std::cout << "Non-receiver release judgement mirror " << mirror << " offside "
            << offside << " captured " << captured << " whistled " << whistled
            << " touched " << touched << '\n';
  if (!captured || whistled != offside || (!offside && !touched))
  {
    ++failures;
  }
  return true;
}

/** Both kinds of delivery under each possession policy; false if the
 * check could not be set up. */
bool checkTakeovers(const Lineup& home, const Lineup& away,
                    const StatsConfig& config, bool mirror, int& failures)
{
  for (bool delivery : {false, true})
  {
    for (auto policy : {PossessionId::AARDVARK, PossessionId::BINTURONG})
    {
      if (!checkTakeover(home, away, config, mirror, delivery, policy,
                         failures))
      {
        return false;
      }
    }
  }
  return true;
}
}  // namespace

int main()
{
  auto config = Lab::loadStatsConfig();
  std::vector<std::unique_ptr<Player>> pool;
  const auto home = Lab::buildLabLineup(1, 85, pool);
  const auto away = Lab::buildLabLineup(2, 85, pool);
  int failures = 0;
  for (bool mirror : {false, true})
  {
    if (!checkTakeovers(home, away, config, mirror, failures))
    {
      return 2;
    }
  }
  for (bool mirror : {false, true})
  {
    for (bool offside : {false, true})
    {
      if (!checkRelease(home, away, config, mirror, offside, failures))
      {
        return 2;
      }
    }
  }
  if (failures == 0)
  {
    std::cout << "PASS: friendly takeover, non-receiver delivery and "
                 "release-time offside on both teams\n";
  }
  return (failures != 0) ? 1 : 0;
}
