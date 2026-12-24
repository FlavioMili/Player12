// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// The Binturong AI manager: a managed side's touchline - substitutions
// (injuries, medical limits, fatigue, cards, the score), who comes on, and
// the late shouts - the version being developed (see match_manager.h). It
// started as an exact copy of the Aardvark manager
// (match_manager_aardvark.cpp). Every function here is a MatchEngine member
// with the "Binturong" suffix, declared in match_manager_binturong_members.h;
// the engine reaches them through the dispatchers in
// match_manager_dispatch.cpp.
//
// Change behaviour freely here. A helper shared with the rest of the engine
// (performSubstitution, removeFromPitch, startShout,
// MedicalCentre::substitutionDue) is shared by every manager: copy it into
// this manager (with the Binturong suffix) before changing it. To keep this
// version for comparison, freeze it and copy it to a new version the same
// way.

#include <algorithm>
#include <array>
#include <limits>

#include "model/match_engine.h"
#include "model/match_engine_internal.h"
#include "model/match_tuning.h"
#include "model/medical_centre.h"
#include "model/player.h"
#include "model/role_utils.h"

using namespace MatchEngineInternal;

namespace
{
/** One player's claim to be replaced. */
struct Need
{
  MatchPlayer* player = nullptr;
  float score = 0.0F;
  SubstitutionReason reason = SubstitutionReason::FATIGUE;
  int wantedGroup = 2;
};

/** How tired, and how clearly needed, a change must be at this minute. */
struct NeedLimits
{
  float fatigueThreshold = 0.0F;
  float minimumNeed = 0.0F;
  int reserve = 0;
};

NeedLimits needLimits(float minute)
{
  const float fatigueThreshold =
      MatchTuning::Substitution::FATIGUE_THRESHOLD +
      (minute >= MatchTuning::Substitution::LATE_GAME_MINUTE
           ? MatchTuning::Substitution::FATIGUE_THRESHOLD_LATE_GAIN
           : 0.0F);
  const float minimumNeed =
      MatchTuning::Substitution::MINIMUM_NEED *
      (minute >= MatchTuning::Substitution::LATE_GAME_MINUTE
           ? MatchTuning::Substitution::LATE_NEED_SHARE
           : 1.0F);
  // Keep one change in reserve for late injuries until the final minutes.
  const int reserve =
      minute < MatchTuning::Substitution::LATE_GAME_MINUTE ? 1 : 0;
  return {.fatigueThreshold = fatigueThreshold,
          .minimumNeed = minimumNeed,
          .reserve = reserve};
}

Need substitutionNeed(MatchPlayer& player, float minute, float fatigueThreshold,
                      int goalDifference)
{
  const PlayerRole role = player.role;
  Need need{.player = &player,
            .score = 0.0F,
            .reason = SubstitutionReason::FATIGUE,
            .wantedGroup = roleGroup(role)};
  need.score =
      std::max(0.0F, fatigueThreshold - player.stamina) *
          MatchTuning::Substitution::FATIGUE_NEED_SCALE *
          (isAttackingRole(role)
               ? MatchTuning::Substitution::ATTACKER_FATIGUE_NEED_FACTOR
               : 1.0F) +
      (minute - MatchTuning::Substitution::EARLIEST_TACTICAL_MINUTE) *
          MatchTuning::Substitution::MINUTE_NEED_GAIN * (1.0F - player.stamina);
  if (isAttackingRole(role) &&
      minute >= MatchTuning::Substitution::ATTACKER_ROTATION_MINUTE)
  {
    need.score +=
        (minute - MatchTuning::Substitution::ATTACKER_ROTATION_MINUTE) *
        MatchTuning::Substitution::ATTACKER_ROTATION_NEED_PER_MINUTE *
        (1.0F - player.stamina);
  }
  if (player.yellowCards > 0 && !isAttackingRole(role) &&
      minute >= MatchTuning::Substitution::CARD_RISK_MINUTE)
  {
    need.score += MatchTuning::Substitution::CARD_RISK_NEED;
    need.reason = SubstitutionReason::CARD_RISK;
  }
  if (goalDifference < 0 && isDefensiveRole(role) &&
      minute >= MatchTuning::Substitution::TRAILING_CHASE_MINUTE)
  {
    need.score += MatchTuning::Substitution::TACTICAL_NEED;
    need.reason = SubstitutionReason::TACTICAL;
    need.wantedGroup = 3;
  }
  else if (goalDifference > 0 && isAttackingRole(role) &&
           minute >= MatchTuning::Substitution::LEADING_PROTECT_MINUTE)
  {
    need.score += MatchTuning::Substitution::TACTICAL_NEED;
    need.reason = SubstitutionReason::TACTICAL;
    need.wantedGroup = 1;
  }
  return need;
}

/** Keeps the clearest needs, the strongest first. */
void rankNeed(std::array<Need, 3>& picks, const Need& need)
{
  for (std::size_t slot = 0; slot < picks.size(); ++slot)
  {
    if (need.score <= picks[slot].score)
    {
      continue;
    }
    for (std::size_t shifted = picks.size() - 1; shifted > slot; --shifted)
    {
      picks[shifted] = picks[shifted - 1];
    }
    picks[slot] = need;
    break;
  }
}

PlayerRole wantedRoleFor(const Need& need)
{
  if (need.wantedGroup == 3)
  {
    return PlayerRole::ST;
  }
  if (need.wantedGroup == 1)
  {
    return PlayerRole::CB;
  }
  return need.player->role;
}

/** Like for like; an injured keeper with no keeper on the bench gets anyone. */
template <typename CanChange, typename Choose>
const Player* injuryReplacement(const MatchPlayer& player,
                                const CanChange& canChange,
                                const Choose& choose)
{
  const Player* replacement =
      canChange() ? choose(player.role, player.isGoalkeeper) : nullptr;
  if ((replacement == nullptr) && player.isGoalkeeper && canChange())
  {
    replacement = choose(player.role, false);
  }
  return replacement;
}
}  // namespace

void MatchEngine::replaceInjuredBinturong(bool homeTeam)
{
  // Injured players leave at the first stoppage: replaced when possible, or
  // the team continues a player short.
  for (auto& player : players)
  {
    if (!active(player) || player.isHomeTeam != homeTeam || !player.isInjured)
    {
      continue;
    }
    if (const bool autoManaged =
            homeTeam ? homeAutoSubstitutions : awayAutoSubstitutions;
        !autoManaged)
    {
      continue;
    }
    // Treatment and the walk off hold up the restart.
    extendRestart(MatchTuning::Timing::INJURY_DELAY_SECONDS);
    const Player* replacement = injuryReplacement(
        player, [this, homeTeam] { return canSubstitute(homeTeam); },
        [this, homeTeam](PlayerRole role, bool keeper)
        { return chooseReplacementBinturong(homeTeam, role, keeper); });
    if ((replacement == nullptr) ||
        !performSubstitution(player, replacement, SubstitutionReason::INJURY))
    {
      removeFromPitch(player);
    }
  }
}

void MatchEngine::runAiSubstitutionsForBinturong(bool homeTeam)
{
  replaceInjuredBinturong(homeTeam);

  if (!medicalFlags.empty())
  {
    runMedicalSubstitutionsBinturong(homeTeam);
  }
  if (!(homeTeam ? homeAutoSubstitutions : awayAutoSubstitutions) ||
      state == MatchState::PENALTY || period < 2 ||
      matchTimeMinutes < MatchTuning::Substitution::EARLIEST_TACTICAL_MINUTE)
  {
    return;
  }

  const int goalDifference =
      homeTeam ? homeScore - awayScore : awayScore - homeScore;
  const float minute = matchTimeMinutes;
  const auto [fatigueThreshold, minimumNeed, reserve] = needLimits(minute);
  std::array<Need, 3> picks{};
  for (auto& player : players)
  {
    if (!active(player) || player.isHomeTeam != homeTeam || player.isGoalkeeper)
    {
      continue;
    }
    const Need need =
        substitutionNeed(player, minute, fatigueThreshold, goalDifference);
    if (need.score < minimumNeed * MatchTuning::Substitution::WINDOW_NEED_SHARE)
    {
      continue;
    }
    rankNeed(picks, need);
  }

  // The clearest need opens a window; a second or third change joins it at
  // a lower need, as managers make double changes to save windows.
  if (picks[0].score < minimumNeed)
  {
    return;
  }
  for (const Need& need : picks)
  {
    const Player* replacement = nullptr;
    if ((need.player != nullptr) && canSubstitute(homeTeam) &&
        getSubstitutionsUsed(homeTeam) < maxSubstitutions() - reserve)
    {
      replacement =
          chooseReplacementBinturong(homeTeam, wantedRoleFor(need), false);
    }
    if (replacement == nullptr)
    {
      break;
    }
    performSubstitution(*need.player, replacement, need.reason);
  }
}

void MatchEngine::runMedicalSubstitutionsBinturong(bool homeTeam)
{
  if (!(homeTeam ? homeAutoSubstitutions : awayAutoSubstitutions) ||
      state == MatchState::PENALTY)
  {
    return;
  }
  for (auto& player : players)
  {
    if (!active(player) || player.isHomeTeam != homeTeam || player.isGoalkeeper)
    {
      continue;
    }
    const PlayerID id = player.player->getId();
    // The limit counts his own minutes on the pitch: a flagged substitute
    // starts from nothing when he comes on.
    if (const auto entry =
            std::ranges::find_if(medicalFlags, [id](const auto& flagged)
                                 { return flagged.first == id; });
        entry == medicalFlags.end() ||
        !MedicalCentre::substitutionDue(
            entry->second, static_cast<int>(statsOf(player).minutesPlayed)))
    {
      continue;
    }
    if (!canSubstitute(homeTeam))
    {
      return;
    }
    // Like for like, as for a tired player.
    if (const Player* replacement =
            chooseReplacementBinturong(homeTeam, player.role, false))
    {
      performSubstitution(player, replacement, SubstitutionReason::FATIGUE);
    }
  }
}

const Player* MatchEngine::chooseReplacementBinturong(bool homeTeam,
                                                      PlayerRole role,
                                                      bool wantGoalkeeper) const
{
  const auto& bench = homeTeam ? homeBench : awayBench;
  const Player* best = nullptr;
  float bestScore = -std::numeric_limits<float>::infinity();
  for (const Player* candidate : bench)
  {
    if (candidate == nullptr)
    {
      continue;
    }
    if (const bool keeper = candidate->getRole() == PlayerRole::GK;
        keeper != wantGoalkeeper)
    {
      continue;
    }
    const float fit = coversGroupOf(*candidate, role)
                          ? MatchTuning::Substitution::ROLE_FIT_BONUS
                          : 0.0F;
    const float score =
        fit + (static_cast<float>(candidate->getOverall(statsConfig)) /
               MatchTuning::Player::RATING_SCALE);
    if (score > bestScore)
    {
      bestScore = score;
      best = candidate;
    }
  }
  return best;
}

void MatchEngine::runAiTouchlineBinturong(bool homeTeam)
{
  using T = MatchTuning::Touchline;
  if (period < 2 || getShoutStrength(homeTeam) > 0.0F)
  {
    return;
  }
  const int lead = homeTeam ? homeScore - awayScore : awayScore - homeScore;
  if (lead < 0 && matchTimeMinutes >= T::AI_SHOOT_ON_SIGHT_MINUTE)
  {
    startShout(homeTeam, MatchShout::SHOOT_ON_SIGHT);
  }
  else if (lead < 0 && matchTimeMinutes >= T::AI_CHASE_MINUTE)
  {
    startShout(homeTeam, MatchShout::PUSH_HIGHER);
  }
  else if (lead > 0 && matchTimeMinutes >= T::AI_PROTECT_MINUTE)
  {
    startShout(homeTeam, MatchShout::DROP_DEEPER);
  }
}
