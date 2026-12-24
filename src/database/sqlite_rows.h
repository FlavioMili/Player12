// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <sqlite3.h>

#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <string>
#include <vector>

#include "database/database_connection.h"
#include "database/saved_rows.h"

/**
 * Small helpers for the state tables written on every save, inside the
 * caller's transaction: rewritten (clearTable + insertAll) or, for tables with
 * a primary key, brought up to date (syncTable).
 */
namespace SqliteRows
{
template <typename T>
T column(sqlite3_stmt* stmt, int index)
{
  return static_cast<T>(sqlite3_column_int64(stmt, index));
}

inline float columnFloat(sqlite3_stmt* stmt, int index)
{
  return static_cast<float>(sqlite3_column_double(stmt, index));
}

inline std::string columnText(sqlite3_stmt* stmt, int index)
{
  const unsigned char* text = sqlite3_column_text(stmt, index);
  return text ? std::string(reinterpret_cast<const char*>(text))
              : std::string();
}

inline void bindText(sqlite3_stmt* stmt, int index, const std::string& text)
{
  sqlite3_bind_text(stmt, index, text.c_str(), -1, SQLITE_TRANSIENT);
}

/** Runs @p read for every row of @p sql. */
template <typename Read>
void forEach(const DatabaseConnection& db, const char* sql, Read read)
{
  sqlite3_stmt* stmt = db.prepareStatement(sql);
  while (sqlite3_step(stmt) == SQLITE_ROW) read(stmt);
  sqlite3_finalize(stmt);
}

/** Inserts every item of @p items with one prepared statement. */
template <typename Range, typename Bind>
void insertAll(const DatabaseConnection& db, const char* sql,
               const Range& items, Bind bind)
{
  sqlite3_stmt* stmt = db.prepareStatement(sql);
  for (const auto& item : items)
  {
    bind(stmt, item);
    db.executeStep(stmt);
    sqlite3_reset(stmt);
    sqlite3_clear_bindings(stmt);
  }
  sqlite3_finalize(stmt);
}

/** Empties a table owned by the caller. */
inline void clearTable(const DatabaseConnection& db, const char* table)
{
  sqlite3_exec(db.getRaw(), (std::string("DELETE FROM ") + table + ";").c_str(),
               nullptr, nullptr, nullptr);
}

/** Number of rows of a table. */
inline std::int64_t countRows(const DatabaseConnection& db, const char* table)
{
  sqlite3_stmt* stmt =
      db.prepareStatement(std::string("SELECT COUNT(*) FROM ") + table + ";");
  const std::int64_t rows =
      sqlite3_step(stmt) == SQLITE_ROW ? sqlite3_column_int64(stmt, 0) : -1;
  sqlite3_finalize(stmt);
  return rows;
}

/**
 * Makes a table hold exactly @p items, writing only the rows that differ.
 *
 * @p keys are the columns of the primary key ("rowid" for a table without one,
 * given numbers of the caller's own) and @p values the others; @p bind
 * binds the keys first, then the values, both in the order given. Every item
 * needs a key of its own. @p print gives an item's key as a number and the
 * fingerprint of its values: items stored like that already are not looked up.
 */
template <typename Range, typename Bind, typename Print>
void syncTable(const DatabaseConnection& db, const std::string& table,
               std::initializer_list<const char*> keys,
               std::initializer_list<const char*> values, const Range& items,
               Bind bind, Print print)
{
  std::string key_list;
  std::string value_list;
  std::string places;
  std::string assignments;
  std::string differences;
  for (const std::string key : keys)
  {
    key_list += (key_list.empty() ? "" : ", ") + key;
    places += places.empty() ? "?" : ", ?";
  }
  for (const std::string value : values)
  {
    value_list += ", " + value;
    places += ", ?";
    assignments +=
        (assignments.empty() ? "" : ", ") + value + " = excluded." + value;
    differences += (differences.empty() ? "" : " OR ") + table + "." + value +
                   " IS NOT excluded." + value;
  }
  const std::string insert = "INSERT INTO " + table + " (" + key_list +
                             value_list + ") VALUES (" + places + ")";
  const std::string upsert = insert + " ON CONFLICT(" + key_list +
                             ") DO UPDATE SET " + assignments + " WHERE " +
                             differences + ";";
  SavedRows& saved = db.savedRows(table);
  const bool known = saved.begin();
  std::vector<const std::ranges::range_value_t<Range>*> changed;
  for (const auto& item : items)
  {
    const auto [key, fingerprint] = print(item);
    if (!saved.same(key, fingerprint)) changed.push_back(&item);
  }
  insertAll(db, upsert.c_str(), changed,
            [&bind](sqlite3_stmt* row, const auto* item) { bind(row, *item); });
  // Every item is stored now: more rows than items are leftovers.
  const bool leftovers = known
                             ? saved.anyMissing()
                             : countRows(db, table.c_str()) !=
                                   static_cast<std::int64_t>(std::size(items));
  if (leftovers)
  {
    clearTable(db, table.c_str());
    insertAll(db, (insert + ";").c_str(), items, bind);
  }
  saved.finish([](std::uint64_t) { /* Cleared above. */ });
}
}  // namespace SqliteRows
