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
  // The calm, rather dark green of a watered pitch on television.
  std::array<float, 4> grassDark{0.0310F, 0.0560F, 0.0125F, 1.0F};
  std::array<float, 4> grassLight{0.0540F, 0.0890F, 0.0185F, 1.0F};
  std::array<float, 4> surroundGrass{0.0290F, 0.0520F, 0.0120F, 1.0F};
  std::array<float, 4> trackColor{0.017F, 0.021F, 0.027F, 1.0F};
  std::array<float, 4> wearSoil{0.042F, 0.028F, 0.013F, 1.0F};
  std::array<float, 4> wearStraw{0.068F, 0.062F, 0.022F, 1.0F};
  std::array<float, 4> chalkColor{0.82F, 0.84F, 0.81F, 1.0F};
  /** x: how much the tone varies over the pitch, y: view anisotropy, z: blade
   * normal strength, w: wear strength. */
  std::array<float, 4> detail{0.13F, 0.08F, 0.70F, 0.80F};
  /** x: dry roughness, y: wet roughness, z: dry spec, w: wet spec. */
  std::array<float, 4> surface{0.85F, 0.19F, 0.026F, 0.062F};
  /** x: tuft slope, y: dark between tufts, z: lean of mown grass,
   * w: light through the blades towards the sun. */
  std::array<float, 4> relief{0.40F, 0.26F, 0.05F, 0.45F};
};

constexpr PitchStyle DEFAULT_STYLE{};
constexpr std::uint32_t DETAIL_SIZE = 1024;
/** The ground map: from MAP_FROM metres outside the corner on, see pitch.frag.
 */
constexpr std::uint32_t MAP_WIDTH = 1170;
constexpr std::uint32_t MAP_HEIGHT = 800;
constexpr float MAP_FROM = -6.0F;
constexpr float MAP_METRES = 0.1F;

/** Mirrors `Blades` in shaders/pitch_blades.vert. */
struct BladeUniforms
{
  /** xy centre, z radius, w cell size (metres). */
  std::array<float, 4> patch{};
  /** x blades per side, y height, z width, w reach from the eye (metres). */
  std::array<float, 4> shape{};
};

constexpr float BLADE_HEIGHT = 0.024F;
constexpr float BLADE_WIDTH = 0.0055F;
/** Blades thinner than this on screen are left to the turf texture. */
constexpr float BLADE_MIN_PIXELS = 0.9F;
/** Closer looks than this are worth growing grass for (metres). */
constexpr float BLADE_MIN_REACH = 3.0F;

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

/**
 * Bakes the tufts a broadcast camera can make out: about 7 m of turf made of
 * 3 to 15 cm clumps, drawn out along the way the mower went.
 * R, G = slope, B = height, A = hue (0 blue-green, 1 straw)
 */
std::vector<std::byte> bakeTurfRelief()
{
  constexpr int N = static_cast<int>(DETAIL_SIZE);
  constexpr std::uint32_t TUFT_COUNT = 52000U;
  const std::size_t count = static_cast<std::size_t>(DETAIL_SIZE) * DETAIL_SIZE;
  std::vector<float> height(count, 0.0F);
  std::vector<float> hue(count, 0.5F);
  const auto wrapped = [](int x, int y)
  {
    return (static_cast<std::size_t>((y + N) % N) * DETAIL_SIZE) +
           static_cast<std::size_t>((x + N) % N);
  };
  for (std::uint32_t tuft = 0; tuft < TUFT_COUNT; ++tuft)
  {
    const int cx = static_cast<int>(unitHash(tuft, 1U, 811U) * (N - 1));
    const int cy = static_cast<int>(unitHash(tuft, 2U, 823U) * (N - 1));
    const float across = 1.5F + unitHash(tuft, 3U, 827U) * 2.4F;
    const float along = across * (1.6F + unitHash(tuft, 4U, 829U) * 2.2F);
    const float tall = 0.35F + unitHash(tuft, 5U, 839U) * 0.65F;
    const float tint = unitHash(tuft, 6U, 853U);
    const float turn = (unitHash(tuft, 7U, 857U) - 0.5F) * 2.0F;
    const float cosine = std::cos(turn);
    const float sine = std::sin(turn);
    const int reach = static_cast<int>(std::ceil(along));
    for (int oy = -reach; oy <= reach; ++oy)
    {
      for (int ox = -reach; ox <= reach; ++ox)
      {
        const auto fx = static_cast<float>(ox);
        const auto fy = static_cast<float>(oy);
        const float side = ((fx * cosine) - (fy * sine)) / across;
        const float length = ((fx * sine) + (fy * cosine)) / along;
        const float off = (side * side) + (length * length);
        if (off >= 1.0F) continue;
        const float dome = tall * std::sqrt(1.0F - off);
        const std::size_t at = wrapped(cx + ox, cy + oy);
        if (dome > height[at])
        {
          height[at] = dome;
          hue[at] = tint;
        }
      }
    }
  }
  std::vector<std::byte> rgba(count * 4U);
  const auto toByte = [](float value)
  {
    return static_cast<std::byte>(
        std::clamp(static_cast<int>(std::lround(value * 255.0F)), 0, 255));
  };
  for (int y = 0; y < N; ++y)
  {
    for (int x = 0; x < N; ++x)
    {
      const std::size_t at = wrapped(x, y);
      const float slopeX =
          (height[wrapped(x + 1, y)] - height[wrapped(x - 1, y)]) * 1.7F;
      const float slopeY =
          (height[wrapped(x, y + 1)] - height[wrapped(x, y - 1)]) * 1.7F;
      rgba[(at * 4U) + 0U] = toByte(0.5F - (slopeX * 0.5F));
      rgba[(at * 4U) + 1U] = toByte(0.5F - (slopeY * 0.5F));
      rgba[(at * 4U) + 2U] = toByte(height[at]);
      rgba[(at * 4U) + 3U] = toByte(hue[at]);
    }
  }
  return rgba;
}

/** Wear round a spot: 1 in the middle, 0 beyond the radii. */
float wornAt(float x, float y, float radiusX, float radiusY, float wobble)
{
  const float off = std::hypot(x / radiusX, y / radiusY) + wobble;
  const float t = std::clamp((off - 0.18F) / 0.87F, 0.0F, 1.0F);
  return 1.0F - (t * t * (3.0F - (2.0F * t)));
}

/**
 * Everything about the ground too large to repeat, once for the whole pitch:
 * R = tone, G = mown stripes (0 dark, 1 light), B = wear, A = damp and hue
 */
std::vector<std::byte> bakeGroundMap()
{
  using Pitch = MatchTuning::Pitch;
  constexpr float LENGTH = Pitch::MATCH_LENGTH_METRES;
  constexpr float WIDTH = Pitch::MATCH_WIDTH_METRES;
  constexpr float STRIPES = 18.0F;
  // Half the width over which the grass turns from one stripe to the next.
  constexpr float TURN_METRES = 0.16F;
  constexpr float NOISE_METRES = 128.0F;
  std::vector<std::byte> rgba(static_cast<std::size_t>(MAP_WIDTH) * MAP_HEIGHT *
                              4U);
  const auto toByte = [](float value)
  {
    return static_cast<std::byte>(
        std::clamp(static_cast<int>(std::lround(value * 255.0F)), 0, 255));
  };
  std::size_t at = 0;
  for (std::uint32_t row = 0; row < MAP_HEIGHT; ++row)
  {
    const float y = MAP_FROM + ((static_cast<float>(row) + 0.5F) * MAP_METRES);
    for (std::uint32_t column = 0; column < MAP_WIDTH; ++column)
    {
      const float x =
          MAP_FROM + ((static_cast<float>(column) + 0.5F) * MAP_METRES);
      const float u = (x - MAP_FROM) / NOISE_METRES;
      const float v = (y - MAP_FROM) / NOISE_METRES;
      const float wide = tileNoise(u, v, 9U, 61U);
      const float patch = tileNoise(u, v, 34U, 67U);
      const float small = tileNoise(u, v, 150U, 71U);
      const float damp = (wide * 0.45F) + (patch * 0.35F) + (small * 0.20F);

      const float stripe = x * STRIPES / LENGTH;
      const float half = LENGTH / STRIPES * 0.5F;
      const float toEdge =
          half -
          (std::abs(stripe - std::floor(stripe) - 0.5F) * LENGTH / STRIPES);
      const float full = std::min(toEdge / TURN_METRES, 1.0F) * 0.5F;
      const bool light = static_cast<int>(std::floor(stripe)) % 2 != 0;
      const float mown = light ? 0.5F + full : 0.5F - full;

      // Three passes of the mower make a stripe; none cuts quite like the next.
      const auto cut =
          static_cast<std::uint32_t>(std::floor((stripe + 4.0F) * 3.0F));
      const float tone = 0.5F + ((wide - 0.5F) * 0.45F) +
                         ((patch - 0.5F) * 0.30F) + ((small - 0.5F) * 0.20F) +
                         ((unitHash(cut, 5U, 73U) - 0.5F) * 0.25F);

      const float fromGoal = std::min(x, LENGTH - x);
      const float fromMiddle = std::abs(y - (WIDTH * 0.5F));
      const float wobble = ((small - 0.5F) * 0.55F) + ((patch - 0.5F) * 0.38F);
      const float wear = std::max(
          {wornAt(fromGoal - 1.6F, fromMiddle, 2.2F, 3.6F, wobble) * 0.70F,
           wornAt(fromGoal - 5.5F, fromMiddle, 2.2F, 4.8F, wobble) * 0.28F,
           wornAt(fromGoal - 11.0F, fromMiddle, 1.2F, 1.1F, wobble) * 0.50F,
           wornAt(x - (LENGTH * 0.5F), fromMiddle, 1.6F, 1.3F, wobble) *
               0.35F});
      rgba[at++] = toByte(tone);
      rgba[at++] = toByte(mown);
      rgba[at++] = toByte(wear);
      rgba[at++] = toByte(damp);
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
         .fragmentResources = {.samplers = 4, .uniformBuffers = 2},
         .vertexBuffers = {},
         .vertexAttributes = {},
         .primitive = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP,
         .cull = SDL_GPU_CULLMODE_NONE});
    bladePipeline = context.pipeline(
        {.vertex = "pitch_blades.vert",
         .fragment = "pitch.frag",
         .vertexResources = {.uniformBuffers = 2},
         .fragmentResources = {.samplers = 4, .uniformBuffers = 2},
         .vertexBuffers = {},
         .vertexAttributes = {},
         .primitive = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
         .cull = SDL_GPU_CULLMODE_NONE});
    const std::vector<std::byte> pixels = bakeGrassDetail();
    detailTexture = context.texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                                    DETAIL_SIZE, DETAIL_SIZE, pixels, true);
    reliefTexture =
        context.texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, DETAIL_SIZE,
                        DETAIL_SIZE, bakeTurfRelief(), true);
    groundTexture =
        context.texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, MAP_WIDTH,
                        MAP_HEIGHT, bakeGroundMap(), true);
    groundSampler =
        context.sampler(SDL_GPU_FILTER_LINEAR,
                        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, true, false);
    detailSampler = context.sampler(
        SDL_GPU_FILTER_LINEAR, SDL_GPU_SAMPLERADDRESSMODE_REPEAT, true, false);
    return pipeline != nullptr && bladePipeline != nullptr &&
           detailTexture != nullptr && reliefTexture != nullptr &&
           detailSampler != nullptr && groundTexture != nullptr &&
           groundSampler != nullptr;
  }

  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), pipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), bladePipeline);
    SDL_ReleaseGPUTexture(context.device(), detailTexture);
    SDL_ReleaseGPUTexture(context.device(), reliefTexture);
    SDL_ReleaseGPUTexture(context.device(), groundTexture);
    SDL_ReleaseGPUSampler(context.device(), detailSampler);
    SDL_ReleaseGPUSampler(context.device(), groundSampler);
  }

  void drawOpaque(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &style, sizeof(style));
    const std::array<SDL_GPUTextureSamplerBinding, 4> bindings{{
        frame.shadowMap,
        {.texture = detailTexture, .sampler = detailSampler},
        {.texture = reliefTexture, .sampler = detailSampler},
        {.texture = groundTexture, .sampler = groundSampler},
    }};
    SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(),
                                static_cast<Uint32>(bindings.size()));
    // The blades first: they hide the turf behind them from shading.
    if (BladeUniforms blades; bladesInView(frame, blades))
    {
      SDL_BindGPUGraphicsPipeline(pass, bladePipeline);
      SDL_PushGPUVertexUniformData(frame.commands, 1, &blades, sizeof(blades));
      const auto side = static_cast<Uint32>(blades.shape[0]);
      SDL_DrawGPUPrimitives(pass, side * side * 3U, 1, 0, 0);
      SDL_BindGPUGraphicsPipeline(pass, pipeline);
    }
    SDL_DrawGPUPrimitives(pass, 4, 1, 0, 0);
  }

 private:
  /** Where a camera close to the ground sees single blades, if it does. */
  static bool bladesInView(const Frame& frame, BladeUniforms& blades)
  {
    const auto& forward = frame.uniforms.forward;
    const RenderMath::Vec3 eye = frame.scene.eye;
    const float reach = forward[3] * BLADE_WIDTH / BLADE_MIN_PIXELS;
    const float side = frame.context.graphics().grassBlades;
    if (side < 1.0F || reach < BLADE_MIN_REACH || eye.z >= reach) return false;
    const float level = std::max(std::hypot(forward[0], forward[1]), 1e-3F);
    // Level distance to where the view axis meets the ground.
    const float hit = forward[2] < -1e-3F ? eye.z * level / -forward[2] : reach;
    const float centre = std::min(hit, reach * 0.55F);
    if (hit > reach * 1.6F && eye.z > reach * 0.5F) return false;
    const float radius = std::min(reach * 0.6F, 12.0F);
    // Fixed steps, so that the grid stays put while the camera zooms.
    float cell = 0.018F;
    while (cell * side < radius * 2.0F) cell *= 1.5F;
    blades.patch = {eye.x + (forward[0] / level * centre),
                    eye.y + (forward[1] / level * centre), radius, cell};
    blades.shape = {std::ceil(radius * 2.0F / cell), BLADE_HEIGHT,
                    std::max(BLADE_WIDTH, cell * 0.30F), reach};
    return true;
  }

  PitchStyle style = DEFAULT_STYLE;
  SDL_GPUGraphicsPipeline* pipeline = nullptr;
  SDL_GPUGraphicsPipeline* bladePipeline = nullptr;
  SDL_GPUTexture* detailTexture = nullptr;
  SDL_GPUTexture* reliefTexture = nullptr;
  SDL_GPUSampler* detailSampler = nullptr;
  SDL_GPUTexture* groundTexture = nullptr;
  SDL_GPUSampler* groundSampler = nullptr;
};
}  // namespace

std::unique_ptr<Pass> makePitchPass() { return std::make_unique<PitchPass>(); }
}  // namespace MatchGpu
