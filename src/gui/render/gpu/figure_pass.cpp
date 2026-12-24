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
struct Bone
{
  std::array<float, 4> from;
  std::array<float, 4> to;
  std::array<float, 4> color;
};

/** Players, touchline people and the ball. */
class FigurePass final : public Pass
{
 public:
  bool create(const Context& context) override
  {
    PipelineDesc desc;
    desc.vertex = "figure.vert";
    desc.fragment = "figure.frag";
    desc.vertexResources = {.storageBuffers = 1};
    desc.fragmentResources = {.samplers = 1};
    desc.cull = SDL_GPU_CULLMODE_NONE;
    pipeline = context.pipeline(desc);
    desc.vertex = "figure_shadow.vert";
    desc.fragment.clear();
    desc.vertexResources = {.storageBuffers = 1, .uniformBuffers = 2};
    desc.shadow = true;
    shadowPipeline = context.pipeline(desc);
    return pipeline != nullptr && shadowPipeline != nullptr;
  }
  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), pipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), shadowPipeline);
    buffer.release(context);
  }
  void upload(const Frame& frame, SDL_GPUCopyPass* copy) override
  {
    bones.clear();
    for (const MatchFigure& f : frame.scene.figures)
    {
      add(f.waist, f.chest, 0.15F * f.bulk, f.shirt);
      add(f.pelvis, f.waist, 0.15F * f.bulk, f.shorts);
      add(f.headCentre - f.torsoUp * 0.1F, f.headCentre + f.torsoUp * 0.1F,
          0.08F, f.skin);
      for (std::size_t s = 0; s < 2; ++s)
      {
        add(f.hip[s], f.knee[s], 0.07F * f.bulk, f.shorts);
        add(f.knee[s], f.ankle[s], 0.05F * f.bulk, f.socks);
        add(f.ankle[s], f.ankle[s] + f.footForward[s] * 0.18F, 0.04F, f.boots);
        add(f.shoulder[s], f.elbow[s], 0.045F * f.bulk, f.shirt);
        add(f.elbow[s], f.wrist[s], 0.035F * f.bulk, f.skin);
      }
    }
    if (frame.scene.ballVisible)
    {
      const RenderMath::Vec3 up{.x = 0.0F, .y = 0.0F, .z = 0.1F};
      add(frame.scene.ballCentre - up, frame.scene.ballCentre + up, 0.1F,
          IM_COL32_WHITE);
    }
    buffer.uploadOf(frame.context, copy, bones);
  }
  void drawShadow(const Frame& /*frame*/, SDL_GPURenderPass* pass) override
  {
    SDL_BindGPUGraphicsPipeline(pass, shadowPipeline);
    draw(pass);
  }
  void drawOpaque(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_BindGPUFragmentSamplers(pass, 0, &frame.shadowMap, 1);
    draw(pass);
  }

 private:
  void add(RenderMath::Vec3 from, RenderMath::Vec3 to, float half, ImU32 color)
  {
    bones.push_back({.from = {from.x, from.y, from.z, half},
                     .to = {to.x, to.y, to.z, half},
                     .color = linearColor(color)});
  }
  void draw(SDL_GPURenderPass* pass) const
  {
    if (bones.empty())
    {
      return;
    }
    SDL_GPUBuffer* const storage = buffer.get();
    SDL_BindGPUVertexStorageBuffers(pass, 0, &storage, 1);
    SDL_DrawGPUPrimitives(pass, 36, static_cast<Uint32>(bones.size()), 0, 0);
  }

  SDL_GPUGraphicsPipeline* pipeline = nullptr;
  SDL_GPUGraphicsPipeline* shadowPipeline = nullptr;
  StreamBuffer buffer{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
  std::vector<Bone> bones;
};
}  // namespace

std::unique_ptr<Pass> makeFigurePass()
{
  return std::make_unique<FigurePass>();
}
}  // namespace MatchGpu
