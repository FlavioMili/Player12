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
/** The ground: grass, markings and what surrounds them. */
class PitchPass final : public Pass
{
 public:
  bool create(const Context& context) override
  {
    pipeline =
        context.pipeline({.vertex = "pitch.vert",
                          .fragment = "pitch.frag",
                          .vertexResources = {},
                          .fragmentResources = {.samplers = 1},
                          .vertexBuffers = {},
                          .vertexAttributes = {},
                          .primitive = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP,
                          .cull = SDL_GPU_CULLMODE_NONE});
    return pipeline != nullptr;
  }
  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), pipeline);
  }
  void drawOpaque(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_BindGPUFragmentSamplers(pass, 0, &frame.shadowMap, 1);
    SDL_DrawGPUPrimitives(pass, 4, 1, 0, 0);
  }

 private:
  SDL_GPUGraphicsPipeline* pipeline = nullptr;
};
}  // namespace

std::unique_ptr<Pass> makePitchPass() { return std::make_unique<PitchPass>(); }
}  // namespace MatchGpu
