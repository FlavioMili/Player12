// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <set>
#include <span>
#include <utility>
#include <vector>

#include "global/languages.h"
#include "global/types.h"
#include "model/gamedate.h"

class DatabaseConnection;
class GameData;
class Inbox;
class Player;

/**
 * @enum RegistrationScope
 * @brief Competitions a list is for (values are persisted). Domestic cups
 * and friendlies need no registration.
 */
enum class RegistrationScope : std::uint8_t
{
  League = 0,
  Continental = 1
};

/** Both scopes, in display order. */
inline constexpr std::array<RegistrationScope, 2> REGISTRATION_SCOPES = {
    RegistrationScope::League, RegistrationScope::Continental};

/**
 * @struct RegistrationRules
 * @brief Squad registration rules of a league or a confederation: the
 * optional "registration" object of the world database (format reference:
 * assets/world/README.md). Default-constructed rules limit nothing.
 */
struct RegistrationRules
{
  int squad_size = 0;       /*!< Places on the list; 0 = no list limit. */
  int homegrown_min = 0;    /*!< Places kept for home-grown players. */
  int club_trained_min = 0; /*!< Places kept for club-trained players. */
  /** Players up to this age play without a place (0 = nobody). */
  int exempt_age = 0;
  /** Seasons at the club from the age of 15 the age exemption asks for. */
  int exempt_club_seasons = 0;
  /** Most foreign players on the list; nullopt = no limit. */
  std::optional<int> foreign_limit;
  /** Peoples not counted as foreign besides the country's own. */
  std::vector<Language> local_nationalities;
  /** Days between the close of the transfer window and the deadline. */
  int summer_deadline_days = 0;
  int winter_deadline_days = 0;
  /** New names allowed at mid-season; 0 = any number. */
  int winter_changes = 0;

  /** True when the rules restrict who may play at all. */
  [[nodiscard]] bool limited() const
  {
    return squad_size > 0 || foreign_limit.has_value();
  }
  /** Reads a "registration" object; wrong types count as absent. */
  static RegistrationRules fromJson(const nlohmann::json& json);

  bool operator==(const RegistrationRules&) const = default;
};

/**
 * @enum RegistrationProblem
 * @brief Why a player cannot join (or leave) a list right now.
 */
enum class RegistrationProblem : std::uint8_t
{
  None = 0,
  NoRules,          /*!< The competition has no registration rules. */
  NotInSquad,       /*!< Not a player of the club. */
  NoPlaceNeeded,    /*!< Exempt: he may play without a place. */
  SquadFull,        /*!< Every place is taken. */
  HomegrownQuota,   /*!< Only places for home-grown players are left. */
  ClubTrainedQuota, /*!< Only places for club-trained players are left. */
  ForeignLimit,     /*!< The foreign places are taken. */
  WinterChanges,    /*!< The mid-season changes are used up. */
  LeftOut,          /*!< Left out at the deadline; the next window counts. */
  ListClosed,       /*!< The list is final until the next window. */
  ListTooShort      /*!< Too few players would be left to pick a side. */
};

/** Language key explaining @p problem (args: see registrationProblemArg). */
const char* registrationProblemKey(RegistrationProblem problem);
/** The number {0} of the explanation: places, limit or changes. */
int registrationProblemNumber(RegistrationProblem problem,
                              const RegistrationRules& rules);

/** @brief What the rules see of a player at a given club. */
struct RegistrationCandidate
{
  PlayerID id = 0;
  PlayerRole role = PlayerRole::UNKNOWN;
  int age = 0;
  double strength = 0.0; /*!< Overall, less for a long injury. */
  bool foreign = false;
  bool homegrown = false;    /*!< Three seasons in the country, 15 to 21. */
  bool club_trained = false; /*!< Three seasons at the club, 15 to 21. */
  bool needs_place = false;  /*!< False: he plays without a place. */
  bool new_name = false; /*!< Not on the list submitted before the season. */
};

/** @brief Places used on a list. */
struct RegistrationCount
{
  int total = 0;
  int homegrown = 0;
  int club_trained = 0;
  int foreign = 0;
  int new_names = 0;

  void add(const RegistrationCandidate& player);
};

/** @brief The rules as pure functions (no career state). */
namespace SquadRules
{
/** Seasons between 15 and 21 that make a player home-grown or club-trained. */
inline constexpr int TRAINED_SEASONS = 3;
inline constexpr int TRAINING_FIRST_AGE = 15;
inline constexpr int TRAINING_LAST_AGE = 21;

/** Whether @p player fits next to the players in @p count. @p winter
 * applies the limit on mid-season changes. */
RegistrationProblem canAdd(const RegistrationRules& rules,
                           const RegistrationCount& count,
                           const RegistrationCandidate& player, bool winter);

/**
 * The best legal list: @p keep first (as far as the rules allow), then a
 * balanced core (goalkeepers, defenders, midfielders, forwards) and the
 * strongest players left. Players who need no place are skipped. Ordered by
 * id; the same input always gives the same list.
 */
std::vector<PlayerID> pickList(const RegistrationRules& rules,
                               std::span<const RegistrationCandidate> players,
                               const std::set<PlayerID>& keep, bool winter);
}  // namespace SquadRules

/** @brief Seasons a player spent somewhere between the ages of 15 and 21. */
struct TrainingSpell
{
  TeamID team = 0;          /*!< 0 = a club outside the player's history. */
  std::int64_t country = 0; /*!< World country; 0 = outside the world. */
  int seasons = 0;
  /** Counts as a local player in this country (passport, residence). */
  bool local = false;

  bool operator==(const TrainingSpell&) const = default;
};

/** @brief Where a player was trained. */
struct PlayerOrigin
{
  std::vector<TrainingSpell> spells;

  [[nodiscard]] int seasonsAt(TeamID team) const;
  [[nodiscard]] int seasonsIn(std::int64_t country) const;
  [[nodiscard]] bool localIn(std::int64_t country) const;
  void addSeason(TeamID team, std::int64_t country);
  void grantLocal(std::int64_t country);

  bool operator==(const PlayerOrigin&) const = default;
};

/**
 * @enum RegistrationPhase
 * @brief Life of a list during a season (values are persisted).
 */
enum class RegistrationPhase : std::uint8_t
{
  Open = 0, /*!< Before the first deadline: nobody is restricted yet. */
  Season,   /*!< Submitted; can change in the mid-season window. */
  Final     /*!< Submitted again after the mid-season window. */
};

/** @brief One club's list for one scope. */
struct RegistrationList
{
  /** Flags of a player on record (persisted). */
  static constexpr std::byte REGISTERED{1}; /*!< On the list. */
  /** On the list submitted before the season. */
  static constexpr std::byte BASE{2};
  /** At the club at a deadline without a place. */
  static constexpr std::byte LEFT_OUT{4};
  /** The manager was told he has no place. */
  static constexpr std::byte NOTIFIED{8};

  RegistrationPhase phase = RegistrationPhase::Open;
  bool touched = false; /*!< The manager edited it this season. */
  std::map<PlayerID, std::byte> players;

  [[nodiscard]] bool has(PlayerID player, std::byte flag) const;

  bool operator==(const RegistrationList&) const = default;
};

/** @brief A squad player as the registration screen shows him. */
struct RegistrationMember
{
  RegistrationCandidate player;
  bool registered = false;
  bool may_play = true; /*!< Selectable in the competition today. */
  /** Why the opposite of his present state is not possible now. */
  RegistrationProblem problem = RegistrationProblem::None;
};

/** @brief A club's list with everything the registration screen needs. */
struct RegistrationOverview
{
  bool available = false; /*!< The club has a list in this scope. */
  RegistrationRules rules;
  RegistrationCount used;
  RegistrationPhase phase = RegistrationPhase::Open;
  bool window_open = false; /*!< Names can be added and removed freely. */
  bool winter = false;      /*!< The open window is the mid-season one. */
  bool touched = false;
  /** Next deadline; nullopt once the list is final. */
  std::optional<GameDateValue> deadline;
  /** Places the squad cannot fill for lack of trained players. */
  int blocked_places = 0;
  std::vector<RegistrationMember> members; /*!< Strongest first. */
};

/**
 * @class SquadRegistration
 * @brief Registration lists of every club, and where players were trained.
 *
 * A league or confederation with registration rules asks each club for a
 * list. It is open from 1 July to the first deadline (the close of the
 * club's transfer window plus the days the rules allow) and nobody is
 * restricted until then. At the deadline clubs run by the computer, and a
 * manager who never touched his list, get the best legal one; a list the
 * manager edited is submitted as it is. It then binds until the season ends
 * and reopens during the start-of-year window; in between only an empty
 * place can go to a player who joined after the deadline.
 *
 * Home-grown and club-trained status come from the seasons a player spent at
 * his clubs between 15 and 21. They are counted at every season end;
 * players without a record get a plausible one drawn from the world seed.
 * Game-thread owned; the const queries may run concurrently.
 */
class SquadRegistration
{
 public:
  using ContinentalProvider = std::function<bool(TeamID)>;

  explicit SquadRegistration(std::shared_ptr<GameData> game_data);

  /** Tells whether a club plays a continental competition this season. */
  void setContinentalProvider(ContinentalProvider provider)
  {
    in_continental = std::move(provider);
  }

  // ---- Lifecycle ----

  /** Completes a loaded or new career: training records, and the lists of
   * clubs that have none although the season is under way. */
  void start(const GameDateValue& date, TeamID managed_team_id, Inbox& inbox);
  /** Deadlines, reminders and the lists of computer-run clubs. Call once a
   * day before the day's matches. */
  void onDay(const GameDateValue& date, TeamID managed_team_id, Inbox& inbox);
  /** Counts the finished season towards the training of young players. Call
   * before the players' birthdays. */
  void onSeasonEnd();

  // ---- Rules and status ----

  /** Rules a club plays under; without limits when there are none. */
  [[nodiscard]] const RegistrationRules& rulesFor(
      TeamID team, RegistrationScope scope) const;
  /** Stored training record, or the one the player would be given. */
  [[nodiscard]] PlayerOrigin originOf(const Player& player) const
  {
    PlayerOrigin drawn;
    return originOf(player, drawn);
  }
  /** The same without a copy; @p drawn holds a record that is not stored. */
  [[nodiscard]] const PlayerOrigin& originOf(const Player& player,
                                             PlayerOrigin& drawn) const;
  /** How the rules of @p scope see @p player at @p team. */
  [[nodiscard]] RegistrationCandidate assess(const Player& player, TeamID team,
                                             RegistrationScope scope) const;
  /** Whether registration lets a player take part in a match of @p type for
   * his club. */
  [[nodiscard]] bool mayPlay(const Player& player, MatchType type) const;
  /** Whether a computer-run club could give a new signing a place under its
   * league's rules, whoever else it leaves out. */
  [[nodiscard]] bool hasRoomFor(TeamID team, const Player& player) const;

  // ---- Lists ----

  [[nodiscard]] RegistrationOverview overview(TeamID team,
                                              RegistrationScope scope,
                                              const GameDateValue& date) const;
  /** The stored list; nullptr when the club has none. */
  [[nodiscard]] const RegistrationList* list(TeamID team,
                                             RegistrationScope scope) const;
  /** Adds or removes a player on behalf of the manager. */
  RegistrationProblem setRegistered(TeamID team, RegistrationScope scope,
                                    PlayerID player, bool registered,
                                    const GameDateValue& date);
  /** Fills the list with the best legal selection (outside a window: only
   * its empty places). Returns why nothing could be done. */
  RegistrationProblem autoPick(TeamID team, RegistrationScope scope,
                               const GameDateValue& date);

  // ---- Persistence ----

  void load(const DatabaseConnection& db);
  /** Writes what changed since the last onSaved(). */
  void save(const DatabaseConnection& db) const;
  void onSaved();

 private:
  using ListKey = std::pair<TeamID, RegistrationScope>;
  struct Dates
  {
    GameDateValue summer;       /*!< Last day of the open phase. */
    GameDateValue winter_opens; /*!< First day of the mid-season window. */
    GameDateValue winter;       /*!< Last day of the mid-season window. */
  };

  [[nodiscard]] Dates datesFor(TeamID team, RegistrationScope scope) const;
  [[nodiscard]] static bool winterOpen(const RegistrationList& list,
                                       const Dates& dates,
                                       const GameDateValue& date);
  [[nodiscard]] std::vector<PlayerID> squadOf(TeamID team) const;
  [[nodiscard]] std::vector<RegistrationCandidate> candidates(
      TeamID team, RegistrationScope scope, const RegistrationList& list) const;
  [[nodiscard]] PlayerOrigin drawOrigin(const Player& player) const;

  /** Creates the lists the clubs need this season. */
  void createLists();
  void completeOrigins();
  /** Players beyond a foreign limit count as locals from the start, so no
   * club begins the career in breach. */
  void settleForeignPlayers();
  /** Drops players who left the club; true when the list changed. */
  bool prune(TeamID team, RegistrationList& list) const;
  /** Submits lists whose deadline has passed. */
  void closeWindows(const GameDateValue& date, TeamID managed_team_id,
                    Inbox* inbox);
  /** Submits one list and moves it to the phase @p next. */
  void submit(const ListKey& key, RegistrationList& list,
              RegistrationPhase next, bool managed);
  /** Replaces the registered names by @p names. */
  static void apply(RegistrationList& list, const std::vector<PlayerID>& names,
                    bool base);
  /** Gives empty places to players who joined after a deadline; @p winter
   * while the mid-season window is open. True when somebody got one. */
  bool fillEmptyPlaces(const ListKey& key, RegistrationList& list,
                       bool winter) const;
  void remind(const GameDateValue& date, TeamID managed_team_id,
              Inbox& inbox) const;
  void announceNewcomers(const ListKey& key, RegistrationList& list,
                         const GameDateValue& date, Inbox& inbox);
  void postSubmitted(const ListKey& key, const RegistrationList& list,
                     const GameDateValue& date, Inbox& inbox) const;

  std::shared_ptr<GameData> gamedata;
  ContinentalProvider in_continental;
  std::uint16_t season_year = 0;
  bool initialised = false;
  std::map<PlayerID, PlayerOrigin> origins;
  std::map<ListKey, RegistrationList> lists;

  bool rewrite_all = true;
  std::set<PlayerID> changed_origins;
  std::set<ListKey> changed_lists;
};
