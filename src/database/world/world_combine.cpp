// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "database/world/world_combine.h"

#include <algorithm>
#include <array>
#include <format>
#include <functional>
#include <iterator>
#include <optional>
#include <set>
#include <unordered_set>
#include <utility>

#include "database/world/world_schema.h"

using json = nlohmann::json;

namespace World
{
namespace
{
constexpr std::size_t slot(Kind kind)
{
  return static_cast<std::size_t>(std::to_underlying(kind));
}

std::optional<std::int64_t> intField(const json& entity, std::string_view key)
{
  if (!entity.is_object())
  {
    return std::nullopt;
  }
  const auto found = entity.find(std::string(key));
  if (found == entity.end() || !found->is_number_integer())
  {
    return std::nullopt;
  }
  return found->get<std::int64_t>();
}

std::string textField(const json& entity, std::string_view key)
{
  if (!entity.is_object())
  {
    return {};
  }
  const auto found = entity.find(std::string(key));
  return found != entity.end() && found->is_string() ? found->get<std::string>()
                                                     : std::string();
}

std::string countryKey(const Document& document, std::optional<std::int64_t> id)
{
  if (!id.has_value())
  {
    return {};
  }
  const json* country = document.find(Kind::Country, *id);
  return country != nullptr ? normalise(textField(*country, "name"))
                            : std::string();
}

/** Country id an entity belongs to (0 when it has none or is a country). */
std::int64_t countryOf(Kind kind, const json& entity, const Document& document)
{
  using enum Kind;
  switch (kind)
  {
    case City:
    case League:
      return intField(entity, "country_id").value_or(0);
    case Club:
    {
      const auto league = intField(entity, "league_id");
      const json* found =
          league.has_value() ? document.find(League, *league) : nullptr;
      return found != nullptr ? intField(*found, "country_id").value_or(0) : 0;
    }
    default:
      return 0;
  }
}

/** Name, nationality and birth year (or age without seasons): the weak
 * identity of a player. Different players can share it. */
std::string playerWeakKey(const json& entity, std::optional<int> season)
{
  const std::int64_t age = intField(entity, "age").value_or(0);
  const std::int64_t birth = season.has_value() ? *season - age : age;
  const std::string name =
      normalise(std::format("{} {}", textField(entity, "first_name"),
                            textField(entity, "last_name")));
  return std::format("{}|{}|{}", name, textField(entity, "nationality"), birth);
}

/** Country and name: the weak identity of a club. Names are only unique
 * within a league, so this can match clubs of different divisions. */
std::string clubWeakKey(const json& entity, const Document& document)
{
  const auto league = intField(entity, "league_id");
  const json* found =
      league.has_value() ? document.find(Kind::League, *league) : nullptr;
  const std::string country =
      found != nullptr ? countryKey(document, intField(*found, "country_id"))
                       : std::string();
  return country + "|" + normalise(textField(entity, "name"));
}

/** Country, league (by name) and name: the strong identity of a club. */
std::string clubStrongKey(const json& entity, const Document& document)
{
  const auto league = intField(entity, "league_id");
  const json* found =
      league.has_value() ? document.find(Kind::League, *league) : nullptr;
  const std::string country =
      found != nullptr ? countryKey(document, intField(*found, "country_id"))
                       : std::string();
  const std::string division =
      found != nullptr ? normalise(textField(*found, "name")) : std::string();
  return country + "|" + division + "|" + normalise(textField(entity, "name"));
}

/** Identity of the club a player is at; empty for free agents. */
std::string playerClubKey(const json& entity, const Document& document)
{
  const auto team = intField(entity, "team_id");
  const json* club = team.has_value() && *team != 0
                         ? document.find(Kind::Club, *team)
                         : nullptr;
  return club != nullptr ? clubStrongKey(*club, document) : std::string();
}

/** Strong identity: what automatic merging and conflicts are based on. */
std::string keyFor(Kind kind, const json& entity, const Document& document,
                   std::optional<int> season)
{
  using enum Kind;
  switch (kind)
  {
    case Language:
    case Confederation:
    case Region:
    case Country:
      return normalise(textField(entity, "name"));
    case City:
    case League:
      return countryKey(document, intField(entity, "country_id")) + "|" +
             normalise(textField(entity, "name"));
    case Club:
      return clubStrongKey(entity, document);
    case Travel:
    {
      const std::int64_t from = intField(entity, "from").value_or(-1);
      const std::int64_t to = intField(entity, "to").value_or(-1);
      return std::format("{}-{}", std::min(from, to), std::max(from, to));
    }
    case Player:
      return playerWeakKey(entity, season) + "|" +
             playerClubKey(entity, document);
    case COUNT:
      break;
  }
  return {};
}

/** Weaker identity, only ever flagged for the user: empty when the kind has
 * none. */
std::string weakKeyFor(Kind kind, const json& entity, const Document& document,
                       std::optional<int> season)
{
  switch (kind)
  {
    case Kind::Club:
      return clubWeakKey(entity, document);
    case Kind::Player:
      return playerWeakKey(entity, season);
    default:
      return {};
  }
}

/** Short machine-readable description of what a strong match rests on. */
std::string strongBasis(Kind kind, bool by_year)
{
  using enum Kind;
  switch (kind)
  {
    case City:
    case League:
      return "name+country";
    case Club:
      return "name+country+league";
    case Travel:
      return "route";
    case Player:
      return by_year ? "name+nationality+birth_year+club"
                     : "name+nationality+age+club";
    default:
      return "name";
  }
}

std::string weakBasis(Kind kind, bool by_year)
{
  if (kind == Kind::Club)
  {
    return "name+country";
  }
  return by_year ? "name+nationality+birth_year" : "name+nationality+age";
}

enum class Pass : std::uint8_t
{
  OtherKinds,
  SameKind,
};

/** Rewrites reference fields to combined ids; unknown targets are dropped
 * (a player's club becomes 0, a free agent). */
void rewriteReferences(Kind kind, json& entity, const CombineResult& result,
                       Pass pass)
{
  for (const FieldSpec& spec : fields(kind))
  {
    if (spec.type != FieldType::Reference || !spec.reference)
    {
      continue;
    }
    if ((*spec.reference == kind) != (pass == Pass::SameKind))
    {
      continue;
    }
    const json* value = get(entity, spec.path);
    if (value == nullptr || !value->is_number_integer())
    {
      continue;
    }
    const auto& map = result.id_map[slot(*spec.reference)];
    const auto found = map.find(value->get<std::int64_t>());
    if (found != map.end())
    {
      set(entity, spec.path, found->second);
    }
    else if (spec.path == "team_id")
    {
      set(entity, spec.path, 0);
    }
    else
    {
      set(entity, spec.path, json());
    }
  }
}

const std::set<std::string_view>& clubTokens()
{
  static const std::set<std::string_view> tokens = {
      "fc", "cf", "ac", "sc", "afc", "ssc", "as",  "us",
      "cd", "sv", "fk", "sk", "if",  "bk",  "cfc", "rc"};
  return tokens;
}

std::string stripClubTokens(std::string_view name)
{
  std::string out;
  std::size_t start = 0;
  while (start <= name.size())
  {
    std::size_t end = name.find(' ', start);
    if (end == std::string_view::npos)
    {
      end = name.size();
    }
    if (const std::string_view word = name.substr(start, end - start);
        !word.empty() && !clubTokens().contains(word))
    {
      if (!out.empty())
      {
        out += ' ';
      }
      out += word;
    }
    start = end + 1;
  }
  return out;
}

bool withinDistance(std::string_view first, std::string_view second,
                    std::size_t limit)
{
  if (first.size() > second.size())
  {
    std::swap(first, second);
  }
  if (second.size() - first.size() > limit)
  {
    return false;
  }
  std::vector<std::size_t> previous(first.size() + 1);
  std::vector<std::size_t> current(first.size() + 1);
  for (std::size_t i = 0; i <= first.size(); ++i)
  {
    previous[i] = i;
  }
  for (std::size_t row = 1; row <= second.size(); ++row)
  {
    current[0] = row;
    std::size_t best = current[0];
    for (std::size_t col = 1; col <= first.size(); ++col)
    {
      const std::size_t cost = first[col - 1] == second[row - 1] ? 0 : 1;
      current[col] = std::min(
          {previous[col] + 1, current[col - 1] + 1, previous[col - 1] + cost});
      best = std::min(best, current[col]);
    }
    if (best > limit)
    {
      return false;
    }
    std::swap(previous, current);
  }
  return previous[first.size()] <= limit;
}

bool lookAlikePrepared(std::string_view first, std::string_view first_stripped,
                       std::string_view second,
                       std::string_view second_stripped)
{
  if (first == second)
  {
    return false;
  }
  if (!first_stripped.empty() && first_stripped == second_stripped)
  {
    return true;
  }
  constexpr std::size_t MIN_LENGTH = 8;
  return first.size() >= MIN_LENGTH && second.size() >= MIN_LENGTH &&
         withinDistance(first, second, 2);
}

struct Record
{
  json entity;
  std::int64_t old_id = -1;
  std::int64_t target = -1;  ///< Combined id; for travel a row position.
  bool matched = false;
};

struct Candidate
{
  std::int64_t id;
  std::string name;
  std::string stripped;
};

void flagLookAlikes(Kind kind, const Document& document,
                    const std::vector<std::int64_t>& base_ids,
                    const std::vector<std::int64_t>& new_ids,
                    CombineResult& result)
{
  std::unordered_map<std::int64_t, std::vector<Candidate>> buckets;
  for (const std::int64_t id : base_ids)
  {
    const json* entity = document.find(kind, id);
    if (entity == nullptr)
    {
      continue;
    }
    std::string name = normalise(entityName(kind, *entity));
    std::string stripped = stripClubTokens(name);
    buckets[countryOf(kind, *entity, document)].emplace_back(
        id, std::move(name), std::move(stripped));
  }
  for (const std::int64_t id : new_ids)
  {
    const json* entity = document.find(kind, id);
    if (entity == nullptr)
    {
      continue;
    }
    const auto bucket = buckets.find(countryOf(kind, *entity, document));
    if (bucket == buckets.end())
    {
      continue;
    }
    const std::string name = normalise(entityName(kind, *entity));
    const std::string stripped = stripClubTokens(name);
    for (const Candidate& other : bucket->second)
    {
      if (lookAlikePrepared(name, stripped, other.name, other.stripped))
      {
        result.possible_duplicates.emplace_back(kind, other.id, id,
                                                "similar_name");
      }
    }
  }
}

/** Lets string keys be looked up without building a std::string. */
struct StringHash
{
  using is_transparent = void;
  std::size_t operator()(std::string_view text) const noexcept
  {
    return std::hash<std::string_view>{}(text);
  }
};

using KeyCount =
    std::unordered_map<std::string, std::size_t, StringHash, std::equal_to<>>;

/** What the combined document holds of one kind before anything is added. */
struct BaseIndex
{
  // Strong identity -> id (travel: row position) over what the combined
  // document has. Several entries under one key make the key ambiguous.
  std::unordered_multimap<std::string, std::int64_t> known;
  // Weak identity -> ids, flagged for the user but never merged by itself.
  std::unordered_multimap<std::string, std::int64_t> weak;
  std::unordered_set<std::int64_t> used;
  std::vector<std::int64_t> ids;
};

struct IncomingRecords
{
  std::vector<Record> records;
  std::vector<std::string> keys;  ///< Strong identity of each record.
  KeyCount key_count;
};

struct KindPass
{
  Kind kind;
  std::size_t base_count;
  std::int64_t shift;  ///< Highest id of the base document.
  std::optional<int> incoming_season;
  bool by_year;
};

void indexBase(Kind kind, const json& base_rows, const Document& combined,
               std::optional<int> base_season, BaseIndex& index)
{
  const bool travel = kind == Kind::Travel;
  for (std::size_t i = 0; i < base_rows.size(); ++i)
  {
    const json& entity = base_rows[i];
    const std::int64_t id = entityId(entity);
    if (!travel && id < 0)
    {
      continue;
    }
    index.known.emplace(keyFor(kind, entity, combined, base_season),
                        travel ? static_cast<std::int64_t>(i) : id);
    if (!travel)
    {
      if (std::string key = weakKeyFor(kind, entity, combined, base_season);
          !key.empty())
      {
        index.weak.emplace(std::move(key), id);
      }
      index.used.insert(id);
      index.ids.push_back(id);
    }
  }
}

/** Rewrites references and computes the strong identity of every incoming
 * entity, counting how many share one. */
IncomingRecords readIncoming(const KindPass& pass, const Document& incoming,
                             const CombineResult& result)
{
  const json& rows = incoming.section(pass.kind);
  IncomingRecords out;
  out.records.reserve(rows.size());
  out.keys.reserve(rows.size());
  for (const json& row : rows)
  {
    Record record;
    record.entity = row;
    record.old_id = entityId(row);
    rewriteReferences(pass.kind, record.entity, result, Pass::OtherKinds);
    if (pass.kind == Kind::Travel &&
        (!intField(record.entity, "from").has_value() ||
         !intField(record.entity, "to").has_value()))
    {
      continue;  // an end of the route was not part of the incoming world
    }
    out.keys.push_back(keyFor(pass.kind, record.entity, result.document,
                              pass.incoming_season));
    ++out.key_count[out.keys.back()];
    out.records.push_back(std::move(record));
  }
  return out;
}

/** Flags every base entity sharing the weak identity of a new record. */
void flagWeakMatches(const KindPass& pass, const Record& record,
                     const BaseIndex& index, const Document& combined,
                     std::vector<PossibleDuplicate>& flagged)
{
  const std::string weak_key =
      weakKeyFor(pass.kind, record.entity, combined, pass.incoming_season);
  if (weak_key.empty())
  {
    return;
  }
  const auto [weak_first, weak_last] = index.weak.equal_range(weak_key);
  for (auto it = weak_first; it != weak_last; ++it)
  {
    flagged.emplace_back(pass.kind, it->second, record.target,
                         weakBasis(pass.kind, pass.by_year));
  }
}

/** Flags a new entity against the base entities it may duplicate. */
void flagDuplicates(const KindPass& pass, const Record& record,
                    const std::string& key, const BaseIndex& index,
                    const Document& combined,
                    std::vector<PossibleDuplicate>& flagged)
{
  const auto [first, last] = index.known.equal_range(key);
  if (first == last)
  {
    flagWeakMatches(pass, record, index, combined, flagged);
    return;
  }
  for (auto it = first; it != last; ++it)
  {
    flagged.emplace_back(pass.kind, it->second, record.target, "ambiguous");
  }
}

/** Decides the combined id of every incoming entity. It is matched with an
 * existing one only when the identity is strong and unambiguous (exactly one
 * candidate on each side). Anything else is added as a new entity, and flagged
 * for the user when a weaker or ambiguous match exists. */
void assignTargets(const KindPass& pass, IncomingRecords& arrivals,
                   BaseIndex& index, CombineResult& result,
                   std::vector<PossibleDuplicate>& flagged)
{
  const Kind kind = pass.kind;
  const bool travel = kind == Kind::Travel;
  std::int64_t cursor = minId(kind);
  const auto allocate = [&](std::int64_t old_id) -> std::optional<std::int64_t>
  {
    if (const std::int64_t shifted = old_id + pass.shift;
        old_id >= 0 && shifted >= minId(kind) && shifted <= maxId(kind) &&
        !index.used.contains(shifted))
    {
      return shifted;
    }
    while (cursor <= maxId(kind) && index.used.contains(cursor))
    {
      ++cursor;
    }
    if (cursor > maxId(kind))
    {
      return std::nullopt;
    }
    return cursor;
  };

  std::size_t fresh = 0;  // new travel rows go after the base ones
  std::vector<Record> kept;
  kept.reserve(arrivals.records.size());
  for (std::size_t n = 0; n < arrivals.records.size(); ++n)
  {
    Record& record = arrivals.records[n];
    const std::string& key = arrivals.keys[n];
    const auto [first, last] = index.known.equal_range(key);
    if (const auto candidates =
            static_cast<std::size_t>(std::distance(first, last));
        candidates == 1 && arrivals.key_count.at(key) == 1)
    {
      record.matched = true;
      record.target = first->second;
    }
    else if (travel)
    {
      record.target = static_cast<std::int64_t>(pass.base_count + fresh);
      ++fresh;
    }
    else
    {
      // No free identifier left in the kind's range: the entity cannot be
      // represented in the combined world, so it is left out.
      const auto id = allocate(record.old_id);
      if (!id.has_value())
      {
        continue;
      }
      index.used.insert(*id);
      record.target = *id;
      flagDuplicates(pass, record, key, index, result.document, flagged);
    }
    if (!travel && record.old_id >= 0)
    {
      result.id_map[slot(kind)][record.old_id] = record.target;
    }
    kept.push_back(std::move(record));
  }
  arrivals.records = std::move(kept);
}

/** A route listed the other way round is turned to match the existing row. */
void alignRoute(const json& existing, json& route)
{
  if (intField(existing, "from") == intField(route, "to") &&
      intField(existing, "to") == intField(route, "from"))
  {
    const json from = route["from"];
    route["from"] = route["to"];
    route["to"] = from;
  }
}

/** Records a matched entity as merged when identical, else as a conflict. */
void recordMatch(const KindPass& pass, Record& record, const Document& base,
                 const Document& incoming, CombineResult& result)
{
  const Kind kind = pass.kind;
  const bool travel = kind == Kind::Travel;
  const json* existing = nullptr;
  if (travel)
  {
    existing = &std::as_const(result.document)
                    .section(kind)[static_cast<std::size_t>(record.target)];
    alignRoute(*existing, record.entity);
  }
  else
  {
    existing = result.document.find(kind, record.target);
  }
  if (existing == nullptr)
  {
    return;
  }
  const std::vector<std::string> differing =
      differingPaths(*existing, record.entity);
  if (differing.empty())
  {
    ++result.merged[slot(kind)];
    AutoMerge merge;
    merge.kind = kind;
    merge.base_id = record.target;
    merge.incoming_id = travel ? -1 : record.old_id;
    merge.entity = std::make_shared<const json>(record.entity);
    merge.basis = strongBasis(kind, pass.by_year);
    result.auto_merges.push_back(std::move(merge));
    return;
  }
  Conflict conflict;
  conflict.kind = kind;
  conflict.base_id = record.target;
  conflict.incoming = record.entity;
  conflict.base_source = base.manifest().name;
  conflict.incoming_source = incoming.manifest().name;
  conflict.fields = differing;
  conflict.basis = strongBasis(kind, pass.by_year);
  result.conflicts.push_back(std::move(conflict));
}

/** Resolves same-kind references (parent leagues), then merges or adds each
 * record. Returns the entities to append; @p new_ids gets their ids. */
std::vector<json> mergeOrAdd(const KindPass& pass, std::vector<Record>& records,
                             const Document& base, const Document& incoming,
                             CombineResult& result,
                             std::vector<std::int64_t>& new_ids)
{
  const Kind kind = pass.kind;
  const bool travel = kind == Kind::Travel;
  std::vector<json> additions;
  for (Record& record : records)
  {
    rewriteReferences(kind, record.entity, result, Pass::SameKind);
    if (!travel)
    {
      record.entity["id"] = record.target;
    }
    if (record.matched)
    {
      recordMatch(pass, record, base, incoming, result);
      continue;
    }
    ++result.added[slot(kind)];
    result.additions.emplace_back(kind, travel ? -1 : record.old_id,
                                  record.target);
    if (!travel)
    {
      new_ids.push_back(record.target);
    }
    additions.push_back(record.entity);
  }
  return additions;
}

void combineKind(Kind kind, const Document& base, const Document& incoming,
                 std::optional<int> base_season,
                 std::optional<int> incoming_season, CombineResult& result)
{
  Document& combined = result.document;
  const json& base_rows = combined.section(kind);
  const std::size_t base_count = base_rows.size();

  BaseIndex index;
  index.known.reserve(base_count + incoming.count(kind));
  indexBase(kind, base_rows, combined, base_season, index);

  const KindPass pass{kind, base_count, base.highestId(kind), incoming_season,
                      base_season.has_value()};

  IncomingRecords arrivals = readIncoming(pass, incoming, result);

  std::vector<PossibleDuplicate> flagged;
  assignTargets(pass, arrivals, index, result, flagged);

  std::vector<std::int64_t> new_ids;
  std::vector<json> additions =
      mergeOrAdd(pass, arrivals.records, base, incoming, result, new_ids);

  json& section = combined.section(kind);
  for (json& entity : additions)
  {
    section.push_back(std::move(entity));
  }
  combined.invalidate();
  result.possible_duplicates.insert(result.possible_duplicates.end(),
                                    flagged.begin(), flagged.end());

  if (kind != Kind::Player && kind != Kind::Travel)
  {
    flagLookAlikes(kind, combined, index.ids, new_ids, result);
  }
}

using MergedIds =
    std::array<std::unordered_map<std::int64_t, std::size_t>,
               static_cast<std::size_t>(std::to_underlying(Kind::COUNT))>;
using AddedIds =
    std::array<std::unordered_set<std::int64_t>,
               static_cast<std::size_t>(std::to_underlying(Kind::COUNT))>;

/** Links the added rows of @p kind whose @p spec field points at a merged
 * entity. */
void linkField(Kind kind, const FieldSpec& spec, const Document& incoming,
               const MergedIds& merged, const AddedIds& added,
               CombineResult& result)
{
  for (const json& row : incoming.section(kind))
  {
    const json* value = get(row, spec.path);
    const auto child = result.id_map[slot(kind)].find(entityId(row));
    if (value == nullptr || !value->is_number_integer() ||
        child == result.id_map[slot(kind)].end() ||
        !added[slot(kind)].contains(child->second))
    {
      continue;
    }
    const auto parent =
        merged[slot(*spec.reference)].find(value->get<std::int64_t>());
    if (parent != merged[slot(*spec.reference)].end())
    {
      result.auto_merges[parent->second].children.emplace_back(
          kind, child->second, std::string(spec.path));
    }
  }
}

/** Records which added entities point at an automatically merged one, so the
 * merge can be undone later. */
void linkChildren(const Document& incoming, CombineResult& result)
{
  MergedIds merged;
  for (std::size_t i = 0; i < result.auto_merges.size(); ++i)
  {
    const AutoMerge& merge = result.auto_merges[i];
    if (merge.kind != Kind::Travel)
    {
      merged[slot(merge.kind)].emplace(merge.incoming_id, i);
    }
  }
  AddedIds added;
  for (const Addition& addition : result.additions)
  {
    added[slot(addition.kind)].insert(addition.new_id);
  }
  for (const Kind kind : KINDS)
  {
    if (kind == Kind::Travel)
    {
      continue;
    }
    for (const FieldSpec& spec : fields(kind))
    {
      if (spec.type != FieldType::Reference || !spec.reference ||
          merged[slot(*spec.reference)].empty())
      {
        continue;
      }
      linkField(kind, spec, incoming, merged, added, result);
    }
  }
}

void unionInto(json& target, const json& extra)
{
  if (target.is_array() && extra.is_array())
  {
    std::set<std::string, std::less<>> seen;
    for (const json& item : target)
    {
      seen.insert(item.dump());
    }
    for (const json& item : extra)
    {
      if (seen.insert(item.dump()).second)
      {
        target.push_back(item);
      }
    }
  }
  else if (target.is_object() && extra.is_object())
  {
    for (const auto& [key, value] : extra.items())
    {
      if (target.contains(key))
      {
        unionInto(target[key], value);
      }
      else
      {
        target[key] = value;
      }
    }
  }
}

void combineNames(const Document& incoming, Document& combined)
{
  for (const bool first : {true, false})
  {
    const json& extra = incoming.names(first);
    if (extra.is_null())
    {
      continue;
    }
    json pool = combined.names(first);
    if (pool.is_null())
    {
      pool = extra;
    }
    else
    {
      unionInto(pool, extra);
    }
    combined.setNames(first, std::move(pool));
  }
}

bool isKnownKey(const std::string& key)
{
  if (key == "manifest" || key == "first_names" || key == "last_names")
  {
    return true;
  }
  return std::ranges::any_of(
      KINDS, [&key](Kind kind) { return key == sectionKey(kind); });
}

void replaceEntity(Document& document, const Conflict& conflict)
{
  if (conflict.kind == Kind::Travel)
  {
    json& rows = document.section(Kind::Travel);
    if (const auto position = static_cast<std::size_t>(conflict.base_id);
        conflict.base_id >= 0 && position < rows.size())
    {
      rows[position] = conflict.incoming;
    }
    return;
  }
  if (json* entity = document.find(conflict.kind, conflict.base_id))
  {
    *entity = conflict.incoming;
    (*entity)["id"] = conflict.base_id;
    document.invalidate();
  }
}

/** Points every @p path reference to drop_id in @p section at keep_id. */
void redirectReferences(json& section, std::string_view path,
                        std::int64_t keep_id, std::int64_t drop_id)
{
  for (json& entity : section)
  {
    const json* value = get(entity, path);
    if (value != nullptr && value->is_number_integer() &&
        value->get<std::int64_t>() == drop_id)
    {
      set(entity, path, keep_id);
    }
  }
}
}  // namespace

std::string identityKey(Kind kind, const json& entity, const Document& document)
{
  return keyFor(kind, entity, document, document.manifest().season);
}

bool lookAlike(std::string_view first, std::string_view second)
{
  return lookAlikePrepared(first, stripClubTokens(first), second,
                           stripClubTokens(second));
}

CombineResult combine(const Document& base, const Document& incoming)
{
  CombineResult result;
  result.document = base;
  const std::optional<int> base_season = base.manifest().season;
  const std::optional<int> incoming_season = incoming.manifest().season;
  // Birth years are only comparable when both worlds say what year they are.
  const bool use_season =
      base_season.has_value() && incoming_season.has_value();
  for (const Kind kind : KINDS)
  {
    combineKind(kind, base, incoming, use_season ? base_season : std::nullopt,
                use_season ? incoming_season : std::nullopt, result);
  }
  linkChildren(incoming, result);
  combineNames(incoming, result.document);
  for (const auto& [key, value] : incoming.root().items())
  {
    if (isKnownKey(key) || result.document.root().contains(key))
    {
      continue;
    }
    // Unknown keys travel with the world; only fill what the base lacks.
    Document& document = result.document;
    json root = document.root();
    root[key] = value;
    document = Document(std::move(root));
  }
  return result;
}

std::optional<std::int64_t> separate(Document& document, const AutoMerge& merge)
{
  if (!merge.entity)
  {
    return std::nullopt;
  }
  if (merge.kind == Kind::Travel)
  {
    json& rows = document.section(Kind::Travel);
    rows.push_back(*merge.entity);
    document.invalidate();
    return static_cast<std::int64_t>(rows.size()) - 1;
  }
  const auto id = document.freeId(merge.kind);
  if (!id.has_value())
  {
    return std::nullopt;
  }
  json entity = *merge.entity;
  entity["id"] = *id;
  document.add(merge.kind, std::move(entity));
  for (const ChildLink& link : merge.children)
  {
    if (json* child = document.find(link.kind, link.id))
    {
      set(*child, link.path, *id);
    }
  }
  document.invalidate();
  return *id;
}

void resolve(Document& document, const Conflict& conflict, Choice choice)
{
  switch (choice)
  {
    case Choice::KeepBase:
      return;
    case Choice::KeepIncoming:
      replaceEntity(document, conflict);
      return;
    case Choice::KeepBoth:
    {
      if (conflict.kind == Kind::Travel)
      {
        return;
      }
      const auto id = document.freeId(conflict.kind);
      if (!id.has_value())
      {
        return;
      }
      json entity = conflict.incoming;
      entity["id"] = *id;
      document.add(conflict.kind, std::move(entity));
      return;
    }
  }
}

void resolveFields(Document& document, const Conflict& conflict,
                   const std::vector<std::string>& incoming_paths)
{
  json* entity = nullptr;
  if (conflict.kind == Kind::Travel)
  {
    json& rows = document.section(Kind::Travel);
    const auto position = static_cast<std::size_t>(conflict.base_id);
    if (conflict.base_id >= 0 && position < rows.size())
    {
      entity = &rows[position];
    }
  }
  else
  {
    entity = document.find(conflict.kind, conflict.base_id);
  }
  if (entity == nullptr)
  {
    return;
  }
  for (const std::string& path : incoming_paths)
  {
    const json* value = get(conflict.incoming, path);
    set(*entity, path, value != nullptr ? *value : json());
  }
  document.invalidate();
}

void resolveAll(Document& document, std::vector<Conflict>& conflicts,
                std::string_view source)
{
  for (const Conflict& conflict : conflicts)
  {
    resolve(document, conflict,
            conflict.incoming_source == source ? Choice::KeepIncoming
                                               : Choice::KeepBase);
  }
  conflicts.clear();
}

void mergeInto(Document& document, Kind kind, std::int64_t keep_id,
               std::int64_t drop_id)
{
  if (kind == Kind::Travel || keep_id == drop_id)
  {
    return;
  }
  for (const Kind other : KINDS)
  {
    for (const FieldSpec& spec : fields(other))
    {
      if (spec.type != FieldType::Reference || spec.reference != kind)
      {
        continue;
      }
      redirectReferences(document.section(other), spec.path, keep_id, drop_id);
    }
  }
  document.remove(kind, drop_id);
  if (kind == Kind::City)
  {
    // A route between two merged cities would now start and end in the same
    // place.
    json& rows = document.section(Kind::Travel);
    json kept = json::array();
    for (const json& row : rows)
    {
      const auto from = intField(row, "from");
      if (!from.has_value() || from != intField(row, "to"))
      {
        kept.push_back(row);
      }
    }
    rows = std::move(kept);
  }
  document.invalidate();
}
}  // namespace World
