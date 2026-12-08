// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include <gtest/gtest.h>

#include <set>

#include "model/player_face.h"

TEST(PlayerFace, TheSamePlayerKeepsHisFaceAsHeAges)
{
  const auto young = PlayerFace::generate(7, 42, Language::IT, 18);
  const auto old = PlayerFace::generate(7, 42, Language::IT, 39);

  EXPECT_EQ(young.skin, old.skin);
  EXPECT_EQ(young.eyes, old.eyes);
  EXPECT_EQ(young.texture, old.texture);
  EXPECT_EQ(young.style, old.style);
  EXPECT_EQ(young.head_width, old.head_width);
  EXPECT_EQ(young.jaw, old.jaw);
  EXPECT_EQ(young.nose, old.nose);
  EXPECT_EQ(young.beard, PlayerFace::Beard::None);
  EXPECT_EQ(young.lines, 0.0f);
  EXPECT_EQ(young.recession, 0.0f);
  EXPECT_GT(old.lines, 0.0f);
}

TEST(PlayerFace, FacesVaryBetweenPlayersAndFollowThePeople)
{
  EXPECT_EQ(PlayerFace::lookFor(Language::SE),
            PlayerFace::Look::NorthernEurope);
  EXPECT_EQ(PlayerFace::lookFor(Language::JP), PlayerFace::Look::EastAsia);
  EXPECT_EQ(PlayerFace::lookFor(Language::NG), PlayerFace::Look::Africa);
  EXPECT_EQ(PlayerFace::lookFor(Language::TR), PlayerFace::Look::MiddleEast);

  std::set<std::uint32_t> skins;
  std::set<float> widths;
  for (PlayerID id = 1; id <= 200; ++id)
  {
    const auto face = PlayerFace::generate(7, id, Language::FR, 25);
    skins.insert(face.skin);
    widths.insert(face.head_width);
  }
  EXPECT_GT(skins.size(), 4U);
  EXPECT_GT(widths.size(), 150U);
}
