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
  /** y: size, z: sway, w: height of a hop (metres). */
  std::array<float, 4> shape{1.0F, 1.0F, 0.025F, 0.22F};
  std::array<float, 4> homeShirt{};
  std::array<float, 4> homeTrim{};
  std::array<float, 4> awayShirt{};
  std::array<float, 4> awayTrim{};
  /** x: people, y: poses, z: sides, w: least coverage that is drawn. */
  std::array<float, 4> sheet{8.0F, 10.0F, 3.0F, 0.08F};
  /** Width, height and seat of a picture (metres), degrees between sides. */
  std::array<float, 4> place{1.59F, 2.12F, 0.35F, 35.0F};
};

/** Mirrors `Outline` in shaders/crowd_fan.vert. */
struct OutlineGpu
{
  std::array<float, 4> box{};
  std::array<float, 4> cut{};
};

/** What holds the people of every picture of the sheet: a box without its
 * corners, so that little empty air is drawn. */
std::vector<OutlineGpu> outlinesOf(const SheetPixels& sheet,
                                   const CrowdStyle& style)
{
  constexpr int SEEN = 10;
  constexpr float ROOM = 2.0F;  // pixels left around them
  const auto columns = static_cast<std::uint32_t>(style.sheet[0]) *
                       static_cast<std::uint32_t>(style.sheet[2]);
  const auto rows = static_cast<std::uint32_t>(style.sheet[1]);
  const std::uint32_t wide = sheet.width / columns;
  const std::uint32_t tall = sheet.height / rows;
  std::vector<OutlineGpu> outlines;
  outlines.reserve(static_cast<std::size_t>(columns) * rows);
  for (std::uint32_t tile = 0; tile < columns * rows; ++tile)
  {
    const std::uint32_t left = (tile % columns) * wide;
    const std::uint32_t top = (tile / columns) * tall;
    const auto w = static_cast<float>(wide);
    const auto h = static_cast<float>(tall);
    // Reach along x, y and both diagonals; y counts up from the lower edge.
    std::array<float, 4> low{w, h, w + h, w + h};
    std::array<float, 4> high{0.0F, 0.0F, 0.0F, -w - h};
    for (std::uint32_t y = 0; y < tall; ++y)
    {
      for (std::uint32_t x = 0; x < wide; ++x)
      {
        const std::size_t at =
            ((static_cast<std::size_t>(top + y) * sheet.width) + left + x) * 4U;
        if (std::to_integer<int>(sheet.rgba[at + 3U]) < SEEN) continue;
        const float px = static_cast<float>(x) + 0.5F;
        const float py = h - static_cast<float>(y) - 0.5F;
        const std::array<float, 4> along{px, py, px + py, px - py};
        for (std::size_t axis = 0; axis < 4; ++axis)
        {
          low[axis] = std::min(low[axis], along[axis]);
          high[axis] = std::max(high[axis], along[axis]);
        }
      }
    }
    const float x0 = std::max(low[0] - ROOM, 0.0F);
    const float x1 = std::min(high[0] + ROOM, w);
    const float y0 = std::max(low[1] - ROOM, 0.0F);
    const float y1 = std::min(high[1] + ROOM, h);
    const float most = std::min(x1 - x0, y1 - y0) * 0.5F;
    const auto cut = [&](float free)
    { return std::clamp(free - ROOM, 0.0F, most) / h; };
    outlines.push_back(
        {.box = {x0 / w, y0 / h, x1 / w, y1 / h},
         .cut = {cut(low[2] - x0 - y0), cut(x1 - y0 - high[3]),
                 cut(x1 + y1 - high[2]), cut(low[3] - x0 + y1)}});
  }
  return outlines;
}

struct SpectatorGpu
{
  std::array<float, 4> posMeta{};  // xyz base, w phase + flags * 16
  std::array<float, 4> body{};     // rgb clothes, a seed
  std::array<float, 4> head{};     // rgb skin, a hairSeed
  std::array<float, 4>
      normalAo{};  // xyz stand normal, w rowAo (< 0: front row)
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

/** Six triangles: a box without its corners. */
constexpr Uint32 OUTLINE_CORNERS = 18;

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
    fans.vertexResources = {.storageBuffers = 2, .uniformBuffers = 2};
    fans.fragmentResources = {.samplers = 3, .uniformBuffers = 2};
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

    const SheetPixels parts = readSheet("assets/models/crowd_parts.png");
    if (parts.rgba.empty()) return false;
    outlineBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ,
                                     outlinesOf(parts, look));
    partsSheet = context.texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                                 parts.width, parts.height, parts.rgba, true);
    shapeSheet = context.sheet("assets/models/crowd_shape.png",
                               SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM);
    sheetSampler =
        context.sampler(SDL_GPU_FILTER_LINEAR,
                        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, true, false);
    // Without several samples a pixel, half a pixel is what counts as an edge.
    if (context.samples() == SDL_GPU_SAMPLECOUNT_1) look.sheet[3] = 0.42F;

    return fanPipeline != nullptr && flagPipeline != nullptr &&
           outlineBuffer != nullptr && partsSheet != nullptr &&
           shapeSheet != nullptr;
  }

  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), fanPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), flagPipeline);
    SDL_ReleaseGPUTexture(context.device(), partsSheet);
    SDL_ReleaseGPUTexture(context.device(), shapeSheet);
    SDL_ReleaseGPUSampler(context.device(), sheetSampler);
    SDL_ReleaseGPUBuffer(context.device(), outlineBuffer);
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

    CrowdStyle style = look;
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
      const std::array<SDL_GPUBuffer*, 2> buffers{fanBuffer, outlineBuffer};
      SDL_BindGPUVertexStorageBuffers(pass, 0, buffers.data(), 2);
      const std::array<SDL_GPUTextureSamplerBinding, 3> pictures{{
          frame.shadowMap,
          {.texture = partsSheet, .sampler = sheetSampler},
          {.texture = shapeSheet, .sampler = sheetSampler},
      }};
      SDL_BindGPUFragmentSamplers(pass, 0, pictures.data(), 3);
      for (const CrowdSectionBatch& b : batches)
      {
        if (b.fanCount > 0U && visible(b))
        {
          SDL_DrawGPUPrimitives(pass, OUTLINE_CORNERS, b.fanCount, 0,
                                b.firstFan);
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
            }
            // Bright faces were cut off at white channel by channel, which
            // left them green: held back as a whole, they keep their warmth.
            const float bright = std::min(0.70F / head[0], 1.0F);
            head = {head[0] * bright, head[1] * bright * 0.84F,
                    head[2] * bright * 0.76F, 1.0F};
            body[3] = seed;
            head[3] = unitHash(counter * 31U + 7U);
            const float rowAo =
                0.76F +
                0.24F * std::clamp(1.0F - (dot.base.z / 34.0F), 0.0F, 1.0F);
            fans.push_back(
                {.posMeta = {dot.base.x, dot.base.y, dot.base.z, packed},
                 .body = body,
                 .head = head,
                 .normalAo = {n.x, n.y, n.z, vUp < 1.0F ? -rowAo : rowAo}});
            grow(dot.base, 2.1F);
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

  CrowdStyle look{};
  SDL_GPUTexture* partsSheet = nullptr;
  SDL_GPUTexture* shapeSheet = nullptr;
  SDL_GPUSampler* sheetSampler = nullptr;
  SDL_GPUBuffer* outlineBuffer = nullptr;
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
