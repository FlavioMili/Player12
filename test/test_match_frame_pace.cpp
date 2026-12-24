// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// The match draws fewer pixels while frames take too long, no fewer than it
// has to, and leaves the picture alone when its size is not what is slow.

#include <gtest/gtest.h>

#include <algorithm>

#include "gui/render/gpu/frame_pace.h"

namespace
{
using MatchGpu::FramePace;

struct Outcome
{
  float share = 1.0F;
  int changes = 0;
};

/** Frames of `fixed` seconds plus `drawing` for a full-size picture. */
Outcome play(FramePace& pace, float seconds, float fixed, float drawing,
             float shortest = 0.0F, float share = 1.0F)
{
  Outcome run{.share = share};
  for (float at = 0.0F; at < seconds;)
  {
    const float frame =
        std::max(fixed + (drawing * run.share * run.share), shortest);
    at += frame;
    const float next = pace.next(frame);
    if (next != run.share) ++run.changes;
    run.share = next;
  }
  return run;
}
}  // namespace

TEST(FramePaceTest, LeavesQuickMatchesAlone)
{
  FramePace pace(60.0F);
  const Outcome run = play(pace, 60.0F, 0.004F, 0.008F);
  EXPECT_EQ(run.changes, 0);
  EXPECT_FLOAT_EQ(run.share, 1.0F);
}

TEST(FramePaceTest, DrawsLessWhenTooSlowAndMoreOnceThereIsRoom)
{
  FramePace pace(60.0F);
  const Outcome busy = play(pace, 4.0F, 0.006F, 0.018F);
  EXPECT_LT(busy.share, 1.0F);
  const Outcome calm = play(pace, 30.0F, 0.004F, 0.006F, 0.0F, busy.share);
  EXPECT_FLOAT_EQ(calm.share, 1.0F);
}

TEST(FramePaceTest, SettlesInsteadOfSwinging)
{
  // Full size is just too slow, the next one just right.
  FramePace pace(60.0F);
  const Outcome run = play(pace, 300.0F, 0.006F, 0.0135F, 1.0F / 60.0F);
  EXPECT_LT(run.changes, 24);
}

TEST(FramePaceTest, KeepsTheSizeWhenItIsNotToBlame)
{
  FramePace pace(60.0F);
  const Outcome run = play(pace, 60.0F, 0.033F, 0.0F);
  EXPECT_FLOAT_EQ(run.share, 1.0F);
  EXPECT_LE(run.changes, 2);
}

TEST(FramePaceTest, IgnoresPauses)
{
  FramePace pace(60.0F);
  for (int pause = 0; pause < 100; ++pause)
  {
    EXPECT_FLOAT_EQ(pace.next(2.0F), 1.0F);
  }
}
