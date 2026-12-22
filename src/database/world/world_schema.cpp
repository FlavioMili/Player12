// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "database/world/world_schema.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <deque>
#include <memory>
#include <utility>

#include "global/languages.h"
#include "model/player.h"
#include "model/role_utils.h"

using json = nlohmann::json;

namespace World
{
namespace
{
using enum FieldType;

constexpr std::string_view GENERAL = "WORLD_SECTION_GENERAL";
constexpr std::string_view KIT = "WORLD_SECTION_KIT";
constexpr std::string_view STADIUM = "WORLD_SECTION_STADIUM";
constexpr std::string_view ECONOMY = "WORLD_SECTION_ECONOMY";
constexpr std::string_view MATCHES = "WORLD_SECTION_MATCHES";
constexpr std::string_view REGISTRATION = "WORLD_SECTION_REGISTRATION";
constexpr std::string_view ATTRIBUTES = "EDITOR_ATTRIBUTES";
constexpr std::string_view PERSONAL = "EDITOR_PERSONAL";
constexpr std::string_view CONTRACT = "EDITOR_CONTRACT";
constexpr double MAX_RATING = 100;
constexpr double MAX_MONEY = 1e12;

FieldSpec field(std::string_view path, FieldType type, std::string_view label,
                std::string_view section, double minimum = 0,
                double maximum = 0, bool required = false)
{
  FieldSpec spec;
  spec.path = path;
  spec.type = type;
  spec.label = label;
  spec.section = section;
  spec.minimum = minimum;
  spec.maximum = maximum;
  spec.required = required;
  return spec;
}

FieldSpec required(FieldSpec spec)
{
  spec.required = true;
  return spec;
}

FieldSpec choice(std::string_view path, ChoiceSet set, std::string_view label,
                 std::string_view section)
{
  FieldSpec spec = field(path, Choice, label, section);
  spec.choices = set;
  return spec;
}

FieldSpec reference(std::string_view path, Kind kind, std::string_view label,
                    std::string_view section)
{
  FieldSpec spec = field(path, Reference, label, section);
  spec.reference = kind;
  return spec;
}

FieldSpec withAlias(FieldSpec spec, std::string_view alias)
{
  spec.alias = alias;
  return spec;
}

std::vector<FieldSpec> languageFields()
{
  return {
      required(field("name", Text, "WORLD_FIELD_NAME", GENERAL, 1, 64)),
      field("first_names", List, "WORLD_FIELD_FIRST_NAMES", GENERAL),
      field("last_names", List, "WORLD_FIELD_LAST_NAMES", GENERAL),
  };
}

/** Squad registration rules of a league or a confederation's cups. */
void addRegistrationFields(std::vector<FieldSpec>& specs)
{
  constexpr double MAX_SQUAD_LIST = 100;
  constexpr double MAX_EXEMPT_AGE = 40;
  constexpr double MAX_CLUB_SEASONS = 7;
  constexpr double MAX_DEADLINE_DAYS = 60;
  const auto number =
      [&specs](std::string_view path, std::string_view label, double maximum)
  { specs.push_back(field(path, Integer, label, REGISTRATION, 0, maximum)); };
  number("registration.squad_size", "WORLD_FIELD_REG_SQUAD_SIZE",
         MAX_SQUAD_LIST);
  number("registration.homegrown_min", "WORLD_FIELD_REG_HOMEGROWN",
         MAX_SQUAD_LIST);
  number("registration.club_trained_min", "WORLD_FIELD_REG_CLUB_TRAINED",
         MAX_SQUAD_LIST);
  number("registration.exempt_age", "WORLD_FIELD_REG_EXEMPT_AGE",
         MAX_EXEMPT_AGE);
  number("registration.exempt_club_seasons", "WORLD_FIELD_REG_EXEMPT_SEASONS",
         MAX_CLUB_SEASONS);
  number("registration.foreign_limit", "WORLD_FIELD_REG_FOREIGN",
         MAX_SQUAD_LIST);
  specs.push_back(field("registration.local_nationalities", List,
                        "WORLD_FIELD_REG_LOCAL", REGISTRATION));
  number("registration.summer_deadline_days", "WORLD_FIELD_REG_SUMMER",
         MAX_DEADLINE_DAYS);
  number("registration.winter_deadline_days", "WORLD_FIELD_REG_WINTER",
         MAX_DEADLINE_DAYS);
  number("registration.winter_changes", "WORLD_FIELD_REG_WINTER_CHANGES",
         MAX_SQUAD_LIST);
}

std::vector<FieldSpec> confederationFields()
{
  std::vector<FieldSpec> specs = {
      required(field("name", Text, "WORLD_FIELD_NAME", GENERAL, 1, 64)),
      field("nationalities", List, "WORLD_FIELD_NATIONALITIES", GENERAL),
      field("national_finals", Boolean, "WORLD_FIELD_NATIONAL_FINALS", GENERAL),
  };
  addRegistrationFields(specs);
  return specs;
}

std::vector<FieldSpec> cupSpecs()
{
  constexpr std::string_view DATES = "WORLD_SECTION_CUP_DATES";
  constexpr std::string_view BONUS = "WORLD_SECTION_CUP_BONUS";
  constexpr std::string_view PRIZES = "WORLD_SECTION_CUP_PRIZES";
  std::vector specs = {
      field("name", Text, "WORLD_CUP_NAME", GENERAL, 1, 64),
      field("tier", Integer, "WORLD_CUP_TIER", GENERAL, 1, 9),
      field("clubs", Integer, "WORLD_CUP_CLUBS", GENERAL, 4, 64),
      field("matches", Integer, "WORLD_CUP_MATCHES", GENERAL, 2, 12),
      field("final_offset", Integer, "WORLD_CUP_FINAL_OFFSET", DATES, 0, 60),
      field("participation_bonus", Number, "WORLD_CUP_PARTICIPATION_BONUS",
            BONUS, 0, 100),
      field("ranking_bonus", Number, "WORLD_CUP_RANKING_BONUS", BONUS, 0, 100),
      field("knockout_bonus", Number, "WORLD_CUP_KNOCKOUT_BONUS", BONUS, 0,
            100),
  };
  const auto prize = [&](std::string_view path, std::string_view label)
  { specs.push_back(field(path, Integer, label, PRIZES, 0, MAX_MONEY)); };
  prize("prizes.participation", "WORLD_PRIZE_PARTICIPATION");
  prize("prizes.win", "WORLD_PRIZE_WIN");
  prize("prizes.draw", "WORLD_PRIZE_DRAW");
  prize("prizes.ranking_step", "WORLD_PRIZE_RANKING_STEP");
  prize("prizes.playoff", "WORLD_PRIZE_PLAYOFF");
  prize("prizes.round_of_16", "WORLD_PRIZE_ROUND_OF_16");
  prize("prizes.quarter_final", "WORLD_PRIZE_QUARTER_FINAL");
  prize("prizes.semi_final", "WORLD_PRIZE_SEMI_FINAL");
  prize("prizes.final_fee", "WORLD_PRIZE_FINAL_FEE");
  prize("prizes.winner_bonus", "WORLD_PRIZE_WINNER_BONUS");
  return specs;
}

std::vector<FieldSpec> routeSpecs()
{
  return {
      required(field("to", Text, "WORLD_ROUTE_TO", GENERAL, 1, 64)),
      field("km", Integer, "WORLD_ROUTE_KM", GENERAL, 0, 65'535),
      field("hours", Integer, "WORLD_ROUTE_HOURS", GENERAL, 0, 255),
  };
}

std::vector<FieldSpec> regionFields()
{
  return {
      required(field("name", Text, "WORLD_FIELD_NAME", GENERAL, 1, 64)),
      reference("confederation_id", Kind::Confederation,
                "WORLD_FIELD_CONFEDERATION", GENERAL),
      choice("base", ChoiceSet::Region, "WORLD_FIELD_REGION_BASE", GENERAL),
  };
}

std::vector<FieldSpec> countryFields()
{
  return {
      required(field("name", Text, "WORLD_FIELD_NAME", GENERAL, 1, 64)),
      required(withAlias(
          field("demonym", Text, "WORLD_FIELD_DEMONYM", GENERAL, 1, 64),
          "nationality")),
      reference("language", Kind::Language, "WORLD_FIELD_LANGUAGE", GENERAL),
      reference("region_id", Kind::Region, "WORLD_FIELD_REGION", GENERAL),
      field("reputation", Integer, "WORLD_FIELD_FOOTBALL_LEVEL", GENERAL, 1,
            MAX_RATING),
      field("economy", Integer, "WORLD_FIELD_ECONOMY_LEVEL", GENERAL, 1,
            MAX_RATING),
  };
}

std::vector<FieldSpec> cityFields()
{
  return {
      required(field("name", Text, "WORLD_FIELD_NAME", GENERAL, 1, 64)),
      reference("country_id", Kind::Country, "WORLD_FIELD_COUNTRY", GENERAL),
      field("population", Integer, "WORLD_FIELD_POPULATION", GENERAL, 0,
            100'000'000),
  };
}

std::vector<FieldSpec> travelFields()
{
  return {
      required(reference("from", Kind::City, "WORLD_FIELD_FROM", GENERAL)),
      required(reference("to", Kind::City, "WORLD_FIELD_TO", GENERAL)),
      required(field("minutes", Integer, "WORLD_FIELD_TRAVEL_MINUTES", GENERAL,
                     1, 10'000)),
  };
}

std::vector<FieldSpec> leagueFields()
{
  std::vector<FieldSpec> specs = {
      required(field("name", Text, "WORLD_FIELD_NAME", GENERAL, 1, 64)),
      reference("country_id", Kind::Country, "WORLD_FIELD_COUNTRY", GENERAL),
      reference("parent_league", Kind::League, "WORLD_FIELD_PARENT_LEAGUE",
                GENERAL),
      choice("tiebreak", ChoiceSet::Tiebreak, "WORLD_FIELD_TIEBREAK", GENERAL),
      field("profile.reputation", Integer, "WORLD_FIELD_FOOTBALL_LEVEL",
            ECONOMY, 1, MAX_RATING),
      field("profile.average_revenue_eur", Number, "WORLD_FIELD_REVENUE",
            ECONOMY, 0, MAX_MONEY),
      field("profile.wage_ratio", Number, "WORLD_FIELD_WAGE_RATIO", ECONOMY, 0,
            3),
      field("profile.tv_share", Number, "WORLD_FIELD_TV_SHARE", ECONOMY, 0, 1),
      field("profile.continental_share", Number, "WORLD_FIELD_PRIZE_SHARE",
            ECONOMY, 0, 1),
      field("profile.gate_share", Number, "WORLD_FIELD_GATE_SHARE", ECONOMY, 0,
            1),
      field("profile.commercial_share", Number, "WORLD_FIELD_COMMERCIAL_SHARE",
            ECONOMY, 0, 1),
      field("profile.average_attendance", Number, "WORLD_FIELD_ATTENDANCE",
            ECONOMY, 0, 250'000),
      field("profile.stadium_fill", Number, "WORLD_FIELD_STADIUM_FILL", ECONOMY,
            0, 1),
      choice("profile.domestic_nationality", ChoiceSet::Nationality,
             "WORLD_FIELD_DOMESTIC_NATIONALITY", ECONOMY),
      field("profile.domestic_share", Number, "WORLD_FIELD_DOMESTIC_SHARE",
            ECONOMY, 0, 1),
      field("profile.coach_changes", Number, "WORLD_FIELD_COACH_CHANGES",
            ECONOMY, 0, 3),
      field("profile.shape.level_sd", Number, "WORLD_FIELD_LEVEL_SPREAD",
            MATCHES, 0, 30),
      field("profile.shape.elite_clubs", Integer, "WORLD_FIELD_ELITE_CLUBS",
            MATCHES, 0, 20),
      field("profile.shape.elite_gap", Number, "WORLD_FIELD_ELITE_GAP", MATCHES,
            0, 5),
      field("profile.shape.level_offset", Number, "WORLD_FIELD_LEVEL_OFFSET",
            MATCHES, -30, 30),
      field("profile.match_style.goals", Number, "WORLD_FIELD_GOALS", MATCHES,
            0, 10),
      field("profile.match_style.yellow_cards", Number, "WORLD_FIELD_YELLOWS",
            MATCHES, 0, 15),
      field("profile.match_style.referee_spread", Number,
            "WORLD_FIELD_REFEREE_SPREAD", MATCHES, 0, 5),
      field("profile.match_style.home_edge", Number, "WORLD_FIELD_HOME_EDGE",
            MATCHES, -50, 50),
  };
  addRegistrationFields(specs);
  return specs;
}

std::vector<FieldSpec> clubFields()
{
  std::vector specs = {
      required(field("name", Text, "EDITOR_CLUB_NAME", GENERAL, 1, 64)),
      reference("league_id", Kind::League, "WORLD_FIELD_LEAGUE", GENERAL),
      reference("city_id", Kind::City, "WORLD_FIELD_CITY", GENERAL),
      field("short_name", Text, "WORLD_FIELD_SHORT_NAME", GENERAL, 0, 3),
      field("nickname", Text, "WORLD_FIELD_NICKNAME", GENERAL, 0, 64),
      field("founded", Integer, "WORLD_FIELD_FOUNDED", GENERAL, 1800, 2100),
      field("reputation", Integer, "WORLD_FIELD_CLUB_STATURE", GENERAL, 1,
            MAX_RATING),
      field("stadium.name", Text, "WORLD_FIELD_STADIUM_NAME", STADIUM, 0, 96),
      field("stadium.capacity", Integer, "EDITOR_STADIUM_SEATS", STADIUM, 0,
            250'000),
      field("colours.primary", Colour, "WORLD_FIELD_PRIMARY_COLOUR", KIT),
      field("colours.secondary", Colour, "WORLD_FIELD_SECONDARY_COLOUR", KIT),
  };
  for (const auto& [strip, label] : {std::pair{"home", "WORLD_FIELD_HOME_"},
                                     std::pair{"away", "WORLD_FIELD_AWAY_"},
                                     std::pair{"third", "WORLD_FIELD_THIRD_"}})
  {
    for (const char* part : {"shirt", "shorts", "socks", "trim"})
    {
      // Paths and labels must outlive the table; a deque never moves them.
      static std::deque<std::string> interned;
      interned.push_back(std::string("colours.") + strip + "." + part);
      const std::string_view path = interned.back();
      std::string upper = part;
      std::ranges::transform(upper, upper.begin(), [](char c)
                             { return static_cast<char>(std::toupper(c)); });
      interned.push_back(std::string(label) + upper);
      specs.push_back(field(path, Colour, interned.back(), KIT));
    }
  }
  return specs;
}

std::vector<FieldSpec> playerFields()
{
  using enum ChoiceSet;
  return {
      required(field("stats", Stats, ATTRIBUTES, ATTRIBUTES)),
      required(field("first_name", Text, "EDITOR_FIRST_NAME", PERSONAL, 1, 64)),
      required(field("last_name", Text, "EDITOR_LAST_NAME", PERSONAL, 1, 64)),
      field("nickname", Text, "WORLD_FIELD_NICKNAME", PERSONAL, 0, 64),
      reference("team_id", Kind::Club, "WORLD_FIELD_CLUB", PERSONAL),
      required(field("age", Integer, "EDITOR_AGE_YEARS", PERSONAL, 15, 60)),
      choice("nationality", Nationality, "PROFILE_NATIONALITY", PERSONAL),
      required(choice("role", Role, "EDITOR_POSITION", PERSONAL)),
      choice("preferred_foot", Foot, "PROFILE_FOOT", PERSONAL),
      field("height", Integer, "EDITOR_HEIGHT_CM", PERSONAL, 100, 250),
      field("skin", Integer, "WORLD_FIELD_SKIN", PERSONAL, 0, 7),
      field("wage", Integer, "EDITOR_WAGE_WEEK", CONTRACT, 0, 100'000'000),
      field("contract_years", Integer, "PLAYER_CONTRACT", CONTRACT, 0, 10),
  };
}

std::vector<std::string> builtInNationalities()
{
  std::vector<std::string> values;
  values.reserve(languageToString.size());
  for (const auto& [language, name] : languageToString)
  {
    (void)language;
    values.push_back(name);
  }
  std::ranges::sort(values);
  return values;
}

std::vector<std::string> roles()
{
  std::vector<std::string> values;
  for (auto index = std::to_underlying(PlayerRole::GK);
       index < std::to_underlying(PlayerRole::UNKNOWN); ++index)
  {
    values.push_back(RoleUtils::toString(static_cast<PlayerRole>(index)));
  }
  return values;
}

std::string_view head(std::string_view path)
{
  return path.substr(0, path.find('.'));
}

std::string_view tail(std::string_view path)
{
  const auto dot = path.find('.');
  return dot == std::string_view::npos ? std::string_view()
                                       : path.substr(dot + 1);
}

void collectDiffs(const json& left, const json& right, const std::string& path,
                  std::vector<std::string>& out);

/** Keys of either object, sorted. */
std::vector<std::string> mergedKeys(const json& left, const json& right)
{
  std::vector<std::string> keys;
  for (const auto& [key, value] : left.items())
  {
    (void)value;
    keys.push_back(key);
  }
  for (const auto& [key, value] : right.items())
  {
    (void)value;
    if (!left.contains(key))
    {
      keys.push_back(key);
    }
  }
  std::ranges::sort(keys);
  return keys;
}

void collectObjectDiffs(const json& left, const json& right,
                        const std::string& path, std::vector<std::string>& out)
{
  const json empty = json::object();
  const json& a_side = left.is_object() ? left : empty;
  const json& b_side = right.is_object() ? right : empty;
  for (const auto& key : mergedKeys(a_side, b_side))
  {
    if (path.empty() && key == "id")
    {
      continue;
    }
    const json a = a_side.contains(key) ? a_side.at(key) : json();
    const json b = b_side.contains(key) ? b_side.at(key) : json();
    collectDiffs(a, b, path.empty() ? key : path + "." + key, out);
  }
}

void collectDiffs(const json& left, const json& right, const std::string& path,
                  std::vector<std::string>& out)
{
  if ((left.is_object() || left.is_null()) &&
      (right.is_object() || right.is_null()) &&
      (left.is_object() || right.is_object()))
  {
    collectObjectDiffs(left, right, path, out);
    return;
  }
  if (left.is_number() && right.is_number())
  {
    if (left.get<double>() != right.get<double>())
    {
      out.push_back(path);
    }
    return;
  }
  if (left != right)
  {
    out.push_back(path);
  }
}
}  // namespace

const std::vector<FieldSpec>& fields(Kind kind)
{
  static const std::array<std::vector<FieldSpec>, 9> TABLES = {
      languageFields(), confederationFields(), regionFields(),
      countryFields(),  cityFields(),          travelFields(),
      leagueFields(),   clubFields(),          playerFields(),
  };
  return TABLES.at(static_cast<std::size_t>(std::to_underlying(kind)));
}

const std::vector<FieldSpec>& cupFields()
{
  static const std::vector<FieldSpec> SPECS = cupSpecs();
  return SPECS;
}

const std::vector<FieldSpec>& routeFields()
{
  static const std::vector<FieldSpec> SPECS = routeSpecs();
  return SPECS;
}

const std::vector<std::string>& choiceValues(ChoiceSet set)
{
  static const std::vector<std::string> NONE;
  static const std::vector<std::string> NATIONALITIES = builtInNationalities();
  static const std::vector<std::string> ROLES = roles();
  static const std::vector<std::string> FEET = {"Left", "Right", "Both"};
  static const std::vector<std::string> REGIONS = {
      "Europe", "EasternEurope", "NorthAmerica", "SouthAmerica"};
  static const std::vector<std::string> TIEBREAKS = {"goal_difference",
                                                     "head_to_head"};
  using enum ChoiceSet;
  switch (set)
  {
    case Nationality:
      return NATIONALITIES;
    case Role:
      return ROLES;
    case Foot:
      return FEET;
    case Region:
      return REGIONS;
    case Tiebreak:
      return TIEBREAKS;
    case None:
      break;
  }
  return NONE;
}

std::vector<std::string> nationalities(const Document& document)
{
  std::vector<std::string> values = choiceValues(ChoiceSet::Nationality);
  for (const json& country : document.section(Kind::Country))
  {
    const std::string name = demonym(country);
    if (!name.empty() && std::ranges::find(values, name) == values.end())
    {
      values.push_back(name);
    }
  }
  std::ranges::sort(values);
  return values;
}

std::string demonym(const json& country)
{
  for (const char* key : {"demonym", "nationality"})
  {
    if (const json* value = get(country, key);
        value != nullptr && value->is_string())
    {
      return value->get<std::string>();
    }
  }
  return {};
}

const json* read(const json& entity, const FieldSpec& spec)
{
  const json* value = get(entity, spec.path);
  if ((value == nullptr || value->is_null()) && !spec.alias.empty())
  {
    value = get(entity, spec.alias);
  }
  return value;
}

const json* get(const json& entity, std::string_view path)
{
  if (!entity.is_object())
  {
    return nullptr;
  }
  const auto found = entity.find(std::string(head(path)));
  if (found == entity.end())
  {
    return nullptr;
  }
  const std::string_view rest = tail(path);
  return rest.empty() ? std::to_address(found) : get(*found, rest);
}

void set(json& entity, std::string_view path, json value)
{
  if (!entity.is_object())
  {
    entity = json::object();
  }
  const std::string key(head(path));
  const std::string_view rest = tail(path);
  if (rest.empty())
  {
    if (value.is_null())
    {
      entity.erase(key);
    }
    else
    {
      entity[key] = std::move(value);
    }
    return;
  }
  if (value.is_null() && !entity.contains(key))
  {
    return;
  }
  json& child = entity[key];
  set(child, rest, std::move(value));
  if (child.is_object() && child.empty())
  {
    entity.erase(key);
  }
}

std::vector<std::string> differingPaths(const json& left, const json& right)
{
  std::vector<std::string> out;
  collectDiffs(left, right, "", out);
  return out;
}
}  // namespace World
