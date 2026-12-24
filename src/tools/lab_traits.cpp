// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "tools/lab_traits.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "global/thread_pool.h"
#include "model/match_engine.h"
#include "tools/lab_runner.h"

namespace Lab
{
namespace
{
/** Steps between two looks at where the players are. */
constexpr int POSITION_INTERVAL_STEPS = 50;

/** What is compared, per match and for the side with the trait. */
enum class Measure : std::uint8_t
{
  Shots,
  LongShots,
  XgPerShot,
  Goals,
  Conceded,
  Passes,
  PassCompletion,
  KeyPasses,
  TakeOns,
  Tackles,
  Fouls,
  Cards,
  Depth,
  Width,
  COUNT
};
constexpr auto MEASURES =
    static_cast<std::size_t>(std::to_underlying(Measure::COUNT));
constexpr std::array<std::string_view, MEASURES> NAMES = {
    "shots",  "long shots", "xG/shot", "goals",       "conceded",
    "passes", "pass %",     "key p.",  "take-ons",    "tackles",
    "fouls",  "cards",      "depth m", "off-centre m"};
/** Shown as a difference in their own unit instead of a percentage. */
constexpr bool absolute(Measure measure)
{
  return measure == Measure::PassCompletion || measure == Measure::Depth ||
         measure == Measure::Width;
}

using Row = std::array<double, MEASURES>;

double& at(Row& row, Measure measure)
{
  return row[static_cast<std::size_t>(std::to_underlying(measure))];
}

/** Whether the averages of the players' places count him: the players the
 * trait suits, in the matches without it too. */
bool counts(const MatchPlayer& player, bool home, PlayerHabit habit)
{
  return player.player != nullptr && player.onPitch &&
         player.isHomeTeam == home && !player.isGoalkeeper &&
         HabitModel::suits(player.player->getRole(), habit);
}

/** One match seen from the side that has the trait (or would have). */
class Watch
{
 public:
  Watch(bool home, PlayerHabit habit) : home_side(home), trait(habit) {}

  void look(const MatchEngine& engine)
  {
    if (++steps % POSITION_INTERVAL_STEPS != 0) return;
    const MatchPitch& pitch = engine.getPitch();
    for (const MatchPlayer& player : engine.getPlayers())
    {
      if (!counts(player, home_side, trait)) continue;
      depth +=
          static_cast<double>(pitch.length) -
          static_cast<double>(pitch.toGoalLine(player.position, home_side));
      width += std::abs(static_cast<double>(player.position.y) -
                        static_cast<double>(pitch.width) / 2.0);
      ++looks;
    }
  }

  Row result(const MatchEngine& engine) const
  {
    using enum Measure;
    Row row{};
    double xg = 0.0;
    double completed = 0.0;
    for (const PlayerMatchStats& entry : engine.getPlayerStats())
    {
      if (entry.isHomeTeam != home_side) continue;
      at(row, Shots) += entry.shots;
      xg += static_cast<double>(entry.expectedGoals);
      at(row, Passes) += entry.passesAttempted;
      completed += entry.passesCompleted;
      at(row, KeyPasses) += entry.keyPasses;
      at(row, Tackles) += entry.tacklesAttempted;
      at(row, Fouls) += entry.foulsCommitted;
      at(row, Cards) += entry.yellowCards + entry.redCards;
    }
    const MatchPitch& pitch = engine.getPitch();
    for (const MatchEvent& event : engine.getEvents())
    {
      if (event.type == MatchEventType::SHOT && event.isHomeTeam == home_side &&
          pitch.toGoalLine(event.position, home_side) >=
              HabitEffects::LONG_SHOT_METRES)
        at(row, LongShots) += 1.0;
    }
    const MatchStats& stats = engine.getStats();
    at(row, TakeOns) = home_side ? stats.homeTakeOns : stats.awayTakeOns;
    at(row, Goals) = home_side ? engine.getHomeScore() : engine.getAwayScore();
    at(row, Conceded) =
        home_side ? engine.getAwayScore() : engine.getHomeScore();
    at(row, XgPerShot) = xg / std::max(1.0, at(row, Shots));
    at(row, PassCompletion) =
        100.0 * completed / std::max(1.0, at(row, Passes));
    at(row, Depth) = depth / static_cast<double>(std::max(looks, 1));
    at(row, Width) = width / static_cast<double>(std::max(looks, 1));
    return row;
  }

 private:
  bool home_side;
  PlayerHabit trait;
  int steps = 0;
  int looks = 0;
  double depth = 0.0;
  double width = 0.0;
};

/** The engine career matches are played with (MatchEngine's own defaults),
 * not the lab's: the traits are tuned for the game. */
void useGameEngine(MatchJob& job)
{
  for (TeamSetup* side : {&job.home, &job.away})
  {
    side->brain = BrainId::AARDVARK;
    side->body = BodyId::AARDVARK;
    side->manager = ManagerId::AARDVARK;
  }
  job.handshake = HandshakeId::AARDVARK;
  job.referee = RefereeId::AARDVARK;
  job.ballPhysics = BallPhysicsId::AARDVARK;
  job.outOfPlay = OutOfPlayId::AARDVARK;
  job.possession = PossessionId::AARDVARK;
}

/** The change of one measure over the paired matches, for the table. */
std::string change(std::span<const Row> without, std::span<const Row> with,
                   Measure measure)
{
  const auto column = static_cast<std::size_t>(std::to_underlying(measure));
  double base = 0.0;
  double sum = 0.0;
  double squares = 0.0;
  for (std::size_t index = 0; index < with.size(); ++index)
  {
    const double difference = with[index][column] - without[index][column];
    base += without[index][column];
    sum += difference;
    squares += difference * difference;
  }
  const auto count = static_cast<double>(with.size());
  const double mean = sum / count;
  const double error = std::sqrt(std::max(0.0, squares / count - mean * mean) /
                                 std::max(1.0, count - 1.0));
  const bool clear = std::abs(mean) > tQuantile975(with.size() - 1) * error;
  const std::string_view mark = clear ? "*" : "";
  if (absolute(measure)) return std::format("{:+.1f}{}", mean, mark);
  if (base <= 0.0) return "-";
  return std::format("{:+.0f}%{}", 100.0 * sum / base, mark);
}
/** The traits asked for, or all of them. */
std::vector<PlayerHabit> testedHabits(const TraitOptions& options)
{
  std::vector<PlayerHabit> habits = options.habits;
  if (habits.empty())
  {
    for (std::size_t index = 0; index < PLAYER_HABIT_COUNT; ++index)
      habits.push_back(static_cast<PlayerHabit>(index));
  }
  return habits;
}
}  // namespace

TextTable traitTable(
    const TraitOptions& options, const StatsConfig& config,
    const std::function<void(std::size_t, std::size_t)>& progress)
{
  const std::vector<PlayerHabit> habits = testedHabits(options);
  const auto matches = static_cast<std::size_t>(std::max(options.matches, 2));
  // Matches without a trait come first; the places of the wide players are
  // only comparable with those of the wide players, so they get their own.
  constexpr std::array REFERENCES = {PlayerHabit::ShootsFromDistance,
                                     PlayerHabit::CutsInside};
  const std::size_t sets = REFERENCES.size() + habits.size();
  std::vector<Row> rows(sets * matches);
  const auto play = [&](std::size_t job_index)
  {
    const std::size_t set = job_index / matches;
    const std::size_t index = job_index % matches;
    const bool reference = set < REFERENCES.size();
    const PlayerHabit habit =
        reference ? REFERENCES[set] : habits[set - REFERENCES.size()];
    const bool home = index % 2 == 0;
    MatchJob job;
    job.seed = matchSeed(options.seed, index);
    job.home.rating = options.rating;
    job.away.rating = options.rating;
    useGameEngine(job);
    if (!reference) (home ? job.home : job.away).habits.add(habit);
    Watch watch(home, habit);
    observeMatch(job, config,
                 [&watch, &rows, job_index](const MatchEngine& engine)
                 {
                   watch.look(engine);
                   if (engine.getState() == MatchState::FULL_TIME)
                     rows[job_index] = watch.result(engine);
                 });
  };
  ThreadPool pool(std::max(options.threads, 1U) - 1U);
  constexpr std::size_t CHUNK = 64;
  for (std::size_t begin = 0; begin < rows.size(); begin += CHUNK)
  {
    const std::size_t size = std::min(CHUNK, rows.size() - begin);
    pool.parallelFor(
        size, [&play, begin](std::size_t offset) { play(begin + offset); });
    if (progress) progress(begin + size, rows.size());
  }

  const auto set = [&](std::size_t index)
  { return std::span<const Row>(rows).subspan(index * matches, matches); };
  TextTable table;
  table.title = std::format(
      "Change of the side whose players have the trait ({} matches each)",
      matches);
  table.header.emplace_back("trait");
  for (const std::string_view name : NAMES) table.header.emplace_back(name);
  std::vector<std::string> plain{"(none, per match)"};
  for (std::size_t column = 0; column < MEASURES; ++column)
  {
    double sum = 0.0;
    for (const Row& row : set(0)) sum += row[column];
    plain.push_back(std::format("{:.2f}", sum / static_cast<double>(matches)));
  }
  table.rows.push_back(std::move(plain));
  for (std::size_t index = 0; index < habits.size(); ++index)
  {
    const bool wide = !HabitModel::suits(PlayerRole::CM, habits[index]);
    std::vector<std::string> row{HabitModel::nameKey(habits[index])};
    for (std::size_t column = 0; column < MEASURES; ++column)
      row.push_back(change(set(wide ? 1 : 0), set(REFERENCES.size() + index),
                           static_cast<Measure>(column)));
    table.rows.push_back(std::move(row));
  }
  return table;
}
}  // namespace Lab
