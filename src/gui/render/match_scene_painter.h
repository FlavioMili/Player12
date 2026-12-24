// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <imgui.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "gui/render/imatch_renderer.h"
#include "gui/render/match_kit_colors.h"
#include "gui/render/match_render_math.h"
#include "gui/render/match_stadium_3d.h"

struct MatchRenderSnapshot;

/**
 * One posed person, as joints in world space (metres). Index 0 is the
 * person's left side. The animation of the 3D match view fills it; a painter
 * may draw it any way it likes.
 */
struct MatchFigure
{
  using Vec3 = RenderMath::Vec3;
  /** On the grass below him. */
  Vec3 root;
  Vec3 pelvis;
  /** Hips' axes (unit). */
  Vec3 up{.x = 0.0F, .y = 0.0F, .z = 1.0F};
  Vec3 forward{.x = 1.0F, .y = 0.0F, .z = 0.0F};
  Vec3 side{.x = 0.0F, .y = 1.0F, .z = 0.0F};
  Vec3 waist;
  /** Base of the neck. */
  Vec3 chest;
  Vec3 headCentre;
  /** Where the head points (unit): it turns to the play on its own. */
  Vec3 headUp{.x = 0.0F, .y = 0.0F, .z = 1.0F};
  Vec3 headForward{.x = 1.0F, .y = 0.0F, .z = 0.0F};
  /** Where the eyes look (world), 0..1 out of breath, -1 crushed .. 1 beaming.
   */
  Vec3 lookAt;
  float breathless = 0.0F;
  float joy = 0.0F;
  /** Torso's axes (unit). */
  Vec3 torsoUp{.x = 0.0F, .y = 0.0F, .z = 1.0F};
  Vec3 torsoForward{.x = 1.0F, .y = 0.0F, .z = 0.0F};
  Vec3 torsoSide{.x = 0.0F, .y = 1.0F, .z = 0.0F};
  std::array<Vec3, 2> hip{};
  std::array<Vec3, 2> knee{};
  std::array<Vec3, 2> ankle{};
  std::array<Vec3, 2> footForward{};
  std::array<Vec3, 2> shoulder{};
  std::array<Vec3, 2> elbow{};
  std::array<Vec3, 2> wrist{};
  /** Height over the 1.80 m reference, and the width factor of the build. */
  float scale = 1.0F;
  float bulk = 1.0F;
  float speed = 0.0F;
  ImU32 shirt = 0;
  ImU32 trim = 0;
  ImU32 shorts = 0;
  ImU32 socks = 0;
  ImU32 skin = 0;
  ImU32 hair = 0;
  ImU32 boots = 0;
  /** Gloves or bare hands. */
  ImU32 hands = 0;
  ImU32 print = 0;
  /** The HairStyle of the software view: 0 short, then as declared there. */
  int hairStyle = 0;
  bool beard = false;
  /** Long sleeves and gloves. */
  bool goalkeeper = false;
  /** A sub, a manager or staff: plain clothes, no print. */
  bool touchline = false;
  bool seated = false;
  /** Shirt number (0: none) and upper-case surname. */
  int number = 0;
  std::string name;
  std::uint32_t seed = 0;
};

/** Everything needed to paint one frame of a match, already animated. */
struct MatchWorld
{
  using Vec3 = RenderMath::Vec3;
  RenderMath::Projection projection;
  Vec3 eye;
  Vec3 target;
  float verticalFov = 0.5F;
  float nearPlane = 0.5F;
  float farPlane = 500.0F;
  /** Real seconds since the view opened, and of this frame. */
  float seconds = 0.0F;
  float frameSeconds = 0.0F;
  bool day = false;
  bool reducedMotion = false;
  MatchTimeOfDay timeOfDay = MatchTimeOfDay::NIGHT;
  MatchWeather weather = MatchWeather::CLEAR;
  /** 0 dry .. 1 soaked, 0 none .. 1 heavy rain, 0 none .. 1 heavy snow. */
  float wetness = 0.0F;
  float rain = 0.0F;
  float snow = 0.0F;
  /** 0..1 overcast sky cover, and 0..1 sunset/golden-hour blend. */
  float overcast = 0.0F;
  float sunset = 0.0F;
  /** 0..1 transient storm lightning illumination. */
  float lightning = 0.0F;
  std::vector<MatchFigure> figures;
  bool ballVisible = false;
  Vec3 ballCentre;
  float ballRadius = 0.11F;
  /** The ball's own axes (unit columns), turning as it rolls. */
  std::array<Vec3, 3> ballAxes{{{.x = 1.0F, .y = 0.0F, .z = 0.0F},
                                {.x = 0.0F, .y = 1.0F, .z = 0.0F},
                                {.x = 0.0F, .y = 0.0F, .z = 1.0F}}};
  /** Static stadium; `geometryRevision` changes when it is rebuilt. */
  const Stadium3D::Geometry* geometry = nullptr;
  std::uint32_t geometryRevision = 0;
  MatchKits kits;
  /** 0..1: the crowd rising for a chance, and celebrating a goal. */
  float crowdTension = 0.0F;
  float crowdCelebration = 0.0F;
  bool celebratingHome = false;
  /** Net hit by a goal: which goal (0 at x = 0), where, seconds since. */
  bool goalActive = false;
  std::size_t goalIndex = 0;
  Vec3 goalImpact;
  float goalSeconds = 0.0F;
};

/**
 * Paints the world of a match (not its overlays) in place of the software
 * drawing of MatchRenderer3D.
 */
class IMatchScenePainter
{
 public:
  virtual ~IMatchScenePainter() = default;
  /** Adds the picture to the draw list; false: draw it in software. */
  virtual bool paint(const MatchWorld& scene, const MatchViewport& viewport,
                     ImDrawList& drawList) = 0;
};
