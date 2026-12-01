// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Football Management Project - see LICENSE in the project root.
#pragma once

#include <stop_token>

/** Unwinds an unpublished world and its database transaction. */
struct WorldGenerationCancelled
{
};

inline void checkWorldGenerationStop(std::stop_token stop)
{
  if (stop.stop_requested()) throw WorldGenerationCancelled{};
}
