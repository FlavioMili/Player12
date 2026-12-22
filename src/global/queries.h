// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

/**
 * @enum Query
 * @brief Identifiers for predefined database queries.
 */
enum class Query
{
  INSERT_LEAGUE,
  INSERT_LEAGUE_WITH_ID,
  SELECT_LEAGUES,
  INSERT_TEAM,
  INSERT_TEAM_WITH_ID,
  SELECT_TEAMS_BY_LEAGUE,
  UPDATE_TEAM,
  SELECT_ALL_TEAM_IDS,
  INSERT_PLAYER,
  INSERT_PLAYER_WITH_ID,
  SELECT_PLAYERS_BY_TEAM,
  SELECT_ALL_PLAYERS,
  UPDATE_PLAYER,
  DELETE_PLAYER,
  TRANSFER_PLAYER,
  INSERT_FIXTURE,
  UPDATE_FIXTURE_RESULT,
  DELETE_ALL_FIXTURES,
  UPSERT_GAME_STATE,
  SELECT_GAME_STATE,
  UPSERT_LEAGUE_POINTS,
  SELECT_LEAGUE_POINTS,
  RESET_ALL_LEAGUE_POINTS,
  UPSERT_TRANSFER_LISTING,
  DELETE_TRANSFER_LISTING,
  LOAD_ALL_TRANSFER_LISTINGS,
  COUNT /*!< Total number of queries, useful for array sizing */
};

/**
 * @struct QueryMapEntry
 * @brief Represents an entry linking a string identifier to a Query enum.
 */
struct QueryMapEntry
{
  std::string_view id; /*!< String identifier for the query */
  Query query;         /*!< Corresponding Query enum value */
};

/** Lets query ids be looked up without building a std::string. */
struct QueryIdHash
{
  using is_transparent = void;
  std::size_t operator()(std::string_view id) const
  {
    return std::hash<std::string_view>{}(id);
  }
};

/**
 * @brief A map resolving string identifiers to Query enum values.
 */
const std::unordered_map<std::string, Query, QueryIdHash, std::equal_to<>>
    string_to_query_map = {
        // Leagues
        {"INSERT_LEAGUE", Query::INSERT_LEAGUE},
        {"INSERT_LEAGUE_WITH_ID", Query::INSERT_LEAGUE_WITH_ID},
        {"SELECT_LEAGUES", Query::SELECT_LEAGUES},

        // Teams
        {"INSERT_TEAM", Query::INSERT_TEAM},
        {"INSERT_TEAM_WITH_ID", Query::INSERT_TEAM_WITH_ID},
        {"SELECT_TEAMS_BY_LEAGUE", Query::SELECT_TEAMS_BY_LEAGUE},
        {"UPDATE_TEAM", Query::UPDATE_TEAM},
        {"SELECT_ALL_TEAM_IDS", Query::SELECT_ALL_TEAM_IDS},

        // Players
        {"INSERT_PLAYER", Query::INSERT_PLAYER},
        {"INSERT_PLAYER_WITH_ID", Query::INSERT_PLAYER_WITH_ID},
        {"SELECT_PLAYERS_BY_TEAM", Query::SELECT_PLAYERS_BY_TEAM},
        {"SELECT_ALL_PLAYERS", Query::SELECT_ALL_PLAYERS},
        {"UPDATE_PLAYER", Query::UPDATE_PLAYER},
        {"DELETE_PLAYER", Query::DELETE_PLAYER},
        {"TRANSFER_PLAYER", Query::TRANSFER_PLAYER},

        // Calendar
        {"INSERT_FIXTURE", Query::INSERT_FIXTURE},
        {"UPDATE_FIXTURE_RESULT", Query::UPDATE_FIXTURE_RESULT},
        {"DELETE_ALL_FIXTURES", Query::DELETE_ALL_FIXTURES},

        // Game State
        {"UPSERT_GAME_STATE", Query::UPSERT_GAME_STATE},
        {"SELECT_GAME_STATE", Query::SELECT_GAME_STATE},

        // League Points
        {"UPSERT_LEAGUE_POINTS", Query::UPSERT_LEAGUE_POINTS},
        {"SELECT_LEAGUE_POINTS", Query::SELECT_LEAGUE_POINTS},
        {"RESET_ALL_LEAGUE_POINTS", Query::RESET_ALL_LEAGUE_POINTS},

        // Transfer List
        {"UPSERT_TRANSFER_LISTING", Query::UPSERT_TRANSFER_LISTING},
        {"DELETE_TRANSFER_LISTING", Query::DELETE_TRANSFER_LISTING},
        {"LOAD_ALL_TRANSFER_LISTINGS", Query::LOAD_ALL_TRANSFER_LISTINGS},
};
