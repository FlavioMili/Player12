// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/render/gpu/gpu_passes.h"

namespace MatchGpu
{
namespace
{
class StadiumPass final : public Pass
{
 public:
  bool create(const Context& /*context*/) override { return true; }
  void release(const Context& /*context*/) override {}
};
}  // namespace

std::unique_ptr<Pass> makeStadiumPass()
{
  return std::make_unique<StadiumPass>();
}
}  // namespace MatchGpu
