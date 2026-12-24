// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "model/squad_registration.h"

#include <sqlite3.h>

#include <algorithm>
#include <cstddef>
#include <format>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <utility>

#include "database/database_connection.h"
#include "database/gamedata.h"
#include "database/world/world_document.h"
#include "database/world/world_json.h"
#include "database/world/world_runtime.h"
#include "database/world/world_schema.h"
#include "global/global.h"
#include "global/nationality.h"
#include "model/calendar.h"
#include "model/inbox.h"
#include "model/player.h"
#include "model/team.h"
#include "model/transfer_windows.h"
#include "model/world_rng.h"
#include "model/world_tuning.h"

namespace
{
/** Smallest balanced core of a list, per PositionLine: automatic lists start
 * with it and no manager can go below it while his squad has the players. */
constexpr std::array<int, 4> CORE_PLACES = {2, 4, 4, 2};
/** A layoff longer than this makes a player a poor use of a place. */
constexpr std::uint16_t LONG_INJURY_DAYS = 90;
constexpr double LONG_INJURY_PENALTY = 15.0;
/** Days before a deadline on which the manager is reminded. */
constexpr std::array<std::int32_t, 2> REMINDER_DAYS = {7, 1};
/** Country of a league pyramid without one: this plus its top league. */
constexpr std::int64_t LEAGUE_COUNTRY_BASE = 100'000;
constexpr int MAX_PYRAMID_DEPTH = 16;
/** Second key of the random stream that draws training records. */
constexpr std::uint64_t ORIGIN_KEY = 0x4F524947;
constexpr std::byte NO_FLAGS{0};

// Drawn training records. [P] About half of a club's young players and far
// fewer of its veterans came through its own academy; few leave their country
// before the age of 21, and foreigners arrive early only now and then.
constexpr int ACADEMY_AGE = 18; /*!< Still at the club that trained him. */
constexpr int YOUNG_AGE = 21;
constexpr int PRIME_AGE = 24;
constexpr double OWN_ACADEMY_YOUNG = 0.50;
constexpr double OWN_ACADEMY_PRIME = 0.30;
constexpr double OWN_ACADEMY_OLDER = 0.15;
constexpr double TRAINED_ABROAD = 0.05;
constexpr double FOREIGNER_TRAINED_HERE_YOUNG = 0.35;
constexpr double FOREIGNER_TRAINED_HERE_PRIME = 0.20;
constexpr double FOREIGNER_TRAINED_HERE_OLDER = 0.10;
constexpr double FOREIGNER_OWN_ACADEMY = 0.50;

/** Lines of the balanced core of a list. */
enum class PositionLine : std::uint8_t
{
  Goalkeeper = 0,
  Defence,
  Midfield,
  Attack
};

PositionLine lineOf(PlayerRole role)
{
  using enum PlayerRole;
  using enum PositionLine;
  switch (role)
  {
    case GK:
      return Goalkeeper;
    case CB:
    case LB:
    case RB:
      return Defence;
    case LW:
    case RW:
    case ST:
      return Attack;
    default:
      return Midfield;
  }
}

/** Position of a role's line in CORE_PLACES. */
std::size_t lineIndex(PlayerRole role)
{
  return static_cast<std::size_t>(std::to_underlying(lineOf(role)));
}

std::set<PlayerID> registeredIn(const RegistrationList& list)
{
  std::set<PlayerID> ids;
  for (const auto& [player_id, flags] : list.players)
    if ((flags & RegistrationList::REGISTERED) != NO_FLAGS)
      ids.insert(player_id);
  return ids;
}

/** Notes that the manager need not hear about those without a place. */
void markUnregisteredNotified(RegistrationList& list)
{
  for (auto& [player_id, flags] : list.players)
    if ((flags & RegistrationList::REGISTERED) == NO_FLAGS)
      flags |= RegistrationList::NOTIFIED;
}

/**
 * Adds to @p keep the best of @p players a side cannot do without: every line
 * gets its core of players who may play, as far as the squad has them.
 */
void keepCore(const std::vector<RegistrationCandidate>& players,
              std::set<PlayerID>& keep)
{
  std::array<int, CORE_PLACES.size()> playable{};
  std::vector<const RegistrationCandidate*> others;
  for (const RegistrationCandidate& player : players)
  {
    if (!player.needs_place || keep.contains(player.id))
      ++playable[lineIndex(player.role)];
    else
      others.push_back(&player);
  }
  std::ranges::sort(
      others,
      [](const RegistrationCandidate* a, const RegistrationCandidate* b)
      {
        if (a->strength != b->strength) return a->strength > b->strength;
        return a->id < b->id;
      });
  for (const RegistrationCandidate* player : others)
  {
    const auto line = lineIndex(player->role);
    if (playable[line] >= CORE_PLACES[line]) continue;
    ++playable[line];
    keep.insert(player->id);
  }
}

/** Registration data of a league of the installed world. */
struct LeagueInfo
{
  std::int64_t country = 0;
  std::optional<Language> people;
  RegistrationRules rules;
};

/** Registration data of the installed world. */
struct WorldInfo
{
  std::unordered_map<LeagueID, LeagueInfo> leagues;
  std::unordered_map<ConfederationID, RegistrationRules> confederations;
  /** Country of each people that has one. */
  std::unordered_map<Language, std::int64_t> home;
};

RegistrationRules rulesOf(const nlohmann::json* entity)
{
  const nlohmann::json* rules =
      entity ? World::Json::field(*entity, "registration") : nullptr;
  return rules ? RegistrationRules::fromJson(*rules) : RegistrationRules{};
}

bool hasRules(const World::Document& world)
{
  return std::ranges::any_of(
      world.section(World::Kind::League), [](const nlohmann::json& league)
      { return World::Json::field(league, "registration") != nullptr; });
}

/** Country of a league, looked up its pyramid. */
std::int64_t countryOf(const World::Document& world,
                       const nlohmann::json& league)
{
  const nlohmann::json* current = &league;
  for (int depth = 0; depth < MAX_PYRAMID_DEPTH; ++depth)
  {
    if (const std::int64_t country =
            World::Json::integer(*current, "country_id");
        country > 0)
      return country;
    const nlohmann::json* parent =
        world.find(World::Kind::League,
                   World::Json::integer(*current, "parent_league", -1));
    if (!parent) break;
    current = parent;
  }
  return LEAGUE_COUNTRY_BASE + World::entityId(*current);
}

WorldInfo buildWorldInfo()
{
  const auto world = World::current();
  // A career started before the built-in world had registration rules keeps
  // its own copy of that world; it follows today's rules. Other worlds
  // without rules have none.
  const auto source = World::isBuiltIn(*world) && !hasRules(*world)
                          ? World::defaultWorld()
                          : world;
  WorldInfo info;
  for (const nlohmann::json& country : world->section(World::Kind::Country))
    if (const auto people = nationalityFromName(World::demonym(country)))
      info.home.try_emplace(*people, World::entityId(country));
  for (const nlohmann::json& league : world->section(World::Kind::League))
  {
    LeagueInfo entry;
    entry.country = countryOf(*world, league);
    if (const nlohmann::json* country =
            world->find(World::Kind::Country, entry.country))
      entry.people = nationalityFromName(World::demonym(*country));
    entry.rules =
        rulesOf(source->find(World::Kind::League, World::entityId(league)));
    info.leagues.try_emplace(static_cast<LeagueID>(World::entityId(league)),
                             std::move(entry));
  }
  for (const nlohmann::json& confederation :
       source->section(World::Kind::Confederation))
    info.confederations.try_emplace(
        static_cast<ConfederationID>(World::entityId(confederation)),
        rulesOf(&confederation));
  return info;
}

const WorldInfo& worldInfo()
{
  static World::PerWorld<WorldInfo> cache;
  return cache.get(buildWorldInfo);
}

const LeagueInfo& leagueInfo(LeagueID league)
{
  static const LeagueInfo NONE{};
  const auto& leagues = worldInfo().leagues;
  const auto found = leagues.find(league);
  return found != leagues.end() ? found->second : NONE;
}

LeagueID leagueOf(const GameData& gamedata, TeamID team_id)
{
  const auto team =
      team_id == FREE_AGENTS_TEAM_ID ? std::nullopt : gamedata.getTeam(team_id);
  return team ? team->get().getLeagueId() : LeagueID{0};
}

/** Players of the country itself, whatever the rules say. */
bool isNative(Language nationality, LeagueID league, const LeagueInfo& info)
{
  return info.people == nationality ||
         leagueProfile(league).domestic_nationality == nationality;
}

/** Status of a player without his strength (which is costly to compute). */
RegistrationCandidate statusOf(const Player& player, const PlayerOrigin& origin,
                               TeamID team, LeagueID league,
                               const RegistrationRules& rules)
{
  const LeagueInfo& info = leagueInfo(league);
  RegistrationCandidate result;
  result.id = player.getId();
  result.role = player.getRole();
  result.age = player.getAge();
  result.club_trained = origin.seasonsAt(team) >= SquadRules::TRAINED_SEASONS;
  result.homegrown = result.club_trained || origin.seasonsIn(info.country) >=
                                                SquadRules::TRAINED_SEASONS;
  const Language nationality = player.getNationality();
  result.foreign =
      !isNative(nationality, league, info) &&
      !std::ranges::contains(rules.local_nationalities, nationality) &&
      !origin.localIn(info.country);
  const bool counted_foreigner =
      rules.foreign_limit.has_value() && result.foreign;
  const bool exempt = !counted_foreigner && result.age <= rules.exempt_age &&
                      origin.seasonsAt(team) >= rules.exempt_club_seasons;
  result.needs_place = counted_foreigner || (rules.squad_size > 0 && !exempt);
  return result;
}

/** Why the opposite of a player's present state is not possible. */
RegistrationProblem changeProblem(const RegistrationRules& rules,
                                  const RegistrationCount& used,
                                  const RegistrationCandidate& player,
                                  const RegistrationList& list,
                                  bool window_open, bool winter)
{
  using enum RegistrationProblem;
  if (list.has(player.id, RegistrationList::REGISTERED))
    return window_open ? None : ListClosed;
  if (!player.needs_place) return NoPlaceNeeded;
  if (!window_open && list.has(player.id, RegistrationList::LEFT_OUT))
    return LeftOut;
  return SquadRules::canAdd(rules, used, player, winter);
}

const char* scopeArg(RegistrationScope scope)
{
  return scope == RegistrationScope::League ? "@REG_SCOPE_LEAGUE"
                                            : "@REG_SCOPE_CONTINENTAL";
}

template <typename Read>
void forEachRow(const DatabaseConnection& db, const char* sql, Read read)
{
  sqlite3_stmt* stmt = db.prepareStatement(sql);
  while (sqlite3_step(stmt) == SQLITE_ROW) read(stmt);
  sqlite3_finalize(stmt);
}

void execute(const DatabaseConnection& db, const char* sql)
{
  sqlite3_exec(db.getRaw(), sql, nullptr, nullptr, nullptr);
}

/** Runs a prepared statement once more with other values. */
void runAgain(const DatabaseConnection& db, sqlite3_stmt* stmt)
{
  db.executeStep(stmt);
  sqlite3_reset(stmt);
}

/** Inserts the rows of one training record. */
void writeOrigin(const DatabaseConnection& db, sqlite3_stmt* add_origin,
                 PlayerID player_id, const PlayerOrigin& origin)
{
  static const std::vector<TrainingSpell> EMPTY(1);
  int slot = 0;
  for (const TrainingSpell& spell :
       origin.spells.empty() ? EMPTY : origin.spells)
  {
    sqlite3_bind_int64(add_origin, 1, player_id);
    sqlite3_bind_int(add_origin, 2, slot++);
    sqlite3_bind_int(add_origin, 3, spell.team);
    sqlite3_bind_int64(add_origin, 4, spell.country);
    sqlite3_bind_int(add_origin, 5, spell.seasons);
    sqlite3_bind_int(add_origin, 6, spell.local ? 1 : 0);
    runAgain(db, add_origin);
  }
}
}  // namespace

// ---------------------------------------------------------------------------
// Rules
// ---------------------------------------------------------------------------

RegistrationRules RegistrationRules::fromJson(const nlohmann::json& json)
{
  const auto number = [&json](const char* key)
  {
    constexpr std::int64_t HIGHEST = 1'000;
    return static_cast<int>(
        std::clamp<std::int64_t>(World::Json::integer(json, key), 0, HIGHEST));
  };
  RegistrationRules rules;
  rules.squad_size = number("squad_size");
  rules.exempt_age = number("exempt_age");
  rules.exempt_club_seasons = number("exempt_club_seasons");
  rules.summer_deadline_days = number("summer_deadline_days");
  rules.winter_deadline_days = number("winter_deadline_days");
  rules.winter_changes = number("winter_changes");
  // Kept places are part of the list: without a list there are none.
  rules.homegrown_min = std::min(number("homegrown_min"), rules.squad_size);
  rules.club_trained_min =
      std::min(number("club_trained_min"), rules.squad_size);
  if (const nlohmann::json* limit = World::Json::field(json, "foreign_limit");
      limit && limit->is_number_integer())
    rules.foreign_limit = number("foreign_limit");
  if (const nlohmann::json* peoples =
          World::Json::field(json, "local_nationalities");
      peoples && peoples->is_array())
  {
    for (const nlohmann::json& name : *peoples)
    {
      if (!name.is_string()) continue;
      if (const auto people = nationalityFromName(name.get<std::string>()))
        rules.local_nationalities.push_back(*people);
    }
  }
  return rules;
}

const char* registrationProblemKey(RegistrationProblem problem)
{
  using enum RegistrationProblem;
  switch (problem)
  {
    case None:
      return "REG_PROBLEM_NONE";
    case NoRules:
      return "REG_PROBLEM_NO_RULES";
    case NotInSquad:
      return "REG_PROBLEM_NOT_IN_SQUAD";
    case NoPlaceNeeded:
      return "REG_PROBLEM_NO_PLACE_NEEDED";
    case SquadFull:
      return "REG_PROBLEM_SQUAD_FULL";
    case HomegrownQuota:
      return "REG_PROBLEM_HOMEGROWN";
    case ClubTrainedQuota:
      return "REG_PROBLEM_CLUB_TRAINED";
    case ForeignLimit:
      return "REG_PROBLEM_FOREIGN";
    case WinterChanges:
      return "REG_PROBLEM_WINTER";
    case LeftOut:
      return "REG_PROBLEM_LEFT_OUT";
    case ListClosed:
      return "REG_PROBLEM_CLOSED";
    case ListTooShort:
      return "REG_PROBLEM_TOO_SHORT";
  }
  return "REG_PROBLEM_NONE";
}

int registrationProblemNumber(RegistrationProblem problem,
                              const RegistrationRules& rules)
{
  using enum RegistrationProblem;
  switch (problem)
  {
    case SquadFull:
      return rules.squad_size;
    case HomegrownQuota:
      return rules.homegrown_min;
    case ClubTrainedQuota:
      return rules.club_trained_min;
    case ForeignLimit:
      return rules.foreign_limit.value_or(0);
    case WinterChanges:
      return rules.winter_changes;
    default:
      return 0;
  }
}

void RegistrationCount::add(const RegistrationCandidate& player)
{
  ++total;
  if (player.homegrown) ++homegrown;
  if (player.club_trained) ++club_trained;
  if (player.foreign) ++foreign;
  if (player.new_name) ++new_names;
}

RegistrationProblem SquadRules::canAdd(const RegistrationRules& rules,
                                       const RegistrationCount& count,
                                       const RegistrationCandidate& player,
                                       bool winter)
{
  using enum RegistrationProblem;
  if (rules.foreign_limit.has_value() && player.foreign &&
      count.foreign >= *rules.foreign_limit)
    return ForeignLimit;
  if (rules.squad_size > 0)
  {
    if (count.total >= rules.squad_size) return SquadFull;
    if (!player.homegrown &&
        count.total - count.homegrown >= rules.squad_size - rules.homegrown_min)
      return HomegrownQuota;
    if (!player.club_trained && count.total - count.club_trained >=
                                    rules.squad_size - rules.club_trained_min)
      return ClubTrainedQuota;
  }
  if (winter && player.new_name && rules.winter_changes > 0 &&
      count.new_names >= rules.winter_changes)
    return WinterChanges;
  return None;
}

std::vector<PlayerID> SquadRules::pickList(
    const RegistrationRules& rules,
    std::span<const RegistrationCandidate> players,
    const std::set<PlayerID>& keep, bool winter)
{
  std::vector<const RegistrationCandidate*> ranked;
  for (const RegistrationCandidate& player : players)
    if (player.needs_place) ranked.push_back(&player);
  std::ranges::sort(
      ranked,
      [](const RegistrationCandidate* a, const RegistrationCandidate* b)
      {
        if (a->strength != b->strength) return a->strength > b->strength;
        return a->id < b->id;
      });
  RegistrationCount count;
  std::array<int, CORE_PLACES.size()> lines{};
  std::vector<PlayerID> picked;
  const auto add = [&](const RegistrationCandidate& player)
  {
    if (std::ranges::contains(picked, player.id) ||
        canAdd(rules, count, player, winter) != RegistrationProblem::None)
      return;
    count.add(player);
    ++lines[lineIndex(player.role)];
    picked.push_back(player.id);
  };
  const auto fillCore = [&](std::size_t line)
  {
    for (const RegistrationCandidate* player : ranked)
      if (lineIndex(player->role) == line && lines[line] < CORE_PLACES[line])
        add(*player);
  };
  for (const RegistrationCandidate* player : ranked)
    if (keep.contains(player->id)) add(*player);
  if (rules.squad_size > 0)
    for (std::size_t line = 0; line < CORE_PLACES.size(); ++line)
      fillCore(line);
  for (const RegistrationCandidate* player : ranked) add(*player);
  std::ranges::sort(picked);
  return picked;
}

// ---------------------------------------------------------------------------
// Training records
// ---------------------------------------------------------------------------

int PlayerOrigin::seasonsAt(TeamID team) const
{
  int seasons = 0;
  if (team == FREE_AGENTS_TEAM_ID) return seasons;
  for (const TrainingSpell& spell : spells)
    if (spell.team == team) seasons += spell.seasons;
  return seasons;
}

int PlayerOrigin::seasonsIn(std::int64_t country) const
{
  int seasons = 0;
  if (country == 0) return seasons;
  for (const TrainingSpell& spell : spells)
    if (spell.country == country) seasons += spell.seasons;
  return seasons;
}

bool PlayerOrigin::localIn(std::int64_t country) const
{
  return country != 0 &&
         std::ranges::any_of(
             spells, [country](const TrainingSpell& spell)
             { return spell.local && spell.country == country; });
}

void PlayerOrigin::addSeason(TeamID team, std::int64_t country)
{
  const auto found = std::ranges::find_if(
      spells, [team, country](const TrainingSpell& spell)
      { return spell.team == team && spell.country == country; });
  if (found != spells.end())
    ++found->seasons;
  else
    spells.emplace_back(TrainingSpell{team, country, 1, false});
}

void PlayerOrigin::grantLocal(std::int64_t country)
{
  const auto found = std::ranges::find_if(
      spells,
      [country](const TrainingSpell& spell)
      {
        return spell.team == FREE_AGENTS_TEAM_ID && spell.country == country;
      });
  if (found != spells.end())
    found->local = true;
  else
    spells.emplace_back(TrainingSpell{FREE_AGENTS_TEAM_ID, country, 0, true});
}

PlayerOrigin SquadRegistration::drawOrigin(const Player& player) const
{
  PlayerOrigin origin;
  const int age = player.getAge();
  const int seasons = std::clamp(
      age - SquadRules::TRAINING_FIRST_AGE, 0,
      SquadRules::TRAINING_LAST_AGE - SquadRules::TRAINING_FIRST_AGE + 1);
  if (seasons == 0) return origin;
  const TeamID team = player.getTeamId();
  const LeagueID league = leagueOf(*gamedata, team);
  const LeagueInfo& info = leagueInfo(league);
  const WorldInfo& world = worldInfo();
  const auto home = world.home.find(player.getNationality());
  const std::int64_t home_country = home != world.home.end() ? home->second : 0;
  TrainingSpell spell{FREE_AGENTS_TEAM_ID, home_country, seasons, false};
  WorldRng rng =
      WorldRng::stream(gamedata->getWorldSeed(), RngDomain::Migration,
                       player.getId(), ORIGIN_KEY);
  const double place = rng.uniform01();
  const double detail = rng.uniform01();
  const auto byAge = [age](double young, double prime, double older)
  {
    if (age <= YOUNG_AGE) return young;
    return age <= PRIME_AGE ? prime : older;
  };
  if (league != 0)
  {
    if (age <= ACADEMY_AGE)
    {
      spell.team = team;
      spell.country = info.country;
    }
    else if (isNative(player.getNationality(), league, info))
    {
      spell.country = info.country;
      if (place <
          byAge(OWN_ACADEMY_YOUNG, OWN_ACADEMY_PRIME, OWN_ACADEMY_OLDER))
        spell.team = team;
      else if (detail < TRAINED_ABROAD)
        spell.country = 0;
    }
    else if (place < byAge(FOREIGNER_TRAINED_HERE_YOUNG,
                           FOREIGNER_TRAINED_HERE_PRIME,
                           FOREIGNER_TRAINED_HERE_OLDER))
    {
      spell.country = info.country;
      if (detail < FOREIGNER_OWN_ACADEMY) spell.team = team;
    }
  }
  origin.spells.push_back(spell);
  return origin;
}

const PlayerOrigin& SquadRegistration::originOf(const Player& player,
                                                PlayerOrigin& drawn) const
{
  if (const auto found = origins.find(player.getId()); found != origins.end())
    return found->second;
  drawn = drawOrigin(player);
  return drawn;
}

void SquadRegistration::completeOrigins()
{
  for (const auto& reference : gamedata->getPlayersVector())
  {
    const Player& player = reference.get();
    if (origins.contains(player.getId())) continue;
    origins.try_emplace(player.getId(), drawOrigin(player));
    changed_origins.insert(player.getId());
  }
}

void SquadRegistration::settleForeignPlayers()
{
  const StatsConfig& config = gamedata->getStatsConfig();
  for (const auto& reference : gamedata->getTeamsVector())
  {
    const Team& team = reference.get();
    const RegistrationRules& rules =
        rulesFor(team.getId(), RegistrationScope::League);
    if (!rules.foreign_limit.has_value()) continue;
    std::vector<std::pair<double, PlayerID>> foreigners;
    for (const PlayerID player_id : squadOf(team.getId()))
    {
      const Player& player = gamedata->getPlayer(player_id)->get();
      if (statusOf(player, origins.at(player_id), team.getId(),
                   team.getLeagueId(), rules)
              .foreign)
        foreigners.emplace_back(-player.getOverall(config), player_id);
    }
    const auto limit = static_cast<std::size_t>(*rules.foreign_limit);
    if (foreigners.size() <= limit) continue;
    std::ranges::sort(foreigners);
    foreigners.resize(foreigners.size() - limit);
    for (const auto& [strength, player_id] : foreigners)
    {
      origins.at(player_id).grantLocal(leagueInfo(team.getLeagueId()).country);
      changed_origins.insert(player_id);
    }
  }
}

void SquadRegistration::onSeasonEnd()
{
  completeOrigins();
  for (const auto& reference : gamedata->getPlayersVector())
  {
    const Player& player = reference.get();
    const LeagueID league = leagueOf(*gamedata, player.getTeamId());
    if (league == 0 || player.getAge() < SquadRules::TRAINING_FIRST_AGE ||
        player.getAge() > SquadRules::TRAINING_LAST_AGE)
      continue;
    origins.at(player.getId())
        .addSeason(player.getTeamId(), leagueInfo(league).country);
  }
  // Players who left football need no record any more.
  std::erase_if(origins, [this](const auto& entry)
                { return !gamedata->getPlayer(entry.first); });
  rewrite_all = true;
}

// ---------------------------------------------------------------------------
// Status
// ---------------------------------------------------------------------------

bool RegistrationList::has(PlayerID player, std::byte flag) const
{
  const auto found = players.find(player);
  return found != players.end() && (found->second & flag) != NO_FLAGS;
}

SquadRegistration::SquadRegistration(std::shared_ptr<GameData> game_data)
    : gamedata(std::move(game_data))
{
}

const RegistrationRules& SquadRegistration::rulesFor(
    TeamID team, RegistrationScope scope) const
{
  static const RegistrationRules NONE{};
  const LeagueID league = leagueOf(*gamedata, team);
  if (league == 0) return NONE;
  if (scope == RegistrationScope::League) return leagueInfo(league).rules;
  const auto& confederations = worldInfo().confederations;
  const auto found = confederations.find(leagueProfile(league).confederation);
  return found != confederations.end() ? found->second : NONE;
}

RegistrationCandidate SquadRegistration::assess(const Player& player,
                                                TeamID team,
                                                RegistrationScope scope) const
{
  PlayerOrigin drawn;
  RegistrationCandidate result =
      statusOf(player, originOf(player, drawn), team, leagueOf(*gamedata, team),
               rulesFor(team, scope));
  result.strength = player.getOverall(gamedata->getStatsConfig());
  if (player.getDynamics().injury_days > LONG_INJURY_DAYS)
    result.strength -= LONG_INJURY_PENALTY;
  return result;
}

bool SquadRegistration::mayPlay(const Player& player, MatchType type) const
{
  using enum MatchType;
  if (type != LEAGUE && type != CONTINENTAL) return true;
  const RegistrationScope scope = type == LEAGUE
                                      ? RegistrationScope::League
                                      : RegistrationScope::Continental;
  const TeamID team = player.getTeamId();
  if (const RegistrationList* submitted = list(team, scope);
      !submitted || submitted->phase == RegistrationPhase::Open ||
      submitted->has(player.getId(), RegistrationList::REGISTERED))
    return true;
  PlayerOrigin drawn;
  return !statusOf(player, originOf(player, drawn), team,
                   leagueOf(*gamedata, team), rulesFor(team, scope))
              .needs_place;
}

bool SquadRegistration::hasRoomFor(TeamID team, const Player& player) const
{
  const RegistrationRules& rules = rulesFor(team, RegistrationScope::League);
  if (!rules.limited()) return true;
  const LeagueID league = leagueOf(*gamedata, team);
  PlayerOrigin drawn;
  const RegistrationCandidate signing =
      statusOf(player, originOf(player, drawn), team, league, rules);
  const bool foreign = rules.foreign_limit.has_value() && signing.foreign;
  const bool untrained = rules.homegrown_min > 0 && !signing.homegrown;
  if (!signing.needs_place || (!foreign && !untrained)) return true;
  int foreigners = 0;
  int others = 0;
  for (const PlayerID player_id : squadOf(team))
  {
    const Player& member = gamedata->getPlayer(player_id)->get();
    const RegistrationCandidate status =
        statusOf(member, originOf(member, drawn), team, league, rules);
    if (!status.needs_place) continue;
    if (status.foreign) ++foreigners;
    if (!status.homegrown) ++others;
  }
  return !(foreign && foreigners >= *rules.foreign_limit) &&
         !(untrained && others >= rules.squad_size - rules.homegrown_min);
}

// ---------------------------------------------------------------------------
// Lists
// ---------------------------------------------------------------------------

SquadRegistration::Dates SquadRegistration::datesFor(
    TeamID team, RegistrationScope scope) const
{
  const RegistrationRules& rules = rulesFor(team, scope);
  const TransferWindows::CountryRules& windows =
      TransferWindows::rulesFor(leagueOf(*gamedata, team));
  const auto on = [](int year, const TransferWindows::MonthDay& day)
  {
    return GameDateValue(static_cast<std::uint16_t>(year), day.month, day.day);
  };
  return {
      .summer = SeasonCalendar::addDays(
          on(season_year, windows.mid_year.closes), rules.summer_deadline_days),
      .winter_opens = on(season_year + 1, windows.start_of_year.opens),
      .winter = SeasonCalendar::addDays(
          on(season_year + 1, windows.start_of_year.closes),
          rules.winter_deadline_days),
  };
}

bool SquadRegistration::winterOpen(const RegistrationList& list,
                                   const Dates& dates,
                                   const GameDateValue& date)
{
  return list.phase == RegistrationPhase::Season &&
         !(date < dates.winter_opens) && !(dates.winter < date);
}

std::vector<PlayerID> SquadRegistration::squadOf(TeamID team_id) const
{
  std::vector<PlayerID> ids;
  const auto team = gamedata->getTeam(team_id);
  if (!team) return ids;
  for (const auto* group :
       {&team->get().getPlayerIDs(), &team->get().getAcademyIDs()})
    for (const PlayerID player_id : *group)
      if (gamedata->getPlayer(player_id)) ids.push_back(player_id);
  return ids;
}

std::vector<RegistrationCandidate> SquadRegistration::candidates(
    TeamID team, RegistrationScope scope, const RegistrationList& list) const
{
  std::vector<RegistrationCandidate> result;
  for (const PlayerID player_id : squadOf(team))
  {
    result.push_back(
        assess(gamedata->getPlayer(player_id)->get(), team, scope));
    result.back().new_name = !list.has(player_id, RegistrationList::BASE);
  }
  return result;
}

const RegistrationList* SquadRegistration::list(TeamID team,
                                                RegistrationScope scope) const
{
  const auto found = lists.find({team, scope});
  return found != lists.end() ? &found->second : nullptr;
}

void SquadRegistration::createLists()
{
  for (const auto& reference : gamedata->getTeamsVector())
  {
    const TeamID team = reference.get().getId();
    if (team == FREE_AGENTS_TEAM_ID) continue;
    for (const RegistrationScope scope : REGISTRATION_SCOPES)
    {
      const ListKey key{team, scope};
      if (lists.contains(key) || !rulesFor(team, scope).limited() ||
          (scope == RegistrationScope::Continental &&
           !(in_continental && in_continental(team))))
        continue;
      lists.try_emplace(key);
      changed_lists.insert(key);
    }
  }
}

bool SquadRegistration::prune(TeamID team, RegistrationList& list) const
{
  const std::vector<PlayerID> squad = squadOf(team);
  return std::erase_if(list.players, [&squad](const auto& entry)
                       { return !std::ranges::contains(squad, entry.first); }) >
         0;
}

void SquadRegistration::apply(RegistrationList& list,
                              const std::vector<PlayerID>& names, bool base)
{
  for (auto& [player_id, flags] : list.players)
    flags &= ~RegistrationList::REGISTERED;
  for (const PlayerID player_id : names)
    list.players[player_id] |= RegistrationList::REGISTERED |
                               (base ? RegistrationList::BASE : NO_FLAGS);
}

bool SquadRegistration::fillEmptyPlaces(const ListKey& key,
                                        RegistrationList& list,
                                        bool winter) const
{
  const auto& [team, scope] = key;
  std::vector<RegistrationCandidate> players = candidates(team, scope, list);
  const std::set<PlayerID> keep = registeredIn(list);
  std::erase_if(players,
                [&keep, &list](const RegistrationCandidate& player)
                {
                  return !keep.contains(player.id) &&
                         list.has(player.id, RegistrationList::LEFT_OUT);
                });
  const std::vector<PlayerID> names =
      SquadRules::pickList(rulesFor(team, scope), players, keep, winter);
  if (std::ranges::all_of(names, [&keep](PlayerID player_id)
                          { return keep.contains(player_id); }))
    return false;
  // Places taken outside the windows are no mid-season changes.
  apply(list, names, !winter);
  return true;
}

void SquadRegistration::submit(const ListKey& key, RegistrationList& list,
                               RegistrationPhase next, bool managed)
{
  const auto& [team, scope] = key;
  const bool winter = next == RegistrationPhase::Final;
  prune(team, list);
  std::vector<RegistrationCandidate> players = candidates(team, scope, list);
  std::set<PlayerID> keep;
  if (managed && (winter || list.touched)) keep = registeredIn(list);
  // The manager's own list is submitted as he left it, once it holds
  // enough players for a side: a short list would let those left out
  // play as emergency cover.
  if (managed && list.touched)
  {
    keepCore(players, keep);
    std::erase_if(players, [&keep](const RegistrationCandidate& player)
                  { return !keep.contains(player.id); });
  }
  apply(list,
        SquadRules::pickList(rulesFor(team, scope), players, keep, winter),
        !winter);
  for (const RegistrationCandidate& player : candidates(team, scope, list))
    if (player.needs_place &&
        !list.has(player.id, RegistrationList::REGISTERED))
      list.players[player.id] |= RegistrationList::LEFT_OUT;
  list.phase = next;
  changed_lists.insert(key);
}

void SquadRegistration::closeWindows(const GameDateValue& date,
                                     TeamID managed_team_id, Inbox* inbox)
{
  for (auto& [key, list] : lists)
  {
    const auto& [team, scope] = key;
    if (list.phase == RegistrationPhase::Final) continue;
    const Dates dates = datesFor(team, scope);
    const bool managed =
        team == managed_team_id && managed_team_id != FREE_AGENTS_TEAM_ID;
    bool submitted = false;
    if (list.phase == RegistrationPhase::Open && dates.summer < date)
    {
      submit(key, list, RegistrationPhase::Season, managed);
      submitted = true;
    }
    if (list.phase == RegistrationPhase::Season && dates.winter < date)
    {
      submit(key, list, RegistrationPhase::Final, managed);
      submitted = true;
    }
    if (submitted && managed && inbox) postSubmitted(key, list, date, *inbox);
  }
}

void SquadRegistration::start(const GameDateValue& date, TeamID managed_team_id,
                              Inbox& inbox)
{
  completeOrigins();
  if (!initialised) settleForeignPlayers();
  initialised = true;
  if (const std::uint16_t year = SeasonCalendar::seasonStartYear(date);
      year != season_year)
  {
    season_year = year;
    lists.clear();
    rewrite_all = true;
  }
  createLists();
  closeWindows(date, managed_team_id, &inbox);
}

void SquadRegistration::onDay(const GameDateValue& date, TeamID managed_team_id,
                              Inbox& inbox)
{
  const std::uint16_t year = SeasonCalendar::seasonStartYear(date);
  const bool new_season = year != season_year;
  if (new_season)
  {
    season_year = year;
    lists.clear();
    rewrite_all = true;
  }
  if (new_season || SeasonCalendar::dayOfWeek(date) == SeasonCalendar::MONDAY)
  {
    completeOrigins();
    createLists();
    // Computer-run clubs look after their lists once a week.
    for (auto& [key, list] : lists)
    {
      const auto& [team, scope] = key;
      if (team == managed_team_id || list.phase == RegistrationPhase::Open)
        continue;
      const RegistrationList before = list;
      prune(team, list);
      if (winterOpen(list, datesFor(team, scope), date))
        apply(list,
              SquadRules::pickList(rulesFor(team, scope),
                                   candidates(team, scope, list), {}, true),
              false);
      else
        fillEmptyPlaces(key, list, false);
      if (!(list == before)) changed_lists.insert(key);
    }
  }
  closeWindows(date, managed_team_id, &inbox);
  if (managed_team_id == FREE_AGENTS_TEAM_ID) return;
  for (const RegistrationScope scope : REGISTRATION_SCOPES)
  {
    const auto found = lists.find({managed_team_id, scope});
    if (found == lists.end()) continue;
    if (prune(managed_team_id, found->second))
      changed_lists.insert(found->first);
    if (found->second.phase != RegistrationPhase::Open)
      announceNewcomers(found->first, found->second, date, inbox);
  }
  remind(date, managed_team_id, inbox);
}

// ---------------------------------------------------------------------------
// The manager's list
// ---------------------------------------------------------------------------

RegistrationOverview SquadRegistration::overview(
    TeamID team, RegistrationScope scope, const GameDateValue& date) const
{
  RegistrationOverview view;
  const RegistrationList* current = list(team, scope);
  if (!current) return view;
  const Dates dates = datesFor(team, scope);
  view.available = true;
  view.rules = rulesFor(team, scope);
  view.phase = current->phase;
  view.touched = current->touched;
  view.winter = winterOpen(*current, dates, date);
  view.window_open = view.winter || current->phase == RegistrationPhase::Open;
  if (current->phase == RegistrationPhase::Open)
    view.deadline = dates.summer;
  else if (current->phase == RegistrationPhase::Season)
    view.deadline = dates.winter;

  RegistrationCount squad;
  std::vector<RegistrationCandidate> players =
      candidates(team, scope, *current);
  for (const RegistrationCandidate& player : players)
  {
    if (current->has(player.id, RegistrationList::REGISTERED))
      view.used.add(player);
    if (player.needs_place) squad.add(player);
  }
  view.blocked_places =
      std::max({0, view.rules.homegrown_min - squad.homegrown,
                view.rules.club_trained_min - squad.club_trained});
  std::ranges::sort(
      players,
      [](const RegistrationCandidate& a, const RegistrationCandidate& b)
      {
        if (a.strength != b.strength) return a.strength > b.strength;
        return a.id < b.id;
      });
  std::array<int, CORE_PLACES.size()> playable{};
  for (const RegistrationCandidate& player : players)
    if (!player.needs_place ||
        current->has(player.id, RegistrationList::REGISTERED))
      ++playable[lineIndex(player.role)];
  for (const RegistrationCandidate& player : players)
  {
    RegistrationMember member;
    member.player = player;
    member.registered = current->has(player.id, RegistrationList::REGISTERED);
    member.may_play = current->phase == RegistrationPhase::Open ||
                      member.registered || !player.needs_place;
    member.problem = changeProblem(view.rules, view.used, player, *current,
                                   view.window_open, view.winter);
    if (const auto line = lineIndex(player.role);
        view.winter && member.registered && player.needs_place &&
        member.problem == RegistrationProblem::None &&
        playable[line] <= CORE_PLACES[line])
      member.problem = RegistrationProblem::ListTooShort;
    view.members.push_back(member);
  }
  return view;
}

RegistrationProblem SquadRegistration::setRegistered(TeamID team,
                                                     RegistrationScope scope,
                                                     PlayerID player,
                                                     bool registered,
                                                     const GameDateValue& date)
{
  const auto found = lists.find({team, scope});
  if (found == lists.end()) return RegistrationProblem::NoRules;
  const RegistrationOverview view = overview(team, scope, date);
  const auto member =
      std::ranges::find_if(view.members, [player](const RegistrationMember& m)
                           { return m.player.id == player; });
  if (member == view.members.end()) return RegistrationProblem::NotInSquad;
  if (member->registered == registered) return RegistrationProblem::None;
  if (member->problem != RegistrationProblem::None) return member->problem;
  RegistrationList& list = found->second;
  std::byte& flags = list.players[player];
  if (registered)
    // A place taken outside the windows is no mid-season change.
    flags |= RegistrationList::REGISTERED |
             (view.window_open ? NO_FLAGS : RegistrationList::BASE);
  else
    // He is no newcomer to be told about: the manager took him off himself.
    flags =
        (flags & ~RegistrationList::REGISTERED) |
        (list.phase == RegistrationPhase::Open ? NO_FLAGS
                                               : RegistrationList::NOTIFIED);
  if (flags == NO_FLAGS) list.players.erase(player);
  list.touched = true;
  changed_lists.insert(found->first);
  return RegistrationProblem::None;
}

RegistrationProblem SquadRegistration::autoPick(TeamID team,
                                                RegistrationScope scope,
                                                const GameDateValue& date)
{
  const auto found = lists.find({team, scope});
  if (found == lists.end()) return RegistrationProblem::NoRules;
  RegistrationList& list = found->second;
  prune(team, list);
  if (const bool winter = winterOpen(list, datesFor(team, scope), date);
      !winter && list.phase != RegistrationPhase::Open)
  {
    if (!fillEmptyPlaces(found->first, list, false))
      return RegistrationProblem::ListClosed;
  }
  else
  {
    apply(list,
          SquadRules::pickList(rulesFor(team, scope),
                               candidates(team, scope, list), {}, winter),
          false);
    if (winter) markUnregisteredNotified(list);
    std::erase_if(list.players,
                  [](const auto& entry) { return entry.second == NO_FLAGS; });
  }
  list.touched = true;
  changed_lists.insert(found->first);
  return RegistrationProblem::None;
}

// ---------------------------------------------------------------------------
// Messages
// ---------------------------------------------------------------------------

void SquadRegistration::postSubmitted(const ListKey& key,
                                      const RegistrationList& list,
                                      const GameDateValue& date,
                                      Inbox& inbox) const
{
  constexpr std::size_t MAX_NAMES = 8;
  int registered = 0;
  std::string left_out;
  std::size_t missing = 0;
  for (const auto& [player_id, flags] : list.players)
  {
    if ((flags & RegistrationList::REGISTERED) != NO_FLAGS)
    {
      ++registered;
      continue;
    }
    if ((flags & RegistrationList::LEFT_OUT) == NO_FLAGS) continue;
    const auto player = gamedata->getPlayer(player_id);
    if (!player) continue;
    if (missing < MAX_NAMES)
      left_out += (left_out.empty() ? "" : ", ") + player->get().getName();
    ++missing;
  }
  if (missing > MAX_NAMES) left_out += std::format(" +{}", missing - MAX_NAMES);
  InboxMessage message;
  message.date = date;
  message.category = InboxCategory::General;
  message.title_key = "REG_INBOX_SUBMITTED_TITLE";
  message.body_key = missing == 0 ? "REG_INBOX_SUBMITTED_ALL_BODY"
                                  : "REG_INBOX_SUBMITTED_BODY";
  message.args = {scopeArg(key.second), std::to_string(registered), left_out};
  message.team_id = key.first;
  inbox.add(std::move(message));
}

void SquadRegistration::announceNewcomers(const ListKey& key,
                                          RegistrationList& list,
                                          const GameDateValue& date,
                                          Inbox& inbox)
{
  const auto& [team, scope] = key;
  // The assistant keeps looking after a list the manager never touched.
  if (!list.touched &&
      fillEmptyPlaces(key, list, winterOpen(list, datesFor(team, scope), date)))
    changed_lists.insert(key);
  const RegistrationOverview view = overview(team, scope, date);
  for (const RegistrationMember& member : view.members)
  {
    const PlayerID player_id = member.player.id;
    if (member.may_play || list.has(player_id, RegistrationList::LEFT_OUT |
                                                   RegistrationList::NOTIFIED))
      continue;
    list.players[player_id] |= RegistrationList::NOTIFIED;
    changed_lists.insert(key);
    InboxMessage message;
    message.date = date;
    message.category = InboxCategory::General;
    message.title_key = "REG_INBOX_NEWCOMER_TITLE";
    message.body_key = member.problem == RegistrationProblem::None
                           ? "REG_INBOX_NEWCOMER_BODY"
                           : "REG_INBOX_NEWCOMER_NO_PLACE_BODY";
    message.args = {gamedata->getPlayer(player_id)->get().getName(),
                    scopeArg(scope)};
    message.player_id = player_id;
    message.team_id = team;
    inbox.add(std::move(message));
  }
}

void SquadRegistration::remind(const GameDateValue& date,
                               TeamID managed_team_id, Inbox& inbox) const
{
  for (const RegistrationScope scope : REGISTRATION_SCOPES)
  {
    const RegistrationList* current = list(managed_team_id, scope);
    if (!current || current->phase == RegistrationPhase::Final) continue;
    const Dates dates = datesFor(managed_team_id, scope);
    if (current->phase == RegistrationPhase::Season &&
        !winterOpen(*current, dates, date))
      continue;
    const GameDateValue& deadline =
        current->phase == RegistrationPhase::Open ? dates.summer : dates.winter;
    if (const std::int32_t days = dayOrdinal(deadline) - dayOrdinal(date);
        !std::ranges::contains(REMINDER_DAYS, days))
      continue;
    const RegistrationOverview view = overview(managed_team_id, scope, date);
    int without_place = 0;
    bool can_add = false;
    for (const RegistrationMember& member : view.members)
    {
      if (member.registered || !member.player.needs_place) continue;
      ++without_place;
      can_add = can_add || member.problem == RegistrationProblem::None;
    }
    // Nothing to decide: every place is used or everyone has one.
    if (without_place == 0 || !can_add) continue;
    InboxMessage message;
    message.date = date;
    message.category = InboxCategory::General;
    message.title_key = "REG_INBOX_REMINDER_TITLE";
    message.body_key = current->touched ? "REG_INBOX_REMINDER_BODY"
                                        : "REG_INBOX_REMINDER_AUTO_BODY";
    message.args = {scopeArg(scope), deadline.toString(),
                    std::to_string(without_place)};
    message.team_id = managed_team_id;
    inbox.add(std::move(message));
  }
}

// ---------------------------------------------------------------------------
// Persistence
// ---------------------------------------------------------------------------

void SquadRegistration::load(const DatabaseConnection& db)
{
  season_year = 0;
  initialised = false;
  origins.clear();
  lists.clear();
  forEachRow(db, "SELECT season_year FROM RegistrationState WHERE id = 1;",
             [this](sqlite3_stmt* stmt)
             {
               initialised = true;
               season_year =
                   static_cast<std::uint16_t>(sqlite3_column_int(stmt, 0));
             });
  forEachRow(
      db,
      "SELECT player_id, team_id, country_id, seasons, local FROM "
      "PlayerOrigins ORDER BY player_id, slot;",
      [this](sqlite3_stmt* stmt)
      {
        PlayerOrigin& origin =
            origins[static_cast<PlayerID>(sqlite3_column_int64(stmt, 0))];
        const TrainingSpell spell{
            static_cast<TeamID>(sqlite3_column_int(stmt, 1)),
            sqlite3_column_int64(stmt, 2), sqlite3_column_int(stmt, 3),
            sqlite3_column_int(stmt, 4) != 0};
        // An empty row marks a player with no seasons yet.
        if (spell.seasons > 0 || spell.local) origin.spells.push_back(spell);
      });
  forEachRow(
      db, "SELECT team_id, scope, phase, touched FROM RegistrationLists;",
      [this](sqlite3_stmt* stmt)
      {
        RegistrationList& list = lists[{
            static_cast<TeamID>(sqlite3_column_int(stmt, 0)),
            static_cast<RegistrationScope>(sqlite3_column_int(stmt, 1))}];
        list.phase =
            static_cast<RegistrationPhase>(sqlite3_column_int(stmt, 2));
        list.touched = sqlite3_column_int(stmt, 3) != 0;
      });
  forEachRow(
      db, "SELECT team_id, scope, player_id, flags FROM RegistrationEntries;",
      [this](sqlite3_stmt* stmt)
      {
        const auto found = lists.find(
            {static_cast<TeamID>(sqlite3_column_int(stmt, 0)),
             static_cast<RegistrationScope>(sqlite3_column_int(stmt, 1))});
        if (found != lists.end())
          found->second
              .players[static_cast<PlayerID>(sqlite3_column_int64(stmt, 2))] =
              static_cast<std::byte>(sqlite3_column_int(stmt, 3));
      });
  onSaved();
}

void SquadRegistration::save(const DatabaseConnection& db) const
{
  execute(db, "DELETE FROM RegistrationState;");
  sqlite3_stmt* state = db.prepareStatement(
      "INSERT INTO RegistrationState (id, season_year) VALUES (1, ?);");
  sqlite3_bind_int(state, 1, season_year);
  runAgain(db, state);
  sqlite3_finalize(state);

  if (rewrite_all)
  {
    execute(db, "DELETE FROM PlayerOrigins;");
    execute(db, "DELETE FROM RegistrationLists;");
    execute(db, "DELETE FROM RegistrationEntries;");
  }
  sqlite3_stmt* drop_origin =
      db.prepareStatement("DELETE FROM PlayerOrigins WHERE player_id = ?;");
  sqlite3_stmt* add_origin = db.prepareStatement(
      "INSERT INTO PlayerOrigins (player_id, slot, team_id, country_id, "
      "seasons, local) VALUES (?, ?, ?, ?, ?, ?);");
  if (rewrite_all)
  {
    for (const auto& [player_id, origin] : origins)
      writeOrigin(db, add_origin, player_id, origin);
  }
  else
  {
    for (const PlayerID player_id : changed_origins)
    {
      sqlite3_bind_int64(drop_origin, 1, player_id);
      runAgain(db, drop_origin);
      if (const auto found = origins.find(player_id); found != origins.end())
        writeOrigin(db, add_origin, player_id, found->second);
    }
  }
  sqlite3_finalize(drop_origin);
  sqlite3_finalize(add_origin);

  sqlite3_stmt* drop_entries = db.prepareStatement(
      "DELETE FROM RegistrationEntries WHERE team_id = ? AND scope = ?;");
  sqlite3_stmt* add_list = db.prepareStatement(
      "INSERT OR REPLACE INTO RegistrationLists (team_id, scope, phase, "
      "touched) VALUES (?, ?, ?, ?);");
  sqlite3_stmt* add_entry = db.prepareStatement(
      "INSERT INTO RegistrationEntries (team_id, scope, player_id, flags) "
      "VALUES (?, ?, ?, ?);");
  for (const auto& [key, list] : lists)
  {
    if (!rewrite_all && !changed_lists.contains(key)) continue;
    const int team = key.first;
    const int scope = std::to_underlying(key.second);
    sqlite3_bind_int(drop_entries, 1, team);
    sqlite3_bind_int(drop_entries, 2, scope);
    runAgain(db, drop_entries);
    sqlite3_bind_int(add_list, 1, team);
    sqlite3_bind_int(add_list, 2, scope);
    sqlite3_bind_int(add_list, 3, std::to_underlying(list.phase));
    sqlite3_bind_int(add_list, 4, list.touched ? 1 : 0);
    runAgain(db, add_list);
    for (const auto& [player_id, flags] : list.players)
    {
      sqlite3_bind_int(add_entry, 1, team);
      sqlite3_bind_int(add_entry, 2, scope);
      sqlite3_bind_int64(add_entry, 3, player_id);
      sqlite3_bind_int(add_entry, 4, std::to_integer<int>(flags));
      runAgain(db, add_entry);
    }
  }
  sqlite3_finalize(drop_entries);
  sqlite3_finalize(add_list);
  sqlite3_finalize(add_entry);
}

void SquadRegistration::onSaved()
{
  rewrite_all = false;
  changed_origins.clear();
  changed_lists.clear();
}
