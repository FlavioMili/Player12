// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/render/gpu/match_gpu_painter.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "global/logger.h"
#include "gui/render/gpu/gpu_passes.h"

namespace MatchGpu
{
namespace
{
using RenderMath::Mat4;
using RenderMath::Vec3;

/** From OpenGL's -1..1 depth to the 0..1 of SDL_GPU. */
Mat4 zeroToOneDepth(const Mat4& projection)
{
  Mat4 fix = Mat4::identity();
  fix.m[10] = 0.5F;
  fix.m[11] = 0.5F;
  return fix * projection;
}

Mat4 orthographic(float halfWidth, float halfHeight, float nearPlane,
                  float farPlane)
{
  Mat4 result = Mat4::identity();
  result.m[0] = 1.0F / halfWidth;
  result.m[5] = 1.0F / halfHeight;
  result.m[10] = -1.0F / (farPlane - nearPlane);
  result.m[11] = -nearPlane / (farPlane - nearPlane);
  return result;
}

/** General 4x4 inverse by Gauss-Jordan elimination. */
Mat4 inverse(const Mat4& matrix)
{
  std::array<std::array<double, 8>, 4> rows{};
  for (std::size_t row = 0; row < 4; ++row)
  {
    for (std::size_t column = 0; column < 4; ++column)
    {
      rows[row][column] = static_cast<double>(matrix.m[(row * 4) + column]);
    }
    rows[row][row + 4] = 1.0;
  }
  for (std::size_t pivot = 0; pivot < 4; ++pivot)
  {
    std::size_t best = pivot;
    for (std::size_t row = pivot + 1; row < 4; ++row)
    {
      if (std::abs(rows[row][pivot]) > std::abs(rows[best][pivot]))
      {
        best = row;
      }
    }
    std::swap(rows[pivot], rows[best]);
    const double factor = rows[pivot][pivot];
    for (double& value : rows[pivot])
    {
      value /= factor;
    }
    for (std::size_t row = 0; row < 4; ++row)
    {
      const double share = rows[row][pivot];
      for (std::size_t column = 0; row != pivot && column < 8; ++column)
      {
        rows[row][column] -= share * rows[pivot][column];
      }
    }
  }
  Mat4 result;
  for (std::size_t row = 0; row < 4; ++row)
  {
    for (std::size_t column = 0; column < 4; ++column)
    {
      result.m[(row * 4) + column] = static_cast<float>(rows[row][column + 4]);
    }
  }
  return result;
}

constexpr Vec3 UP{.x = 0.0F, .y = 0.0F, .z = 1.0F};
constexpr Vec3 PITCH_CENTRE{.x = 52.5F, .y = 34.0F, .z = 0.0F};

/** The sun, or the four floodlight masts, with their shadow cameras. */
void setLights(FrameUniforms& uniforms, bool day)
{
  if (day)
  {
    const Vec3 toSun =
        RenderMath::normalize({.x = -0.42F, .y = -0.55F, .z = 0.72F});
    uniforms.lightPosition[0] = {toSun.x, toSun.y, toSun.z, 0.0F};
    uniforms.lightColor[0] = {3.6F, 3.3F, 2.85F, 0.0F};
    uniforms.skyAmbient = {0.50F, 0.66F, 0.95F, 0.0F};
    uniforms.groundAmbient = {0.16F, 0.20F, 0.10F, 0.0F};
    uniforms.fog = {0.60F, 0.72F, 0.88F, 0.0006F};
    uniforms.params[0] = 1.0F;
    uniforms.params[2] = 1.0F;
    uniforms.lightViewProjection[0] =
        (orthographic(74.0F, 62.0F, 1.0F, 400.0F) *
         RenderMath::lookAt(PITCH_CENTRE + toSun * 200.0F, PITCH_CENTRE, UP))
            .m;
    return;
  }
  constexpr float MAST_X = 32.0F;
  constexpr float MAST_Y = 30.0F;
  constexpr float MAST_Z = 58.0F;
  for (std::size_t light = 0; light < MAX_LIGHTS; ++light)
  {
    const Vec3 lamp{.x = (light & 1U) != 0U ? 105.0F + MAST_X : -MAST_X,
                    .y = (light & 2U) != 0U ? 68.0F + MAST_Y : -MAST_Y,
                    .z = MAST_Z};
    uniforms.lightPosition[light] = {lamp.x, lamp.y, lamp.z, 1.0F};
    // The lamps are aimed for an even light: no fall-off across the pitch.
    uniforms.lightColor[light] = {0.98F, 1.02F, 1.08F, 0.0F};
    uniforms.lightViewProjection[light] =
        (zeroToOneDepth(RenderMath::perspective(0.98F, 1.0F, 20.0F, 260.0F)) *
         RenderMath::lookAt(lamp, PITCH_CENTRE, UP))
            .m;
  }
  uniforms.skyAmbient = {0.13F, 0.16F, 0.23F, 0.0F};
  uniforms.groundAmbient = {0.05F, 0.08F, 0.04F, 0.0F};
  uniforms.fog = {0.030F, 0.040F, 0.065F, 0.0011F};
  uniforms.params[0] = 0.0F;
  uniforms.params[2] = static_cast<float>(MAX_LIGHTS);
}

class Painter final : public IMatchScenePainter
{
 public:
  Painter(SDL_Renderer* sdlRenderer, SDL_GPUDevice* device)
      : renderer(sdlRenderer), context(device)
  {
    passes.push_back(makePitchPass());
    passes.push_back(makeFigurePass());
    passes.push_back(makeStadiumPass());
    passes.push_back(makeCrowdPass());
    passes.push_back(makeSkyPass());
    post = makePostProcess();
  }
  Painter(const Painter&) = delete;
  Painter& operator=(const Painter&) = delete;
  Painter(Painter&&) = delete;
  Painter& operator=(Painter&&) = delete;
  ~Painter() override
  {
    SDL_WaitForGPUIdle(context.device());
    releaseTargets();
    for (const auto& pass : passes)
    {
      pass->release(context);
    }
    post->release(context);
    SDL_ReleaseGPUTexture(context.device(), shadowMaps);
    SDL_ReleaseGPUSampler(context.device(), shadowSampler);
  }

  bool create()
  {
    shadowMaps = context.target(DEPTH_FORMAT, SHADOW_SIZE, SHADOW_SIZE,
                                SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET |
                                    SDL_GPU_TEXTUREUSAGE_SAMPLER,
                                SDL_GPU_SAMPLECOUNT_1, MAX_LIGHTS);
    shadowSampler =
        context.sampler(SDL_GPU_FILTER_LINEAR,
                        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, false, true);
    return shadowMaps != nullptr && shadowSampler != nullptr &&
           std::ranges::all_of(passes, [this](const auto& pass)
                               { return pass->create(context); }) &&
           post->create(context);
  }

  bool paint(const MatchWorld& scene, const MatchViewport& viewport,
             ImDrawList& drawList) override
  {
    const ImVec2 density = ImGui::GetIO().DisplayFramebufferScale;
    if (!prepareTargets(
            static_cast<std::uint32_t>(
                std::max(viewport.width * std::max(density.x, 1.0F), 16.0F)),
            static_cast<std::uint32_t>(
                std::max(viewport.height * std::max(density.y, 1.0F), 16.0F))))
    {
      return false;
    }
    SDL_GPUCommandBuffer* commands =
        SDL_AcquireGPUCommandBuffer(context.device());
    if (commands == nullptr)
    {
      return false;
    }
    const FrameUniforms uniforms = uniformsOf(scene);
    const Frame frame{
        .context = context,
        .scene = scene,
        .uniforms = uniforms,
        .commands = commands,
        .shadowMap = {.texture = shadowMaps, .sampler = shadowSampler},
        .width = width,
        .height = height};
    SDL_PushGPUVertexUniformData(commands, 0, &uniforms, sizeof(uniforms));
    SDL_PushGPUFragmentUniformData(commands, 0, &uniforms, sizeof(uniforms));

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
    for (const auto& pass : passes)
    {
      pass->upload(frame, copy);
    }
    SDL_EndGPUCopyPass(copy);
    drawShadowMaps(frame);
    drawPicture(frame);
    post->run(frame, resolved, output);
    SDL_SubmitGPUCommandBuffer(commands);

    drawList.AddImage(
        reinterpret_cast<ImTextureID>(shown), {viewport.x, viewport.y},
        {viewport.x + viewport.width, viewport.y + viewport.height});
    return true;
  }

 private:
  FrameUniforms uniformsOf(const MatchWorld& scene) const
  {
    FrameUniforms uniforms;
    const Mat4 viewProjection = zeroToOneDepth(scene.projection.viewProjection);
    uniforms.viewProjection = viewProjection.m;
    uniforms.inverseViewProjection = inverse(viewProjection).m;
    uniforms.eye = {scene.eye.x, scene.eye.y, scene.eye.z, scene.seconds};
    const Vec3 forward = scene.projection.forward;
    uniforms.forward = {forward.x, forward.y, forward.z,
                        scene.projection.focalPixels *
                            static_cast<float>(height) /
                            std::max(scene.projection.rect.height, 1.0F)};
    setLights(uniforms, scene.day);
    uniforms.params[1] = scene.wetness;
    uniforms.params[3] = scene.rain;
    const auto w = static_cast<float>(width);
    const auto h = static_cast<float>(height);
    uniforms.viewport = {w, h, 1.0F / w, 1.0F / h};
    return uniforms;
  }

  void drawShadowMaps(const Frame& frame)
  {
    const auto lights = static_cast<std::uint32_t>(frame.uniforms.params[2]);
    for (std::uint32_t light = 0; light < lights; ++light)
    {
      const ShadowUniforms which{.light = light, .pad = {}};
      SDL_PushGPUVertexUniformData(frame.commands, 1, &which, sizeof(which));
      SDL_GPUDepthStencilTargetInfo depth{};
      depth.texture = shadowMaps;
      depth.layer = static_cast<Uint8>(light);
      depth.clear_depth = 1.0F;
      depth.load_op = SDL_GPU_LOADOP_CLEAR;
      depth.store_op = SDL_GPU_STOREOP_STORE;
      SDL_GPURenderPass* target =
          SDL_BeginGPURenderPass(frame.commands, nullptr, 0, &depth);
      for (const auto& pass : passes)
      {
        pass->drawShadow(frame, target);
      }
      SDL_EndGPURenderPass(target);
    }
  }

  void drawPicture(const Frame& frame)
  {
    SDL_GPUColorTargetInfo target{};
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    // Alpha is depth: nothing drawn is far away.
    target.clear_color = {.r = frame.uniforms.fog[0],
                          .g = frame.uniforms.fog[1],
                          .b = frame.uniforms.fog[2],
                          .a = 1000.0F};
    if (context.samples() == SDL_GPU_SAMPLECOUNT_1)
    {
      target.texture = resolved;
      target.store_op = SDL_GPU_STOREOP_STORE;
    }
    else
    {
      target.texture = multisampled;
      target.resolve_texture = resolved;
      target.store_op = SDL_GPU_STOREOP_RESOLVE;
    }
    SDL_GPUDepthStencilTargetInfo depthTarget{};
    depthTarget.texture = depthBuffer;
    depthTarget.clear_depth = 1.0F;
    depthTarget.load_op = SDL_GPU_LOADOP_CLEAR;
    depthTarget.store_op = SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass* pass =
        SDL_BeginGPURenderPass(frame.commands, &target, 1, &depthTarget);
    for (const auto& layer : passes)
    {
      layer->drawOpaque(frame, pass);
    }
    for (const auto& layer : passes)
    {
      layer->drawTransparent(frame, pass);
    }
    SDL_EndGPURenderPass(pass);
  }

  bool prepareTargets(std::uint32_t newWidth, std::uint32_t newHeight)
  {
    if (shown != nullptr && newWidth == width && newHeight == height)
    {
      return true;
    }
    releaseTargets();
    width = newWidth;
    height = newHeight;
    constexpr SDL_GPUTextureUsageFlags DRAWN_AND_READ =
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    if (context.samples() != SDL_GPU_SAMPLECOUNT_1)
    {
      multisampled =
          context.target(HDR_FORMAT, width, height,
                         SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, context.samples());
    }
    resolved = context.target(HDR_FORMAT, width, height, DRAWN_AND_READ);
    depthBuffer = context.target(DEPTH_FORMAT, width, height,
                                 SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
                                 context.samples());
    output = context.target(OUTPUT_FORMAT, width, height, DRAWN_AND_READ);
    if (resolved == nullptr || depthBuffer == nullptr || output == nullptr)
    {
      return false;
    }
    const SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER,
                          SDL_PIXELFORMAT_RGBA32);
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER,
                          SDL_TEXTUREACCESS_STATIC);
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER,
                          static_cast<Sint64>(width));
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER,
                          static_cast<Sint64>(height));
    SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER,
                           output);
    shown = SDL_CreateTextureWithProperties(renderer, props);
    SDL_DestroyProperties(props);
    if (shown == nullptr)
    {
      Logger::warn(std::string("GPU match view: cannot show the picture: ") +
                   SDL_GetError());
      return false;
    }
    SDL_SetTextureBlendMode(shown, SDL_BLENDMODE_NONE);
    return true;
  }

  void releaseTargets()
  {
    if (shown != nullptr)
    {
      SDL_DestroyTexture(shown);
      shown = nullptr;
    }
    for (SDL_GPUTexture** texture :
         {&multisampled, &resolved, &depthBuffer, &output})
    {
      if (*texture != nullptr)
      {
        SDL_ReleaseGPUTexture(context.device(), *texture);
        *texture = nullptr;
      }
    }
  }

  SDL_Renderer* renderer;
  Context context;
  std::vector<std::unique_ptr<Pass>> passes;
  std::unique_ptr<PostProcess> post;
  SDL_GPUTexture* shadowMaps = nullptr;
  SDL_GPUSampler* shadowSampler = nullptr;
  SDL_GPUTexture* multisampled = nullptr;
  SDL_GPUTexture* resolved = nullptr;
  SDL_GPUTexture* depthBuffer = nullptr;
  SDL_GPUTexture* output = nullptr;
  /** `output` as a texture of the SDL renderer. */
  SDL_Texture* shown = nullptr;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
};
}  // namespace
}  // namespace MatchGpu

std::unique_ptr<IMatchScenePainter> makeGpuMatchPainter(SDL_Renderer* renderer)
{
  SDL_GPUDevice* device =
      renderer != nullptr ? SDL_GetGPURendererDevice(renderer) : nullptr;
  if (device == nullptr ||
      (SDL_GetGPUShaderFormats(device) & SDL_GPU_SHADERFORMAT_SPIRV) == 0U)
  {
    return nullptr;
  }
  auto painter = std::make_unique<MatchGpu::Painter>(renderer, device);
  if (!painter->create())
  {
    return nullptr;
  }
  Logger::info("GPU match view ready");
  return painter;
}
