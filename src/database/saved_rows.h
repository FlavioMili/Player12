// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <bit>
#include <concepts>
#include <cstdint>
#include <string_view>
#include <unordered_map>

/** @brief 64-bit summary of the values of a row. */
class RowFingerprint
{
 public:
  template <std::integral T>
  RowFingerprint& add(T value)
  {
    mix(static_cast<std::uint64_t>(value));
    return *this;
  }
  RowFingerprint& add(float value)
  {
    mix(std::bit_cast<std::uint32_t>(value));
    return *this;
  }
  RowFingerprint& add(std::string_view text)
  {
    mix(text.size());
    for (const char c : text) mix(static_cast<unsigned char>(c));
    return *this;
  }
  std::uint64_t value() const { return state; }

 private:
  void mix(std::uint64_t value)
  {
    // The finaliser of splitmix64.
    state = (state ^ value) + 0x9E37'79B9'7F4A'7C15ULL;
    state = (state ^ (state >> 30U)) * 0xBF58'476D'1CE4'E5B9ULL;
    state = (state ^ (state >> 27U)) * 0x94D0'49BB'1331'11EBULL;
    state ^= state >> 31U;
  }

  std::uint64_t state = 0;
};

/**
 * @class SavedRows
 * @brief What a table held after the last save, as one fingerprint per row.
 *
 * Saves use it to write the rows that changed without reading the table back.
 * Only for tables with a single writer. A save goes begin(), same() for every
 * row, finish(); one that is broken off leaves the table unknown.
 */
class SavedRows
{
 public:
  /** @return False when the contents are unknown (first save, or the last one
   * failed): the caller has to compare with the stored rows itself. */
  bool begin()
  {
    const bool was_known = known;
    known = false;
    if (!was_known) rows.clear();
    ++save;
    return was_known;
  }

  /** Records a row; true when the table already holds it like this. */
  bool same(std::uint32_t key, std::uint64_t fingerprint)
  {
    const auto [entry, added] = rows.try_emplace(key, Row{fingerprint, save});
    if (added) return false;
    const bool unchanged = entry->second.fingerprint == fingerprint;
    entry->second = {fingerprint, save};
    return unchanged;
  }

  /** Calls @p remove with the key of every stored row not seen this time. */
  template <typename Remove>
  void finish(Remove remove)
  {
    for (auto row = rows.begin(); row != rows.end();)
    {
      if (row->second.save == save)
      {
        ++row;
        continue;
      }
      remove(row->first);
      row = rows.erase(row);
    }
    known = true;
  }

 private:
  struct Row
  {
    std::uint64_t fingerprint = 0;
    std::uint32_t save = 0; /*!< Last save that held the row. */
  };
  std::unordered_map<std::uint32_t, Row> rows;
  std::uint32_t save = 0;
  bool known = false;
};
