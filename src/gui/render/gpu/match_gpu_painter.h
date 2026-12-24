// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <memory>

#include "gui/render/match_scene_painter.h"

struct SDL_Renderer;
struct SDL_Window;

/** How much work the graphics card may spend on a match. */
struct MatchGraphics
{
  enum class Detail
  {
    LOW,
    MEDIUM,
    HIGH,
  };
  /** The player's choice from the settings. */
  static MatchGraphics of(Detail detail, float renderScale);

  /** Picture size against the screen's own pixels, 0.5 .. 1. */
  float renderScale = 1.0F;
  /** Build the picture over several frames, reusing what was drawn. */
  bool temporal = true;
  /** Then draw fewer pixels whenever fewer frames a second than this are
   * reached; 0 always draws `renderScale`. */
  float steadyFps = 0.0F;
  /** Without that: samples per pixel for smooth edges, 1, 2 or 4. */
  int edgeSamples = 4;
  int shadowSize = 2048;
  /** Floodlights that cast a shadow (of four). */
  int shadowLamps = 4;
  /** Blades of grass per side of the patch in front of a close camera. */
  float grassBlades = 320.0F;
  /** Tufts, mower lines and divots; 0 leaves plain mown turf. */
  float turfRelief = 1.0F;
  /** Multiplies the size at which a figure earns its finer models. */
  float figureDetail = 1.0F;
};

/**
 * A renderer for `window` whose graphics card can draw matches: its driver
 * takes the shaders that came with the game. Null otherwise; the window is
 * then free for any other renderer. `hdr` asks for linear light output.
 */
SDL_Renderer* makeGpuMatchRenderer(SDL_Window* window, bool hdr = false);

/**
 * Paints matches on the graphics card, on the device of an SDL "gpu"
 * renderer, into a texture that renderer then shows. Null when the renderer
 * is of another kind or something is missing: the software view then draws.
 */
std::unique_ptr<IMatchScenePainter> makeGpuMatchPainter(
    SDL_Renderer* renderer, const MatchGraphics& graphics = {});
