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

void FrameCounter::frame(std::uint64_t now_ns)
{
  if (since_ns == 0)
  {
    since_ns = now_ns;
    return;
  }
  ++frames;
  const std::uint64_t span = now_ns - since_ns;
  if (span < SPAN_NS) return;
  rate = static_cast<float>(static_cast<double>(frames) * 1e9 /
                            static_cast<double>(span));
  since_ns = now_ns;
  frames = 0;
}
