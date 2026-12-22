// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "tools/match_sandbox_measure.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cmath>
#include <ctime>
#include <format>
#include <fstream>
#include <iostream>
#include <string_view>

#include "model/match_tuning.h"
#include "tools/lab_trace.h"

namespace
{
using Clock = std::chrono::steady_clock;

constexpr std::size_t TIMESTAMP_BYTES = 32;
constexpr float DEFAULT_TRACE_SECONDS = 10.0F;
/** Table columns: the swept parameter and the "by" parameter. */
constexpr std::size_t SWEEP_COLUMN = 14;
constexpr std::size_t BY_COLUMN = 12;
/** A spread is shown once it reaches 0.01 at two decimals. */
constexpr double SHOWN_SPREAD = 0.005;

std::optional<DrillParameter> findParameter(Drill& drill, std::string_view name)
{
  for (const DrillParameter& parameter : drill.parameters())
  {
    if (name == parameter.name)
    {
      return parameter;
    }
  }
  return std::nullopt;
}

bool sameName(std::string_view a, std::string_view b)
{
  if (a.size() != b.size())
  {
    return false;
  }
  for (std::size_t index = 0; index < a.size(); ++index)
  {
    if (std::tolower(static_cast<unsigned char>(a[index])) !=
        std::tolower(static_cast<unsigned char>(b[index])))
    {
      return false;
    }
  }
  return true;
}

/** The parameter whose name matches, ignoring case (its exact name). */
std::optional<DrillParameter> lookUp(Drill& drill, std::string_view name)
{
  for (const DrillParameter& parameter : drill.parameters())
  {
    if (sameName(name, parameter.name))
    {
      return parameter;
    }
  }
  return std::nullopt;
}

std::optional<float> toFloat(std::string_view text)
{
  while (!text.empty() && text.front() == ' ')
  {
    text.remove_prefix(1);
  }
  while (!text.empty() && text.back() == ' ')
  {
    text.remove_suffix(1);
  }
  float value = 0.0F;
  const auto [end, error] =
      std::from_chars(text.data(), text.data() + text.size(), value);
  if (error != std::errc() || end != text.data() + text.size())
  {
    return std::nullopt;
  }
  return value;
}

std::string csvField(std::string_view text)
{
  if (text.find_first_of(",\"\n") == std::string::npos)
  {
    return std::string(text);
  }
  std::string quoted = "\"";
  for (const char c : text)
  {
    if (c == '"')
    {
      quoted += '"';
    }
    quoted += c;
  }
  return quoted + "\"";
}

std::string timestamp()
{
  const std::time_t now = std::chrono::system_clock::to_time_t(
      std::chrono::floor<std::chrono::seconds>(
          std::chrono::system_clock::now()));
  std::tm local{};
#if defined(_WIN32)
  localtime_s(&local, &now);
#else
  localtime_r(&now, &local);
#endif
  std::array<char, TIMESTAMP_BYTES> text{};
  std::strftime(text.data(), text.size(), "%Y-%m-%d %H%M%S", &local);
  return text.data();
}

/** The CSV cell of one metric in a run; empty if it did not report it. */
std::string metricCells(const MeasureRun& run, std::string_view name)
{
  std::string cell;
  for (const DrillMetric& metric : run.metrics)
  {
    if (metric.name == name)
    {
      cell += std::format("{:.4f}", metric.value);
    }
  }
  return cell;
}
}  // namespace

std::vector<float> headlessChoices(const DrillParameter& parameter)
{
  std::vector<float> values;
  for (std::size_t index = 0; index < parameter.choices.size(); ++index)
  {
    if (std::string_view(parameter.choices[index]) != "You")
    {
      values.push_back(static_cast<float>(index));
    }
  }
  return values;
}

std::vector<float> spreadValues(float from, float to, int count, bool integer)
{
  std::vector<float> values;
  count = std::max(1, count);
  for (int index = 0; index < count; ++index)
  {
    float value = count == 1 ? from
                             : from + ((to - from) * static_cast<float>(index) /
                                       static_cast<float>(count - 1));
    if (integer)
    {
      value = std::round(value);
    }
    if (values.empty() || values.back() != value)
    {
      values.push_back(value);
    }
  }
  return values;
}

std::optional<MeasureAxis> parseMeasureAxis(Drill& drill,
                                            const std::string& text,
                                            std::string& error)
{
  const std::size_t equals = text.find('=');
  const std::string name = text.substr(0, equals);
  const auto parameter = lookUp(drill, name);
  if (!parameter)
  {
    error = std::format("{} has no setting \"{}\"", drill.name(), name);
    return std::nullopt;
  }
  MeasureAxis axis{.parameter = parameter->name, .values = {}};
  if (equals == std::string::npos)
  {
    if (parameter->choices.empty())
    {
      error = std::format(R"(give values for "{}", e.g. "{}=40:90:6")",
                          parameter->name, parameter->name);
      return std::nullopt;
    }
    axis.values = headlessChoices(*parameter);
    return axis;
  }
  const std::string values = text.substr(equals + 1);
  if (values.contains(':'))
  {
    // from:to:count
    std::vector<float> parts;
    std::size_t start = 0;
    while (start <= values.size())
    {
      const std::size_t end = std::min(values.find(':', start), values.size());
      const auto value =
          toFloat(std::string_view(values).substr(start, end - start));
      if (!value.has_value())
      {
        break;
      }
      parts.push_back(*value);
      start = end + 1;
    }
    if (parts.size() != 3 || parts[2] < 1.0F)
    {
      error = std::format("\"{}\": expected from:to:count", values);
      return std::nullopt;
    }
    axis.values =
        spreadValues(parts[0], parts[1], static_cast<int>(parts[2]),
                     parameter->integer || !parameter->choices.empty());
    return axis;
  }
  std::size_t start = 0;
  while (start <= values.size())
  {
    const std::size_t end = std::min(values.find(',', start), values.size());
    const auto value =
        toFloat(std::string_view(values).substr(start, end - start));
    if (!value.has_value())
    {
      error = std::format("\"{}\": expected numbers", values);
      return std::nullopt;
    }
    axis.values.push_back(*value);
    start = end + 1;
  }
  return axis;
}

std::filesystem::path measureFolder()
{
  std::filesystem::path base = std::filesystem::current_path();
  if (const char* documents = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS))
  {
    base = std::filesystem::path(documents);
  }
  return base / "Player12 drill results";
}

std::filesystem::path measurePath(const std::string& drill,
                                  const std::string& sweep)
{
  // Names may hold characters a file name cannot ("Least turn (°)" is fine,
  // a slash is not).
  std::string name = std::format("{} by {} {}.csv", drill, sweep, timestamp());
  std::ranges::replace_if(
      name, [](char c) { return std::string_view(R"(/\:*?"<>|)").contains(c); },
      '-');
  return measureFolder() / name;
}

// --- DrillMeasure ------------------------------------------------------------

/** Nobody plays a headless run: "You" becomes the AI. */
void DrillMeasure::keepHeadless()
{
  const auto who = findParameter(drill, "Who runs");
  if (!who)
  {
    return;
  }
  const std::vector<float> allowed = headlessChoices(*who);
  const auto headless = [&](float value)
  { return std::ranges::find(allowed, value) != allowed.end(); };
  const bool onAxis = setup.sweep.parameter == "Who runs" ||
                      (setup.by && setup.by->parameter == "Who runs");
  if (const float path = setup.fixed.contains("Who runs")
                             ? setup.fixed.at("Who runs")
                             : saved.at("Who runs");
      !onAxis && !allowed.empty() && !headless(path))
  {
    setup.fixed["Who runs"] = allowed.front();
    notes.emplace_back("\"You\" can't run headless: measured with the AI.");
  }
  for (MeasureAxis* axis : {&setup.sweep, setup.by ? &*setup.by : nullptr})
  {
    if ((axis != nullptr) && axis->parameter == "Who runs")
    {
      std::erase_if(axis->values,
                    [&headless](float value) { return !headless(value); });
    }
  }
}

DrillMeasure::DrillMeasure(Drill& drill_ref, const StatsConfig& config_ref,
                           MeasureSpec spec)
    : drill(drill_ref),
      config(config_ref),
      setup(std::move(spec)),
      savedSeed(drill.seed)
{
  for (const DrillParameter& parameter : drill.parameters())
  {
    if (parameter.value == nullptr)
    {
      continue;
    }
    saved[parameter.name] = *parameter.value;
    if (!parameter.choices.empty())
    {
      choiceNames[parameter.name].assign(parameter.choices.begin(),
                                         parameter.choices.end());
    }
  }
  const auto known = [&](const std::string& name)
  { return saved.contains(name); };
  if (!known(setup.sweep.parameter))
  {
    notes.push_back(
        std::format("Unknown setting \"{}\".", setup.sweep.parameter));
  }
  if (setup.by && !known(setup.by->parameter))
  {
    notes.push_back(
        std::format("Unknown setting \"{}\".", setup.by->parameter));
  }
  keepHeadless();
  setup.repeats = std::max(1, setup.repeats);
  const std::size_t groups = setup.by ? setup.by->values.size() : 1;
  const bool unknown = std::ranges::any_of(
      notes, [](std::string_view note) { return note.starts_with("Unknown"); });
  total = unknown ? 0
                  : groups * setup.sweep.values.size() *
                        static_cast<std::size_t>(setup.repeats);
}

DrillMeasure::~DrillMeasure() { restore(); }

void DrillMeasure::restore()
{
  if (restored)
  {
    return;
  }
  restored = true;
  for (const DrillParameter& parameter : drill.parameters())
  {
    if ((parameter.value != nullptr) && saved.contains(parameter.name))
    {
      *parameter.value = saved.at(parameter.name);
    }
  }
  drill.seed = savedSeed;
}

void DrillMeasure::apply(std::size_t index)
{
  const auto repeats = static_cast<std::size_t>(setup.repeats);
  const std::size_t xs = setup.sweep.values.size();
  const std::size_t repeat = index % repeats;
  const std::size_t x = index / repeats % xs;
  const std::size_t group = index / repeats / xs;
  auto values = saved;
  for (const auto& [name, value] : setup.fixed)
  {
    values[name] = value;
  }
  values[setup.sweep.parameter] = setup.sweep.values[x];
  if (setup.by)
  {
    values[setup.by->parameter] = setup.by->values[group];
  }
  for (const DrillParameter& parameter : drill.parameters())
  {
    if ((parameter.value != nullptr) && values.contains(parameter.name))
    {
      *parameter.value = values.at(parameter.name);
    }
  }
  drill.seed = setup.firstSeed + static_cast<std::uint32_t>(repeat);
  MeasureRun run;
  run.x = setup.sweep.values[x];
  run.by = setup.by ? setup.by->values[group] : 0.0F;
  run.seed = drill.seed;
  results.push_back(run);
}

bool DrillMeasure::work(double budgetSeconds)
{
  const auto start = Clock::now();
  while (next < total)
  {
    restored = false;
    apply(next);
    {
      DrillRun run(drill, config, false);
      while (run.step())
      {
        // Each step advances the run; nothing else to do until it ends.
      }
      results.back().metrics = drill.metrics();
    }
    for (const DrillMetric& metric : results.back().metrics)
    {
      if (std::ranges::find(names, metric.name) == names.end())
      {
        names.push_back(metric.name);
      }
    }
    ++next;
    if (std::chrono::duration<double>(Clock::now() - start).count() >=
        budgetSeconds)
    {
      break;
    }
  }
  elapsed += std::chrono::duration<double>(Clock::now() - start).count();
  if (next >= total)
  {
    restore();
  }
  return next < total;
}

void DrillMeasure::stop()
{
  total = next;
  restore();
}

std::vector<MeasurePoint> DrillMeasure::points() const
{
  std::vector<MeasurePoint> out;
  std::map<std::pair<float, float>, std::size_t> index;
  std::map<std::size_t, std::map<std::string, std::vector<double>>> samples;
  for (const MeasureRun& run : results)
  {
    const auto key = std::pair{run.by, run.x};
    auto found = index.find(key);
    if (found == index.end())
    {
      found = index.emplace(key, out.size()).first;
      out.push_back(
          {.x = run.x, .by = run.by, .runs = 0, .completed = 0, .stats = {}});
    }
    MeasurePoint& point = out[found->second];
    ++point.runs;
    if (!run.metrics.empty())
    {
      ++point.completed;
    }
    for (const DrillMetric& metric : run.metrics)
    {
      samples[found->second][metric.name].push_back(metric.value);
    }
  }
  for (auto& [at, metrics] : samples)
  {
    for (auto& [name, values] : metrics)
    {
      MeasureStat stat;
      stat.count = static_cast<int>(values.size());
      double sum = 0.0;
      for (const double value : values)
      {
        sum += value;
      }
      stat.mean = sum / static_cast<double>(values.size());
      double squares = 0.0;
      for (const double value : values)
      {
        squares += (value - stat.mean) * (value - stat.mean);
      }
      stat.sd =
          values.size() > 1
              ? std::sqrt(squares / static_cast<double>(values.size() - 1))
              : 0.0;
      stat.min = *std::ranges::min_element(values);
      stat.max = *std::ranges::max_element(values);
      out[at].stats[name] = stat;
    }
  }
  return out;
}

std::string DrillMeasure::valueText(const std::string& parameter,
                                    float value) const
{
  if (const auto names_ = choiceNames.find(parameter);
      names_ != choiceNames.end())
  {
    const auto choice = static_cast<std::size_t>(value);
    if (choice < names_->second.size())
    {
      return names_->second[choice];
    }
  }
  return std::format("{:g}", value);
}

std::string DrillMeasure::csv() const
{
  std::string text = csvField(setup.sweep.parameter);
  if (setup.by)
  {
    text += "," + csvField(setup.by->parameter);
  }
  text += ",Seed,Completed";
  for (const std::string& name : names)
  {
    text += "," + csvField(name);
  }
  text += "\n";
  for (const MeasureRun& run : results)
  {
    text += csvField(valueText(setup.sweep.parameter, run.x));
    if (setup.by)
    {
      text += "," + csvField(valueText(setup.by->parameter, run.by));
    }
    text += std::format(",{},{}", run.seed, run.metrics.empty() ? 0 : 1);
    for (const std::string& name : names)
    {
      text += ",";
      text += metricCells(run, name);
    }
    text += "\n";
  }
  return text;
}

// --- Command line ------------------------------------------------------------

namespace
{
/** The command line's measure: the spec, a preset, and where output goes. */
struct MeasureCommand
{
  MeasureSpec spec;
  std::optional<std::filesystem::path> csvPath;
  bool csvAuto = false;
  std::optional<std::string> presetName;
  std::optional<std::filesystem::path> tracePath;
  float traceSeconds = DEFAULT_TRACE_SECONDS;
};

/** How reading one option went. */
struct MeasureOptionRead
{
  /** Stop reading (the error, if any, is already set). */
  bool stop = false;
  /** It used the value after it. */
  bool usedValue = true;
};

/** --set NAME=VALUE: a setting held at a value. */
MeasureOptionRead fixMeasureSetting(Drill& drill, const std::string& value,
                                    MeasureSpec& spec, std::string& error)
{
  const std::size_t equals = value.find('=');
  const auto parameter =
      lookUp(drill, std::string_view(value).substr(0, equals));
  const auto number = equals == std::string::npos
                          ? std::nullopt
                          : toFloat(std::string_view(value).substr(equals + 1));
  if (!parameter || !number.has_value())
  {
    error = std::format("--set \"{}\": expected Setting=value", value);
    return {.stop = true};
  }
  spec.fixed[parameter->name] = *number;
  return {};
}

/** The options that only set a value. */
bool readMeasureValue(std::string_view argument, MeasureCommand& command,
                      const std::string& value)
{
  if (argument == "--repeats")
  {
    command.spec.repeats = static_cast<int>(toFloat(value).value_or(1.0F));
  }
  else if (argument == "--preset")
  {
    command.presetName = value;
  }
  else if (argument == "--seed")
  {
    command.spec.firstSeed =
        static_cast<std::uint32_t>(toFloat(value).value_or(1.0F));
  }
  else if (argument == "--trace")
  {
    command.tracePath = value;
  }
  else if (argument == "--seconds")
  {
    command.traceSeconds = toFloat(value).value_or(command.traceSeconds);
  }
  else
  {
    return false;
  }
  return true;
}

/** One option of the measure's command line. */
MeasureOptionRead readMeasureOption(Drill& drill, const std::string& argument,
                                    const std::string* value,
                                    MeasureCommand& command, std::string& error)
{
  if (value != nullptr && argument == "--sweep")
  {
    const auto axis = parseMeasureAxis(drill, *value, error);
    if (!axis)
    {
      return {.stop = true};
    }
    command.spec.sweep = *axis;
    return {};
  }
  if (value != nullptr && argument == "--by")
  {
    command.spec.by = parseMeasureAxis(drill, *value, error);
    return {.stop = !command.spec.by};
  }
  if (value != nullptr && argument == "--set")
  {
    return fixMeasureSetting(drill, *value, command.spec, error);
  }
  if (value != nullptr && readMeasureValue(argument, command, *value))
  {
    return {};
  }
  if (argument == "--csv")
  {
    if (value != nullptr && !value->starts_with("--"))
    {
      command.csvPath = *value;
      return {};
    }
    command.csvAuto = true;
    return {.stop = false, .usedValue = false};
  }
  error = std::format("unknown option \"{}\"", argument);
  return {.stop = true};
}

/** Reads every option into `command`, stopping at the first error. */
void readMeasureOptions(Drill& drill, const std::vector<std::string>& arguments,
                        MeasureCommand& command, std::string& error)
{
  std::size_t index = 0;
  while (index < arguments.size())
  {
    const std::string* value =
        index + 1 < arguments.size() ? &arguments.at(index + 1) : nullptr;
    const MeasureOptionRead read =
        readMeasureOption(drill, arguments.at(index), value, command, error);
    if (read.stop)
    {
      return;
    }
    index += read.usedValue ? 2 : 1;
  }
}

/** A preset fills in settings; any --set (whatever its place) wins over it. */
void applyPreset(const Drill& drill, const std::string& presetName,
                 MeasureSpec& spec, std::string& error)
{
  const auto list = drill.presets();
  const auto found = std::ranges::find(list, presetName, &DrillPreset::name);
  if (found == list.end())
  {
    error = std::format("no preset \"{}\"; presets:", presetName);
    for (const DrillPreset& preset : list)
    {
      error += " \"" + preset.name + '"';
    }
    return;
  }
  for (const auto& [name, value] : found->settings)
  {
    spec.fixed.try_emplace(name, value);
  }
}

/** --trace: one run (the preset, --set, --seed), every player and the ball
 * every fixed step for --seconds, instead of a sweep (lab_trace.h). */
int runMeasureTrace(Drill& drill, const StatsConfig& config,
                    const MeasureCommand& command,
                    const std::filesystem::path& tracePath)
{
  const MeasureSpec& spec = command.spec;
  for (const DrillParameter& parameter : drill.parameters())
  {
    if ((parameter.value != nullptr) && spec.fixed.contains(parameter.name))
    {
      *parameter.value = spec.fixed.at(parameter.name);
    }
  }
  drill.seed = spec.firstSeed;
  const auto ticks = static_cast<int>(std::lround(
      command.traceSeconds / MatchTuning::Timing::FIXED_STEP_SECONDS));
  std::ofstream out(tracePath, std::ios::binary);
  if (!out)
  {
    std::cerr << "Measure: cannot write " << tracePath.string() << '\n';
    return 2;
  }
  Lab::writeTraceHeader(out);
  DrillRun run(drill, config, false);
  Lab::writeTraceRows(out, "d", 0, run.engine());
  for (int tick = 1; tick <= ticks; ++tick)
  {
    const bool going = run.step();
    Lab::writeTraceRows(out, "d", tick, run.engine());
    if (!going)
    {
      break;
    }
  }
  std::cout << std::format("{}: trace written to {}\n", drill.name(),
                           tracePath.string());
  // The run's report, as the sandbox shows it.
  for (const std::string& line : drill.report())
  {
    std::cout << "  " << line << '\n';
  }
  return out ? 0 : 2;
}

/** The table's header: the swept settings, done, then every metric. */
std::string measureHeader(const MeasureSpec& spec,
                          const std::vector<std::string>& names)
{
  std::string header = std::format(
      "{:>{}}", spec.sweep.parameter.substr(0, SWEEP_COLUMN), SWEEP_COLUMN);
  if (spec.by)
  {
    header += std::format("  {:>{}}", spec.by->parameter.substr(0, BY_COLUMN),
                          BY_COLUMN);
  }
  header += "   done";
  for (const std::string& name : names)
  {
    header += std::format("  {}", name);
  }
  return header;
}

/** One metric at one point: mean (± spread), or "-" if none. */
std::string measureCell(const MeasurePoint& point, const std::string& name)
{
  const auto found = point.stats.find(name);
  if (found == point.stats.end())
  {
    return "-";
  }
  return found->second.count > 1 && found->second.sd >= SHOWN_SPREAD
             ? std::format("{:.2f}±{:.2f}", found->second.mean,
                           found->second.sd)
             : std::format("{:.2f}", found->second.mean);
}

/** One point's row: its settings, runs done, then every metric. */
std::string measureRow(const DrillMeasure& measure, const MeasureSpec& spec,
                       const MeasurePoint& point,
                       const std::vector<std::string>& names)
{
  std::string row = std::format(
      "{:>{}}", measure.valueText(spec.sweep.parameter, point.x), SWEEP_COLUMN);
  if (spec.by)
  {
    row += std::format(
        "  {:>{}}", measure.valueText(spec.by->parameter, point.by), BY_COLUMN);
  }
  row += std::format("  {:>2}/{:<2}", point.completed, point.runs);
  for (const std::string& name : names)
  {
    row += std::format("  {:>{}}", measureCell(point, name), name.size());
  }
  return row;
}

/** Writes the runs to the CSV asked for; false if it could not. */
bool writeMeasureCsv(const DrillMeasure& measure,
                     const std::filesystem::path& path)
{
  std::error_code ignored;
  if (path.has_parent_path())
  {
    std::filesystem::create_directories(path.parent_path(), ignored);
  }
  std::ofstream file(path, std::ios::binary);
  file << measure.csv();
  if (!file)
  {
    std::cerr << "Could not write " << path.string() << '\n';
    return false;
  }
  std::cout << "\nRuns written to " << path.string() << '\n';
  return true;
}

/** The drill of that name, if there is one. */
Drill* drillNamed(const std::vector<std::unique_ptr<Drill>>& drills,
                  const std::string& drillName)
{
  Drill* drill = nullptr;
  for (const auto& candidate : drills)
  {
    if (sameName(candidate->name(), drillName))
    {
      drill = candidate.get();
    }
  }
  return drill;
}

/** The error, then the drill's settings, for the command line's user. */
void reportMeasureError(Drill& drill, const std::string& error)
{
  std::cerr << "Measure: " << error << "\nSettings of " << drill.name() << ":";
  for (const DrillParameter& parameter : drill.parameters())
  {
    std::cerr << " \"" << parameter.name << '"';
  }
  std::cerr << '\n';
}

/** Runs the sweep and prints its table; the exit code. */
int runMeasureSweep(Drill& drill, const StatsConfig& config,
                    const MeasureCommand& command)
{
  const MeasureSpec& spec = command.spec;
  DrillMeasure measure(drill, config, spec);
  for (const std::string& note : measure.warnings())
  {
    std::cout << note << '\n';
  }
  if (measure.runsTotal() == 0)
  {
    return 2;
  }
  std::cout << std::format(
      "{}: {} runs ({} by {}{}, {} repeat{})\n", drill.name(),
      measure.runsTotal(), spec.sweep.parameter,
      measure.spec().sweep.values.size(),
      spec.by ? std::format(", for each {}", spec.by->parameter)
              : std::string(),
      spec.repeats, spec.repeats == 1 ? "" : "s");
  while (measure.work(1.0))
  {
    std::cerr << std::format("  {} / {}\r", measure.runsDone(),
                             measure.runsTotal());
  }
  std::cout << std::format("Done in {:.2f} s.\n\n", measure.seconds());

  // Table: one row per point, mean (± spread) of every metric.
  const auto& names = measure.metricNames();
  std::cout << measureHeader(spec, names) << '\n';
  for (const MeasurePoint& point : measure.points())
  {
    std::cout << measureRow(measure, spec, point, names) << '\n';
  }
  std::optional<std::filesystem::path> csvPath = command.csvPath;
  if (command.csvAuto)
  {
    csvPath = measurePath(drill.name(), spec.sweep.parameter);
  }
  if (csvPath && !writeMeasureCsv(measure, *csvPath))
  {
    return 1;
  }
  return 0;
}
}  // namespace

int runMeasureCommand(const StatsConfig& config, const std::string& drillName,
                      const std::vector<std::string>& arguments)
{
  auto drills = makeDrills();
  Drill* drill = drillNamed(drills, drillName);
  if (drill == nullptr)
  {
    std::cerr << "No drill \"" << drillName << "\". Drills:";
    for (const auto& candidate : drills)
    {
      std::cerr << " \"" << candidate->name() << '"';
    }
    std::cerr << '\n';
    return 2;
  }
  MeasureCommand command;
  std::string error;
  readMeasureOptions(*drill, arguments, command, error);
  if (error.empty() && command.presetName)
  {
    applyPreset(*drill, *command.presetName, command.spec, error);
  }
  if (error.empty() && command.tracePath)
  {
    return runMeasureTrace(*drill, config, command, *command.tracePath);
  }
  if (error.empty() && command.spec.sweep.values.empty())
  {
    error = "--sweep is required, e.g. --sweep \"Pace=40:95:12\"";
  }
  if (!error.empty())
  {
    reportMeasureError(*drill, error);
    return 2;
  }
  return runMeasureSweep(*drill, config, command);
}
