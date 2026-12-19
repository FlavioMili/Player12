// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include "model/player_face.h"

namespace UI
{
/** Draws a generated face in a square of @p size pixels at the cursor. */
void playerFace(const PlayerFace::Spec& spec, float size);
}  // namespace UI
