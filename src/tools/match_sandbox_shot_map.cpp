// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "tools/match_sandbox_shot_map.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <format>
#include <fstream>
#include <iostream>
#include <map>
#include <numbers>
#include <optional>
#include <string_view>
#include <utility>

#include "controller/game_controller.h"
#include "global/paths.h"
#include "gui/gui_view.h"
#include "gui/widgets/text.h"
#include "gui/widgets/theme.h"
#include "model/match_tuning.h"
#include "tools/match_sandbox_page_ui.h"

namespace
{
constexpr const char* LINE = "Out from goal line (m)";
constexpr const char* SIDE = "Off centre (m)";

constexpr double WORK_PER_FRAME_SECONDS = 0.012;
constexpr double PERCENT_SCALE = 100.0;
/** Edges of the calibration bins (engine xG). */
constexpr std::array<double, 10> BIN_EDGES{0.0, 0.02, 0.05, 0.1, 0.15,
                                           0.2, 0.3,  0.4,  0.6, 1.0};
/** Most shots drawn in the choice-mode scatter. */
constexpr std::size_t MAX_SCATTER = 3000;
/** A grid of one row or column still spaces its cells this far (m). */
constexpr float SINGLE_CELL_STEP_METRES = 3.0F;
/** Flag metrics (shot, goal, on target, shooter) count as set above half. */
constexpr double FLAG_SET = 0.5;
constexpr float FLAG_SET_F = 0.5F;
/** The grid controls' limits (m, cells, runs). */
constexpr float MAX_NEAREST_METRES = 40.0F;
constexpr float MAX_FURTHEST_METRES = 45.0F;
constexpr float MAX_SIDE_METRES = 30.0F;
constexpr int MAX_GRID_CELLS = 25;
constexpr int MAX_RUNS_PER_SPOT = 500;
/** Layout (scaled pixels). */
constexpr float PROGRESS_HEIGHT = 8.0F;
constexpr float TWO_COLUMN_SETTINGS_WIDTH = 360.0F;
constexpr float VIEW_COMBO_WIDTH = 440.0F;
constexpr float MIN_MAP_HEIGHT = 220.0F;
constexpr float MAP_CARD_CHROME = 54.0F;
/** The map: centred, cell labels need this much room (pixels), shot dots. */
constexpr float CENTRE = 0.5F;
constexpr float CELL_TEXT_ROOM = 2.0F;
constexpr float SPOT_DOT_RADIUS = 2.0F;
constexpr float SHOT_DOT_RADIUS = 1.6F;
/** A cell's shots count as moved once their mean is this far off (m). */
constexpr double MOVED_SHOT_METRES = 0.3;
/** Markings: the Laws' 9.15 m arc, the goal drawn this deep. */
constexpr float CIRCLE_RADIUS_METRES = 9.15F;
constexpr float GOAL_DRAWN_DEPTH_METRES = 1.2F;
constexpr float QUARTER_TURN = std::numbers::pi_v<float> / 2.0F;
constexpr int ARC_SEGMENTS = 24;

enum class View : std::uint8_t
{
  CONVERSION,
  ENGINE_XG,
  DIFFERENCE,
  ON_TARGET,
  SHOT_TAKEN
};
constexpr int VIEW_COUNT = 5;
constexpr std::array<const char*, VIEW_COUNT> VIEW_NAMES{
    "Conversion (goals per shot)", "Engine xG (mean per shot)",
    "Conversion minus xG", "On target (per shot)",
    "Shot taken (per run; choice mode)"};

double metricOf(const MeasureRun& run, std::string_view name, double fallback)
{
  for (const DrillMetric& metric : run.metrics)
  {
    if (metric.name == name)
    {
      return metric.value;
    }
  }
  return fallback;
}

std::optional<double> cellValue(const ShotMapCell& cell, View view)
{
  using enum View;
  if (view == SHOT_TAKEN)
  {
    return cell.runs > 0
               ? std::optional(static_cast<double>(cell.shots) / cell.runs)
               : std::nullopt;
  }
  if (cell.shots == 0)
  {
    return std::nullopt;
  }
  const double conversion = static_cast<double>(cell.goals) / cell.shots;
  const double xg = cell.xg / cell.shots;
  switch (view)
  {
    case CONVERSION:
      return conversion;
    case ENGINE_XG:
      return xg;
    case DIFFERENCE:
      return conversion - xg;
    case ON_TARGET:
      return static_cast<double>(cell.onTarget) / cell.shots;
    default:
      return std::nullopt;
  }
}

/** Sequential scale (dark blue, teal, yellow) for 0..1, or diverging
 * (blue below zero, red above) for the difference. */
ImU32 heatColour(double value, bool diverging)
{
  if (diverging)
  {
    constexpr double FULL_DIFFERENCE = 0.3;
    constexpr int NEUTRAL_CHANNEL = 235;
    constexpr int COOL_RED_OFFSET = 185;
    constexpr int COOL_GREEN_OFFSET = 105;
    constexpr int WARM_CHANNEL_OFFSET = 175;
    constexpr int DIFFERENCE_ALPHA = 220;
    const auto t =
        static_cast<float>(std::clamp(value / FULL_DIFFERENCE, -1.0, 1.0));
    if (t < 0.0F)
    {
      return IM_COL32(
          static_cast<int>(NEUTRAL_CHANNEL + (COOL_RED_OFFSET * t)),
          static_cast<int>(NEUTRAL_CHANNEL + (COOL_GREEN_OFFSET * t)),
          NEUTRAL_CHANNEL, DIFFERENCE_ALPHA);
    }
    return IM_COL32(
        NEUTRAL_CHANNEL,
        static_cast<int>(NEUTRAL_CHANNEL - (WARM_CHANNEL_OFFSET * t)),
        static_cast<int>(NEUTRAL_CHANNEL - (WARM_CHANNEL_OFFSET * t)),
        DIFFERENCE_ALPHA);
  }
  constexpr std::array<float, 3> LOW{30, 40, 90};
  constexpr std::array<float, 3> MID{30, 150, 140};
  constexpr std::array<float, 3> HIGH{250, 220, 60};
  constexpr float MIDPOINT_SHARE = 0.5F;
  constexpr float HALF_SCALE = 1.0F / MIDPOINT_SHARE;
  constexpr int HEAT_ALPHA = 225;
  const auto t = static_cast<float>(std::clamp(value, 0.0, 1.0));
  const float s = std::sqrt(t);  // more contrast at the low end
  const auto mix = [](float a, float b, float u) { return a + ((b - a) * u); };
  const auto rgb = [&]() -> std::array<float, 3>
  {
    if (s < MIDPOINT_SHARE)
    {
      const float u = s * HALF_SCALE;
      return {mix(LOW[0], MID[0], u), mix(LOW[1], MID[1], u),
              mix(LOW[2], MID[2], u)};
    }
    const float u = (s - MIDPOINT_SHARE) * HALF_SCALE;
    return {mix(MID[0], HIGH[0], u), mix(MID[1], HIGH[1], u),
            mix(MID[2], HIGH[2], u)};
  }();
  return IM_COL32(static_cast<int>(rgb[0]), static_cast<int>(rgb[1]),
                  static_cast<int>(rgb[2]), HEAT_ALPHA);
}

/** Dark text on light cells, light text on dark ones. */
ImU32 textColour(double value, bool diverging)
{
  constexpr double DARK_TEXT_THRESHOLD = 0.55;
  constexpr int DARK_TEXT_ALPHA = 220;
  constexpr int LIGHT_TEXT_ALPHA = 230;
  const bool light =
      diverging || std::sqrt(std::clamp(value, 0.0, 1.0)) > DARK_TEXT_THRESHOLD;
  return light ? IM_COL32(0, 0, 0, DARK_TEXT_ALPHA)
               : IM_COL32(255, 255, 255, LIGHT_TEXT_ALPHA);
}

std::optional<float> number(std::string_view text)
{
  float value = 0.0F;
  const auto [end, error] =
      std::from_chars(text.data(), text.data() + text.size(), value);
  if (error != std::errc() || end != text.data() + text.size())
  {
    return std::nullopt;
  }
  return value;
}

/** A swept axis as given on the command line. */
struct Range
{
  float from = 0.0F;
  float to = 0.0F;
  int count = 0;
};

/** "from:to:count"; none if it does not parse or the count is below 1. */
std::optional<Range> parseRange(const std::string& text)
{
  const std::size_t first = text.find(':');
  const std::size_t second = text.find(':', first + 1);
  if (first == std::string::npos || second == std::string::npos)
  {
    return std::nullopt;
  }
  const auto a = number(std::string_view(text).substr(0, first));
  const auto b =
      number(std::string_view(text).substr(first + 1, second - first - 1));
  const auto c = number(std::string_view(text).substr(second + 1));
  if (!a.has_value() || !b.has_value() || !c.has_value() || *c < 1.0F)
  {
    return std::nullopt;
  }
  return Range{.from = *a, .to = *b, .count = static_cast<int>(*c)};
}

MeasureSpec measureSpecOf(const ShotMapSpec& spec)
{
  MeasureSpec out;
  out.sweep = {.parameter = LINE,
               .values = spreadValues(spec.lineFrom, spec.lineTo,
                                      spec.lineCount, false)};
  out.by = MeasureAxis{.parameter = SIDE,
                       .values = spreadValues(spec.sideFrom, spec.sideTo,
                                              spec.sideCount, false)};
  out.repeats = spec.repeats;
  out.firstSeed = spec.firstSeed;
  out.fixed = spec.fixed;
  return out;
}
}  // namespace

// --- ShotMap -----------------------------------------------------------------

ShotMap::ShotMap(Drill& shotDrill, const StatsConfig& config,
                 const ShotMapSpec& spec)
    : setup(spec),
      measure(std::make_unique<DrillMeasure>(shotDrill, config,
                                             measureSpecOf(spec)))
{
}

float ShotMap::lineStep() const
{
  return setup.lineCount > 1 ? std::abs(setup.lineTo - setup.lineFrom) /
                                   static_cast<float>(setup.lineCount - 1)
                             : SINGLE_CELL_STEP_METRES;
}

float ShotMap::sideStep() const
{
  return setup.sideCount > 1 ? std::abs(setup.sideTo - setup.sideFrom) /
                                   static_cast<float>(setup.sideCount - 1)
                             : SINGLE_CELL_STEP_METRES;
}

void ShotMap::refresh()
{
  if (counted == measure->runs().size())
  {
    return;
  }
  counted = measure->runs().size();
  grid.clear();
  taken.clear();
  bins.clear();
  for (std::size_t edge = 0; edge + 1 < BIN_EDGES.size(); ++edge)
  {
    bins.push_back({.from = BIN_EDGES.at(edge),
                    .to = BIN_EDGES.at(edge + 1),
                    .shots = 0,
                    .goals = 0,
                    .xg = 0.0});
  }
  std::map<std::pair<float, float>, std::size_t> index;
  for (const MeasureRun& run : measure->runs())
  {
    if (run.metrics.empty())
    {
      continue;
    }
    const auto key = std::pair{run.x, run.by};
    auto found = index.find(key);
    if (found == index.end())
    {
      found = index.emplace(key, grid.size()).first;
      ShotMapCell cell;
      cell.line = run.x;
      cell.side = run.by;
      grid.push_back(cell);
    }
    ShotMapCell& cell = grid[found->second];
    ++cell.runs;
    if (metricOf(run, "Shot", 0.0) < FLAG_SET)
    {
      continue;
    }
    addShot(cell, run);
  }
}

void ShotMap::addShot(ShotMapCell& cell, const MeasureRun& run)
{
  const bool goal = metricOf(run, "Goal", 0.0) > FLAG_SET;
  const double xg = metricOf(run, "xG", 0.0);
  ++cell.shots;
  cell.goals += goal ? 1 : 0;
  cell.onTarget += metricOf(run, "On target", 0.0) > FLAG_SET ? 1 : 0;
  cell.xg += xg;
  const auto line = static_cast<float>(
      metricOf(run, "Shot from goal line (m)", static_cast<double>(run.x)));
  const auto side = static_cast<float>(
      metricOf(run, "Shot off centre (m)", static_cast<double>(run.by)));
  cell.shotLine += static_cast<double>(line);
  cell.shotSide += static_cast<double>(side);
  if (taken.size() < MAX_SCATTER)
  {
    taken.push_back({.line = line, .side = side, .goal = goal});
  }
  for (CalibrationBin& bin : bins)
  {
    if (xg >= bin.from && (xg < bin.to || bin.to >= 1.0))
    {
      ++bin.shots;
      bin.goals += goal ? 1 : 0;
      bin.xg += xg;
      break;
    }
  }
}

const std::vector<ShotMapCell>& ShotMap::cells()
{
  refresh();
  return grid;
}

const std::vector<CalibrationBin>& ShotMap::calibration()
{
  refresh();
  return bins;
}

const std::vector<ShotMapShot>& ShotMap::shots()
{
  refresh();
  return taken;
}

// --- Scene -------------------------------------------------------------------

ShotMapScene::ShotMapScene(GUIView* guiView_ptr, Drill& shotDrill, bool runNow)
    : GUIScene(guiView_ptr), drill(shotDrill), runPending(runNow)
{
  spec.firstSeed = drill.seed;
}

ShotMapScene::~ShotMapScene() = default;

SceneID ShotMapScene::getID() const { return SceneID::MATCH_SANDBOX; }

void ShotMapScene::onEnter()
{
  // Reuse the launch page's fonts. Direct tool entry loads them once into
  // the current atlas, so reopening Shot Map does not add font
  // sources.
  auto* atlas = ImGui::GetIO().Fonts;
  const auto font = [&](const char* file, float size)
  {
    const auto config = SandboxTypography::manropeConfig();
    for (auto* existing : atlas->Fonts)
    {
      if (std::string_view(existing->GetDebugName()).contains(file) &&
          !existing->Sources.empty() &&
          existing->Sources[0]->ExtraSizeScale == config.ExtraSizeScale)
      {
        return existing;
      }
    }
    return atlas->AddFontFromFileTTF(
        AssetPaths::file((std::string("assets/fonts/") + file).c_str()).c_str(),
        size, &config);
  };
  regularFont = font("Manrope-Regular.ttf", SandboxPageUI::REGULAR_FONT_SIZE);
  boldFont = font("Manrope-Bold.ttf", SandboxPageUI::BOLD_FONT_SIZE);
}

void ShotMapScene::start()
{
  map.reset();
  map = std::make_unique<ShotMap>(
      drill, guiView->getController().getStatsConfig(), spec);
  exported.clear();
}

void ShotMapScene::update(float /*deltaTime*/)
{
  if (runPending)
  {
    runPending = false;
    start();
  }
  if (map && !map->done())
  {
    map->work(WORK_PER_FRAME_SECONDS);
  }
}

void ShotMapScene::exportCsv()
{
  if (!map)
  {
    return;
  }
  const auto path = measurePath(drill.name(), "spot grid");
  std::error_code ignored;
  std::filesystem::create_directories(path.parent_path(), ignored);
  std::ofstream file(path, std::ios::binary);
  file << map->runs().csv();
  exported =
      file ? "Saved " + path.string() : "Could not write " + path.string();
}

void ShotMapScene::render()
{
  namespace Page = SandboxPageUI;
  const auto* viewport = ImGui::GetMainViewport();
  const float scale = Theme::scale();
  const Page::Style style(regularFont, scale);
  ImGui::SetNextWindowPos(viewport->WorkPos);
  ImGui::SetNextWindowSize(viewport->WorkSize);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, Page::PAGE);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                      ImVec2(SandboxPageUI::PAGE_PADDING * scale,
                             SandboxPageUI::PAGE_PADDING * scale));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
  ImGui::Begin("##shot_map", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoBringToFrontOnFocus |
                   ImGuiWindowFlags_NoScrollbar |
                   ImGuiWindowFlags_NoScrollWithMouse);
  ImGui::PopStyleVar(3);
  ImGui::PopStyleColor();
  const ImVec2 available = ImGui::GetContentRegionAvail();
  const float gutter =
      (SandboxPageUI::PANEL_GAP * scale) + ImGui::GetStyle().ScrollbarSize;
  const bool columns = available.x >= 1000 * scale;
  const float columnWidth = available.x >= 1400 * scale ? 440.0F : 400.0F;
  const float panel = columns ? columnWidth * scale : available.x - gutter;
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
  if (columns)
  {
    ImGui::BeginChild("##shot_map_controls",
                      ImVec2(panel + gutter, available.y),
                      ImGuiChildFlags_AlwaysUseWindowPadding);
    renderPanel(panel);
    ImGui::EndChild();
    ImGui::SameLine(0, SandboxPageUI::PANEL_GAP * scale);
    const float width = ImGui::GetContentRegionAvail().x;
    ImGui::BeginChild("##shot_map_results", ImVec2(width, available.y),
                      ImGuiChildFlags_AlwaysUseWindowPadding);
    renderResults(ImVec2(std::max(scale, width - gutter), available.y));
    ImGui::EndChild();
  }
  else
  {
    ImGui::BeginChild("##shot_map_page", available,
                      ImGuiChildFlags_AlwaysUseWindowPadding);
    renderPanel(panel);
    renderResults(ImVec2(panel, available.y));
    ImGui::EndChild();
  }
  ImGui::PopStyleVar();
  ImGui::End();
}

namespace
{
/** The next form cell, with its label above. */
void shotField(const char* label)
{
  ImGui::TableNextColumn();
  ImGui::Dummy(ImVec2(0, 0));
  UI::textWrapped("{}", label);
  ImGui::SetNextItemWidth(-1);
}

/** One cell's numbers, for its tooltip. */
void shotCellTooltip(const ShotMapCell& cell)
{
  std::string tip = std::format(
      "{:.1f} m out, {:+.1f} m off centre\n{} runs, "
      "{} shots, {} goals",
      cell.line, cell.side, cell.runs, cell.shots, cell.goals);
  if (cell.shots > 0)
  {
    tip += std::format(
        "\nconversion {:.1f}% · engine xG {:.1f}% · on target {:.0f}%"
        "\nshot from {:.1f} m out, {:+.1f} m (mean)",
        PERCENT_SCALE * cell.goals / cell.shots,
        PERCENT_SCALE * cell.xg / cell.shots,
        PERCENT_SCALE * cell.onTarget / cell.shots, cell.shotLine / cell.shots,
        cell.shotSide / cell.shots);
  }
  UI::tooltip("{}", tip.c_str());
}
}  // namespace

/** Back, run or stop, export, and the run's progress. */
void ShotMapScene::renderShotActions(float width, float scale)
{
  namespace Page = SandboxPageUI;
  const bool running = map && !map->done();
  Page::beginCard("##shot_actions", "RUN SHOT MAP", width, Page::DARK, scale,
                  boldFont);
  if (Page::button("Back to sandbox", false, scale, boldFont))
  {
    if (map)
    {
      map->stop();
    }
    guiView->popScene();
  }
  if (!running)
  {
    if (Page::button("Run", true, scale, boldFont))
    {
      start();
    }
  }
  else if (Page::button("Stop", false, scale, boldFont))
  {
    map->stop();
  }
  ImGui::SameLine(0, SandboxPageUI::PANEL_GAP * scale);
  ImGui::BeginDisabled(!map || !map->done() || map->runs().runs().empty());
  if (Page::button("Export CSV", false, scale, boldFont))
  {
    exportCsv();
  }
  ImGui::EndDisabled();
  if (map)
  {
    const auto& runs = map->runs();
    UI::text("{:d} / {:d} runs / {:.1f} s", runs.runsDone(), runs.runsTotal(),
             runs.seconds());
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, Page::LIME);
    ImGui::ProgressBar((runs.runsTotal() != 0U)
                           ? float(runs.runsDone()) / float(runs.runsTotal())
                           : 1,
                       ImVec2(-1, PROGRESS_HEIGHT * scale), "");
    ImGui::PopStyleColor();
  }
  if (!exported.empty())
  {
    UI::textWrapped("{}", exported.c_str());
  }
  Page::endCard(scale);
}

void ShotMapScene::renderShotFields()
{
  if (!ImGui::BeginTable(
          "##fields", 2,
          ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_RowBg |
              ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_BordersInnerV))
  {
    return;
  }
  if (panelTab == 0)
  {
    shotField("Nearest (m)");
    ImGui::SliderFloat("##near", &spec.lineFrom, 1, MAX_NEAREST_METRES, "%.0f");
    shotField("Furthest (m)");
    ImGui::SliderFloat("##far", &spec.lineTo, 1, MAX_FURTHEST_METRES, "%.0f");
    shotField("Left (m)");
    ImGui::SliderFloat("##left", &spec.sideFrom, -MAX_SIDE_METRES, 0, "%.0f");
    shotField("Right (m)");
    ImGui::SliderFloat("##right", &spec.sideTo, 0, MAX_SIDE_METRES, "%.0f");
    shotField("Rows");
    ImGui::SliderInt("##rows", &spec.lineCount, 2, MAX_GRID_CELLS);
    shotField("Columns");
    ImGui::SliderInt("##cols", &spec.sideCount, 1, MAX_GRID_CELLS);
  }
  else
  {
    shotField("Runs per spot");
    ImGui::SliderInt("##repeats", &spec.repeats, 1, MAX_RUNS_PER_SPOT);
    shotField("First seed");
    auto seed = int(spec.firstSeed);
    if (ImGui::InputInt("##seed", &seed))
    {
      spec.firstSeed = std::uint32_t(std::max(0, seed));
    }
  }
  ImGui::EndTable();
}

/** Whether shots were taken away from their spots (the shooter chose). */
bool ShotMapScene::shotsMoved() const
{
  return std::ranges::any_of(
      map->cells(),
      [](const ShotMapCell& cell)
      {
        return cell.shots > 0 &&
               (std::abs((cell.shotLine / cell.shots) -
                         static_cast<double>(cell.line)) > MOVED_SHOT_METRES ||
                std::abs((cell.shotSide / cell.shots) -
                         static_cast<double>(cell.side)) > MOVED_SHOT_METRES);
      });
}

void ShotMapScene::renderPanel(float width)
{
  namespace Page = SandboxPageUI;
  const float scale = Theme::scale();
  const bool running = map && !map->done();
  Page::header(
      "Shot map", drill.name(), width, scale, boldFont, regularFont,
      "Conversion, engine xG and shooting choices over a grid of spots.", true);
  renderShotActions(width, scale);
  Page::beginCard("##shot_tabs", "CONTROLS", width, Page::MID, scale, boldFont);
  constexpr std::array tabs{"Grid", "Runs", "Settings"};
  for (int i = 0; i < static_cast<int>(tabs.size()); ++i)
  {
    if (i != 0)
    {
      ImGui::SameLine(0, SandboxPageUI::PANEL_GAP * scale);
    }
    if (Page::button(tabs.at(static_cast<std::size_t>(i)), panelTab == i, scale,
                     boldFont))
    {
      panelTab = i;
    }
  }
  Page::endCard(scale);
  const char* panelTitle = "SHOT SETTINGS";
  if (panelTab == 0)
  {
    panelTitle = "SPOT GRID";
  }
  else if (panelTab == 1)
  {
    panelTitle = "RUN SETTINGS";
  }
  Page::beginCard("##shot_settings", panelTitle, width, Page::LIGHT, scale,
                  boldFont);
  ImGui::BeginDisabled(running);
  if (panelTab < 2)
  {
    renderShotFields();
  }
  if (panelTab == 2)
  {
    UI::textWrapped(
        "The spot comes from the grid. Other settings are shared with Watch.");
    drill.renderSettings(width >= TWO_COLUMN_SETTINGS_WIDTH * scale ? 2 : 1,
                         false, true);
  }
  else
  {
    UI::textWrapped("{:d} spots / {:d} runs", spec.lineCount * spec.sideCount,
                    spec.lineCount * spec.sideCount * spec.repeats);
  }
  ImGui::EndDisabled();
  Page::endCard(scale);
}
void ShotMapScene::renderResults(ImVec2 area)
{
  const float width = area.x;
  const float height = area.y;
  namespace Page = SandboxPageUI;
  const float scale = Theme::scale();
  Page::beginCard("##shot_results", "RESULTS", width, Page::MID, scale,
                  boldFont);
  if (!map)
  {
    UI::textWrapped("Set the grid and press Run to build the shot map.");
    Page::endCard(scale);
    return;
  }
  ImGui::TextUnformatted("Colour by");
  ImGui::SetNextItemWidth(
      std::min(VIEW_COMBO_WIDTH * scale, ImGui::GetContentRegionAvail().x));
  SandboxPageUI::combo("##colour", &view, VIEW_NAMES.data(), VIEW_COUNT);
  constexpr std::array tabs{"Map", "Calibration"};
  for (int i = 0; i < static_cast<int>(tabs.size()); ++i)
  {
    if (i != 0)
    {
      ImGui::SameLine(0, SandboxPageUI::PANEL_GAP * scale);
    }
    if (Page::button(tabs.at(static_cast<std::size_t>(i)), resultTab == i,
                     scale, boldFont))
    {
      resultTab = i;
    }
  }
  Page::endCard(scale);
  const float canvasHeight =
      std::max(320 * scale, height - ImGui::GetCursorPosY() - (60 * scale));
  Page::beginCard("##shot_canvas", resultTab == 0 ? "SHOT MAP" : "CALIBRATION",
                  width, Page::DARK, scale, boldFont);
  if (resultTab == 0)
  {
    renderMap(ImVec2(ImGui::GetContentRegionAvail().x,
                     std::max(MIN_MAP_HEIGHT * scale,
                              canvasHeight - (MAP_CARD_CHROME * scale))));
  }
  else
  {
    renderCalibration(ImVec2(ImGui::GetContentRegionAvail().x, canvasHeight));
  }
  Page::endCard(scale);
}

void ShotMapScene::renderMap(ImVec2 size)
{
  // The attacking end, goal at the top: x across the pitch (off centre),
  // y down from the goal line.
  const float scale = Theme::scale();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton("##map", size);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float depth =
      std::max(spec.lineFrom, spec.lineTo) + map->lineStep() + 2.0F;
  const float width = MatchTuning::Pitch::MATCH_WIDTH_METRES;
  const float margin = 24.0F * scale;
  const float ppm = std::min((size.x - margin * 2.0F) / width,
                             (size.y - margin * 2.0F) / depth);
  const float left = origin.x + ((size.x - width * ppm) * CENTRE);
  const float top = origin.y + margin;
  const auto at = [&](float side, float line)
  {
    return ImVec2(left + ((side + width * CENTRE) * ppm), top + (line * ppm));
  };
  draw.AddRectFilled(at(-width * CENTRE, 0.0F), at(width * CENTRE, depth),
                     IM_COL32(34, 92, 46, 255));

  // Keep coarse edge cells inside the pitch.
  draw.PushClipRect(at(-width * CENTRE, 0.0F), at(width * CENTRE, depth), true);
  // Cells.
  const auto shown = static_cast<View>(view);
  const bool diverging = shown == View::DIFFERENCE;
  const float halfLine = map->lineStep() * CENTRE;
  const float halfSide = map->sideStep() * CENTRE;
  const ImVec2 mouse = ImGui::GetIO().MousePos;
  const ShotMapCell* hovered = nullptr;
  for (const ShotMapCell& cell : map->cells())
  {
    const auto value = cellValue(cell, shown);
    const ImVec2 a = at(cell.side - halfSide, cell.line - halfLine);
    const ImVec2 b = at(cell.side + halfSide, cell.line + halfLine);
    if (value.has_value())
    {
      draw.AddRectFilled(a, b, heatColour(*value, diverging));
      const std::string text =
          diverging ? std::format("{:+.0f}", *value * PERCENT_SCALE)
                    : std::format("{:.0f}", *value * PERCENT_SCALE);
      const ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
      if (textSize.x < b.x - a.x - CELL_TEXT_ROOM)
      {
        draw.AddText(ImVec2((a.x + b.x - textSize.x) * CENTRE,
                            (a.y + b.y - textSize.y) * CENTRE),
                     textColour(*value, diverging), text.c_str());
      }
    }
    else
    {
      draw.AddRect(a, b, IM_COL32(255, 255, 255, 40));
    }
    if (mouse.x >= a.x && mouse.x < b.x && mouse.y >= a.y && mouse.y < b.y)
    {
      hovered = &cell;
    }
  }

  draw.PopClipRect();

  // Markings: goal line, box, six-yard box, spot, arc, goal.
  const ImU32 white = IM_COL32(255, 255, 255, 200);
  using P = MatchTuning::Pitch;
  const float thick = 1.5F * scale;
  draw.AddLine(at(-width * CENTRE, 0.0F), at(width * CENTRE, 0.0F), white,
               thick);
  draw.AddRect(
      at(-P::PENALTY_AREA_HALF_WIDTH_METRES, 0.0F),
      at(P::PENALTY_AREA_HALF_WIDTH_METRES, P::PENALTY_AREA_DEPTH_METRES),
      white, 0.0F, 0, thick);
  draw.AddRect(at(-P::GOAL_AREA_HALF_WIDTH_METRES, 0.0F),
               at(P::GOAL_AREA_HALF_WIDTH_METRES,
                  MatchTuning::DeadBall::GOAL_AREA_DEPTH_METRES),
               white, 0.0F, 0, thick);
  draw.AddCircleFilled(at(0.0F, P::PENALTY_SPOT_METRES),
                       SPOT_DOT_RADIUS * scale, white);
  // The arc: the part of the 9.15 m circle round the spot outside the box.
  const float reach =
      std::acos((P::PENALTY_AREA_DEPTH_METRES - P::PENALTY_SPOT_METRES) /
                CIRCLE_RADIUS_METRES);
  draw.PathArcTo(at(0.0F, P::PENALTY_SPOT_METRES), CIRCLE_RADIUS_METRES * ppm,
                 QUARTER_TURN - reach, QUARTER_TURN + reach, ARC_SEGMENTS);
  draw.PathStroke(white, 0, thick);
  draw.AddRectFilled(at(-MatchTuning::Shooting::GOAL_HALF_WIDTH_METRES,
                        -GOAL_DRAWN_DEPTH_METRES),
                     at(MatchTuning::Shooting::GOAL_HALF_WIDTH_METRES, 0.0F),
                     IM_COL32(255, 255, 255, 120));

  // Choice mode: where the shots were actually taken.
  const bool moved = shotsMoved();
  if (moved || view == std::to_underlying(View::SHOT_TAKEN))
  {
    for (const ShotMapShot& shot : map->shots())
    {
      draw.AddCircleFilled(at(shot.side, shot.line), SHOT_DOT_RADIUS * scale,
                           shot.goal ? IM_COL32(120, 255, 140, 220)
                                     : IM_COL32(255, 255, 255, 110));
    }
  }

  if ((hovered != nullptr) && ImGui::IsItemHovered())
  {
    shotCellTooltip(*hovered);
  }
  UI::textWrapped(
      "{}", std::format("{} (%; cells every {:.1f} x {:.1f} m{})",
                        VIEW_NAMES.at(static_cast<std::size_t>(view)),
                        map->lineStep(), map->sideStep(),
                        moved ? "; dots show shots taken, green = goal" : "")
                .c_str());
}

void ShotMapScene::renderCalibration(ImVec2 size)
{
  constexpr float CHART_HEIGHT_SHARE = 0.55F;
  constexpr float AXIS_MARGIN = 34.0F;
  constexpr float EDGE_MARGIN = 8.0F;
  constexpr double MIN_AXIS_LIMIT = 0.1;
  constexpr double AXIS_STEPS = 10.0;
  constexpr float X_LABEL_HALF_WIDTH = 6.0F;
  constexpr float X_LABEL_GAP = 3.0F;
  constexpr float Y_LABEL_WIDTH = 26.0F;
  constexpr float Y_LABEL_HALF_HEIGHT = 7.0F;
  constexpr ImU32 DIAGONAL_COLOUR = IM_COL32(255, 255, 255, 90);
  constexpr ImU32 ERROR_BAR_COLOUR = IM_COL32(255, 200, 60, 160);
  constexpr ImU32 POINT_COLOUR = IM_COL32(255, 200, 60, 230);
  constexpr float MIN_POINT_RADIUS = 2.5F;
  constexpr float POINT_RADIUS_RANGE = 5.0F;
  constexpr int BIN_COLUMNS = 5;
  if (!ImGui::BeginChild("##calibration", size))
  {
    ImGui::EndChild();
    return;
  }
  const auto& bins = map->calibration();
  int shots = 0;
  int goals = 0;
  double xg = 0.0;
  for (const CalibrationBin& bin : bins)
  {
    shots += bin.shots;
    goals += bin.goals;
    xg += bin.xg;
  }

  UI::text("{:d} shots: {:d} goals against {:.1f} expected ({:.2f}×)", shots,
           goals, xg, xg > 0.0 ? goals / xg : 0.0);

  // Chart: engine xG (x) against the share scored (y); the diagonal is a
  // perfectly calibrated model.
  const float scale = Theme::scale();
  const float side =
      std::min(ImGui::GetContentRegionAvail().x,
               ImGui::GetContentRegionAvail().y * CHART_HEIGHT_SHARE);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton("##chart", ImVec2(side, side));
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float pad = AXIS_MARGIN * scale;
  const float left = origin.x + pad;
  const float right = origin.x + side - (EDGE_MARGIN * scale);
  const float top = origin.y + (EDGE_MARGIN * scale);
  const float bottom = origin.y + side - pad;
  double maxValue = MIN_AXIS_LIMIT;
  for (const CalibrationBin& bin : bins)
  {
    if (bin.shots > 0)
    {
      maxValue = std::max({maxValue, bin.xg / bin.shots,
                           static_cast<double>(bin.goals) / bin.shots});
    }
  }
  maxValue = std::min(1.0, std::ceil(maxValue * AXIS_STEPS) / AXIS_STEPS);
  const auto sx = [&](double v)
  { return left + (static_cast<float>(v / maxValue) * (right - left)); };
  const auto sy = [&](double v)
  { return bottom - (static_cast<float>(v / maxValue) * (bottom - top)); };
  draw.AddRectFilled(ImVec2(left, top), ImVec2(right, bottom),
                     ImGui::GetColorU32(SandboxPageUI::DARK));
  const ImU32 grid = ImGui::GetColorU32(SandboxPageUI::RULE);
  const ImU32 text = ImGui::GetColorU32(SandboxPageUI::MUTED);
  constexpr int GRID_INTERVALS = 5;
  for (int line = 0; line <= GRID_INTERVALS; ++line)
  {
    const double v = (static_cast<double>(line) * maxValue) / GRID_INTERVALS;
    draw.AddLine(ImVec2(sx(v), top), ImVec2(sx(v), bottom), grid);
    draw.AddLine(ImVec2(left, sy(v)), ImVec2(right, sy(v)), grid);
    const std::string label = std::format("{:.0f}", v * PERCENT_SCALE);
    draw.AddText(ImVec2(sx(v) - (X_LABEL_HALF_WIDTH * scale),
                        bottom + (X_LABEL_GAP * scale)),
                 text, label.c_str());
    draw.AddText(ImVec2(left - (Y_LABEL_WIDTH * scale),
                        sy(v) - (Y_LABEL_HALF_HEIGHT * scale)),
                 text, label.c_str());
  }
  draw.AddLine(ImVec2(sx(0.0), sy(0.0)), ImVec2(sx(maxValue), sy(maxValue)),
               DIAGONAL_COLOUR, 1.0F * scale);
  int most = 1;
  for (const CalibrationBin& bin : bins)
  {
    most = std::max(most, bin.shots);
  }
  for (const CalibrationBin& bin : bins)
  {
    if (bin.shots == 0)
    {
      continue;
    }
    const double predicted = bin.xg / bin.shots;
    const double actual = static_cast<double>(bin.goals) / bin.shots;
    // Error bar: ± one binomial standard error of the share scored.
    const double error = std::sqrt(actual * (1.0 - actual) / bin.shots);
    const ImVec2 point(sx(predicted), sy(actual));
    draw.AddLine(ImVec2(point.x, sy(std::max(0.0, actual - error))),
                 ImVec2(point.x, sy(std::min(maxValue, actual + error))),
                 ERROR_BAR_COLOUR, 1.0F * scale);
    const float radius =
        (MIN_POINT_RADIUS +
         POINT_RADIUS_RANGE * std::sqrt(static_cast<float>(bin.shots) /
                                        static_cast<float>(most))) *
        scale;
    draw.AddCircleFilled(point, radius, POINT_COLOUR);
  }
  UI::textWrapped(
      "Across: engine xG (%). Up: scored (%). Dot size represents shots.");

  if (ImGui::BeginTable("##bins", BIN_COLUMNS,
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_SizingStretchSame))
  {
    ImGui::TableSetupColumn("Engine xG");
    ImGui::TableSetupColumn("Shots");
    ImGui::TableSetupColumn("Mean xG");
    ImGui::TableSetupColumn("Scored");
    ImGui::TableSetupColumn("Scored / xG");
    ImGui::TableHeadersRow();
    for (const CalibrationBin& bin : bins)
    {
      if (bin.shots == 0)
      {
        continue;
      }
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      UI::text("{:.0f}-{:.0f}%", bin.from * PERCENT_SCALE,
               bin.to * PERCENT_SCALE);
      ImGui::TableNextColumn();
      UI::text("{:d}", bin.shots);
      ImGui::TableNextColumn();
      UI::text("{:.1f}%", PERCENT_SCALE * bin.xg / bin.shots);
      ImGui::TableNextColumn();
      UI::text("{:.1f}%", PERCENT_SCALE * bin.goals / bin.shots);
      ImGui::TableNextColumn();
      UI::text("{:.2f}", bin.xg > 0.0 ? bin.goals / bin.xg : 0.0);
    }
    ImGui::EndTable();
  }
  ImGui::EndChild();
}

// --- Command line ------------------------------------------------------------

namespace
{
/** The command line's shot map: the spec and where its runs go. */
struct ShotMapCommand
{
  ShotMapSpec spec;
  bool csvAuto = false;
  std::optional<std::filesystem::path> csvPath;
};

/** One option's effect: an error (empty if fine), and whether it used the
 * value after it. */
struct OptionRead
{
  std::string error;
  bool usedValue = true;
};

/** The drill that offers a shot map, if any. */
Drill* shotMapDrill(const std::vector<std::unique_ptr<Drill>>& drills)
{
  Drill* shotDrill = nullptr;
  for (const auto& drill : drills)
  {
    if (drill->offersShotMap())
    {
      shotDrill = drill.get();
    }
  }
  return shotDrill;
}

/** --set NAME=VALUE: a shot setting held at a value; an error if unknown. */
std::string fixSetting(const std::string& value, Drill& shotDrill,
                       ShotMapSpec& spec)
{
  const std::size_t equals = value.find('=');
  const auto parsed = equals == std::string::npos
                          ? std::nullopt
                          : number(std::string_view(value).substr(equals + 1));
  std::string name = value.substr(0, equals);
  bool known = false;
  for (const DrillParameter& parameter : shotDrill.parameters())
  {
    known = known || name == parameter.name;
  }
  if (!parsed.has_value() || !known)
  {
    return std::format("--set \"{}\": expected Setting=value", value);
  }
  spec.fixed[name] = *parsed;
  return {};
}

/** A swept axis from "from:to:count" into the spec's line or side. */
std::string readAxis(const std::string& value, bool line, ShotMapSpec& spec)
{
  const auto range = parseRange(value);
  if (!range)
  {
    return line ? "--line expects from:to:count"
                : "--side expects from:to:count";
  }
  if (line)
  {
    spec.lineFrom = range->from;
    spec.lineTo = range->to;
    spec.lineCount = range->count;
  }
  else
  {
    spec.sideFrom = range->from;
    spec.sideTo = range->to;
    spec.sideCount = range->count;
  }
  return {};
}

/** One option of the shot map's command line. */
OptionRead readShotMapOption(const std::string& argument,
                             const std::string* value, Drill& shotDrill,
                             ShotMapCommand& command)
{
  ShotMapSpec& spec = command.spec;
  if (value != nullptr && (argument == "--line" || argument == "--side"))
  {
    return {.error = readAxis(*value, argument == "--line", spec)};
  }
  if (value != nullptr && argument == "--repeats")
  {
    spec.repeats = static_cast<int>(number(*value).value_or(1.0F));
    return {};
  }
  if (value != nullptr && argument == "--seed")
  {
    spec.firstSeed = static_cast<std::uint32_t>(number(*value).value_or(1.0F));
    return {};
  }
  if (value != nullptr && argument == "--set")
  {
    return {.error = fixSetting(*value, shotDrill, spec)};
  }
  if (argument == "--csv")
  {
    if (value != nullptr && !value->starts_with("--"))
    {
      command.csvPath = *value;
      return {};
    }
    command.csvAuto = true;
    return {.error = {}, .usedValue = false};
  }
  return {.error = std::format("unknown option \"{}\"", argument)};
}

/** Reads every option into `command`; the first error, if any. */
std::string readShotMapOptions(const std::vector<std::string>& arguments,
                               Drill& shotDrill, ShotMapCommand& command)
{
  std::size_t index = 0;
  while (index < arguments.size())
  {
    const std::string* value =
        index + 1 < arguments.size() ? &arguments.at(index + 1) : nullptr;
    const OptionRead read =
        readShotMapOption(arguments.at(index), value, shotDrill, command);
    if (!read.error.empty())
    {
      return read.error;
    }
    index += read.usedValue ? 2 : 1;
  }
  return {};
}

/** Each distinct value of a cell's field, in order. */
std::vector<float> distinctCellValues(ShotMap& map, float ShotMapCell::* field)
{
  std::vector<float> values;
  for (const ShotMapCell& cell : map.cells())
  {
    if (std::ranges::find(values, cell.*field) == values.end())
    {
      values.push_back(cell.*field);
    }
  }
  std::ranges::sort(values);
  return values;
}

/** A spot on the grid: metres out, and metres off centre. */
struct GridSpot
{
  float line = 0.0F;
  float side = 0.0F;
};

/** One spot's text in a grid: "-" where it has no value. */
std::string gridCell(ShotMap& map, GridSpot spot, View view)
{
  std::string text = "     -";
  for (const ShotMapCell& cell : map.cells())
  {
    if (cell.line != spot.line || cell.side != spot.side)
    {
      continue;
    }
    if (const auto value = cellValue(cell, view); value.has_value())
    {
      text = view == View::DIFFERENCE
                 ? std::format("{:>+6.0f}", *value * PERCENT_SCALE)
                 : std::format("{:>6.0f}", *value * PERCENT_SCALE);
    }
  }
  return text;
}

/** One view as a grid: rows by distance, columns by side. */
void printShotMapGrid(ShotMap& map, const char* title, View view)
{
  const std::vector<float> sides = distinctCellValues(map, &ShotMapCell::side);
  std::cout << '\n'
            << title << " (%), rows: metres out; columns: metres off centre\n";
  std::string header = "        ";
  for (const float side : sides)
  {
    header += std::format("{:>6g}", side);
  }
  std::cout << header << '\n';
  for (const float line : distinctCellValues(map, &ShotMapCell::line))
  {
    std::string row = std::format("{:>6g}  ", line);
    for (const float side : sides)
    {
      row += gridCell(map, {.line = line, .side = side}, view);
    }
    std::cout << row << '\n';
  }
}

/** Shots grouped by engine xG: how many scored against what xG said. */
void printShotMapCalibration(ShotMap& map)
{
  std::cout << "\nCalibration (shots grouped by engine xG)\n"
               "   engine xG    shots   mean xG    scored   scored/xG\n";
  int shots = 0;
  int goals = 0;
  double xg = 0.0;
  for (const CalibrationBin& bin : map.calibration())
  {
    shots += bin.shots;
    goals += bin.goals;
    xg += bin.xg;
    if (bin.shots == 0)
    {
      continue;
    }
    std::cout << std::format(
        "  {:>4.0f}-{:<4.0f}%  {:>7}  {:>7.1f}%  {:>7.1f}%  {:>9.2f}\n",
        bin.from * PERCENT_SCALE, bin.to * PERCENT_SCALE, bin.shots,
        PERCENT_SCALE * bin.xg / bin.shots,
        PERCENT_SCALE * bin.goals / bin.shots,
        bin.xg > 0.0 ? bin.goals / bin.xg : 0.0);
  }
  std::cout << std::format(
      "  all       {:>7}  {:>7.1f}%  {:>7.1f}%  {:>9.2f}\n", shots,
      (shots != 0) ? PERCENT_SCALE * xg / shots : 0.0,
      (shots != 0) ? PERCENT_SCALE * goals / shots : 0.0,
      xg > 0.0 ? goals / xg : 0.0);
}

/** Whether the shooter decides whether to shoot ("Shooter" set). */
bool shooterChooses(const ShotMapSpec& spec)
{
  bool choice = false;
  for (const auto& [name, value] : spec.fixed)
  {
    choice = choice || (name == "Shooter" && value > FLAG_SET_F);
  }
  return choice;
}

/** Writes the runs to the CSV asked for; false if it could not. */
bool writeShotMapCsv(const ShotMap& map, const std::filesystem::path& path)
{
  std::error_code ignored;
  if (path.has_parent_path())
  {
    std::filesystem::create_directories(path.parent_path(), ignored);
  }
  std::ofstream file(path, std::ios::binary);
  file << map.runs().csv();
  if (!file)
  {
    return false;
  }
  std::cout << "\nRuns written to " << path.string() << '\n';
  return true;
}
}  // namespace

int runShotMapCommand(const StatsConfig& config,
                      const std::vector<std::string>& arguments)
{
  auto drills = makeDrills();
  Drill* shotDrill = shotMapDrill(drills);
  if (shotDrill == nullptr)
  {
    return 2;
  }
  ShotMapCommand command;
  if (const std::string error =
          readShotMapOptions(arguments, *shotDrill, command);
      !error.empty())
  {
    std::cerr << "Shot map: " << error << "\nShot settings:";
    for (const DrillParameter& parameter : shotDrill->parameters())
    {
      std::cerr << " \"" << parameter.name << '"';
    }
    std::cerr << '\n';
    return 2;
  }

  const ShotMapSpec& spec = command.spec;
  ShotMap map(*shotDrill, config, spec);
  std::cout << std::format("Shot map: {} × {} spots, {} runs each\n",
                           spec.lineCount, spec.sideCount, spec.repeats);
  for (const std::string& note : map.runs().warnings())
  {
    std::cout << note << '\n';
  }
  while (map.work(1.0))
  {
    std::cerr << std::format("  {} / {}\r", map.runs().runsDone(),
                             map.runs().runsTotal());
  }
  std::cout << std::format("Done in {:.2f} s.\n", map.runs().seconds());

  printShotMapGrid(map, "Conversion", View::CONVERSION);
  printShotMapGrid(map, "Engine xG", View::ENGINE_XG);
  printShotMapGrid(map, "Conversion minus xG", View::DIFFERENCE);
  if (shooterChooses(spec))
  {
    printShotMapGrid(map, "Shot taken", View::SHOT_TAKEN);
  }
  printShotMapCalibration(map);

  std::optional<std::filesystem::path> csvPath = command.csvPath;
  if (command.csvAuto)
  {
    csvPath = measurePath(shotDrill->name(), "spot grid");
  }
  if (csvPath && !writeShotMapCsv(map, *csvPath))
  {
    return 1;
  }
  return 0;
}
