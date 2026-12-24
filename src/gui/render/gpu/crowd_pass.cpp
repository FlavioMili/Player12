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
#include <cstddef>
#include <cstdint>
#include <vector>

#include "gui/render/gpu/gpu_passes.h"
#include "gui/render/match_render_3d_tuning.h"
#include "model/match_tuning.h"

namespace MatchGpu
{
namespace
{
using RenderMath::Vec3;

/** Tunable crowd animation and look (ready for style files). */
struct CrowdStyle
{
  /** x: tension (0..1), y: celebration (0..1), z: celebratingHome (1/0),
   * w: reducedMotion (1 = freeze). */
  std::array<float, 4> mood{};
  /** x: width m, y: height m, z: sway amplitude, w: hop amplitude. */
  std::array<float, 4> shape{0.52F, 0.92F, 0.035F, 0.28F};
  std::array<float, 4> homeShirt{};
  std::array<float, 4> homeTrim{};
  std::array<float, 4> awayShirt{};
  std::array<float, 4> awayTrim{};
};

struct SpectatorGpu
{
  /** xyz seat base, w packed (phase 0..15 + flags * 16). */
  std::array<float, 4> posMeta{};
  /** rgb linear clothes albedo, a seed 0..1. */
  std::array<float, 4> body{};
  /** rgb linear skin/head albedo, a outward facing angle seed. */
  std::array<float, 4> head{};
  /** xyz outward stand normal (points toward pitch for lighting), w row AO. */
  std::array<float, 4> normalAo{};
};

struct FlagGpu
{
  std::array<float, 4> baseMeta{};   // xyz base, w packed flags/phase
  std::array<float, 4> alongSeed{};  // xyz stream dir, w seed
  std::array<float, 4> primary{};
  std::array<float, 4> secondary{};
};

struct Range
{
  std::uint32_t first = 0;
  std::uint32_t count = 0;
};

float unitHash(std::uint32_t x)
{
  x = (x ^ (x >> 16U)) * 0x45d9f3bU;
  x = (x ^ (x >> 16U)) * 0x45d9f3bU;
  x = x ^ (x >> 16U);
  return static_cast<float>(x & 0xFFFFU) / 65535.0F;
}

/** Instanced animated stadium spectators and waving supporter flags. */
class CrowdPass final : public Pass
{
 public:
  bool create(const Context& context) override
  {
    PipelineDesc fans;
    fans.vertex = "crowd_fan.vert";
    fans.fragment = "crowd_fan.frag";
    fans.vertexResources = {.storageBuffers = 1, .uniformBuffers = 2};
    fans.fragmentResources = {.samplers = 1, .uniformBuffers = 2};
    fans.cull = SDL_GPU_CULLMODE_NONE;
    fanPipeline = context.pipeline(fans);

    PipelineDesc flags;
    flags.vertex = "crowd_flag.vert";
    flags.fragment = "crowd_flag.frag";
    flags.vertexResources = {.storageBuffers = 1, .uniformBuffers = 2};
    flags.fragmentResources = {.samplers = 1, .uniformBuffers = 1};
    flags.cull = SDL_GPU_CULLMODE_NONE;
    flagPipeline = context.pipeline(flags);

    return fanPipeline != nullptr && flagPipeline != nullptr;
  }

  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), fanPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), flagPipeline);
    if (fanBuffer != nullptr)
    {
      SDL_ReleaseGPUBuffer(context.device(), fanBuffer);
    }
    if (flagBuffer != nullptr)
    {
      SDL_ReleaseGPUBuffer(context.device(), flagBuffer);
    }
  }

  void upload(const Frame& frame, SDL_GPUCopyPass* /*copy*/) override
  {
    if (frame.scene.geometry == nullptr ||
        (fanBuffer != nullptr && frame.scene.geometryRevision == builtRevision))
    {
      return;
    }
    rebuild(frame.context, *frame.scene.geometry);
    builtRevision = frame.scene.geometryRevision;
  }

  void drawOpaque(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    if (fanBuffer == nullptr && flagBuffer == nullptr)
    {
      return;
    }
    CrowdStyle style{};
    style.mood = {frame.scene.crowdTension, frame.scene.crowdCelebration,
                  frame.scene.celebratingHome ? 1.0F : 0.0F,
                  frame.scene.reducedMotion ? 1.0F : 0.0F};
    style.homeShirt = linearColor(frame.scene.kits.home.shirt);
    style.homeTrim = linearColor(frame.scene.kits.home.trim);
    style.awayShirt = linearColor(frame.scene.kits.away.shirt);
    style.awayTrim = linearColor(frame.scene.kits.away.trim);
    SDL_PushGPUVertexUniformData(frame.commands, 1, &style, sizeof(style));
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &style, sizeof(style));

    using S = MatchRender3DTuning::Stands;
    constexpr float LENGTH = MatchTuning::Pitch::MATCH_LENGTH_METRES;
    constexpr float WIDTH = MatchTuning::Pitch::MATCH_WIDTH_METRES;
    const Vec3 eye = frame.scene.eye;
    const auto visible = [&](Stadium3D::Side side)
    {
      using enum Stadium3D::Side;
      if (side == SOUTH && eye.y < -S::SIDE_FRONT) return false;
      if (side == NORTH && eye.y > WIDTH + S::SIDE_FRONT) return false;
      if (side == WEST && eye.x < -S::END_FRONT) return false;
      if (side == EAST && eye.x > LENGTH + S::END_FRONT) return false;
      return true;
    };

    if (fanBuffer != nullptr)
    {
      SDL_BindGPUGraphicsPipeline(pass, fanPipeline);
      SDL_BindGPUVertexStorageBuffers(pass, 0, &fanBuffer, 1);
      SDL_BindGPUFragmentSamplers(pass, 0, &frame.shadowMap, 1);
      for (std::size_t i = 0; i < fanRanges.size(); ++i)
      {
        const Range& r = fanRanges[i];
        if (r.count > 0U && visible(static_cast<Stadium3D::Side>(i)))
        {
          SDL_DrawGPUPrimitives(pass, 6, r.count, 0, r.first);
        }
      }
    }

    if (flagBuffer != nullptr)
    {
      SDL_BindGPUGraphicsPipeline(pass, flagPipeline);
      SDL_BindGPUVertexStorageBuffers(pass, 0, &flagBuffer, 1);
      SDL_BindGPUFragmentSamplers(pass, 0, &frame.shadowMap, 1);
      for (std::size_t i = 0; i < flagRanges.size(); ++i)
      {
        const Range& r = flagRanges[i];
        if (r.count > 0U && visible(static_cast<Stadium3D::Side>(i)))
        {
          // 6 pole verts + 6*6 cloth quads = 42 vertices per waving flag.
          SDL_DrawGPUPrimitives(pass, 42, r.count, 0, r.first);
        }
      }
    }
  }

 private:
  void rebuild(const Context& context, const Stadium3D::Geometry& geom)
  {
    if (fanBuffer != nullptr)
    {
      SDL_ReleaseGPUBuffer(context.device(), fanBuffer);
      fanBuffer = nullptr;
    }
    if (flagBuffer != nullptr)
    {
      SDL_ReleaseGPUBuffer(context.device(), flagBuffer);
      flagBuffer = nullptr;
    }

    std::array<std::vector<SpectatorGpu>, 5> fanBuckets;
    std::array<std::vector<FlagGpu>, 5> flagBuckets;
    std::uint32_t counter = 0;

    for (const Stadium3D::Section& section : geom.sections)
    {
      if (section.side == Stadium3D::Side::NONE)
      {
        continue;
      }
      const std::size_t bucket = static_cast<std::size_t>(section.side);
      auto& fOut = fanBuckets[bucket];
      auto& flOut = flagBuckets[bucket];
      for (std::uint32_t fi = section.faceBegin; fi < section.faceEnd; ++fi)
      {
        const Stadium3D::Face& face = geom.faces[fi];
        const Vec3 n = RenderMath::normalize(face.normal);
        for (std::uint32_t ci = face.clumpBegin; ci < face.clumpEnd; ++ci)
        {
          const Stadium3D::CrowdClump& clump = geom.clumps[ci];
          for (std::uint32_t di = clump.dotBegin; di < clump.dotEnd; ++di)
          {
            const Stadium3D::CrowdDot& dot = geom.crowd[di];
            const std::uint32_t rawFlags =
                std::to_integer<std::uint32_t>(dot.flags);
            const float packed = static_cast<float>(dot.phase) +
                                 (static_cast<float>(rawFlags) * 16.0F);
            const float seed = unitHash(++counter);
            // Undo heavy pre-baked darkening slightly because the GPU lights
            // every spectator dynamically with real sun/floodlights & shadows.
            auto body = linearColor(dot.body);
            auto head = linearColor(dot.head);
            for (std::size_t c = 0; c < 3; ++c)
            {
              body[c] = std::min(body[c] * 1.15F, 0.85F);
              head[c] = std::min(head[c] * 1.15F, 0.85F);
            }
            body[3] = seed;
            head[3] = unitHash(counter * 31U + 7U);
            const float rowAo =
                0.76F +
                0.24F * std::clamp(1.0F - (dot.base.z / 34.0F), 0.0F, 1.0F);
            fOut.push_back(
                {.posMeta = {dot.base.x, dot.base.y, dot.base.z, packed},
                 .body = body,
                 .head = head,
                 .normalAo = {n.x, n.y, n.z, rowAo}});
          }
        }
        for (std::uint32_t gi = face.flagBegin; gi < face.flagEnd; ++gi)
        {
          const Stadium3D::CrowdFlag& fl = geom.flags[gi];
          const std::uint32_t rawFlags =
              std::to_integer<std::uint32_t>(fl.flags);
          const float packed = static_cast<float>(fl.phase) +
                               (static_cast<float>(rawFlags) * 16.0F);
          flOut.push_back(
              {.baseMeta = {fl.base.x, fl.base.y, fl.base.z, packed},
               .alongSeed = {fl.along.x, fl.along.y, fl.along.z,
                             unitHash(gi * 17U + 5U)},
               .primary = linearColor(fl.primary),
               .secondary = linearColor(fl.secondary)});
        }
      }
    }

    std::vector<SpectatorGpu> fans;
    std::vector<FlagGpu> flags;
    for (std::size_t i = 0; i < 5; ++i)
    {
      fanRanges[i] = {
          .first = static_cast<std::uint32_t>(fans.size()),
          .count = static_cast<std::uint32_t>(fanBuckets[i].size())};
      fans.insert(fans.end(), fanBuckets[i].begin(), fanBuckets[i].end());

      flagRanges[i] = {
          .first = static_cast<std::uint32_t>(flags.size()),
          .count = static_cast<std::uint32_t>(flagBuckets[i].size())};
      flags.insert(flags.end(), flagBuckets[i].begin(), flagBuckets[i].end());
    }
    if (!fans.empty())
    {
      fanBuffer =
          context.bufferOf(SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, fans);
    }
    if (!flags.empty())
    {
      flagBuffer =
          context.bufferOf(SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, flags);
    }
  }

  SDL_GPUGraphicsPipeline* fanPipeline = nullptr;
  SDL_GPUGraphicsPipeline* flagPipeline = nullptr;
  SDL_GPUBuffer* fanBuffer = nullptr;
  SDL_GPUBuffer* flagBuffer = nullptr;
  std::array<Range, 5> fanRanges{};
  std::array<Range, 5> flagRanges{};
  std::uint32_t builtRevision = 0xFFFFFFFFU;
};
}  // namespace

std::unique_ptr<Pass> makeCrowdPass() { return std::make_unique<CrowdPass>(); }
}  // namespace MatchGpu
