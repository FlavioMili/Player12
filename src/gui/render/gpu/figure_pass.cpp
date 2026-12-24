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
using RenderMath::Vec3;

/** Tunable figure material look (ready for style packs). */
struct FigureStyle
{
  /** x: kit roughness, y: skin roughness, z: boot roughness, w: ball roughness.
   */
  std::array<float, 4> roughness{0.78F, 0.58F, 0.34F, 0.26F};
  /** x: kit fabric weave, y: shirt print contrast, z: contact shadow alpha,
   * w: unused. */
  std::array<float, 4> detail{0.10F, 1.0F, 0.44F, 0.0F};
};

constexpr FigureStyle DEFAULT_STYLE{};
constexpr std::uint32_t DIGIT_W = 24;
constexpr std::uint32_t DIGIT_H = 36;
constexpr std::uint32_t DIGIT_ATLAS_W = DIGIT_W * 10U;

struct MeshVertex
{
  std::array<float, 3> pos{};
  std::array<float, 3> normal{};
  std::array<float, 2> uv{};
};

struct MeshSlice
{
  std::uint32_t firstIndex = 0;
  std::uint32_t indexCount = 0;
};

/** One instanced body part or the ball (std430, 128 bytes). */
struct PartInstance
{
  std::array<float, 4>
      origin{};  // xyz centre/base, w scaleZ (half length or radius)
  std::array<float, 4>
      axisX{};  // xyz unit side, w scaleX (radius bottom/width)
  std::array<float, 4>
      axisY{};  // xyz unit forward, w scaleY (radius top/depth)
  std::array<float, 4> axisZ{};      // xyz unit up/along, w partKind
  std::array<float, 4> primary{};    // rgb linear primary albedo, a param0
  std::array<float, 4> secondary{};  // rgb linear secondary albedo, a param1
  std::array<float, 4> accent{};     // rgb linear accent/print/hair, a param2
  std::array<float, 4>
      extra{};  // x shirtNumber, y hairStyle, z beard, w gk/seed
};

/** Ground contact ambient occlusion disc under each figure and the ball. */
struct ContactDisc
{
  std::array<float, 4> posRadius{};  // xyz ground pos, w radius
  std::array<float, 4> alpha{};      // x strength
};

enum MeshKind : std::size_t
{
  MESH_CAPSULE = 0,
  MESH_TORSO = 1,
  MESH_HEAD = 2,
  MESH_BOOT = 3,
  MESH_BALL = 4,
  MESH_COUNT = 5,
};

constexpr float PART_CAPSULE_PLAIN = 0.0F;
constexpr float PART_TORSO = 1.0F;
constexpr float PART_SHORTS_PELVIS = 2.0F;
constexpr float PART_THIGH = 3.0F;
constexpr float PART_SHIN = 4.0F;
constexpr float PART_UPPER_ARM = 5.0F;
constexpr float PART_FOREARM = 6.0F;
constexpr float PART_HEAD = 7.0F;
constexpr float PART_BOOT = 8.0F;
constexpr float PART_BALL = 9.0F;

/** Crisp 5x7 digit masks for back-of-shirt squad numbers (0..9). */
std::array<std::uint8_t, 7> digit5x7(std::uint32_t d)
{
  switch (d)
  {
    case 0:
      return {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E};
    case 1:
      return {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E};
    case 2:
      return {0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F};
    case 3:
      return {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E};
    case 4:
      return {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02};
    case 5:
      return {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E};
    case 6:
      return {0x0E, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x0E};
    case 7:
      return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08};
    case 8:
      return {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E};
    default:
      return {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C};
  }
}

std::vector<std::byte> bakeDigitAtlas()
{
  std::vector<std::byte> rgba(
      static_cast<std::size_t>(DIGIT_ATLAS_W) * DIGIT_H * 4U, std::byte{0});
  for (std::uint32_t d = 0; d < 10U; ++d)
  {
    const auto mask = digit5x7(d);
    for (std::uint32_t gy = 0; gy < 7U; ++gy)
    {
      for (std::uint32_t gx = 0; gx < 5U; ++gx)
      {
        if (((mask[gy] >> (4U - gx)) & 1U) == 0U)
        {
          continue;
        }
        const std::uint32_t px0 = d * DIGIT_W + 2U + gx * 4U;
        const std::uint32_t py0 = 4U + gy * 4U;
        for (std::uint32_t dy = 0; dy < 4U; ++dy)
        {
          for (std::uint32_t dx = 0; dx < 4U; ++dx)
          {
            const std::uint32_t x = px0 + dx;
            const std::uint32_t y = py0 + dy;
            if (x < DIGIT_ATLAS_W && y < DIGIT_H)
            {
              const std::size_t i =
                  ((static_cast<std::size_t>(y) * DIGIT_ATLAS_W) + x) * 4U;
              rgba[i + 0U] = std::byte{255};
              rgba[i + 1U] = std::byte{255};
              rgba[i + 2U] = std::byte{255};
              rgba[i + 3U] = std::byte{255};
            }
          }
        }
      }
    }
  }
  return rgba;
}

/** Builds a smooth lofted mesh from rings of (z, rx, ry, v). */
MeshSlice addLoftedMesh(std::vector<MeshVertex>& verts,
                        std::vector<std::uint16_t>& indices,
                        const std::vector<std::array<float, 4>>& rings,
                        int sectors)
{
  const auto baseVertex = static_cast<std::uint16_t>(verts.size());
  const auto firstIndex = static_cast<std::uint32_t>(indices.size());
  const float twoPi = 2.0F * std::numbers::pi_v<float>;
  const std::size_t ringCount = rings.size();
  const int cols = sectors + 1;

  for (std::size_t r = 0; r < ringCount; ++r)
  {
    const float z = rings[r][0];
    const float rx = rings[r][1];
    const float ry = rings[r][2];
    const float v = rings[r][3];
    const std::size_t rPrev = r > 0U ? r - 1U : r;
    const std::size_t rNext = r + 1U < ringCount ? r + 1U : r;
    const float dz = rings[rNext][0] - rings[rPrev][0];
    const float drx = rings[rNext][1] - rings[rPrev][1];
    const float dry = rings[rNext][2] - rings[rPrev][2];

    for (int s = 0; s <= sectors; ++s)
    {
      const float u = static_cast<float>(s) / static_cast<float>(sectors);
      const float a = u * twoPi;
      const float ca = std::cos(a);
      const float sa = std::sin(a);
      const float px = rx * ca;
      const float py = ry * sa;
      float nx = ca * dz;
      float ny = sa * dz;
      float nz = -(drx * ca * ca + dry * sa * sa);
      const float nLen = std::sqrt(nx * nx + ny * ny + nz * nz);
      if (nLen > 1e-5F)
      {
        nx /= nLen;
        ny /= nLen;
        nz /= nLen;
      }
      else
      {
        nx = 0.0F;
        ny = 0.0F;
        nz = (r == 0U) ? -1.0F : 1.0F;
      }
      verts.push_back(
          {.pos = {px, py, z}, .normal = {nx, ny, nz}, .uv = {u, v}});
    }
  }

  for (std::size_t r = 0; r + 1U < ringCount; ++r)
  {
    for (int s = 0; s < sectors; ++s)
    {
      const auto a = static_cast<std::uint16_t>(
          baseVertex +
          static_cast<std::uint16_t>(r * static_cast<std::size_t>(cols) +
                                     static_cast<std::size_t>(s)));
      const auto b = static_cast<std::uint16_t>(a + 1U);
      const auto c =
          static_cast<std::uint16_t>(a + static_cast<std::uint16_t>(cols));
      const auto d = static_cast<std::uint16_t>(c + 1U);
      indices.push_back(a);
      indices.push_back(b);
      indices.push_back(d);
      indices.push_back(a);
      indices.push_back(d);
      indices.push_back(c);
    }
  }
  return {
      .firstIndex = firstIndex,
      .indexCount = static_cast<std::uint32_t>(indices.size()) - firstIndex};
}

MeshSlice addSphere(std::vector<MeshVertex>& verts,
                    std::vector<std::uint16_t>& indices, int stacks,
                    int sectors, float rx, float ry, float rz)
{
  std::vector<std::array<float, 4>> rings;
  rings.reserve(static_cast<std::size_t>(stacks + 1));
  const float pi = std::numbers::pi_v<float>;
  for (int i = 0; i <= stacks; ++i)
  {
    const float t = static_cast<float>(i) / static_cast<float>(stacks);
    const float phi = (t - 0.5F) * pi;
    const float c = std::cos(phi);
    const float s = std::sin(phi);
    rings.push_back(
        {s * rz, std::max(c * rx, 1e-4F), std::max(c * ry, 1e-4F), t});
  }
  return addLoftedMesh(verts, indices, rings, sectors);
}

/** Builds all 5 sculpted procedural meshes into one GPU index/vertex buffer. */
void buildMeshes(std::vector<MeshVertex>& verts,
                 std::vector<std::uint16_t>& indices,
                 std::array<MeshSlice, MESH_COUNT>& slices)
{
  // 0: Smooth capsule spanning z in [-1.12, +1.12] with rounded joint caps
  // (radii taper in vertex shader from scaleX at z=-1 to scaleY at z=+1).
  const std::vector<std::array<float, 4>> capsuleRings{
      {-1.18F, 0.01F, 0.01F, 0.00F}, {-1.12F, 0.58F, 0.58F, 0.05F},
      {-1.00F, 0.96F, 0.96F, 0.10F}, {-0.60F, 1.00F, 1.00F, 0.25F},
      {0.00F, 0.98F, 0.98F, 0.50F},  {0.60F, 1.00F, 1.00F, 0.75F},
      {1.00F, 0.96F, 0.96F, 0.90F},  {1.12F, 0.58F, 0.58F, 0.95F},
      {1.18F, 0.01F, 0.01F, 1.00F},
  };
  slices[MESH_CAPSULE] = addLoftedMesh(verts, indices, capsuleRings, 10);

  // 1: Athletic contoured jersey torso (broad chest/shoulders, tapered waist,
  // realistic chest depth = 0.62 * width).
  const std::vector<std::array<float, 4>> torsoRings{
      {-1.05F, 0.01F, 0.01F, 0.00F}, {-0.98F, 0.80F, 0.54F, 0.05F},
      {-0.55F, 0.84F, 0.57F, 0.24F}, {0.05F, 0.96F, 0.62F, 0.52F},
      {0.60F, 1.09F, 0.64F, 0.78F},  {0.88F, 1.04F, 0.54F, 0.91F},
      {1.02F, 0.46F, 0.38F, 0.96F},  {1.08F, 0.01F, 0.01F, 1.00F},
  };
  slices[MESH_TORSO] = addLoftedMesh(verts, indices, torsoRings, 14);

  const std::vector<std::array<float, 4>> headRings{
      {-1.00F, 0.01F, 0.01F, 0.00F}, {-0.84F, 0.48F, 0.58F, 0.08F},
      {-0.48F, 0.74F, 0.84F, 0.26F}, {-0.06F, 0.86F, 0.96F, 0.47F},
      {0.34F, 0.92F, 1.02F, 0.67F},  {0.70F, 0.80F, 0.88F, 0.85F},
      {0.93F, 0.44F, 0.48F, 0.95F},  {1.00F, 0.01F, 0.01F, 1.00F},
  };
  slices[MESH_HEAD] = addLoftedMesh(verts, indices, headRings, 14);

  // 3: Sculpted football boot (heel at z=-1, tapered toe at z=+1).
  const std::vector<std::array<float, 4>> bootRings{
      {-1.00F, 0.01F, 0.01F, 0.00F}, {-0.88F, 0.90F, 0.92F, 0.08F},
      {-0.35F, 1.00F, 0.98F, 0.34F}, {0.25F, 0.96F, 0.78F, 0.64F},
      {0.78F, 0.78F, 0.54F, 0.88F},  {0.96F, 0.46F, 0.34F, 0.96F},
      {1.02F, 0.01F, 0.01F, 1.00F},
  };
  slices[MESH_BOOT] = addLoftedMesh(verts, indices, bootRings, 10);

  // 4: Smooth high-res sphere for the patterned football.
  slices[MESH_BALL] = addSphere(verts, indices, 12, 18, 1.0F, 1.0F, 1.0F);
}

/** Smoothly sculpted players, touchline people and a patterned 3D football. */
class FigurePass final : public Pass
{
 public:
  bool create(const Context& context) override
  {
    const std::vector<SDL_GPUVertexBufferDescription> vbuf{
        {.slot = 0,
         .pitch = sizeof(MeshVertex),
         .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
         .instance_step_rate = 0}};
    const std::vector<SDL_GPUVertexAttribute> vattrs{
        {.location = 0,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = static_cast<Uint32>(offsetof(MeshVertex, pos))},
        {.location = 1,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = static_cast<Uint32>(offsetof(MeshVertex, normal))},
        {.location = 2,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
         .offset = static_cast<Uint32>(offsetof(MeshVertex, uv))},
    };

    PipelineDesc desc;
    desc.vertex = "figure.vert";
    desc.fragment = "figure.frag";
    desc.vertexResources = {.storageBuffers = 1, .uniformBuffers = 1};
    desc.fragmentResources = {.samplers = 2, .uniformBuffers = 2};
    desc.vertexBuffers = vbuf;
    desc.vertexAttributes = vattrs;
    desc.cull = SDL_GPU_CULLMODE_BACK;
    pipeline = context.pipeline(desc);

    PipelineDesc shadow = desc;
    shadow.vertex = "figure_shadow.vert";
    shadow.fragment.clear();
    shadow.vertexResources = {.storageBuffers = 1, .uniformBuffers = 2};
    shadow.fragmentResources = {};
    shadow.shadow = true;
    shadowPipeline = context.pipeline(shadow);

    PipelineDesc disc;
    disc.vertex = "figure_shadow_disc.vert";
    disc.fragment = "figure_shadow_disc.frag";
    disc.vertexResources = {.storageBuffers = 1, .uniformBuffers = 1};
    disc.fragmentResources = {.uniformBuffers = 0};
    disc.cull = SDL_GPU_CULLMODE_NONE;
    disc.blend = Blend::ALPHA;
    disc.depthTest = true;
    disc.depthWrite = false;
    discPipeline = context.pipeline(disc);

    std::vector<MeshVertex> verts;
    std::vector<std::uint16_t> indices;
    buildMeshes(verts, indices, slices);
    vertexBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_VERTEX, verts);
    indexBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_INDEX, indices);

    const std::vector<std::byte> digits = bakeDigitAtlas();
    digitAtlas = context.texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                                 DIGIT_ATLAS_W, DIGIT_H, digits, true);
    digitSampler =
        context.sampler(SDL_GPU_FILTER_LINEAR,
                        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, true, false);

    return pipeline != nullptr && shadowPipeline != nullptr &&
           discPipeline != nullptr && vertexBuffer != nullptr &&
           indexBuffer != nullptr && digitAtlas != nullptr &&
           digitSampler != nullptr;
  }

  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), pipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), shadowPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), discPipeline);
    SDL_ReleaseGPUBuffer(context.device(), vertexBuffer);
    SDL_ReleaseGPUBuffer(context.device(), indexBuffer);
    SDL_ReleaseGPUTexture(context.device(), digitAtlas);
    SDL_ReleaseGPUSampler(context.device(), digitSampler);
    instances.release(context);
    discs.release(context);
  }

  void upload(const Frame& frame, SDL_GPUCopyPass* copy) override
  {
    for (auto& b : buckets) b.clear();
    discList.clear();

    for (const MatchFigure& f : frame.scene.figures)
    {
      const float s = f.scale;
      const float b = f.bulk;
      const auto shirt = linearColor(f.shirt);
      const auto trim = linearColor(f.trim);
      const auto shorts = linearColor(f.shorts);
      const auto socks = linearColor(f.socks);
      const auto skin = linearColor(f.skin);
      const auto hair = linearColor(f.hair);
      const auto boots = linearColor(f.boots);
      const auto hands = linearColor(f.hands);
      const auto print = linearColor(f.print);
      const float gkFlag = f.goalkeeper ? 1.0F : 0.0F;
      const float seed = static_cast<float>(f.seed & 0xFFFFU) / 65535.0F;

      // Ground contact AO disc under each standing/running figure.
      const float lift = std::max(0.0F, f.pelvis.z - 0.90F * s);
      const float ao =
          std::clamp(style.detail[2] * std::exp(-lift * 1.4F), 0.0F, 0.5F);
      if (ao > 0.03F)
      {
        discList.push_back(
            {.posRadius = {f.root.x, f.root.y, 0.012F, 0.44F * s},
             .alpha = {ao, 0.0F, 0.0F, 0.0F}});
      }

      // Enforce a strictly right-handed basis (det > 0) for closed-mesh
      // backface culling on torso, pelvis and head.
      const auto ensureRightHanded = [](Vec3 side, Vec3 fwd, Vec3 up)
      {
        return RenderMath::dot(RenderMath::cross(side, fwd), up) < 0.0F
                   ? side * -1.0F
                   : side;
      };

      // 1. Torso (jersey + collar + trim + back squad number).
      const Vec3 torsoAxis = f.chest - f.waist;
      const float torsoHalf =
          std::max(RenderMath::length(torsoAxis) * 0.52F, 0.12F);
      const Vec3 torsoCentre = (f.waist + f.chest) * 0.5F;
      const Vec3 torsoUp = RenderMath::normalize(torsoAxis);
      const Vec3 torsoSide =
          ensureRightHanded(f.torsoSide, f.torsoForward, torsoUp);
      buckets[MESH_TORSO].push_back({
          .origin = {torsoCentre.x, torsoCentre.y, torsoCentre.z, torsoHalf},
          .axisX = {torsoSide.x, torsoSide.y, torsoSide.z, 0.195F * b * s},
          .axisY = {f.torsoForward.x, f.torsoForward.y, f.torsoForward.z,
                    0.185F * b * s},
          .axisZ = {torsoUp.x, torsoUp.y, torsoUp.z, PART_TORSO},
          .primary = shirt,
          .secondary = trim,
          .accent = print,
          .extra = {f.touchline ? 0.0F : static_cast<float>(f.number), gkFlag,
                    seed, 0.0F},
      });

      // 2. Pelvis / Shorts waist block.
      const Vec3 pelvAxis = f.waist - f.pelvis;
      const float pelvHalf =
          std::max(RenderMath::length(pelvAxis) * 0.62F, 0.09F);
      const Vec3 pelvCentre = (f.pelvis + f.waist) * 0.5F;
      const Vec3 pelvSide = ensureRightHanded(f.side, f.forward, f.up);
      buckets[MESH_TORSO].push_back({
          .origin = {pelvCentre.x, pelvCentre.y, pelvCentre.z, pelvHalf},
          .axisX = {pelvSide.x, pelvSide.y, pelvSide.z, 0.175F * b * s},
          .axisY = {f.forward.x, f.forward.y, f.forward.z, 0.165F * b * s},
          .axisZ = {f.up.x, f.up.y, f.up.z, PART_SHORTS_PELVIS},
          .primary = shorts,
          .secondary = trim,
          .accent = shorts,
          .extra = {0.0F, gkFlag, seed, 0.0F},
      });

      // 3. Neck + Sculpted Head (realistic athletic proportions).
      auto tonedSkin = skin;
      for (std::size_t c = 0; c < 3; ++c) tonedSkin[c] *= 0.82F;
      addCapsule(f.chest - f.torsoUp * (0.02F * s),
                 f.headCentre - f.torsoUp * (0.055F * s), 0.048F * s,
                 0.042F * s, PART_CAPSULE_PLAIN, tonedSkin, tonedSkin,
                 tonedSkin, 0.0F);
      const Vec3 headSide =
          ensureRightHanded(f.torsoSide, f.torsoForward, f.torsoUp);
      buckets[MESH_HEAD].push_back({
          .origin = {f.headCentre.x, f.headCentre.y, f.headCentre.z,
                     0.103F * s},
          .axisX = {headSide.x, headSide.y, headSide.z, 0.080F * s},
          .axisY = {f.torsoForward.x, f.torsoForward.y, f.torsoForward.z,
                    0.092F * s},
          .axisZ = {f.torsoUp.x, f.torsoUp.y, f.torsoUp.z, PART_HEAD},
          .primary = tonedSkin,
          .secondary = hair,
          .accent = hair,
          .extra = {0.0F, static_cast<float>(f.hairStyle),
                    f.beard ? 1.0F : 0.0F, seed},
      });

      // 4. Tapered limbs: thighs, shins/socks, boots, upper arms, forearms.
      for (std::size_t side = 0; side < 2; ++side)
      {
        addCapsule(f.hip[side], f.knee[side], 0.098F * b * s, 0.062F * b * s,
                   PART_THIGH, shorts, tonedSkin, trim,
                   f.touchline ? 1.0F : 0.0F);
        addCapsule(f.knee[side], f.ankle[side], 0.066F * b * s, 0.041F * b * s,
                   PART_SHIN, socks, tonedSkin, trim,
                   f.touchline ? 1.0F : 0.0F);

        // Sculpted boot oriented along footForward.
        const Vec3 fFwd = RenderMath::normalize(f.footForward[side]);
        const Vec3 fUp{.x = 0.0F, .y = 0.0F, .z = 1.0F};
        const Vec3 fSide = RenderMath::normalize(RenderMath::cross(fUp, fFwd));
        const Vec3 bUp = RenderMath::cross(fFwd, fSide);
        const Vec3 bootPos =
            f.ankle[side] + fFwd * (0.065F * s) - bUp * (0.035F * s);
        buckets[MESH_BOOT].push_back({
            .origin = {bootPos.x, bootPos.y, bootPos.z, 0.135F * s},
            .axisX = {fSide.x, fSide.y, fSide.z, 0.052F * s},
            .axisY = {bUp.x, bUp.y, bUp.z, 0.048F * s},
            .axisZ = {fFwd.x, fFwd.y, fFwd.z, PART_BOOT},
            .primary = boots,
            .secondary = trim,
            .accent = {0.05F, 0.05F, 0.06F, 1.0F},
            .extra = {0.0F, 0.0F, seed, 0.0F},
        });

        // Upper arm (jersey sleeve -> bare skin, or full sleeve for
        // GK/touchline).
        addCapsule(f.shoulder[side], f.elbow[side], 0.056F * b * s,
                   0.042F * b * s, PART_UPPER_ARM, shirt, skin, trim,
                   (f.goalkeeper || f.touchline) ? 1.0F : 0.0F);
        // Forearm + hands / keeper gloves.
        addCapsule(f.elbow[side], f.wrist[side], 0.040F * b * s,
                   f.goalkeeper ? 0.046F * s : 0.031F * b * s, PART_FOREARM,
                   (f.goalkeeper || f.touchline) ? shirt : skin, hands, trim,
                   gkFlag);
      }
    }

    // 5. True 3D rotating football + ground shadow disc.
    if (frame.scene.ballVisible)
    {
      const Vec3 bPos = frame.scene.ballCentre;
      const float r = frame.scene.ballRadius;
      buckets[MESH_BALL].push_back({
          .origin = {bPos.x, bPos.y, bPos.z, r},
          .axisX = {frame.scene.ballAxes[0].x, frame.scene.ballAxes[0].y,
                    frame.scene.ballAxes[0].z, r},
          .axisY = {frame.scene.ballAxes[1].x, frame.scene.ballAxes[1].y,
                    frame.scene.ballAxes[1].z, r},
          .axisZ = {frame.scene.ballAxes[2].x, frame.scene.ballAxes[2].y,
                    frame.scene.ballAxes[2].z, PART_BALL},
          .primary = {0.86F, 0.87F, 0.86F, 1.0F},
          .secondary = {0.04F, 0.05F, 0.08F, 1.0F},
          .accent = {0.82F, 0.18F, 0.08F, 1.0F},
          .extra = {0.0F, 0.0F, 0.0F, 0.0F},
      });
      const float bLift = std::max(0.0F, bPos.z - r);
      const float bAo =
          std::clamp(0.42F * std::exp(-bLift * 0.65F), 0.0F, 0.45F);
      if (bAo > 0.02F)
      {
        discList.push_back(
            {.posRadius = {bPos.x, bPos.y, 0.015F, r * (1.5F + bLift * 0.25F)},
             .alpha = {bAo, 0.0F, 0.0F, 0.0F}});
      }
    }

    // Flatten the 5 mesh buckets into one frame storage buffer.
    flat.clear();
    for (std::size_t m = 0; m < MESH_COUNT; ++m)
    {
      firstInstance[m] = static_cast<std::uint32_t>(flat.size());
      instanceCount[m] = static_cast<std::uint32_t>(buckets[m].size());
      flat.insert(flat.end(), buckets[m].begin(), buckets[m].end());
    }
    instances.uploadOf(frame.context, copy, flat);
    discs.uploadOf(frame.context, copy, discList);
  }

  void drawShadow(const Frame& /*frame*/, SDL_GPURenderPass* pass) override
  {
    SDL_BindGPUGraphicsPipeline(pass, shadowPipeline);
    drawAllMeshes(pass);
  }

  void drawOpaque(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &style, sizeof(style));
    const std::array<SDL_GPUTextureSamplerBinding, 2> bindings{{
        frame.shadowMap,
        {.texture = digitAtlas, .sampler = digitSampler},
    }};
    SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(),
                                static_cast<Uint32>(bindings.size()));
    drawAllMeshes(pass);
  }

  void drawTransparent(const Frame& /*frame*/, SDL_GPURenderPass* pass) override
  {
    if (discList.empty())
    {
      return;
    }
    SDL_BindGPUGraphicsPipeline(pass, discPipeline);
    SDL_GPUBuffer* buf = discs.get();
    SDL_BindGPUVertexStorageBuffers(pass, 0, &buf, 1);
    SDL_DrawGPUPrimitives(pass, 6, static_cast<Uint32>(discList.size()), 0, 0);
  }

 private:
  void addCapsule(Vec3 from, Vec3 to, float rFrom, float rTo, float kind,
                  const std::array<float, 4>& primary,
                  const std::array<float, 4>& secondary,
                  const std::array<float, 4>& accent, float extraFlag)
  {
    const Vec3 axis = to - from;
    const float len = RenderMath::length(axis);
    if (len < 1e-4F)
    {
      return;
    }
    const Vec3 along = axis * (1.0F / len);
    const Vec3 ref = std::abs(along.z) > 0.9F
                         ? Vec3{.x = 1.0F, .y = 0.0F, .z = 0.0F}
                         : Vec3{.x = 0.0F, .y = 0.0F, .z = 1.0F};
    const Vec3 a = RenderMath::normalize(RenderMath::cross(along, ref));
    const Vec3 b = RenderMath::cross(along, a);
    const Vec3 centre = (from + to) * 0.5F;
    buckets[MESH_CAPSULE].push_back({
        .origin = {centre.x, centre.y, centre.z, len * 0.5F},
        .axisX = {a.x, a.y, a.z, rFrom},
        .axisY = {b.x, b.y, b.z, rTo},
        .axisZ = {along.x, along.y, along.z, kind},
        .primary = primary,
        .secondary = secondary,
        .accent = accent,
        .extra = {0.0F, extraFlag, 0.0F, 0.0F},
    });
  }

  void drawAllMeshes(SDL_GPURenderPass* pass) const
  {
    if (flat.empty())
    {
      return;
    }
    const SDL_GPUBufferBinding vbind{.buffer = vertexBuffer, .offset = 0};
    const SDL_GPUBufferBinding ibind{.buffer = indexBuffer, .offset = 0};
    SDL_BindGPUVertexBuffers(pass, 0, &vbind, 1);
    SDL_BindGPUIndexBuffer(pass, &ibind, SDL_GPU_INDEXELEMENTSIZE_16BIT);
    SDL_GPUBuffer* storage = instances.get();
    SDL_BindGPUVertexStorageBuffers(pass, 0, &storage, 1);
    for (std::size_t m = 0; m < MESH_COUNT; ++m)
    {
      if (instanceCount[m] == 0U)
      {
        continue;
      }
      SDL_DrawGPUIndexedPrimitives(pass, slices[m].indexCount, instanceCount[m],
                                   slices[m].firstIndex, 0, firstInstance[m]);
    }
  }

  FigureStyle style = DEFAULT_STYLE;
  SDL_GPUGraphicsPipeline* pipeline = nullptr;
  SDL_GPUGraphicsPipeline* shadowPipeline = nullptr;
  SDL_GPUGraphicsPipeline* discPipeline = nullptr;
  SDL_GPUBuffer* vertexBuffer = nullptr;
  SDL_GPUBuffer* indexBuffer = nullptr;
  SDL_GPUTexture* digitAtlas = nullptr;
  SDL_GPUSampler* digitSampler = nullptr;
  std::array<MeshSlice, MESH_COUNT> slices{};
  StreamBuffer instances{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
  StreamBuffer discs{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
  std::array<std::vector<PartInstance>, MESH_COUNT> buckets;
  std::vector<PartInstance> flat;
  std::vector<ContactDisc> discList;
  std::array<std::uint32_t, MESH_COUNT> firstInstance{};
  std::array<std::uint32_t, MESH_COUNT> instanceCount{};
};
}  // namespace

std::unique_ptr<Pass> makeFigurePass()
{
  return std::make_unique<FigurePass>();
}
}  // namespace MatchGpu
