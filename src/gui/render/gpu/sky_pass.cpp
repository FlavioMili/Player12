// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include <SDL3/SDL_gpu.h>

#include <algorithm>
#include <array>
#include <cstdint>

#include "gui/render/gpu/gpu_passes.h"

namespace MatchGpu
{
namespace
{
/** Tunable sky, sunset, floodlight haze, rain and snow parameters. */
struct SkyStyle
{
  std::array<float, 4> dayZenith{0.055F, 0.20F, 0.58F, 1.0F};
  std::array<float, 4> dayHorizon{0.40F, 0.56F, 0.78F, 1.0F};
  std::array<float, 4> nightZenith{0.005F, 0.010F, 0.026F, 1.0F};
  std::array<float, 4> nightHorizon{0.028F, 0.042F, 0.080F, 1.0F};
  /** x: cloud coverage, y: floodlight cone strength, z: lamp glare strength,
   * w: reducedMotion (1 = freeze). */
  std::array<float, 4> air{0.62F, 0.36F, 0.64F, 0.0F};
};

constexpr SkyStyle DEFAULT_STYLE{};
constexpr std::uint32_t RAIN_DROPS = 5600;
constexpr std::uint32_t SNOW_FLAKES = 4600;

/** Sky dome, volumetric floodlight beams, rain streaks, and 3D swirling snow.
 */
class SkyPass final : public Pass
{
 public:
  bool create(const Context& context) override
  {
    PipelineDesc dome;
    dome.vertex = "sky_dome.vert";
    dome.fragment = "sky_dome.frag";
    dome.vertexResources = {.uniformBuffers = 0};
    dome.fragmentResources = {.uniformBuffers = 2};
    dome.cull = SDL_GPU_CULLMODE_NONE;
    dome.depthTest = true;
    dome.depthWrite = false;
    domePipeline = context.pipeline(dome);

    PipelineDesc beam;
    beam.vertex = "sky_beam.vert";
    beam.fragment = "sky_beam.frag";
    beam.vertexResources = {.uniformBuffers = 1};
    beam.fragmentResources = {.uniformBuffers = 2};
    beam.cull = SDL_GPU_CULLMODE_NONE;
    beam.blend = Blend::ADDITIVE;
    beam.depthTest = true;
    beam.depthWrite = false;
    beamPipeline = context.pipeline(beam);

    PipelineDesc rain;
    rain.vertex = "sky_rain.vert";
    rain.fragment = "sky_rain.frag";
    rain.vertexResources = {.uniformBuffers = 2};
    rain.fragmentResources = {.uniformBuffers = 1};
    rain.cull = SDL_GPU_CULLMODE_NONE;
    rain.blend = Blend::ALPHA;
    rain.depthTest = true;
    rain.depthWrite = false;
    rainPipeline = context.pipeline(rain);

    PipelineDesc snow;
    snow.vertex = "sky_snow.vert";
    snow.fragment = "sky_snow.frag";
    snow.vertexResources = {.uniformBuffers = 2};
    snow.fragmentResources = {.uniformBuffers = 1};
    snow.cull = SDL_GPU_CULLMODE_NONE;
    snow.blend = Blend::ALPHA;
    snow.depthTest = true;
    snow.depthWrite = false;
    snowPipeline = context.pipeline(snow);

    return domePipeline != nullptr && beamPipeline != nullptr &&
           rainPipeline != nullptr && snowPipeline != nullptr;
  }

  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), domePipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), beamPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), rainPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), snowPipeline);
  }

  void drawOpaque(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    SkyStyle style = DEFAULT_STYLE;
    style.air[3] = frame.scene.reducedMotion ? 1.0F : 0.0F;
    SDL_BindGPUGraphicsPipeline(pass, domePipeline);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &style, sizeof(style));
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
  }

  void drawTransparent(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    SkyStyle style = DEFAULT_STYLE;
    style.air[3] = frame.scene.reducedMotion ? 1.0F : 0.0F;
    SDL_PushGPUVertexUniformData(frame.commands, 1, &style, sizeof(style));
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &style, sizeof(style));

    // Floodlight volumetric cones & halos are active at Night, Sunset, Overcast
    // and Thunderstorms (whenever stadium lamps are powered on).
    const bool lampsActive = frame.uniforms.params[0] < 0.85F ||
                             frame.uniforms.weather[0] > 0.1F ||
                             frame.uniforms.weather[3] > 0.65F;
    if (lampsActive)
    {
      SDL_BindGPUGraphicsPipeline(pass, beamPipeline);
      // 4 instances for cones (0..3) + 4 instances for lamp halos (4..7).
      SDL_DrawGPUPrimitives(pass, 6, 8, 0, 0);
    }

    if (frame.scene.rain > 0.01F)
    {
      SDL_BindGPUGraphicsPipeline(pass, rainPipeline);
      const auto count =
          static_cast<Uint32>(static_cast<float>(RAIN_DROPS) *
                              std::min(1.0F, 0.35F + frame.scene.rain * 0.65F));
      SDL_DrawGPUPrimitives(pass, 6, count, 0, 0);
    }

    if (frame.scene.snow > 0.01F)
    {
      SDL_BindGPUGraphicsPipeline(pass, snowPipeline);
      const auto count =
          static_cast<Uint32>(static_cast<float>(SNOW_FLAKES) *
                              std::min(1.0F, 0.40F + frame.scene.snow * 0.60F));
      SDL_DrawGPUPrimitives(pass, 6, count, 0, 0);
    }
  }

 private:
  SDL_GPUGraphicsPipeline* domePipeline = nullptr;
  SDL_GPUGraphicsPipeline* beamPipeline = nullptr;
  SDL_GPUGraphicsPipeline* rainPipeline = nullptr;
  SDL_GPUGraphicsPipeline* snowPipeline = nullptr;
};
}  // namespace

std::unique_ptr<Pass> makeSkyPass() { return std::make_unique<SkyPass>(); }
}  // namespace MatchGpu
