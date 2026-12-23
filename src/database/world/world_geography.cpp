// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "database/world/world_geography.h"

#include <algorithm>
#include <array>
#include <memory>

#include "database/world/world_json.h"
#include "database/world/world_runtime.h"
#include "database/world/world_schema.h"
#include "global/nationality.h"

using json = nlohmann::json;

namespace World
{
namespace
{
constexpr std::array<std::string_view, 4> BUILT_IN_REGIONS = {
    "Europe", "EasternEurope", "NorthAmerica", "SouthAmerica"};

std::string squashed(std::string_view name)
{
  std::string text = normalise(name);
  std::erase(text, ' ');
  return text;
}

std::optional<WorldRegion> builtInRegion(std::string_view name)
{
  const std::string wanted = squashed(name);
  for (std::size_t i = 0; i < BUILT_IN_REGIONS.size(); ++i)
  {
    if (squashed(BUILT_IN_REGIONS[i]) == wanted)
    {
      return static_cast<WorldRegion>(i);
    }
  }
  return std::nullopt;
}

std::string text(const json& entity, const char* key)
{
  const auto found = entity.find(key);
  return found != entity.end() && found->is_string() ? found->get<std::string>()
                                                     : std::string();
}

/** The section of @p world, or the built-in world's when it has none. */
const json& sectionOrBuiltIn(const Document& world, Kind kind)
{
  return world.count(kind) != 0 ? world.section(kind)
                                : defaultWorld()->section(kind);
}

/** Copies of the entities of a section, in id order. */
std::vector<json> sortedById(const Document& world, Kind kind)
{
  std::vector<json> items;
  for (const json& item : sectionOrBuiltIn(world, kind))
  {
    items.push_back(item);
  }
  std::ranges::stable_sort(items, [](const json& a, const json& b)
                           { return entityId(a) < entityId(b); });
  return items;
}

ConfederationData readConfederation(const json& item)
{
  ConfederationData data;
  data.id = static_cast<ConfederationID>(entityId(item));
  data.name = text(item, "name");
  data.label = item.contains("name_key") ? text(item, "name_key") : data.name;
  data.national_finals = Json::boolean(item, "national_finals", true);
  if (const auto cups = item.find("cups");
      cups != item.end() && cups->is_array())
  {
    data.cups = *cups;
  }
  if (const auto routes = item.find("routes");
      routes != item.end() && routes->is_array())
  {
    for (const json& route : *routes)
    {
      Route& added = data.routes.emplace_back();
      added.to = text(route, "to");
      added.km = static_cast<std::uint16_t>(
          std::clamp<std::int64_t>(Json::integer(route, "km"), 0, UINT16_MAX));
      added.hours = static_cast<std::uint8_t>(std::clamp<std::int64_t>(
          Json::integer(route, "hours"), 0, UINT8_MAX));
    }
  }
  return data;
}

/** A region, placed in one of the confederations already in @p geography. */
Region readRegion(const json& item, const Geography& geography)
{
  Region region;
  region.id = static_cast<RegionID>(entityId(item));
  region.name = text(item, "name");
  const auto parent = item.find("confederation_id");
  const auto parent_id = parent != item.end() && parent->is_number_integer()
                             ? static_cast<ConfederationID>(parent->get<int>())
                             : ConfederationID{0};
  if (geography.confederation(parent_id) != nullptr)
  {
    region.confederation = parent_id;
  }
  else
  {
    region.confederation = geography.confederations.empty()
                               ? ConfederationID{0}
                               : geography.confederations.front().id;
  }
  const WorldRegion own =
      builtInRegion(region.name).value_or(WorldRegion::Europe);
  region.flavour = builtInRegion(text(item, "base")).value_or(own);
  return region;
}

/** Nationalities a confederation lists explicitly. */
void addListedNations(Geography& geography, const json& confederation)
{
  const auto list = confederation.find("nationalities");
  if (list == confederation.end() || !list->is_array())
  {
    return;
  }
  for (const json& name : *list)
  {
    if (const auto nation = name.is_string()
                                ? nationalityFromName(name.get<std::string>())
                                : std::nullopt)
    {
      geography.nations.try_emplace(
          *nation, static_cast<ConfederationID>(entityId(confederation)));
    }
  }
}
}  // namespace

const Region* Geography::region(RegionID id) const
{
  const auto found = std::ranges::find(regions, id, &Region::id);
  return found == regions.end() ? nullptr : std::to_address(found);
}

const ConfederationData* Geography::confederation(ConfederationID id) const
{
  const auto found =
      std::ranges::find(confederations, id, &ConfederationData::id);
  return found == confederations.end() ? nullptr : std::to_address(found);
}

ConfederationID Geography::confederationOf(Language nationality) const
{
  if (const auto found = nations.find(nationality); found != nations.end())
  {
    return found->second;
  }
  return confederations.empty() ? 0 : confederations.front().id;
}

RegionID regionIdOf(const Geography& geography, const json& country)
{
  if (const auto id = country.find("region_id");
      id != country.end() && id->is_number_integer() &&
      geography.region(static_cast<RegionID>(id->get<int>())) != nullptr)
  {
    return static_cast<RegionID>(id->get<int>());
  }
  const std::string legacy = squashed(text(country, "region"));
  for (const Region& region : geography.regions)
  {
    if (!legacy.empty() && squashed(region.name) == legacy)
    {
      return region.id;
    }
  }
  return geography.regions.empty() ? 0 : geography.regions.front().id;
}

Geography geographyOf(const Document& world, bool with_nations)
{
  Geography result;
  const std::vector<json> confederations =
      sortedById(world, Kind::Confederation);
  for (const json& item : confederations)
  {
    result.confederations.push_back(readConfederation(item));
  }
  for (const json& item : sortedById(world, Kind::Region))
  {
    result.regions.push_back(readRegion(item, result));
  }
  if (!with_nations)
  {
    return result;
  }
  for (const json& item : confederations)
  {
    addListedNations(result, item);
  }
  for (const json& country : world.section(Kind::Country))
  {
    const auto nation = nationalityFromName(demonym(country));
    const Region* region = result.region(regionIdOf(result, country));
    if (nation && region != nullptr)
    {
      result.nations.try_emplace(*nation, region->confederation);
    }
  }
  return result;
}

const Geography& geography()
{
  static PerWorld<Geography> cache;
  return cache.get([] { return geographyOf(*current(), true); });
}
}  // namespace World
