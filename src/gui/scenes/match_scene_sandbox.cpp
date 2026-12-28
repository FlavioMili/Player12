// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Football Management Project — sandbox-only match presentation.
#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <format>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "controller/game_controller.h"
#include "global/language_manager.h"
#include "global/paths.h"
#include "gui/gui_view.h"
#include "gui/render/match_renderer_2d.h"
#include "gui/scenes/match_scene.h"
#include "gui/scenes/match_shouts_bar.h"
#include "gui/view_models/match_clock.h"
#include "gui/widgets/theme.h"
#include "gui/widgets/widgets.h"
#include "model/match_rules.h"
#include "model/player.h"
#include "model/role_utils.h"
#include "model/team.h"
#include "tools/match_sandbox_page_ui.h"

namespace
{
namespace Page = SandboxPageUI;
float s() { return Theme::scale(); }

float actionWidth(const char* text, ImFont* font, float size = 14)
{
  ImGui::PushFont(font, size);
  const auto ink =
      SandboxTypography::labelBounds(font, ImGui::GetFontSize(), text, 0);
  ImGui::PopFont();
  return ink.max.x - ink.min.x + (12 * s());
}

bool action(const char* text, ImFont* font, bool selected = false,
            float width = 0, float size = 14)
{
  if (width <= 0)
  {
    width = actionWidth(text, font, size);
  }
  ImGui::PushID(text);
  ImGui::PushStyleColor(ImGuiCol_Button, selected ? Page::LIME : Page::DARK);
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                        selected ? Page::SCROLL_HOVER : Page::LIGHT);
  ImGui::PushStyleColor(ImGuiCol_ButtonActive,
                        selected ? Page::LIME : Page::MID);
  const bool clicked = ImGui::Button("##action", ImVec2(width, 32 * s()));
  const auto a = ImGui::GetItemRectMin();
  const auto b = ImGui::GetItemRectMax();
  SandboxTypography::label(ImGui::GetWindowDrawList(), font, size, text, a, b,
                           ImGui::GetColorU32(ImGui::ColorConvertU32ToFloat4(
                               selected ? Page::INK : Page::CREAM)));
  ImGui::PopStyleColor(3);
  ImGui::PopID();
  return clicked;
}

void next(float width, float right = 0)
{
  if (ImGui::GetItemRectMax().x + 6 * s() + width <=
      (right > 0
           ? right
           : ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x))
  {
    ImGui::SameLine(0, 6 * s());
  }
}

void beginFixed(const char* id, const char* title, ImVec2 size, ImFont* bold,
                bool scrollable = true)
{
  ImGui::PushStyleColor(ImGuiCol_ChildBg, Page::LIGHT);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16 * s(), 12 * s()));
  ImGui::BeginChild(id, size, ImGuiChildFlags_AlwaysUseWindowPadding,
                    scrollable ? ImGuiWindowFlags_None
                               : ImGuiWindowFlags_NoScrollbar |
                                     ImGuiWindowFlags_NoScrollWithMouse);
  ImGui::PopStyleVar();
  ImGui::PopStyleColor();
  Page::tracked(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), bold,
                title, 16, s());
  ImGui::Dummy(ImVec2(0, 26 * s()));
}

std::string abbreviation(const std::string& name)
{
  std::string result;
  for (const char character : name)
  {
    const auto letter = static_cast<unsigned char>(character);
    if ((std::isalpha(letter) != 0) && letter < 128)
    {
      result += static_cast<char>(std::toupper(letter));
      if (result.size() == 3)
      {
        break;
      }
    }
  }
  return result.empty() ? name.substr(0, 3) : result;
}

std::string roleCode(const char* label)
{
  std::string out;
  bool first = true;
  for (const char character : std::string_view(label))
  {
    const auto letter = static_cast<unsigned char>(character);
    if (std::isalpha(letter) != 0)
    {
      if (first)
      {
        out += static_cast<char>(std::toupper(letter));
      }
      first = false;
    }
    else
    {
      first = true;
    }
  }
  if (out.size() < 2)
  {
    return abbreviation(label);
  }
  return out.substr(0, 3);
}

// Centre visible glyph ink, including accented player names, in a table cell.
void cellText(const std::string& value, ImVec2 a, ImVec2 b,
              bool leftAligned = false)
{
  auto* font = ImGui::GetFont();
  const float size = ImGui::GetFontSize();
  auto* baked = font->GetFontBaked(size);
  const float factor = size / baked->Size;
  ImVec2 lo(FLT_MAX, FLT_MAX);
  ImVec2 hi(-FLT_MAX, -FLT_MAX);
  float x = 0;
  for (const char* c = value.c_str(); *c != 0;)
  {
    unsigned int code;
    const int count = ImTextCharFromUtf8(&code, c, nullptr);
    if (count == 0)
    {
      break;
    }
    c += count;
    const auto* glyph = baked->FindGlyph(static_cast<ImWchar>(code));
    if (glyph->Visible)
    {
      lo.x = std::min(lo.x, x + (glyph->X0 * factor));
      hi.x = std::max(hi.x, x + (glyph->X1 * factor));
      lo.y = std::min(lo.y, glyph->Y0 * factor);
      hi.y = std::max(hi.y, glyph->Y1 * factor);
    }
    x += glyph->AdvanceX * factor;
  }
  if (lo.x == FLT_MAX)
  {
    return;
  }
  const ImVec2 at(
      std::round(leftAligned ? a.x - lo.x : (a.x + b.x - lo.x - hi.x) * .5f),
      std::round((a.y + b.y - lo.y - hi.y) * .5f));
  auto* draw = ImGui::GetWindowDrawList();
  draw->PushClipRect(a, b, true);
  draw->AddText(font, size, at, Page::CREAM, value.c_str());
  draw->PopClipRect();
}
void shirt(ImVec2 a, ImU32 color)
{
  auto* draw = ImGui::GetWindowDrawList();
  const auto pt = [&](float x, float y)
  { return ImVec2(a.x + (x * s()), a.y + (y * s())); };
  draw->AddQuadFilled(pt(4, 3), pt(1, 6), pt(3, 10), pt(6, 8), color);
  draw->AddQuadFilled(pt(12, 3), pt(15, 6), pt(13, 10), pt(10, 8), color);
  draw->AddRectFilled(pt(5, 3), pt(11, 16), color);
  draw->AddLine(pt(6, 3), pt(10, 3), Page::DARK, 2 * s());
}

void statsRow(const std::string& own, const char* label,
              const std::string& other)
{
  ImGui::TableNextRow();
  for (const auto& value : std::array<std::string, 3>{own, label, other})
  {
    ImGui::TableNextColumn();
    const auto at = ImGui::GetCursorScreenPos();
    const ImVec2 size(ImGui::GetContentRegionAvail().x,
                      ImGui::GetTextLineHeight());
    ImGui::Dummy(size);
    cellText(value, at, ImVec2(at.x + size.x, at.y + size.y));
  }
}

void statsTable(const MatchStats& stats, const std::string& homeName,
                const std::string& awayName)
{
  if (!ImGui::BeginTable("##sandbox_stats", 3,
                         ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                             ImGuiTableFlags_SizingStretchProp))
  {
    return;
  }
  ImGui::TableSetupColumn("Home", ImGuiTableColumnFlags_WidthStretch, .8f);
  ImGui::TableSetupColumn("Statistic", ImGuiTableColumnFlags_WidthStretch,
                          1.8F);
  ImGui::TableSetupColumn("Away", ImGuiTableColumnFlags_WidthStretch, .8f);
  statsRow(abbreviation(homeName), "", abbreviation(awayName));
  statsRow(std::format("{:.0f}%", stats.homePossession), "Possession",
           std::format("{:.0f}%", stats.awayPossession));
  statsRow(std::to_string(stats.homeShots), "Shots",
           std::to_string(stats.awayShots));
  statsRow(std::to_string(stats.homeOnTarget), "On target",
           std::to_string(stats.awayOnTarget));
  statsRow(std::format("{:.2f}", stats.homeShotXG), "xG",
           std::format("{:.2f}", stats.awayShotXG));
  statsRow(std::format("{}/{}", stats.homePassesCompleted,
                       stats.homePassesAttempted),
           "Passes",
           std::format("{}/{}", stats.awayPassesCompleted,
                       stats.awayPassesAttempted));
  statsRow(std::to_string(stats.homeCorners), "Corners",
           std::to_string(stats.awayCorners));
  statsRow(std::to_string(stats.homeFouls), "Fouls",
           std::to_string(stats.awayFouls));
  statsRow(std::to_string(stats.homeOffsides), "Offsides",
           std::to_string(stats.awayOffsides));
  statsRow(std::to_string(stats.homeSaves), "Saves",
           std::to_string(stats.awaySaves));
  statsRow(std::format("{} / {}", stats.homeYellowCards, stats.homeRedCards),
           "Yellow / red",
           std::format("{} / {}", stats.awayYellowCards, stats.awayRedCards));
  ImGui::EndTable();
}

// Fixed-height, clipped previews keep the complete event feed inexpensive.
// The full description remains available on hover.
template <typename Events>
void eventFeed(const Events& events, const std::vector<std::size_t>& visible)
{
  const float rowHeight = (ImGui::GetTextLineHeight() * 3) + (12 * s());
  ImGuiListClipper clipper;
  clipper.Begin(static_cast<int>(visible.size()), rowHeight);
  while (clipper.Step())
  {
    for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
    {
      const auto& event =
          events[visible[visible.size() - 1 - static_cast<std::size_t>(row)]];
      const auto text = MatchClock::minuteLabel(event.timeMinute, event.period,
                                                event.addedMinute > 0) +
                        "  " + event.description;
      const auto at = ImGui::GetCursorScreenPos();
      const float rowWidth = ImGui::GetContentRegionAvail().x;
      ImGui::Dummy(
          ImVec2(rowWidth, rowHeight - ImGui::GetStyle().ItemSpacing.y));
      auto* draw = ImGui::GetWindowDrawList();
      draw->PushClipRect(
          at, ImVec2(at.x + rowWidth, at.y + rowHeight - (12 * s())), true);
      draw->AddText(ImGui::GetFont(), ImGui::GetFontSize(), at, Page::CREAM,
                    text.c_str(), nullptr, rowWidth);
      draw->PopClipRect();
      if (ImGui::IsItemHovered())
      {
        ImGui::SetTooltip("%s", text.c_str());
      }
      draw->AddLine(ImVec2(at.x, at.y + rowHeight - (6 * s())),
                    ImVec2(at.x + rowWidth, at.y + rowHeight - (6 * s())),
                    Page::RULE);
    }
  }
}

// The selection is read again for every tab: a click changes it mid-loop.
template <typename OnSelect>
void overviewTabs(const int& selected, ImFont* font, OnSelect&& onSelect)
{
  const std::array<const char*, 4> tabs{"Stats", "Events", "Analysis",
                                        "Engine"};
  const float tabWidth = (ImGui::GetContentRegionAvail().x - 12 * s()) / 4;
  for (int tab = 0; tab < 4; ++tab)
  {
    if (tab != 0)
    {
      ImGui::SameLine(0, 4 * s());
    }
    if (action(tabs[static_cast<std::size_t>(tab)], font, selected == tab,
               tabWidth, 12))
    {
      onSelect(tab);
    }
  }
}

// Drops whole characters from the end until the text and an ellipsis fit.
std::string fitWithEllipsis(std::string label, float room)
{
  if (ImGui::CalcTextSize(label.c_str()).x <= room)
  {
    return label;
  }
  while (!label.empty() &&
         ImGui::CalcTextSize((label + "...").c_str()).x > room)
  {
    std::size_t end = label.size() - 1;
    while (end > 0 && (static_cast<std::byte>(label[end]) & std::byte{0xC0}) ==
                          std::byte{0x80})
    {
      --end;
    }
    label.resize(end);
  }
  label += "...";
  return label;
}

void rosterCell(const std::string& text, const char* tooltip = nullptr,
                std::optional<ImU32> kit = std::nullopt,
                bool leftAligned = false)
{
  ImGui::TableNextColumn();
  auto at = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x;
  const float height = 20 * s();
  ImGui::Dummy(ImVec2(width, height));
  if (tooltip && ImGui::IsItemHovered())
  {
    ImGui::SetTooltip("%s", tooltip);
  }
  if (!kit.has_value())
  {
    cellText(text, at, ImVec2(at.x + width, at.y + height), leftAligned);
    return;
  }
  const float room = std::max(s(), width - (21 * s()));
  const auto label = fitWithEllipsis(text, room);
  const float textWidth = std::min(ImGui::CalcTextSize(label.c_str()).x, room);
  const float groupWidth = (19 * s()) + textWidth;
  const float left = at.x;
  shirt(ImVec2(left, at.y + ((height - 18 * s()) * .5f)), *kit);
  cellText(label, ImVec2(left + (19 * s()), at.y),
           ImVec2(left + groupWidth, at.y + height), true);
}

const char* detailTitle(bool play, bool tactics, bool substitutions)
{
  if (play)
  {
    return "PLAYER CONTROL";
  }
  if (tactics)
  {
    return "TACTICS";
  }
  return substitutions ? "SUBSTITUTIONS" : "DEBUGGER";
}

template <typename OnPick>
void shoutsCombo(bool available, OnPick&& onPick)
{
  ImGui::BeginDisabled(!available);
  if (Page::beginCombo("##sandbox_shout", "Shouts"))
  {
    for (std::size_t index = 0; index < MatchChanges::SHOUTS.size(); ++index)
    {
      if (ImGui::Selectable(LOC(MatchChanges::SHOUTS[index].labelKey)))
      {
        onPick(index);
      }
    }
    ImGui::EndCombo();
  }
  ImGui::EndDisabled();
}

// Waiting is asked again after the gate, which can change it.
template <typename Waiting, typename Gate, typename Progress, typename Exit>
void unavailableMatch(bool blocked, Waiting&& waiting, ImFont* font,
                      Gate&& gate, Progress&& progress, Exit&& exit)
{
  if (blocked)
  {
    gate();
  }
  else if (waiting())
  {
    progress();
  }
  else
  {
    ImGui::TextWrapped("Could not load this match.");
  }
  ImGui::BeginDisabled(waiting());
  if (action("Exit", font))
  {
    exit();
  }
  ImGui::EndDisabled();
  ImGui::End();
}

// Opens the panel chosen in the play menu once that menu has closed.
template <typename Next, typename Tactics, typename Subs>
void openPendingPanel(bool menuOpen, Next& pending, Next none, Next tactics,
                      Tactics&& openTactics, Subs&& openSubstitutions)
{
  if (menuOpen || pending == none)
  {
    return;
  }
  const auto next = pending;
  pending = none;
  if (next == tactics)
  {
    openTactics();
  }
  else
  {
    openSubstitutions();
  }
}

void prepareSandboxTab(bool& ready, int& tab, bool debugger)
{
  if (ready)
  {
    return;
  }
  if (debugger)
  {
    tab = 3;
  }
  ready = true;
}

struct ColumnWidths
{
  float side;
  float right;
  float middle;
};

ColumnWidths columnWidths(ImVec2 available, float gap, float toolbar,
                          float viewAspect, bool wideRight, bool threeColumns)
{
  const float budget =
      std::max(1.0F, available.y - (toolbar * s()) - (54 * s()));
  const float normalStage =
      std::min(std::max(1.0F, available.x - (448 * s()) - (2 * gap)),
               budget * viewAspect);
  const float normalSide = (available.x - normalStage - 2 * gap) / 2;
  const float rightWidth =
      wideRight ? std::max(normalSide,
                           std::clamp(available.x * .34f, 480 * s(), 640 * s()))
                : normalSide;
  float middleWidth = available.x;
  if (threeColumns)
  {
    middleWidth = available.x - normalSide - rightWidth - (2 * gap);
  }
  return {normalSide, rightWidth, middleWidth};
}

void matchHeader(const std::string& home, const std::string& away,
                 bool managedHome, float width, ImFont* bold, ImFont* regular)
{
  const auto subtitle = home + " v " + away;
  const auto context = std::string("Managing: ") + (managedHome ? home : away);
  Page::header("Match Test", subtitle.c_str(), width, s(), bold, regular,
               context.c_str(), true);
}

const char* pauseLabel(bool finished, bool paused)
{
  if (finished)
  {
    return "Finish";
  }
  return paused ? "Resume" : "Pause";
}

template <typename Finish>
void togglePause(bool finished, bool& paused, Finish&& finish)
{
  if (finished)
  {
    finish();
  }
  else
  {
    paused = !paused;
  }
}

template <typename Pause, typename QuickDisabled, typename Quick, typename Exit>
void matchActionCard(float width, ImFont* bold, const char* pause,
                     Pause&& onPause, QuickDisabled&& quickDisabled,
                     Quick&& onQuick, Exit&& onExit)
{
  Page::beginCard("##sandbox_match_actions", "", width, Page::DARK, s(), bold);
  // The action card deliberately has no heading or empty heading space.
  ImGui::SetCursorPosY(12 * s());
  float fontSize = 13;
  const float fit = ImGui::GetContentRegionAvail().x;
  float total = actionWidth(pause, bold, fontSize) +
                actionWidth("Quick result", bold, fontSize) +
                actionWidth("Exit", bold, fontSize) + (8 * s());
  if (total > fit)
  {
    fontSize = 12;
  }
  const float pauseWidth = actionWidth(pause, bold, fontSize);
  const float quickWidth = actionWidth("Quick result", bold, fontSize);
  const float exitWidth = actionWidth("Exit", bold, fontSize);
  const float widthScale =
      std::min(1.F, std::max(s(), fit - (9 * s())) /
                        (pauseWidth + quickWidth + exitWidth));
  if (action(pause, bold, true, pauseWidth * widthScale, fontSize))
  {
    onPause();
  }
  ImGui::SameLine(0, 4 * s());
  ImGui::BeginDisabled(quickDisabled());
  if (action("Quick result", bold, false, quickWidth * widthScale, fontSize))
  {
    onQuick();
  }
  ImGui::EndDisabled();
  ImGui::SameLine(0, 4 * s());
  if (action("Exit", bold, false, exitWidth * widthScale, fontSize))
  {
    onExit();
  }
  Page::endCard(s());
}

float controlRowWidth(bool playing, ImFont* font, float gap)
{
  return actionWidth(playing ? "Play menu" : "Control a player", font) +
         (playing ? actionWidth("Hand back", font) + gap : 0.0F);
}

// Fewer toolbar rows leave more height, and so width, for the pitch.
float fittedStageWidth(float capacity, float mainHeight, float viewAspect,
                       float controlWidth, float cameraWidth, float gap)
{
  float stageWidth = capacity;
  for (int pass = 0; pass < 4; ++pass)
  {
    int rows = 3;
    if (stageWidth >= controlWidth + gap + cameraWidth)
    {
      rows = 1;
    }
    else if (stageWidth >= cameraWidth)
    {
      rows = 2;
    }
    stageWidth = std::min(
        capacity,
        std::max(s(), mainHeight - (static_cast<float>(rows) * 38.0F * s()) -
                          (48 * s())) *
            viewAspect);
  }
  return stageWidth;
}

template <typename TakeDisabled, typename Take, typename Menu,
          typename CanHandBack, typename HandBack>
void playerControls(bool playing, ImFont* font, TakeDisabled&& takeDisabled,
                    Take&& take, Menu&& menu, CanHandBack&& canHandBack,
                    HandBack&& handBack)
{
  if (!playing)
  {
    ImGui::BeginDisabled(takeDisabled());
    if (action("Control a player", font))
    {
      take();
    }
    ImGui::EndDisabled();
    return;
  }
  if (action("Play menu", font))
  {
    menu();
  }
  next(actionWidth("Hand back", font));
  ImGui::BeginDisabled(!canHandBack());
  if (action("Hand back", font))
  {
    handBack();
  }
  ImGui::EndDisabled();
}

template <typename OnPick>
void speedCombo(const float& current, OnPick&& onPick)
{
  const auto speedText = std::format("{:g}×", current);
  if (Page::beginCombo("##sandbox_speed", speedText.c_str()))
  {
    for (float speed : MatchSceneTuning::Controls::SPEED_STEPS)
    {
      if (ImGui::Selectable(std::format("{:g}×", speed).c_str(),
                            current == speed))
      {
        onPick(speed);
      }
    }
    ImGui::EndCombo();
  }
}

template <typename OnPick>
void playbackCombo(bool highlightsOnly, OnPick&& onPick)
{
  int playback = highlightsOnly ? 1 : 0;
  if (Page::combo("##sandbox_playback", &playback, "Full match\0Highlights\0"))
  {
    onPick(playback == 1);
  }
}

template <typename OnMode>
void viewCombo(bool flat, const std::function<void(bool)>& setTrueView,
               OnMode&& onMode)
{
  int view = flat ? 0 : 1;
  if (Page::combo("##sandbox_view", &view,
                  "2D\0"
                  "3D\0"))
  {
    if (view == 0 && setTrueView)
    {
      setTrueView(false);
    }
    onMode(view == 0 ? MatchViewMode::PITCH_2D : MatchViewMode::BROADCAST_3D);
  }
}

template <typename Playing, typename OnPick>
void cameraCombo(const MatchCameraMode& current, Playing&& playing,
                 OnPick&& onPick)
{
  constexpr std::array<std::pair<const char*, MatchCameraMode>, 7> cameras{
      {{"Broadcast", MatchCameraMode::BROADCAST},
       {"Tactical", MatchCameraMode::TACTICAL},
       {"End", MatchCameraMode::END},
       {"Player follow", MatchCameraMode::PLAYER_FOLLOW},
       {"Free", MatchCameraMode::FREE},
       {"Director", MatchCameraMode::DIRECTOR},
       {"Play", MatchCameraMode::PLAY}}};
  const char* camera = "Broadcast";
  for (const auto& [label, mode] : cameras)
  {
    if (current == mode)
    {
      camera = label;
    }
  }
  if (!Page::beginCombo("##sandbox_camera", camera))
  {
    return;
  }
  for (const auto& [label, mode] : cameras)
  {
    if ((mode != MatchCameraMode::PLAY || playing()) &&
        ImGui::Selectable(label, current == mode))
    {
      onPick(mode);
    }
  }
  ImGui::EndCombo();
}

template <typename OnClick>
void choiceItem(const char* label, bool selected, OnClick&& onClick)
{
  if (ImGui::Selectable(label, selected))
  {
    onClick();
  }
}

template <typename OnEnter>
void trueViewItem(bool trueView, const std::function<void(bool)>& setTrueView,
                  OnEnter&& onEnter)
{
  if (!ImGui::Selectable("TrueView", trueView))
  {
    return;
  }
  if (setTrueView)
  {
    setTrueView(!trueView);
  }
  if (!trueView)
  {
    onEnter();
  }
}

const MatchEngine& shownMatch(const std::function<const MatchEngine*()>& replay,
                              const MatchEngine& live)
{
  const MatchEngine* shown = replay ? replay() : nullptr;
  return shown == nullptr ? live : *shown;
}

void scoreOverlay(const MatchEngine& shown, const std::string& homeName,
                  const std::string& awayName, ImVec2 origin, ImFont* bold,
                  ImU32 homeColor, ImU32 awayColor)
{
  const auto homeText = std::format("{}  {} - {}  ", abbreviation(homeName),
                                    shown.getHomeScore(), shown.getAwayScore());
  auto awayText = abbreviation(awayName) + "  |  " +
                  MatchClock::clockLabel(shown.getMatchTimeMinutes(),
                                         shown.getPeriod(), false);
  if (shown.hasShootout())
  {
    awayText += std::format(" ({}-{} pens)", shown.getShootoutScore(true),
                            shown.getShootoutScore(false));
  }
  ImGui::PushFont(bold, 14);
  const auto homeSize = ImGui::CalcTextSize(homeText.c_str());
  const auto awaySize = ImGui::CalcTextSize(awayText.c_str());
  auto* draw = ImGui::GetWindowDrawList();
  const ImVec2 at(origin.x + (12 * s()), origin.y + (12 * s()));
  const float swatch = 12 * s();
  const float spacing = 6 * s();
  const float height = homeSize.y + (12 * s());
  draw->AddRectFilled(at,
                      ImVec2(at.x + homeSize.x + awaySize.x + (2 * swatch) +
                                 (3 * spacing) + (16 * s()),
                             at.y + height),
                      Page::DARK);
  float x = at.x + (8 * s());
  const float y = at.y + ((height - swatch) * .5f);
  const auto kit = [&](ImU32 color)
  {
    draw->AddRectFilled(ImVec2(x, y), ImVec2(x + swatch, y + swatch), color);
    draw->AddRect(ImVec2(x, y), ImVec2(x + swatch, y + swatch), Page::CREAM);
    x += swatch + spacing;
  };
  kit(homeColor);
  draw->AddText(ImVec2(x, at.y + (6 * s())), Page::CREAM, homeText.c_str());
  x += homeSize.x + spacing;
  kit(awayColor);
  draw->AddText(ImVec2(x, at.y + (6 * s())), Page::CREAM, awayText.c_str());
  ImGui::PopFont();
}

template <typename Events, typename Timeline>
void matchFooter(float width, ImFont* font, const Events& events,
                 Timeline&& timeline)
{
  ImGui::BeginChild("##sandbox_match_timeline", ImVec2(width, 14 * s()),
                    ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar);
  timeline();
  ImGui::EndChild();
  if (!events().empty())
  {
    ImGui::PushFont(font, 12);
    UI::textFitted(events().back().description, width,
                   ImGui::ColorConvertU32ToFloat4(Page::MUTED));
    ImGui::PopFont();
  }
}

template <typename Left, typename PanelsShown, typename Touchline>
void matchRightColumn(bool columns, ImVec2 size, float gap, bool wideRight,
                      Left&& left, PanelsShown&& panelsShown,
                      Touchline&& touchline)
{
  if (!columns)
  {
    left();
  }
  ImGui::SameLine(0, gap);
  ImGui::BeginChild(
      "##sandbox_match_right", size, ImGuiChildFlags_AlwaysUseWindowPadding,
      wideRight
          ? ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
          : ImGuiWindowFlags_None);
  if (panelsShown())
  {
    touchline(std::max(s(), ImGui::GetContentRegionAvail().x), size.y);
  }
  ImGui::EndChild();
}
}  // namespace

void MatchScene::loadSandboxFonts()
{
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
  sandbox_regular = font("Manrope-Regular.ttf", 16);
  sandbox_bold = font("Manrope-Bold.ttf", 14);
}

void MatchScene::renderSandboxOverview(float width)
{
  if (!sandbox.has_value() || !engine)
  {
    return;
  }
  Page::beginCard("##sandbox_overview", "MATCH OVERVIEW", width, Page::LIGHT,
                  s(), sandbox_bold);
  overviewTabs(sandbox_tab, sandbox_bold,
               [this](int tab)
               {
                 sandbox_tab = tab;
                 if (tab == 2 && managed_is_home.has_value())
                 {
                   analysis_panel.openNow(guiView->getController(), *engine,
                                          home_team_id, away_team_id);
                 }
                 if (tab != 2)
                 {
                   analysis_panel.close();
                 }
                 if (tab != 3 && sandbox->set_debugger)
                 {
                   sandbox->set_debugger(false);
                 }
               });
  if (sandbox->engine_tools_visible)
  {
    sandbox->engine_tools_visible(sandbox_tab == 3);
  }
  ImGui::PushFont(sandbox_regular, 13);
  if (sandbox_tab == 0)
  {
    statsTable(engine->getStats(), home_name, away_name);
  }
  else if (sandbox_tab == 1)
  {
    ImGui::Checkbox("Show all events", &show_all_events);
    refreshVisibleEvents();
    eventFeed(engine->getEvents(), visible_events);
  }
  else if (sandbox_tab == 2)
  {
    if (managed_is_home.has_value())
    {
      analysis_panel.renderEmbedded();
    }
    else
    {
      ImGui::TextWrapped("Analysis is available for a managed side.");
    }
  }
  ImGui::PopFont();
  if (sandbox_tab == 3 && sandbox->on_side_panel)
  {
    ImGui::PushTextWrapPos(0);
    sandbox->on_side_panel(*engine, is_paused);
    ImGui::PopTextWrapPos();
  }
  Page::endCard(s());
}

void MatchScene::renderSandboxRoster()
{
  Page::tracked(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(),
                sandbox_bold, "ON-PITCH XI", 14, s());
  ImGui::Dummy(ImVec2(0, 24 * s()));
  ImGui::PushFont(sandbox_regular, 12);
  ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(s(), 4 * s()));
  if (ImGui::BeginTable("##sandbox_xi", 5,
                        ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders |
                            ImGuiTableFlags_SizingStretchProp))
  {
    const std::array<const char*, 5> headers{"PLAYER", "POS", "ROL", "RAT",
                                             "CON"};
    for (int col = 0; col < 5; ++col)
    {
      ImGui::TableSetupColumn(headers[static_cast<std::size_t>(col)],
                              ImGuiTableColumnFlags_WidthStretch,
                              col == 0 ? 40.F : 15.F);
    }
    ImGui::TableNextRow(ImGuiTableRowFlags_Headers, 28 * s());
    ImGui::PushFont(sandbox_bold, 11);
    for (int column = 0; column < 5; ++column)
    {
      rosterCell(headers[static_cast<std::size_t>(column)], nullptr,
                 std::nullopt, column == 0);
    }
    ImGui::PopFont();
    const bool home = managed_is_home.value_or(true);
    for (const auto& player : engine->getPlayers())
    {
      if ((player.player == nullptr) || !player.onPitch ||
          player.isHomeTeam != home)
      {
        continue;
      }
      ImGui::TableNextRow(ImGuiTableRowFlags_None, 28 * s());
      rosterCell(player.player->getLastName(), player.player->getName().c_str(),
                 player.isGoalkeeper ? Page::LIME : teamColor(home));
      rosterCell(RoleUtils::shortName(player.player->getRole()));
      const auto role =
          player.formationSlot >= 0
              ? engine->getSlotRole(
                    home, static_cast<std::size_t>(player.formationSlot))
              : TacticalRole::Standard;
      const char* roleName = LOC(Tactics::roleKey(role));
      rosterCell(roleCode(roleName), roleName);
      const auto* rating = engine->findPlayerStats(player.player->getId());
      rosterCell((rating != nullptr) ? std::format("{:.1f}", rating->rating)
                                     : "-");
      rosterCell(std::format("{:.0f}%", player.stamina * 100));
    }
    ImGui::EndTable();
  }
  ImGui::PopStyleVar();
  ImGui::PopFont();
}

void MatchScene::renderSandboxDetail(float width, float height)
{
  beginFixed(
      "##sandbox_right_detail",
      detailTitle(play_confirm || play_menu, show_tactics, show_substitutions),
      ImVec2(width, height), sandbox_bold, play_confirm || play_menu);
  if (play_confirm)
  {
    renderPlayConfirm();
  }
  else if (play_menu)
  {
    renderPlayMenu();
  }
  else if (show_substitutions)
  {
    renderSubstitutionsModal();
  }
  else if (show_tactics)
  {
    renderTacticsModal();
  }
  else if (sandbox->on_debug_panel)
  {
    ImGui::BeginChild("##sandbox_debugger",
                      ImVec2(std::max(s(), ImGui::GetContentRegionAvail().x),
                             ImGui::GetContentRegionAvail().y),
                      ImGuiChildFlags_None,
                      ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::PushTextWrapPos(0);
    sandbox->on_debug_panel(*engine, is_paused);
    ImGui::PopTextWrapPos();
    ImGui::EndChild();
  }
  Page::endCard(s());
}

void MatchScene::renderSandboxDelegate()
{
  if (ImGui::CollapsingHeader("Delegate"))
  {
    ImGui::BeginDisabled(!managed_is_home.has_value());
    if (ImGui::Checkbox("Assistant handles substitutions",
                        &assistant_substitutions))
    {
      guiView->getController().setDutyOwner(
          Duty::Substitutions,
          assistant_substitutions ? DutyOwner::Assistant : DutyOwner::Manager);
      applySubstitutionPolicy();
    }
    if (bool fixes = guiView->getController().getAssistantFixesLineup();
        ImGui::Checkbox("Assistant fixes invalid lineup", &fixes))
    {
      guiView->getController().setAssistantFixesLineup(fixes);
    }
    ImGui::EndDisabled();
  }
}

void MatchScene::renderSandboxTouchline(float width, float height)
{
  if (!sandbox.has_value() || !engine)
  {
    return;
  }
  // Team talks remain automatic, but use the page rather than a floating modal.
  if (const bool debugger =
          sandbox->debugger_visible && sandbox->debugger_visible();
      play_confirm || play_menu || show_tactics || show_substitutions ||
      debugger)
  {
    renderSandboxDetail(width, height);
    return;
  }
  Page::beginCard("##sandbox_touchline", "TOUCHLINE", width, Page::LIGHT, s(),
                  sandbox_bold);
  {
    ImGui::BeginDisabled(!managed_is_home.has_value() || match_finished ||
                         team_talk.isOpen());
    if (action("Tactics", sandbox_bold))
    {
      showTactics(true);
    }
    constexpr const char* subs = "Substitutions";
    next(actionWidth(subs, sandbox_bold));
    if (action(subs, sandbox_bold))
    {
      showSubstitutions(true);
    }
    ImGui::SetNextItemWidth(-1);
    shoutsCombo(MatchShoutsBar::available(*engine),
                [this](std::size_t index)
                {
                  if (auto context = touchline())
                  {
                    MatchShoutsBar::shout(*context, index);
                  }
                });
    ImGui::EndDisabled();
    ImGui::Dummy(ImVec2(0, 6 * s()));
    renderSandboxRoster();
    renderSandboxDelegate();
    if (!substitution_status.empty())
    {
      ImGui::TextWrapped("%s", substitution_status.c_str());
    }
  }
  Page::endCard(s());
}

void MatchScene::renderSandboxActions(float width)
{
  const auto pauseMatch = [this]
  { togglePause(match_finished, is_paused, [this] { finishMatch(); }); };
  matchActionCard(
      width, sandbox_bold, pauseLabel(match_finished, is_paused), pauseMatch,
      [this] { return play.isActive() || match_finished; },
      [this] { quickResult(); }, [this] { guiView->popScene(); });
}

void MatchScene::renderSandboxLeft(bool columns, float normalSide,
                                   ImVec2 available, float gap)
{
  const float columnWidth = columns ? normalSide : (available.x - gap) / 2;
  ImGui::BeginChild(
      "##sandbox_match_left",
      ImVec2(columnWidth, columns ? available.y : available.y * .38f),
      ImGuiChildFlags_AlwaysUseWindowPadding);
  const float width = ImGui::GetContentRegionAvail().x;
  matchHeader(home_name, away_name, managed_is_home.value_or(true), width,
              sandbox_bold, sandbox_regular);
  renderSandboxActions(width);
  if (!quick_result.valid())
  {
    renderSandboxOverview(width);
  }
  ImGui::EndChild();
}

void MatchScene::renderSandboxStage(float middleWidth, float mainHeight,
                                    float viewAspect, float gap, bool wideRight)
{
  ImGui::BeginChild(
      "##sandbox_match_stage", ImVec2(middleWidth, mainHeight),
      ImGuiChildFlags_AlwaysUseWindowPadding,
      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
  const float capacity = std::max(1.0F, middleWidth);
  ImGui::PushFont(sandbox_regular, 14);
  const float cameraWidth =
      ImGui::CalcTextSize("Camera:").x + (430 * s()) + (5 * gap);
  ImGui::PopFont();
  const float controlWidth =
      controlRowWidth(play.isActive(), sandbox_regular, gap);
  const float stageWidth = fittedStageWidth(capacity, mainHeight, viewAspect,
                                            controlWidth, cameraWidth, gap);
  const ImVec2 toolbarStart = ImGui::GetCursorScreenPos();
  playerControls(
      play.isActive(), sandbox_regular, [this]
      { return !canTakeControl() || match_finished || team_talk.isOpen(); },
      [this] { requestTakeControl(); }, [this] { openPlayMenu(); },
      [this] { return canHandBack(); }, [this] { handBack(); });
  // One font and frame height across actions and camera dropdowns.
  ImGui::PushFont(sandbox_regular, 14);
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                      ImVec2(8 * s(), (32 * s() - ImGui::GetFontSize()) * .5f));
  if (ImGui::GetItemRectMax().x + gap + cameraWidth <=
      toolbarStart.x + stageWidth)
  {
    ImGui::SameLine(std::max(0.0F, stageWidth - cameraWidth));
  }
  else
  {
    ImGui::SetCursorPosX(std::max(0.0F, stageWidth - cameraWidth));
  }
  ImGui::BeginGroup();
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted("Camera:");
  next(66 * s(), toolbarStart.x + stageWidth);
  ImGui::SetNextItemWidth(66 * s());
  ImGui::BeginDisabled(play.isActive());
  speedCombo(match_speed, [this](float speed) { setPlaybackSpeed(speed); });
  next(112 * s(), toolbarStart.x + stageWidth);
  ImGui::SetNextItemWidth(112 * s());
  playbackCombo(highlights_only,
                [this](bool highlights) { setHighlightsOnly(highlights); });
  ImGui::EndDisabled();
  next(62 * s(), toolbarStart.x + stageWidth);
  ImGui::SetNextItemWidth(62 * s());
  viewCombo(view_mode == MatchViewMode::PITCH_2D && !sandboxTrueView(),
            sandbox->set_true_view,
            [this](MatchViewMode mode) { setViewMode(mode); });
  const bool view2D =
      view_mode == MatchViewMode::PITCH_2D && !sandboxTrueView();
  next(118 * s(), toolbarStart.x + stageWidth);
  ImGui::SetNextItemWidth(118 * s());
  ImGui::BeginDisabled(view2D);
  cameraCombo(
      camera_mode, [this] { return play.isActive(); },
      [this](MatchCameraMode mode) { setCameraMode(mode); });
  ImGui::EndDisabled();
  next(72 * s(), toolbarStart.x + stageWidth);
  ImGui::SetNextItemWidth(72 * s());
  ImGui::SetNextWindowSizeConstraints(ImVec2(220 * s(), 0),
                                      ImVec2(FLT_MAX, FLT_MAX));
  if (Page::beginCombo("##sandbox_more", "More", ImGuiComboFlags_HeightLargest))
  {
    choiceItem("Player names", show_player_names,
               [this] { show_player_names = !show_player_names; });
    trueViewItem(sandboxTrueView(), sandbox->set_true_view,
                 [this]
                 {
                   setViewMode(MatchViewMode::BROADCAST_3D);
                   sandbox_tab = 3;
                 });
    choiceItem("Pressure map", pressure_overlay,
               [this] { pressure_overlay = !pressure_overlay; });
    choiceItem("Day look", day_look, [this] { day_look = !day_look; });
    choiceItem("Pitch focus", pitch_focus,
               [this] { setPitchFocus(!pitch_focus); });
    choiceItem("Show side panels", !side_panels_hidden,
               [this] { setSidePanelsHidden(!side_panels_hidden); });
    if (!view2D && camera_mode == MatchCameraMode::FREE &&
        ImGui::Selectable("Follow ball", free_follow_ball))
    {
      setFreeFollowBall(!free_follow_ball);
    }
    ImGui::EndCombo();
  }
  ImGui::EndGroup();
  ImGui::PopStyleVar();
  ImGui::PopFont();
  const float toolbarHeight = ImGui::GetCursorScreenPos().y - toolbarStart.y;
  if (!wideRight)
  {
    sandbox_normal_toolbar = std::max(32.0F, toolbarHeight / s());
  }
  const float pitchHeight =
      std::max(s(), mainHeight - toolbarHeight - (48 * s()));
  const float pitchWidth = std::min(stageWidth, pitchHeight * viewAspect);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  renderPitch(ImVec2(pitchWidth, pitchWidth / viewAspect));
  const MatchEngine& shown = shownMatch(sandbox->shown_engine, *engine);
  if (team_talk.isOpen())
  {
    ImGui::SetCursorScreenPos(origin);
    beginFixed("##sandbox_pitch_talk", "TEAM TALK",
               ImVec2(pitchWidth, pitchWidth / viewAspect), sandbox_bold);
    team_talk.renderForMatch(guiView->getController(), *engine, home_team_id,
                             away_team_id, true);
    if (!team_talk.isOpen() && !match_finished)
    {
      is_paused = false;
      paused_for_dialog = false;
    }
    Page::endCard(s());
  }
  else
  {
    scoreOverlay(shown, home_name, away_name, origin, sandbox_bold,
                 teamColor(true), teamColor(false));
  }
  matchFooter(
      pitchWidth, sandbox_regular, [this]() -> decltype(auto)
      { return engine->getEvents(); }, [this] { renderTimeline(); });
  ImGui::EndChild();
}

void MatchScene::prepareSandboxAnalysis()
{
  const bool analysisWasOpen = analysis_panel.isOpen();
  analysis_panel.prepareForMatch(
      guiView->getController(), *engine, home_team_id, away_team_id,
      team_talk.isOpen() || show_tactics || show_substitutions);
  if (!analysisWasOpen && analysis_panel.isOpen())
  {
    sandbox_tab = 2;
  }
}

void MatchScene::renderSandboxMatch()
{
  if (sandbox_regular == nullptr)
  {
    sandbox_regular = ImGui::GetFont();
  }
  if (sandbox_bold == nullptr)
  {
    sandbox_bold = sandbox_regular;
  }
  auto colours = Theme::palette();
  const auto colour = [](ImU32 value)
  { return ImGui::ColorConvertU32ToFloat4(value); };
  colours.background = colour(Page::PAGE);
  colours.sidebar = colour(Page::DARK);
  colours.surface = colour(Page::LIGHT);
  colours.raised = colour(Page::DARK);
  colours.border = colour(Page::RULE);
  colours.text = colour(Page::CREAM);
  colours.muted = colour(Page::MUTED);
  colours.faint = colour(Page::MUTED);
  colours.accent = colour(Page::LIME);
  colours.on_accent = colour(Page::INK);
  const Theme::ScopedPalette palette(colours);
  const Page::Style style(sandbox_regular, s());
  const auto* viewport = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport->WorkPos);
  ImGui::SetNextWindowSize(viewport->WorkSize);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, Page::PAGE);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6 * s(), 6 * s()));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
  ImGui::Begin("##sandbox_match", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoScrollbar |
                   ImGuiWindowFlags_NoScrollWithMouse |
                   ImGuiWindowFlags_NoBringToFrontOnFocus);
  ImGui::PopStyleVar(2);
  ImGui::PopStyleColor();
  if (!engine || quick_result.valid())
  {
    unavailableMatch(
        !engine && !lineup_problems.empty(),
        [this] { return quick_result.valid(); }, sandbox_bold,
        [this] { renderLineupGate(); }, [this] { renderQuickResultProgress(); },
        [this] { guiView->popScene(); });
    return;
  }
  openPendingPanel(
      play_menu, play_menu_next, PlayMenuNext::NONE, PlayMenuNext::TACTICS,
      [this] { showTactics(true); }, [this] { showSubstitutions(true); });
  team_talk.prepareForMatch(guiView->getController(), *engine, home_team_id,
                            away_team_id);
  const bool debugger =
      sandbox->debugger_visible && sandbox->debugger_visible();
  prepareSandboxTab(sandbox_ui_ready, sandbox_tab, debugger);
  const float viewAspect =
      view_mode == MatchViewMode::PITCH_2D && !sandboxTrueView()
          ? stadiumAspectRatio2D()
          : 1100.0F / 730.0F;
  const ImVec2 available = ImGui::GetContentRegionAvail();
  const float gap = 6 * s();
  const bool columns = available.x >= 1000 * s();
  const bool focus = (pitch_focus || side_panels_hidden) &&
                     !team_talk.isOpen() && !play_confirm && !play_menu &&
                     !show_tactics && !show_substitutions;
  const bool wideRight = debugger || show_tactics || show_substitutions ||
                         play_confirm || play_menu;
  const ColumnWidths widths =
      columnWidths(available, gap, sandbox_normal_toolbar, viewAspect,
                   wideRight, !focus && columns);
  const float normalSide = widths.side;
  const float rightWidth = widths.right;
  const float middleWidth = widths.middle;
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
  const auto left = [this, &columns, &normalSide, &available, &gap]
  { renderSandboxLeft(columns, normalSide, available, gap); };
  if (!focus && columns)
  {
    left();
    if (quick_result.valid())
    {
      ImGui::PopStyleVar();
      ImGui::End();
      return;
    }
    ImGui::SameLine(0, gap);
  }
  const float mainHeight = columns || focus ? available.y : available.y * .60f;
  renderSandboxStage(middleWidth, mainHeight, viewAspect, gap, wideRight);
  if (!focus)
  {
    const ImVec2 size(columns ? rightWidth : (available.x - gap) / 2,
                      columns ? available.y : available.y * .38f);
    matchRightColumn(
        columns, size, gap, wideRight, left,
        [this, &wideRight] { return !side_panels_hidden || wideRight; },
        [this](float width, float height)
        { renderSandboxTouchline(width, height); });
  }
  ImGui::PopStyleVar();
  prepareSandboxAnalysis();
  ImGui::End();

  renderSandboxTools();
}
