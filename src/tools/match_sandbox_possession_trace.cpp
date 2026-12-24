// -----------------------------------------------------------------------------
// Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
// See the LICENSE file in the project root.
// -----------------------------------------------------------------------------
#include "tools/match_sandbox_possession_trace.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <nlohmann/json.hpp>
#include <ostream>
#include <string>
#include <utility>

#include "model/match_engine.h"
#include "model/match_recorder.h"
#include "model/match_tuning.h"
#include "tools/match_sandbox_names.h"
#include "tools/match_sandbox_recorder.h"

namespace
{
using Json = nlohmann::json;

/** Gate cases are kept only this close to the ball (m). */
constexpr int GATE_RADIUS_METRES = 6;
/** The longest trace: a whole hour of play. */
constexpr double MAX_TRACE_SECONDS = 3600.0;

Json snapshot(const PossessionSnapshot& state)
{
  return {{"implementation", possessionKey(state.implementation)},
          {"mode", possessionModeName(state.mode)},
          {"tick", state.tick},
          {"seconds", state.seconds},
          {"open_play", state.openPlay},
          {"owner", state.legacyOwner},
          {"controller", state.controller},
          {"claimant", state.claimant},
          {"receiver", state.expectedReceiver},
          {"pending_passer", state.pendingPasser},
          {"legacy_last_possessor", state.legacyLastPossessor},
          {"legacy_kicker", state.legacyKicker},
          {"legacy_deflector", state.legacyDeflector},
          {"last_physical_touch", nullptr},
          {"last_deliberate_play", nullptr},
          {"last_controlled_home", state.lastControlledTeamHome.has_value()
                                       ? Json(*state.lastControlledTeamHome)
                                       : Json(nullptr)},
          {"in_touch", state.inTouch},
          {"collected", state.collected},
          {"claim_uncontrolled_seconds", state.claimUncontrolledSeconds},
          {"pass_offside_players", state.passOffsidePlayers},
          {"claim_unrecoverable_seconds", state.claimUnrecoverableSeconds},
          {"foot_control", state.footControlled.has_value()
                               ? Json(*state.footControlled)
                               : Json(nullptr)},
          {"dropping", state.dropping},
          {"hands", state.inHands},
          {"pass", state.pass},
          {"shot", state.shot},
          {"meet_for", state.meetFor},
          {"path_since", state.pathSince},
          {"owner_gap_m", state.ownerGapMetres}};
}

Json playerState(const MatchEngine& engine, const MatchPlayer& player)
{
  const MatchBall& ball = engine.getBall();
  const MatchPitch& pitch = engine.getPitch();
  const float dx = player.position.x - ball.position.x;
  const float dy = player.position.y - ball.position.y;
  return {
      {"id", (player.player != nullptr) ? player.player->getId() : 0},
      {"home", player.isHomeTeam},
      {"position",
       {pitch.fractionX(player.position), pitch.fractionY(player.position)}},
      {"velocity_mps", {player.velocity.x, player.velocity.y}},
      {"facing_rad", player.facingAngle},
      {"gap_m", std::hypot(dx, dy)},
      {"intent", SandboxNames::intent(player.intent)},
      {"target",
       {pitch.fractionX(player.tacticalTarget),
        pitch.fractionY(player.tacticalTarget)}},
      {"chasing", player.chasingLooseBall},
      {"meet_seconds", player.looseBallMeetSeconds},
      {"foot_cooldown", player.footCooldown},
      {"trap_timer", player.trapTimer},
      {"fallen", player.fallen},
      {"airborne", player.airborne()}};
}

class PossessionTrace final : public MatchRecorder
{
 public:
  explicit PossessionTrace(std::ostream& output) : out(&output) {}
  [[nodiscard]] bool wantsPossession() const override { return true; }
  void onPossessionObservation(const MatchEngine& engine,
                               PossessionObservation kind,
                               const PossessionSnapshot& state,
                               PossessionId executedVersion) override
  {
    static constexpr auto NAMES =
        std::to_array<const char*>({"assign-owner",
                                    "acquire",
                                    "clear-owner",
                                    "clear-flight",
                                    "update-touch",
                                    "note-touch",
                                    "begin-touch-claim",
                                    "begin-collected-dribble",
                                    "note-dribble-touch",
                                    "record-pass-completion",
                                    "credit-pass-completion",
                                    "release",
                                    "begin-pass-flight",
                                    "finish-pass-flight",
                                    "note-shot-flight",
                                    "consume-first-time-intent",
                                    "consume-pending-strike",
                                    "note-free-ball-tackle",
                                    "settle-tackle",
                                    "track-header-run",
                                    "cancel-pending-tackle",
                                    "note-header-contact",
                                    "credit-header-shot",
                                    "begin-header-play",
                                    "note-cushioned-header",
                                    "note-tackle-nudge",
                                    "begin-poked-tackle",
                                    "finish-poked-tackle",
                                    "credit-immediate-tackle-win",
                                    "arm-tackle-strike",
                                    "lose-ball-on-fall",
                                    "note-fallen-deflection",
                                    "note-body-deflection-hit",
                                    "begin-body-deflection",
                                    "begin-shot-deflection",
                                    "end-deflected-shot-flight",
                                    "finish-shot-deflection",
                                    "note-failed-touch",
                                    "begin-keeper-hold",
                                    "rebase-keeper-hold",
                                    "end-keeper-hold",
                                    "note-keeper-distribution",
                                    "begin-keeper-hand-rebound",
                                    "note-keeper-shot-resolved",
                                    "finish-keeper-parry",
                                    "credit-keeper-save",
                                    "complete-keeper-save",
                                    "begin-legacy-keeper-punch",
                                    "finish-legacy-keeper-punch",
                                    "rearm-shot-after-bounce",
                                    "end-spent-keeper-shot",
                                    "assign-restart-owner",
                                    "mark-throw-entry",
                                    "note-woodwork-contact",
                                    "mark-wall-stopped-shot",
                                    "credit-wall-blocker",
                                    "note-shot-set-piece-origin",
                                    "note-direct-free-kick-shot",
                                    "reset-shootout-ball",
                                    "reset-rule-contact-attempts",
                                    "reset-lifecycle-ball",
                                    "assign-scenario-owner",
                                    "begin-fed-ball",
                                    "finish-fed-ball",
                                    "remember-phase-team",
                                    "note-carrier-history",
                                    "substitute-possession",
                                    "release-removed-player",
                                    "clear-shooter-history",
                                    "set-pass-flight-target",
                                    "note-goal-side",
                                    "prepare-shot-assist",
                                    "note-contact-actor",
                                    "note-path-change",
                                    "advance-shot-flight-clock",
                                    "note-throw-team",
                                    "expire-touch-claim"});
    static_assert(NAMES.size() == static_cast<unsigned>(std::to_underlying(
                                      PossessionObservation::COUNT)));
    emit({{"type", "helper"},
          {"operation",
           NAMES.at(static_cast<std::size_t>(std::to_underlying(kind)))},
          {"executed_possession", possessionKey(executedVersion)},
          {"state", snapshot(state)},
          {"match_state", std::to_underlying(engine.getState())},
          {"intermediate", true}});
    ++helperEvents;
  }
  void onPossessionContactGate(const MatchEngine& engine,
                               const MatchPlayer& player,
                               PossessionContactGate gate) override
  {
    const Json actor = playerState(engine, player);
    // Gates can precede reach testing. Keep nearby cases, not every distant
    // teammate skipped by an early friendly-pass gate on every substep.
    if (actor.at("gap_m").get<float>() > static_cast<float>(GATE_RADIUS_METRES))
    {
      return;
    }
    const std::string reason(possessionGateName(gate));
    ++gates[reason];
    emit({{"type", "contact-gate"},
          {"reason", reason},
          {"reach_confirmed",
           gate == PossessionContactGate::WAIT_FOR_CLOSER ||
               gate == PossessionContactGate::CONTACT_NOT_COMMITTED},
          {"actor", actor},
          {"state", snapshot(engine.getPossessionSnapshot())},
          {"ball_position",
           {engine.getPitch().fractionX(engine.getBall().position),
            engine.getPitch().fractionY(engine.getBall().position)}},
          {"ball_velocity_mps",
           {engine.getBall().velocity.x, engine.getBall().velocity.y}}});
  }
  void onTeamPlan(const MatchEngine& engine, const MatchTeamPlan& plan) override
  {
    emit({{"type", "team-plan"},
          {"tick", engine.getSimulatedSteps()},
          {"home", plan.homeTeam},
          {"candidates", plan.pressers},
          {"arrival_seconds", plan.pressArrivalSeconds},
          {"note",
           "Actual selected pair/ranking keys; receiver priority may override "
           "rank."}});
  }
  void onStepEnd(const MatchEngine& engine) override
  {
    const auto state = engine.getPossessionSnapshot();
    const auto issues = possessionIssues(state);
    if (issues != 0)
    {
      ++issueSteps;
    }
    Json actors = Json::array();
    for (const MatchPlayer& player : engine.getPlayers())
    {
      if ((player.player != nullptr) && player.onPitch)
      {
        actors.push_back(playerState(engine, player));
      }
    }
    const auto& ball = engine.getBall();
    emit({{"type", "step"},
          {"state", snapshot(state)},
          {"issue_mask", issues},
          {"match_state", std::to_underlying(engine.getState())},
          {"ball_position",
           {engine.getPitch().fractionX(ball.position),
            engine.getPitch().fractionY(ball.position)}},
          {"ball_height_m", ball.z},
          {"ball_velocity_mps",
           {ball.velocity.x, ball.velocity.y, ball.velocityZ}},
          {"actors", std::move(actors)}});
  }
  void emit(const Json& record) { *out << record.dump() << '\n'; }
  [[nodiscard]] std::uint64_t helperEventCount() const { return helperEvents; }
  [[nodiscard]] std::uint64_t issueStepCount() const { return issueSteps; }
  [[nodiscard]] const std::map<std::string, std::uint64_t, std::less<>>&
  nearbyGates() const
  {
    return gates;
  }

 private:
  std::ostream* out;
  std::uint64_t helperEvents = 0;
  std::uint64_t issueSteps = 0;
  std::map<std::string, std::uint64_t, std::less<>> gates;
};
}  // namespace

int tracePossessionPair(MatchEngine& observed, MatchEngine& reference,
                        double seconds, std::ostream& output)
{
  if (!std::isfinite(seconds) || seconds <= 0.0 ||
      seconds > MAX_TRACE_SECONDS || (observed.getRecorder() != nullptr) ||
      (reference.getRecorder() != nullptr))
  {
    return 2;
  }
  PossessionTrace trace(output);
  observed.setRecorder(&trace);
  // Detach even if a stream/allocation exception escapes: no dangling recorder.
  class Detach
  {
   public:
    explicit Detach(MatchEngine& match) : engine(&match) {}
    Detach(const Detach&) = delete;
    Detach& operator=(const Detach&) = delete;
    Detach(Detach&&) = delete;
    Detach& operator=(Detach&&) = delete;
    ~Detach() { engine->setRecorder(nullptr); }

   private:
    MatchEngine* engine;
  };
  const Detach detach{observed};
  const MatchEngine copied(observed);
  const bool copyDetached =
      copied.getRecorder() == nullptr &&
      copied.getPossessionSnapshot() == observed.getPossessionSnapshot();
  trace.emit(
      {{"type", "metadata"},
       {"schema", 1},
       {"seconds_requested", seconds},
       {"possession", possessionKey(observed.getPossessionVersion())},
       {"projection", "legacy-read-only"},
       {"brains",
        {brainKey(observed.getBrain(true)),
         brainKey(observed.getBrain(false))}},
       {"bodies",
        {bodyKey(observed.getBody(true)), bodyKey(observed.getBody(false))}},
       {"handshake", handshakeKey(observed.getHandshake())},
       {"referee", refereeKey(observed.getReferee())},
       {"managers",
        {managerKey(observed.getManager(true)),
         managerKey(observed.getManager(false))}},
       {"ball_physics", ballPhysicsKey(observed.getBallPhysics())},
       {"out_of_play", outOfPlayKey(observed.getOutOfPlay())},
       {"gate_radius_m", GATE_RADIUS_METRES},
       {"note",
        "Possession helpers dispatch per match. Helper snapshots may be "
        "partial; issues sampled at step end. Gate log is not an "
        "exhaustive eligibility judgement."}});
  const auto ticks = static_cast<std::uint64_t>(std::ceil(
      seconds / static_cast<double>(MatchTuning::Timing::FIXED_STEP_SECONDS)));
  bool identical = copyDetached && observed.getPossessionSnapshot() ==
                                       reference.getPossessionSnapshot();
  std::uint64_t advanced = 0;
  while (advanced < ticks && identical &&
         observed.getState() != MatchState::FULL_TIME)
  {
    observed.advance(MatchTuning::Timing::FIXED_STEP_SECONDS);
    reference.advance(MatchTuning::Timing::FIXED_STEP_SECONDS);
    identical =
        observed.getState() == reference.getState() &&
        observed.getPossessionSnapshot() == reference.getPossessionSnapshot() &&
        SandboxRecorder::stateChecksum(observed) ==
            SandboxRecorder::stateChecksum(reference);
    if (!output)
    {
      return 2;
    }
    ++advanced;
  }
  trace.emit({{"type", "summary"},
              {"ticks_compared", advanced},
              {"observed_matches_reference", identical},
              {"copy_detaches_recorder", copyDetached},
              {"helper_events", trace.helperEventCount()},
              {"issue_steps", trace.issueStepCount()},
              {"nearby_gates", trace.nearbyGates()}});
  if (!output)
  {
    return 2;
  }
  return identical ? 0 : 1;
}
