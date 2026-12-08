// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "model/player_face.h"

#include <algorithm>
#include <array>

#include "model/scout_expertise.h"
#include "model/world_rng.h"

namespace
{
using PlayerFace::HairTexture;
using PlayerFace::Look;

constexpr std::array<std::uint32_t, 8> SKIN = {0xF6D7C3, 0xEDC3A6, 0xDFAE8B,
                                               0xC99470, 0xAC7854, 0x8D5B3C,
                                               0x6E442D, 0x503021};
/** Black, dark brown, brown, light brown, blond, red. */
constexpr std::array<std::uint32_t, 6> HAIR = {0x17120F, 0x35241A, 0x5A3A22,
                                               0x8A6239, 0xC9A35C, 0x9C4A24};
constexpr std::uint32_t GREY = 0xB4B1AC;
/** Dark brown, brown, hazel, green, blue, grey. */
constexpr std::array<std::uint32_t, 6> EYES = {0x2E1C12, 0x52331F, 0x7A5A2E,
                                               0x4F6B3A, 0x3F6E9A, 0x6E7C85};

/** Relative weights of one look, index-matched to the palettes above. */
struct Palette
{
  std::array<int, SKIN.size()> skin;
  std::array<int, HAIR.size()> hair;
  std::array<int, EYES.size()> eyes;
  std::array<int, 3> texture; /*!< Straight, wavy, coiled. */
};

constexpr std::array<Palette, static_cast<std::size_t>(Look::COUNT)> PALETTES =
    {{
        // Northern Europe
        {{35, 40, 17, 2, 2, 2, 1, 1},
         {5, 20, 25, 22, 22, 6},
         {5, 15, 12, 15, 40, 13},
         {65, 32, 3}},
        // Southern Europe
        {{6, 25, 40, 22, 5, 1, 1, 0},
         {35, 40, 17, 5, 2, 1},
         {35, 30, 17, 9, 7, 2},
         {45, 50, 5}},
        // Mixed western Europe and North America
        {{18, 27, 18, 8, 7, 9, 8, 5},
         {25, 28, 22, 12, 10, 3},
         {25, 23, 13, 12, 22, 5},
         {50, 28, 22}},
        // Middle East and North Africa
        {{1, 8, 28, 34, 20, 7, 2, 0},
         {60, 30, 8, 1, 1, 0},
         {48, 32, 13, 4, 2, 1},
         {35, 50, 15}},
        // South Asia
        {{0, 2, 10, 28, 32, 20, 8, 0},
         {75, 22, 3, 0, 0, 0},
         {65, 28, 6, 1, 0, 0},
         {60, 38, 2}},
        // East Asia
        {{15, 38, 33, 11, 3, 0, 0, 0},
         {75, 21, 4, 0, 0, 0},
         {62, 34, 4, 0, 0, 0},
         {92, 8, 0}},
        // Sub-Saharan Africa
        {{0, 0, 0, 3, 14, 30, 31, 22},
         {88, 12, 0, 0, 0, 0},
         {70, 27, 3, 0, 0, 0},
         {0, 3, 97}},
        // Latin America and the Caribbean
        {{6, 16, 23, 22, 14, 9, 6, 4},
         {48, 33, 13, 4, 2, 0},
         {45, 33, 13, 5, 3, 1},
         {42, 36, 22}},
    }};

/** One stream per trait, so adding a trait never changes the others. */
enum class Trait : std::uint64_t
{
  Skin = 0,
  Hair,
  Eyes,
  Texture,
  Style,
  Beard,
  HeadWidth,
  Jaw,
  EyeSpacing,
  EyeSize,
  Nose,
  Mouth,
  Brows,
  Ears,
  GreyAge,
  RecedeAge,
};

/** Keeps face keys apart from the other generation streams. */
constexpr std::uint64_t FACE_SALT = 0xFACEULL << 40;

template <std::size_t N>
std::size_t pick(const std::array<int, N>& weights, float roll)
{
  int total = 0;
  for (const int weight : weights) total += weight;
  float left = roll * static_cast<float>(total);
  for (std::size_t i = 0; i < N; ++i)
  {
    left -= static_cast<float>(weights[i]);
    if (left < 0.0f) return i;
  }
  return N - 1;
}

std::uint32_t blend(std::uint32_t from, std::uint32_t to, float share)
{
  std::uint32_t result = 0;
  for (const int shift : {16, 8, 0})
  {
    const auto a = static_cast<float>((from >> shift) & 0xFFU);
    const auto b = static_cast<float>((to >> shift) & 0xFFU);
    result |= static_cast<std::uint32_t>(a + (b - a) * share) << shift;
  }
  return result;
}
}  // namespace

namespace PlayerFace
{
Look lookFor(Language nationality)
{
  using enum Language;
  switch (nationality)
  {
    case SE:
    case DK:
    case NO:
    case FI:
    case IS:
    case FO:
    case EE:
    case LV:
    case LT:
    case PL:
    case CZ:
    case SK:
    case RU:
    case UA:
    case BY:
    case IE:
    case SC:
    case WA:
    case NI:
      return Look::NorthernEurope;
    case IT:
    case ES:
    case PT:
    case GR:
    case HR:
    case SI:
    case RS:
    case BA:
    case AL:
    case KV:
    case ME:
    case CY:
    case MT:
    case RO:
    case BU:
    case MD:
    case HU:
    case GE:
    case AM:
    case AD:
      return Look::SouthernEurope;
    case TR:
    case AR:
    case IL:
    case LB:
    case SY:
    case JO:
    case PS:
    case IQ:
    case IR:
    case SA:
    case AE:
    case YE:
    case AZ:
    case EG:
    case MA:
    case DZ:
    case TN:
    case LY:
    case UZ:
    case TM:
    case TJ:
      return Look::MiddleEast;
    case BD:
    case AF:
      return Look::SouthAsia;
    case KZ:
    case KG:
      return Look::EastAsia;
    case BR:
    case CU:
    case DO:
    case PR:
      return Look::LatinAmerica;
    case US:
    case CA:
    case AU:
    case NZ:
      return Look::MixedEurope;
    case JM:
    case HT:
    case TT:
    case BB:
    case BM:
    case GD:
    case KN:
    case LC:
    case VC:
    case KY:
    case CW:
    case MQ:
    case GP:
    case GF:
    case SR:
      return Look::Africa;
    default:
      break;
  }
  switch (homeContinent(nationality))
  {
    case Continent::Africa:
      return Look::Africa;
    case Continent::Asia:
      return Look::EastAsia;
    case Continent::NorthAmerica:
    case Continent::SouthAmerica:
      return Look::LatinAmerica;
    default:
      return Look::MixedEurope;
  }
}

Spec generate(std::uint64_t world_seed, PlayerID player_id,
              Language nationality, int age)
{
  const auto roll = [world_seed, player_id](Trait trait)
  {
    return static_cast<float>(WorldRng::hashUniform(
        world_seed, RngDomain::Faces, FACE_SALT | player_id,
        static_cast<std::uint64_t>(trait)));
  };
  const Palette& palette =
      PALETTES[static_cast<std::size_t>(lookFor(nationality))];
  const auto years = static_cast<float>(age);

  Spec spec;
  spec.skin = SKIN[pick(palette.skin, roll(Trait::Skin))];
  spec.eyes = EYES[pick(palette.eyes, roll(Trait::Eyes))];
  spec.texture =
      static_cast<HairTexture>(pick(palette.texture, roll(Trait::Texture)));
  const auto scaled = [&roll](Trait trait, std::size_t count)
  {
    return std::min(
        static_cast<std::size_t>(roll(trait) * static_cast<float>(count)),
        count - 1);
  };
  spec.style = static_cast<HairStyle>(
      scaled(Trait::Style, static_cast<std::size_t>(HairStyle::COUNT)));
  // Teenagers are mostly clean shaven.
  if (age >= 20)
    spec.beard = static_cast<Beard>(
        scaled(Trait::Beard, static_cast<std::size_t>(Beard::COUNT)));

  spec.head_width = roll(Trait::HeadWidth);
  spec.jaw = roll(Trait::Jaw);
  spec.eye_spacing = roll(Trait::EyeSpacing);
  spec.eye_size = roll(Trait::EyeSize);
  spec.nose = roll(Trait::Nose);
  spec.mouth = roll(Trait::Mouth);
  spec.brows = roll(Trait::Brows);
  spec.ears = roll(Trait::Ears);

  const float grey_from = 30.0f + 18.0f * roll(Trait::GreyAge);
  const float recede_from = 24.0f + 30.0f * roll(Trait::RecedeAge);
  const float grey = std::clamp((years - grey_from) / 10.0f, 0.0f, 1.0f);
  spec.hair =
      blend(HAIR[pick(palette.hair, roll(Trait::Hair))], GREY, grey * 0.8f);
  spec.recession = std::clamp((years - recede_from) / 10.0f, 0.0f, 1.0f);
  spec.lines = std::clamp((years - 28.0f) / 14.0f, 0.0f, 1.0f);
  return spec;
}
}  // namespace PlayerFace
