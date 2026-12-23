// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "match_changes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

#include "model/match_tuning.h"
#include "model/player.h"

namespace MatchChanges
{
namespace
{
constexpr float SLIDER_TOLERANCE = 0.001F;
/** Same tolerance as the lineup's formation detection. */
constexpr float FORMATION_TOLERANCE = 0.03F;
/** Weight of the natural role against the overall when picking cover. */
constexpr double BASE_WEIGHT = 0.35;
constexpr double FIT_WEIGHT = 0.65;
/** A substitute this tired is a poor choice (condition in [0, 1]). */
constexpr float TIRED_SUBSTITUTE = 0.75F;

bool isDefensive(PlayerRole role)
{
  using enum PlayerRole;
  switch (role)
  {
    case CB:
    case LB:
    case RB:
    case CDM:
    case CM:
    case LM:
    case RM:
      return true;
    default:
      return false;
  }
}

const MatchPlayer* onPitch(const MatchEngine& engine, bool home, PlayerID id)
{
  for (const MatchPlayer& player : engine.getPlayers())
  {
    if ((player.player != nullptr) && player.onPitch &&
        player.isHomeTeam == home && player.player->getId() == id)
    {
      return &player;
    }
  }
  return nullptr;
}

const Player* benchPlayer(std::span<const Player* const> bench, PlayerID id)
{
  for (const Player* player : bench)
  {
    if ((player != nullptr) && player->getId() == id)
    {
      return player;
    }
  }
  return nullptr;
}

float metresBetween(Vector2F first, Vector2F second)
{
  return std::hypot(
      (first.x - second.x) * MatchTuning::Pitch::MATCH_LENGTH_METRES,
      (first.y - second.y) * MatchTuning::Pitch::MATCH_WIDTH_METRES);
}

/** A player on the pitch the assistant would take off, and why. */
struct Need
{
  const MatchPlayer* player;
  std::byte reasons;
  float urgency;
};

// Players worth replacing, most urgent first.
std::vector<Need> substitutionNeeds(const MatchEngine& engine, bool home,
                                    const SubstitutionPlan& plan)
{
  using Tuning = MatchTuning::Substitution;
  const float minute = engine.getMatchTimeMinutes();
  std::vector<Need> needs;
  for (const MatchPlayer& player : engine.getPlayers())
  {
    if ((player.player == nullptr) || !player.onPitch ||
        player.isHomeTeam != home || plan.involves(player.player->getId()))
    {
      continue;
    }
    std::byte reasons{};
    float urgency = 0.0F;
    if (player.isInjured)
    {
      reasons |= static_cast<std::byte>(SUGGEST_INJURED);
      urgency += 2.0F;
    }
    if (player.stamina < Tuning::FATIGUE_THRESHOLD)
    {
      reasons |= static_cast<std::byte>(SUGGEST_TIRED);
      urgency += Tuning::FATIGUE_THRESHOLD - player.stamina + 0.1F;
    }
    if (player.yellowCards > 0 && minute >= Tuning::CARD_RISK_MINUTE &&
        !player.isGoalkeeper && isDefensive(player.player->getRole()))
    {
      reasons |= static_cast<std::byte>(SUGGEST_BOOKED);
      urgency += Tuning::CARD_RISK_NEED;
    }
    if (reasons != std::byte{})
    {
      needs.push_back(
          {.player = &player, .reasons = reasons, .urgency = urgency});
    }
  }
  std::ranges::sort(needs, [](const Need& left, const Need& right)
                    { return left.urgency > right.urgency; });
  return needs;
}

// The best free substitute for the outgoing player, or nullptr.
const Player* bestSubstitute(const MatchEngine& engine,
                             std::span<const Player* const> bench,
                             const SubstitutionPlan& plan,
                             const std::vector<PlayerID>& taken,
                             const MatchPlayer& outgoing,
                             const StatsConfig& config)
{
  const bool keeper = outgoing.isGoalkeeper;
  const PlayerRole role = outgoing.player->getRole();
  const Player* best = nullptr;
  double bestScore = -std::numeric_limits<double>::infinity();
  for (const Player* candidate : bench)
  {
    if ((candidate == nullptr) || plan.involves(candidate->getId()) ||
        engine.findPlayerStats(candidate->getId()) != nullptr ||
        std::ranges::find(taken, candidate->getId()) != taken.end())
    {
      continue;
    }
    if ((candidate->getRole() == PlayerRole::GK) != keeper)
    {
      continue;
    }
    const double fit =
        keeper ? 1.0 : static_cast<double>(positionFit(*candidate, role));
    const float condition = candidate->getDynamics().condition / 100.0F;
    const double score = candidate->getOverall(config) *
                         (BASE_WEIGHT + FIT_WEIGHT * fit) *
                         (condition < TIRED_SUBSTITUTE ? 0.85 : 1.0);
    if (score > bestScore)
    {
      bestScore = score;
      best = candidate;
    }
  }
  return best;
}

// Occupant of each formation slot (nullptr for a slot left empty).
std::array<const Player*, 10> slotOccupants(const MatchEngine& engine,
                                            bool home)
{
  std::array<const Player*, 10> occupants{};
  for (const MatchPlayer& player : engine.getPlayers())
  {
    if ((player.player == nullptr) || !player.onPitch ||
        player.isHomeTeam != home || player.isGoalkeeper ||
        player.formationSlot < 0 ||
        static_cast<std::size_t>(static_cast<int>(player.formationSlot)) >=
            occupants.size())
    {
      continue;
    }
    occupants[static_cast<std::size_t>(
        static_cast<int>(player.formationSlot))] = player.player;
  }
  return occupants;
}

struct SlotSpot
{
  std::size_t slot = 0;
  std::size_t spot = 0;
};

// The best remaining (current slot, preset spot) pair.
SlotSpot bestPairing(const std::vector<Vector2F>& shape,
                     const Formation::Preset& preset,
                     const std::array<const Player*, 10>& occupants,
                     const std::array<bool, 10>& slotDone,
                     const std::array<bool, 10>& spotDone)
{
  float bestScore = -std::numeric_limits<float>::infinity();
  SlotSpot best;
  for (std::size_t slot = 0; slot < shape.size(); ++slot)
  {
    if (slotDone[slot])
    {
      continue;
    }
    // Occupied slots are matched before empty ones.
    const bool occupied = occupants[slot] != nullptr;
    for (std::size_t spot = 0; spot < preset.slots.size(); ++spot)
    {
      if (spotDone[spot])
      {
        continue;
      }
      const float fit =
          occupied ? positionFit(*occupants[slot], preset.slots[spot].role)
                   : 0.0F;
      const float score =
          (occupied ? 10.0F : 0.0F) + (fit * 4.0F) -
          (metresBetween(shape[slot], preset.slots[spot].position) / 100.0F);
      if (score > bestScore)
      {
        bestScore = score;
        best = {.slot = slot, .spot = spot};
      }
    }
  }
  return best;
}
}  // namespace

const char* refusalKey(Refusal refusal)
{
  using enum Refusal;
  switch (refusal)
  {
    case NONE:
      return "";
    case MATCH_OVER:
      return "SUBSTITUTION_REFUSED_FINISHED";
    case LIMIT:
      return "SUBSTITUTION_REFUSED_LIMIT";
    case WINDOWS:
      return "SUBSTITUTION_REFUSED_WINDOWS";
    case NOT_NOW:
      return "SUBSTITUTION_REFUSED_NOW";
    case NOT_ON_PITCH:
      return "SUBSTITUTION_REFUSED_OFF_PITCH";
    case NOT_ON_BENCH:
      return "SUBSTITUTION_REFUSED_NOT_BENCH";
    case ALREADY_PLAYED:
      return "SUBSTITUTION_REFUSED_PLAYED";
    case ALREADY_PLANNED:
      return "SUBSTITUTION_REFUSED_PLANNED";
  }
  return "";
}

Refusal rulesRefusal(const MatchEngine& engine, bool home, int planned)
{
  using enum MatchState;
  using enum Refusal;
  const MatchState state = engine.getState();
  if (state == FULL_TIME)
  {
    return MATCH_OVER;
  }
  if (engine.getSubstitutionsUsed(home) + planned >= maxSubstitutions(engine))
  {
    return LIMIT;
  }
  if (engine.canSubstitute(home))
  {
    return NONE;
  }
  if (state != HALF_TIME &&
      engine.getSubstitutionWindowsUsed(home) >= maxWindows(engine))
  {
    return WINDOWS;
  }
  return NOT_NOW;
}
int maxSubstitutions(const MatchEngine& engine)
{
  return MatchTuning::Rules::MAX_SUBSTITUTIONS_PER_TEAM +
         (engine.wentToExtraTime()
              ? MatchTuning::Rules::EXTRA_TIME_SUBSTITUTIONS
              : 0);
}

int maxWindows(const MatchEngine& engine)
{
  return MatchTuning::Substitution::MAX_WINDOWS +
         (engine.wentToExtraTime()
              ? MatchTuning::Rules::EXTRA_TIME_SUBSTITUTIONS
              : 0);
}

bool atStoppage(const MatchEngine& engine)
{
  using enum MatchState;
  switch (engine.getState())
  {
    case PLAYING:
    case FULL_TIME:
    case PENALTY_SHOOTOUT:
      return false;
    default:
      return true;
  }
}

Refusal SubstitutionPlan::check(const MatchEngine& engine, bool home,
                                std::span<const Player* const> bench,
                                PlayerID out, PlayerID in) const
{
  using enum Refusal;
  if (const Refusal rules =
          rulesRefusal(engine, home, static_cast<int>(planned.size()));
      rules != NONE)
  {
    return rules;
  }
  if (involves(out) || involves(in))
  {
    return ALREADY_PLANNED;
  }
  if (onPitch(engine, home, out) == nullptr)
  {
    return NOT_ON_PITCH;
  }
  if (benchPlayer(bench, in) == nullptr)
  {
    return NOT_ON_BENCH;
  }
  if (engine.findPlayerStats(in) != nullptr)
  {
    return ALREADY_PLAYED;
  }
  return NONE;
}

Refusal SubstitutionPlan::add(const MatchEngine& engine, bool home,
                              std::span<const Player* const> bench,
                              PlayerID out, PlayerID in)
{
  const Refusal refusal = check(engine, home, bench, out, in);
  if (refusal == Refusal::NONE)
  {
    planned.push_back({.out = out, .in = in});
  }
  return refusal;
}

bool SubstitutionPlan::remove(std::size_t index)
{
  if (index >= planned.size())
  {
    return false;
  }
  planned.erase(planned.begin() + static_cast<std::ptrdiff_t>(index));
  if (planned.empty())
  {
    confirmed = false;
  }
  return true;
}

void SubstitutionPlan::clear()
{
  planned.clear();
  confirmed = false;
}

bool SubstitutionPlan::involves(PlayerID player) const
{
  return player != 0 &&
         std::ranges::any_of(
             planned, [player](const PlannedSubstitution& change)
             { return change.out == player || change.in == player; });
}

PlayerID SubstitutionPlan::replacementFor(PlayerID out) const
{
  for (const PlannedSubstitution& change : planned)
  {
    if (change.out == out)
    {
      return change.in;
    }
  }
  return 0;
}

std::vector<SubstitutionOutcome> SubstitutionPlan::apply(
    MatchEngine& engine, bool home, std::span<const Player* const> bench)
{
  using enum Refusal;
  std::vector<SubstitutionOutcome> outcomes;
  outcomes.reserve(planned.size());
  for (const PlannedSubstitution& change : planned)
  {
    // Re-checked now: a planned player may have been sent off meanwhile.
    Refusal refusal = rulesRefusal(engine, home, 0);
    const Player* incoming = benchPlayer(bench, change.in);
    if (refusal == NONE && (onPitch(engine, home, change.out) == nullptr))
    {
      refusal = NOT_ON_PITCH;
    }
    if (refusal == NONE && (incoming == nullptr))
    {
      refusal = NOT_ON_BENCH;
    }
    if (refusal == NONE && (engine.findPlayerStats(change.in) != nullptr))
    {
      refusal = ALREADY_PLAYED;
    }
    if (refusal == NONE && !engine.substitutePlayer(change.out, incoming))
    {
      refusal = NOT_NOW;
    }
    outcomes.push_back({.change = change, .refusal = refusal});
  }
  clear();
  return outcomes;
}

std::vector<SubstitutionOutcome> SubstitutionPlan::applyIfDue(
    MatchEngine& engine, bool home, std::span<const Player* const> bench)
{
  if (!confirmed || planned.empty() || !atStoppage(engine))
  {
    return {};
  }
  return apply(engine, home, bench);
}

float positionFit(const Player& substitute, PlayerRole position)
{
  return substitute.getSkillset().fitWith(
      position, Formation::roleFit(substitute.getRole(), position));
}

std::vector<Suggestion> suggestSubstitutions(
    const MatchEngine& engine, bool home, std::span<const Player* const> bench,
    const SubstitutionPlan& plan, const StatsConfig& config,
    std::size_t maximum)
{
  std::vector<Suggestion> result;
  const int changesLeft = maxSubstitutions(engine) -
                          engine.getSubstitutionsUsed(home) -
                          static_cast<int>(plan.entries().size());
  if (maximum == 0 || changesLeft <= 0 ||
      rulesRefusal(engine, home, static_cast<int>(plan.entries().size())) !=
          Refusal::NONE)
  {
    return result;
  }
  maximum = std::min(maximum, static_cast<std::size_t>(changesLeft));

  const std::vector<Need> needs = substitutionNeeds(engine, home, plan);

  std::vector<PlayerID> taken;
  for (const Need& need : needs)
  {
    if (result.size() >= maximum)
    {
      break;
    }
    const Player* best =
        bestSubstitute(engine, bench, plan, taken, *need.player, config);
    if (best == nullptr)
    {
      continue;
    }
    taken.push_back(best->getId());
    result.push_back({.out = need.player->player->getId(),
                      .in = best->getId(),
                      .reasons = std::to_integer<std::uint8_t>(need.reasons),
                      .condition = need.player->stamina});
  }
  return result;
}

bool sameSliders(const StrategySliders& left, const StrategySliders& right)
{
  return std::ranges::all_of(
      TACTIC_SLIDERS,
      [&](const SliderInfo& slider)
      {
        return std::abs(left.*slider.value - right.*slider.value) <
               SLIDER_TOLERANCE;
      });
}

int detectTacticPreset(const StrategySliders& sliders)
{
  for (std::size_t index = 0; index < TACTIC_PRESETS.size(); ++index)
  {
    if (sameSliders(sliders, TACTIC_PRESETS[index].sliders))
    {
      return static_cast<int>(index);
    }
  }
  return -1;
}

int detectFormation(std::span<const Vector2F> shape)
{
  if (shape.size() != 10)
  {
    return -1;
  }
  for (std::size_t presetIndex = 0; presetIndex < Formation::PRESETS.size();
       ++presetIndex)
  {
    const Formation::Preset& preset = Formation::PRESETS[presetIndex];
    std::array<bool, 10> taken{};
    const bool matches = std::ranges::all_of(
        shape,
        [&](const Vector2F& position)
        {
          for (std::size_t slot = 0; slot < preset.slots.size(); ++slot)
          {
            const Vector2F& target = preset.slots[slot].position;
            if (!taken[slot] &&
                std::abs(target.x - position.x) <= FORMATION_TOLERANCE &&
                std::abs(target.y - position.y) <= FORMATION_TOLERANCE)
            {
              taken[slot] = true;
              return true;
            }
          }
          return false;
        });
    if (matches)
    {
      return static_cast<int>(presetIndex);
    }
  }
  return -1;
}

std::vector<Vector2F> formationFor(const MatchEngine& engine, bool home,
                                   const Formation::Preset& preset)
{
  std::vector<Vector2F> shape = engine.getFormation(home);
  if (shape.size() != preset.slots.size())
  {
    return shape;
  }

  const std::array<const Player*, 10> occupants = slotOccupants(engine, home);

  // Greedy global matching: the best remaining (slot, spot) pair first, so
  // natural roles win and ties go to the nearest spot.
  std::array<bool, 10> slotDone{};
  std::array<bool, 10> spotDone{};
  std::vector<Vector2F> result(shape.size());
  for ([[maybe_unused]] const Vector2F& position : shape)
  {
    const auto [bestSlot, bestSpot] =
        bestPairing(shape, preset, occupants, slotDone, spotDone);
    slotDone[bestSlot] = true;
    spotDone[bestSpot] = true;
    result[bestSlot] = preset.slots[bestSpot].position;
  }
  return result;
}

float reshapeCost(std::span<const Vector2F> from, std::span<const Vector2F> to)
{
  if (from.size() != to.size() || from.empty())
  {
    return 0.0F;
  }
  float moved = 0.0F;
  for (std::size_t slot = 0; slot < from.size(); ++slot)
  {
    const Vector2F clamped{
        .x = std::clamp(to[slot].x, MatchTuning::Pitch::PLAYER_MIN_X_SHARE,
                        MatchTuning::Pitch::PLAYER_MAX_X_SHARE),
        .y = std::clamp(to[slot].y, MatchTuning::Pitch::PLAYER_MIN_Y_SHARE,
                        MatchTuning::Pitch::PLAYER_MAX_Y_SHARE)};
    moved += metresBetween(clamped, from[slot]);
  }
  using T = MatchTuning::Touchline;
  return std::min(T::MAX_RESHAPE_FAMILIARITY_COST,
                  moved / static_cast<float>(from.size()) *
                      T::RESHAPE_FAMILIARITY_PER_METRE);
}

}  // namespace MatchChanges
