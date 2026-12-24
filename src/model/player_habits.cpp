// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "model/player_habits.h"

#include <sqlite3.h>

#include <charconv>
#include <cmath>
#include <optional>
#include <string_view>
#include <unordered_map>

#include "database/database_connection.h"
#include "database/gamedata.h"
#include "database/sqlite_rows.h"
#include "global/language_manager.h"
#include "model/player.h"
#include "model/role_utils.h"
#include "model/staff.h"
#include "model/tactics.h"
#include "model/world_rng.h"

namespace
{
/** Tags of the draws inside RngDomain::Habits. */
constexpr std::uint64_t GENERATION_TAG = 0x4841'4249ULL;
constexpr std::uint64_t REFUSAL_TAG = 0x5245'4655ULL;
constexpr std::uint64_t OUTCOME_TAG = 0x4F55'5443ULL;
constexpr std::uint64_t CLUB_PLAN_TAG = 0x434C'5542ULL;

/** Chance of a habit pair per player at an average leaning. [P] */
constexpr double PAIR_CHANCE = 0.1;
/** Habits drawn for a new player at most (he can learn more). */
constexpr int MAX_DRAWN_HABITS = 3;

/** Weekly chance that a club starts teaching one of its players something
 * (about one player in eight a season), and the share of positions. [P] */
constexpr double CLUB_PLAN_CHANCE = 0.0025;
constexpr double CLUB_POSITION_SHARE = 0.4;
/** Clubs do not teach new things to players older than this. */
constexpr int CLUB_PLAN_MAX_AGE = 29;

constexpr float AVERAGE = 50.0f;
/** Natural fit from which a position counts as next to his own. */
constexpr float NEARBY_FIT = 0.7f;

/** Stable key of a (tag, day) pair. */
std::uint64_t dayKey(std::uint64_t tag, std::int32_t ordinal)
{
  return mixHash(tag, static_cast<std::uint64_t>(ordinal));
}

float statOf(const Player& player, const char* name)
{
  const auto& stats = player.getStats();
  const auto found = stats.find(name);
  return found == stats.end() ? AVERAGE : found->second;
}

bool isWide(PlayerRole role)
{
  using enum PlayerRole;
  return role == LM || role == RM || role == LW || role == RW;
}

bool isForward(PlayerRole role)
{
  using enum PlayerRole;
  return role == ST || role == LW || role == RW || role == CAM;
}

bool isDefender(PlayerRole role)
{
  using enum PlayerRole;
  return role == CB || role == LB || role == RB;
}

/** How a pair suits a player: its overall weight and the share of the
 * first habit of the pair. */
struct Leaning
{
  float weight = 1.0f;
  float first_share = 0.5f;
};

/** Share of the first habit when attribute @p a exceeds @p b. */
float shareFrom(float a, float b)
{
  constexpr float POINTS_PER_SHARE = 60.0f;
  return std::clamp(0.5f + (a - b) / POINTS_PER_SHARE, 0.1f, 0.9f);
}

Leaning leaningOf(const Player& player, PlayerHabit first)
{
  using enum PlayerHabit;
  using enum PlayerRole;
  const PlayerRole role = player.getRole();
  const float shooting = statOf(player, "Shooting");
  const float passing = statOf(player, "Passing");
  const float dribbling = statOf(player, "Dribbling");
  const float vision = statOf(player, "Vision");
  const float defending = statOf(player, "Defending");
  switch (first)
  {
    case ShootsFromDistance:
      return {isDefender(role) ? 0.5f : 1.2f, shareFrom(shooting, passing)};
    case GetsForward:
      return {role == ST ? 0.4f : 1.2f,
              role == CDM || role == CB ? 0.2f : 0.65f};
    case RunsWithBall:
      return {isForward(role) || isWide(role) ? 1.4f : 0.8f,
              shareFrom(dribbling, passing)};
    case TriesKillerBalls:
      return {isDefender(role) ? 0.7f : 1.2f, shareFrom(vision, AVERAGE)};
    case DivesIntoTackles:
      return {
          isDefender(role) || role == CDM ? 1.5f : 0.5f,
          // A reckless temperament dives in, a good reader stays up.
          shareFrom(static_cast<float>(100 - player.getTraits().temperament),
                    defending)};
    case CutsInside:
      return {isWide(role) ? 2.0f : 0.0f, shareFrom(shooting, passing)};
    default:
      return {0.0f, 0.5f};
  }
}

/** Learning speed by age. [P] */
float ageFactor(int age)
{
  if (age <= 20) return 1.4f;
  if (age <= 23) return 1.2f;
  if (age <= 28) return 1.0f;
  return age <= 31 ? 0.75f : 0.5f;
}

/** 1-100 rating as a factor from 1 - @p span to 1 + @p span. */
float ratingFactor(float rating, float span)
{
  return 1.0f + span * (rating - AVERAGE) / AVERAGE;
}

/** Coaching (0-1) as a factor: 0.7 with nobody, 1.3 with the best. */
float coachingFactor(float coaching)
{
  return 0.7f + 0.6f * std::clamp(coaching, 0.0f, 1.0f);
}

std::string encodeFamiliarity(const PlayerSkillset& skills)
{
  std::string text;
  for (std::size_t index = 0; index < skills.familiarity.size(); ++index)
  {
    if (skills.familiarity[index] <= 0.0f) continue;
    if (!text.empty()) text += ',';
    text += RoleUtils::toString(static_cast<PlayerRole>(index));
    text += ':';
    std::array<char, 32> number{};
    const auto end = std::to_chars(number.data(), number.data() + number.size(),
                                   skills.familiarity[index]);
    text.append(number.data(), end.ptr);
  }
  return text;
}

void decodeFamiliarity(std::string_view text, PlayerSkillset& skills)
{
  while (!text.empty())
  {
    const std::size_t comma = text.find(',');
    const std::string_view entry = text.substr(0, comma);
    if (const std::size_t colon = entry.find(':');
        colon != std::string_view::npos)
    {
      const auto index = static_cast<std::size_t>(
          std::to_underlying(RoleUtils::fromString(entry.substr(0, colon))));
      const std::string_view number = entry.substr(colon + 1);
      float value = 0.0f;
      const auto parsed =
          std::from_chars(number.data(), number.data() + number.size(), value);
      if (index < skills.familiarity.size() && parsed.ec == std::errc{} &&
          std::isfinite(value))
        skills.familiarity[index] =
            std::clamp(value, 0.0f, PlayerSkillset::FULL_FAMILIARITY);
    }
    if (comma == std::string_view::npos) break;
    text.remove_prefix(comma + 1);
  }
}

bool validTarget(SkillTrainingKind kind, std::uint8_t target)
{
  using enum SkillTrainingKind;
  switch (kind)
  {
    case LearnPosition:
      return target < PlayerSkillset::ROLE_COUNT;
    case LearnHabit:
    case UnlearnHabit:
      return target < PLAYER_HABIT_COUNT;
    case None:
    case COUNT:
      break;
  }
  return false;
}

/** The PlayerHabits columns of a player, comparable with the stored row. */
struct StoredSkills
{
  int habits = 0;
  int versatility = 0;
  std::string familiarity;
  int kind = 0;
  int target = 0;
  double progress = 0.0;
  int cooldown_until = 0;

  bool operator==(const StoredSkills&) const = default;
};

StoredSkills encode(const PlayerSkillset& skills)
{
  return {.habits = skills.habits.mask(),
          .versatility = skills.versatility,
          .familiarity = encodeFamiliarity(skills),
          .kind = std::to_underlying(skills.training.kind),
          .target = skills.training.target,
          .progress = static_cast<double>(skills.training.progress),
          .cooldown_until = skills.cooldown_until};
}

std::uint64_t fingerprint(const PlayerSkillset& skills)
{
  RowFingerprint print;
  print.add(skills.habits.mask())
      .add(skills.versatility)
      .add(std::to_underlying(skills.training.kind))
      .add(skills.training.target)
      .add(skills.training.progress)
      .add(skills.cooldown_until);
  for (const float familiarity : skills.familiarity) print.add(familiarity);
  return print.value();
}

PlayerSkillset decode(const StoredSkills& row)
{
  PlayerSkillset skills;
  skills.drawn = true;
  skills.habits = HabitSet::fromMask(static_cast<std::uint32_t>(row.habits));
  skills.versatility =
      static_cast<std::uint8_t>(std::clamp(row.versatility, 1, 100));
  decodeFamiliarity(row.familiarity, skills);
  skills.cooldown_until = row.cooldown_until;
  if (row.kind > 0 && row.kind < std::to_underlying(SkillTrainingKind::COUNT) &&
      row.target >= 0 && row.target <= 0xFF)
  {
    const auto kind = static_cast<SkillTrainingKind>(row.kind);
    const auto target = static_cast<std::uint8_t>(row.target);
    if (validTarget(kind, target))
      skills.training = {
          .kind = kind,
          .target = target,
          .progress = std::clamp(static_cast<float>(row.progress), 0.0f, 1.0f)};
  }
  return skills;
}

std::unordered_map<PlayerID, StoredSkills> readRows(
    const DatabaseConnection& db)
{
  using namespace SqliteRows;
  std::unordered_map<PlayerID, StoredSkills> rows;
  forEach(db,
          "SELECT player_id, habits, versatility, positions, training_kind, "
          "training_target, training_progress, cooldown_until FROM "
          "PlayerHabits;",
          [&rows](sqlite3_stmt* stmt)
          {
            rows.try_emplace(
                column<PlayerID>(stmt, 0),
                StoredSkills{.habits = column<int>(stmt, 1),
                             .versatility = column<int>(stmt, 2),
                             .familiarity = columnText(stmt, 3),
                             .kind = column<int>(stmt, 4),
                             .target = column<int>(stmt, 5),
                             .progress = sqlite3_column_double(stmt, 6),
                             .cooldown_until = column<int>(stmt, 7)});
          });
  return rows;
}
}  // namespace

// ---------------------------------------------------------------------------
// Rules
// ---------------------------------------------------------------------------

namespace HabitModel
{
void draw(Player& player, std::uint64_t world_seed)
{
  PlayerSkillset& skills = player.mutableSkillset();
  WorldRng rng = WorldRng::stream(world_seed, RngDomain::Habits, GENERATION_TAG,
                                  player.getId());
  skills.versatility = static_cast<std::uint8_t>(
      std::lround(std::clamp(rng.normal(AVERAGE, 18.0f), 1.0f, 100.0f)));
  skills.habits = {};
  skills.drawn = true;
  if (player.getRole() == PlayerRole::GK) return;
  // Young players are still forming: habits settle with the years.
  double maturity = 1.0;
  if (player.getAge() <= 19)
    maturity = 0.5;
  else if (player.getAge() <= 23)
    maturity = 0.8;
  for (std::size_t index = 0; index < PLAYER_HABIT_COUNT; index += 2)
  {
    const auto first = static_cast<PlayerHabit>(index);
    const Leaning leaning = leaningOf(player, first);
    // Both numbers are always drawn, so the pairs stay independent.
    const double has = rng.uniform01();
    const double which = rng.uniform01();
    if (has >= PAIR_CHANCE * maturity * static_cast<double>(leaning.weight) ||
        skills.habits.count() >= MAX_DRAWN_HABITS)
      continue;
    skills.habits.add(which < static_cast<double>(leaning.first_share)
                          ? first
                          : HabitSet::opposite(first));
  }
}

float naturalFit(PlayerRole actual, PlayerRole slot)
{
  if (actual == slot) return 1.0f;
  if (actual == PlayerRole::GK || slot == PlayerRole::GK) return 0.0f;
  constexpr float NEAR_METRES_SHARE = 0.36f;
  const Vector2F from = RoleUtils::getBaseCoordinate(actual);
  const Vector2F to = RoleUtils::getBaseCoordinate(slot);
  // Changing flank is as hard as moving into the middle.
  const float across = std::min(std::abs(from.y - to.y), 0.35f);
  return std::hypot(from.x - to.x, across) <= NEAR_METRES_SHARE ? 0.75f : 0.55f;
}

PlayerRole playedRole(const Player& player, PlayerRole slot)
{
  return player.getSkillset().knows(slot) ? slot : player.getRole();
}

float coachingFor(const StaffEffects& effects, SkillTrainingKind kind,
                  std::uint8_t target)
{
  if (kind == SkillTrainingKind::LearnPosition)
  {
    const auto role = static_cast<PlayerRole>(target);
    float line = effects.coaching_tactical;
    if (isDefender(role))
      line = effects.coaching_defending;
    else if (isForward(role))
      line = effects.coaching_attacking;
    return 0.5f * (line + effects.coaching_tactical);
  }
  using enum PlayerHabit;
  switch (static_cast<PlayerHabit>(target))
  {
    case DivesIntoTackles:
    case StaysOnFeet:
    case StaysBack:
      return effects.coaching_defending;
    case TriesKillerBalls:
    case PlaysSafePasses:
      return effects.coaching_tactical;
    default:
      return effects.coaching_attacking;
  }
}

float weeklyProgress(const Player& player, SkillTrainingKind kind,
                     std::uint8_t target, float coaching)
{
  float weeks = LEARN_HABIT_WEEKS;
  float versatility = 1.0f;
  if (kind == SkillTrainingKind::LearnPosition)
  {
    const bool nearby =
        naturalFit(player.getRole(), static_cast<PlayerRole>(target)) >=
        NEARBY_FIT;
    weeks = nearby ? NEAR_POSITION_WEEKS : FAR_POSITION_WEEKS;
    versatility = ratingFactor(
        static_cast<float>(player.getSkillset().versatility), 0.4f);
  }
  else if (kind == SkillTrainingKind::UnlearnHabit)
  {
    weeks = UNLEARN_HABIT_WEEKS;
  }
  return ageFactor(player.getAge()) *
         ratingFactor(static_cast<float>(player.getTraits().professionalism),
                      0.3f) *
         coachingFactor(coaching) * versatility / weeks;
}

float successChance(const Player& player, SkillTrainingKind kind,
                    float coaching)
{
  if (kind == SkillTrainingKind::LearnPosition) return 1.0f;
  const float professionalism =
      static_cast<float>(player.getTraits().professionalism) / 100.0f;
  const float youth = player.getAge() <= 23 ? 0.1f : 0.0f;
  const float veteran = player.getAge() >= 31 ? 0.1f : 0.0f;
  return std::clamp(0.45f + 0.3f * professionalism +
                        0.2f * std::clamp(coaching, 0.0f, 1.0f) + youth -
                        veteran,
                    0.35f, 0.95f);
}

float refusalChance(const Player& player)
{
  const auto professionalism =
      static_cast<float>(player.getTraits().professionalism);
  float chance =
      0.02f + 0.25f * std::max(0.0f, AVERAGE - professionalism) / AVERAGE;
  if (player.getAge() >= 30) chance += 0.15f;
  if (constexpr float UNHAPPY_MORALE = 40.0f;
      player.getDynamics().morale < UNHAPPY_MORALE)
    chance += 0.2f;
  return std::min(chance, 0.6f);
}

bool suits(PlayerRole role, PlayerHabit habit)
{
  if (role == PlayerRole::GK) return false;
  return (habit != PlayerHabit::CutsInside &&
          habit != PlayerHabit::HugsTheLine) ||
         isWide(role);
}

namespace
{
/** Why the player cannot learn the position, or None. */
SkillTrainingError checkPosition(const Player& player, PlayerRole role)
{
  using enum SkillTrainingError;
  if (role == player.getRole() || player.getSkillset().knows(role))
    return AlreadyKnows;
  if (role == PlayerRole::GK || player.getRole() == PlayerRole::GK)
    return GoalkeeperBarrier;
  return None;
}

/** Why the player cannot learn or unlearn the habit, or None. */
SkillTrainingError checkHabit(const Player& player, SkillTrainingKind kind,
                              PlayerHabit habit)
{
  using enum SkillTrainingError;
  const PlayerSkillset& skills = player.getSkillset();
  if (kind == SkillTrainingKind::UnlearnHabit)
    return skills.habits.has(habit) ? None : DoesNotHave;
  if (player.getRole() == PlayerRole::GK) return GoalkeeperBarrier;
  if (!suits(player.getRole(), habit)) return WrongPosition;
  if (skills.habits.has(habit)) return AlreadyKnows;
  if (skills.habits.has(HabitSet::opposite(habit))) return OppositeHabit;
  if (skills.habits.count() >= MAX_HABITS) return TooManyHabits;
  return None;
}
}  // namespace

SkillTrainingError check(const Player& player, SkillTrainingKind kind,
                         std::uint8_t target, std::int32_t ordinal)
{
  using enum SkillTrainingError;
  const PlayerSkillset& skills = player.getSkillset();
  if (!validTarget(kind, target)) return InvalidTarget;
  if (skills.training.active()) return AlreadyTraining;
  const SkillTrainingError refusal =
      kind == SkillTrainingKind::LearnPosition
          ? checkPosition(player, static_cast<PlayerRole>(target))
          : checkHabit(player, kind, static_cast<PlayerHabit>(target));
  if (refusal != None) return refusal;
  return ordinal < skills.cooldown_until ? CoolingDown : None;
}

HabitSet reportedHabits(HabitSet habits, int knowledge)
{
  if (knowledge >= ALL_HABITS_KNOWLEDGE) return habits;
  HabitSet reported;
  if (knowledge < SOME_HABITS_KNOWLEDGE) return reported;
  // The most telling one first; the rest needs a closer look.
  for (std::size_t index = 0; index < PLAYER_HABIT_COUNT; ++index)
  {
    const auto habit = static_cast<PlayerHabit>(index);
    if (!habits.has(habit)) continue;
    reported.add(habit);
    break;
  }
  return reported;
}

const char* nameKey(PlayerHabit habit)
{
  static constexpr std::array<const char*, PLAYER_HABIT_COUNT> KEYS = {
      "HABIT_SHOOTS_FROM_DISTANCE", "HABIT_AVOIDS_LONG_SHOTS",
      "HABIT_GETS_FORWARD",         "HABIT_STAYS_BACK",
      "HABIT_RUNS_WITH_BALL",       "HABIT_RARELY_DRIBBLES",
      "HABIT_TRIES_KILLER_BALLS",   "HABIT_PLAYS_SAFE_PASSES",
      "HABIT_DIVES_INTO_TACKLES",   "HABIT_STAYS_ON_FEET",
      "HABIT_CUTS_INSIDE",          "HABIT_HUGS_THE_LINE"};
  const auto index = static_cast<std::size_t>(std::to_underlying(habit));
  return index < KEYS.size() ? KEYS[index] : "HABIT_NONE";
}

const char* descriptionKey(PlayerHabit habit)
{
  static constexpr std::array<const char*, PLAYER_HABIT_COUNT> KEYS = {
      "HABIT_SHOOTS_FROM_DISTANCE_HELP", "HABIT_AVOIDS_LONG_SHOTS_HELP",
      "HABIT_GETS_FORWARD_HELP",         "HABIT_STAYS_BACK_HELP",
      "HABIT_RUNS_WITH_BALL_HELP",       "HABIT_RARELY_DRIBBLES_HELP",
      "HABIT_TRIES_KILLER_BALLS_HELP",   "HABIT_PLAYS_SAFE_PASSES_HELP",
      "HABIT_DIVES_INTO_TACKLES_HELP",   "HABIT_STAYS_ON_FEET_HELP",
      "HABIT_CUTS_INSIDE_HELP",          "HABIT_HUGS_THE_LINE_HELP"};
  const auto index = static_cast<std::size_t>(std::to_underlying(habit));
  return index < KEYS.size() ? KEYS[index] : "HABIT_NONE";
}

const char* errorKey(SkillTrainingError error)
{
  using enum SkillTrainingError;
  switch (error)
  {
    case None:
      return "SKILL_ERROR_NONE";
    case UnknownPlayer:
      return "SKILL_ERROR_UNKNOWN_PLAYER";
    case NotYourPlayer:
      return "SKILL_ERROR_NOT_YOUR_PLAYER";
    case InvalidTarget:
      return "SKILL_ERROR_INVALID_TARGET";
    case AlreadyTraining:
      return "SKILL_ERROR_ALREADY_TRAINING";
    case AlreadyKnows:
      return "SKILL_ERROR_ALREADY_KNOWS";
    case DoesNotHave:
      return "SKILL_ERROR_DOES_NOT_HAVE";
    case OppositeHabit:
      return "SKILL_ERROR_OPPOSITE_HABIT";
    case TooManyHabits:
      return "SKILL_ERROR_TOO_MANY_HABITS";
    case WrongPosition:
      return "SKILL_ERROR_WRONG_POSITION";
    case GoalkeeperBarrier:
      return "SKILL_ERROR_GOALKEEPER";
    case CoolingDown:
      return "SKILL_ERROR_COOLING_DOWN";
    case Refused:
      return "SKILL_ERROR_REFUSED";
  }
  return "SKILL_ERROR_INVALID_TARGET";
}

const char* kindKey(SkillTrainingKind kind)
{
  using enum SkillTrainingKind;
  switch (kind)
  {
    case LearnPosition:
      return "SKILL_KIND_POSITION";
    case LearnHabit:
      return "SKILL_KIND_LEARN";
    case UnlearnHabit:
      return "SKILL_KIND_UNLEARN";
    case None:
    case COUNT:
      break;
  }
  return "SKILL_KIND_NONE";
}

const char* targetName(SkillTrainingKind kind, std::uint8_t target)
{
  return kind == SkillTrainingKind::LearnPosition
             ? RoleUtils::longName(static_cast<PlayerRole>(target))
             : LOC(nameKey(static_cast<PlayerHabit>(target)));
}

std::string targetArg(SkillTrainingKind kind, std::uint8_t target)
{
  return kind == SkillTrainingKind::LearnPosition
             ? RoleUtils::shortNameArg(static_cast<PlayerRole>(target))
             : std::string("@") + nameKey(static_cast<PlayerHabit>(target));
}

std::string listNames(HabitSet habits)
{
  std::string text;
  for (std::size_t index = 0; index < PLAYER_HABIT_COUNT; ++index)
  {
    const auto habit = static_cast<PlayerHabit>(index);
    if (!habits.has(habit)) continue;
    if (!text.empty()) text += ", ";
    text += LOC(nameKey(habit));
  }
  return text;
}
}  // namespace HabitModel

void HabitEffects::apply(RoleProfile& profile, HabitSet habits,
                         const Situation& situation)
{
  using enum PlayerHabit;
  if (habits.empty()) return;
  if (situation.metres_to_goal >= LONG_SHOT_METRES)
    profile.shotBias += pick(habits, ShootsFromDistance, SHOT_BIAS, -SHOT_BIAS);
  profile.possessionAdvanceMetres +=
      pick(habits, GetsForward, ADVANCE_METRES, -ADVANCE_METRES);
  profile.runBias += pick(habits, GetsForward, RUN_BIAS, -RUN_BIAS);
  constexpr float LEAST_OVERLAP = -0.9f;
  // -1 is an order never to overlap: a habit does not overrule it.
  if (profile.overlapBias > -1.0f)
    profile.overlapBias = std::max(
        LEAST_OVERLAP, profile.overlapBias + pick(habits, GetsForward,
                                                  OVERLAP_BIAS, -OVERLAP_BIAS));
  profile.passDaring +=
      pick(habits, TriesKillerBalls, PASS_DARING, -PASS_DARING);
  if (situation.natural_wide_forward)
  {
    // Nor the roles that always or never cut inside.
    if (std::abs(profile.cutInside) < 1.0f)
      profile.cutInside += pick(habits, CutsInside, CUT_INSIDE, -CUT_INSIDE);
    profile.possessionWidthMetres +=
        pick(habits, CutsInside, -WIDTH_METRES, WIDTH_METRES);
  }
}

// ---------------------------------------------------------------------------
// Live world
// ---------------------------------------------------------------------------

namespace SkillTrainingSystem
{
namespace
{
float coachingOf(const GameData& gamedata, const Player& player,
                 SkillTrainingKind kind, std::uint8_t target)
{
  return HabitModel::coachingFor(
      gamedata.getStaff().effects(player.getTeamId()), kind, target);
}

/** What a club without a manager's say teaches: now and then a position next
 * to his own, or a habit. */
void planForClub(const GameData& gamedata, Player& player, std::int32_t ordinal)
{
  if (player.getAge() > CLUB_PLAN_MAX_AGE || player.getRole() == PlayerRole::GK)
    return;
  WorldRng rng =
      WorldRng::stream(gamedata.getWorldSeed(), RngDomain::Habits,
                       dayKey(CLUB_PLAN_TAG, ordinal), player.getId());
  if (rng.uniform01() >= CLUB_PLAN_CHANCE) return;
  const bool position = rng.uniform01() < CLUB_POSITION_SHARE;
  const std::size_t count =
      position ? PlayerSkillset::ROLE_COUNT : PLAYER_HABIT_COUNT;
  const auto target = static_cast<std::uint8_t>(std::min(
      count - 1,
      static_cast<std::size_t>(rng.uniform01() * static_cast<double>(count))));
  if (position &&
      HabitModel::naturalFit(player.getRole(),
                             static_cast<PlayerRole>(target)) < NEARBY_FIT)
    return;
  start(gamedata, player,
        position ? SkillTrainingKind::LearnPosition
                 : SkillTrainingKind::LearnHabit,
        target, ordinal);
}
}  // namespace

SkillTrainingForecast forecast(const GameData& gamedata, const Player& player,
                               SkillTrainingKind kind, std::uint8_t target,
                               std::int32_t ordinal)
{
  SkillTrainingForecast result;
  if (!validTarget(kind, target))
  {
    result.error = SkillTrainingError::InvalidTarget;
    return result;
  }
  const PlayerSkillset& skills = player.getSkillset();
  const bool running =
      skills.training.kind == kind && skills.training.target == target;
  if (!running) result.error = HabitModel::check(player, kind, target, ordinal);
  const float coaching = coachingOf(gamedata, player, kind, target);
  float done = running ? skills.training.progress : 0.0f;
  if (kind == SkillTrainingKind::LearnPosition)
    done = skills.familiarityWith(static_cast<PlayerRole>(target)) /
           PlayerSkillset::FULL_FAMILIARITY;
  const float weekly =
      HabitModel::weeklyProgress(player, kind, target, coaching);
  result.weeks =
      std::max(1, static_cast<int>(std::ceil((1.0f - done) / weekly)));
  result.success = HabitModel::successChance(player, kind, coaching);
  result.refusal = HabitModel::refusalChance(player);
  return result;
}

SkillTrainingError start(const GameData& gamedata, Player& player,
                         SkillTrainingKind kind, std::uint8_t target,
                         std::int32_t ordinal)
{
  if (const SkillTrainingError error =
          HabitModel::check(player, kind, target, ordinal);
      error != SkillTrainingError::None)
    return error;
  PlayerSkillset& skills = player.mutableSkillset();
  if (WorldRng::hashUniform(gamedata.getWorldSeed(), RngDomain::Habits,
                            dayKey(REFUSAL_TAG, ordinal), player.getId()) <
      static_cast<double>(HabitModel::refusalChance(player)))
  {
    skills.cooldown_until = ordinal + HabitModel::COOLDOWN_DAYS;
    return SkillTrainingError::Refused;
  }
  skills.training = {.kind = kind, .target = target, .progress = 0.0f};
  if (kind == SkillTrainingKind::LearnPosition)
    skills.training.progress =
        skills.familiarityWith(static_cast<PlayerRole>(target)) /
        PlayerSkillset::FULL_FAMILIARITY;
  return SkillTrainingError::None;
}

void stop(Player& player) { player.mutableSkillset().training = {}; }

std::vector<SkillTrainingEvent> onWeek(GameData& gamedata, std::int32_t ordinal,
                                       TeamID managed_team_id)
{
  std::vector<SkillTrainingEvent> events;
  for (auto& [player_id, player] : gamedata.getPlayers())
  {
    if (!player.getSkillset().training.active())
    {
      if (const TeamID team_id = player.getTeamId();
          team_id != FREE_AGENTS_TEAM_ID && team_id != managed_team_id)
        planForClub(gamedata, player, ordinal);
      continue;
    }
    if (player.getTeamId() == FREE_AGENTS_TEAM_ID)
    {
      stop(player);
      continue;
    }
    if (player.getDynamics().injury_days > 0) continue;
    PlayerSkillset& skills = player.mutableSkillset();
    SkillTraining& training = skills.training;
    const float coaching =
        coachingOf(gamedata, player, training.kind, training.target);
    training.progress =
        std::min(1.0f, training.progress + HabitModel::weeklyProgress(
                                               player, training.kind,
                                               training.target, coaching));
    const bool done = training.progress >= 1.0f;
    if (training.kind == SkillTrainingKind::LearnPosition)
      skills.familiarity[training.target] =
          done ? PlayerSkillset::FULL_FAMILIARITY
               : training.progress * PlayerSkillset::FULL_FAMILIARITY;
    if (!done) continue;

    SkillTrainingEvent event{.player_id = player_id,
                             .kind = training.kind,
                             .target = training.target,
                             .success = true};
    if (training.kind != SkillTrainingKind::LearnPosition)
    {
      event.success =
          WorldRng::hashUniform(gamedata.getWorldSeed(), RngDomain::Habits,
                                dayKey(OUTCOME_TAG, ordinal), player_id) <
          static_cast<double>(
              HabitModel::successChance(player, training.kind, coaching));
      const auto habit = static_cast<PlayerHabit>(training.target);
      if (!event.success)
        skills.cooldown_until = ordinal + HabitModel::COOLDOWN_DAYS;
      else if (training.kind == SkillTrainingKind::LearnHabit)
        skills.habits.add(habit);
      else
        skills.habits.remove(habit);
    }
    training = {};
    events.push_back(event);
  }
  std::ranges::sort(events, {}, &SkillTrainingEvent::player_id);
  return events;
}

void load(const std::shared_ptr<DatabaseConnection>& db_conn,
          GameData& gamedata)
{
  const auto rows = readRows(*db_conn);
  for (auto& [player_id, player] : gamedata.getPlayers())
  {
    if (const auto row = rows.find(player_id); row != rows.end())
      player.mutableSkillset() = decode(row->second);
    else
      HabitModel::draw(player, gamedata.getWorldSeed());
  }
}

void save(const std::shared_ptr<DatabaseConnection>& db_conn,
          const GameData& gamedata)
{
  // The first save compares with the stored rows, later ones with what it
  // left there.
  SavedRows& saved = db_conn->savedRows("PlayerHabits");
  std::unordered_map<PlayerID, StoredSkills> stored;
  if (!saved.begin()) stored = readRows(*db_conn);
  std::vector<std::pair<PlayerID, StoredSkills>> changed;
  for (const auto& [player_id, player] : gamedata.getPlayers())
  {
    const PlayerSkillset& skills = player.getSkillset();
    if (!skills.drawn) continue;
    const bool unchanged = saved.same(player_id, fingerprint(skills));
    const auto found = stored.find(player_id);
    if (unchanged) continue;
    StoredSkills current = encode(skills);
    const bool same = found != stored.end() && found->second == current;
    if (found != stored.end()) stored.erase(found);
    if (!same) changed.emplace_back(player_id, std::move(current));
  }
  // What is left belongs to players who no longer exist.
  std::vector<PlayerID> gone;
  for (const auto& [player_id, row] : stored) gone.push_back(player_id);
  saved.finish([&gone](std::uint64_t key)
               { gone.push_back(static_cast<PlayerID>(key)); });
  SqliteRows::insertAll(*db_conn,
                        "DELETE FROM PlayerHabits WHERE player_id = ?;", gone,
                        [](sqlite3_stmt* row, PlayerID player_id)
                        { sqlite3_bind_int64(row, 1, player_id); });
  SqliteRows::insertAll(
      *db_conn,
      "INSERT OR REPLACE INTO PlayerHabits (player_id, habits, versatility, "
      "positions, training_kind, training_target, training_progress, "
      "cooldown_until) VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
      changed,
      [](sqlite3_stmt* row, const auto& entry)
      {
        const StoredSkills& skills = entry.second;
        sqlite3_bind_int64(row, 1, entry.first);
        sqlite3_bind_int(row, 2, skills.habits);
        sqlite3_bind_int(row, 3, skills.versatility);
        SqliteRows::bindText(row, 4, skills.familiarity);
        sqlite3_bind_int(row, 5, skills.kind);
        sqlite3_bind_int(row, 6, skills.target);
        sqlite3_bind_double(row, 7, skills.progress);
        sqlite3_bind_int(row, 8, skills.cooldown_until);
      });
}
}  // namespace SkillTrainingSystem
