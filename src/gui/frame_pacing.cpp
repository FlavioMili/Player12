// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/frame_pacing.h"

std::int32_t FramePacing::restMs(std::uint64_t now_ns, bool minimized) const
{
  if (now_ns < last_active_ns + QUIET_NS)
  {
    return 0;
  }
  return minimized ? MINIMIZED_REST_MS : STILL_REST_MS;
}
