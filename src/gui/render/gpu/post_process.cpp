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
/** The camera and broadcast look: exposure, tone, colour. */
class BroadcastPost final : public PostProcess
{
 public:
  bool create(const Context& context) override
  {
    PipelineDesc desc;
    desc.vertex = "fullscreen.vert";
    desc.fragment = "post.frag";
    desc.vertexResources = {.uniformBuffers = 0};
    desc.fragmentResources = {.samplers = 1, .uniformBuffers = 0};
    desc.cull = SDL_GPU_CULLMODE_NONE;
    desc.fullscreen = OUTPUT_FORMAT;
    pipeline = context.pipeline(desc);
    sampler = context.sampler(SDL_GPU_FILTER_LINEAR,
                              SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE);
    return pipeline != nullptr && sampler != nullptr;
  }
  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), pipeline);
    SDL_ReleaseGPUSampler(context.device(), sampler);
  }
  void run(const Frame& frame, SDL_GPUTexture* hdr,
           SDL_GPUTexture* output) override
  {
    SDL_GPUColorTargetInfo target{};
    target.texture = output;
    target.load_op = SDL_GPU_LOADOP_DONT_CARE;
    target.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* pass =
        SDL_BeginGPURenderPass(frame.commands, &target, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    const SDL_GPUTextureSamplerBinding picture{.texture = hdr,
                                               .sampler = sampler};
    SDL_BindGPUFragmentSamplers(pass, 0, &picture, 1);
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
  }

 private:
  SDL_GPUGraphicsPipeline* pipeline = nullptr;
  SDL_GPUSampler* sampler = nullptr;
};
}  // namespace

std::unique_ptr<PostProcess> makePostProcess()
{
  return std::make_unique<BroadcastPost>();
}
}  // namespace MatchGpu
