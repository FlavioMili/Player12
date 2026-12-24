// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Offline integration coverage for per-match possession dispatch and
// persistence.
#include <array>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "global/runtime_paths.h"
#include "model/match_engine.h"
#include "model/match_pitch.h"
#include "model/match_possession_claim.h"
#include "model/match_possession_control.h"
#include "model/match_recorder.h"
#include "model/match_tuning.h"
#include "model/player.h"
#include "tools/lab_fixtures.h"
#include "tools/match_sandbox_drill.h"
#include "tools/match_sandbox_recorder.h"
#include "tools/match_sandbox_recording.h"
#include "tools/match_sandbox_setup.h"

namespace
{
// Tests play on a match pitch, placed by fractions of it.
const MatchPitch& PITCH = MatchPitch::matchSize();
}  // namespace

namespace
{
constexpr auto OBSERVATION_COUNT =
    static_cast<std::size_t>(std::to_underlying(PossessionObservation::COUNT));

// Counters and the selected policy shared by every scenario of one run.
struct Tally
{
  int failures = 0;
  PossessionId testedPossession = PossessionId::AARDVARK;
  std::array<unsigned, OBSERVATION_COUNT> totalRoutes{};
  unsigned contestedHeaders = 0;
  unsigned controlCollections = 0;
  unsigned controlLosses = 0;
  unsigned controlGraceSamples = 0;
  unsigned controlReacquisitions = 0;
  unsigned claimExpiries = 0;
  unsigned retainedBeyondCollectionReach = 0;
};
Tally& tally()
{
  static Tally value;
  return value;
}
PossessionId otherPossession()
{
  using enum PossessionId;
  return tally().testedPossession == AARDVARK ? BINTURONG : AARDVARK;
}
void check(bool value, const char* message)
{
  if (!value)
  {
    std::cerr << "FAIL: " << message << '\n';
    ++tally().failures;
  }
}

template <class T>
concept ExposesPossessionStorage = requires(T& value) { value.possession; };
template <class T>
concept ExposesLegacyOwner = requires(T& value) { value.possessedBy; };
static_assert(!ExposesPossessionStorage<MatchBall>);
static_assert(!ExposesLegacyOwner<MatchBall>);
static_assert(
    std::is_same_v<decltype(std::declval<MatchBall&>().possessionState()),
                   const MatchPossessionState&>);
static_assert(
    std::is_same_v<decltype(std::declval<MatchEngine&>().getPossessionState()),
                   const MatchPossessionState&>);
static_assert(std::is_same_v<
              decltype(std::declval<MatchEngine&>().getPossessionHistory()),
              const PossessionHistory&>);

// Compare every stored possession/history field, without padding or object
// addresses.
auto possessionStateKey(const MatchEngine& engine)
{
  const auto& s = engine.getPossessionState();
  return std::tuple{
      s.inKeeperHands,
      s.heldFrom.x,
      s.heldFrom.y,
      s.heldFrom.z,
      s.heldSince,
      s.heldRelease,
      s.possessedBy,
      s.inTouch,
      s.touchCollected,
      s.footControlled,
      s.footControlSeparationSeconds,
      s.claimUncontrolledSeconds,
      s.claimUnrecoverableSeconds,
      s.passOffsidePlayers,
      s.nudgedBy,
      s.nudgedFrom,
      s.touchPasser,
      s.touchDropping,
      s.lastPossessor,
      s.intendedReceiver,
      s.kicker,
      s.pathSince,
      s.deflectedBy,
      s.deflectedPathSince,
      s.deflectedAfter,
      s.isPass,
      s.passTarget.x,
      s.passTarget.y,
      s.passByHome,
      s.passWasOffside,
      s.isShot,
      s.shotByHome,
      s.shotOnTarget,
      s.shotXG,
      s.shotTargetY,
      s.shotTargetHeightMetres,
      s.shotElapsedSeconds,
      s.shotIsHeader,
      s.shotIsPenalty,
      s.shotFromSetPiece,
      s.shotSaveResolved,
      s.shotBlocked,
      s.shotFromDirectFreeKick,
      s.isAerialDelivery,
      s.fromThrowIn,
      s.throwEntering,
      s.throwByHome,
      s.shotOffWoodwork,
      s.woodworkPathSince,
      s.woodworkLastPossessor,
      s.woodworkDeflectedBy,
      s.history.lastControlledTeamHome,
      s.history.possessionStartSeconds,
      s.history.lastCompletedPasser,
      s.history.lastCompletedReceiver,
      s.history.lastShooter,
      s.history.shotAssistCandidate,
      s.history.headerRun,
      s.history.headerRunLastHome,
      s.history.pendingTackle.has_value(),
      s.history.pendingTackle ? s.history.pendingTackle->tackler : nullptr,
      s.history.pendingTackle ? s.history.pendingTackle->homeTeam : false,
      s.history.pendingTackle ? s.history.pendingTackle->contest : false};
}

auto historyKey(const PossessionHistory& h)
{
  return std::tuple{h.lastControlledTeamHome,
                    h.possessionStartSeconds,
                    h.lastCompletedPasser,
                    h.lastCompletedReceiver,
                    h.lastShooter,
                    h.shotAssistCandidate,
                    h.headerRun,
                    h.headerRunLastHome,
                    h.pendingTackle.has_value(),
                    h.pendingTackle ? h.pendingTackle->tackler : nullptr,
                    h.pendingTackle ? h.pendingTackle->homeTeam : false,
                    h.pendingTackle ? h.pendingTackle->contest : false};
}

// What the recorder concluded, read by the scenarios.
struct RouteResults
{
  bool correct = true;
  std::array<unsigned, OBSERVATION_COUNT> counts{};
  bool preservesIncoming = true;
  bool contactStates = true;
};

class Routes final : public MatchRecorder, public RouteResults
{
 public:
  bool wantsPossession() const override { return true; }
  void onPossessionObservation(const MatchEngine& engine,
                               PossessionObservation kind,
                               const PossessionSnapshot& state,
                               PossessionId executed) override
  {
    correct = correct && executed == engine.getPossessionVersion() &&
              state.implementation == executed;
    ++counts[static_cast<std::size_t>(std::to_underlying(kind))];
    checkQueries(engine, state);
    const auto& ball = engine.getBall();
    const std::array<float, 8> motion{
        ball.position.x, ball.position.y, ball.z,         ball.velocity.x,
        ball.velocity.y, ball.velocityZ,  ball.spin.side, ball.spin.top};
    const float separation =
        engine.getPossessionState().footControlSeparationSeconds;
    const bool controlled = state.footControlled.value_or(state.collected);
    checkClaimClocks(state, separation, controlled);
    if (kind == PossessionObservation::NOTE_CARRIER_HISTORY)
    {
      noteBeforeTouch(engine, state, motion);
    }
    if (kind == PossessionObservation::UPDATE_TOUCH)
    {
      checkTouchUpdate(engine, state, motion, separation, controlled);
    }
    if (kind == PossessionObservation::EXPIRE_TOUCH_CLAIM)
    {
      checkClaimExpiry(engine, state, motion);
    }
    checkIncoming(kind, ball, motion);
    checkContactState(kind, ball);
  }

 private:
  static void checkQueries(const MatchEngine& engine,
                           const PossessionSnapshot& state)
  {
    const auto playerId = [](const Player* player)
    { return player ? player->getId() : 0; };
    check(playerId(engine.getPossessionAttachment()) == state.legacyOwner &&
              playerId(engine.getTouchClaimant()) == state.claimant &&
              playerId(engine.getConfirmedController()) == state.controller &&
              playerId(engine.getRestartOwner()) ==
                  (state.openPlay ? 0 : state.legacyOwner) &&
              playerId(engine.getExpectedReceiver()) == state.expectedReceiver,
          "possession reader queries agree with value projection");
    check(engine.hasTouchClaim() == state.inTouch &&
              engine.isTouchCollected() == state.collected &&
              engine.isTouchDropping() == state.dropping &&
              engine.isKeeperHoldingBall() == state.inHands &&
              playerId(engine.getLastPossessionAttachment()) ==
                  state.legacyLastPossessor &&
              playerId(engine.getLegacyContactActor()) == state.legacyKicker &&
              playerId(engine.getPendingPasser()) == state.pendingPasser,
          "touch and history queries agree with independent value projection");
  }

  static void checkClaimClocks(const PossessionSnapshot& state,
                               float separation, bool controlled)
  {
    check(state.claimUncontrolledSeconds >= 0.0F &&
              state.claimUnrecoverableSeconds >= 0.0F,
          "claim clocks remain nonnegative");
    if (controlled || tally().testedPossession == PossessionId::AARDVARK)
    {
      check(state.claimUncontrolledSeconds == 0.0F &&
                state.claimUnrecoverableSeconds == 0.0F,
            "control and Aardvark do not age uncollected claims");
    }
    check(separation >= 0.0F &&
              separation < PossessionControl::SEPARATION_GRACE_SECONDS,
          "control tolerance remains bounded");
    if (tally().testedPossession == PossessionId::AARDVARK)
    {
      check(separation == 0.0F,
            "Aardvark never uses Binturong control tolerance");
    }
    if (!controlled)
    {
      check(separation == 0.0F,
            "uncollected claim does not inherit control tolerance");
    }
  }

  void noteBeforeTouch(const MatchEngine& engine,
                       const PossessionSnapshot& state,
                       const std::array<float, 8>& motion)
  {
    beforeTouch = state;
    beforeTouchMotion = motion;
    beforePassCredits = counts[static_cast<std::size_t>(
        std::to_underlying(PossessionObservation::CREDIT_PASS_COMPLETION))];
    for (const auto& player : engine.getPlayers())
    {
      if ((player.player != nullptr) &&
          player.player->getId() == state.legacyOwner)
      {
        beforeTouchCooldown = player.actionCooldown;
      }
    }
  }

  void checkTouchUpdate(const MatchEngine& engine,
                        const PossessionSnapshot& state,
                        const std::array<float, 8>& motion, float separation,
                        bool controlled)
  {
    check(beforeTouch && beforeTouch->inTouch &&
              beforeTouch->legacyOwner == state.legacyOwner &&
              beforeTouchMotion == motion,
          "control update preserves claimant and physical motion");
    if (beforeTouch)
    {
      checkControlChange(engine, state, controlled);
    }
    if (separation > 0.0F)
    {
      ++tally().controlGraceSamples;
    }
    if (controlled &&
        state.ownerGapMetres > MatchTuning::Dribble::KICK_REACH_METRES)
    {
      ++tally().retainedBeyondCollectionReach;
    }
    beforeTouch.reset();
    lastClaimUpdate = state;
    lastClaimHistory = historyKey(engine.getPossessionHistory());
  }

  void checkControlChange(const MatchEngine& engine,
                          const PossessionSnapshot& state, bool controlled)
  {
    const bool beforeControl =
        beforeTouch->footControlled.value_or(beforeTouch->collected);
    if (!beforeControl && controlled)
    {
      ++tally().controlCollections;
    }
    if (!beforeControl && controlled && beforeTouch->collected)
    {
      ++tally().controlReacquisitions;
      check(counts[static_cast<std::size_t>(std::to_underlying(
                PossessionObservation::CREDIT_PASS_COMPLETION))] ==
                beforePassCredits,
            "regaining current control does not credit the completed "
            "receipt again");
      checkCooldownKept(engine, state);
    }
    if (beforeControl && !controlled)
    {
      ++tally().controlLosses;
      check(state.controller == 0 && state.claimant == beforeTouch->claimant &&
                state.collected == beforeTouch->collected,
            "loss of foot control preserves claimant and collection history");
    }
  }

  void checkCooldownKept(const MatchEngine& engine,
                         const PossessionSnapshot& state) const
  {
    for (const auto& player : engine.getPlayers())
    {
      if ((player.player != nullptr) &&
          player.player->getId() == state.legacyOwner)
      {
        check(player.actionCooldown == beforeTouchCooldown,
              "regaining control does not restart first-collection "
              "decision delay");
      }
    }
  }

  void checkClaimExpiry(const MatchEngine& engine,
                        const PossessionSnapshot& state,
                        const std::array<float, 8>& motion)
  {
    ++tally().claimExpiries;
    check(tally().testedPossession == PossessionId::BINTURONG &&
              lastClaimUpdate && lastClaimUpdate->claimant != 0 &&
              !lastClaimUpdate->footControlled.value_or(true) &&
              state.legacyOwner == 0 && state.claimant == 0 &&
              state.controller == 0,
          "only an uncontrolled Binturong claim expires into a free ball");
    check(
        motion == beforeTouchMotion && lastClaimUpdate &&
            state.pathSince == lastClaimUpdate->pathSince &&
            state.legacyLastPossessor == lastClaimUpdate->legacyLastPossessor &&
            state.legacyKicker == lastClaimUpdate->legacyKicker &&
            state.legacyDeflector == lastClaimUpdate->legacyDeflector &&
            lastClaimHistory &&
            *lastClaimHistory == historyKey(engine.getPossessionHistory()),
        "expiry preserves motion, path, rules provenance and "
        "continuity/credit history");
    check(lastClaimUpdate && state.meetFor != lastClaimUpdate->legacyOwner,
          "expired claimant has no remaining meet plan");
  }

  void checkIncoming(PossessionObservation kind, const MatchBall& ball,
                     const std::array<float, 8>& motion)
  {
    if (kind == PossessionObservation::RECORD_PASS_COMPLETION)
    {
      incoming = motion;
      incomingDelivery = ball.possessionState().isAerialDelivery;
      haveIncoming = true;
    }
    if (kind == PossessionObservation::CONSUME_FIRST_TIME_INTENT)
    {
      preservesIncoming =
          preservesIncoming && haveIncoming && motion == incoming &&
          incomingDelivery == ball.possessionState().isAerialDelivery;
    }
  }

  void checkContactState(PossessionObservation kind, const MatchBall& ball)
  {
    if (kind == PossessionObservation::NOTE_CUSHIONED_HEADER)
    {
      contactStates = contactStates && ball.possessionState().inTouch &&
                      !ball.possessionState().touchCollected &&
                      ball.possessionState().touchDropping &&
                      (ball.possessionState().possessedBy != nullptr);
    }
    if (kind == PossessionObservation::NOTE_TACKLE_NUDGE)
    {
      contactStates =
          contactStates && ball.possessionState().inTouch &&
          (ball.possessionState().nudgedBy != nullptr) &&
          (ball.possessionState().nudgedFrom != nullptr) &&
          ball.possessionState().nudgedBy == ball.possessionState().possessedBy;
    }
    if (kind == PossessionObservation::BEGIN_POKED_TACKLE)
    {
      contactStates =
          contactStates && (ball.possessionState().possessedBy == nullptr) &&
          !ball.possessionState().inTouch && !ball.possessionState().isPass &&
          !ball.possessionState().isShot;
    }
    if (kind == PossessionObservation::NOTE_FALLEN_DEFLECTION)
    {
      contactStates = contactStates &&
                      (ball.possessionState().deflectedBy != nullptr) &&
                      ball.possessionState().deflectedPathSince ==
                          ball.possessionState().pathSince &&
                      ball.possessionState().deflectedAfter ==
                          ball.possessionState().lastPossessor;
    }
    if (kind == PossessionObservation::BEGIN_BODY_DEFLECTION)
    {
      contactStates = contactStates && !ball.possessionState().isPass &&
                      !ball.possessionState().isShot;
    }
    if (kind == PossessionObservation::END_DEFLECTED_SHOT_FLIGHT)
    {
      contactStates = contactStates && !ball.possessionState().isShot &&
                      !ball.possessionState().shotOnTarget;
    }
    if (kind == PossessionObservation::BEGIN_KEEPER_HOLD)
    {
      contactStates = contactStates && ball.possessionState().inKeeperHands &&
                      (ball.possessionState().possessedBy != nullptr) &&
                      !ball.possessionState().inTouch;
    }
    if (kind == PossessionObservation::END_KEEPER_HOLD)
    {
      contactStates = contactStates && !ball.possessionState().inKeeperHands;
    }
    if (kind == PossessionObservation::BEGIN_KEEPER_HAND_REBOUND)
    {
      contactStates = contactStates && !ball.possessionState().isPass &&
                      !ball.possessionState().isShot &&
                      (ball.possessionState().kicker != nullptr);
    }
  }

  std::optional<PossessionSnapshot> beforeTouch;
  std::optional<PossessionSnapshot> lastClaimUpdate;
  std::optional<decltype(historyKey(std::declval<const PossessionHistory&>()))>
      lastClaimHistory;
  std::array<float, 8> beforeTouchMotion{};
  float beforeTouchCooldown = 0.0F;
  unsigned beforePassCredits = 0;
  bool haveIncoming = false;
  bool incomingDelivery = false;
  std::array<float, 8> incoming{};
};

bool sameEvents(const MatchEngine& left, const MatchEngine& right)
{
  const auto& a = left.getEvents();
  const auto& b = right.getEvents();
  if (a.size() != b.size())
  {
    return false;
  }
  const auto fields = [](const MatchEvent& e)
  {
    return std::tie(e.timeMinute, e.description, e.type, e.period,
                    e.addedMinute, e.hasTeam, e.isHomeTeam, e.primaryPlayerId,
                    e.secondaryPlayerId, e.position.x, e.position.y, e.xg,
                    e.detail, e.homeScore, e.awayScore, e.minutes,
                    e.homeShootout, e.awayShootout);
  };
  for (std::size_t i = 0; i < a.size(); ++i)
  {
    if (fields(a[i]) != fields(b[i]))
    {
      return false;
    }
  }
  return true;
}

// Set the engine up so the match goes straight to a shootout.
void forceTiedKnockout(MatchEngine& engine)
{
  MatchRules::Knockout rules;
  rules.required = true;
  rules.extraTime = false;
  engine.setKnockout(rules);
  MatchScenario empty;
  for (const auto& player : engine.getPlayers())
  {
    if ((player.player != nullptr) && player.isGoalkeeper && player.isHomeTeam)
    {
      empty.carrierId = player.player->getId();
      empty.players.push_back({.playerId = empty.carrierId,
                               .position = PITCH.at(0.08F, 0.5F),
                               .makingRun = false});
      break;
    }
  }
  check(engine.applyScenario(empty, MatchState::PLAYING, 120.0F, 0, 0),
        "create a tied knockout at the final whistle");
}

void checkEngineCopy(const MatchEngine& engine)
{
  const auto original = possessionStateKey(engine);
  std::optional<MatchEngine> restored;
  restored.emplace(engine);
  check((restored->getRecorder() == nullptr) &&
            possessionStateKey(*restored) == original,
        "complete possession/history survives detached engine copy");
  restored->advance(0.1F);
  check(possessionStateKey(engine) == original,
        "advancing an engine copy leaves original possession unchanged");
  restored.emplace(engine);
  check((restored->getRecorder() == nullptr) &&
            possessionStateKey(*restored) == original,
        "engine reconstruction restores complete possession/history");
}

void printResult(const MatchEngine& legacy, bool shootout, BodyId homeBody,
                 BodyId awayBody, OutOfPlayId outOfPlay, unsigned seed)
{
  nlohmann::json record = nlohmann::json::array();
  for (const auto& e : legacy.getEvents())
  {
    record.push_back(
        {e.timeMinute, e.description,
         static_cast<unsigned>(std::to_underlying(e.type)), e.period,
         e.addedMinute, e.hasTeam, e.isHomeTeam, e.primaryPlayerId,
         e.secondaryPlayerId, e.position.x, e.position.y, e.xg,
         static_cast<unsigned>(std::to_underlying(e.detail)), e.homeScore,
         e.awayScore, e.minutes, e.homeShootout, e.awayShootout});
  }
  const auto& stats = legacy.getStats();
  record.push_back({stats.homeShots, stats.awayShots, stats.homeSaves,
                    stats.awaySaves, stats.homePassesCompleted,
                    stats.awayPassesCompleted, stats.shootoutKicks,
                    stats.shootoutGoals, stats.shootoutSaves});
  std::uint64_t digest = 14695981039346656037ULL;
  for (unsigned char c : record.dump())
  {
    digest = (digest ^ c) * 1099511628211ULL;
  }
  std::cout << (shootout ? "Shootout result " : "Match result ")
            << static_cast<unsigned>(std::to_underlying(homeBody)) << '/'
            << static_cast<unsigned>(std::to_underlying(awayBody)) << '/'
            << static_cast<unsigned>(std::to_underlying(outOfPlay)) << " seed "
            << seed << " score "
            << (shootout ? legacy.getShootoutScore(true)
                         : legacy.getHomeScore())
            << '-'
            << (shootout ? legacy.getShootoutScore(false)
                         : legacy.getAwayScore())
            << " events/stats " << digest << " state "
            << SandboxRecorder::stateChecksum(legacy) << '\n';
}

void compareVersions(const Lineup& home, const Lineup& away,
                     const StatsConfig& config, BrainId homeBrain,
                     BrainId awayBrain, BodyId homeBody, BodyId awayBody,
                     bool shootout = false,
                     OutOfPlayId outOfPlay = OutOfPlayId::BINTURONG,
                     unsigned seed = 2)
{
  MatchEngine legacy(home, away, Strategy{}, Strategy{}, config, seed,
                     HandshakeId::BINTURONG);
  MatchEngine developing(home, away, Strategy{}, Strategy{}, config, seed,
                         HandshakeId::BINTURONG, PossessionId::BINTURONG);
  check(legacy.getPossessionVersion() == PossessionId::AARDVARK,
        "engine default remains legacy");
  check(developing.setPossessionVersion(PossessionId::BINTURONG),
        "select Binturong before kickoff");
  check(!developing.setPossessionVersion(static_cast<PossessionId>(255)),
        "reject invalid version");
  check(legacy.setPossessionVersion(tally().testedPossession) &&
            developing.setPossessionVersion(tally().testedPossession),
        "select the policy under test for both independent runs");
  for (MatchEngine* engine : {&legacy, &developing})
  {
    engine->setBrain(true, homeBrain);
    engine->setBrain(false, awayBrain);
    engine->setBody(true, homeBody);
    engine->setBody(false, awayBody);
    engine->setOutOfPlay(outOfPlay);
    engine->setBallPhysics(BallPhysicsId::BINTURONG);
  }
  Routes a;
  Routes b;
  legacy.setRecorder(&a);
  developing.setRecorder(&b);
  if (shootout)
  {
    for (auto* engine : {&legacy, &developing})
    {
      forceTiedKnockout(*engine);
    }
  }
  const MatchEngine copied(developing);
  check(copied.getPossessionVersion() == tally().testedPossession &&
            (copied.getRecorder() == nullptr),
        "copy preserves implementation and detaches observer");
  bool equal = true;
  std::uint64_t ticks = 0;
  while (legacy.getState() != MatchState::FULL_TIME && equal)
  {
    if (ticks++ >= 200000)
    {
      break;
    }
    legacy.advance(0.1F);
    developing.advance(0.1F);
    if (ticks == 1)
    {
      check(!developing.setPossessionVersion(otherPossession()),
            "reject version change during play after the first step");
    }
    auto left = legacy.getPossessionSnapshot();
    auto right = developing.getPossessionSnapshot();
    if (ticks % 5000 == 0)
    {
      checkEngineCopy(developing);
    }
    right.implementation = left.implementation;
    equal = left == right &&
            possessionStateKey(legacy) == possessionStateKey(developing) &&
            legacy.getState() == developing.getState() &&
            legacy.getEvents().size() == developing.getEvents().size() &&
            SandboxRecorder::stateChecksum(legacy) ==
                SandboxRecorder::stateChecksum(developing);
  }
  check(equal && legacy.getState() == MatchState::FULL_TIME &&
            developing.getState() == MatchState::FULL_TIME,
        "same-policy runs reach full time with matching projections, checksums "
        "and event counts");
  check(a.correct && b.correct && a.counts == b.counts,
        "correct implementation executes every helper");
  check(sameEvents(legacy, developing),
        "match event order and attribution agree");
  if (shootout)
  {
    check(legacy.hasShootout() && developing.hasShootout() &&
              legacy.getShootoutScore(true) ==
                  developing.getShootoutScore(true) &&
              legacy.getShootoutScore(false) ==
                  developing.getShootoutScore(false) &&
              legacy.getStats().shootoutKicks ==
                  developing.getStats().shootoutKicks,
          "shootout reaches a decision with matching kicks, saves and scores");
  }
  printResult(legacy, shootout, homeBody, awayBody, outOfPlay, seed);
  check(a.contactStates && b.contactStates,
        "tackle releases/nudges and cushioned header claims are coherent");
  tally().contestedHeaders += legacy.getStats().aerialDuelsContested;
  for (std::size_t i = 0; i < b.counts.size(); ++i)
  {
    tally().totalRoutes[i] += b.counts[i];
  }
  check(!developing.setPossessionVersion(otherPossession()),
        "reject version change after the match");
  check(developing.setPossessionVersion(tally().testedPossession),
        "same-version query remains harmless");
  legacy.setRecorder(nullptr);
  developing.setRecorder(nullptr);
  std::cout << "Compared independent runs for " << ticks << " steps\n";
}

void setFirstTimeParameters(Drill& drill, bool firstTime)
{
  for (const auto& p : drill.parameters())
  {
    if (std::string_view(p.name) == "Play it")
    {
      *p.value = firstTime ? 0.0F : 1.0F;
    }
    if (std::string_view(p.name) == "Ball comes in")
    {
      *p.value = firstTime ? 1.0F : 2.0F;
    }
  }
}

std::unique_ptr<Drill> makeFirstTimeDrill(const char* name, bool firstTime)
{
  for (auto& drill : makeDrills())
  {
    if (std::string_view(drill->name()) == name)
    {
      setFirstTimeParameters(*drill, firstTime);
      return std::move(drill);
    }
  }
  return {};
}

void compareFirstTimeDrill(const StatsConfig& config, const char* name,
                           bool firstTime)
{
  auto a = makeFirstTimeDrill(name, firstTime);
  auto b = makeFirstTimeDrill(name, firstTime);
  check(a && b, "first-time drill exists");
  if (!a || !b)
  {
    return;
  }
  Routes ar;
  Routes br;
  sandboxBrains() = {BrainId::BINTURONG, BrainId::BINTURONG};
  sandboxBodies() = {BodyId::BINTURONG, BodyId::BINTURONG};
  sandboxBallPhysics() = BallPhysicsId::BINTURONG;
  sandboxPossession() = tally().testedPossession;
  DrillRun left(*a, config, false);
  sandboxPossession() = tally().testedPossession;
  DrillRun right(*b, config, false);
  left.engine().setRecorder(&ar);
  right.engine().setRecorder(&br);
  unsigned steps = 0;
  bool equal = true;
  while (!left.finished() && !right.finished() && equal)
  {
    if (++steps >= 2000)
    {
      break;
    }
    (void)left.step();
    (void)right.step();
    auto ls = left.engine().getPossessionSnapshot();
    auto rs = right.engine().getPossessionSnapshot();
    rs.implementation = ls.implementation;
    const auto& lb = left.engine().getBall();
    const auto& rb = right.engine().getBall();
    equal = ls == rs && left.finished() == right.finished() &&
            SandboxRecorder::stateChecksum(left.engine()) ==
                SandboxRecorder::stateChecksum(right.engine()) &&
            lb.velocity.x == rb.velocity.x && lb.velocity.y == rb.velocity.y &&
            lb.velocityZ == rb.velocityZ && lb.spin == rb.spin;
  }
  check(equal && left.finished() && right.finished(),
        "first-time/controlled drill state and motion match every step");
  check(a->report() == b->report() && sameEvents(left.engine(), right.engine()),
        "first-time/controlled reports, event order and attribution match");
  check(ar.correct && br.correct && ar.counts == br.counts,
        "drill executes selected possession implementation");
  const auto count = [&](PossessionObservation op)
  { return br.counts[static_cast<std::size_t>(std::to_underlying(op))]; };
  check(count(PossessionObservation::CONSUME_FIRST_TIME_INTENT) ==
            (firstTime ? 1U : 0U),
        "first-time intent consumed once only for a first-time strike");
  check(ar.preservesIncoming && br.preservesIncoming,
        "first-time acquisition preserves incoming motion, spin and delivery");
  // The synthetic feeds name a receiver but have no last possessor. Legacy
  // collection defers credit through touchPasser, so those feeds cannot credit
  // a collected pass. Preserve that asymmetry; the Pass drill has a real
  // passer.
  const unsigned expectedCredit =
      firstTime || std::string_view(name) == "Pass" ? 1U : 0U;
  check(count(PossessionObservation::CREDIT_PASS_COMPLETION) == expectedCredit,
        "pass credit preserves real-passer and synthetic-feed semantics");
  for (std::size_t i = 0; i < br.counts.size(); ++i)
  {
    tally().totalRoutes[i] += br.counts[i];
  }
  std::cout << "Compared " << name
            << (firstTime ? " first time" : " after a touch") << " for "
            << steps << " steps\n";
}

class KeeperClaimFixture final : public Drill
{
 public:
  KeeperClaimFixture(unsigned runSeed, float rating, float gap, bool legacy)
      : rating(rating), gap(gap), legacy(legacy)
  {
    seed = runSeed;
  }
  const char* name() const override { return "Keeper claim fixture"; }
  const char* summary() const override
  {
    return "A crowded high ball in the keeper's area";
  }
  std::vector<DrillParameter> parameters() override { return {}; }
  std::vector<DrillPlayerSpec> players() const override
  {
    using enum DerivedStat;
    DrillPlayerSpec keeperSpec{.name = "Keeper",
                               .role = PlayerRole::GK,
                               .homeTeam = true,
                               .stats = {{"Goalkeeping", rating}},
                               .height = 195,
                               .derived = {}};
    keeperSpec.derived[HANDLING] = rating;
    keeperSpec.derived[COMMAND_OF_AREA] = 1.0F;
    keeperSpec.derived[AGILITY] = 99.0F;
    keeperSpec.derived[REFLEXES] = 99.0F;
    return {keeperSpec,
            {.name = "Opponent",
             .role = PlayerRole::ST,
             .homeTeam = false,
             .stats = {},
             .derived = {}}};
  }
  void begin(MatchEngine& engine, const std::vector<PlayerID>& ids) override
  {
    keeper = ids[0];
    opponent = ids[1];
    MatchScenario scenario;
    scenario.players.push_back({.playerId = keeper,
                                .position = PITCH.at(0.08F, 0.5F),
                                .makingRun = false});
    scenario.players.push_back(
        {.playerId = opponent,
         .position = PITCH.at(
             0.08F, 0.5F + (gap / MatchTuning::Pitch::MATCH_WIDTH_METRES)),
         .makingRun = false});
    scenario.carrierId = 0;
    scenario.ballPosition = PITCH.at(0.20F, 0.5F);
    (void)engine.startDrill(scenario);
    engine.setDrillTarget(keeper, PITCH.at(0.08F, 0.5F), false);
    engine.setDrillTarget(
        opponent,
        PITCH.at(0.08F, 0.5F + (gap / MatchTuning::Pitch::MATCH_WIDTH_METRES)),
        false);
    if (!legacy && rating > 90.0F)
    {
      engine.feedBall(
          PITCH.at(0.08F + (1.8F / MatchTuning::Pitch::MATCH_LENGTH_METRES),
                   0.5F),
          {.x = 0.0F, .y = 0.0F}, 0.0F, 0);
    }
    else if (legacy)
    {
      engine.feedBall(
          PITCH.at(0.08F + (6.0F / MatchTuning::Pitch::MATCH_LENGTH_METRES),
                   0.5F),
          {.x = -8.0F, .y = 0.0F}, 6.4F, 0);
    }
    else
    {
      engine.feedBall(PITCH.at(0.20F, 0.5F), {.x = -12.0F, .y = 0.0F}, 7.0F, 0);
    }
  }
  bool afterStep(MatchEngine& engine) override
  {
    const auto& s = engine.getStats();
    result = {std::to_string(s.homeKeeperClaims),
              std::to_string(s.keeperPunches)};
    return engine.getSimulatedSteps() < 80;
  }
  std::vector<std::string> report() const override { return result; }
  std::vector<DrillMetric> metrics() const override { return {}; }

 private:
  float rating;
  float gap;
  bool legacy;
  PlayerID keeper = 0;
  PlayerID opponent = 0;
  std::vector<std::string> result;
};

bool applySetting(Drill& drill, std::string_view key, float value)
{
  bool found = false;
  for (const auto& p : drill.parameters())
  {
    if (key == p.name)
    {
      *p.value = value;
      found = true;
    }
  }
  return found;
}

using DrillSettings = std::map<std::string, float, std::less<>>;

std::unique_ptr<Drill> makeContactDrill(const char* name,
                                        const DrillSettings& settings,
                                        BodyId homeBody, unsigned seed)
{
  if (std::string_view(name) == "Keeper claim fixture")
  {
    return std::make_unique<KeeperClaimFixture>(
        seed, settings.at("Goalkeeping"), settings.at("Crowding (m)"),
        homeBody == BodyId::AARDVARK);
  }
  for (auto& drill : makeDrills())
  {
    if (std::string_view(drill->name()) == name)
    {
      drill->seed = seed;
      for (const auto& [key, value] : settings)
      {
        check(applySetting(*drill, key, value),
              "contact fixture setting exists");
      }
      return std::move(drill);
    }
  }
  return {};
}

void weakenGoalkeepers(MatchEngine& engine)
{
  using enum DerivedStat;
  for (const auto& player : engine.getPlayers())
  {
    if (player.isGoalkeeper && player.player)
    {
      engine.setDerivedStat(player.player->getId(), HANDLING, 1.0F);
      engine.setDerivedStat(player.player->getId(), REFLEXES, 1.0F);
      engine.setDerivedStat(player.player->getId(), AGILITY, 1.0F);
    }
  }
}

PlayerID idOf(const Player* player) { return player ? player->getId() : 0; }

bool sameContactBall(const MatchBall& lb, const MatchBall& rb)
{
  return lb.velocity.x == rb.velocity.x && lb.velocity.y == rb.velocity.y &&
         lb.velocityZ == rb.velocityZ && lb.spin == rb.spin &&
         idOf(lb.possessionState().nudgedBy) ==
             idOf(rb.possessionState().nudgedBy) &&
         idOf(lb.possessionState().nudgedFrom) ==
             idOf(rb.possessionState().nudgedFrom) &&
         idOf(lb.possessionState().deflectedBy) ==
             idOf(rb.possessionState().deflectedBy) &&
         idOf(lb.possessionState().deflectedAfter) ==
             idOf(rb.possessionState().deflectedAfter) &&
         lb.possessionState().deflectedPathSince ==
             rb.possessionState().deflectedPathSince &&
         lb.possessionState().isShot == rb.possessionState().isShot &&
         lb.possessionState().shotOnTarget ==
             rb.possessionState().shotOnTarget &&
         lb.possessionState().shotBlocked == rb.possessionState().shotBlocked &&
         lb.touchAttempts == rb.touchAttempts &&
         lb.possessionState().inKeeperHands ==
             rb.possessionState().inKeeperHands &&
         lb.possessionState().heldRelease == rb.possessionState().heldRelease &&
         lb.possessionState().heldSince == rb.possessionState().heldSince &&
         lb.possessionState().heldFrom.x == rb.possessionState().heldFrom.x &&
         lb.possessionState().heldFrom.y == rb.possessionState().heldFrom.y &&
         lb.possessionState().heldFrom.z == rb.possessionState().heldFrom.z;
}

using EngineStats =
    std::remove_cvref_t<decltype(std::declval<MatchEngine&>().getStats())>;

bool sameContactStats(const EngineStats& lst, const EngineStats& rst)
{
  return lst.homeTackles == rst.homeTackles &&
         lst.awayTackles == rst.awayTackles &&
         lst.homePassesCompleted == rst.homePassesCompleted &&
         lst.awayPassesCompleted == rst.awayPassesCompleted &&
         lst.passesBlocked == rst.passesBlocked &&
         lst.shotDeflections == rst.shotDeflections &&
         lst.collisionFallsLosingBall == rst.collisionFallsLosingBall &&
         lst.collisionBallOffFallen == rst.collisionBallOffFallen &&
         lst.homeSaves == rst.homeSaves && lst.awaySaves == rst.awaySaves &&
         lst.homeOnTarget == rst.homeOnTarget &&
         lst.awayOnTarget == rst.awayOnTarget &&
         lst.keeperRolls == rst.keeperRolls &&
         lst.keeperThrows == rst.keeperThrows &&
         lst.keeperPunts == rst.keeperPunts &&
         lst.homePossession == rst.homePossession &&
         lst.awayPossession == rst.awayPossession;
}

// Catalogue shot drills stop on a catch. Continue the engines through the
// remaining dive and gather so the held-ball path is exercised as well.
void finishHeldBall(DrillRun& left, DrillRun& right)
{
  for (unsigned i = 0; i < 20; ++i)
  {
    left.engine().advance(0.1F);
    right.engine().advance(0.1F);
    auto ls = left.engine().getPossessionSnapshot();
    auto rs = right.engine().getPossessionSnapshot();
    rs.implementation = ls.implementation;
    check(ls == rs && SandboxRecorder::stateChecksum(left.engine()) ==
                          SandboxRecorder::stateChecksum(right.engine()),
          "caught ball stays deterministic during remaining dive and gather");
  }
}

void compareContactDrill(const StatsConfig& config, const char* name,
                         const DrillSettings& settings, BodyId homeBody,
                         BodyId awayBody, unsigned seed)
{
  auto a = makeContactDrill(name, settings, homeBody, seed);
  auto b = makeContactDrill(name, settings, homeBody, seed);
  check(a && b, "contact drill exists");
  if (!a || !b)
  {
    return;
  }
  Routes ar;
  Routes br;
  sandboxBrains() = {BrainId::BINTURONG, BrainId::BINTURONG};
  sandboxBodies() = {homeBody, awayBody};
  sandboxBallPhysics() = BallPhysicsId::BINTURONG;
  const auto prepare = [&settings, name](MatchEngine& engine)
  {
    if (std::string_view(name) == "Shot target" &&
        settings.contains("Goalkeeping") && settings.at("Goalkeeping") == 99.0F)
    {
      weakenGoalkeepers(engine);
    }
  };
  sandboxPossession() = tally().testedPossession;
  DrillRun left(*a, config, false, prepare);
  sandboxPossession() = tally().testedPossession;
  DrillRun right(*b, config, false, prepare);
  left.engine().setRecorder(&ar);
  right.engine().setRecorder(&br);
  unsigned steps = 0;
  bool equal = true;
  while (!left.finished() && !right.finished() && equal)
  {
    if (++steps >= 2000)
    {
      break;
    }
    (void)left.step();
    (void)right.step();
    auto ls = left.engine().getPossessionSnapshot();
    auto rs = right.engine().getPossessionSnapshot();
    rs.implementation = ls.implementation;
    const auto& lb = left.engine().getBall();
    const auto& rb = right.engine().getBall();
    const auto& lst = left.engine().getStats();
    const auto& rst = right.engine().getStats();
    equal = ls == rs && left.finished() == right.finished() &&
            SandboxRecorder::stateChecksum(left.engine()) ==
                SandboxRecorder::stateChecksum(right.engine()) &&
            sameContactBall(lb, rb) && sameContactStats(lst, rst);
  }
  check(equal && left.finished() && right.finished(),
        "contact fixture ownership, attribution, stats and motion match every "
        "step");
  check(a->report() == b->report() && sameEvents(left.engine(), right.engine()),
        "contact fixture reports and event order/attribution match");
  check(ar.correct && br.correct && ar.counts == br.counts &&
            ar.contactStates && br.contactStates,
        "contact fixture dispatch and intermediate claim/release states agree");
  if (std::string_view(name) == "Shot target" &&
      left.engine().getBall().possessionState().inKeeperHands)
  {
    finishHeldBall(left, right);
  }
  check(ar.correct && br.correct && ar.counts == br.counts,
        "continued held-ball steps execute the selected implementation");
  for (std::size_t i = 0; i < br.counts.size(); ++i)
  {
    tally().totalRoutes[i] += br.counts[i];
  }
  std::cout << "Compared " << name << " seed " << seed << " bodies "
            << static_cast<unsigned>(std::to_underlying(homeBody)) << '/'
            << static_cast<unsigned>(std::to_underlying(awayBody)) << " for "
            << steps << " steps\n";
}

void participantLifecycle(const Lineup& home, const Lineup& away,
                          const Player* incoming, const StatsConfig& config,
                          BodyId body)
{
  auto withBench = home;
  withBench.setReserves({incoming});
  MatchEngine a(withBench, away, Strategy{}, Strategy{}, config, 11,
                HandshakeId::BINTURONG, tally().testedPossession);
  MatchEngine b(withBench, away, Strategy{}, Strategy{}, config, 11,
                HandshakeId::BINTURONG, tally().testedPossession);
  Routes ar;
  Routes br;
  a.setRecorder(&ar);
  b.setRecorder(&br);
  for (auto* engine : {&a, &b})
  {
    engine->setBody(true, body);
    engine->setBody(false, body);
    engine->setOutOfPlay(
        OutOfPlayId::AARDVARK);  // Immediate substitution path.
    const auto* outgoing = home.getOutfieldPlayers().front().player;
    MatchScenario s;
    s.players.push_back({.playerId = outgoing->getId(),
                         .position = PITCH.at(0.3F, 0.05F),
                         .makingRun = false});
    s.carrierId = outgoing->getId();
    s.ballPosition = PITCH.at(0.3F, 0.05F);
    check(engine->startDrill(s), "set up lifecycle owner");
    check(engine->substitutePlayer(outgoing->getId(), incoming),
          "substitute a current owner");
    check(
        engine->getBall().possessionState().possessedBy == incoming &&
            engine->getBall().possessionState().lastPossessor == incoming,
        "substitution preserves legacy incoming ownership and history rewrite");
    const MatchEngine copied(*engine);
    check(
        (copied.getRecorder() == nullptr) &&
            copied.getPossessionVersion() == engine->getPossessionVersion() &&
            copied.getPossessionSnapshot() == engine->getPossessionSnapshot() &&
            possessionStateKey(copied) == possessionStateKey(*engine),
        "copy retains lifecycle state/version and detaches recorder");
    check(engine->removeBeforeKickOff(incoming->getId()),
          "remove a scenario owner");
    check(engine->getBall().possessionState().possessedBy == nullptr,
          "removing owner releases claim");
    check(engine->removeBeforeKickOff(
              away.getOutfieldPlayers().front().player->getId()),
          "remove a non-owner without transferring control");
    engine->feedBall(PITCH.at(0.4F, 0.1F), {.x = 3.0F, .y = 0.0F}, 0.0F,
                     away.getOutfieldPlayers()[1].player->getId());
    check((engine->getBall().possessionState().possessedBy == nullptr) &&
              (engine->getBall().possessionState().lastPossessor == nullptr) &&
              engine->getBall().possessionState().isPass,
          "feed creates expectation without control or last player");
  }
  auto ls = a.getPossessionSnapshot();
  auto rs = b.getPossessionSnapshot();
  rs.implementation = ls.implementation;
  check(ls == rs && sameEvents(a, b) && ar.correct && br.correct &&
            ar.counts == br.counts,
        "participant lifecycle and feed agree between possession versions");
  for (std::size_t i = 0; i < br.counts.size(); ++i)
  {
    tally().totalRoutes[i] += br.counts[i];
  }
}

void persistence()
{
  check(sandboxPossession() == PossessionId::BINTURONG,
        "new sandbox default is Binturong");
  for (PossessionId version : ALL_POSSESSIONS)
  {
    MatchSetup setup;
    setup.possession = version;
    auto json = SandboxJson::toJson(setup);
    MatchSetup loaded;
    std::string error;
    check(SandboxJson::fromJson(json, loaded, error) &&
              loaded.possession == version,
          "setup round-trip preserves selected possession");
    json.erase("possession");
    loaded.possession = PossessionId::BINTURONG;
    check(SandboxJson::fromJson(json, loaded, error) &&
              loaded.possession == PossessionId::AARDVARK,
          "missing old field defaults to Aardvark despite new sandbox default");
    json["possession"] = "invalid";
    check(!SandboxJson::fromJson(json, loaded, error),
          "unknown setup version rejected");
    json["possession"] = 12;
    check(!SandboxJson::fromJson(json, loaded, error),
          "wrong-type setup version rejected");
  }
  const ScratchDirectory scratch("possession-seam-check");
  const auto file = scratch.path / "possession-seam.json";
  MatchRecording recording;
  recording.setup.possession = PossessionId::BINTURONG;
  std::string error;
  check(Recordings::save(recording, file, error), "save versioned recording");
  auto loaded = Recordings::load(file, error);
  check(loaded && loaded->setup.possession == PossessionId::BINTURONG,
        "load recorded selection");
  nlohmann::json json;
  {
    std::ifstream in(file);
    in >> json;
  }
  json["version"] = 1;
  json["setup"].erase("possession");
  {
    std::ofstream out(file);
    out << json;
  }
  loaded = Recordings::load(file, error);
  check(!loaded && error.contains("older engine"),
        "old recording with incompatible pitch units is rejected");
  json["version"] = MatchRecording::VERSION;
  {
    std::ofstream out(file);
    out << json;
  }
  check(!Recordings::load(file, error),
        "new recording missing required selection rejected");
  json["setup"]["possession"] = "binturong";
  json["version"] = MatchRecording::VERSION + 1;
  {
    std::ofstream out(file);
    out << json;
  }
  check(!Recordings::load(file, error), "future recording version rejected");
}
bool selectPossession(int argc, char** argv)
{
  if (argc == 3 && std::string_view(argv[1]) == "--possession")
  {
    const auto selected = possessionFromKey(argv[2]);
    if (!selected)
    {
      return false;
    }
    tally().testedPossession = *selected;
    return true;
  }
  return argc == 1;
}

void compareShootouts(const Lineup& home, const Lineup& away,
                      const StatsConfig& config)
{
  for (auto out : {OutOfPlayId::AARDVARK, OutOfPlayId::BINTURONG})
  {
    for (auto homeBody : {BodyId::AARDVARK, BodyId::BINTURONG})
    {
      for (auto awayBody : {BodyId::AARDVARK, BodyId::BINTURONG})
      {
        compareVersions(home, away, config, BrainId::BINTURONG,
                        BrainId::BINTURONG, homeBody, awayBody, true, out);
      }
    }
  }
}

void compareOutfieldContacts(const StatsConfig& config, BodyId homeBody,
                             BodyId awayBody, unsigned seed)
{
  for (unsigned intent = 0; intent < 5; ++intent)
  {
    compareContactDrill(config, "Tackle",
                        {{"Defender's intent", static_cast<float>(intent)},
                         {"Attacker carries at", 3.0F},
                         {"Dribbling", 20.0F}},
                        homeBody, awayBody, seed);
  }
  compareContactDrill(config, "Tackle",
                      {{"Defender's intent", 0.0F},
                       {"Attacker carries at", 1.0F},
                       {"Dribbling", 85.0F}},
                      homeBody, awayBody, seed);
  for (unsigned aim = 0; aim < 3; ++aim)
  {
    compareContactDrill(config, "Header target",
                        {{"Header", static_cast<float>(aim)}}, homeBody,
                        awayBody, seed);
  }
  for (unsigned kind = 0; kind < 2; ++kind)
  {
    for (unsigned moving = 0; moving < 2; ++moving)
    {
      compareContactDrill(config, "Shot block",
                          {{"Ball", static_cast<float>(kind)},
                           {"Moving", static_cast<float>(moving * 2)},
                           {"Aim height (m)", kind == 0 ? 1.0F : 0.0F}},
                          homeBody, awayBody, seed);
    }
  }
  compareContactDrill(config, "Collision",
                      {{"Run-up (m)", 30.0F},
                       {"B run-up (m)", 30.0F},
                       {"B's run against A's (deg)", 180.0F},
                       {"Ball in after (s)", 2.0F},
                       {"Ball speed (m/s)", 12.0F},
                       {"Ball from (deg)", 90.0F},
                       {"Ball lift (m/s)", 0.0F}},
                      homeBody, awayBody, seed);
}

void compareKeeperContacts(const StatsConfig& config, BodyId homeBody,
                           BodyId awayBody, unsigned seed)
{
  constexpr std::array<float, 3> THROW_RANGES{20.0F, 40.0F, 55.0F};
  for (unsigned release = 0; release < 3; ++release)
  {
    compareContactDrill(config, "Keeper throw",
                        {{"Range (m)", THROW_RANGES[release]},
                         {"Release", release == 2 ? 1.0F : 0.0F}},
                        homeBody, awayBody, seed);
  }
  compareContactDrill(config, "Shot target",
                      {{"Keeper", 1.0F}, {"Goalkeeping", 35.0F}}, homeBody,
                      awayBody, seed);
  compareContactDrill(config, "Shot target",
                      {{"Keeper", 1.0F}, {"Ball comes in", 1.0F}}, homeBody,
                      awayBody, seed);
  compareContactDrill(config, "Shot target", {{"Power share", 0.01F}}, homeBody,
                      awayBody, seed);
}

void compareContactDrills(const StatsConfig& config)
{
  for (const auto homeBody : {BodyId::AARDVARK, BodyId::BINTURONG})
  {
    for (const auto awayBody : {BodyId::AARDVARK, BodyId::BINTURONG})
    {
      for (unsigned seed = 1; seed <= 3; ++seed)
      {
        compareOutfieldContacts(config, homeBody, awayBody, seed);
        compareKeeperContacts(config, homeBody, awayBody, seed);
      }
    }
  }
}

void compareKeeperFixtures(const StatsConfig& config)
{
  using enum BodyId;
  for (unsigned seed = 1; seed <= 6; ++seed)
  {
    for (auto body : {AARDVARK, BINTURONG})
    {
      compareContactDrill(config, "Keeper claim fixture",
                          {{"Goalkeeping", 1.0F}, {"Crowding (m)", 2.5F}}, body,
                          body, seed);
    }
    compareContactDrill(config, "Keeper claim fixture",
                        {{"Goalkeeping", 99.0F}, {"Crowding (m)", 1.5F}},
                        BINTURONG, BINTURONG, seed);
    for (float aim : {0.8F, 1.6F, 2.4F})
    {
      compareContactDrill(config, "Shot target",
                          {{"Keeper", 1.0F},
                           {"Goalkeeping", 99.0F},
                           {"Aim across (m)", aim},
                           {"Power share", 0.4F}},
                          BINTURONG, BINTURONG, seed);
    }
  }
}

bool exercised(PossessionObservation op)
{
  return tally()
             .totalRoutes[static_cast<std::size_t>(std::to_underlying(op))] !=
         0;
}

// A changed live policy can stop the old match seeds exercising a rare
// legal branch. Keep explicit deterministic coverage instead of dropping it.
void coverRareBranches(const Lineup& home, const Lineup& away,
                       const StatsConfig& config)
{
  using enum PossessionObservation;
  const auto missingRare = []
  {
    for (auto op : {REARM_SHOT_AFTER_BOUNCE, NOTE_DIRECT_FREE_KICK_SHOT,
                    MARK_WALL_STOPPED_SHOT, CREDIT_WALL_BLOCKER})
    {
      if (!exercised(op))
      {
        return true;
      }
    }
    return false;
  };
  // Bounded deterministic coverage search; all compared runs must still
  // match. Emitted result lines identify every seed used for reproduction.
  for (unsigned seed = 9; seed <= 64 && missingRare(); ++seed)
  {
    if (!exercised(REARM_SHOT_AFTER_BOUNCE) ||
        !exercised(MARK_WALL_STOPPED_SHOT) || !exercised(CREDIT_WALL_BLOCKER))
    {
      compareVersions(home, away, config, BrainId::AARDVARK, BrainId::AARDVARK,
                      BodyId::AARDVARK, BodyId::AARDVARK, false,
                      OutOfPlayId::AARDVARK, seed);
    }
    if (!exercised(NOTE_DIRECT_FREE_KICK_SHOT))
    {
      compareVersions(home, away, config, BrainId::AARDVARK, BrainId::AARDVARK,
                      BodyId::BINTURONG, BodyId::BINTURONG, false,
                      OutOfPlayId::AARDVARK, seed);
    }
  }
}

void checkRouteCoverage()
{
  const auto& totalRoutes = tally().totalRoutes;
  for (std::size_t i = 0; i < totalRoutes.size(); ++i)
  {
    if (i == static_cast<std::size_t>(std::to_underlying(
                 PossessionObservation::EXPIRE_TOUCH_CLAIM)) &&
        tally().testedPossession == PossessionId::AARDVARK)
    {
      check(totalRoutes[i] == 0,
            "Aardvark never expires touch claims through the new policy");
      continue;
    }
    if (totalRoutes[i] == 0)
    {
      std::cerr << "Unexercised observation: " << i << '\n';
    }
    check(totalRoutes[i] > 0,
          "all observable possession operations exercised across fixtures");
  }
}

void reportControlObservations()
{
  const Tally& seen = tally();
  if (seen.testedPossession == PossessionId::BINTURONG)
  {
    check(seen.controlCollections > 0 && seen.controlReacquisitions > 0 &&
              seen.controlLosses > 0 && seen.controlGraceSamples > 0 &&
              seen.retainedBeyondCollectionReach > 0,
          "integration fixtures exercise acquisition, loss, grace and retained "
          "dribbles");
  }
  std::cout << "Control observations: collections " << seen.controlCollections
            << ", reacquisitions " << seen.controlReacquisitions << ", losses "
            << seen.controlLosses << ", grace " << seen.controlGraceSamples
            << ", retained beyond collection reach "
            << seen.retainedBeyondCollectionReach << '\n';
  std::cout << "Claim expiry observations: " << seen.claimExpiries << '\n';
}
}  // namespace

int main(int argc, char** argv)
{
  if (!selectPossession(argc, argv))
  {
    return 2;
  }
  persistence();
  auto config = Lab::loadStatsConfig();
  std::vector<std::unique_ptr<Player>> pool;
  const auto home = Lab::buildLabLineup(1, 65, pool);
  const auto away = Lab::buildLabLineup(2, 65, pool);
  const auto reserve = Lab::buildLabLineup(3, 65, pool);
  for (auto body : {BodyId::AARDVARK, BodyId::BINTURONG})
  {
    participantLifecycle(
        home, away, reserve.getOutfieldPlayers().front().player, config, body);
  }
  compareVersions(home, away, config, BrainId::AARDVARK, BrainId::AARDVARK,
                  BodyId::AARDVARK, BodyId::AARDVARK);
  compareVersions(home, away, config, BrainId::BINTURONG, BrainId::BINTURONG,
                  BodyId::BINTURONG, BodyId::BINTURONG);
  compareVersions(home, away, config, BrainId::BINTURONG, BrainId::AARDVARK,
                  BodyId::BINTURONG, BodyId::AARDVARK);
  compareVersions(home, away, config, BrainId::AARDVARK, BrainId::BINTURONG,
                  BodyId::AARDVARK, BodyId::BINTURONG);
  for (unsigned seed = 1; seed <= 8; ++seed)
  {
    compareVersions(home, away, config, BrainId::AARDVARK, BrainId::AARDVARK,
                    BodyId::AARDVARK, BodyId::AARDVARK, false,
                    OutOfPlayId::AARDVARK, seed);
  }
  compareShootouts(home, away, config);
  compareFirstTimeDrill(config, "First-time pass", true);
  compareFirstTimeDrill(config, "First-time pass", false);
  compareFirstTimeDrill(config, "Shot target", true);
  compareFirstTimeDrill(config, "Shot target", false);
  compareFirstTimeDrill(config, "Pass", false);
  compareContactDrills(config);
  check(tally().contestedHeaders > 0,
        "full-match fixtures exercise contested aerial contacts");
  compareKeeperFixtures(config);
  coverRareBranches(home, away, config);
  checkRouteCoverage();
  reportControlObservations();
  if (tally().failures == 0)
  {
    std::cout << "PASS: possession version dispatch, compatibility and copy "
                 "contracts\n";
  }
  return tally().failures == 0 ? 0 : 1;
}
