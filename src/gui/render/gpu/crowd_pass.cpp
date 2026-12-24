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
#include <limits>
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
  std::array<float, 4>
      mood{};  // x tension, y celebration, z home, w reducedMotion
  std::array<float, 4> shape{0.56F, 0.88F, 0.032F, 0.28F};
  std::array<float, 4> homeShirt{};
  std::array<float, 4> homeTrim{};
  std::array<float, 4> awayShirt{};
  std::array<float, 4> awayTrim{};
};

struct SpectatorGpu
{
  std::array<float, 4> posMeta{};   // xyz base, w phase + flags * 16
  std::array<float, 4> body{};      // rgb clothes, a seed
  std::array<float, 4> head{};      // rgb skin, a hairSeed
  std::array<float, 4> normalAo{};  // xyz stand normal, w rowAo
};

struct FlagGpu
{
  std::array<float, 4> baseMeta{};
  std::array<float, 4> alongSeed{};
  std::array<float, 4> primary{};
  std::array<float, 4> secondary{};
};

/** One cullable stand section's fans and flags with tight 3D bounds. */
struct CrowdSectionBatch
{
  std::uint32_t firstFan = 0;
  std::uint32_t fanCount = 0;
  std::uint32_t firstFlag = 0;
  std::uint32_t flagCount = 0;
  Stadium3D::Side side = Stadium3D::Side::NONE;
  Vec3 aabbMin{};
  Vec3 aabbMax{};
};

float unitHash(std::uint32_t x)
{
  x = (x ^ (x >> 16U)) * 0x45d9f3bU;
  x = (x ^ (x >> 16U)) * 0x45d9f3bU;
  x = x ^ (x >> 16U);
  return static_cast<float>(x & 0xFFFFU) / 65535.0F;
}

/** Instanced animated spectators and flags with per-section 3D frustum culling.
 */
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
    fans.alphaToCoverage = true;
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
    if (batches.empty()) return;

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
    const Frustum frustum =
        Frustum::fromViewProjection(frame.uniforms.viewProjection);
    const auto visible = [&](const CrowdSectionBatch& b)
    {
      using enum Stadium3D::Side;
      if (b.side == SOUTH && eye.y < -S::SIDE_FRONT) return false;
      if (b.side == NORTH && eye.y > WIDTH + S::SIDE_FRONT) return false;
      if (b.side == WEST && eye.x < -S::END_FRONT) return false;
      if (b.side == EAST && eye.x > LENGTH + S::END_FRONT) return false;
      return frustum.intersectsBox(b.aabbMin, b.aabbMax);
    };

    if (fanBuffer != nullptr)
    {
      SDL_BindGPUGraphicsPipeline(pass, fanPipeline);
      SDL_BindGPUVertexStorageBuffers(pass, 0, &fanBuffer, 1);
      SDL_BindGPUFragmentSamplers(pass, 0, &frame.shadowMap, 1);
      for (const CrowdSectionBatch& b : batches)
      {
        if (b.fanCount > 0U && visible(b))
        {
          // Tight 4-triangle hexagon (12 verts) clips empty corner pixels
          // around head & shoulders, slashing MSAA discard waste by ~45%.
          SDL_DrawGPUPrimitives(pass, 12, b.fanCount, 0, b.firstFan);
        }
      }
    }

    if (flagBuffer != nullptr)
    {
      SDL_BindGPUGraphicsPipeline(pass, flagPipeline);
      SDL_BindGPUVertexStorageBuffers(pass, 0, &flagBuffer, 1);
      SDL_BindGPUFragmentSamplers(pass, 0, &frame.shadowMap, 1);
      for (const CrowdSectionBatch& b : batches)
      {
        if (b.flagCount > 0U && visible(b))
        {
          SDL_DrawGPUPrimitives(pass, 42, b.flagCount, 0, b.firstFlag);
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
    batches.clear();

    std::vector<SpectatorGpu> fans;
    std::vector<FlagGpu> flags;
    std::uint32_t counter = 0;

    for (const Stadium3D::Section& section : geom.sections)
    {
      if (section.side == Stadium3D::Side::NONE) continue;
      CrowdSectionBatch batch{};
      batch.side = section.side;
      batch.firstFan = static_cast<std::uint32_t>(fans.size());
      batch.firstFlag = static_cast<std::uint32_t>(flags.size());
      constexpr float INF = std::numeric_limits<float>::max();
      batch.aabbMin = {INF, INF, INF};
      batch.aabbMax = {-INF, -INF, -INF};
      const auto grow = [&](Vec3 p, float padZ)
      {
        batch.aabbMin.x = std::min(batch.aabbMin.x, p.x - 1.0F);
        batch.aabbMin.y = std::min(batch.aabbMin.y, p.y - 1.0F);
        batch.aabbMin.z = std::min(batch.aabbMin.z, p.z - 0.5F);
        batch.aabbMax.x = std::max(batch.aabbMax.x, p.x + 1.0F);
        batch.aabbMax.y = std::max(batch.aabbMax.y, p.y + 1.0F);
        batch.aabbMax.z = std::max(batch.aabbMax.z, p.z + padZ);
      };

      for (std::uint32_t fi = section.faceBegin; fi < section.faceEnd; ++fi)
      {
        const Stadium3D::Face& face = geom.faces[fi];
        const Vec3 n = RenderMath::normalize(face.normal);
        const Vec3 botEdge = face.corners[1] - face.corners[0];
        const Vec3 topEdge = face.corners[2] - face.corners[3];
        const float botLen = RenderMath::length(botEdge);
        const float topLen = RenderMath::length(topEdge);
        const Vec3 rowDir =
            RenderMath::normalize(topLen >= botLen ? topEdge : botEdge);
        const Vec3 midBottom =
            RenderMath::lerp(face.corners[0], face.corners[1], 0.5F);
        const Vec3 midTop =
            RenderMath::lerp(face.corners[3], face.corners[2], 0.5F);
        const Vec3 slopeRaw = midTop - midBottom;
        const Vec3 slopeOrtho =
            slopeRaw - rowDir * RenderMath::dot(slopeRaw, rowDir);
        const Vec3 slopeDir = RenderMath::length(slopeOrtho) > 1e-4F
                                  ? RenderMath::normalize(slopeOrtho)
                                  : Vec3{.x = 0.0F, .y = 0.0F, .z = 1.0F};

        for (std::uint32_t ci = face.clumpBegin; ci < face.clumpEnd; ++ci)
        {
          const Stadium3D::CrowdClump& clump = geom.clumps[ci];
          for (std::uint32_t di = clump.dotBegin; di < clump.dotEnd; ++di)
          {
            const Stadium3D::CrowdDot& dot = geom.crowd[di];
            // Keep the concrete stair aisles and vomitory entrance portals
            // free of spectators using exact section-centered metric coords
            // (matches stadium.frag on straight stands AND corner bowls).
            const Vec3 rel = dot.base - midBottom;
            const float uCentered = RenderMath::dot(rel, rowDir);
            const float vUp = RenderMath::dot(rel, slopeDir);
            const float modU = std::fmod(uCentered + 6.5F + 1300.0F, 13.0F);
            const float aisleDist = std::abs(modU - 6.5F);
            const bool inAisle = aisleDist < 0.60F && vUp > 1.2F;
            const bool inVomitory =
                aisleDist < 1.38F && std::abs(vUp - 7.8F) < 1.50F;
            if (inAisle || inVomitory)
            {
              continue;
            }

            const std::uint32_t rawFlags =
                std::to_integer<std::uint32_t>(dot.flags);
            const float packed = static_cast<float>(dot.phase) +
                                 (static_cast<float>(rawFlags) * 16.0F);
            const float seed = unitHash(++counter);
            auto body = linearColor(dot.body);
            auto head = linearColor(dot.head);
            for (std::size_t c = 0; c < 3; ++c)
            {
              body[c] = std::min(body[c] * 1.10F, 0.82F);
              head[c] = std::min(head[c] * 1.08F, 0.82F);
            }
            body[3] = seed;
            head[3] = unitHash(counter * 31U + 7U);
            const float rowAo =
                0.76F +
                0.24F * std::clamp(1.0F - (dot.base.z / 34.0F), 0.0F, 1.0F);
            fans.push_back(
                {.posMeta = {dot.base.x, dot.base.y, dot.base.z, packed},
                 .body = body,
                 .head = head,
                 .normalAo = {n.x, n.y, n.z, rowAo}});
            grow(dot.base, 1.4F);
          }
        }
        for (std::uint32_t gi = face.flagBegin; gi < face.flagEnd; ++gi)
        {
          // Keep supporter flags tasteful and well-spaced across ends.
          if ((gi % 2U) != 0U) continue;
          const Stadium3D::CrowdFlag& fl = geom.flags[gi];
          const std::uint32_t rawFlags =
              std::to_integer<std::uint32_t>(fl.flags);
          const float packed = static_cast<float>(fl.phase) +
                               (static_cast<float>(rawFlags) * 16.0F);
          flags.push_back(
              {.baseMeta = {fl.base.x, fl.base.y, fl.base.z, packed},
               .alongSeed = {fl.along.x, fl.along.y, fl.along.z,
                             unitHash(gi * 17U + 5U)},
               .primary = linearColor(fl.primary),
               .secondary = linearColor(fl.secondary)});
          grow(fl.base, 2.8F);
        }
      }

      batch.fanCount = static_cast<std::uint32_t>(fans.size()) - batch.firstFan;
      batch.flagCount =
          static_cast<std::uint32_t>(flags.size()) - batch.firstFlag;
      if (batch.fanCount > 0U || batch.flagCount > 0U)
      {
        batches.push_back(batch);
      }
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
  std::vector<CrowdSectionBatch> batches;
  std::uint32_t builtRevision = 0xFFFFFFFFU;
};
}  // namespace

std::unique_ptr<Pass> makeCrowdPass() { return std::make_unique<CrowdPass>(); }
}  // namespace MatchGpu
