// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "controller/game_controller.h"
#include "database/database_connection.h"
#include "database/gamedata.h"
#include "database/world/world_document.h"
#include "database/world/world_io.h"
#include "database/world/world_runtime.h"
#include "database/world/world_validate.h"
#include "global/nationality.h"
#include "global/runtime_paths.h"
#include "model/inbox.h"
#include "model/squad_registration.h"
#include "support/test_worlds.h"

namespace
{
using enum RegistrationProblem;
constexpr RegistrationScope LEAGUE = RegistrationScope::League;
constexpr RegistrationScope CONTINENTAL = RegistrationScope::Continental;
constexpr LeagueID ITALY = 1;
constexpr LeagueID ENGLAND = 3;
constexpr LeagueID GERMANY = 4;
constexpr LeagueID FRANCE = 5;

const GameDateValue PRESEASON(2025, 7, 2);
const GameDateValue DEADLINE(2025, 9, 1);
const GameDateValue AUTUMN(2025, 9, 2);
const GameDateValue JANUARY(2026, 1, 10);
const GameDateValue SPRING(2026, 3, 30);

RegistrationCandidate candidate(PlayerID id, double strength,
                                bool homegrown = false,
                                bool club_trained = false, bool foreign = false)
{
  RegistrationCandidate player;
  player.id = id;
  player.role = PlayerRole::CM;
  player.age = 27;
  player.strength = strength;
  player.homegrown = homegrown || club_trained;
  player.club_trained = club_trained;
  player.foreign = foreign;
  player.needs_place = true;
  player.new_name = true;
  return player;
}

TeamID firstClubOf(const GameData& data, LeagueID league)
{
  return data.getLeague(league)->get().getTeamIDs().front();
}

/** A generated world with its registration lists on the first day. */
struct Desk
{
  explicit Desk(TeamID managed_team = 0)
      : registration(world.data), managed(managed_team)
  {
    registration.setContinentalProvider([this](TeamID team)
                                        { return team == continental_club; });
    registration.start(PRESEASON, managed, inbox);
  }
  void day(const GameDateValue& date)
  {
    registration.onDay(date, managed, inbox);
  }
  [[nodiscard]] std::size_t messages(const std::string& title) const
  {
    return static_cast<std::size_t>(std::ranges::count(
        inbox.getMessages(), title, &InboxMessage::title_key));
  }

  TestWorlds::World world = TestWorlds::defaultWorld();
  Inbox inbox;
  SquadRegistration registration;
  TeamID managed;
  TeamID continental_club = 0;
};

void expectLegal(const SquadRegistration& registration, TeamID team,
                 RegistrationScope scope, const GameDateValue& date)
{
  const RegistrationOverview view = registration.overview(team, scope, date);
  ASSERT_TRUE(view.available) << team;
  const RegistrationRules& rules = view.rules;
  if (rules.foreign_limit.has_value())
  {
    EXPECT_LE(view.used.foreign, *rules.foreign_limit) << team;
  }
  if (rules.squad_size == 0) return;
  EXPECT_LE(view.used.total, rules.squad_size) << team;
  EXPECT_LE(view.used.total - view.used.homegrown,
            rules.squad_size - rules.homegrown_min)
      << team;
  EXPECT_LE(view.used.total - view.used.club_trained,
            rules.squad_size - rules.club_trained_min)
      << team;
}

/** Players of a club who may take part in a league match. */
int selectableFor(const Desk& desk, TeamID team)
{
  int selectable = 0;
  for (const auto& player : desk.world.data->getPlayersForTeam(team))
    if (desk.registration.mayPlay(player.get(), MatchType::LEAGUE))
      ++selectable;
  return selectable;
}
}  // namespace

TEST(SquadRules, ExplainsEveryBreach)
{
  RegistrationRules rules;
  rules.squad_size = 4;
  rules.homegrown_min = 2;
  rules.club_trained_min = 1;
  rules.foreign_limit = 1;
  RegistrationCount count;
  count.add(candidate(1, 80, false, false, true));
  EXPECT_EQ(SquadRules::canAdd(rules, count,
                               candidate(2, 80, false, false, true), false),
            ForeignLimit);
  count.add(candidate(3, 80));
  EXPECT_EQ(SquadRules::canAdd(rules, count, candidate(4, 80), false),
            HomegrownQuota);
  EXPECT_EQ(SquadRules::canAdd(rules, count, candidate(4, 80, true), false),
            None);
  count.add(candidate(4, 80, true));
  EXPECT_EQ(SquadRules::canAdd(rules, count, candidate(5, 80, true), false),
            ClubTrainedQuota);
  EXPECT_EQ(
      SquadRules::canAdd(rules, count, candidate(6, 80, true, true), false),
      None);
  count.add(candidate(6, 80, true, true));
  EXPECT_EQ(
      SquadRules::canAdd(rules, count, candidate(7, 80, true, true), false),
      SquadFull);

  RegistrationRules winter;
  winter.squad_size = 25;
  winter.winter_changes = 1;
  RegistrationCount changed;
  changed.add(candidate(1, 80));
  EXPECT_EQ(SquadRules::canAdd(winter, changed, candidate(2, 80), true),
            WinterChanges);
  EXPECT_EQ(SquadRules::canAdd(winter, changed, candidate(2, 80), false), None);
}

TEST(SquadRules, AutomaticListIsLegalBalancedAndStable)
{
  RegistrationRules rules;
  rules.squad_size = 14;
  rules.homegrown_min = 4;
  std::vector<RegistrationCandidate> players;
  for (PlayerID id = 1; id <= 20; ++id)
    players.push_back(candidate(id, 90.0 - static_cast<double>(id), id > 16));
  players[14].role = PlayerRole::GK;  // id 15, one of the weakest
  const std::vector<PlayerID> list =
      SquadRules::pickList(rules, players, {}, false);
  EXPECT_EQ(list.size(), 14u);
  EXPECT_TRUE(std::ranges::contains(list, PlayerID{15})) << "a goalkeeper";
  for (PlayerID id = 17; id <= 20; ++id)
    EXPECT_TRUE(std::ranges::contains(list, id)) << "home-grown " << id;
  std::ranges::reverse(players);
  EXPECT_EQ(SquadRules::pickList(rules, players, {}, false), list);
  // Players kept by the manager stay whatever their strength.
  EXPECT_TRUE(std::ranges::contains(
      SquadRules::pickList(rules, players, {16}, false), PlayerID{16}));
}

TEST(SquadRules, OriginCountsSeasonsByClubAndCountry)
{
  PlayerOrigin origin;
  origin.addSeason(10, 1);
  origin.addSeason(10, 1);
  origin.addSeason(11, 1);
  EXPECT_EQ(origin.seasonsAt(10), 2);
  EXPECT_EQ(origin.seasonsIn(1), 3);
  EXPECT_EQ(origin.seasonsIn(0), 0);
  EXPECT_FALSE(origin.localIn(1));
  origin.grantLocal(1);
  EXPECT_TRUE(origin.localIn(1));
  EXPECT_EQ(origin.seasonsIn(1), 3);
}

TEST(SquadRegistrationWorld, ReadsAndValidatesTheRules)
{
  const auto json = nlohmann::json::parse(
      R"({"squad_size":25,"homegrown_min":8,"foreign_limit":0,
          "local_nationalities":["French","Nobody"],"exempt_age":"x"})");
  const RegistrationRules rules = RegistrationRules::fromJson(json);
  EXPECT_EQ(rules.squad_size, 25);
  EXPECT_EQ(rules.homegrown_min, 8);
  ASSERT_TRUE(rules.foreign_limit.has_value());
  EXPECT_EQ(*rules.foreign_limit, 0);
  EXPECT_EQ(rules.local_nationalities.size(), 1u);
  EXPECT_EQ(rules.exempt_age, 0);
  EXPECT_FALSE(RegistrationRules::fromJson(nlohmann::json(3)).limited());

  const auto errors = [](const nlohmann::json& registration)
  {
    World::Document document = World::templateDocument();
    document.section(World::Kind::League).at(0)["registration"] = registration;
    return std::ranges::count_if(
        World::validate(document), [](const World::Issue& issue)
        { return issue.field.starts_with("registration"); });
  };
  EXPECT_EQ(errors({{"squad_size", 25}, {"homegrown_min", 8}}), 0);
  EXPECT_EQ(errors(5), 1);
  EXPECT_GT(errors({{"squad_size", 500}}), 0);
  EXPECT_GT(errors({{"squad_size", 10}, {"homegrown_min", 11}}), 0);
  EXPECT_GT(errors({{"local_nationalities",
                     nlohmann::json::array({"Nobody at all"})}}),
            0);
}

TEST(SquadRegistrationWorld, CareersOfTheOldBuiltInWorldGetItsRules)
{
  const TestWorlds::World world = TestWorlds::defaultWorld();
  const TeamID english = firstClubOf(*world.data, ENGLAND);
  {
    // Saved before the rules existed: same world, no "registration".
    auto old = std::make_shared<World::Document>(*World::defaultWorld());
    for (const World::Kind kind :
         {World::Kind::League, World::Kind::Confederation})
      for (nlohmann::json& entity : old->section(kind))
        entity.erase("registration");
    World::install(old);
    const SquadRegistration registration(world.data);
    EXPECT_EQ(registration.rulesFor(english, LEAGUE).squad_size, 25);
    // Any other world without rules has no limits.
    auto custom = std::make_shared<World::Document>(*old);
    World::Manifest manifest = custom->manifest();
    manifest.name = "Another world";
    custom->setManifest(manifest);
    World::install(custom);
    EXPECT_FALSE(registration.rulesFor(english, LEAGUE).limited());
    EXPECT_FALSE(registration.rulesFor(english, CONTINENTAL).limited());
    SquadRegistration unlimited(world.data);
    Inbox inbox;
    unlimited.start(SPRING, english, inbox);
    EXPECT_EQ(unlimited.list(english, LEAGUE), nullptr);
    EXPECT_TRUE(inbox.getMessages().empty());
  }
  World::install(nullptr);
}

TEST(SquadRegistration, EveryClubSubmitsALegalListAtTheDeadline)
{
  Desk desk;
  const auto clubs = [&desk](LeagueID league)
  { return desk.world.data->getLeague(league)->get().getTeamIDs(); };
  const TeamID english = clubs(ENGLAND).front();
  ASSERT_NE(desk.registration.list(english, LEAGUE), nullptr);
  EXPECT_EQ(desk.registration.list(clubs(GERMANY).front(), LEAGUE), nullptr);

  desk.day(DEADLINE);
  EXPECT_EQ(desk.registration.list(english, LEAGUE)->phase,
            RegistrationPhase::Open);
  desk.day(AUTUMN);
  for (const LeagueID league : {ITALY, ENGLAND, FRANCE})
  {
    for (const TeamID team : clubs(league))
    {
      ASSERT_EQ(desk.registration.list(team, LEAGUE)->phase,
                RegistrationPhase::Season);
      expectLegal(desk.registration, team, LEAGUE, AUTUMN);
      EXPECT_GE(selectableFor(desk, team), 11) << team;
    }
  }
}

TEST(SquadRegistration, NoClubStartsBeyondItsForeignLimit)
{
  const Desk desk;
  for (const TeamID team :
       desk.world.data->getLeague(FRANCE)->get().getTeamIDs())
  {
    const RegistrationOverview view =
        desk.registration.overview(team, LEAGUE, PRESEASON);
    const auto foreigners =
        std::ranges::count_if(view.members, [](const RegistrationMember& m)
                              { return m.player.foreign; });
    EXPECT_LE(foreigners, *view.rules.foreign_limit) << team;
  }
}

TEST(SquadRegistration, ManagerDecidesWhoIsLeftOut)
{
  const TeamID club = firstClubOf(*TestWorlds::defaultWorld().data, ENGLAND);
  Desk desk(club);
  SquadRegistration& registration = desk.registration;
  ASSERT_EQ(registration.autoPick(club, LEAGUE, PRESEASON), None);
  RegistrationOverview view = registration.overview(club, LEAGUE, PRESEASON);
  const auto star = std::ranges::find_if(
      view.members, [](const RegistrationMember& m) { return m.registered; });
  ASSERT_NE(star, view.members.end());
  const PlayerID star_id = star->player.id;
  EXPECT_EQ(registration.setRegistered(club, LEAGUE, star_id, false, PRESEASON),
            None);
  EXPECT_EQ(registration.setRegistered(club, LEAGUE, 0, true, PRESEASON),
            NotInSquad);
  const Player& player = desk.world.data->getPlayer(star_id)->get();
  EXPECT_TRUE(registration.mayPlay(player, MatchType::LEAGUE))
      << "nobody is restricted before the deadline";

  desk.day(DEADLINE);
  desk.day(AUTUMN);
  EXPECT_EQ(desk.messages("REG_INBOX_SUBMITTED_TITLE"), 1u);
  EXPECT_FALSE(registration.mayPlay(player, MatchType::LEAGUE));
  EXPECT_TRUE(registration.mayPlay(player, MatchType::CUP));
  EXPECT_TRUE(registration.mayPlay(player, MatchType::FRIENDLY));
  EXPECT_EQ(registration.setRegistered(club, LEAGUE, star_id, true, AUTUMN),
            LeftOut);
  EXPECT_EQ(registration.setRegistered(club, LEAGUE, star_id, true, JANUARY),
            None);
  EXPECT_TRUE(registration.mayPlay(player, MatchType::LEAGUE));
  desk.day(SPRING);
  EXPECT_EQ(registration.list(club, LEAGUE)->phase, RegistrationPhase::Final);
  EXPECT_EQ(registration.setRegistered(club, LEAGUE, star_id, false, SPRING),
            ListClosed);
  desk.day(GameDateValue(2026, 7, 1));
  EXPECT_EQ(registration.list(club, LEAGUE)->phase, RegistrationPhase::Open);
  EXPECT_TRUE(registration.list(club, LEAGUE)->players.empty());
}

TEST(SquadRegistration, AShortListIsFilledSoNobodyLeftOutHasToPlay)
{
  const TeamID club = firstClubOf(*TestWorlds::defaultWorld().data, ENGLAND);
  Desk desk(club);
  SquadRegistration& registration = desk.registration;
  ASSERT_EQ(registration.autoPick(club, LEAGUE, PRESEASON), None);
  const auto clear = [&](const GameDateValue& date)
  {
    bool refused = false;
    const RegistrationOverview current =
        registration.overview(club, LEAGUE, date);
    for (const RegistrationMember& member : current.members)
      if (member.registered)
        refused |= registration.setRegistered(club, LEAGUE, member.player.id,
                                              false, date) == ListTooShort;
    return refused;
  };
  const auto expectASide = [&](const GameDateValue& date)
  {
    int keepers = 0;
    int others = 0;
    const RegistrationOverview current =
        registration.overview(club, LEAGUE, date);
    for (const RegistrationMember& member : current.members)
      if (member.may_play)
        ++(member.player.role == PlayerRole::GK ? keepers : others);
    EXPECT_GE(keepers, 1);
    EXPECT_GE(others, 10);
  };
  EXPECT_FALSE(clear(PRESEASON)) << "the list is still being drawn up";
  desk.day(AUTUMN);
  expectASide(AUTUMN);
  EXPECT_TRUE(clear(JANUARY)) << "a submitted list keeps enough for a side";
  expectASide(JANUARY);
}

TEST(SquadRegistration, RemindsTheManagerBeforeTheDeadline)
{
  const TeamID club = firstClubOf(*TestWorlds::defaultWorld().data, ENGLAND);
  Desk desk(club);
  desk.day(GameDateValue(2025, 8, 20));
  EXPECT_EQ(desk.messages("REG_INBOX_REMINDER_TITLE"), 0u);
  desk.day(GameDateValue(2025, 8, 25));
  desk.day(GameDateValue(2025, 8, 26));
  desk.day(GameDateValue(2025, 8, 31));
  EXPECT_EQ(desk.messages("REG_INBOX_REMINDER_TITLE"), 2u);
}

TEST(SquadRegistration, ContinentalListIsSeparate)
{
  const TeamID club = firstClubOf(*TestWorlds::defaultWorld().data, GERMANY);
  Desk desk(club);
  desk.continental_club = club;
  desk.day(GameDateValue(2025, 7, 7));  // a Monday: new lists are made
  ASSERT_NE(desk.registration.list(club, CONTINENTAL), nullptr);
  EXPECT_EQ(desk.registration.list(club, LEAGUE), nullptr);
  ASSERT_EQ(desk.registration.autoPick(club, CONTINENTAL, PRESEASON), None);
  expectLegal(desk.registration, club, CONTINENTAL, PRESEASON);
  const RegistrationOverview view =
      desk.registration.overview(club, CONTINENTAL, PRESEASON);
  const auto registered = std::ranges::find_if(
      view.members, [](const RegistrationMember& m) { return m.registered; });
  ASSERT_NE(registered, view.members.end());
  const PlayerID id = registered->player.id;
  desk.registration.setRegistered(club, CONTINENTAL, id, false, PRESEASON);
  desk.day(AUTUMN);
  const Player& player = desk.world.data->getPlayer(id)->get();
  EXPECT_FALSE(desk.registration.mayPlay(player, MatchType::CONTINENTAL));
  EXPECT_TRUE(desk.registration.mayPlay(player, MatchType::LEAGUE));
}

TEST(SquadRegistration, OldSaveInMidSeasonIsRegisteredAtOnce)
{
  const TestWorlds::World world = TestWorlds::defaultWorld();
  const TeamID club = firstClubOf(*world.data, ENGLAND);
  SquadRegistration registration(world.data);
  Inbox inbox;
  registration.start(GameDateValue(2025, 11, 5), club, inbox);
  ASSERT_NE(registration.list(club, LEAGUE), nullptr);
  EXPECT_EQ(registration.list(club, LEAGUE)->phase, RegistrationPhase::Season);
  expectLegal(registration, club, LEAGUE, GameDateValue(2025, 11, 5));
  EXPECT_EQ(inbox.getMessages().size(), 1u);
}

TEST(SquadRegistration, SurvivesSaveAndLoadAndIsDeterministic)
{
  const TeamID club = firstClubOf(*TestWorlds::defaultWorld().data, ENGLAND);
  Desk desk(club);
  desk.day(AUTUMN);
  Desk twin(club);
  twin.day(AUTUMN);
  const DatabaseConnection& db = *desk.world.connection;
  desk.registration.save(db);
  desk.registration.onSaved();
  SquadRegistration loaded(desk.world.data);
  loaded.load(db);
  const auto compare = [&](const SquadRegistration& other)
  {
    for (const auto& reference : desk.world.data->getTeamsVector())
    {
      const TeamID team = reference.get().getId();
      const RegistrationList* left = desk.registration.list(team, LEAGUE);
      const RegistrationList* right = other.list(team, LEAGUE);
      ASSERT_EQ(left == nullptr, right == nullptr) << team;
      if (left)
      {
        EXPECT_EQ(*left, *right) << team;
      }
    }
    for (const auto& player : desk.world.data->getPlayersVector())
      ASSERT_EQ(desk.registration.originOf(player.get()),
                other.originOf(player.get()));
  };
  compare(loaded);
  compare(twin.registration);

  // A later change is written on top of what is stored.
  ASSERT_EQ(desk.registration.autoPick(club, LEAGUE, JANUARY), None);
  desk.registration.save(db);
  loaded.load(db);
  compare(loaded);
}

TEST(SquadRegistration, SeasonsCountTowardsTraining)
{
  Desk desk;
  const Player* junior = nullptr;
  for (const auto& player : desk.world.data->getPlayersVector())
    if (player.get().getTeamId() != 0 && player.get().getAge() == 17)
      junior = &player.get();
  ASSERT_NE(junior, nullptr);
  const TeamID team = junior->getTeamId();
  const int before = desk.registration.originOf(*junior).seasonsAt(team);
  EXPECT_EQ(before, 2);
  desk.registration.onSeasonEnd();
  EXPECT_EQ(desk.registration.originOf(*junior).seasonsAt(team), before + 1);
  EXPECT_TRUE(desk.registration.assess(*junior, team, LEAGUE).club_trained);
}

TEST(SquadRegistration, ClubsAtTheirForeignLimitSignNoMoreForeigners)
{
  const Desk desk;
  const GameData& data = *desk.world.data;
  TeamID full = 0;
  for (const TeamID team : data.getLeague(FRANCE)->get().getTeamIDs())
  {
    const RegistrationOverview view =
        desk.registration.overview(team, LEAGUE, PRESEASON);
    if (std::ranges::count_if(view.members, [](const RegistrationMember& m)
                              { return m.player.foreign; }) ==
        *view.rules.foreign_limit)
      full = team;
  }
  if (full == 0) GTEST_SKIP() << "no club at its limit in this world";
  bool refused = false;
  for (const auto& reference : data.getPlayersVector())
  {
    const Player& player = reference.get();
    if (player.getTeamId() == full) continue;
    const bool foreign = desk.registration.assess(player, full, LEAGUE).foreign;
    EXPECT_EQ(desk.registration.hasRoomFor(full, player), !foreign);
    refused = refused || foreign;
  }
  EXPECT_TRUE(refused);
}

TEST(SquadRegistration, UnregisteredStarterIsReplacedButASideAlwaysPlays)
{
  const int slot = TestWorlds::uniqueSlot(98);
  {
    const auto controller = TestWorlds::newCareer(slot);
    Game& game = *controller->getGame();
    SquadRegistration& registration = game.getRegistration();
    const GameData& data = *controller->getGameData();
    const TeamID club = firstClubOf(data, ENGLAND);
    game.setManagedTeamId(club);
    ASSERT_EQ(registration.autoPick(club, LEAGUE, PRESEASON), None);
    // The strongest starter who needs a place is left out.
    PlayerID left_out = 0;
    const Lineup& lineup = data.getTeam(club)->get().getLineup();
    for (const Player* starter : lineup.starters())
      if (left_out == 0 && starter->getRole() != PlayerRole::GK &&
          registration.list(club, LEAGUE)
              ->has(starter->getId(), RegistrationList::REGISTERED) &&
          registration.setRegistered(club, LEAGUE, starter->getId(), false,
                                     PRESEASON) == None)
        left_out = starter->getId();
    ASSERT_NE(left_out, 0u);
    registration.onDay(AUTUMN, club, game.getWorld().getInbox());
    EXPECT_TRUE(std::ranges::contains(
        game.ineligibleSelections(club, MatchType::LEAGUE), left_out));
    EXPECT_FALSE(std::ranges::contains(
        game.ineligibleSelections(club, MatchType::CUP), left_out));
    game.fixMatchdaySquad(club, MatchType::LEAGUE);
    EXPECT_TRUE(game.canKickOff(club, MatchType::LEAGUE));
    EXPECT_FALSE(std::ranges::contains(lineup.starters(), left_out,
                                       [](const Player* player)
                                       { return player->getId(); }));
    EXPECT_EQ(lineup.starters().size(), 11u);

    // Nobody registered at all: the side still takes the field.
    const RegistrationOverview current =
        registration.overview(club, LEAGUE, JANUARY);
    for (const RegistrationMember& member : current.members)
      if (member.registered)
        registration.setRegistered(club, LEAGUE, member.player.id, false,
                                   JANUARY);
    game.fixMatchdaySquad(club, MatchType::LEAGUE);
    EXPECT_EQ(lineup.starters().size(), 11u);
    EXPECT_TRUE(game.canKickOff(club, MatchType::LEAGUE));
  }
  RuntimePaths::removeSave(slot);
}

TEST(SquadRegistration, ComputerClubsLeaveOutUnregisteredPlayers)
{
  const int slot = TestWorlds::uniqueSlot(99);
  {
    const auto controller = TestWorlds::newCareer(slot);
    Game& game = *controller->getGame();
    SquadRegistration& registration = game.getRegistration();
    const GameData& data = *controller->getGameData();
    TeamID club = 0;
    for (const TeamID team : data.getLeague(ENGLAND)->get().getTeamIDs())
      if (team != game.getManagedTeamId()) club = team;
    registration.onDay(AUTUMN, game.getManagedTeamId(),
                       game.getWorld().getInbox());
    // Take a registered starter off the list in January.
    PlayerID left_out = 0;
    for (const Player* starter :
         data.getTeam(club)->get().getLineup().starters())
      if (left_out == 0 &&
          registration.list(club, LEAGUE)
              ->has(starter->getId(), RegistrationList::REGISTERED) &&
          registration.setRegistered(club, LEAGUE, starter->getId(), false,
                                     JANUARY) == None)
        left_out = starter->getId();
    ASSERT_NE(left_out, 0u);
    const auto fielded = game.registeredLineup(club, MatchType::LEAGUE);
    ASSERT_TRUE(fielded.has_value());
    EXPECT_FALSE(std::ranges::contains(fielded->starters(), left_out,
                                       [](const Player* player)
                                       { return player->getId(); }));
    EXPECT_EQ(fielded->starters().size(), 11u);
    EXPECT_FALSE(game.registeredLineup(club, MatchType::CUP).has_value());
  }
  RuntimePaths::removeSave(slot);
}
