// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "model/match_fast.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

#include "model/lineup.h"
#include "model/match_engine_internal.h"
#include "model/match_events.h"
#include "model/match_rules.h"
#include "model/match_scheduler.h"
#include "model/match_tuning.h"
#include "model/medical_centre.h"
#include "model/player.h"
#include "model/player_habits.h"
#include "model/world_rng.h"

namespace
{
using MatchEngineInternal::coversGroupOf;
using MatchEngineInternal::isAttackingRole;
using MatchEngineInternal::isDefensiveRole;
using MatchEngineInternal::roleGroup;
using SubTuning = MatchTuning::Substitution;

/** Where a player lines up; decides his share of everything he can do. */
enum class Zone : std::uint8_t
{
  KEEPER,
  FULL_BACK,
  CENTRE_BACK,
  WIDE_MIDFIELD,
  MIDFIELD,
  ATTACK
};
constexpr std::size_t ZONES = 6;
using ZoneTable = std::array<float, ZONES>;

/** Outfield attributes, in the order of the tables; goalkeeping apart. */
enum Skill : std::uint8_t
{
  PACE,
  SHOOTING,
  PASSING,
  DRIBBLING,
  DEFENDING,
  PHYSICALITY,
  STAMINA,
  VISION
};
constexpr std::size_t SKILLS = 8;
/** One number per attribute: a player's, a line's average or its effect.
 * Attributes are stretched as the engine reads them (0-1), less 0.5. */
using SkillTable = std::array<float, SKILLS>;
constexpr float MIDDLE = 0.5F;

/** How a team's scoring follows from the players on the pitch (log scale).
 * Lines are defence, midfield and attack. */
constexpr std::size_t LINES = 3;
struct TeamTable
{
  float base = 0.0F;
  float home = 0.0F;
  /** Response to the league's goal rate (MatchContext::goalRateScale). */
  float league = 0.0F;
  float condition = 0.0F;
  float opposing_condition = 0.0F;
  float opposing_goalkeeping = 0.0F;
  std::array<SkillTable, LINES> own{};
  std::array<SkillTable, LINES> opposing{};
};

/** How often a player does something (log scale), by where he plays, his
 * attributes and his habits. */
struct Tendency
{
  std::array<float, ZONES - 1> base{};
  std::array<SkillTable, ZONES - 1> skills{};
  std::array<float, PLAYER_HABIT_COUNT> habits{};
  /** Extra for the side's penalty taker (SCORE only). */
  float penalties = 0.0F;
  float strictness = 0.0F;
  float home = 0.0F;
};

// ---------------------------------------------------------------------------
// Fitted numbers. Rates marked "per match" are per MATCH_MINUTES on the pitch.
// ---------------------------------------------------------------------------

/** Average length of a full-engine match with its added time. */
constexpr float MATCH_MINUTES = 101.0F;

/** What happens around the goals. */
namespace Goals
{
/** Share of a side's goals the opponents put in their own net. */
constexpr float OWN_GOAL_SHARE = 0.0527F;
constexpr float ASSISTED_SHARE = 0.625F;
constexpr float SET_PIECE_SHARE = 0.305F;
/** Scoring rate by lead, three or more down to three or more up. */
constexpr std::array<float, 7> BY_LEAD = {1.39F,  1.221F, 1.043F, 1.0F,
                                          0.971F, 0.545F, 0.353F};
/** Scoring rate by players more than the opponent, -2 to +2. */
constexpr std::array<float, 5> BY_MANPOWER = {0.56F, 0.776F, 1.0F, 1.616F,
                                              2.167F};
/** The minutes just after a goal: the restart and a cautious spell. */
constexpr int QUIET_MINUTES = 3;
constexpr float QUIET_RATE = 0.604F;
}  // namespace Goals

/** Shots that do not go in. */
namespace Misses
{
/** Match-to-match spread: one side's gain that is the other's loss, and
 * each side's own (log scale). */
constexpr float SHARED_SPREAD = 0.124F;
constexpr float OWN_SPREAD = 0.176F;
constexpr float SAVED_SHARE = 0.2055F;
/** Match-to-match spread of that share (log scale). */
constexpr float SAVED_SPREAD = 0.28F;
constexpr float SET_PIECE_SHARE = 0.185F;
}  // namespace Misses

/** Mean expected goals of a shot by what became of it. */
constexpr float GOAL_XG = 0.253F;
constexpr float SAVED_XG = 0.102F;
constexpr float OFF_TARGET_XG = 0.078F;

// Fitted tables: goals and other shots per match of a side, then what each
// player does. SCORE, MISS, ASSIST and OWN_GOAL share out his side's; the rest
// are rates per match.
constexpr TeamTable GOALS = {
    .base = 0.227F,
    .home = 0.241F,
    .league = 1.179F,
    .condition = 0.221F,
    .opposing_condition = -0.067F,
    .opposing_goalkeeping = -0.281F,
    .own = {{{0.061F, 0.298F, -0.114F, -0.109F, 0.100F, 0.257F, 0.249F,
              -0.128F},
             {0.414F, 0.040F, -0.216F, 0.138F, -0.069F, 0.344F, 0.048F, 0.053F},
             {0.309F, 0.262F, -0.031F, -0.148F, 0.572F, -0.072F, 0.086F,
              -0.132F}}},
    .opposing = {
        {{-0.209F, -0.317F, 0.163F, -0.236F, -0.217F, -0.099F, 0.094F, 0.029F},
         {0.050F, -0.094F, -0.104F, 0.046F, -0.361F, -0.189F, 0.159F, 0.143F},
         {0.009F, -0.132F, -0.087F, 0.042F, -0.219F, 0.212F, 0.057F, 0.063F}}}};
constexpr TeamTable MISSES = {
    .base = 2.704F,
    .home = 0.072F,
    .league = -0.028F,
    .condition = 0.207F,
    .opposing_condition = -0.056F,
    .opposing_goalkeeping = 0.019F,
    .own =
        {{{0.036F, -0.221F, -0.022F, -0.170F, 0.205F, -0.051F, -0.062F,
           -0.052F},
          {0.157F, 0.653F, -0.450F, 0.234F, -0.214F, 0.129F, -0.012F, 0.024F},
          {0.272F, 0.189F, -0.158F, 0.144F, 0.343F, -0.400F, -0.062F, 0.031F}}},
    .opposing = {
        {{-0.100F, -0.071F, -0.029F, 0.009F, -0.093F, -0.012F, 0.021F, 0.087F},
         {-0.134F, 0.033F, 0.040F, 0.133F, -0.147F, -0.047F, -0.095F, -0.053F},
         {-0.027F, 0.007F, 0.030F, -0.056F, 0.082F, 0.008F, 0.030F, -0.012F}}}};
constexpr Tendency SCORE = {
    .base = {-3.661F, -1.715F, -1.543F, -1.270F, 0.000F},
    .skills =
        {{{-0.301F, 1.756F, 0.405F, 0.237F, -0.554F, 0.604F, -0.164F, 0.963F},
          {-0.031F, 0.539F, 0.358F, -0.014F, -0.413F, 1.063F, -0.021F, 0.139F},
          {0.416F, 2.191F, -0.661F, 0.777F, -0.925F, 0.455F, -1.069F, 0.689F},
          {1.325F, 1.875F, -0.333F, -0.175F, -0.849F, -0.065F, 0.128F, 0.242F},
          {1.447F, 0.899F, 0.042F, -0.168F, -0.113F, -0.283F, 0.026F,
           -0.013F}}},
    .habits = {-0.004F, 0.012F, 0.314F, -0.340F, 0.160F, -0.076F, -0.004F,
               -0.022F, -0.087F, -0.135F, -0.028F, 0.017F},
    .penalties = 0.259F};
constexpr Tendency MISS = {
    .base = {-3.482F, -1.800F, -1.185F, -1.221F, 0.000F},
    .skills =
        {{{-1.458F, 3.167F, 0.673F, 0.190F, -2.267F, 0.642F, -0.654F, 2.255F},
          {0.161F, 0.818F, -0.171F, 0.356F, -0.918F, 1.212F, 0.188F, 0.306F},
          {1.126F, 3.225F, -1.841F, 1.273F, -1.511F, 0.242F, -1.237F, 0.585F},
          {1.874F, 1.359F, -0.100F, -0.023F, -1.180F, -0.382F, 0.305F, 0.390F},
          {1.737F, 1.074F, -0.430F, 0.432F, -0.146F, -0.931F, 0.017F, 0.197F}}},
    .habits = {0.052F, -0.034F, 0.302F, -0.421F, 0.238F, -0.089F, 0.015F,
               0.027F, 0.003F, -0.103F, 0.349F, -0.381F}};
constexpr Tendency ASSIST = {
    .base = {-0.582F, -1.006F, 0.000F, -0.083F, 0.171F},
    .skills =
        {{{0.484F, 0.856F, 0.780F, 0.016F, -0.874F, 0.036F, 0.304F, 1.226F},
          {0.391F, -0.032F, 0.360F, 0.449F, 0.064F, 0.064F, 0.152F, 0.618F},
          {0.415F, 0.089F, 0.468F, -0.020F, 0.215F, 0.003F, 0.035F, 0.651F},
          {0.357F, 0.205F, 0.801F, -0.312F, -0.208F, 0.023F, -0.155F, 0.892F},
          {0.011F, 0.205F, 0.326F, 0.284F, 0.271F, 0.249F, -0.031F, 0.431F}}},
    .habits = {0.074F, -0.014F, 0.091F, -0.068F, -0.007F, -0.072F, 0.068F,
               -0.200F, -0.035F, 0.020F, -0.002F, 0.006F}};
constexpr Tendency OWN_GOAL = {
    .base = {-0.712F, 0.000F, -1.070F, -0.977F, -0.235F},
    .skills =
        {{{0.200F, 0.099F, 0.202F, 0.210F, 0.132F, 0.361F, 0.264F, 0.120F},
          {0.066F, 0.009F, 0.063F, -0.043F, 0.214F, 0.329F, 0.125F, 0.060F},
          {-0.088F, -0.059F, 0.209F, 0.014F, 0.205F, 0.214F, 0.147F, 0.114F},
          {0.069F, 0.047F, 0.057F, 0.039F, 0.191F, 0.293F, 0.089F, 0.046F},
          {0.080F, -0.042F, 0.213F, 0.208F, 0.038F, 0.141F, 0.104F, 0.077F}}},
    .habits = {0.036F, -0.036F, -0.016F, -0.120F, -0.031F, -0.118F, -0.029F,
               0.175F, 0.042F, 0.065F, -0.023F, -0.116F}};
constexpr Tendency FOUL = {
    .base = {-0.650F, -0.248F, 0.308F, 0.309F, 0.651F},
    .skills =
        {{{0.215F, 0.207F, 0.115F, -0.179F, -0.686F, -0.136F, -0.087F, 0.285F},
          {0.105F, 0.240F, -0.160F, -0.028F, -0.697F, -0.019F, 0.157F, 0.033F},
          {0.309F, 0.329F, -0.064F, 0.062F, -0.940F, -0.120F, -0.233F, 0.144F},
          {0.436F, 0.157F, -0.023F, 0.081F, -0.915F, -0.230F, -0.033F, -0.017F},
          {0.733F, -0.189F, -0.042F, -0.013F, -1.094F, -0.279F, 0.135F,
           -0.008F}}},
    .habits = {0.022F, 0.005F, 0.093F, -0.094F, 0.031F, -0.016F, 0.008F,
               -0.000F, 0.195F, -0.252F, 0.052F, 0.007F},
    .strictness = -0.077F,
    .home = -0.214F};
constexpr Tendency YELLOW = {
    .base = {-2.179F, -1.859F, -1.291F, -1.295F, -0.963F},
    .skills =
        {{{0.294F, -0.006F, 0.037F, -0.124F, -0.528F, -0.178F, -0.221F, 0.309F},
          {0.037F, -0.029F, -0.134F, -0.103F, -0.593F, 0.020F, 0.117F, 0.119F},
          {0.385F, 0.308F, -0.073F, 0.033F, -1.052F, -0.095F, -0.221F, 0.114F},
          {0.275F, 0.086F, -0.051F, 0.071F, -0.865F, -0.094F, 0.023F, -0.040F},
          {0.762F, -0.175F, 0.003F, 0.010F, -1.016F, -0.228F, 0.072F,
           -0.069F}}},
    .habits = {0.034F, 0.030F, 0.072F, -0.056F, 0.024F, 0.016F, -0.020F, 0.009F,
               0.174F, -0.274F, 0.025F, 0.040F},
    .strictness = 0.969F,
    .home = -0.382F};
constexpr Tendency RED = {
    .base = {-6.380F, -4.746F, -5.285F, -4.506F, -5.101F},
    .skills = {{{-0.011F, -0.008F, -0.022F, 0.003F, -0.015F, 0.028F, -0.019F,
                 -0.005F},
                {-0.096F, -0.011F, -0.106F, -0.109F, -0.036F, 0.045F, -0.046F,
                 -0.083F},
                {0.016F, -0.032F, -0.030F, 0.088F, -0.256F, -0.202F, -0.039F,
                 -0.054F},
                {-0.128F, -0.029F, -0.099F, -0.037F, -0.142F, -0.140F, -0.128F,
                 -0.033F},
                {-0.164F, 0.059F, -0.133F, -0.078F, -0.108F, 0.016F, -0.101F,
                 -0.157F}}},
    .habits = {-0.046F, 0.133F, -0.107F, 0.037F, -0.009F, 0.149F, -0.085F,
               0.001F, 0.109F, -0.104F, 0.013F, 0.182F},
    .strictness = 0.401F,
    .home = -0.095F};
constexpr Tendency INJURY = {
    .base = {-4.093F, -3.845F, -3.547F, -3.133F, -3.222F},
    .skills =
        {{{0.035F, 0.028F, -0.033F, -0.046F, -0.123F, 0.010F, -0.067F, 0.070F},
          {-0.084F, 0.025F, -0.095F, -0.118F, 0.164F, 0.123F, -0.056F, -0.009F},
          {0.709F, 0.437F, -0.401F, 0.334F, -0.504F, -0.201F, -0.225F, -0.109F},
          {0.097F, 0.178F, -0.069F, -0.073F, -0.090F, -0.027F, -0.092F,
           -0.020F},
          {0.260F, 0.283F, -0.361F, -0.117F, -0.280F, 0.182F, -0.217F,
           -0.258F}}},
    .habits = {0.144F, 0.077F, 0.053F, -0.064F, 0.023F, -0.000F, 0.056F, 0.099F,
               0.030F, -0.174F, 0.109F, -0.030F}};
/** A goalkeeper's rates per match; he never scores. */
constexpr float KEEPER_YELLOW = 0.0005F;
constexpr float KEEPER_INJURY = 0.007F;
/** A booked player's caution, on fouls that would be a second yellow. */
constexpr float BOOKED = 0.34F;

namespace Fuel
{
/** Condition lost per 90 minutes at stamina 0.5, the half-time breather
 * included; the spread is player to player. */
constexpr ZoneTable DRAIN = {0.225F, 0.355F, 0.390F, 0.478F, 0.467F, 0.570F};
constexpr float STAMINA_RELIEF = -0.21F;
constexpr float SPREAD = 0.052F;
/** Substitutes run more and have no break. */
constexpr float SUBSTITUTE = 1.4F;
}  // namespace Fuel

/** Rating earned by work the model does not play out (passes, tackles,
 * interceptions...), per match. */
struct WorkRating
{
  float base = 0.0F;
  float pace = 0.0F;
  float passing = 0.0F;
  float defending = 0.0F;
  float physicality = 0.0F;
  float vision = 0.0F;
  float spread = 0.0F;
};
constexpr std::array<WorkRating, ZONES> WORK = {{
    {.base = 0.152F, .spread = 0.117F},
    {.base = 0.606F,
     .pace = 0.159F,
     .passing = -0.048F,
     .defending = -0.134F,
     .physicality = 0.329F,
     .vision = -0.023F,
     .spread = 0.356F},
    {.base = 0.854F,
     .pace = 0.028F,
     .passing = -0.161F,
     .defending = 0.052F,
     .physicality = 0.366F,
     .vision = -0.105F,
     .spread = 0.433F},
    {.base = 1.168F,
     .pace = 0.395F,
     .passing = -0.202F,
     .defending = 0.153F,
     .physicality = 0.164F,
     .vision = 0.023F,
     .spread = 0.451F},
    {.base = 1.306F,
     .pace = 0.508F,
     .passing = -0.162F,
     .defending = 0.101F,
     .physicality = 0.143F,
     .vision = -0.153F,
     .spread = 0.518F},
    {.base = 1.288F,
     .pace = 0.409F,
     .passing = -0.105F,
     .defending = -0.456F,
     .physicality = 0.163F,
     .vision = 0.134F,
     .spread = 0.515F},
}};

/** Team totals that follow from the rest of the match. */
namespace Totals
{
constexpr float POSSESSION_HOME = 1.7F;
constexpr float POSSESSION_MIDFIELD_SHOOTING = -6.0F;
constexpr float POSSESSION_MIDFIELD_DEFENDING = -3.6F;
constexpr float POSSESSION_DEFENCE_PACE = -2.2F;
constexpr float POSSESSION_PER_GOAL = 2.3F;
constexpr float POSSESSION_SPREAD = 4.29F;
constexpr float MIN_POSSESSION = 25.0F;
constexpr float PASSES = 432.0F;
constexpr float PASSES_PER_POSSESSION = 10.7F;
constexpr float PASSES_SPREAD = 34.0F;
constexpr float COMPLETION = 0.794F;
constexpr float COMPLETION_PER_POSSESSION = 0.004F;
constexpr float COMPLETION_SPREAD = 0.023F;
constexpr float CORNERS_BASE = -0.415F;
constexpr float CORNERS_PER_LOG_SHOTS = 0.647F;
constexpr float CORNERS_SPREAD = 0.38F;
constexpr float OFFSIDES = 0.876F;
constexpr float OFFSIDES_SPREAD = 0.28F;
}  // namespace Totals

constexpr int HALF_MINUTES = 45;
constexpr int EXTRA_HALF_MINUTES = 15;
/** Chance a minute has a stoppage in which a change can be made. */
constexpr float STOPPAGE_CHANCE = 0.95F;
/** The referee lets an attack finish, mostly in the second half (min). */
constexpr float FIRST_HALF_OVERRUN = -0.3F;
constexpr float SECOND_HALF_OVERRUN = 1.2F;
constexpr float SHOOTOUT_CONVERSION = 0.76F;
constexpr float SHOOTOUT_SKILL = 0.15F;

float expOf(float value)
{
  return static_cast<float>(PortableMath::exp(static_cast<double>(value)));
}
float logOf(float value)
{
  return static_cast<float>(PortableMath::log(static_cast<double>(value)));
}

/** The attribute as the full engine reads it (its stretch around a typical
 * professional), with tanh built from the portable exponential. */
float stretched(const Player& player, const char* name)
{
  using P = MatchTuning::Player;
  const auto& stats = player.getStats();
  const auto found = stats.find(name);
  const float raw = found == stats.end() ? 0.0F : found->second / 100.0F;
  const float x = (raw - P::ATTRIBUTE_PIVOT) * P::ATTRIBUTE_CONTRAST /
                  P::ATTRIBUTE_SATURATION;
  const float squared = expOf(2.0F * x);
  const float tanh = (squared - 1.0F) / (squared + 1.0F);
  return std::clamp(P::ATTRIBUTE_PIVOT + (P::ATTRIBUTE_SATURATION * tanh),
                    P::MIN_ATTRIBUTE, 1.0F);
}

SkillTable skillsOf(const Player& player)
{
  SkillTable skills{};
  constexpr std::array<const char*, SKILLS> NAMES = {
      "Pace",      "Shooting",    "Passing", "Dribbling",
      "Defending", "Physicality", "Stamina", "Vision"};
  for (std::size_t skill = 0; skill < SKILLS; ++skill)
    skills[skill] = stretched(player, NAMES[skill]) - MIDDLE;
  return skills;
}

float effect(const SkillTable& table, const SkillTable& skills)
{
  float sum = 0.0F;
  for (std::size_t skill = 0; skill < SKILLS; ++skill)
    sum += table[skill] * skills[skill];
  return sum;
}

/** exp of the tendency for an outfield player at @p zone. */
float tendencyOf(const Tendency& tendency, Zone zone, const SkillTable& skills,
                 HabitSet habits, float logStrictness = 0.0F, float edge = 0.0F)
{
  const std::size_t row = std::to_underlying(zone) - 1U;
  float sum = tendency.base[row] + effect(tendency.skills[row], skills) +
              (tendency.strictness * logStrictness) + (tendency.home * edge);
  for (std::size_t habit = 0; habit < PLAYER_HABIT_COUNT; ++habit)
    if (habits.has(static_cast<PlayerHabit>(habit)))
      sum += tendency.habits[habit];
  return expOf(sum);
}

Zone zoneAt(Vector2F slot)
{
  constexpr float DEFENCE_LINE = 0.34F;
  constexpr float MIDFIELD_LINE = 0.60F;
  constexpr float WIDE = 0.30F;
  const bool wide = std::abs(slot.y - 0.5F) > WIDE;
  if (slot.x < DEFENCE_LINE) return wide ? Zone::FULL_BACK : Zone::CENTRE_BACK;
  if (slot.x < MIDFIELD_LINE)
    return wide ? Zone::WIDE_MIDFIELD : Zone::MIDFIELD;
  return Zone::ATTACK;
}

/** One player who has been on the pitch. */
struct Man
{
  const Player* player = nullptr;
  SkillTable skills{};
  float goalkeeping = 0.0F;
  Zone zone = Zone::MIDFIELD;
  /** Position his place in the side asks for. */
  PlayerRole slot = PlayerRole::UNKNOWN;
  PlayerMatchStats stats;
  /** Condition lost per minute. */
  float drain = 0.0F;
  /** Weights within the side, then rates per minute (see the tables). */
  float score = 0.0F;
  float miss = 0.0F;
  float assist = 0.0F;
  float ownGoal = 0.0F;
  float foul = 0.0F;
  float yellow = 0.0F;
  float red = 0.0F;
  float injury = 0.0F;
  bool takesPenalties = false;
  bool on = true;
};

struct Side
{
  std::vector<Man> men;
  std::vector<const Player*> bench;
  /** Average player of the defence, the midfield and the attack. */
  std::array<SkillTable, LINES> lines{};
  float goalkeeping = 0.0F;
  float startCondition = 0.0F;
  bool home = false;
  int goals = 0;
  int shots = 0;
  int onTarget = 0;
  int saves = 0;
  int setPieceShots = 0;
  int setPieceGoals = 0;
  int fouls = 0;
  int yellows = 0;
  int reds = 0;
  float expectedGoals = 0.0F;
  float missNoise = 0.0F;
  float savedShare = 0.0F;
  int changes = 0;
  int windows = 0;
  /** Expected goals and misses per minute at level terms. */
  float goalRate = 0.0F;
  float missRate = 0.0F;
};

/** How clearly a player should come off, and who should come on. */
struct Need
{
  std::size_t index = 0;
  float score = 0.0F;
  PlayerRole wanted = PlayerRole::CM;
};

/** The need to change one outfield player at this minute and score. */
Need needFor(const Man& man, std::size_t index, float threshold, float minute,
             int lead)
{
  const PlayerRole role = man.stats.role;
  const bool attacker = isAttackingRole(role);
  const float spent = 1.0F - man.stats.condition;
  Need need{.index = index, .score = 0.0F, .wanted = role};
  need.score = (std::max(0.0F, threshold - man.stats.condition) *
                SubTuning::FATIGUE_NEED_SCALE *
                (attacker ? SubTuning::ATTACKER_FATIGUE_NEED_FACTOR : 1.0F)) +
               ((minute - SubTuning::EARLIEST_TACTICAL_MINUTE) *
                SubTuning::MINUTE_NEED_GAIN * spent);
  if (attacker)
    need.score += (minute - SubTuning::ATTACKER_ROTATION_MINUTE) *
                  SubTuning::ATTACKER_ROTATION_NEED_PER_MINUTE * spent;
  else if (man.stats.yellowCards > 0)
    need.score += SubTuning::CARD_RISK_NEED;
  if (lead < 0 && isDefensiveRole(role))
  {
    need.score += SubTuning::TACTICAL_NEED;
    need.wanted = PlayerRole::ST;
  }
  else if (lead > 0 && attacker && minute >= SubTuning::LEADING_PROTECT_MINUTE)
  {
    need.score += SubTuning::TACTICAL_NEED;
    need.wanted = PlayerRole::CB;
  }
  return need;
}

class FastMatchModel
{
 public:
  FastMatchModel(const MatchSimulationInput& match, const MatchContext& style,
                 const StatsConfig& stats)
      : input(match), context(style), config(stats), rng(match.seed)
  {
  }

  MatchSimulationResult play();

 private:
  void setUp(Side& side, const Lineup& lineup);
  Man makeMan(const Player& player, Zone zone, PlayerRole slot, bool home,
              bool starter);
  void refreshLines(Side& side) const;
  void refreshRates();
  void checkContext();
  void drawStrictness();

  /** Plays one half of @p minutes plus added time from clock @p start. */
  void playPeriod(int start, int minutes, float addedBase);
  void playMinute();
  float goalChance(const Side& side, const Side& other) const;
  void playAttack(Side& side, Side& other);
  void creditGoal(Side& side);
  void scoreGoal(Side& side, Side& other);
  void missShot(Side& side, Side& other);
  void playPlayers(Side& side);
  void sendOff(Side& side, Man& man, MatchEventKind kind);
  void injure(Side& side, Man& man);
  void makeChanges(Side& side, const Side& other);
  void medicalChanges(Side& side);
  bool replace(Side& side, std::size_t index, PlayerRole wanted, bool keeper);
  int allowedChanges() const;
  void rest(float recovery);
  std::pair<std::uint8_t, std::uint8_t> shootout();

  void addEvent(MatchEventKind kind, bool homeSide, PlayerID player,
                PlayerID assist = 0);
  Man* pick(Side& side, const auto& weight);
  float expectedGoalsOf(float mean);
  int poisson(float mean);
  bool chance(float probability)
  {
    return rng.chance(static_cast<double>(probability));
  }

  void finish(Side& side, const Side& other);
  TeamMatchStats totals(const Side& side, float possession);
  void addPlayerLines(const Side& side, bool starters, float full,
                      MatchSimulationResult& result) const;
  MatchSimulationResult report(std::optional<bool> winner);

  const MatchSimulationInput& input;
  MatchContext context;
  const StatsConfig& config;
  WorldRng rng;
  Side home;
  Side away;
  std::vector<MatchReportEvent> events;
  /** Referee strictness against the league's average, and its log. */
  float strictness = 1.0F;
  /** Minutes played so far, and the clock with the current added minute. */
  int elapsed = 0;
  int clock = 0;
  int added = 0;
  bool secondHalf = false;
  bool extraTime = false;
  int sinceGoal = std::numeric_limits<int>::max();
  /** Added time earned in the current half. */
  float delay = 0.0F;
};

Man FastMatchModel::makeMan(const Player& player, Zone zone, PlayerRole slot,
                            bool homeSide, bool starter)
{
  Man man;
  man.player = &player;
  man.skills = skillsOf(player);
  man.goalkeeping = stretched(player, "Goalkeeping") - MIDDLE;
  man.zone = zone;
  man.slot = slot;
  man.stats.playerId = player.getId();
  man.stats.isHomeTeam = homeSide;
  man.stats.role = HabitModel::playedRole(player, slot);
  man.stats.started = starter;
  man.stats.substitutedOn = !starter;
  man.stats.condition = std::clamp(player.getDynamics().condition / 100.0F,
                                   MatchTuning::Player::MINIMUM_STAMINA, 1.0F);
  const float full = Fuel::DRAIN[std::to_underlying(zone)] +
                     (Fuel::STAMINA_RELIEF * man.skills[STAMINA]) +
                     rng.normal(0.0F, Fuel::SPREAD);
  man.drain = std::max(0.05F, full) * (starter ? 1.0F : Fuel::SUBSTITUTE) /
              MatchTuning::Rating::FULL_MATCH_MINUTES;
  if (zone == Zone::KEEPER)
  {
    man.yellow = KEEPER_YELLOW / MATCH_MINUTES;
    man.injury = KEEPER_INJURY / MATCH_MINUTES;
    return man;
  }
  const HabitSet habits = player.getSkillset().habits;
  const float edge = homeSide ? context.homeAdvantageScale : 0.0F;
  const auto weight = [&](const Tendency& tendency)
  {
    return tendencyOf(tendency, zone, man.skills, habits, logOf(strictness),
                      edge);
  };
  man.score = weight(SCORE);
  man.miss = weight(MISS);
  man.assist = weight(ASSIST);
  man.ownGoal = weight(OWN_GOAL);
  man.foul = weight(FOUL) / MATCH_MINUTES;
  man.yellow = weight(YELLOW) / MATCH_MINUTES;
  man.red = weight(RED) / MATCH_MINUTES;
  man.injury = weight(INJURY) / MATCH_MINUTES;
  return man;
}

void FastMatchModel::setUp(Side& side, const Lineup& lineup)
{
  side.home = &side == &home;
  if (const Player* keeper = lineup.getGoalkeeper())
    side.men.push_back(
        makeMan(*keeper, Zone::KEEPER, PlayerRole::GK, side.home, true));
  for (const Lineup::PositionedPlayer& slot : lineup.getOutfieldPlayers())
    if (slot.player)
      side.men.push_back(makeMan(*slot.player, zoneAt(slot.position),
                                 Lineup::roleAt(slot.position), side.home,
                                 true));
  for (const Player* reserve : lineup.getReserves())
    if (reserve) side.bench.push_back(reserve);
  for (const Man& man : side.men) side.startCondition += man.stats.condition;
  side.startCondition /=
      static_cast<float>(std::max<std::size_t>(1, side.men.size()));
  refreshLines(side);
}

void FastMatchModel::refreshLines(Side& side) const
{
  Man* taker = nullptr;
  float best = 0.0F;
  for (Man& man : side.men)
  {
    man.takesPenalties = false;
    // As the full engine ranks them.
    const float ability = 1.0F + (0.75F * man.skills[SHOOTING]) +
                          (0.15F * man.skills[PASSING]) +
                          (0.10F * man.skills[VISION]);
    if (!man.on || man.zone == Zone::KEEPER || ability <= best) continue;
    best = ability;
    taker = &man;
  }
  if (taker) taker->takesPenalties = true;

  std::array<float, LINES> counts{};
  SkillTable everyone{};
  float outfield = 0.0F;
  side.lines = {};
  side.goalkeeping = MatchTuning::Player::MIN_ATTRIBUTE - MIDDLE;
  for (const Man& man : side.men)
  {
    if (!man.on) continue;
    if (man.zone == Zone::KEEPER)
    {
      side.goalkeeping = man.goalkeeping;
      continue;
    }
    // Zones go by pairs: full and centre backs, then the two midfields.
    const std::size_t line =
        std::min<std::size_t>((std::to_underlying(man.zone) - 1U) / 2U, 2U);
    for (std::size_t skill = 0; skill < SKILLS; ++skill)
    {
      side.lines[line][skill] += man.skills[skill];
      everyone[skill] += man.skills[skill];
    }
    counts[line] += 1.0F;
    outfield += 1.0F;
  }
  // An empty line is judged by the whole team.
  for (std::size_t line = 0; line < LINES; ++line)
  {
    if (counts[line] <= 0.0F) side.lines[line] = everyone;
    for (float& value : side.lines[line])
      value /= counts[line] > 0.0F ? counts[line] : std::max(1.0F, outfield);
  }
}

void FastMatchModel::refreshRates()
{
  constexpr float TYPICAL_CONDITION = 0.95F;
  for (Side* side : {&home, &away})
  {
    const Side& other = side->home ? away : home;
    const float edge = side->home ? context.homeAdvantageScale : 0.0F;
    const float fresh = side->startCondition - TYPICAL_CONDITION;
    const float otherFresh = other.startCondition - TYPICAL_CONDITION;
    const auto level = [&](const TeamTable& table)
    {
      float sum =
          table.base + (table.home * edge) +
          (table.league * logOf(std::max(0.05F, context.goalRateScale))) +
          (table.condition * fresh) + (table.opposing_condition * otherFresh) +
          (table.opposing_goalkeeping * other.goalkeeping);
      for (std::size_t line = 0; line < LINES; ++line)
        sum += effect(table.own[line], side->lines[line]) +
               effect(table.opposing[line], other.lines[line]);
      return sum;
    };
    side->goalRate = expOf(level(GOALS)) / MATCH_MINUTES;
    side->missRate = expOf(level(MISSES) + side->missNoise) / MATCH_MINUTES;
  }
}

/** Out-of-range or missing values, as the full engine treats them. */
void FastMatchModel::checkContext()
{
  using C = MatchTuning::Context;
  const MatchContext defaults;
  const auto within = [](float value, float fallback, float low, float high)
  { return std::clamp(std::isfinite(value) ? value : fallback, low, high); };
  context.goalRateScale =
      within(context.goalRateScale, defaults.goalRateScale,
             C::MIN_GOAL_RATE_SCALE, C::MAX_GOAL_RATE_SCALE);
  context.refereeStrictnessMean =
      within(context.refereeStrictnessMean, defaults.refereeStrictnessMean,
             C::MIN_REFEREE_STRICTNESS, C::MAX_REFEREE_STRICTNESS);
  context.refereeStrictnessSd =
      within(context.refereeStrictnessSd, defaults.refereeStrictnessSd, 0.0F,
             C::MAX_REFEREE_SD);
  context.homeAdvantageScale =
      within(context.homeAdvantageScale, defaults.homeAdvantageScale, 0.0F,
             C::MAX_HOME_ADVANTAGE_SCALE);
}

void FastMatchModel::drawStrictness()
{
  using D = MatchTuning::Discipline;
  const float mean = context.refereeStrictnessMean;
  strictness =
      std::clamp(mean + (rng.normal(0.0F, 1.0F) * context.refereeStrictnessSd),
                 D::MIN_STRICTNESS * mean, D::MAX_STRICTNESS * mean);
}

float FastMatchModel::expectedGoalsOf(float mean)
{
  // Most chances are poor and a few are great: an exponential spread.
  constexpr float BEST_CHANCE = 0.95F;
  const auto draw = static_cast<float>(1.0 - rng.uniform01());
  return std::min(BEST_CHANCE, -mean * logOf(draw));
}

int FastMatchModel::poisson(float mean)
{
  const double limit = PortableMath::exp(-static_cast<double>(mean));
  int count = 0;
  for (double product = rng.uniform01(); product > limit;
       product *= rng.uniform01())
    ++count;
  return count;
}

Man* FastMatchModel::pick(Side& side, const auto& weight)
{
  float total = 0.0F;
  for (const Man& man : side.men)
    if (man.on) total += std::invoke(weight, man);
  if (total <= 0.0F) return nullptr;
  float draw = rng.uniform(0.0F, total);
  Man* last = nullptr;
  for (Man& man : side.men)
  {
    if (!man.on) continue;
    last = &man;
    draw -= std::invoke(weight, man);
    if (draw < 0.0F) break;
  }
  return last;
}

void FastMatchModel::addEvent(MatchEventKind kind, bool homeSide,
                              PlayerID player, PlayerID assist)
{
  MatchReportEvent event;
  event.minute = static_cast<std::uint8_t>(clock);
  event.added_minute = static_cast<std::uint8_t>(added);
  event.kind = kind;
  event.home = homeSide;
  event.player = player;
  event.assist = assist;
  events.push_back(event);
}

float FastMatchModel::goalChance(const Side& side, const Side& other) const
{
  const auto onPitch = [](const Side& team)
  { return static_cast<int>(std::ranges::count_if(team.men, &Man::on)); };
  constexpr int MOST_LEAD = 3;
  constexpr int MOST_EXTRA_MEN = 2;
  const int lead = std::clamp(side.goals - other.goals, -MOST_LEAD, MOST_LEAD);
  const int extraMen = std::clamp(onPitch(side) - onPitch(other),
                                  -MOST_EXTRA_MEN, MOST_EXTRA_MEN);
  const float rate =
      side.goalRate *
      Goals::BY_LEAD[static_cast<std::size_t>(lead + MOST_LEAD)] *
      Goals::BY_MANPOWER[static_cast<std::size_t>(extraMen + MOST_EXTRA_MEN)] *
      (sinceGoal < Goals::QUIET_MINUTES ? Goals::QUIET_RATE : 1.0F);
  return std::min(1.0F, rate);
}

void FastMatchModel::creditGoal(Side& side)
{
  Man* scorer =
      pick(side, [extra = expOf(SCORE.penalties)](const Man& man)
           { return man.takesPenalties ? man.score * extra : man.score; });
  Man* provider = nullptr;
  if (scorer && chance(Goals::ASSISTED_SHARE))
    provider = pick(side, [scorer](const Man& man)
                    { return &man == scorer ? 0.0F : man.assist; });
  if (provider == scorer) provider = nullptr;
  if (scorer)
  {
    ++scorer->stats.goals;
    ++scorer->stats.shots;
    ++scorer->stats.shotsOnTarget;
  }
  if (provider) ++provider->stats.assists;
  addEvent(MatchEventKind::GOAL, side.home, scorer ? scorer->stats.playerId : 0,
           provider ? provider->stats.playerId : 0);
  ++side.shots;
  ++side.onTarget;
  side.expectedGoals += expectedGoalsOf(GOAL_XG);
  if (chance(Goals::SET_PIECE_SHARE))
  {
    ++side.setPieceShots;
    ++side.setPieceGoals;
  }
}

void FastMatchModel::scoreGoal(Side& side, Side& other)
{
  if (chance(Goals::OWN_GOAL_SHARE))
  {
    Man* culprit = pick(other, &Man::ownGoal);
    if (culprit) ++culprit->stats.ownGoals;
    addEvent(MatchEventKind::OWN_GOAL, other.home,
             culprit ? culprit->stats.playerId : 0);
  }
  else
  {
    creditGoal(side);
  }
  ++side.goals;
  for (Man& man : other.men)
    if (man.on) ++man.stats.goalsConceded;
  sinceGoal = 0;
  delay += MatchTuning::Stoppage::MINUTES_PER_GOAL;
}

void FastMatchModel::missShot(Side& side, Side& other)
{
  Man* shooter = pick(side, &Man::miss);
  const bool saved = chance(side.savedShare);
  ++side.shots;
  if (shooter) ++shooter->stats.shots;
  if (saved)
  {
    ++side.onTarget;
    if (shooter) ++shooter->stats.shotsOnTarget;
    ++other.saves;
    for (Man& man : other.men)
      if (man.on && man.zone == Zone::KEEPER) ++man.stats.saves;
  }
  side.expectedGoals += expectedGoalsOf(saved ? SAVED_XG : OFF_TARGET_XG);
  if (chance(Misses::SET_PIECE_SHARE)) ++side.setPieceShots;
}

void FastMatchModel::playAttack(Side& side, Side& other)
{
  if (chance(goalChance(side, other))) scoreGoal(side, other);
  for (int shot = poisson(side.missRate); shot > 0; --shot)
    missShot(side, other);
}

void FastMatchModel::sendOff(Side& side, Man& man, MatchEventKind kind)
{
  ++side.reds;
  ++man.stats.redCards;
  man.stats.sentOff = true;
  man.on = false;
  delay += MatchTuning::Stoppage::MINUTES_PER_CARD;
  addEvent(kind, side.home, man.stats.playerId);
  refreshLines(side);
  refreshRates();
}

void FastMatchModel::injure(Side& side, Man& man)
{
  man.stats.injured = true;
  delay += MatchTuning::Stoppage::MINUTES_PER_INJURY;
  const auto index = static_cast<std::size_t>(&man - side.men.data());
  const bool keeper = man.zone == Zone::KEEPER;
  const PlayerRole role = man.stats.role;
  if (side.changes < allowedChanges() &&
      (replace(side, index, role, keeper) ||
       (keeper && replace(side, index, role, false))))
    return;
  side.men[index].on = false;
  refreshLines(side);
  refreshRates();
}

void FastMatchModel::playPlayers(Side& side)
{
  // A replacement joins the list while it is walked; he starts next minute.
  const std::size_t count = side.men.size();
  for (std::size_t index = 0; index < count; ++index)
  {
    Man& man = side.men[index];
    if (!man.on) continue;
    man.stats.minutesPlayed += 1.0F;
    man.stats.condition = std::max(MatchTuning::Player::MINIMUM_STAMINA,
                                   man.stats.condition - man.drain);
    if (chance(man.foul))
    {
      ++side.fouls;
      ++man.stats.foulsCommitted;
    }
    const bool booked = man.stats.yellowCards > 0;
    if (chance(man.yellow * (booked ? BOOKED : 1.0F)))
    {
      ++side.yellows;
      ++man.stats.yellowCards;
      if (booked)
      {
        sendOff(side, man, MatchEventKind::SECOND_YELLOW);
        continue;
      }
      delay += MatchTuning::Stoppage::MINUTES_PER_CARD;
      addEvent(MatchEventKind::YELLOW_CARD, side.home, man.stats.playerId);
    }
    if (chance(man.red))
    {
      sendOff(side, man, MatchEventKind::RED_CARD);
      continue;
    }
    if (chance(man.injury)) injure(side, man);
  }
}

int FastMatchModel::allowedChanges() const
{
  return MatchTuning::Rules::MAX_SUBSTITUTIONS_PER_TEAM +
         (extraTime ? MatchTuning::Rules::EXTRA_TIME_SUBSTITUTIONS : 0);
}

bool FastMatchModel::replace(Side& side, std::size_t index, PlayerRole wanted,
                             bool keeper)
{
  const Player* best = nullptr;
  double bestScore = -1.0;
  for (const Player* candidate : side.bench)
  {
    if ((candidate->getRole() == PlayerRole::GK) != keeper) continue;
    const double fit = coversGroupOf(*candidate, wanted)
                           ? static_cast<double>(SubTuning::ROLE_FIT_BONUS)
                           : 0.0;
    const double score =
        fit + (candidate->getOverall(config) /
               static_cast<double>(MatchTuning::Player::RATING_SCALE));
    if (score > bestScore)
    {
      bestScore = score;
      best = candidate;
    }
  }
  if (!best) return false;
  std::erase(side.bench, best);
  Man on = makeMan(*best, side.men[index].zone, side.men[index].slot, side.home,
                   false);
  side.men[index].on = false;
  side.men[index].stats.substitutedOff = true;
  side.men.push_back(std::move(on));
  ++side.changes;
  delay += MatchTuning::Stoppage::MINUTES_PER_SUBSTITUTION;
  refreshLines(side);
  refreshRates();
  return true;
}

void FastMatchModel::medicalChanges(Side& side)
{
  const std::size_t count = side.men.size();
  for (std::size_t index = 0; index < count; ++index)
  {
    const Man& man = side.men[index];
    if (!man.on || man.zone == Zone::KEEPER) continue;
    const auto limit =
        std::ranges::find(input.medical_flags, man.stats.playerId,
                          &std::pair<PlayerID, std::uint8_t>::first);
    if (limit == input.medical_flags.end() ||
        !MedicalCentre::substitutionDue(
            limit->second, static_cast<int>(man.stats.minutesPlayed)))
      continue;
    if (side.changes >= allowedChanges()) return;
    replace(side, index, man.stats.role, false);
  }
}

/** The full engine's AI manager: who is tired, at risk of a second yellow or
 * the wrong man for the score, and when a change is worth a window. */
void FastMatchModel::makeChanges(Side& side, const Side& other)
{
  const auto minute = static_cast<float>(clock);
  if (!secondHalf || minute < SubTuning::EARLIEST_TACTICAL_MINUTE ||
      side.windows >= SubTuning::MAX_WINDOWS + (extraTime ? 1 : 0) ||
      !chance(STOPPAGE_CHANCE))
    return;
  const bool late = minute >= SubTuning::LATE_GAME_MINUTE;
  const float threshold =
      SubTuning::FATIGUE_THRESHOLD +
      (late ? SubTuning::FATIGUE_THRESHOLD_LATE_GAIN : 0.0F);
  const float minimum =
      SubTuning::MINIMUM_NEED * (late ? SubTuning::LATE_NEED_SHARE : 1.0F);
  const int limit = allowedChanges() - (late ? 0 : 1);
  const int lead = side.goals - other.goals;

  std::vector<Need> needs;
  for (std::size_t index = 0; index < side.men.size(); ++index)
  {
    const Man& man = side.men[index];
    if (!man.on || man.zone == Zone::KEEPER) continue;
    const Need need = needFor(man, index, threshold, minute, lead);
    if (need.score >= minimum * SubTuning::WINDOW_NEED_SHARE)
      needs.push_back(need);
  }
  std::ranges::stable_sort(needs, std::ranges::greater{}, &Need::score);
  if (needs.empty() || needs.front().score < minimum) return;
  constexpr std::size_t MOST_AT_ONCE = 3;
  bool changed = false;
  for (std::size_t slot = 0; slot < std::min(needs.size(), MOST_AT_ONCE);
       ++slot)
  {
    if (side.changes >= limit ||
        !replace(side, needs[slot].index, needs[slot].wanted, false))
      break;
    changed = true;
  }
  if (changed) ++side.windows;
}

void FastMatchModel::playMinute()
{
  // Neither side always goes first.
  const bool homeFirst = chance(0.5F);
  Side& first = homeFirst ? home : away;
  Side& second = homeFirst ? away : home;
  playAttack(first, second);
  playAttack(second, first);
  for (Side* side : {&first, &second})
  {
    playPlayers(*side);
    if (!input.medical_flags.empty()) medicalChanges(*side);
    makeChanges(*side, side == &home ? away : home);
  }
  if (sinceGoal < Goals::QUIET_MINUTES) ++sinceGoal;
  ++elapsed;
}

void FastMatchModel::playPeriod(int start, int minutes, float addedBase)
{
  using S = MatchTuning::Stoppage;
  delay = addedBase;
  added = 0;
  for (int minute = 0; minute < minutes; ++minute)
  {
    clock = start + minute;
    playMinute();
  }
  const int extra = std::clamp(static_cast<int>(delay + 0.5F),
                               S::MIN_ADDED_MINUTES, S::MAX_ADDED_MINUTES);
  for (int minute = 1; minute <= extra; ++minute)
  {
    clock = start + minutes + minute;
    added = minute;
    playMinute();
  }
}

void FastMatchModel::rest(float recovery)
{
  for (Side* side : {&home, &away})
    for (Man& man : side->men)
      if (man.on)
        man.stats.condition = std::min(1.0F, man.stats.condition + recovery);
}

std::pair<std::uint8_t, std::uint8_t> FastMatchModel::shootout()
{
  const auto takers = [](const Side& side)
  {
    std::vector<const Man*> order;
    for (const Man& man : side.men)
      if (man.on) order.push_back(&man);
    std::ranges::stable_sort(order,
                             [](const Man* left, const Man* right)
                             {
                               const bool keeper = left->zone == Zone::KEEPER;
                               if (keeper != (right->zone == Zone::KEEPER))
                                 return !keeper;
                               return left->skills[SHOOTING] >
                                      right->skills[SHOOTING];
                             });
    return order;
  };
  const std::array order = {takers(home), takers(away)};
  std::array<int, 2> scored{};
  std::array<int, 2> taken{};
  if (order[0].empty() || order[1].empty()) return {0, 0};
  const std::size_t starts = chance(0.5F) ? 0 : 1;
  constexpr int MOST_KICKS = 100;
  for (int kick = 0; kick < MOST_KICKS; ++kick)
  {
    const std::size_t side =
        (starts + static_cast<std::size_t>(kick)) % scored.size();
    const Man& taker = *order[side][static_cast<std::size_t>(taken[side]) %
                                    order[side].size()];
    const float keeper = side == 0 ? away.goalkeeping : home.goalkeeping;
    if (chance(SHOOTOUT_CONVERSION +
               (SHOOTOUT_SKILL * (taker.skills[SHOOTING] - keeper))))
      ++scored[side];
    ++taken[side];
    if (MatchRules::shootoutDecided(scored[0], taken[0], scored[1], taken[1]))
      break;
  }
  return {static_cast<std::uint8_t>(scored[0]),
          static_cast<std::uint8_t>(scored[1])};
}

void FastMatchModel::finish(Side& side, const Side& other)
{
  const int difference = side.goals - other.goals;
  for (Man& man : side.men)
  {
    const float share = man.stats.minutesPlayed / MATCH_MINUTES;
    const SkillTable& s = man.skills;
    const WorkRating& work = WORK[std::to_underlying(man.zone)];
    const float earned =
        (work.base + (work.pace * s[PACE]) + (work.passing * s[PASSING]) +
         (work.defending * s[DEFENDING]) + (work.physicality * s[PHYSICALITY]) +
         (work.vision * s[VISION])) *
            share +
        rng.normal(0.0F, work.spread * std::sqrt(share));
    const PlayerRole role = man.stats.role;
    const bool defender = role == PlayerRole::CB || role == PlayerRole::LB ||
                          role == PlayerRole::RB;
    using R = MatchTuning::Rating;
    man.stats.rating = std::clamp(
        MatchRules::computeMatchRating(man.stats, role == PlayerRole::GK,
                                       defender, difference) +
            earned,
        R::MINIMUM, R::MAXIMUM);
  }
}

TeamMatchStats FastMatchModel::totals(const Side& side, float possession)
{
  const auto count = [](int value)
  { return static_cast<std::uint16_t>(std::max(0, value)); };
  const float length = static_cast<float>(elapsed) / MATCH_MINUTES;
  const float balance = possession - 50.0F;
  TeamMatchStats stats;
  stats.shots = count(side.shots);
  stats.shots_on_target = count(side.onTarget);
  stats.saves = count(side.saves);
  stats.fouls = count(side.fouls);
  stats.yellow_cards = count(side.yellows);
  stats.red_cards = count(side.reds);
  stats.corners =
      count(poisson(expOf(Totals::CORNERS_BASE +
                          (Totals::CORNERS_PER_LOG_SHOTS *
                           logOf(static_cast<float>(side.shots) + 1.0F)) +
                          rng.normal(0.0F, Totals::CORNERS_SPREAD))));
  stats.offsides =
      count(poisson(length * expOf(Totals::OFFSIDES +
                                   rng.normal(0.0F, Totals::OFFSIDES_SPREAD))));
  const float passes =
      length * std::max(100.0F, Totals::PASSES +
                                    (Totals::PASSES_PER_POSSESSION * balance) +
                                    rng.normal(0.0F, Totals::PASSES_SPREAD));
  const float completion = std::clamp(
      Totals::COMPLETION + (Totals::COMPLETION_PER_POSSESSION * balance) +
          rng.normal(0.0F, Totals::COMPLETION_SPREAD),
      0.4F, 0.97F);
  stats.passes_attempted = count(static_cast<int>(passes));
  stats.passes_completed = count(static_cast<int>(passes * completion));
  stats.possession = possession;
  stats.expected_goals = side.expectedGoals;
  stats.set_pieces_known = true;
  stats.set_piece_shots = count(side.setPieceShots);
  stats.set_piece_goals = count(side.setPieceGoals);
  return stats;
}

void FastMatchModel::addPlayerLines(const Side& side, bool starters, float full,
                                    MatchSimulationResult& result) const
{
  const auto count = [](int value)
  { return static_cast<std::uint8_t>(std::clamp(value, 0, 255)); };
  for (const Man& man : side.men)
  {
    const PlayerMatchStats& stats = man.stats;
    if (stats.started != starters) continue;
    PlayerMatchLine line;
    line.player_id = stats.playerId;
    line.team_id = side.home ? input.home_id : input.away_id;
    line.started = stats.started;
    line.minutes = count(static_cast<int>(
        (stats.minutesPlayed * full / static_cast<float>(elapsed)) + 0.5F));
    line.goals = count(stats.goals);
    line.assists = count(stats.assists);
    line.yellow_cards = count(stats.yellowCards);
    line.red_cards = count(stats.redCards);
    line.rating = stats.rating;
    result.report.players.push_back(line);
    if (stats.minutesPlayed >= 1.0F)
      result.consequences.push_back(
          {stats.playerId, count(static_cast<int>(stats.minutesPlayed)),
           stats.condition * 100.0F, stats.injured});
  }
}

MatchSimulationResult FastMatchModel::report(std::optional<bool> winner)
{
  const auto count = [](int value)
  { return static_cast<std::uint8_t>(std::clamp(value, 0, 255)); };
  MatchSimulationResult result;
  result.home_goals = count(home.goals);
  result.away_goals = count(away.goals);
  result.extra_time = extraTime;
  result.tie_winner_home = winner;
  MatchReport& report = result.report;
  report.home_team_id = input.home_id;
  report.away_team_id = input.away_id;
  report.home_goals = result.home_goals;
  report.away_goals = result.away_goals;
  report.extra_time = extraTime;
  report.events = std::move(events);

  namespace T = Totals;
  const float possession =
      std::clamp(50.0F + (T::POSSESSION_HOME * context.homeAdvantageScale) +
                     (T::POSSESSION_MIDFIELD_SHOOTING *
                      (home.lines[1][SHOOTING] - away.lines[1][SHOOTING])) +
                     (T::POSSESSION_MIDFIELD_DEFENDING *
                      (home.lines[1][DEFENDING] - away.lines[1][DEFENDING])) +
                     (T::POSSESSION_DEFENCE_PACE *
                      (home.lines[0][PACE] - away.lines[0][PACE])) +
                     (T::POSSESSION_PER_GOAL *
                      static_cast<float>(home.goals - away.goals)) +
                     rng.normal(0.0F, T::POSSESSION_SPREAD),
                 T::MIN_POSSESSION, 100.0F - T::MIN_POSSESSION);
  report.home_stats = totals(home, possession);
  report.away_stats = totals(away, 100.0F - possession);

  finish(home, away);
  finish(away, home);
  const float full = extraTime ? 120.0F : 90.0F;
  for (const bool starters : {true, false})
  {
    for (const Side* side : {&home, &away})
      addPlayerLines(*side, starters, full, result);
  }
  return result;
}

MatchSimulationResult FastMatchModel::play()
{
  using S = MatchTuning::Stoppage;
  using F = MatchTuning::Fatigue;
  checkContext();
  drawStrictness();
  setUp(home, input.home_lineup);
  setUp(away, input.away_lineup);
  const float shared = rng.normal(0.0F, Misses::SHARED_SPREAD);
  home.missNoise = shared + rng.normal(0.0F, Misses::OWN_SPREAD);
  away.missNoise = rng.normal(0.0F, Misses::OWN_SPREAD) - shared;
  for (Side* side : {&home, &away})
    side->savedShare =
        Misses::SAVED_SHARE *
        expOf(rng.normal(0.0F, Misses::SAVED_SPREAD) -
              (0.5F * Misses::SAVED_SPREAD * Misses::SAVED_SPREAD));
  refreshRates();

  playPeriod(0, HALF_MINUTES, S::FIRST_HALF_BASE_MINUTES + FIRST_HALF_OVERRUN);
  secondHalf = true;
  playPeriod(HALF_MINUTES, HALF_MINUTES,
             S::SECOND_HALF_BASE_MINUTES + SECOND_HALF_OVERRUN);

  const MatchRules::Knockout& tie = input.knockout;
  const auto aggregate = [&]
  {
    return (home.goals + tie.homeAggregate) - (away.goals + tie.awayAggregate);
  };
  if (tie.required && aggregate() == 0 && tie.extraTime)
  {
    extraTime = true;
    rest(F::EXTRA_TIME_BREAK_RECOVERY);
    constexpr int REGULATION = 2 * HALF_MINUTES;
    playPeriod(REGULATION, EXTRA_HALF_MINUTES, S::EXTRA_TIME_BASE_MINUTES);
    rest(F::EXTRA_TIME_HALF_TIME_RECOVERY);
    playPeriod(REGULATION + EXTRA_HALF_MINUTES, EXTRA_HALF_MINUTES,
               S::EXTRA_TIME_BASE_MINUTES);
  }
  std::optional<bool> winner;
  std::optional<std::pair<std::uint8_t, std::uint8_t>> penalties;
  if (tie.required)
  {
    if (aggregate() != 0)
    {
      winner = aggregate() > 0;
    }
    else if (const auto kicks = shootout(); kicks.first != kicks.second)
    {
      penalties = kicks;
      winner = kicks.first > kicks.second;
    }
  }
  MatchSimulationResult result = report(winner);
  result.penalties = penalties;
  if (penalties)
  {
    result.report.penalties = true;
    result.report.home_penalties = penalties->first;
    result.report.away_penalties = penalties->second;
  }
  return result;
}
}  // namespace

MatchSimulationResult FastMatch::run(const MatchSimulationInput& input,
                                     const MatchContext& context,
                                     const StatsConfig& config)
{
  return FastMatchModel(input, context, config).play();
}
