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
#include <numbers>
#include <string_view>
#include <vector>

#include "gui/render/gpu/gpu_passes.h"
#include "gui/render/match_render_3d_tuning.h"
#include "model/match_tuning.h"

namespace MatchGpu
{
namespace
{
using RenderMath::Vec3;

/** Tunable stadium materials and emission strengths (ready for style packs). */
struct StadiumStyle
{
  std::array<float, 4> concreteTint{0.072F, 0.078F, 0.090F, 1.0F};
  std::array<float, 4> roofUnderTint{0.044F, 0.050F, 0.062F, 1.0F};
  std::array<float, 4> roofTopTint{0.095F, 0.105F, 0.122F, 1.0F};
  std::array<float, 4> windowNightGlow{1.05F, 0.72F, 0.34F, 1.0F};
  /** x: night LED board boost, y: night floodlight lamp intensity,
   * z: stair stripe contrast, w: net twine opacity. */
  std::array<float, 4> strengths{0.82F, 9.6F, 0.55F, 0.74F};
  /** Club primary & trim linear colours for Tier-2 LED ribbon, banners,
   * Jumbotrons & roof trim, with w carrying reducedMotion (1 = freeze) and
   * crowd tension. */
  std::array<float, 4> clubPrimary{0.10F, 0.24F, 0.62F, 0.0F};
  std::array<float, 4> clubTrim{0.82F, 0.66F, 0.14F, 0.0F};
  std::array<float, 4> awayPrimary{0.68F, 0.12F, 0.14F, 0.0F};
  std::array<float, 4> awayTrim{0.86F, 0.86F, 0.86F, 0.0F};
};

constexpr StadiumStyle DEFAULT_STYLE{};

constexpr float MAT_CONCRETE = 0.0F;
constexpr float MAT_TERRACE = 1.0F;
constexpr float MAT_ROOF_UNDER = 2.0F;
constexpr float MAT_ROOF_TOP = 3.0F;
constexpr float MAT_WINDOW = 4.0F;
constexpr float MAT_MAST = 5.0F;
constexpr float MAT_LAMP_PANEL = 6.0F;
constexpr float MAT_GOAL_POST = 7.0F;
constexpr float MAT_BANNER = 8.0F;
constexpr float MAT_AD_BOARD = 9.0F;
constexpr float MAT_ROOF_STRIP = 10.0F;
constexpr float MAT_FASCIA = 11.0F;
constexpr float MAT_SCREEN = 12.0F;
constexpr float MAT_TIER_LED = 13.0F;

constexpr std::uint32_t BOARD_ATLAS_W = 1024;
constexpr std::uint32_t BOARD_ROW_H = 64;
constexpr std::uint32_t BOARD_ROWS = 8;
constexpr std::uint32_t BOARD_ATLAS_H = BOARD_ROW_H * BOARD_ROWS;

struct StadiumVertex
{
  std::array<float, 3> pos{};
  std::array<float, 3> normal{};
  std::array<float, 2> uv{};
  std::array<float, 4> color{};  // rgb linear albedo, a material ID
};

struct NetVertex
{
  std::array<float, 3> pos{};
  std::array<float, 3> normal{};
  std::array<float, 2> uv{};
  std::array<float, 4> meta{};  // rgb tint, a kind (0 net, 1 perspex, 2 flag)
};

struct NetUniforms
{
  std::array<float, 4> impact{0.0F, 0.0F, 0.0F, -1.0F};
  std::array<float, 4> params{0.0F, 0.74F, 1.0F, 0.0F};
};

/** One cullable draw batch (an individual stand section, tower, goal, etc.). */
struct DrawBatch
{
  std::uint32_t first = 0;
  std::uint32_t count = 0;
  Stadium3D::Side side = Stadium3D::Side::NONE;
  bool castNightShadow = false;
  Vec3 aabbMin{};
  Vec3 aabbMax{};
};

std::array<std::uint8_t, 7> glyph5x7(char ch)
{
  switch (ch)
  {
    case 'A':
      return {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    case 'B':
      return {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E};
    case 'C':
      return {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E};
    case 'D':
      return {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E};
    case 'E':
      return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
    case 'F':
      return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10};
    case 'G':
      return {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F};
    case 'H':
      return {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    case 'I':
      return {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
    case 'K':
      return {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11};
    case 'L':
      return {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
    case 'M':
      return {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
    case 'N':
      return {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11};
    case 'O':
      return {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    case 'P':
      return {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10};
    case 'Q':
      return {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D};
    case 'R':
      return {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
    case 'S':
      return {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
    case 'T':
      return {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
    case 'U':
      return {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    case 'V':
      return {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04};
    case 'W':
      return {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11};
    case 'X':
      return {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11};
    case 'Y':
      return {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04};
    default:
      return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  }
}

std::vector<std::byte> bakeBoardAtlas()
{
  std::vector<std::byte> pixels(
      static_cast<std::size_t>(BOARD_ATLAS_W) * BOARD_ATLAS_H * 4U,
      std::byte{0});
  const auto putPx = [&](std::uint32_t x, std::uint32_t y, std::uint8_t r,
                         std::uint8_t g, std::uint8_t b)
  {
    if (x >= BOARD_ATLAS_W || y >= BOARD_ATLAS_H) return;
    const std::size_t i =
        ((static_cast<std::size_t>(y) * BOARD_ATLAS_W) + x) * 4U;
    pixels[i + 0U] = static_cast<std::byte>(r);
    pixels[i + 1U] = static_cast<std::byte>(g);
    pixels[i + 2U] = static_cast<std::byte>(b);
    pixels[i + 3U] = std::byte{255};
  };
  const auto ch = [](ImU32 col, int shift)
  { return static_cast<std::uint8_t>((col >> shift) & 0xFFU); };

  for (std::uint32_t s = 0; s < BOARD_ROWS; ++s)
  {
    const Stadium3D::SponsorStyle& sp = Stadium3D::SPONSORS[s];
    const std::uint8_t br = ch(sp.background, IM_COL32_R_SHIFT);
    const std::uint8_t bg = ch(sp.background, IM_COL32_G_SHIFT);
    const std::uint8_t bb = ch(sp.background, IM_COL32_B_SHIFT);
    const std::uint8_t fr = ch(sp.foreground, IM_COL32_R_SHIFT);
    const std::uint8_t fg = ch(sp.foreground, IM_COL32_G_SHIFT);
    const std::uint8_t fb = ch(sp.foreground, IM_COL32_B_SHIFT);
    const std::uint32_t y0 = s * BOARD_ROW_H;

    for (std::uint32_t ly = 0; ly < BOARD_ROW_H; ++ly)
    {
      const bool border = ly < 3U || ly >= BOARD_ROW_H - 3U;
      for (std::uint32_t lx = 0; lx < BOARD_ATLAS_W; ++lx)
      {
        const bool endAccent =
            (lx >= 24U && lx < 42U) ||
            (lx >= BOARD_ATLAS_W - 42U && lx < BOARD_ATLAS_W - 24U);
        const bool diagStripe = ((lx + ly) >= 54U && (lx + ly) < 62U) ||
                                ((BOARD_ATLAS_W - 1U - lx + ly) >= 54U &&
                                 (BOARD_ATLAS_W - 1U - lx + ly) < 62U);
        if (border)
          putPx(lx, y0 + ly, br / 3U, bg / 3U, bb / 3U);
        else if (endAccent || diagStripe)
          putPx(lx, y0 + ly, fr, fg, fb);
        else
          putPx(lx, y0 + ly, br, bg, bb);
      }
    }

    const std::string_view text(sp.text);
    constexpr std::uint32_t PX = 5;
    constexpr std::uint32_t PY = 5;
    constexpr std::uint32_t ADV = 6 * PX;
    const std::uint32_t textW =
        static_cast<std::uint32_t>(text.size()) * ADV - PX;
    const std::uint32_t textH = 7U * PY;
    const std::uint32_t startY = y0 + ((BOARD_ROW_H - textH) / 2U);
    for (const std::uint32_t cx :
         {BOARD_ATLAS_W / 4U, (BOARD_ATLAS_W * 3U) / 4U})
    {
      const std::uint32_t startX = cx > textW / 2U ? cx - (textW / 2U) : 64U;
      for (std::size_t ci = 0; ci < text.size(); ++ci)
      {
        const auto rows = glyph5x7(text[ci]);
        const std::uint32_t gx = startX + static_cast<std::uint32_t>(ci) * ADV;
        for (std::uint32_t gy = 0; gy < 7U; ++gy)
        {
          for (std::uint32_t bx = 0; bx < 5U; ++bx)
          {
            if (((rows[gy] >> (4U - bx)) & 1U) == 0U) continue;
            for (std::uint32_t dy = 0; dy < PY; ++dy)
              for (std::uint32_t dx = 0; dx < PX; ++dx)
                putPx(gx + bx * PX + dx, startY + gy * PY + dy, fr, fg, fb);
          }
        }
      }
    }
  }
  return pixels;
}

void pushQuad(std::vector<StadiumVertex>& out,
              const std::array<Vec3, 4>& corners, Vec3 normal,
              const std::array<std::array<float, 2>, 4>& uvs,
              const std::array<std::array<float, 4>, 4>& colors)
{
  const auto emit = [&](std::size_t i)
  {
    out.push_back({.pos = {corners[i].x, corners[i].y, corners[i].z},
                   .normal = {normal.x, normal.y, normal.z},
                   .uv = uvs[i],
                   .color = colors[i]});
  };
  emit(0);
  emit(1);
  emit(2);
  emit(0);
  emit(2);
  emit(3);
}

/** Structural 3D beam (rectangular cross-section) between `a` and `b`. */
void pushBeam(std::vector<StadiumVertex>& out, Vec3 a, Vec3 b, float halfW,
              float halfH, std::array<float, 4> col)
{
  const Vec3 axis = b - a;
  const float len = RenderMath::length(axis);
  if (len < 1e-3F) return;
  const Vec3 along = axis * (1.0F / len);
  const Vec3 upRef = std::abs(along.z) > 0.92F
                         ? Vec3{.x = 1.0F, .y = 0.0F, .z = 0.0F}
                         : Vec3{.x = 0.0F, .y = 0.0F, .z = 1.0F};
  const Vec3 right = RenderMath::normalize(RenderMath::cross(along, upRef));
  const Vec3 up = RenderMath::cross(right, along);
  const Vec3 r = right * halfW;
  const Vec3 u = up * halfH;
  const std::array<Vec3, 4> ringA{a - r - u, a + r - u, a + r + u, a - r + u};
  const std::array<Vec3, 4> ringB{b - r - u, b + r - u, b + r + u, b - r + u};
  const std::array<Vec3, 4> norms{up * -1.0F, right, up, right * -1.0F};
  for (std::size_t i = 0; i < 4; ++i)
  {
    const std::size_t j = (i + 1U) % 4U;
    pushQuad(out, {ringA[i], ringA[j], ringB[j], ringB[i]}, norms[i],
             {{{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, len}, {0.0F, len}}},
             {col, col, col, col});
  }
}

void pushCylinder(std::vector<StadiumVertex>& out, Vec3 a, Vec3 b, float radius,
                  std::array<float, 4> color, int sides = 12)
{
  const Vec3 axis = b - a;
  const float len = RenderMath::length(axis);
  if (len < 1e-4F) return;
  const Vec3 along = axis * (1.0F / len);
  const Vec3 ref = std::abs(along.z) > 0.9F
                       ? Vec3{.x = 1.0F, .y = 0.0F, .z = 0.0F}
                       : Vec3{.x = 0.0F, .y = 0.0F, .z = 1.0F};
  const Vec3 u = RenderMath::normalize(RenderMath::cross(along, ref));
  const Vec3 v = RenderMath::cross(along, u);
  const float twoPi = 2.0F * std::numbers::pi_v<float>;
  for (int i = 0; i < sides; ++i)
  {
    const float t0 = twoPi * static_cast<float>(i) / static_cast<float>(sides);
    const float t1 =
        twoPi * static_cast<float>(i + 1) / static_cast<float>(sides);
    const Vec3 n0 = u * std::cos(t0) + v * std::sin(t0);
    const Vec3 n1 = u * std::cos(t1) + v * std::sin(t1);
    const Vec3 p0 = a + n0 * radius;
    const Vec3 p1 = a + n1 * radius;
    const Vec3 p2 = b + n1 * radius;
    const Vec3 p3 = b + n0 * radius;
    const auto emit = [&](Vec3 p, Vec3 n, float su, float sv)
    {
      out.push_back({.pos = {p.x, p.y, p.z},
                     .normal = {n.x, n.y, n.z},
                     .uv = {su, sv},
                     .color = color});
    };
    emit(p0, n0, static_cast<float>(i), 0.0F);
    emit(p1, n1, static_cast<float>(i + 1), 0.0F);
    emit(p2, n1, static_cast<float>(i + 1), len);
    emit(p0, n0, static_cast<float>(i), 0.0F);
    emit(p2, n1, static_cast<float>(i + 1), len);
    emit(p3, n0, static_cast<float>(i), len);
  }
}

void pushBox(std::vector<StadiumVertex>& out, const Stadium3D::Box& box,
             float material)
{
  std::array<float, 4> col = linearColor(box.color);
  col[3] = material;
  for (const auto& f : Stadium3D::BOX_FACES)
  {
    const std::array<Vec3, 4> c{box.corners[f[0]], box.corners[f[1]],
                                box.corners[f[2]], box.corners[f[3]]};
    const Vec3 n =
        RenderMath::normalize(RenderMath::cross(c[1] - c[0], c[2] - c[0]));
    const float w = RenderMath::length(c[1] - c[0]);
    const float h = RenderMath::length(c[3] - c[0]);
    pushQuad(out, c, n, {{{0.0F, 0.0F}, {w, 0.0F}, {w, h}, {0.0F, h}}},
             {col, col, col, col});
  }
}

/** Builds a realistic 4-leg tapered steel lattice floodlight tower + gantry. */
void pushLatticeTower(std::vector<StadiumVertex>& out, Vec3 baseCentre,
                      float height)
{
  const std::array<float, 4> steel{0.15F, 0.17F, 0.20F, MAT_MAST};
  constexpr int BAYS = 9;
  const float baseHalf = 1.45F;
  const float topHalf = 0.72F;
  const auto corner = [&](int bay, int c)
  {
    const float t = static_cast<float>(bay) / static_cast<float>(BAYS);
    const float h = std::lerp(baseHalf, topHalf, t);
    const float sx = (c == 1 || c == 2) ? h : -h;
    const float sy = (c >= 2) ? h : -h;
    return Vec3{
        .x = baseCentre.x + sx, .y = baseCentre.y + sy, .z = t * height};
  };
  for (int c = 0; c < 4; ++c)
  {
    pushBeam(out, corner(0, c), corner(BAYS, c), 0.13F, 0.13F, steel);
  }
  for (int bay = 1; bay <= BAYS; ++bay)
  {
    for (int c = 0; c < 4; ++c)
    {
      const int next = (c + 1) % 4;
      const Vec3 b0 = corner(bay - 1, c);
      const Vec3 b1 = corner(bay - 1, next);
      const Vec3 t0 = corner(bay, c);
      const Vec3 t1 = corner(bay, next);
      pushBeam(out, t0, t1, 0.07F, 0.07F, steel);
      // Alternating diagonal X-bracing creates authentic silhouette against
      // sky.
      pushBeam(out, b0, t1, 0.055F, 0.055F, steel);
      if (bay >= BAYS - 4)
      {
        pushBeam(out, b1, t0, 0.055F, 0.055F, steel);
      }
    }
  }
}

float materialForSectionFace(std::size_t localIndex)
{
  switch (localIndex)
  {
    case 1:
      return MAT_ROOF_UNDER;
    case 2:
    case 5:
      return MAT_TERRACE;
    case 4:
      return MAT_WINDOW;
    case 7:
      return MAT_FASCIA;
    case 8:
      return MAT_ROOF_TOP;
    default:
      return MAT_CONCRETE;
  }
}

DrawBatch finalizeBatch(const std::vector<StadiumVertex>& verts,
                        std::uint32_t first, Stadium3D::Side side,
                        bool castNightShadow)
{
  DrawBatch batch{};
  batch.first = first;
  batch.count = static_cast<std::uint32_t>(verts.size()) - first;
  batch.side = side;
  batch.castNightShadow = castNightShadow;
  constexpr float INF = std::numeric_limits<float>::max();
  batch.aabbMin = {INF, INF, INF};
  batch.aabbMax = {-INF, -INF, -INF};
  for (std::uint32_t i = first; i < verts.size(); ++i)
  {
    const auto& p = verts[i].pos;
    batch.aabbMin.x = std::min(batch.aabbMin.x, p[0]);
    batch.aabbMin.y = std::min(batch.aabbMin.y, p[1]);
    batch.aabbMin.z = std::min(batch.aabbMin.z, p[2]);
    batch.aabbMax.x = std::max(batch.aabbMax.x, p[0]);
    batch.aabbMax.y = std::max(batch.aabbMax.y, p[1]);
    batch.aabbMax.z = std::max(batch.aabbMax.z, p[2]);
  }
  return batch;
}

/** Stadium architecture with per-section 3D frustum culling, steel roof
 * trusses, lattice towers, LED boards, cylindrical goals and animated nets. */
class StadiumPass final : public Pass
{
 public:
  bool create(const Context& context) override
  {
    const std::vector<SDL_GPUVertexBufferDescription> vbuf{
        {.slot = 0,
         .pitch = sizeof(StadiumVertex),
         .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
         .instance_step_rate = 0}};
    const std::vector<SDL_GPUVertexAttribute> vattrs{
        {.location = 0,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = static_cast<Uint32>(offsetof(StadiumVertex, pos))},
        {.location = 1,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = static_cast<Uint32>(offsetof(StadiumVertex, normal))},
        {.location = 2,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
         .offset = static_cast<Uint32>(offsetof(StadiumVertex, uv))},
        {.location = 3,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,
         .offset = static_cast<Uint32>(offsetof(StadiumVertex, color))},
    };

    PipelineDesc opaque;
    opaque.vertex = "stadium.vert";
    opaque.fragment = "stadium.frag";
    opaque.vertexResources = {.uniformBuffers = 1};
    opaque.fragmentResources = {.samplers = 2, .uniformBuffers = 2};
    opaque.vertexBuffers = vbuf;
    opaque.vertexAttributes = vattrs;
    opaque.cull = SDL_GPU_CULLMODE_NONE;
    opaquePipeline = context.pipeline(opaque);

    PipelineDesc shadow = opaque;
    shadow.vertex = "stadium_shadow.vert";
    shadow.fragment.clear();
    shadow.vertexResources = {.uniformBuffers = 2};
    shadow.fragmentResources = {};
    shadow.shadow = true;
    shadowPipeline = context.pipeline(shadow);

    const std::vector<SDL_GPUVertexBufferDescription> netBuf{
        {.slot = 0,
         .pitch = sizeof(NetVertex),
         .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
         .instance_step_rate = 0}};
    const std::vector<SDL_GPUVertexAttribute> netAttrs{
        {.location = 0,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = static_cast<Uint32>(offsetof(NetVertex, pos))},
        {.location = 1,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = static_cast<Uint32>(offsetof(NetVertex, normal))},
        {.location = 2,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
         .offset = static_cast<Uint32>(offsetof(NetVertex, uv))},
        {.location = 3,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,
         .offset = static_cast<Uint32>(offsetof(NetVertex, meta))},
    };
    PipelineDesc netDesc;
    netDesc.vertex = "stadium_net.vert";
    netDesc.fragment = "stadium_net.frag";
    netDesc.vertexResources = {.uniformBuffers = 2};
    netDesc.fragmentResources = {.samplers = 1, .uniformBuffers = 2};
    netDesc.vertexBuffers = netBuf;
    netDesc.vertexAttributes = netAttrs;
    netDesc.cull = SDL_GPU_CULLMODE_NONE;
    netDesc.blend = Blend::ALPHA;
    netDesc.depthWrite = false;
    netPipeline = context.pipeline(netDesc);

    const std::vector<std::byte> atlas = bakeBoardAtlas();
    boardAtlas = context.texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB,
                                 BOARD_ATLAS_W, BOARD_ATLAS_H, atlas, true);
    boardSampler =
        context.sampler(SDL_GPU_FILTER_LINEAR,
                        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, true, false);
    return opaquePipeline != nullptr && shadowPipeline != nullptr &&
           netPipeline != nullptr && boardAtlas != nullptr &&
           boardSampler != nullptr;
  }

  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), opaquePipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), shadowPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), netPipeline);
    SDL_ReleaseGPUTexture(context.device(), boardAtlas);
    SDL_ReleaseGPUSampler(context.device(), boardSampler);
    if (opaqueBuffer != nullptr)
    {
      SDL_ReleaseGPUBuffer(context.device(), opaqueBuffer);
    }
    if (netBuffer != nullptr)
    {
      SDL_ReleaseGPUBuffer(context.device(), netBuffer);
    }
  }

  void upload(const Frame& frame, SDL_GPUCopyPass* /*copy*/) override
  {
    if (frame.scene.geometry == nullptr ||
        (opaqueBuffer != nullptr &&
         frame.scene.geometryRevision == builtRevision))
    {
      return;
    }
    rebuild(frame.context, *frame.scene.geometry);
    builtRevision = frame.scene.geometryRevision;
  }

  void drawStaticShadow(const Frame& /*frame*/,
                        SDL_GPURenderPass* pass) override
  {
    if (opaqueBuffer == nullptr || totalOpaqueVerts == 0U) return;
    SDL_BindGPUGraphicsPipeline(pass, shadowPipeline);
    const SDL_GPUBufferBinding binding{.buffer = opaqueBuffer, .offset = 0};
    SDL_BindGPUVertexBuffers(pass, 0, &binding, 1);
    SDL_DrawGPUPrimitives(pass, totalOpaqueVerts, 1, 0, 0);
  }

  void drawDynamicShadow(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    if (opaqueBuffer == nullptr || totalOpaqueVerts == 0U) return;
    // In sunlit/sunset/overcast modes, static stadium shadows are pre-baked
    // into the cached sun shadow map once instead of re-rasterized each frame.
    const bool hasSun = frame.uniforms.lightPosition[0][3] < 0.5F;
    if (hasSun)
    {
      return;
    }
    SDL_BindGPUGraphicsPipeline(pass, shadowPipeline);
    const SDL_GPUBufferBinding binding{.buffer = opaqueBuffer, .offset = 0};
    SDL_BindGPUVertexBuffers(pass, 0, &binding, 1);
    for (const DrawBatch& b : batches)
    {
      if (b.castNightShadow && b.count > 0U)
      {
        SDL_DrawGPUPrimitives(pass, b.count, 1, b.first, 0);
      }
    }
  }

  void drawOpaque(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    if (opaqueBuffer == nullptr || batches.empty()) return;
    StadiumStyle active = style;
    active.clubPrimary = linearColor(frame.scene.kits.home.shirt);
    active.clubPrimary[3] = frame.scene.reducedMotion ? 1.0F : 0.0F;
    active.clubTrim = linearColor(frame.scene.kits.home.trim);
    active.clubTrim[3] =
        std::max(frame.scene.crowdTension, frame.scene.crowdCelebration);
    active.awayPrimary = linearColor(frame.scene.kits.away.shirt);
    active.awayTrim = linearColor(frame.scene.kits.away.trim);
    SDL_BindGPUGraphicsPipeline(pass, opaquePipeline);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &active, sizeof(active));
    const std::array<SDL_GPUTextureSamplerBinding, 2> bindings{{
        frame.shadowMap,
        {.texture = boardAtlas, .sampler = boardSampler},
    }};
    SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(),
                                static_cast<Uint32>(bindings.size()));
    const SDL_GPUBufferBinding vbinding{.buffer = opaqueBuffer, .offset = 0};
    SDL_BindGPUVertexBuffers(pass, 0, &vbinding, 1);

    using S = MatchRender3DTuning::Stands;
    constexpr float LENGTH = MatchTuning::Pitch::MATCH_LENGTH_METRES;
    constexpr float WIDTH = MatchTuning::Pitch::MATCH_WIDTH_METRES;
    const Vec3 eye = frame.scene.eye;
    const Frustum frustum =
        Frustum::fromViewProjection(frame.uniforms.viewProjection);
    const auto visibleSide = [&](Stadium3D::Side side)
    {
      using enum Stadium3D::Side;
      if (side == SOUTH && eye.y < -S::SIDE_FRONT) return false;
      if (side == NORTH && eye.y > WIDTH + S::SIDE_FRONT) return false;
      if (side == WEST && eye.x < -S::END_FRONT) return false;
      if (side == EAST && eye.x > LENGTH + S::END_FRONT) return false;
      return true;
    };

    // Per-section 3D frustum culling: skip every stand section, tower, board
    // run, or goal that lies completely outside the camera frustum.
    for (const DrawBatch& b : batches)
    {
      if (b.count > 0U && visibleSide(b.side) &&
          frustum.intersectsBox(b.aabbMin, b.aabbMax))
      {
        SDL_DrawGPUPrimitives(pass, b.count, 1, b.first, 0);
      }
    }
  }

  void drawTransparent(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    if (netBuffer == nullptr || totalNetVerts == 0U) return;
    NetUniforms netUni{};
    if (frame.scene.goalActive)
    {
      netUni.impact = {frame.scene.goalImpact.x, frame.scene.goalImpact.y,
                       frame.scene.goalImpact.z, frame.scene.goalSeconds};
    }
    netUni.params = {frame.scene.reducedMotion ? 1.0F : 0.0F,
                     style.strengths[3], 1.0F, 0.0F};
    SDL_BindGPUGraphicsPipeline(pass, netPipeline);
    SDL_PushGPUVertexUniformData(frame.commands, 1, &netUni, sizeof(netUni));
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &netUni, sizeof(netUni));
    SDL_BindGPUFragmentSamplers(pass, 0, &frame.shadowMap, 1);
    const SDL_GPUBufferBinding vbinding{.buffer = netBuffer, .offset = 0};
    SDL_BindGPUVertexBuffers(pass, 0, &vbinding, 1);
    SDL_DrawGPUPrimitives(pass, totalNetVerts, 1, 0, 0);
  }

 private:
  void rebuild(const Context& context, const Stadium3D::Geometry& geom)
  {
    if (opaqueBuffer != nullptr)
    {
      SDL_ReleaseGPUBuffer(context.device(), opaqueBuffer);
      opaqueBuffer = nullptr;
    }
    if (netBuffer != nullptr)
    {
      SDL_ReleaseGPUBuffer(context.device(), netBuffer);
      netBuffer = nullptr;
    }
    batches.clear();
    std::vector<StadiumVertex> verts;
    std::vector<NetVertex> transparent;
    const std::array<float, 4> steelBeam{0.065F, 0.074F, 0.088F, MAT_MAST};
    const std::array<float, 4> railCol{0.18F, 0.20F, 0.24F, MAT_MAST};
    const std::array<float, 4> roofLed{1.0F, 0.96F, 0.88F, MAT_ROOF_STRIP};

    // 1. Each stand section & floodlight tower as its own frustum-cullable
    // batch.
    for (const Stadium3D::Section& section : geom.sections)
    {
      const auto first = static_cast<std::uint32_t>(verts.size());
      const bool isMast = section.side == Stadium3D::Side::NONE;
      const std::uint32_t count = section.faceEnd - section.faceBegin;

      if (isMast)
      {
        // Replace solid box mast with a realistic 4-leg open steel lattice
        // tower.
        pushLatticeTower(
            verts, {.x = section.centre.x, .y = section.centre.y, .z = 0.0F},
            MatchRender3DTuning::Floodlight::MAST_HEIGHT);
      }

      // Detect corner infill sections (lower tier narrows to a front point).
      bool isCornerSection = false;
      if (!isMast && count > 5U)
      {
        const Stadium3D::Face& lowerFace = geom.faces[section.faceBegin + 5U];
        isCornerSection = RenderMath::length(lowerFace.corners[1] -
                                             lowerFace.corners[0]) < 1.0F;
      }

      for (std::uint32_t fi = section.faceBegin; fi < section.faceEnd; ++fi)
      {
        const Stadium3D::Face& face = geom.faces[fi];
        const std::size_t local = fi - section.faceBegin;
        if (isMast && local + 2U < count)
        {
          // Skip the 4 solid box mast sides (replaced by open steel lattice).
          continue;
        }
        float mat = MAT_CONCRETE;
        if (isMast)
        {
          mat = (local + 1U == count) ? MAT_LAMP_PANEL : MAT_MAST;
        }
        else
        {
          mat = materialForSectionFace(local);
          if (local == 6U && section.side == Stadium3D::Side::WEST)
          {
            mat = MAT_BANNER;
          }
        }
        // Exact orthogonal metric UVs centered on each section's midline so
        // rectangles, trapezoids and triangular corners have zero distortion.
        const Vec3 botEdge = face.corners[1] - face.corners[0];
        const Vec3 topEdge = face.corners[2] - face.corners[3];
        const float botLen = RenderMath::length(botEdge);
        const float topLen = RenderMath::length(topEdge);
        if (botLen < 1e-4F && topLen < 1e-4F)
        {
          continue;
        }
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
        std::array<std::array<float, 2>, 4> uvs{};
        std::array<Vec3, 4> corners = face.corners;
        // Push executive skybox glazing 8 cm proud of the concourse wall so
        // the coplanar faces never Z-fight at broadcast distances.
        const Vec3 faceOffset = mat == MAT_WINDOW
                                    ? RenderMath::normalize(face.normal) * 0.08F
                                    : Vec3{};
        for (std::size_t k = 0; k < 4; ++k)
        {
          corners[k] = corners[k] + faceOffset;
          const Vec3 rel = face.corners[k] - midBottom;
          uvs[k] = {RenderMath::dot(rel, rowDir),
                    RenderMath::dot(rel, slopeDir)};
        }

        std::array<std::array<float, 4>, 4> cols{};
        for (std::size_t k = 0; k < 4; ++k)
        {
          if (mat == MAT_ROOF_UNDER)
            cols[k] = style.roofUnderTint;
          else if (mat == MAT_ROOF_TOP)
            cols[k] = style.roofTopTint;
          else if (mat == MAT_CONCRETE)
            cols[k] = style.concreteTint;
          else if (mat == MAT_FASCIA)
            cols[k] = {0.045F, 0.052F, 0.066F, 1.0F};
          else if (mat == MAT_TERRACE)
            cols[k] = {0.028F, 0.036F, 0.052F, 1.0F};
          else if (mat == MAT_MAST)
            cols[k] = {0.10F, 0.11F, 0.13F, 1.0F};
          else if (mat == MAT_LAMP_PANEL)
            cols[k] = {0.95F, 0.94F, 0.88F, 1.0F};
          else
            cols[k] = linearColor(face.colors[k]);
          cols[k][3] = mat;
        }
        pushQuad(verts, corners, face.normal, uvs, cols);

        // Hang a sleek modern corner LED Jumbotron below each corner roof
        // fascia so the upper stadium corners feel genuinely architectural.
        if (isCornerSection && mat == MAT_FASCIA && botLen > 8.0F)
        {
          const Vec3 inward = RenderMath::normalize(face.normal);
          const Vec3 sRight = RenderMath::normalize(botEdge);
          const Vec3 up{.x = 0.0F, .y = 0.0F, .z = 1.0F};
          const float halfW = std::min(6.4F, botLen * 0.36F);
          const float screenH = 4.6F;
          const Vec3 topCenter = midBottom + inward * 0.45F - up * 0.55F;
          const Vec3 botCenter = topCenter - up * screenH;
          // Two dark-steel suspension struts tying screen into roof girder.
          for (const float sx : {-halfW * 0.65F, halfW * 0.65F})
          {
            pushBeam(verts, topCenter + sRight * sx + up * 0.9F,
                     topCenter + sRight * sx - up * 0.15F, 0.18F, 0.18F,
                     steelBeam);
          }
          // Dark metallic outer bezel box around the screen.
          const std::array<float, 4> bezelCol{0.022F, 0.025F, 0.032F, MAT_MAST};
          const Vec3 bz0 = botCenter - sRight * (halfW + 0.32F) - up * 0.28F;
          const Vec3 bz1 = botCenter + sRight * (halfW + 0.32F) - up * 0.28F;
          const Vec3 bz2 = topCenter + sRight * (halfW + 0.32F) + up * 0.28F;
          const Vec3 bz3 = topCenter - sRight * (halfW + 0.32F) + up * 0.28F;
          pushQuad(verts, {bz0, bz1, bz2, bz3}, inward,
                   {{{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}}},
                   {bezelCol, bezelCol, bezelCol, bezelCol});
          const Vec3 backOff = inward * -0.42F;
          pushQuad(verts,
                   {bz1 + backOff, bz0 + backOff, bz3 + backOff, bz2 + backOff},
                   inward * -1.0F,
                   {{{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}}},
                   {bezelCol, bezelCol, bezelCol, bezelCol});
          // Illuminated LED screen face slightly proud of the bezel.
          const Vec3 scOff = inward * 0.06F;
          const std::array<float, 4> scrCol{1.0F, 1.0F, 1.0F, MAT_SCREEN};
          pushQuad(verts,
                   {botCenter - sRight * halfW + scOff,
                    botCenter + sRight * halfW + scOff,
                    topCenter + sRight * halfW + scOff,
                    topCenter - sRight * halfW + scOff},
                   inward,
                   {{{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}}},
                   {scrCol, scrCol, scrCol, scrCol});
        }

        // Add real 3D architectural cantilever roof trusses, front lip LED
        // strip lights, and safety handrails on every stand section.
        if (!isMast && mat == MAT_ROOF_UNDER)
        {
          // face.corners: 0=backLeft, 1=backRight, 2=frontRight, 3=frontLeft.
          const Vec3 drop{.x = 0.0F, .y = 0.0F, .z = -0.45F};
          for (const float t : {0.04F, 0.50F, 0.96F})
          {
            const Vec3 backP =
                RenderMath::lerp(face.corners[0], face.corners[1], t);
            const Vec3 frontP =
                RenderMath::lerp(face.corners[3], face.corners[2], t);
            pushBeam(verts, backP + drop, frontP + drop, 0.22F, 0.42F,
                     steelBeam);
            // Diagonal structural strut tying roof overhang back to upper wall.
            const Vec3 midP = RenderMath::lerp(backP, frontP, 0.58F);
            const Vec3 wallAnchor =
                backP + Vec3{.x = 0.0F, .y = 0.0F, .z = -4.2F};
            pushBeam(verts, wallAnchor, midP + drop, 0.14F, 0.14F, steelBeam);
          }
          // Longitudinal steel purlin & glowing architectural LED roof ribbon.
          const Vec3 lipL =
              face.corners[3] + Vec3{.x = 0.0F, .y = 0.0F, .z = -0.9F};
          const Vec3 lipR =
              face.corners[2] + Vec3{.x = 0.0F, .y = 0.0F, .z = -0.9F};
          pushBeam(verts, lipL, lipR, 0.16F, 0.20F, steelBeam);
          const Vec3 ledBackL =
              RenderMath::lerp(face.corners[3], face.corners[0], 0.07F) +
              Vec3{.x = 0.0F, .y = 0.0F, .z = -0.95F};
          const Vec3 ledBackR =
              RenderMath::lerp(face.corners[2], face.corners[1], 0.07F) +
              Vec3{.x = 0.0F, .y = 0.0F, .z = -0.95F};
          pushBeam(verts, ledBackL, ledBackR, 0.11F, 0.07F, roofLed);
        }
        else if (!isMast && local == 3U)
        {
          // Continuous bold Tier-2 glowing stadium LED ribbon board spanning
          // the upper concourse balcony fascia (z = 13.48 .. 14.52, cleanly
          // above the z = 13.40 executive skybox glazing across all 4 stands!).
          const Vec3 inward = RenderMath::normalize(face.normal);
          const Vec3 off = inward * 0.14F;
          const Vec3 ribbonDrop{.x = 0.0F, .y = 0.0F, .z = -1.02F};
          const Vec3 ribbonLift{.x = 0.0F, .y = 0.0F, .z = 0.04F};
          const float span =
              RenderMath::length(face.corners[2] - face.corners[3]);
          const std::array<float, 4> ledCol{1.0F, 1.0F, 1.0F, MAT_TIER_LED};
          pushQuad(verts,
                   {face.corners[3] + off + ribbonDrop,
                    face.corners[2] + off + ribbonDrop,
                    face.corners[2] + off + ribbonLift,
                    face.corners[3] + off + ribbonLift},
                   inward,
                   {{{0.0F, 0.0F}, {span, 0.0F}, {span, 1.0F}, {0.0F, 1.0F}}},
                   {ledCol, ledCol, ledCol, ledCol});

          // Supporter club banners draped along the lower concourse ledge
          // (z = 10.55 .. 11.45, right below the skybox glass) for authentic
          // European matchday stadium character!
          if (!isCornerSection && span > 4.0F)
          {
            const Vec3 bOff = inward * 0.12F;
            const Vec3 bBot{.x = 0.0F, .y = 0.0F, .z = 0.06F};
            const Vec3 bTop{.x = 0.0F, .y = 0.0F, .z = 0.94F};
            // Encode home (0) vs away (1) banner end in alpha? Use color tint:
            // flag channel via colorMat.r > 0.5 for away end.
            const bool isAwaySide = section.side == Stadium3D::Side::EAST;
            const std::array<float, 4> banCol{isAwaySide ? 1.0F : 0.0F, 1.0F,
                                              1.0F, MAT_BANNER};
            const Vec3 pL =
                RenderMath::lerp(face.corners[0], face.corners[1], 0.08F);
            const Vec3 pR =
                RenderMath::lerp(face.corners[0], face.corners[1], 0.92F);
            pushQuad(verts,
                     {pL + bOff + bBot, pR + bOff + bBot, pR + bOff + bTop,
                      pL + bOff + bTop},
                     inward,
                     {{{0.0F, 0.0F},
                       {span * 0.84F, 0.0F},
                       {span * 0.84F, 1.0F},
                       {0.0F, 1.0F}}},
                     {banCol, banCol, banCol, banCol});
          }

          // Slim metallic safety handrail along the upper-tier concourse edge.
          const Vec3 railUp{.x = 0.0F, .y = 0.0F, .z = 0.85F};
          pushBeam(verts, face.corners[3] + railUp, face.corners[2] + railUp,
                   0.05F, 0.05F, railCol);
        }
      }
      if (verts.size() > first)
      {
        // Floodlight masts sit outside the bowl behind the lamp heads and cast
        // no night pitch shadows; only goals, boards and dugouts cast night
        // shadows.
        batches.push_back(finalizeBatch(verts, first, section.side, false));
      }
    }

    // 2. Perimeter LED boards (split per 4 boards for clean frustum culling).
    using B = MatchRender3DTuning::Boards;
    for (std::size_t i = 0; i < geom.boards.size(); i += 4U)
    {
      const auto first = static_cast<std::uint32_t>(verts.size());
      const std::size_t end = std::min(i + 4U, geom.boards.size());
      for (std::size_t bi = i; bi < end; ++bi)
      {
        const Stadium3D::AdBoard& board = geom.boards[bi];
        const Vec3 up{.x = 0.0F, .y = 0.0F, .z = B::HEIGHT};
        const Vec3 b0 = board.origin;
        const Vec3 b1 = board.origin + board.right * board.length;
        const Vec3 b2 = b1 + up;
        const Vec3 b3 = b0 + up;
        const float row = static_cast<float>(board.sponsor % BOARD_ROWS);
        const float v0 = (row + 0.03F) / static_cast<float>(BOARD_ROWS);
        const float v1 = (row + 0.97F) / static_cast<float>(BOARD_ROWS);
        const std::array<float, 4> adCol{1.0F, 1.0F, 1.0F, MAT_AD_BOARD};
        // Ensure sponsor text always reads left-to-right from the pitch side!
        const bool flipU = RenderMath::dot(RenderMath::cross(board.right, up),
                                           board.normal) < 0.0F;
        const float uL = flipU ? 1.0F : 0.0F;
        const float uR = flipU ? 0.0F : 1.0F;
        pushQuad(verts, {b0, b1, b2, b3}, board.normal,
                 {{{uL, v1}, {uR, v1}, {uR, v0}, {uL, v0}}},
                 {adCol, adCol, adCol, adCol});
        const Vec3 depth = board.normal * -0.18F;
        const std::array<float, 4> backCol{0.032F, 0.035F, 0.042F,
                                           MAT_CONCRETE};
        pushQuad(verts, {b1 + depth, b0 + depth, b3 + depth, b2 + depth},
                 board.normal * -1.0F,
                 {{{0.0F, 0.0F},
                   {board.length, 0.0F},
                   {board.length, B::HEIGHT},
                   {0.0F, B::HEIGHT}}},
                 {backCol, backCol, backCol, backCol});
        pushQuad(verts, {b3, b2, b2 + depth, b3 + depth},
                 {.x = 0.0F, .y = 0.0F, .z = 1.0F},
                 {{{0.0F, 0.0F},
                   {board.length, 0.0F},
                   {board.length, 0.18F},
                   {0.0F, 0.18F}}},
                 {backCol, backCol, backCol, backCol});
      }
      batches.push_back(
          finalizeBatch(verts, first, Stadium3D::Side::NONE, true));
    }

    // 3. Touchline dugouts & tunnel portal.
    {
      const auto first = static_cast<std::uint32_t>(verts.size());
      for (const Stadium3D::Box& box : geom.fixtures)
      {
        const std::uint8_t alpha =
            static_cast<std::uint8_t>((box.color >> IM_COL32_A_SHIFT) & 0xFFU);
        if (alpha < 220U)
        {
          const auto col = linearColor(box.color);
          for (const auto& f : Stadium3D::BOX_FACES)
          {
            const std::array<Vec3, 4> c{box.corners[f[0]], box.corners[f[1]],
                                        box.corners[f[2]], box.corners[f[3]]};
            const Vec3 n = RenderMath::normalize(
                RenderMath::cross(c[1] - c[0], c[2] - c[0]));
            const auto emit = [&](std::size_t idx, float u, float v)
            {
              transparent.push_back({.pos = {c[idx].x, c[idx].y, c[idx].z},
                                     .normal = {n.x, n.y, n.z},
                                     .uv = {u, v},
                                     .meta = {col[0], col[1], col[2], 1.0F}});
            };
            emit(0, 0.0F, 0.0F);
            emit(1, 1.0F, 0.0F);
            emit(2, 1.0F, 1.0F);
            emit(0, 0.0F, 0.0F);
            emit(2, 1.0F, 1.0F);
            emit(3, 0.0F, 1.0F);
          }
        }
        else
        {
          pushBox(verts, box, MAT_CONCRETE);
        }
      }
      if (verts.size() > first)
      {
        batches.push_back(
            finalizeBatch(verts, first, Stadium3D::Side::NONE, true));
      }
    }

    // 4. Goals (1 batch per goal for culling) & animated woven nets.
    using G = MatchRender3DTuning::Goal;
    const std::array<float, 4> postCol{0.86F, 0.87F, 0.88F, MAT_GOAL_POST};
    const std::array<float, 4> rodCol{0.10F, 0.11F, 0.13F, MAT_MAST};
    const float postR = G::POST_SIZE * 0.5F;
    for (std::size_t gi = 0; gi < geom.goals.size(); ++gi)
    {
      const auto first = static_cast<std::uint32_t>(verts.size());
      const Stadium3D::Goal& goal = geom.goals[gi];
      const float lineX =
          gi == 0U ? 0.0F : MatchTuning::Pitch::MATCH_LENGTH_METRES;
      const float halfW = MatchTuning::Pitch::MATCH_WIDTH_METRES * 0.5F;
      const float yL = halfW - (G::WIDTH * 0.5F);
      const float yR = halfW + (G::WIDTH * 0.5F);
      pushCylinder(verts, {lineX, yL, 0.0F}, {lineX, yL, G::HEIGHT + postR},
                   postR, postCol);
      pushCylinder(verts, {lineX, yR, 0.0F}, {lineX, yR, G::HEIGHT + postR},
                   postR, postCol);
      pushCylinder(verts, {lineX, yL - postR, G::HEIGHT},
                   {lineX, yR + postR, G::HEIGHT}, postR, postCol);
      pushCylinder(verts, goal.supports[0][0], goal.supports[0][1], 0.032F,
                   rodCol, 8);
      pushCylinder(verts, goal.supports[1][0], goal.supports[1][1], 0.038F,
                   rodCol, 8);
      pushCylinder(verts, goal.supports[0][0], goal.supports[1][0], 0.032F,
                   rodCol, 8);
      pushCylinder(verts, goal.supports[0][1], goal.supports[1][1], 0.032F,
                   rodCol, 8);
      pushCylinder(verts, {lineX, yL, G::HEIGHT}, goal.supports[0][0], 0.032F,
                   rodCol, 8);
      pushCylinder(verts, {lineX, yR, G::HEIGHT}, goal.supports[0][1], 0.032F,
                   rodCol, 8);
      batches.push_back(
          finalizeBatch(verts, first, Stadium3D::Side::NONE, true));

      for (const Stadium3D::NetPanel& panel : goal.nets)
      {
        const Vec3 n = RenderMath::normalize(
            RenderMath::cross(panel.corners[1] - panel.corners[0],
                              panel.corners[3] - panel.corners[0]));
        const float spanU =
            RenderMath::length(panel.corners[1] - panel.corners[0]);
        const float spanV =
            RenderMath::length(panel.corners[3] - panel.corners[0]);
        const int segU = std::max(4, panel.columns / 2);
        const int segV = std::max(3, static_cast<int>(panel.rows));
        const auto at = [&](float u, float v)
        {
          const Vec3 top =
              RenderMath::lerp(panel.corners[0], panel.corners[1], u);
          const Vec3 bot =
              RenderMath::lerp(panel.corners[3], panel.corners[2], u);
          return RenderMath::lerp(top, bot, v);
        };
        for (int iv = 0; iv < segV; ++iv)
        {
          const float v0 = static_cast<float>(iv) / static_cast<float>(segV);
          const float v1 =
              static_cast<float>(iv + 1) / static_cast<float>(segV);
          for (int iu = 0; iu < segU; ++iu)
          {
            const float u0 = static_cast<float>(iu) / static_cast<float>(segU);
            const float u1 =
                static_cast<float>(iu + 1) / static_cast<float>(segU);
            const Vec3 p0 = at(u0, v0);
            const Vec3 p1 = at(u1, v0);
            const Vec3 p2 = at(u1, v1);
            const Vec3 p3 = at(u0, v1);
            const auto emit = [&](Vec3 p, float u, float v)
            {
              transparent.push_back({.pos = {p.x, p.y, p.z},
                                     .normal = {n.x, n.y, n.z},
                                     .uv = {u * spanU, v * spanV},
                                     .meta = {0.90F, 0.92F, 0.95F, 0.0F}});
            };
            emit(p0, u0, v0);
            emit(p1, u1, v0);
            emit(p2, u1, v1);
            emit(p0, u0, v0);
            emit(p2, u1, v1);
            emit(p3, u0, v1);
          }
        }
      }
    }

    // 5. Corner flag poles + animated cloth flags.
    using CF = MatchRender3DTuning::CornerFlag;
    const auto flagCol = linearColor(CF::FLAG_COLOR);
    for (const Vec3& corner : geom.cornerFlags)
    {
      const auto first = static_cast<std::uint32_t>(verts.size());
      pushCylinder(verts, corner,
                   corner + Vec3{.x = 0.0F, .y = 0.0F, .z = CF::POLE_HEIGHT},
                   0.022F, postCol, 8);
      batches.push_back(
          finalizeBatch(verts, first, Stadium3D::Side::NONE, false));

      const float zTop = CF::POLE_HEIGHT;
      const float zBot = CF::POLE_HEIGHT - CF::FLAG_HEIGHT;
      constexpr int SEGS = 6;
      for (int i = 0; i < SEGS; ++i)
      {
        const float u0 = static_cast<float>(i) / static_cast<float>(SEGS);
        const float u1 = static_cast<float>(i + 1) / static_cast<float>(SEGS);
        const Vec3 p0{corner.x + u0 * CF::FLAG_LENGTH, corner.y, zBot};
        const Vec3 p1{corner.x + u1 * CF::FLAG_LENGTH, corner.y, zBot};
        const Vec3 p2{corner.x + u1 * CF::FLAG_LENGTH, corner.y, zTop};
        const Vec3 p3{corner.x + u0 * CF::FLAG_LENGTH, corner.y, zTop};
        const auto emit = [&](Vec3 p, float u, float v)
        {
          transparent.push_back(
              {.pos = {p.x, p.y, p.z},
               .normal = {0.0F, -1.0F, 0.0F},
               .uv = {u, v},
               .meta = {flagCol[0], flagCol[1], flagCol[2], 2.0F}});
        };
        emit(p0, u0, 0.0F);
        emit(p1, u1, 0.0F);
        emit(p2, u1, 1.0F);
        emit(p0, u0, 0.0F);
        emit(p2, u1, 1.0F);
        emit(p3, u0, 1.0F);
      }
    }

    totalOpaqueVerts = static_cast<std::uint32_t>(verts.size());
    totalNetVerts = static_cast<std::uint32_t>(transparent.size());
    if (!verts.empty())
    {
      opaqueBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_VERTEX, verts);
    }
    if (!transparent.empty())
    {
      netBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_VERTEX, transparent);
    }
  }

  StadiumStyle style = DEFAULT_STYLE;
  SDL_GPUGraphicsPipeline* opaquePipeline = nullptr;
  SDL_GPUGraphicsPipeline* shadowPipeline = nullptr;
  SDL_GPUGraphicsPipeline* netPipeline = nullptr;
  SDL_GPUTexture* boardAtlas = nullptr;
  SDL_GPUSampler* boardSampler = nullptr;
  SDL_GPUBuffer* opaqueBuffer = nullptr;
  SDL_GPUBuffer* netBuffer = nullptr;
  std::vector<DrawBatch> batches;
  std::uint32_t totalOpaqueVerts = 0;
  std::uint32_t totalNetVerts = 0;
  std::uint32_t builtRevision = 0xFFFFFFFFU;
};
}  // namespace

std::unique_ptr<Pass> makeStadiumPass()
{
  return std::make_unique<StadiumPass>();
}
}  // namespace MatchGpu
