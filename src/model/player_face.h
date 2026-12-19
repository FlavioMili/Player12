// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "global/languages.h"
#include "global/types.h"

/**
 * @namespace PlayerFace
 * @brief Generated faces: a pure function of the world seed, the player, his
 * people, his age and his skin tone (0 lightest .. 7 darkest). Nothing is
 * stored and no simulation stream is used. His people also picks his name pool,
 * so face and name go together; it sets only hair and eye colour and hair
 * texture, while shape varies over one range for everybody.
 */
namespace PlayerFace
{
/** Colouring a people draws from. */
enum class Look : std::uint8_t
{
  NorthernEurope = 0,
  SouthernEurope,
  MixedEurope,
  MiddleEast,
  SouthAsia,
  EastAsia,
  Africa,
  LatinAmerica,
  COUNT
};

enum class HairTexture : std::uint8_t
{
  Straight = 0,
  Wavy,
  Coiled
};

enum class HairStyle : std::uint8_t
{
  Shaved = 0,
  Short,
  Fringe,
  Swept,
  Long,
  COUNT
};

enum class Beard : std::uint8_t
{
  None = 0,
  Stubble,
  Goatee,
  Full,
  COUNT
};

/** Everything a widget needs to draw one face. Colours are 0xRRGGBB. */
struct Spec
{
  std::uint32_t skin = 0;
  std::uint32_t hair = 0; /*!< Already greyed for the age. */
  std::uint32_t eyes = 0;
  HairTexture texture = HairTexture::Straight;
  HairStyle style = HairStyle::Short;
  Beard beard = Beard::None;
  /* Shape, each 0-1. */
  float head_width = 0.5f;
  float jaw = 0.5f;
  float eye_spacing = 0.5f;
  float eye_size = 0.5f;
  float nose = 0.5f;
  float mouth = 0.5f;
  float brows = 0.5f;
  float ears = 0.5f;
  /* Ageing, each 0-1. */
  float recession = 0.0f;
  float lines = 0.0f;
};

Look lookFor(Language nationality);

Spec generate(std::uint64_t world_seed, PlayerID player_id,
              Language nationality, int age, std::uint8_t skin_tone);
}  // namespace PlayerFace
