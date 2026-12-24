// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>

/**
 * @brief How long the frame loop rests when nothing on the screen moves.
 *
 * A menu that is only being read does not need sixty new pictures a second.
 * Once the input has been quiet for a moment a still screen is drawn a few
 * times a second, which keeps clocks, toasts and the save status going. The
 * loop waits for input meanwhile, so the next key or mouse move is answered
 * at once and brings the full frame rate back.
 */
class FramePacing
{
 public:
  /** Input seen, or something on the screen moves by itself. */
  void active(std::uint64_t now_ns) { last_active_ns = now_ns; }

  /**
   * Longest pause between two frames at @p now_ns, in milliseconds; 0 keeps
   * the usual frame rate. @p minimized: nobody sees the window.
   */
  [[nodiscard]] std::int32_t restMs(std::uint64_t now_ns, bool minimized) const;

  /** Quiet time before a still screen slows down: covers hover delays, eased
   * scrolling and the end of a touchpad swipe. */
  static constexpr std::uint64_t QUIET_NS = 1'000'000'000;
  static constexpr std::int32_t STILL_REST_MS = 100;
  static constexpr std::int32_t MINIMIZED_REST_MS = 250;

 private:
  std::uint64_t last_active_ns = 0;
};
