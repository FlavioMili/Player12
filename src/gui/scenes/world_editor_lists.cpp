// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <format>

#include "database/runtime_editor.h"
#include "database/world/world_edit.h"
#include "database/world/world_json.h"
#include "database/world/world_schema.h"
#include "global/language_manager.h"
#include "gui/scenes/world_editor_state.h"
#include "gui/widgets/theme.h"

using json = nlohmann::json;
using World::Kind;
using State = WorldEditorScene::State;
using Page = State::Page;
using namespace WorldEditorUi;

namespace
{
constexpr int SEARCH_CHARS = 128;

/** Entities of the @p parent kind, sorted by name, for the list filter. */
void addParentOptions(State& state, Kind parent)
{
  for (const json& item : state.doc.section(parent))
  {
    state.parent_options.emplace_back(World::entityId(item),
                                      World::entityName(parent, item));
  }
  std::ranges::sort(
      state.parent_options, [](const auto& a, const auto& b)
      { return World::normalise(a.second) < World::normalise(b.second); });
}

/** How many entities belong to each one listed on the @p kind page. */
void countChildren(State& state, Kind kind)
{
  using enum World::Kind;
  if (const bool leagues = kind == League; leagues || kind == Club)
  {
    for (const json& item : state.doc.section(leagues ? Club : Player))
    {
      ++state.counts[integer(item, leagues ? "league_id" : "team_id")];
    }
  }
  else if (kind == Language || kind == Region || kind == Confederation)
  {
    const bool regions = kind == Confederation;
    for (const json& item : state.doc.section(regions ? Region : Country))
    {
      const char* count_key = nullptr;
      if (regions)
      {
        count_key = "confederation_id";
      }
      else if (kind == Language)
      {
        count_key = "language";
      }
      else
      {
        count_key = "region_id";
      }
      ++state.counts[integer(item, count_key)];
    }
  }
}
}  // namespace

void State::add()
{
  const auto k = kind();
  if (!k)
  {
    return;
  }
  std::optional<std::int64_t> parent;
  if (parent_filter > 0 && !World::parentKey(*k).empty())
  {
    parent = parent_filter;
  }
  snapshot();
  const std::int64_t key = World::create(doc, *k, parent);
  if (key < 0)
  {
    undo.pop_back();
    notify(LOC(*k == Kind::Travel ? "WORLD_ERR_NEED_CITIES"
                                  : "WORLD_ERR_NO_FREE_ID"),
           true);
    return;
  }
  search.clear();
  changed();
  select(*k, key);
}

void State::duplicateSelected()
{
  const auto k = kind();
  if (!k || selected < 0)
  {
    return;
  }
  snapshot();
  const std::int64_t key = World::duplicate(doc, *k, selected);
  if (key < 0)
  {
    undo.pop_back();
    notify(LOC("WORLD_ERR_NO_FREE_ID"), true);
    return;
  }
  changed();
  select(*k, key);
}

void State::removeSelected()
{
  const auto k = kind();
  if (!k || selected < 0)
  {
    return;
  }
  snapshot();
  World::removeEntity(doc, *k, selected);
  const std::int64_t removed = selected;
  std::erase_if(conflicts,
                [&k, &removed](const World::Conflict& conflict)
                {
                  return conflict.kind == *k &&
                         (*k == Kind::Travel || conflict.base_id == removed);
                });
  std::erase_if(duplicates,
                [&k, &removed](const World::PossibleDuplicate& duplicate)
                {
                  return duplicate.kind == *k &&
                         (duplicate.base_id == removed ||
                          duplicate.incoming_id == removed);
                });
  selected = -1;
  settleConflicts();
}

void State::rebuildRows()
{
  rows_dirty = false;
  rows.clear();
  parent_options.clear();
  counts.clear();
  const auto k = kind();
  if (!k)
  {
    return;
  }
  const std::string needle = World::normalise(search);
  const std::string_view parent_key = World::parentKey(*k);
  const json& section = doc.section(*k);
  for (std::size_t i = 0; i < section.size(); ++i)
  {
    const json& item = section[i];
    if (parent_filter >= 0 && !parent_key.empty() &&
        integer(item, std::string(parent_key).c_str()) != parent_filter)
    {
      continue;
    }
    if (!needle.empty() &&
        !World::normalise(World::entityName(*k, item)).contains(needle))
    {
      continue;
    }
    rows.push_back(static_cast<std::uint32_t>(i));
  }
  if (const auto parent = World::parentKind(*k))
  {
    addParentOptions(*this, *parent);
  }
  countChildren(*this, *k);
}

namespace
{
bool inputText(const char* id, const char* hint, std::string& text)
{
  std::array<char, SEARCH_CHARS> buffer{};
  std::format_to_n(buffer.data(), buffer.size() - 1, "{}", text.c_str());
  ImGui::SetNextItemWidth(-FLT_MIN);
  if (!ImGui::InputTextWithHint(id, hint, buffer.data(), buffer.size()))
  {
    return false;
  }
  text = buffer.data();
  return true;
}
struct ColumnDef
{
  const char* key;
  float width;
  int priority;
};
std::vector<ColumnDef> columnDefs(Kind kind)
{
  using enum World::Kind;
  switch (kind)
  {
    case Language:
      return {{"WORLD_FIELD_NAME", 0, 0}, {"WORLD_COL_COUNTRIES", 100, 1}};
    case Confederation:
      return {{"WORLD_FIELD_NAME", 0, 0}, {"WORLD_COL_REGIONS", 100, 1}};
    case Region:
      return {{"WORLD_FIELD_NAME", 0, 0},
              {"WORLD_FIELD_CONFEDERATION", 150, 2},
              {"WORLD_COL_COUNTRIES", 100, 1}};
    case Country:
      return {{"WORLD_FIELD_NAME", 0, 0},
              {"WORLD_FIELD_DEMONYM", 130, 1},
              {"WORLD_COL_LEVEL", 80, 2},
              {"WORLD_FIELD_LANGUAGE", 120, 3},
              {"WORLD_FIELD_REGION", 120, 4}};
    case City:
      return {{"WORLD_FIELD_NAME", 0, 0},
              {"WORLD_FIELD_COUNTRY", 150, 1},
              {"WORLD_FIELD_POPULATION", 110, 2}};
    case Travel:
      return {{"WORLD_FIELD_FROM", 0, 0},
              {"WORLD_FIELD_TO", 0, 0},
              {"WORLD_COL_MINUTES", 90, 0}};
    case League:
      return {{"WORLD_FIELD_NAME", 0, 0},
              {"WORLD_FIELD_COUNTRY", 150, 1},
              {"WORLD_FIELD_PARENT_LEAGUE", 150, 2},
              {"WORLD_COL_CLUBS", 70, 3}};
    case Club:
      return {{"WORLD_FIELD_NAME", 0, 0},
              {"WORLD_FIELD_LEAGUE", 160, 1},
              {"WORLD_FIELD_CITY", 130, 2},
              {"WORLD_COL_PLAYERS", 80, 3}};
    case Player:
      return {{"WORLD_FIELD_NAME", 0, 0},
              {"WORLD_COL_POSITION", 60, 1},
              {"WORLD_COL_OVERALL", 60, 2},
              {"WORLD_COL_AGE", 50, 3},
              {"WORLD_FIELD_CLUB", 160, 4}};
    case COUNT:
      break;
  }
  return {};
}
std::string referenceName(const World::Document& doc, Kind kind,
                          const json& item, const char* key)
{
  const std::int64_t id = integer(item, key);
  if (id == 0)
  {
    return {};
  }
  const json* found = doc.find(kind, id);
  return found != nullptr ? World::entityName(kind, *found)
                          : std::format("#{}", id);
}
std::string number(const json& item, const char* key)
{
  const auto found = item.find(key);
  return found != item.end() && found->is_number()
             ? RuntimeEditor::display(found->get<double>())
             : std::string();
}
std::string countText(const State& state, std::int64_t id)
{
  const auto found = state.counts.find(id);
  return std::to_string(found == state.counts.end() ? 0U : found->second);
}
std::string regionCell(const State& state, const json& item, std::size_t column)
{
  if (column == 1)
  {
    return countText(state, World::entityId(item));
  }
  if (column == 2)
  {
    return referenceName(state.doc, Kind::Confederation, item,
                         "confederation_id");
  }
  return World::entityName(Kind::Region, item);
}
std::string demonymText(const json& item)
{
  const std::string nation = World::demonym(item);
  const std::string key = "NATION_" + nation;
  return nation.empty() || key == LOC(key.c_str()) ? nation : LOC(key.c_str());
}
std::string countryCell(const World::Document& doc, const json& item,
                        std::size_t column)
{
  if (column == 1)
  {
    return demonymText(item);
  }
  if (column == 3)
  {
    const auto spoken = item.find("language");
    return spoken != item.end() && spoken->is_string()
               ? spoken->get<std::string>()
               : referenceName(doc, Kind::Language, item, "language");
  }
  if (column == 4)
  {
    const std::string region =
        referenceName(doc, Kind::Region, item, "region_id");
    return region.empty() ? World::Json::text(item, "region") : region;
  }
  return column == 2 ? number(item, "reputation")
                     : World::entityName(Kind::Country, item);
}
std::string cityCell(const World::Document& doc, const json& item,
                     std::size_t column)
{
  if (column == 1)
  {
    return referenceName(doc, Kind::Country, item, "country_id");
  }
  if (column == 2)
  {
    return number(item, "population");
  }
  return World::entityName(Kind::City, item);
}
std::string travelCell(const World::Document& doc, const json& item,
                       std::size_t column)
{
  if (column == 0)
  {
    return referenceName(doc, Kind::City, item, "from");
  }
  if (column == 1)
  {
    return referenceName(doc, Kind::City, item, "to");
  }
  return number(item, "minutes");
}
std::string leagueCell(const State& state, const json& item, std::size_t column)
{
  if (column == 1)
  {
    return referenceName(state.doc, Kind::Country, item, "country_id");
  }
  if (column == 2)
  {
    return referenceName(state.doc, Kind::League, item, "parent_league");
  }
  if (column == 3)
  {
    return countText(state, World::entityId(item));
  }
  return World::entityName(Kind::League, item);
}
std::string clubCell(const State& state, const json& item, std::size_t column)
{
  if (column == 1)
  {
    return referenceName(state.doc, Kind::League, item, "league_id");
  }
  if (column == 2)
  {
    return referenceName(state.doc, Kind::City, item, "city_id");
  }
  if (column == 3)
  {
    return countText(state, World::entityId(item));
  }
  return World::entityName(Kind::Club, item);
}
/** Rounded mean of the numeric attributes; empty when there are none. */
std::string overallText(const json& item)
{
  double sum = 0;
  std::size_t n = 0;
  if (const auto stats = item.find("stats");
      stats != item.end() && stats->is_object())
  {
    for (const auto& [name, value] : stats->items())
    {
      if (value.is_number())
      {
        sum += value.get<double>();
        ++n;
      }
    }
  }
  return n == 0 ? std::string()
                : std::to_string(static_cast<int>(
                      std::lround(sum / static_cast<double>(n))));
}
std::string playerCell(const World::Document& doc, const json& item,
                       std::size_t column)
{
  if (column == 1)
  {
    return World::Json::text(item, "role");
  }
  if (column == 3)
  {
    return number(item, "age");
  }
  if (column == 4)
  {
    const std::string club = referenceName(doc, Kind::Club, item, "team_id");
    return club.empty() ? LOC("WORLD_FREE_AGENT") : club;
  }
  if (column == 2)
  {
    return overallText(item);
  }
  return World::entityName(Kind::Player, item);
}
std::string cellText(const State& state, Kind kind, const json& item,
                     std::size_t column)
{
  using enum World::Kind;
  switch (kind)
  {
    case Language:
    case Confederation:
      return column == 1 ? countText(state, World::entityId(item))
                         : World::entityName(kind, item);
    case Region:
      return regionCell(state, item, column);
    case Country:
      return countryCell(state.doc, item, column);
    case City:
      return cityCell(state.doc, item, column);
    case Travel:
      return travelCell(state.doc, item, column);
    case League:
      return leagueCell(state, item, column);
    case Club:
      return clubCell(state, item, column);
    case Player:
      return playerCell(state.doc, item, column);
    case COUNT:
      break;
  }
  return {};
}

/** The "belongs to" filter above a list whose kind has a parent. */
void parentFilter(State& state, Kind kind)
{
  const char* none = nullptr;
  if (kind == Kind::Club)
  {
    none = "WORLD_FILTER_UNASSIGNED";
  }
  else if (kind == Kind::Player)
  {
    none = "WORLD_FILTER_FREE_AGENTS";
  }
  else
  {
    none = "WORLD_FILTER_NO_COUNTRY";
  }
  std::string label =
      state.parent_filter < 0 ? LOC("WORLD_FILTER_ALL") : LOC(none);
  if (state.parent_filter > 0)
  {
    for (const auto& [id, name] : state.parent_options)
    {
      if (id == state.parent_filter)
      {
        label = name;
      }
    }
  }
  ImGui::SetNextItemWidth(
      std::min(ImGui::GetContentRegionAvail().x * 0.5F, scaled(240.0F)));
  if (!ImGui::BeginCombo("##world_filter", label.c_str()))
  {
    return;
  }
  const auto choose = [&](std::int64_t value, const char* text)
  {
    if (ImGui::Selectable(text, state.parent_filter == value) &&
        state.parent_filter != value)
    {
      state.parent_filter = value;
      state.rows_dirty = true;
    }
  };
  choose(-1, LOC("WORLD_FILTER_ALL"));
  choose(0, LOC(none));
  for (std::size_t i = 0; i < state.parent_options.size(); ++i)
  {
    ImGui::PushID(static_cast<int>(i));
    choose(state.parent_options[i].first,
           state.parent_options[i].second.c_str());
    ImGui::PopID();
  }
  ImGui::EndCombo();
}

/** Body of the delete confirmation: what goes with the entity. */
void describeImpact(std::string& body, const World::RemoveImpact& effect)
{
  body.clear();
  const auto line = [&](std::size_t n, const char* key)
  {
    if (n != 0)
    {
      body += format(key, {std::to_string(n)}) + "\n";
    }
  };
  line(effect.players, "WORLD_IMPACT_PLAYERS");
  line(effect.clubs, "WORLD_IMPACT_CLUBS");
  line(effect.leagues, "WORLD_IMPACT_LEAGUES");
  line(effect.cities, "WORLD_IMPACT_CITIES");
  line(effect.countries, "WORLD_IMPACT_COUNTRIES");
  line(effect.travel, "WORLD_IMPACT_TRAVEL");
  body += LOC("WORLD_DELETE_BODY");
}

void emptyList(const State& state, Kind kind)
{
  if (state.doc.count(kind) != 0)
  {
    UI::emptyState(LOC("WORLD_NO_MATCHES"), LOC("WORLD_NO_MATCHES_HINT"));
    return;
  }
  static const std::array<const char*, 9> HINTS = {
      "WORLD_EMPTY_LANGUAGE", "WORLD_EMPTY_CONFEDERATION",
      "WORLD_EMPTY_REGION",   "WORLD_EMPTY_COUNTRY",
      "WORLD_EMPTY_CITY",     "WORLD_EMPTY_TRAVEL",
      "WORLD_EMPTY_LEAGUE",   "WORLD_EMPTY_CLUB",
      "WORLD_EMPTY_PLAYER"};
  UI::emptyState(LOC("WORLD_EMPTY_TITLE"),
                 LOC(HINTS.at(static_cast<std::size_t>(kind))));
}

/** Key of the row at @p position: travel routes have no id of their own. */
std::int64_t rowKey(Kind kind, const json& item, std::size_t position)
{
  return kind == Kind::Travel ? static_cast<std::int64_t>(position)
                              : World::entityId(item);
}

/** Row of the selection when the list has to scroll to it, else -1. */
int scrollTarget(const State& state, Kind kind, const json& section)
{
  int target = -1;
  if (state.scroll_to_selected && state.selected >= 0)
  {
    const auto& rows = state.rows;
    for (std::size_t i = 0; i < rows.size() && rows[i] < section.size(); ++i)
    {
      if (rowKey(kind, section[rows[i]], rows[i]) == state.selected)
      {
        target = static_cast<int>(i);
      }
    }
  }
  return target;
}

void listRow(State& state, Kind kind, const json& section, int i, int target,
             std::size_t columns, UI::ColumnMask mask)
{
  const std::uint32_t position = state.rows[static_cast<std::size_t>(i)];
  if (position >= section.size())
  {
    return;
  }
  const json& item = section[position];
  const std::int64_t key = rowKey(kind, item, position);
  ImGui::PushID(i);
  ImGui::TableNextRow();
  ImGui::TableNextColumn();
  std::string text = cellText(state, kind, item, 0);
  if (text.empty())
  {
    text = "-";
  }
  if (ImGui::Selectable(text.c_str(), key == state.selected,
                        ImGuiSelectableFlags_SpanAllColumns))
  {
    state.selected = key;
    state.form_stale = true;
  }
  if (i == target)
  {
    ImGui::SetScrollHereY(0.5F);
    state.scroll_to_selected = false;
  }
  for (std::size_t c = 1; c < columns; ++c)
  {
    if (UI::cell(mask, static_cast<int>(c)))
    {
      ImGui::TextUnformatted(cellText(state, kind, item, c).c_str());
    }
  }
  ImGui::PopID();
}
}  // namespace

void State::renderList(float width, float height)
{
  const Kind k = *kind();
  const std::string title = kindName(k);
  UI::beginCard("##world_list", title.c_str(), ImVec2(width, height));
  if (inputText("##world_search", LOC("WORLD_SEARCH_HINT"), search))
  {
    rows_dirty = true;
  }
  bool first = true;
  if (World::parentKind(k))
  {
    parentFilter(*this, k);
    first = false;
  }
  constexpr auto COMPACT = UI::ButtonSize::COMPACT;
  if (flowButton(LOC("WORLD_BTN_ADD"), first, true, false, COMPACT))
  {
    add();
  }
  if (flowButton(LOC("WORLD_BTN_DUPLICATE"), first, selected >= 0, false,
                 COMPACT))
  {
    duplicateSelected();
  }
  if (flowButton(LOC("WORLD_BTN_DELETE"), first, selected >= 0, false, COMPACT))
  {
    const World::RemoveImpact effect = World::impact(doc, k, selected);
    describeImpact(popup_text, effect);
    open_popup = Popup::Delete;
  }
  ImGui::Dummy(ImVec2(0.0F, scaled(Theme::Space::XS)));
  // A page switched earlier in this frame: rows must match the shown kind.
  if (rows_dirty)
  {
    rebuildRows();
  }
  if (rows.empty())
  {
    emptyList(*this, k);
    UI::endCard();
    return;
  }
  const auto defs = columnDefs(k);
  std::vector<UI::Column> columns;
  for (const ColumnDef& def : defs)
  {
    columns.emplace_back(LOC(def.key), def.width, def.priority);
  }
  const UI::ColumnMask mask =
      UI::fitColumns(columns, ImGui::GetContentRegionAvail().x, 120.0F);
  if (constexpr auto FLAGS = ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg |
                             ImGuiTableFlags_BordersInnerH;
      UI::beginResponsiveTable("##world_rows", columns, mask, FLAGS))
  {
    const json& section = doc.section(k);
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(rows.size()));
    const int target = scrollTarget(*this, k, section);
    if (target >= 0)
    {
      clipper.IncludeItemByIndex(target);
    }
    while (clipper.Step())
    {
      for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
      {
        listRow(*this, k, section, i, target, defs.size(), mask);
      }
    }
    ImGui::EndTable();
  }
  scroll_to_selected = false;
  UI::endCard();
}
