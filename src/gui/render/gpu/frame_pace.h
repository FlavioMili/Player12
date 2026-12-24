// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

namespace MatchGpu
{
/**
 * Keeps matches smooth when the graphics card is busy or hot: draws fewer
 * pixels while frames take too long and goes back once there is room.
 * Pictures built over several frames hide the change.
 */
class FramePace
{
 public:
  /** Shares of the wanted picture size, best first. */
  static constexpr std::array<float, 3> SHARES{1.0F, 0.86F, 0.74F};
  /** This much over the wanted frame time is too slow. */
  static constexpr float LATE = 1.08F;
  /** Below this share of it there is certainly room for more. */
  static constexpr float ROOMY = 0.70F;
  /** Frames are judged by their average over about this long. */
  static constexpr float MEMORY = 0.35F;
  /** Slow for this long before anything changes. */
  static constexpr float PATIENCE = 0.6F;
  /** A smaller picture has to prove itself within this time ... */
  static constexpr float TRIAL = 1.2F;
  /** ... by frames at most this long against before. */
  static constexpr float WORTH_IT = 0.97F;
  /** First and longest wait before a larger picture is tried again. */
  static constexpr float RETRY = 6.0F;
  static constexpr float LONGEST_RETRY = 90.0F;
  /** Longer pauses than this are not frames (menus, loading). */
  static constexpr float PAUSE = 0.25F;

  explicit FramePace(float framesPerSecond)
      : wanted(1.0F / std::max(framesPerSecond, 10.0F))
  {
  }

  /** What to draw now, after a frame that took this long. */
  float next(float seconds)
  {
    if (seconds <= 0.0F || seconds > PAUSE) return SHARES[level];
    average += (seconds - average) *
               (average > 0.0F ? std::min(seconds / MEMORY, 1.0F) : 1.0F);
    since += seconds;
    slowFor = average > wanted * LATE ? slowFor + seconds : 0.0F;
    if (onTrial && since > TRIAL)
    {
      onTrial = false;
      if (average > wanted * LATE && average > averageBefore * WORTH_IT)
      {
        // Something else holds the frames up: the size is not to blame.
        move(level - 1U);
        blamelessFor = LONGEST_RETRY;
        return SHARES[level];
      }
    }
    blamelessFor = std::max(blamelessFor - seconds, 0.0F);
    if (slowFor > PATIENCE && !onTrial && blamelessFor <= 0.0F &&
        level + 1U < SHARES.size())
    {
      // A larger picture that did not last is tried less and less often.
      retry = grewLast && since < retry ? std::min(retry * 2.0F, LONGEST_RETRY)
                                        : retry;
      averageBefore = average;
      move(level + 1U);
      onTrial = true;
      grewLast = false;
    }
    else if (level > 0U && !onTrial && slowFor <= 0.0F &&
             since > (average < wanted * ROOMY ? RETRY * 0.5F : retry))
    {
      move(level - 1U);
      grewLast = true;
    }
    return SHARES[level];
  }

 private:
  void move(std::size_t to)
  {
    level = to;
    since = 0.0F;
    slowFor = 0.0F;
  }

  float wanted;
  float average = 0.0F;
  float averageBefore = 0.0F;
  float since = 0.0F;
  float slowFor = 0.0F;
  float retry = RETRY;
  float blamelessFor = 0.0F;
  std::size_t level = 0;
  bool onTrial = false;
  bool grewLast = false;
};
}  // namespace MatchGpu
