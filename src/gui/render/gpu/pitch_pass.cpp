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
#include <vector>

#include "gui/render/gpu/gpu_passes.h"

namespace MatchGpu
{
namespace
{
/** Tunable pitch look (linear colours and strengths; ready for style files). */
struct PitchStyle
{
  // Natural European ryegrass palette (rich olive-emerald, less neon).
  std::array<float, 4> grassDark{0.037F, 0.074F, 0.014F, 1.0F};
  std::array<float, 4> grassLight{0.056F, 0.104F, 0.020F, 1.0F};
  std::array<float, 4> surroundGrass{0.028F, 0.058F, 0.012F, 1.0F};
  std::array<float, 4> trackColor{0.022F, 0.026F, 0.032F, 1.0F};
  std::array<float, 4> wearSoil{0.048F, 0.034F, 0.015F, 1.0F};
  std::array<float, 4> wearStraw{0.082F, 0.072F, 0.024F, 1.0F};
  std::array<float, 4> chalkColor{0.78F, 0.80F, 0.77F, 1.0F};
  /** x: cross-stripe strength, y: view anisotropy, z: blade normal strength,
   * w: wear strength. */
  std::array<float, 4> detail{0.24F, 0.26F, 0.50F, 0.92F};
  /** x: dry roughness, y: wet roughness, z: dry spec, w: wet spec. */
  std::array<float, 4> surface{0.86F, 0.22F, 0.024F, 0.056F};
};

constexpr PitchStyle DEFAULT_STYLE{};
constexpr std::uint32_t DETAIL_SIZE = 512;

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

/** Bakes a seamless turf detail map (RG normal XY, B blade height/AO, A macro
 * clump) so the fragment shader needs zero expensive procedural fbm loops. */
std::vector<std::byte> bakeGrassDetail()
{
  std::vector<float> height(static_cast<std::size_t>(DETAIL_SIZE) *
                            DETAIL_SIZE);
  std::vector<float> clump(height.size());
  for (std::uint32_t y = 0; y < DETAIL_SIZE; ++y)
  {
    const float v = static_cast<float>(y) / static_cast<float>(DETAIL_SIZE);
    for (std::uint32_t x = 0; x < DETAIL_SIZE; ++x)
    {
      const float u = static_cast<float>(x) / static_cast<float>(DETAIL_SIZE);
      const float coarse = tileNoise(u, v, 6U, 11U);
      const float mid = tileNoise(u, v, 20U, 23U);
      const float tuft = tileNoise(u, v, 64U, 41U);
      // Directional blade streaks + crisp micro-tufts for believable close
      // turf.
      const float streak =
          (0.60F * unitHash(x, y / 3U, 97U)) + (0.40F * unitHash(x, y, 73U));
      const float sharpBlade = streak * streak;
      const std::size_t idx = (static_cast<std::size_t>(y) * DETAIL_SIZE) + x;
      height[idx] = (coarse * 0.14F) + (mid * 0.22F) + (tuft * 0.24F) +
                    (sharpBlade * 0.40F);
      clump[idx] = (coarse * 0.58F) + (mid * 0.30F) + (tuft * 0.12F);
    }
  }
  std::vector<std::byte> rgba(height.size() * 4U);
  const auto sampleH = [&](int x, int y)
  {
    const auto wx = static_cast<std::uint32_t>(
        (x + static_cast<int>(DETAIL_SIZE)) % static_cast<int>(DETAIL_SIZE));
    const auto wy = static_cast<std::uint32_t>(
        (y + static_cast<int>(DETAIL_SIZE)) % static_cast<int>(DETAIL_SIZE));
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
      const float dx = (sampleH(ix + 1, iy) - sampleH(ix - 1, iy)) * 3.0F;
      const float dy = (sampleH(ix, iy + 1) - sampleH(ix, iy - 1)) * 3.0F;
      const std::size_t idx = (static_cast<std::size_t>(y) * DETAIL_SIZE) + x;
      rgba[(idx * 4U) + 0U] = toByte(0.5F - (dx * 0.5F));
      rgba[(idx * 4U) + 1U] = toByte(0.5F - (dy * 0.5F));
      rgba[(idx * 4U) + 2U] = toByte(height[idx]);
      rgba[(idx * 4U) + 3U] = toByte(clump[idx]);
    }
  }
  return rgba;
}

/** The ground: realistic mowed turf, markings, wear, surround and wetness. */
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
