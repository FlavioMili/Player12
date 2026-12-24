// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "global/types.h"

class DatabaseConnection;
class GameData;
class Player;
struct RoleProfile;
struct StaffEffects;

/**
 * @file player_habits.h
 * @brief What a player can be taught beyond his attributes: new positions
 * and playing habits, and the individual training that teaches them.
 *
 * Habits are visible ways of playing ("shoots from distance"), shown as
 * "Traits" in the game. PlayerTraits (player.h) is something else: the hidden
 * personality.
 */

/**
 * @brief Playing habits (values are persisted, also as bit numbers).
 * Habits come in opposite pairs, 2n and 2n + 1: nobody has both.
 */
enum class PlayerHabit : std::uint8_t
{
  ShootsFromDistance = 0,
  AvoidsLongShots,
  GetsForward,
  StaysBack,
  RunsWithBall,
  RarelyDribbles,
  TriesKillerBalls,
  PlaysSafePasses,
  DivesIntoTackles,
  StaysOnFeet,
  CutsInside,
  HugsTheLine,
  COUNT
};

inline constexpr std::size_t PLAYER_HABIT_COUNT =
    static_cast<std::size_t>(std::to_underlying(PlayerHabit::COUNT));

/** @brief A small set of habits, one bit each. */
class HabitSet
{
 public:
  constexpr HabitSet() = default;
  /** From a persisted mask; unknown bits and contradictions are dropped. */
  static constexpr HabitSet fromMask(std::uint32_t mask)
  {
    HabitSet set;
    for (std::size_t index = 0; index < PLAYER_HABIT_COUNT; ++index)
      if ((mask >> index & 1U) != 0U) set.add(static_cast<PlayerHabit>(index));
    return set;
  }

  static constexpr PlayerHabit opposite(PlayerHabit habit)
  {
    const auto index = static_cast<unsigned>(std::to_underlying(habit));
    return static_cast<PlayerHabit>(index ^ 1U);
  }

  constexpr bool has(PlayerHabit habit) const
  {
    return (bits & bitOf(habit)) != 0U;
  }
  /** Adds a habit unless he has its opposite. Returns whether he has it. */
  constexpr bool add(PlayerHabit habit)
  {
    if (habit >= PlayerHabit::COUNT || has(opposite(habit))) return false;
    bits = static_cast<std::uint16_t>(bits | bitOf(habit));
    return true;
  }
  constexpr void remove(PlayerHabit habit)
  {
    bits = static_cast<std::uint16_t>(bits & ~bitOf(habit));
  }
  constexpr bool empty() const { return bits == 0U; }
  constexpr int count() const { return std::popcount(bits); }
  constexpr std::uint16_t mask() const { return bits; }
  constexpr bool operator==(const HabitSet&) const = default;

 private:
  static constexpr std::uint16_t bitOf(PlayerHabit habit)
  {
    return static_cast<std::uint16_t>(1U << std::to_underlying(habit));
  }

  std::uint16_t bits = 0;
};

/** @brief What individual skill training works on (values are persisted). */
enum class SkillTrainingKind : std::uint8_t
{
  None = 0,
  LearnPosition,
  LearnHabit,
  UnlearnHabit,
  COUNT
};

/** @brief One player's skill training in progress. */
struct SkillTraining
{
  SkillTrainingKind kind = SkillTrainingKind::None;
  /** PlayerRole or PlayerHabit, by kind. */
  std::uint8_t target = 0;
  float progress = 0.0f; /*!< 0-1; positions also keep their familiarity. */

  bool active() const { return kind != SkillTrainingKind::None; }
};

/** @brief Learnt positions, habits and their training of one player. */
struct PlayerSkillset
{
  static constexpr std::size_t ROLE_COUNT =
      static_cast<std::size_t>(std::to_underlying(PlayerRole::UNKNOWN));
  static constexpr float FULL_FAMILIARITY = 100.0f;

  HabitSet habits;
  /** Ease of learning positions, 1-100 (50 = average). */
  std::uint8_t versatility = 50;
  /** False until the habits were drawn (new players, saves from before
   * habits existed). */
  bool drawn = false;
  /** Taught familiarity (0-100) by PlayerRole, on top of what his natural
   * position gives him. */
  std::array<float, ROLE_COUNT> familiarity{};
  SkillTraining training;
  /** Day ordinal until which he refuses more skill training (0 = none). */
  std::int32_t cooldown_until = 0;

  float familiarityWith(PlayerRole role) const
  {
    const auto index = static_cast<std::size_t>(std::to_underlying(role));
    return index < familiarity.size() ? familiarity[index] : 0.0f;
  }
  /** True once a position was fully taught. */
  bool knows(PlayerRole role) const
  {
    return familiarityWith(role) >= FULL_FAMILIARITY;
  }
  /**
   * How well he fills a slot asking for @p role, given the fit (0-1) his
   * natural position gives him: training closes the gap to 1.
   */
  float fitWith(PlayerRole role, float natural_fit) const
  {
    return natural_fit +
           (1.0f - natural_fit) * familiarityWith(role) / FULL_FAMILIARITY;
  }
};

/** @brief Why skill training cannot start. */
enum class SkillTrainingError : std::uint8_t
{
  None = 0,
  UnknownPlayer,
  NotYourPlayer,
  InvalidTarget,
  AlreadyTraining,   /*!< One thing at a time: stop the current one first. */
  AlreadyKnows,      /*!< The position or habit is his already. */
  DoesNotHave,       /*!< Nothing to unlearn. */
  OppositeHabit,     /*!< He must unlearn the opposite habit first. */
  TooManyHabits,     /*!< HabitModel::MAX_HABITS reached. */
  WrongPosition,     /*!< Only wide players cut inside or hug the line. */
  GoalkeeperBarrier, /*!< Keepers and outfield players do not swap. */
  CoolingDown,       /*!< He refused or failed recently. */
  Refused            /*!< He does not want to; ask again later. */
};

/** @brief What to expect of a skill training before starting it. */
struct SkillTrainingForecast
{
  SkillTrainingError error = SkillTrainingError::None;
  int weeks = 0;        /*!< Weeks of training left while fit. */
  float success = 1.0f; /*!< Chance that it sticks (positions always do). */
  float refusal = 0.0f; /*!< Chance that he refuses. */
};

/** @brief A finished skill training. */
struct SkillTrainingEvent
{
  PlayerID player_id = 0;
  SkillTrainingKind kind = SkillTrainingKind::None;
  std::uint8_t target = 0;
  bool success = false;
};

/**
 * @namespace HabitModel
 * @brief Pure rules of habits and skill training. [P] marks estimates.
 */
namespace HabitModel
{
/** Habits a player can have at once. */
inline constexpr int MAX_HABITS = 4;
/** Days before a player who refused or failed can be asked again. [P] */
inline constexpr std::int32_t COOLDOWN_DAYS = 60;
/** Weeks for an average player with average coaches. [P] */
inline constexpr float NEAR_POSITION_WEEKS = 26.0f;
inline constexpr float FAR_POSITION_WEEKS = 48.0f;
inline constexpr float LEARN_HABIT_WEEKS = 16.0f;
inline constexpr float UNLEARN_HABIT_WEEKS = 20.0f;
/** Knowledge (0-100) at which scouts report some and all habits. */
inline constexpr int SOME_HABITS_KNOWLEDGE = 35;
inline constexpr int ALL_HABITS_KNOWLEDGE = 65;

/** Draws habits and versatility from the player's own random stream, so
 * nothing else in the world changes. Marks the skillset as drawn. */
void draw(Player& player, std::uint64_t world_seed);

/** Fit (0-1) of a natural position for a slot asking for another. */
float naturalFit(PlayerRole actual, PlayerRole slot);

/** The position he plays like in a slot asking for @p slot: that one once he
 * was fully taught it, otherwise his natural one. */
PlayerRole playedRole(const Player& player, PlayerRole slot);

/** Coaching quality (0-1) that matters for a target. */
float coachingFor(const StaffEffects& effects, SkillTrainingKind kind,
                  std::uint8_t target);

/**
 * Share of the training done in one week: 1 / weeks scaled by age,
 * professionalism, coaching and (for positions) versatility.
 */
float weeklyProgress(const Player& player, SkillTrainingKind kind,
                     std::uint8_t target, float coaching);

/** Chance that a finished habit training sticks (0.35-0.95). */
float successChance(const Player& player, SkillTrainingKind kind,
                    float coaching);

/** True when the habit means something for his position. */
bool suits(PlayerRole role, PlayerHabit habit);

/** Chance that the player refuses to start (0-0.6). */
float refusalChance(const Player& player);

/** Why @p player cannot train this now, before asking him. */
SkillTrainingError check(const Player& player, SkillTrainingKind kind,
                         std::uint8_t target, std::int32_t ordinal);

/** The habits scouts with @p knowledge (0-100) of a player report. */
HabitSet reportedHabits(HabitSet habits, int knowledge);

/** Language keys (e.g. "HABIT_GETS_FORWARD", "SKILL_ERROR_REFUSED"). */
const char* nameKey(PlayerHabit habit);
const char* descriptionKey(PlayerHabit habit);
const char* errorKey(SkillTrainingError error);
const char* kindKey(SkillTrainingKind kind);
/** Localised name of what is trained: a position or a habit. */
const char* targetName(SkillTrainingKind kind, std::uint8_t target);
/** The same as an inbox argument that follows the language ("@KEY"). */
std::string targetArg(SkillTrainingKind kind, std::uint8_t target);
/** Localised names separated by commas; empty without habits. */
std::string listNames(HabitSet habits);
}  // namespace HabitModel

/**
 * @namespace HabitEffects
 * @brief How the match engine reads habits: small, bounded nudges on the
 * scales the tactical roles use. No habit changes nothing at all. [P]
 */
namespace HabitEffects
{
/** From here out a shot counts as a long one (metres to the goal line). */
inline constexpr float LONG_SHOT_METRES = 18.0f;
inline constexpr float SHOT_BIAS = 0.2f;
inline constexpr float ADVANCE_METRES = 3.0f;
inline constexpr float RUN_BIAS = 0.5f;
inline constexpr float OVERLAP_BIAS = 0.4f;
inline constexpr float PASS_DARING = 0.15f;
inline constexpr float CUT_INSIDE = 0.5f;
inline constexpr float WIDTH_METRES = 3.0f;
/** Utility added to (taken off) carrying the ball. */
inline constexpr float CARRY_BIAS = 0.3f;
/** Added to a defender's rate of engaging the carrier (base 1). */
inline constexpr float DIVE_ENGAGE = 0.3f;
inline constexpr float STAY_ENGAGE = -0.25f;
/** Taken off (added to) the bar a cue must clear to go into a contest. */
inline constexpr float GO_IN = 0.08f;

/** @brief Where the player is, for the habits that depend on it. */
struct Situation
{
  float metres_to_goal = 0.0f;
  bool natural_wide_forward = false;
};

/** Adds his habits to the profile of his tactical role. */
void apply(RoleProfile& profile, HabitSet habits, const Situation& situation);

constexpr float pick(HabitSet habits, PlayerHabit more, float with_more,
                     float with_less)
{
  if (habits.has(more)) return with_more;
  return habits.has(HabitSet::opposite(more)) ? with_less : 0.0f;
}
/** Utility bias of carrying the ball. */
constexpr float carryBias(HabitSet habits)
{
  return pick(habits, PlayerHabit::RunsWithBall, CARRY_BIAS, -CARRY_BIAS);
}
/** Added to the engage-rate multiplier (challenges and slides). */
constexpr float engage(HabitSet habits)
{
  return pick(habits, PlayerHabit::DivesIntoTackles, DIVE_ENGAGE, STAY_ENGAGE);
}
/** Added to the bar for going into a contest for the ball. */
constexpr float goInBar(HabitSet habits)
{
  return pick(habits, PlayerHabit::DivesIntoTackles, -GO_IN, GO_IN);
}
}  // namespace HabitEffects

/**
 * @namespace SkillTrainingSystem
 * @brief Skill training on the live world, and its persistence.
 */
namespace SkillTrainingSystem
{
/** What starting this training would mean (does not ask the player). */
SkillTrainingForecast forecast(const GameData& gamedata, const Player& player,
                               SkillTrainingKind kind, std::uint8_t target,
                               std::int32_t ordinal);

/**
 * Asks the player and starts the training. His answer depends only on the
 * world seed, the player and the day, so asking twice changes nothing; a
 * refusal starts the cooldown.
 */
SkillTrainingError start(const GameData& gamedata, Player& player,
                         SkillTrainingKind kind, std::uint8_t target,
                         std::int32_t ordinal);

/** Stops the training; familiarity gained with a position is kept. */
void stop(Player& player);

/**
 * One week of training for every fit player with a programme. Clubs other
 * than @p managed_team_id now and then start one of their own. Returns what
 * finished, ordered by player id.
 */
std::vector<SkillTrainingEvent> onWeek(GameData& gamedata, std::int32_t ordinal,
                                       TeamID managed_team_id);

/** Restores stored skillsets and draws the missing ones. */
void load(const std::shared_ptr<DatabaseConnection>& db_conn,
          GameData& gamedata);

/** Writes changed skillsets and drops those of removed players. */
void save(const std::shared_ptr<DatabaseConnection>& db_conn,
          const GameData& gamedata);
}  // namespace SkillTrainingSystem
