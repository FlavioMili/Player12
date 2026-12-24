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
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

#include "gui/render/gpu/gpu_passes.h"

namespace MatchGpu
{
namespace
{
/** Tunable pitch look (linear colours and strengths; ready for style files). */
struct PitchStyle
{
  // Authentic broadcast European stadium emerald ryegrass (rich vibrant green
  // without chartreuse yellow OR milky mint-blue cast at broadcast distance).
  std::array<float, 4> grassDark{0.0185F, 0.0590F, 0.0110F, 1.0F};
  std::array<float, 4> grassLight{0.0320F, 0.0870F, 0.0155F, 1.0F};
  std::array<float, 4> surroundGrass{0.0145F, 0.0460F, 0.0100F, 1.0F};
  std::array<float, 4> trackColor{0.017F, 0.021F, 0.027F, 1.0F};
  std::array<float, 4> wearSoil{0.042F, 0.028F, 0.013F, 1.0F};
  std::array<float, 4> wearStraw{0.068F, 0.062F, 0.022F, 1.0F};
  std::array<float, 4> chalkColor{0.82F, 0.84F, 0.81F, 1.0F};
  /** x: cross-stripe strength, y: view anisotropy, z: blade normal strength,
   * w: wear strength. */
  std::array<float, 4> detail{0.18F, 0.25F, 0.78F, 0.96F};
  /** x: dry roughness, y: wet roughness, z: dry spec, w: wet spec. */
  std::array<float, 4> surface{0.85F, 0.19F, 0.026F, 0.062F};
};

constexpr PitchStyle DEFAULT_STYLE{};
constexpr std::uint32_t DETAIL_SIZE = 1024;

std::uint32_t hash2d(std::uint32_t x, std::uint32_t y, std::uint32_t seed)
{
  std::uint32_t h = (x * 374761393U) ^ (y * 668265263U) ^ (seed * 2246822519U);
  h = (h ^ (h >> 13U)) * 1274126177U;
  return h ^ (h >> 16U);
}

float unitHash(std::uint32_t x, std::uint32_t y, std::uint32_t seed)
{
  return static_cast<float>(hash2d(x, y, seed) & 0xFFFFU) / 65535.0F;
}

float tileNoise(float u, float v, std::uint32_t period, std::uint32_t seed)
{
  const float x = u * static_cast<float>(period);
  const float y = v * static_cast<float>(period);
  const float fx = std::floor(x);
  const float fy = std::floor(y);
  const auto x0 = static_cast<std::uint32_t>(static_cast<int>(fx)) % period;
  const auto y0 = static_cast<std::uint32_t>(static_cast<int>(fy)) % period;
  const std::uint32_t x1 = (x0 + 1U) % period;
  const std::uint32_t y1 = (y0 + 1U) % period;
  const float tx = x - fx;
  const float ty = y - fy;
  const float sx = tx * tx * (3.0F - 2.0F * tx);
  const float sy = ty * ty * (3.0F - 2.0F * ty);
  const float a = unitHash(x0, y0, seed);
  const float b = unitHash(x1, y0, seed);
  const float c = unitHash(x0, y1, seed);
  const float d = unitHash(x1, y1, seed);
  return std::lerp(std::lerp(a, b, sx), std::lerp(c, d, sx), sy);
}

/**
 * Bakes a 1024x1024 seamless multi-scale fibrous stadium grass atlas by
 * rasterizing 42,000 real curved, tapered ryegrass blades over organic root
 * shadow soil pockets so both close-up views and broadcast mip levels read as
 * crisp living grass blades instead of flat felt or static noise:
 * R, G = directional grass-blade surface normal XY
 * B    = blade height & deep inter-blade root cavity AO
 * A    = organic multi-scale turf clump / moisture mottling
 */
std::vector<std::byte> bakeGrassDetail()
{
  const std::size_t count = static_cast<std::size_t>(DETAIL_SIZE) * DETAIL_SIZE;
  std::vector<float> height(count, 0.0F);
  std::vector<float> clump(count, 0.0F);

  // 1. Organic root bed & multi-scale turf clump base (carves deep soil shadow
  //    pockets that survive mipmapping cleanly at broadcast distances).
  for (std::uint32_t y = 0; y < DETAIL_SIZE; ++y)
  {
    const float v = static_cast<float>(y) / static_cast<float>(DETAIL_SIZE);
    for (std::uint32_t x = 0; x < DETAIL_SIZE; ++x)
    {
      const float u = static_cast<float>(x) / static_cast<float>(DETAIL_SIZE);
      const float coarse = tileNoise(u, v, 8U, 11U);
      const float mid = tileNoise(u, v, 24U, 23U);
      const float tuft = tileNoise(u, v, 72U, 41U);
      const std::size_t idx = (static_cast<std::size_t>(y) * DETAIL_SIZE) + x;
      height[idx] = 0.05F + (tuft * 0.20F) + (mid * 0.08F);
      clump[idx] = (coarse * 0.50F) + (mid * 0.34F) + (tuft * 0.16F);
    }
  }

  // 2. Rasterize 42,000 layered, slightly curved, tapered individual grass
  //    blades with toroidal wrap-around so tiling is 100% seamless.
  constexpr int N = static_cast<int>(DETAIL_SIZE);
  constexpr std::uint32_t BLADE_COUNT = 42000U;
  const float twoPi = 2.0F * std::numbers::pi_v<float>;
  for (std::uint32_t i = 0; i < BLADE_COUNT; ++i)
  {
    const float bx = unitHash(i, 1U, 101U) * static_cast<float>(N);
    const float by = unitHash(i, 2U, 211U) * static_cast<float>(N);
    // Slight directional bias mixed with full 360-degree organic splay.
    const float angle = unitHash(i, 3U, 307U) * twoPi;
    const float len = 10.0F + unitHash(i, 4U, 409U) * 16.0F;
    const float halfWBase = 1.25F + unitHash(i, 5U, 503U) * 1.35F;
    const float curve = (unitHash(i, 6U, 607U) - 0.5F) * 4.5F;
    const float peakH = 0.62F + unitHash(i, 7U, 709U) * 0.38F;
    const float dx = std::cos(angle);
    const float dy = std::sin(angle);
    const float px = -dy;
    const float py = dx;

    const int steps = static_cast<int>(std::ceil(len));
    for (int s = 0; s <= steps; ++s)
    {
      const float t = static_cast<float>(s) / static_cast<float>(steps);
      // Taper blade width smoothly to a fine sunlit tip.
      const float halfW = halfWBase * (1.0F - t * 0.78F);
      const float bend = curve * t * t;
      const float cx = bx + dx * (t * len) + px * bend;
      const float cy = by + dy * (t * len) + py * bend;
      // Dark root base -> arched bright blade body -> sharp sunlit tip.
      const float hAlong = peakH * (0.20F + 0.80F * std::pow(t, 0.72F));
      const int rad = static_cast<int>(std::ceil(halfW));
      for (int oy = -rad; oy <= rad; ++oy)
      {
        for (int ox = -rad; ox <= rad; ++ox)
        {
          const float ix = std::floor(cx) + static_cast<float>(ox);
          const float iy = std::floor(cy) + static_cast<float>(oy);
          const float distPerp = std::abs((ix - cx) * px + (iy - cy) * py);
          if (distPerp > halfW) continue;
          const float ridge = 1.0F - (distPerp / (halfW + 0.001F));
          const float val = hAlong * (0.68F + 0.32F * ridge);
          const int wx = ((static_cast<int>(ix) % N) + N) % N;
          const int wy = ((static_cast<int>(iy) % N) + N) % N;
          const std::size_t idx = (static_cast<std::size_t>(wy) * DETAIL_SIZE) +
                                  static_cast<std::size_t>(wx);
          if (val > height[idx])
          {
            height[idx] = val;
          }
        }
      }
    }
  }

  std::vector<std::byte> rgba(count * 4U);
  const auto sampleH = [&](int x, int y)
  {
    const auto wx = static_cast<std::uint32_t>((x + N) % N);
    const auto wy = static_cast<std::uint32_t>((y + N) % N);
    return height[(static_cast<std::size_t>(wy) * DETAIL_SIZE) + wx];
  };
  const auto toByte = [](float value)
  {
    return static_cast<std::byte>(
        std::clamp(static_cast<int>(std::lround(value * 255.0F)), 0, 255));
  };
  for (std::uint32_t y = 0; y < DETAIL_SIZE; ++y)
  {
    for (std::uint32_t x = 0; x < DETAIL_SIZE; ++x)
    {
      const int ix = static_cast<int>(x);
      const int iy = static_cast<int>(y);
      const float dx = (sampleH(ix + 1, iy) - sampleH(ix - 1, iy)) * 3.8F;
      const float dy = (sampleH(ix, iy + 1) - sampleH(ix, iy - 1)) * 3.8F;
      const std::size_t idx = (static_cast<std::size_t>(y) * DETAIL_SIZE) + x;
      rgba[(idx * 4U) + 0U] = toByte(0.5F - (dx * 0.5F));
      rgba[(idx * 4U) + 1U] = toByte(0.5F - (dy * 0.5F));
      rgba[(idx * 4U) + 2U] = toByte(height[idx]);
      rgba[(idx * 4U) + 3U] = toByte(clump[idx]);
    }
  }
  return rgba;
}

/** The ground: fibrous 3D-feel mowed turf, organic chalk lines, wear & snow. */
class PitchPass final : public Pass
{
 public:
  bool create(const Context& context) override
  {
    pipeline = context.pipeline(
        {.vertex = "pitch.vert",
         .fragment = "pitch.frag",
         .vertexResources = {},
         .fragmentResources = {.samplers = 2, .uniformBuffers = 2},
         .vertexBuffers = {},
         .vertexAttributes = {},
         .primitive = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP,
         .cull = SDL_GPU_CULLMODE_NONE});
    const std::vector<std::byte> pixels = bakeGrassDetail();
    detailTexture = context.texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                                    DETAIL_SIZE, DETAIL_SIZE, pixels, true);
    detailSampler = context.sampler(
        SDL_GPU_FILTER_LINEAR, SDL_GPU_SAMPLERADDRESSMODE_REPEAT, true, false);
    return pipeline != nullptr && detailTexture != nullptr &&
           detailSampler != nullptr;
  }

  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), pipeline);
    SDL_ReleaseGPUTexture(context.device(), detailTexture);
    SDL_ReleaseGPUSampler(context.device(), detailSampler);
  }

  void drawOpaque(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &style, sizeof(style));
    const std::array<SDL_GPUTextureSamplerBinding, 2> bindings{{
        frame.shadowMap,
        {.texture = detailTexture, .sampler = detailSampler},
    }};
    SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(),
                                static_cast<Uint32>(bindings.size()));
    SDL_DrawGPUPrimitives(pass, 4, 1, 0, 0);
  }

 private:
  PitchStyle style = DEFAULT_STYLE;
  SDL_GPUGraphicsPipeline* pipeline = nullptr;
  SDL_GPUTexture* detailTexture = nullptr;
  SDL_GPUSampler* detailSampler = nullptr;
};
}  // namespace

std::unique_ptr<Pass> makePitchPass() { return std::make_unique<PitchPass>(); }
}  // namespace MatchGpu
