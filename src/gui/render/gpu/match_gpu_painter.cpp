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
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "global/logger.h"
#include "gui/render/gpu/frame_pace.h"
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

/** Deterministic double-pulse thunderstorm flash envelope (0..1). */
float lightningPulse(float seconds, bool reducedMotion)
{
  if (reducedMotion)
  {
    return 0.0F;
  }
  constexpr float PERIOD = 8.5F;
  const float phase = std::fmod(std::max(seconds, 0.0F) + 2.1F, PERIOD);
  const float p1 = std::exp(-((phase - 0.14F) * (phase - 0.14F)) / 0.0035F);
  const float p2 =
      0.72F * std::exp(-((phase - 0.34F) * (phase - 0.34F)) / 0.0065F);
  return std::clamp(p1 + p2, 0.0F, 1.0F);
}

/** Sets sun, sunset, overcast or floodlights plus full-stadium shadow cameras.
 */
void setLights(FrameUniforms& uniforms, const MatchWorld& scene,
               float& outLightning)
{
  constexpr float MAST_X = 32.0F;
  constexpr float MAST_Y = 30.0F;
  constexpr float MAST_Z = 58.0F;
  const auto setMast = [&](std::size_t slot, std::size_t mastIdx,
                           std::array<float, 3> col, bool castsShadow)
  {
    const Vec3 lamp{.x = (mastIdx & 1U) != 0U ? 105.0F + MAST_X : -MAST_X,
                    .y = (mastIdx & 2U) != 0U ? 68.0F + MAST_Y : -MAST_Y,
                    .z = MAST_Z};
    uniforms.lightPosition[slot] = {lamp.x, lamp.y, lamp.z, 1.0F};
    uniforms.lightColor[slot] = {col[0], col[1], col[2],
                                 castsShadow ? 1.0F : 0.0F};
    if (castsShadow)
    {
      // Tight near/far (48..225 m) and 0.92 rad FOV maximize D16 depth
      // precision and pitch texel density on 2048x2048 shadow maps.
      uniforms.lightViewProjection[slot] =
          (zeroToOneDepth(RenderMath::perspective(0.92F, 1.0F, 48.0F, 225.0F)) *
           RenderMath::lookAt(lamp, PITCH_CENTRE, UP))
              .m;
    }
  };

  const bool isStorm = scene.weather == MatchWeather::THUNDERSTORM;
  outLightning =
      isStorm ? std::max(scene.lightning,
                         lightningPulse(scene.seconds, scene.reducedMotion))
              : scene.lightning;
  const float snow = scene.snow;
  const float rain = scene.rain;
  const float overcast =
      std::max(scene.overcast, isStorm ? 0.95F : (rain * 0.65F + snow * 0.55F));

  MatchTimeOfDay tod = scene.timeOfDay;
  if (tod == MatchTimeOfDay::AUTO)
  {
    tod = scene.day ? MatchTimeOfDay::AFTERNOON : MatchTimeOfDay::NIGHT;
  }

  if (tod == MatchTimeOfDay::SUNSET)
  {
    // Realistic golden-hour broadcast lighting: warm low sun (~16 deg) paired
    // with cool twilight-blue sky ambient so shadows stay crisp & dimensional
    // instead of turning monochrome orange-brown.
    const Vec3 toSun =
        RenderMath::normalize({.x = 0.70F, .y = 0.64F, .z = 0.28F});
    uniforms.lightPosition[0] = {toSun.x, toSun.y, toSun.z, 0.0F};
    uniforms.lightColor[0] = {3.65F * (1.0F - overcast * 0.48F),
                              2.35F * (1.0F - overcast * 0.40F),
                              1.18F * (1.0F - overcast * 0.35F), 1.0F};
    uniforms.lightViewProjection[0] =
        (orthographic(116.0F, 94.0F, 45.0F, 385.0F) *
         RenderMath::lookAt(PITCH_CENTRE + toSun * 215.0F, PITCH_CENTRE, UP))
            .m;
    setMast(1, 0, {0.66F, 0.72F, 0.80F}, false);
    setMast(2, 1, {0.66F, 0.72F, 0.80F}, false);
    setMast(3, 2, {0.56F, 0.62F, 0.70F}, false);
    uniforms.skyAmbient = {0.24F, 0.34F, 0.56F, 0.0F};
    uniforms.groundAmbient = {0.11F, 0.14F, 0.10F, 0.0F};
    uniforms.fog = {0.32F, 0.26F, 0.30F,
                    0.00080F + rain * 0.0008F + snow * 0.0010F};
    uniforms.params[0] = 0.62F;
    uniforms.params[2] = 4.0F;
    uniforms.weather = {1.0F, snow, outLightning, overcast};
    return;
  }

  if (tod == MatchTimeOfDay::OVERCAST ||
      (tod == MatchTimeOfDay::AFTERNOON && isStorm))
  {
    // Moody European winter/storm afternoon: soft sun shadow + analytical
    // stadium floodlight fill.
    const Vec3 toSun =
        RenderMath::normalize({.x = -0.35F, .y = -0.48F, .z = 0.80F});
    uniforms.lightPosition[0] = {toSun.x, toSun.y, toSun.z, 0.0F};
    const float sunDim = isStorm ? 0.55F : 1.05F;
    uniforms.lightColor[0] = {sunDim * 0.92F, sunDim * 0.96F, sunDim * 1.04F,
                              1.0F};
    uniforms.lightViewProjection[0] =
        (orthographic(110.0F, 90.0F, 45.0F, 365.0F) *
         RenderMath::lookAt(PITCH_CENTRE + toSun * 210.0F, PITCH_CENTRE, UP))
            .m;
    const float lampGain = isStorm ? 0.85F : 0.56F;
    setMast(1, 0, {lampGain * 0.96F, lampGain * 1.00F, lampGain * 1.08F},
            false);
    setMast(2, 1, {lampGain * 0.96F, lampGain * 1.00F, lampGain * 1.08F},
            false);
    setMast(3, 2, {lampGain * 0.96F, lampGain * 1.00F, lampGain * 1.08F},
            false);
    uniforms.skyAmbient = isStorm
                              ? FrameUniforms::Vec4{0.20F, 0.24F, 0.30F, 0.0F}
                              : FrameUniforms::Vec4{0.38F, 0.44F, 0.52F, 0.0F};
    uniforms.groundAmbient = {0.11F, 0.14F, 0.10F, 0.0F};
    uniforms.fog = isStorm ? FrameUniforms::Vec4{0.16F, 0.19F, 0.24F, 0.0022F}
                           : FrameUniforms::Vec4{0.34F, 0.38F, 0.44F,
                                                 0.0014F + snow * 0.0012F};
    uniforms.params[0] = isStorm ? 0.32F : 0.72F;
    uniforms.params[2] = 4.0F;
    uniforms.weather = {0.0F, snow, outLightning, std::max(overcast, 0.82F)};
    return;
  }

  if (tod == MatchTimeOfDay::AFTERNOON)
  {
    const Vec3 toSun =
        RenderMath::normalize({.x = -0.44F, .y = -0.52F, .z = 0.72F});
    uniforms.lightPosition[0] = {toSun.x, toSun.y, toSun.z, 0.0F};
    const float clearMul = 1.0F - overcast * 0.45F;
    uniforms.lightColor[0] = {3.45F * clearMul, 3.20F * clearMul,
                              2.82F * clearMul, 1.0F};
    uniforms.skyAmbient = {0.37F + snow * 0.19F, 0.50F + snow * 0.18F,
                           0.74F + snow * 0.16F, 0.0F};
    uniforms.groundAmbient = {0.14F + snow * 0.18F, 0.18F + snow * 0.16F,
                              0.10F + snow * 0.20F, 0.0F};
    uniforms.fog = {0.50F + snow * 0.16F, 0.62F + snow * 0.10F,
                    0.78F + snow * 0.06F,
                    0.0007F + rain * 0.0009F + snow * 0.0015F};
    uniforms.params[0] = 1.0F;
    uniforms.params[2] = 1.0F;
    // Wide orthographic frustum covers the whole two-tier stadium without
    // clipping.
    uniforms.lightViewProjection[0] =
        (orthographic(108.0F, 88.0F, 45.0F, 365.0F) *
         RenderMath::lookAt(PITCH_CENTRE + toSun * 210.0F, PITCH_CENTRE, UP))
            .m;
    uniforms.weather = {0.0F, snow, outLightning, overcast};
    return;
  }

  // Floodlit night match (keep snow nights moody & genuinely nocturnal).
  for (std::size_t light = 0; light < MAX_LIGHTS; ++light)
  {
    setMast(light, light, {0.96F, 1.00F, 1.08F}, true);
  }
  uniforms.skyAmbient = {0.11F + snow * 0.025F, 0.14F + snow * 0.030F,
                         0.21F + snow * 0.040F, 0.0F};
  uniforms.groundAmbient = {0.05F + snow * 0.025F, 0.08F + snow * 0.025F,
                            0.04F + snow * 0.035F, 0.0F};
  uniforms.fog = {0.026F + snow * 0.024F, 0.036F + snow * 0.030F,
                  0.060F + snow * 0.042F,
                  0.0011F + rain * 0.0011F + snow * 0.0014F};
  uniforms.params[0] = 0.0F;
  uniforms.params[2] = static_cast<float>(MAX_LIGHTS);
  uniforms.weather = {0.0F, snow, outLightning, overcast};
}

/** The fog colour as packLight() in frame.glsl stores it. */
std::array<float, 3> packedFog(const FrameUniforms& uniforms)
{
  const auto& fog = uniforms.fog;
  const float scale = 1.0F / (1.0F + std::max({fog[0], fog[1], fog[2]}));
  return {fog[0] * scale, fog[1] * scale, fog[2] * scale};
}

class Painter final : public IMatchScenePainter
{
 public:
  Painter(SDL_Renderer* sdlRenderer, SDL_GPUDevice* device,
          const MatchGraphics& graphics)
      : renderer(sdlRenderer),
        context(device, graphics),
        pace(graphics.steadyFps)
  {
    const char* profEnv = std::getenv("FM_GPU_PROFILE");
    profileMode = profEnv != nullptr ? std::atoi(profEnv) : 0;
    const char* nativeEnv = std::getenv("FM_GPU_NATIVE_RES");
    nativeResolution = nativeEnv != nullptr && std::atoi(nativeEnv) != 0;
    // Front-to-back opaque ordering exploits hardware Early-Z across every GPU:
    // players -> opaque stadium bowl -> crowd -> pitch (skips grass hidden
    // behind stands & players) -> sky dome last (z = 1.0).
    passes.push_back(makeFigurePass());
    passes.push_back(makeStadiumPass());
    passes.push_back(makeCrowdPass());
    passes.push_back(makePitchPass());
    passes.push_back(makeSkyPass());
    post = makePostProcess();
    if (SDL_GetNumberProperty(SDL_GetRendererProperties(renderer),
                              SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER,
                              SDL_COLORSPACE_SRGB) ==
        SDL_COLORSPACE_SRGB_LINEAR)
    {
      context.showInHdr();
    }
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
    SDL_ReleaseGPUTexture(context.device(), staticSunShadow);
    SDL_ReleaseGPUTexture(context.device(), shadowMaps);
    SDL_ReleaseGPUSampler(context.device(), shadowSampler);
  }

  bool create()
  {
    if (!context.hasShaders())
    {
      return false;
    }
    const SDL_GPUTextureFormat shadowFmt = context.shadowDepthFormat();
    const std::uint32_t shSize = context.shadowSize();
    constexpr SDL_GPUTextureUsageFlags SHADOW_USAGE =
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET |
        SDL_GPU_TEXTUREUSAGE_SAMPLER;
    shadowMaps = context.target(shadowFmt, shSize, shSize, SHADOW_USAGE,
                                SDL_GPU_SAMPLECOUNT_1, MAX_LIGHTS);
    staticSunShadow = context.target(shadowFmt, shSize, shSize, SHADOW_USAGE,
                                     SDL_GPU_SAMPLECOUNT_1, 1);
    shadowSampler =
        context.sampler(SDL_GPU_FILTER_LINEAR,
                        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, false, true);
    return shadowMaps != nullptr && staticSunShadow != nullptr &&
           shadowSampler != nullptr &&
           std::ranges::all_of(passes, [this](const auto& pass)
                               { return pass->create(context); }) &&
           post->create(context);
  }

  bool paint(const MatchWorld& scene, const MatchViewport& viewport,
             ImDrawList& drawList) override
  {
    const ImVec2 density = ImGui::GetIO().DisplayFramebufferScale;
    auto targetW = static_cast<std::uint32_t>(
        std::max(viewport.width * std::max(density.x, 1.0F), 16.0F));
    auto targetH = static_cast<std::uint32_t>(
        std::max(viewport.height * std::max(density.y, 1.0F), 16.0F));
    // Every pixel of the display up to 2880x1800: a smaller picture stretched
    // over a HiDPI screen shows its pixels. Beyond that (4K) it is scaled;
    // FM_GPU_NATIVE_RES=1 lifts the cap.
    constexpr double MAX_RENDER_PIXELS = 2880.0 * 1800.0;
    const double pixels = static_cast<double>(targetW) * targetH;
    if (!nativeResolution && pixels > MAX_RENDER_PIXELS)
    {
      const double scale = std::sqrt(MAX_RENDER_PIXELS / pixels);
      targetW = std::max(
          16U, static_cast<std::uint32_t>(std::lround(targetW * scale)));
      targetH = std::max(
          16U, static_cast<std::uint32_t>(std::lround(targetH * scale)));
    }
    const std::uint32_t screenW = targetW;
    const std::uint32_t screenH = targetH;
    const float share =
        std::clamp(context.graphics().renderScale * paceShare(), 0.4F, 1.0F);
    targetW = std::max(16U, static_cast<std::uint32_t>(std::lround(
                                static_cast<float>(targetW) * share)));
    targetH = std::max(16U, static_cast<std::uint32_t>(std::lround(
                                static_cast<float>(targetH) * share)));
    // Building the picture over time costs by the pixel shown. On a dense
    // screen fewer than all look the same, but never fewer than are drawn at
    // the size chosen, whatever the pace.
    std::uint32_t fullW = screenW;
    std::uint32_t fullH = screenH;
    constexpr double DENSE_PIXELS = 2304.0 * 1440.0;
    const double screenPixels = static_cast<double>(screenW) * screenH;
    if (context.temporal() && !nativeResolution && screenPixels > DENSE_PIXELS)
    {
      const double shrink = std::clamp(
          std::sqrt(DENSE_PIXELS / screenPixels),
          std::clamp(static_cast<double>(context.graphics().renderScale), 0.4,
                     1.0),
          1.0);
      fullW = static_cast<std::uint32_t>(std::lround(screenW * shrink));
      fullH = static_cast<std::uint32_t>(std::lround(screenH * shrink));
    }
    if (!prepareTargets(targetW, targetH, fullW, fullH))
    {
      return false;
    }
    FrameUniforms uniforms = uniformsOf(scene);
    if (context.temporal()) relateToLast(scene, uniforms);
    if (profileMode > 0)
    {
      paintProfiled(scene, uniforms);
    }
    else
    {
      SDL_GPUCommandBuffer* commands =
          SDL_AcquireGPUCommandBuffer(context.device());
      if (commands == nullptr)
      {
        return false;
      }
      const Frame frame{
          .context = context,
          .scene = scene,
          .uniforms = uniforms,
          .commands = commands,
          .shadowMap = {.texture = shadowMaps, .sampler = shadowSampler},
          .width = width,
          .height = height,
          .shownWidth = shownWidth,
          .shownHeight = shownHeight,
          .headroom = headroom(),
          .temporal = context.temporal() ? &temporal : nullptr,
          .depth = depthBuffer,
          .motion = motion,
          .steadyView = steadyView};
      SDL_PushGPUVertexUniformData(commands, 0, &uniforms, sizeof(uniforms));
      SDL_PushGPUFragmentUniformData(commands, 0, &uniforms, sizeof(uniforms));

      SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
      for (const auto& pass : passes)
      {
        pass->upload(frame, copy);
      }
      const bool copiedSunShadow = tryCopyStaticSunShadow(frame, copy);
      SDL_EndGPUCopyPass(copy);
      drawShadowMaps(frame, copiedSunShadow);
      drawPicture(frame);
      post->run(frame, resolved, output);
      SDL_SubmitGPUCommandBuffer(commands);
    }

    drawList.AddImage(
        reinterpret_cast<ImTextureID>(shown), {viewport.x, viewport.y},
        {viewport.x + viewport.width, viewport.y + viewport.height});
    return true;
  }

 private:
  /** How much of the wanted size keeps the match smooth at the moment. */
  float paceShare()
  {
    if (!context.temporal() || context.graphics().steadyFps <= 0.0F)
    {
      return 1.0F;
    }
    const Uint64 now = SDL_GetTicksNS();
    const Uint64 passed = lastPaint == 0U ? 0U : now - lastPaint;
    lastPaint = now;
    const float share = pace.next(static_cast<float>(passed) * 1e-9F);
    if (share != lastShare)
    {
      Logger::debug("GPU match view: drawing " +
                    std::to_string(std::lround(share * 100.0F)) +
                    "% of the wanted size");
      lastShare = share;
    }
    return share;
  }

  /** How much brighter than paper white the screen can go now. */
  float headroom() const
  {
    if (context.outputFormat() == OUTPUT_FORMAT) return 1.0F;
    if (const char* forced = std::getenv("FM_GPU_HDR_HEADROOM");
        forced != nullptr)
    {
      return std::clamp(std::strtof(forced, nullptr), 1.0F, 16.0F);
    }
    return SDL_GetFloatProperty(SDL_GetRendererProperties(renderer),
                                SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT, 1.0F);
  }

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
    float lightning = 0.0F;
    setLights(uniforms, scene, lightning);
    uniforms.params[1] = scene.wetness;
    uniforms.params[3] = scene.rain;
    const auto w = static_cast<float>(width);
    const auto h = static_cast<float>(height);
    uniforms.viewport = {w, h, 1.0F / w, 1.0F / h};
    uniforms.quality = {context.graphics().turfRelief, 0.0F, 1.0F, 0.0F};
    // Lamps the settings leave without a shadow still give their light.
    if (uniforms.lightPosition[0][3] > 0.5F)
    {
      for (std::size_t lamp = 0; lamp < MAX_LIGHTS; ++lamp)
      {
        if (static_cast<int>(lamp) >= context.graphics().shadowLamps)
        {
          uniforms.lightColor[lamp][3] = 0.0F;
        }
      }
    }
    return uniforms;
  }

  /** Shifts this frame by part of a pixel and works out where things were in
   * the last one. */
  void relateToLast(const MatchWorld& scene, FrameUniforms& uniforms)
  {
    const Mat4 steady{uniforms.viewProjection};
    const Vec3 forward = scene.projection.forward;
    constexpr float CUT_METRES = 4.0F;
    constexpr float CUT_TURN = 0.95F;
    const bool cut = !haveLast ||
                     RenderMath::length(scene.eye - lastEye) > CUT_METRES ||
                     RenderMath::dot(forward, lastForward) < CUT_TURN ||
                     scene.geometryRevision != lastRevision;
    temporal = {};
    temporal.before = cut ? steady.m : lastView;
    // Halton points spread evenly over the pixel; the smaller the picture,
    // the more of them it takes to fill the screen.
    const auto halton = [](std::uint32_t index, std::uint32_t base)
    {
      float result = 0.0F;
      float part = 1.0F;
      for (; index > 0U; index /= base)
      {
        part /= static_cast<float>(base);
        result += part * static_cast<float>(index % base);
      }
      return result;
    };
    const float grow =
        static_cast<float>(shownWidth) / static_cast<float>(width);
    const auto points =
        static_cast<std::uint32_t>(std::lround(8.0F * grow * grow));
    ++frameNumber;
    const std::uint32_t point = 1U + (frameNumber % std::max(points, 8U));
    const float jx = halton(point, 2) - 0.5F;
    const float jy = halton(point, 3) - 0.5F;
    temporal.jitter = {jx, jy, cut ? 1.0F : 0.0F, 0.0F};
    const auto fullW = static_cast<float>(shownWidth);
    const auto fullH = static_cast<float>(shownHeight);
    temporal.shown = {fullW, fullH, 1.0F / fullW, 1.0F / fullH};
    Mat4 shifted = steady;
    for (std::size_t column = 0; column < 4; ++column)
    {
      shifted.m[column] +=
          steady.m[12U + column] * 2.0F * jx / static_cast<float>(width);
      shifted.m[4U + column] -=
          steady.m[12U + column] * 2.0F * jy / static_cast<float>(height);
    }
    uniforms.viewProjection = shifted.m;
    uniforms.inverseViewProjection = inverse(shifted).m;
    uniforms.quality[1] = static_cast<float>(1U + (frameNumber % 1024U));
    uniforms.quality[2] = 1.0F / grow;

    haveLast = true;
    steadyView = steady.m;
    lastView = steady.m;
    lastEye = scene.eye;
    lastForward = forward;
    lastRevision = scene.geometryRevision;
  }

  bool tryCopyStaticSunShadow(const Frame& frame, SDL_GPUCopyPass* copy) const
  {
    const bool hasSun = frame.uniforms.lightPosition[0][3] < 0.5F;
    if (!hasSun || frame.uniforms.lightColor[0][3] < 0.5F)
    {
      return false;
    }
    const auto& sunVp = frame.uniforms.lightViewProjection[0];
    if (!staticSunValid || cachedSunRevision != frame.scene.geometryRevision ||
        cachedSunMatrix != sunVp)
    {
      return false;
    }
    SDL_GPUTextureLocation src{};
    src.texture = staticSunShadow;
    SDL_GPUTextureLocation dst{};
    dst.texture = shadowMaps;
    SDL_CopyGPUTextureToTexture(copy, &src, &dst, context.shadowSize(),
                                context.shadowSize(), 1, false);
    return true;
  }

  void drawShadowMaps(const Frame& frame, bool sunAlreadyCopied = false)
  {
    const auto lights = static_cast<std::uint32_t>(frame.uniforms.params[2]);
    const bool hasSun = frame.uniforms.lightPosition[0][3] < 0.5F;

    // Bake static stadium sun shadows once per geometry revision / sun angle;
    // subsequent frames DMA-copy in the main copy pass (zero extra pass).
    if (hasSun && frame.uniforms.lightColor[0][3] > 0.5F && !sunAlreadyCopied)
    {
      const auto& sunVp = frame.uniforms.lightViewProjection[0];
      const bool needsBake =
          !staticSunValid ||
          cachedSunRevision != frame.scene.geometryRevision ||
          cachedSunMatrix != sunVp;
      if (needsBake)
      {
        const ShadowUniforms which{.light = 0, .pad = {}};
        SDL_PushGPUVertexUniformData(frame.commands, 1, &which, sizeof(which));
        SDL_GPUDepthStencilTargetInfo bakeDepth{};
        bakeDepth.texture = staticSunShadow;
        bakeDepth.clear_depth = 1.0F;
        bakeDepth.load_op = SDL_GPU_LOADOP_CLEAR;
        bakeDepth.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass* bakePass =
            SDL_BeginGPURenderPass(frame.commands, nullptr, 0, &bakeDepth);
        for (const auto& pass : passes)
        {
          pass->drawStaticShadow(frame, bakePass);
        }
        SDL_EndGPURenderPass(bakePass);
        staticSunValid = true;
        cachedSunRevision = frame.scene.geometryRevision;
        cachedSunMatrix = sunVp;
      }

      SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(frame.commands);
      SDL_GPUTextureLocation src{};
      src.texture = staticSunShadow;
      SDL_GPUTextureLocation dst{};
      dst.texture = shadowMaps;
      SDL_CopyGPUTextureToTexture(copyPass, &src, &dst, context.shadowSize(),
                                  context.shadowSize(), 1, false);
      SDL_EndGPUCopyPass(copyPass);
    }

    for (std::uint32_t light = 0; light < lights; ++light)
    {
      if (frame.uniforms.lightColor[light][3] < 0.5F)
      {
        continue;
      }
      const ShadowUniforms which{.light = light, .pad = {}};
      SDL_PushGPUVertexUniformData(frame.commands, 1, &which, sizeof(which));
      SDL_GPUDepthStencilTargetInfo depth{};
      depth.texture = shadowMaps;
      depth.layer = static_cast<Uint8>(light);
      depth.clear_depth = 1.0F;
      depth.load_op =
          (hasSun && light == 0U) ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_CLEAR;
      depth.store_op = SDL_GPU_STOREOP_STORE;
      SDL_GPURenderPass* target =
          SDL_BeginGPURenderPass(frame.commands, nullptr, 0, &depth);
      for (const auto& pass : passes)
      {
        pass->drawDynamicShadow(frame, target);
      }
      SDL_EndGPURenderPass(target);
    }
  }

  void drawPicture(const Frame& frame)
  {
    const std::array<float, 3> packed = packedFog(frame.uniforms);
    SDL_GPUColorTargetInfo target{};
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    // Alpha is depth: nothing drawn is far away.
    target.clear_color = {
        .r = packed[0], .g = packed[1], .b = packed[2], .a = 1000.0F};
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
    depthTarget.store_op =
        context.temporal() ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_DONT_CARE;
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
    drawMotion(frame);
  }

  void drawMotion(const Frame& frame) const
  {
    if (motion == nullptr) return;
    SDL_GPUColorTargetInfo target{};
    target.texture = motion;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    // Where nothing moves on its own; no real step is that long.
    target.clear_color = {.r = -10.0F, .g = 0.0F, .b = 0.0F, .a = 0.0F};
    SDL_GPUDepthStencilTargetInfo depth{};
    depth.texture = depthBuffer;
    depth.load_op = SDL_GPU_LOADOP_LOAD;
    depth.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* pass =
        SDL_BeginGPURenderPass(frame.commands, &target, 1, &depth);
    for (const auto& layer : passes)
    {
      layer->drawMotion(frame, pass);
    }
    SDL_EndGPURenderPass(pass);
  }

  bool prepareTargets(std::uint32_t newWidth, std::uint32_t newHeight,
                      std::uint32_t fullWidth, std::uint32_t fullHeight)
  {
    if (shown != nullptr && newWidth == width && newHeight == height &&
        fullWidth == shownWidth && fullHeight == shownHeight)
    {
      return true;
    }
    // Another size of the drawn picture alone goes on with what is shown.
    const bool sameScreen = shown != nullptr && fullWidth == shownWidth &&
                            fullHeight == shownHeight;
    if (sameScreen)
    {
      // Letting textures go in the middle of a match can spoil a frame (the
      // memory of others is moved), so every size used keeps its own.
      keptDrawn.push_back(
          {width, height, multisampled, resolved, depthBuffer, motion});
      multisampled = resolved = depthBuffer = motion = nullptr;
      const auto kept = std::ranges::find_if(
          keptDrawn, [&](const Drawn& set)
          { return set.width == newWidth && set.height == newHeight; });
      if (kept != keptDrawn.end())
      {
        width = newWidth;
        height = newHeight;
        multisampled = kept->multisampled;
        resolved = kept->resolved;
        depthBuffer = kept->depth;
        motion = kept->motion;
        keptDrawn.erase(kept);
        return true;
      }
    }
    else
    {
      releaseTargets();
      haveLast = false;
    }
    width = newWidth;
    height = newHeight;
    shownWidth = fullWidth;
    shownHeight = fullHeight;
    constexpr SDL_GPUTextureUsageFlags DRAWN_AND_READ =
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    const SDL_GPUTextureFormat hdrFmt = context.hdrFormat();
    if (context.samples() != SDL_GPU_SAMPLECOUNT_1)
    {
      multisampled =
          context.target(hdrFmt, width, height,
                         SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, context.samples());
    }
    resolved = context.target(hdrFmt, width, height, DRAWN_AND_READ);
    depthBuffer = context.target(
        DEPTH_FORMAT, width, height,
        context.temporal() ? SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET |
                                 SDL_GPU_TEXTUREUSAGE_SAMPLER
                           : SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        context.samples());
    if (!sameScreen)
    {
      output = context.target(context.outputFormat(), shownWidth, shownHeight,
                              DRAWN_AND_READ);
    }
    if (context.temporal())
    {
      motion = context.target(MOTION_FORMAT, width, height, DRAWN_AND_READ);
      if (motion == nullptr) return false;
    }
    if (resolved == nullptr || depthBuffer == nullptr || output == nullptr)
    {
      return false;
    }
    if (sameScreen) return true;
    const SDL_PropertiesID props = SDL_CreateProperties();
    const bool hdr = context.outputFormat() != OUTPUT_FORMAT;
    SDL_SetNumberProperty(
        props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER,
        hdr ? SDL_PIXELFORMAT_RGBA64_FLOAT : SDL_PIXELFORMAT_RGBA32);
    SDL_SetNumberProperty(
        props, SDL_PROP_TEXTURE_CREATE_COLORSPACE_NUMBER,
        hdr ? SDL_COLORSPACE_SRGB_LINEAR : SDL_COLORSPACE_SRGB);
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER,
                          SDL_TEXTUREACCESS_STATIC);
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER,
                          static_cast<Sint64>(shownWidth));
    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER,
                          static_cast<Sint64>(shownHeight));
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
    if (output != nullptr)
    {
      SDL_ReleaseGPUTexture(context.device(), output);
      output = nullptr;
    }
    releaseDrawn();
  }

  /** The textures one size of the drawn picture needs. */
  struct Drawn
  {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    SDL_GPUTexture* multisampled = nullptr;
    SDL_GPUTexture* resolved = nullptr;
    SDL_GPUTexture* depth = nullptr;
    SDL_GPUTexture* motion = nullptr;
  };

  void releaseDrawn()
  {
    keptDrawn.push_back(
        {width, height, multisampled, resolved, depthBuffer, motion});
    multisampled = resolved = depthBuffer = motion = nullptr;
    for (const Drawn& set : keptDrawn)
    {
      for (SDL_GPUTexture* texture :
           {set.multisampled, set.resolved, set.depth, set.motion})
      {
        if (texture != nullptr)
        {
          SDL_ReleaseGPUTexture(context.device(), texture);
        }
      }
    }
    keptDrawn.clear();
  }

  void paintProfiled(const MatchWorld& scene, const FrameUniforms& uniforms)
  {
    const auto runTimed = [&](auto&& fn) -> double
    {
      SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(context.device());
      const Frame frame{
          .context = context,
          .scene = scene,
          .uniforms = uniforms,
          .commands = cmd,
          .shadowMap = {.texture = shadowMaps, .sampler = shadowSampler},
          .width = width,
          .height = height,
          .shownWidth = shownWidth,
          .shownHeight = shownHeight,
          .headroom = headroom(),
          .temporal = context.temporal() ? &temporal : nullptr,
          .depth = depthBuffer,
          .motion = motion,
          .steadyView = steadyView};
      SDL_PushGPUVertexUniformData(cmd, 0, &uniforms, sizeof(uniforms));
      SDL_PushGPUFragmentUniformData(cmd, 0, &uniforms, sizeof(uniforms));
      const auto t0 = std::chrono::steady_clock::now();
      fn(frame);
      SDL_SubmitGPUCommandBuffer(cmd);
      SDL_WaitForGPUIdle(context.device());
      const std::chrono::duration<double, std::milli> dt =
          std::chrono::steady_clock::now() - t0;
      return dt.count();
    };

    const double tUpload = runTimed(
        [&](const Frame& f)
        {
          SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(f.commands);
          for (const auto& p : passes) p->upload(f, copy);
          SDL_EndGPUCopyPass(copy);
        });
    const double tShadows =
        runTimed([&](const Frame& f) { drawShadowMaps(f); });
    double tPicture = 0.0;
    if (profileMode >= 2)
    {
      // Measure each pass individually with LOADOP_LOAD to preserve Early-Z!
      for (std::size_t idx = 0; idx < passes.size(); ++idx)
      {
        const bool first = (idx == 0U);
        const bool last = (idx + 1U == passes.size());
        const double dt = runTimed(
            [&](const Frame& f)
            {
              const std::array<float, 3> packed = packedFog(f.uniforms);
              SDL_GPUColorTargetInfo target{};
              target.load_op =
                  first ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
              target.clear_color = {
                  .r = packed[0], .g = packed[1], .b = packed[2], .a = 1000.0F};
              if (context.samples() == SDL_GPU_SAMPLECOUNT_1)
              {
                target.texture = resolved;
                target.store_op = SDL_GPU_STOREOP_STORE;
              }
              else
              {
                target.texture = multisampled;
                target.resolve_texture = last ? resolved : nullptr;
                target.store_op = last ? SDL_GPU_STOREOP_RESOLVE_AND_STORE
                                       : SDL_GPU_STOREOP_STORE;
              }
              SDL_GPUDepthStencilTargetInfo depthTarget{};
              depthTarget.texture = depthBuffer;
              depthTarget.clear_depth = 1.0F;
              depthTarget.load_op =
                  first ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
              depthTarget.store_op = SDL_GPU_STOREOP_STORE;
              SDL_GPURenderPass* pass =
                  SDL_BeginGPURenderPass(f.commands, &target, 1, &depthTarget);
              passes[idx]->drawOpaque(f, pass);
              if (last)
              {
                for (const auto& layer : passes)
                {
                  layer->drawTransparent(f, pass);
                }
              }
              SDL_EndGPURenderPass(pass);
              if (last) drawMotion(f);
            });
        profPasses[idx] += dt;
        tPicture += dt;
      }
    }
    else
    {
      tPicture = runTimed([&](const Frame& f) { drawPicture(f); });
    }
    const double tPost =
        runTimed([&](const Frame& f) { post->run(f, resolved, output); });

    profAccum[0] += tUpload;
    profAccum[1] += tShadows;
    profAccum[2] += tPicture;
    profAccum[3] += tPost;
    ++profFrames;
    if (profFrames == 30)
    {
      std::cout << "[GPU PROFILE avg 30f] upload=" << profAccum[0] / 30.0
                << "ms shadows=" << profAccum[1] / 30.0
                << "ms picture=" << profAccum[2] / 30.0
                << "ms post=" << profAccum[3] / 30.0 << "ms sum="
                << (profAccum[0] + profAccum[1] + profAccum[2] + profAccum[3]) /
                       30.0
                << "ms\n";
      if (profileMode >= 2)
      {
        std::cout << "  passes: fig=" << profPasses[0] / 30.0
                  << "ms stad=" << profPasses[1] / 30.0
                  << "ms crowd=" << profPasses[2] / 30.0
                  << "ms pitch=" << profPasses[3] / 30.0
                  << "ms sky+trans=" << profPasses[4] / 30.0 << "ms\n";
        profPasses = {};
      }
      profAccum = {};
      profFrames = 0;
    }
  }

  SDL_Renderer* renderer;
  Context context;
  FramePace pace;
  Uint64 lastPaint = 0;
  float lastShare = 1.0F;
  int profileMode = 0;
  bool nativeResolution = false;
  std::array<double, 4> profAccum{};
  std::array<double, 5> profPasses{};
  int profFrames = 0;
  std::vector<std::unique_ptr<Pass>> passes;
  std::unique_ptr<PostProcess> post;
  SDL_GPUTexture* shadowMaps = nullptr;
  SDL_GPUTexture* staticSunShadow = nullptr;
  SDL_GPUSampler* shadowSampler = nullptr;
  bool staticSunValid = false;
  std::uint32_t cachedSunRevision = 0xFFFFFFFFU;
  FrameUniforms::Mat4 cachedSunMatrix{};
  SDL_GPUTexture* multisampled = nullptr;
  SDL_GPUTexture* resolved = nullptr;
  SDL_GPUTexture* depthBuffer = nullptr;
  SDL_GPUTexture* output = nullptr;
  /** `output` as a texture of the SDL renderer. */
  SDL_Texture* shown = nullptr;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::uint32_t shownWidth = 0;
  std::uint32_t shownHeight = 0;

  TemporalUniforms temporal;
  bool haveLast = false;
  std::uint32_t frameNumber = 0;
  FrameUniforms::Mat4 lastView{};
  Vec3 lastEye;
  Vec3 lastForward;
  std::uint32_t lastRevision = 0;
  FrameUniforms::Mat4 steadyView{};
  SDL_GPUTexture* motion = nullptr;
  /** Of the other sizes used on this screen. */
  std::vector<Drawn> keptDrawn;
};
}  // namespace
}  // namespace MatchGpu

MatchGraphics MatchGraphics::of(Detail detail, float renderScale)
{
  MatchGraphics graphics;
  if (detail == Detail::MEDIUM)
  {
    // Piecing the picture together costs more than these levels save by it.
    graphics = {.temporal = false,
                .edgeSamples = 2,
                .shadowSize = 1024,
                .shadowLamps = 2,
                .grassBlades = 200.0F,
                .figureDetail = 0.75F};
  }
  else if (detail == Detail::LOW)
  {
    graphics = {.temporal = false,
                .edgeSamples = 1,
                .shadowSize = 1024,
                .shadowLamps = 1,
                .grassBlades = 0.0F,
                .turfRelief = 0.0F,
                .figureDetail = 0.4F};
  }
  graphics.renderScale = std::clamp(renderScale, 0.5F, 1.0F);
  return graphics;
}

SDL_Renderer* makeGpuMatchRenderer(SDL_Window* window, bool hdr)
{
  return MatchGpu::makeRenderer(window, hdr);
}

std::unique_ptr<IMatchScenePainter> makeGpuMatchPainter(
    SDL_Renderer* renderer, const MatchGraphics& graphics)
{
  SDL_GPUDevice* device =
      renderer != nullptr ? SDL_GetGPURendererDevice(renderer) : nullptr;
  if (device == nullptr)
  {
    return nullptr;
  }
  auto painter =
      std::make_unique<MatchGpu::Painter>(renderer, device, graphics);
  if (!painter->create())
  {
    return nullptr;
  }
  Logger::info("GPU match view ready");
  return painter;
}
