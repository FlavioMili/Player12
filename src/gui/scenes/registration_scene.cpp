// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/scenes/registration_scene.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <format>
#include <span>
#include <utility>

#include "database/gamedata.h"
#include "global/language_manager.h"
#include "gui/gui_view.h"
#include "gui/widgets/format.h"
#include "gui/widgets/theme.h"
#include "gui/widgets/widgets.h"
#include "model/inbox.h"
#include "model/role_utils.h"

namespace
{
constexpr float SCOPE_WIDTH = 360.0f;

enum class Column : int
{
  NAME = 0,
  POS,
  AGE,
  RATING,
  TRAINING,
  STATE,
  ACTION,
  COUNT
};
constexpr auto COLUMN_COUNT = static_cast<std::size_t>(Column::COUNT);

// Columns hide from the highest priority number down as the card narrows.
constexpr std::array<UI::Column, COLUMN_COUNT> COLUMNS = {{
    {"REG_COL_NAME", 0.0f, 0},
    {"REG_COL_POS", 52.0f, 1},
    {"REG_COL_AGE", 44.0f, 1},
    {"REG_COL_RATING", 60.0f, 2},
    {"REG_COL_TRAINING", 220.0f, 3},
    {"REG_COL_STATE", 130.0f, 0},
    {"REG_COL_ACTION", 150.0f, 0},
}};

std::string problemText(RegistrationProblem problem,
                        const RegistrationRules& rules)
{
  return formatLocalized(
      registrationProblemKey(problem),
      {std::to_string(registrationProblemNumber(problem, rules))});
}

const char* scopeKey(RegistrationScope scope)
{
  return scope == RegistrationScope::League ? "REG_SCOPE_LEAGUE"
                                            : "REG_SCOPE_CONTINENTAL";
}

std::string trainingText(const RegistrationCandidate& player)
{
  std::string text;
  const auto add = [&text](const char* key)
  {
    if (!text.empty()) text += "  ·  ";
    text += LOC(key);
  };
  if (player.club_trained)
    add("REG_CLUB_TRAINED");
  else if (player.homegrown)
    add("REG_HOMEGROWN");
  if (player.foreign) add("REG_FOREIGN");
  return text.empty() ? std::string("–") : text;
}

const char* stateKey(const RegistrationMember& member)
{
  if (member.registered) return "REG_STATE_REGISTERED";
  return member.player.needs_place ? "REG_STATE_OUT" : "REG_STATE_EXEMPT";
}

ImVec4 stateColor(const RegistrationMember& member)
{
  const Theme::Palette& palette = Theme::palette();
  if (member.registered) return palette.positive;
  return member.player.needs_place ? palette.warning : palette.muted;
}

/** When the list binds and until when it can change. */
std::string deadlineNote(const RegistrationOverview& overview)
{
  if (overview.phase == RegistrationPhase::Open)
    return formatLocalized("REG_NOTE_OPEN", {overview.deadline->toString()});
  if (overview.winter)
    return formatLocalized("REG_NOTE_WINTER", {overview.deadline->toString()});
  return LOC(overview.phase == RegistrationPhase::Season ? "REG_NOTE_CLOSED"
                                                         : "REG_NOTE_FINAL");
}

std::string exemptNote(const RegistrationRules& rules)
{
  if (rules.exempt_club_seasons > 0)
    return formatLocalized("REG_NOTE_EXEMPT_CLUB",
                           {std::to_string(rules.exempt_age),
                            std::to_string(rules.exempt_club_seasons)});
  return formatLocalized("REG_NOTE_EXEMPT", {std::to_string(rules.exempt_age)});
}

void appendNotes(std::vector<std::string>& notes,
                 const RegistrationOverview& overview)
{
  notes.emplace_back(deadlineNote(overview));
  if (overview.phase == RegistrationPhase::Open && !overview.touched)
    notes.emplace_back(LOC("REG_NOTE_UNTOUCHED"));
  if (const auto without_place = std::ranges::count_if(
          overview.members, [](const RegistrationMember& member)
          { return !member.registered && member.player.needs_place; });
      without_place > 0)
    notes.emplace_back(formatLocalized("REG_NOTE_WITHOUT_PLACE",
                                       {std::to_string(without_place)}));
  if (overview.blocked_places > 0)
    notes.emplace_back(formatLocalized(
        "REG_NOTE_BLOCKED", {std::to_string(overview.blocked_places)}));
  if (overview.winter && overview.rules.winter_changes > 0)
    notes.emplace_back(formatLocalized(
        "REG_NOTE_CHANGES", {std::to_string(overview.used.new_names),
                             std::to_string(overview.rules.winter_changes)}));
  if (overview.rules.exempt_age > 0)
    notes.emplace_back(exemptNote(overview.rules));
}

/** The register or remove button of a row; true when pressed. */
bool placeButton(bool registered, const std::string& reason)
{
  const char* label = LOC(registered ? "REG_REMOVE" : "REG_REGISTER");
  const bool pressed =
      UI::secondaryButton(label, ImVec2(ImGui::GetContentRegionAvail().x, 0.0f),
                          UI::ButtonSize::COMPACT);
  if (!reason.empty() && ImGui::IsItemHovered())
    ImGui::SetTooltip("%s", reason.c_str());
  return pressed;
}

/** One table line; true when its button was pressed. */
template <class Row>
bool playerRow(const Row& row, UI::ColumnMask mask, GUIView* view)
{
  using enum Column;
  const auto cell = [mask](Column column)
  { return UI::cell(mask, std::to_underlying(column)); };
  const Theme::Palette& palette = Theme::palette();
  const RegistrationMember& member = row.member;
  bool pressed = false;
  ImGui::PushID(static_cast<int>(member.player.id));
  ImGui::TableNextRow(ImGuiTableRowFlags_None,
                      UI::buttonHeight(UI::ButtonSize::COMPACT));
  if (cell(NAME) && UI::link(row.name.c_str(), "name"))
    Navigation::openPlayer(view, member.player.id);
  if (cell(POS)) ImGui::TextColored(palette.muted, "%s", row.role.c_str());
  if (cell(AGE)) ImGui::Text("%d", member.player.age);
  if (cell(RATING)) UI::ratingChip(member.player.strength);
  if (cell(TRAINING))
    UI::textFitted(row.training, ImGui::GetContentRegionAvail().x,
                   palette.muted);
  if (cell(STATE))
    UI::textFitted(row.state, ImGui::GetContentRegionAvail().x,
                   stateColor(member));
  if (cell(ACTION) && member.player.needs_place)
    pressed = placeButton(member.registered, row.reason);
  ImGui::PopID();
  return pressed;
}
}  // namespace

RegistrationScene::RegistrationScene(GUIView* parent) : ManagementScene(parent)
{
}

void RegistrationScene::update(float /*deltaTime*/)
{
  // The list is refreshed on scene entry and after explicit actions.
}

void RegistrationScene::refresh()
{
  const GameController& controller = guiView->getController();
  cached_date = controller.getCurrentDate();
  scopes.clear();
  rows.clear();
  notes.clear();
  overview = {};
  subtitle = LOC("REG_SUBTITLE");
  if (!controller.hasSelectedTeam()) return;
  for (const RegistrationScope candidate : REGISTRATION_SCOPES)
    if (controller.getRegistration(candidate).available)
      scopes.push_back(candidate);
  if (scopes.empty()) return;
  if (!std::ranges::contains(scopes, scope)) scope = scopes.front();
  overview = controller.getRegistration(scope);

  const auto data = controller.getGameData();
  for (const RegistrationMember& member : overview.members)
  {
    const auto player = data->getPlayer(member.player.id);
    if (!player) continue;
    Row row;
    row.member = member;
    row.name = player->get().getName();
    row.role = RoleUtils::shortName(member.player.role);
    row.training = trainingText(member.player);
    row.state = LOC(stateKey(member));
    if (member.problem != RegistrationProblem::None)
      row.reason = problemText(member.problem, overview.rules);
    rows.push_back(std::move(row));
  }
  table_title =
      formatLocalized("REG_CARD_PLAYERS", {std::to_string(rows.size())});

  appendNotes(notes, overview);
}

void RegistrationScene::renderContent()
{
  const GameController& controller = guiView->getController();
  if (!controller.hasSelectedTeam()) return;
  if (!(cached_date == controller.getCurrentDate())) refresh();
  UI::pageHeader(LOC("REG_TITLE"), subtitle.c_str());
  if (scopes.empty())
  {
    UI::emptyState(LOC("REG_EMPTY_TITLE"), LOC("REG_EMPTY_BODY"));
    return;
  }
  if (scopes.size() > 1)
  {
    const std::array<const char*, 2> labels = {LOC(scopeKey(scopes[0])),
                                               LOC(scopeKey(scopes[1]))};
    int selected = scope == scopes[0] ? 0 : 1;
    if (const float width = std::min(SCOPE_WIDTH * Theme::scale(),
                                     ImGui::GetContentRegionAvail().x);
        UI::segmented("registration_scope", selected, labels, width))
    {
      scope = scopes[static_cast<std::size_t>(selected)];
      refresh();
    }
    ImGui::Dummy(ImVec2(0.0f, Theme::Space::XS * Theme::scale()));
  }
  renderTiles();
  ImGui::Dummy(ImVec2(0.0f, Theme::Space::XS * Theme::scale()));
  renderStatusCard();
  renderTable();
  // Applied after drawing: it rebuilds the rows.
  if (pending.has_value())
  {
    const PlayerID player_id = *pending;
    pending.reset();
    if (const auto row = std::ranges::find_if(
            rows, [player_id](const Row& candidate)
            { return candidate.member.player.id == player_id; });
        row != rows.end())
      toggle(*row);
  }
}

void RegistrationScene::renderTiles() const
{
  const Theme::Palette& palette = Theme::palette();
  const RegistrationRules& rules = overview.rules;
  const RegistrationCount& used = overview.used;
  struct Tile
  {
    const char* id;
    const char* caption;
    std::string value;
    std::string note;
    bool full = false;
  };
  std::vector<Tile> tiles;
  if (rules.squad_size > 0)
  {
    tiles.emplace_back(Tile{"reg_places", LOC("REG_TILE_PLACES"),
                            std::format("{}/{}", used.total, rules.squad_size),
                            LOC("REG_TILE_PLACES_NOTE"),
                            used.total >= rules.squad_size});
    if (rules.homegrown_min > 0)
      tiles.emplace_back(
          Tile{"reg_homegrown", LOC("REG_TILE_HOMEGROWN"),
               std::to_string(used.homegrown),
               formatLocalized("REG_TILE_KEPT_NOTE",
                               {std::to_string(rules.homegrown_min)}),
               false});
    if (rules.club_trained_min > 0)
      tiles.emplace_back(
          Tile{"reg_club", LOC("REG_TILE_CLUB_TRAINED"),
               std::to_string(used.club_trained),
               formatLocalized("REG_TILE_KEPT_NOTE",
                               {std::to_string(rules.club_trained_min)}),
               false});
  }
  if (rules.foreign_limit.has_value())
    tiles.emplace_back(Tile{
        "reg_foreign", LOC("REG_TILE_FOREIGN"),
        std::format("{}/{}", used.foreign, *rules.foreign_limit),
        LOC("REG_TILE_FOREIGN_NOTE"), used.foreign >= *rules.foreign_limit});
  tiles.emplace_back(Tile{
      "reg_deadline", LOC("REG_TILE_DEADLINE"),
      overview.deadline ? Format::dayMonth(*overview.deadline)
                        : std::string("–"),
      LOC(overview.window_open ? "REG_TILE_LIST_OPEN" : "REG_TILE_LIST_CLOSED"),
      false});
  UI::TileRow row(static_cast<int>(tiles.size()));
  for (const Tile& tile : tiles)
  {
    row.next();
    UI::statTile(tile.id, tile.caption, tile.value.c_str(), tile.note.c_str(),
                 tile.full ? palette.warning : palette.text, row.width());
  }
}

void RegistrationScene::renderStatusCard()
{
  const Theme::Palette& palette = Theme::palette();
  UI::beginAutoHeightCard("reg_status_card", LOC("REG_CARD_STATUS"));
  ImGui::PushTextWrapPos(0.0f);
  for (std::size_t i = 0; i < notes.size(); ++i)
    ImGui::TextColored(i == 0 ? palette.text : palette.muted, "%s",
                       notes[i].c_str());
  ImGui::PopTextWrapPos();
  ImGui::Dummy(ImVec2(0.0f, Theme::Space::XS * Theme::scale()));
  if (UI::primaryButton(LOC("REG_AUTO_PICK"))) autoPick();
  if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
    ImGui::SetTooltip("%s", LOC("REG_AUTO_PICK_HELP"));
  UI::endCard();
}

void RegistrationScene::renderTable()
{
  UI::beginAutoHeightCard("reg_players_card", table_title.c_str());
  if (rows.empty())
  {
    UI::emptyState(LOC("REG_NO_PLAYERS_TITLE"), LOC("REG_NO_PLAYERS_BODY"));
    UI::endCard();
    return;
  }
  std::array<UI::Column, COLUMN_COUNT> localized = COLUMNS;
  for (UI::Column& column : localized) column.label = LOC(column.label);
  const std::span<const UI::Column> columns(localized);
  if (const UI::ColumnMask mask =
          UI::fitColumns(columns, ImGui::GetContentRegionAvail().x);
      UI::beginResponsiveTable(
          "registration", columns, mask,
          ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH))
  {
    for (const Row& row : rows)
      if (playerRow(row, mask, guiView)) pending = row.member.player.id;
    ImGui::EndTable();
  }
  UI::endCard();
}

void RegistrationScene::toggle(const Row& row)
{
  GameController& controller = guiView->getController();
  const std::string name = row.name;
  const bool add = !row.member.registered;
  const RegistrationProblem problem =
      controller.setPlayerRegistered(scope, row.member.player.id, add);
  if (problem == RegistrationProblem::None)
    showToast(
        formatLocalized(add ? "REG_TOAST_ADDED" : "REG_TOAST_REMOVED", {name}));
  else
    showToast(problemText(problem, overview.rules), true);
  refresh();
}

void RegistrationScene::autoPick()
{
  if (const RegistrationProblem problem =
          guiView->getController().autoPickRegistration(scope);
      problem == RegistrationProblem::None)
    showToast(LOC("REG_TOAST_AUTO"));
  else
    showToast(problemText(problem, overview.rules), true);
  refresh();
}
