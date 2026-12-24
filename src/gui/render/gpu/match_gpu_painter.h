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

/**
 * Paints matches on the graphics card, on the device of an SDL "gpu"
 * renderer, into a texture that renderer then shows. Null when the renderer
 * is of another kind or something is missing: the software view then draws.
 */
std::unique_ptr<IMatchScenePainter> makeGpuMatchPainter(SDL_Renderer* renderer);
