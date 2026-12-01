// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Football Management Project — see LICENSE in the project root.
#pragma once
struct ImFont;
namespace SandboxSetupUI
{
void render(float scale, ImFont* setup_regular_font, ImFont* setup_medium_font,
            ImFont* sidebar_font, bool& full_familiarity,
            bool& debug_at_kick_off);
}
