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
  std::array<float, 4> concreteTint{0.095F, 0.102F, 0.116F, 1.0F};
  std::array<float, 4> roofUnderTint{0.048F, 0.054F, 0.066F, 1.0F};
  std::array<float, 4> roofTopTint{0.12F, 0.13F, 0.15F, 1.0F};
  std::array<float, 4> windowNightGlow{0.85F, 0.62F, 0.32F, 1.0F};
  /** x: night LED board boost, y: night floodlight lamp intensity,
   * z: stair stripe contrast, w: net twine opacity. */
  std::array<float, 4> strengths{0.76F, 8.5F, 0.58F, 0.76F};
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
  std::array<float, 4>
      meta{};  // rgb colour/tint, a flags (0 net, 1 perspex, 2 flag)
};

struct NetUniforms
{
  /** xyz goal impact position, w goal seconds (< 0 if inactive). */
  std::array<float, 4> impact{0.0F, 0.0F, 0.0F, -1.0F};
  /** x reducedMotion (1 = frozen), y net opacity, z wind strength, w unused. */
  std::array<float, 4> params{0.0F, 0.78F, 1.0F, 0.0F};
};

struct DrawRange
{
  std::uint32_t first = 0;
  std::uint32_t count = 0;
};

/** Compact 5x7 uppercase bitmap glyphs for original fictional LED boards. */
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

/** Bakes a crisp 8-sponsor perimeter LED texture atlas (SRGB RGBA8). */
std::vector<std::byte> bakeBoardAtlas()
{
  std::vector<std::byte> pixels(
      static_cast<std::size_t>(BOARD_ATLAS_W) * BOARD_ATLAS_H * 4U,
      std::byte{0});
  const auto putPx = [&](std::uint32_t x, std::uint32_t y, std::uint8_t r,
                         std::uint8_t g, std::uint8_t b)
  {
    if (x >= BOARD_ATLAS_W || y >= BOARD_ATLAS_H)
    {
      return;
    }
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

    // Background with subtle dark frame and sleek graphic end bars.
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
        {
          putPx(lx, y0 + ly, br / 3U, bg / 3U, bb / 3U);
        }
        else if (endAccent || diagStripe)
        {
          putPx(lx, y0 + ly, fr, fg, fb);
        }
        else
        {
          putPx(lx, y0 + ly, br, bg, bb);
        }
      }
    }

    // Repeat sponsor text twice across the 8 m board for clean broadcast read.
    const std::string_view text(sp.text);
    constexpr std::uint32_t PX = 5;
    constexpr std::uint32_t PY = 5;
    constexpr std::uint32_t ADV = 6 * PX;
    const std::uint32_t textW =
        static_cast<std::uint32_t>(text.size()) * ADV - PX;
    const std::uint32_t textH = 7U * PY;
    const std::uint32_t startY = y0 + ((BOARD_ROW_H - textH) / 2U);
    const std::array<std::uint32_t, 2> centers{BOARD_ATLAS_W / 4U,
                                               (BOARD_ATLAS_W * 3U) / 4U};
    for (const std::uint32_t cx : centers)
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
            if (((rows[gy] >> (4U - bx)) & 1U) == 0U)
            {
              continue;
            }
            for (std::uint32_t dy = 0; dy < PY; ++dy)
            {
              for (std::uint32_t dx = 0; dx < PX; ++dx)
              {
                putPx(gx + bx * PX + dx, startY + gy * PY + dy, fr, fg, fb);
              }
            }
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

/** Smooth 12-sided cylinder between `a` and `b` for goalposts and poles. */
void pushCylinder(std::vector<StadiumVertex>& out, Vec3 a, Vec3 b, float radius,
                  std::array<float, 4> color, int sides = 12)
{
  const Vec3 axis = b - a;
  const float len = RenderMath::length(axis);
  if (len < 1e-4F)
  {
    return;
  }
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
             float material, std::array<float, 4> colorOverride = {})
{
  std::array<float, 4> col =
      colorOverride[3] > 0.0F ? colorOverride : linearColor(box.color);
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

/** Infers structural material from a StandBuilder section face index. */
float materialForSectionFace(std::size_t localIndex)
{
  // StandBuilder::buildSection emits 9 faces in fixed order:
  // 0 back wall, 1 roof under, 2 upper seats, 3 concourse wall,
  // 4 concourse window, 5 lower seats, 6 front wall/banner, 7 fascia, 8 roof
  // top.
  switch (localIndex)
  {
    case 1:
      return MAT_ROOF_UNDER;
    case 2:
    case 5:
      return MAT_TERRACE;
    case 4:
      return MAT_WINDOW;
    case 8:
      return MAT_ROOF_TOP;
    default:
      return MAT_CONCRETE;
  }
}

std::size_t sideBucket(Stadium3D::Side side)
{
  return static_cast<std::size_t>(side);
}

/** Stadium architecture, LED boards, goals, dugouts, masts and animated nets.
 */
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

  void drawShadow(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    if (opaqueBuffer == nullptr || totalOpaqueVerts == 0U)
    {
      return;
    }
    SDL_BindGPUGraphicsPipeline(pass, shadowPipeline);
    const SDL_GPUBufferBinding binding{.buffer = opaqueBuffer, .offset = 0};
    SDL_BindGPUVertexBuffers(pass, 0, &binding, 1);
    if (frame.scene.day)
    {
      // By day draw every stand (including behind the eye) so roofs cast real
      // sunlight shadows across the pitch and terraces.
      SDL_DrawGPUPrimitives(pass, totalOpaqueVerts, 1, 0, 0);
      return;
    }
    // At night the 58 m corner floodlights clear the roofs; only pitch-side
    // furniture (goals, boards, dugouts, masts) casts shadows onto the field.
    const DrawRange& pitchSide = sideRanges[sideBucket(Stadium3D::Side::NONE)];
    if (pitchSide.count > 0U)
    {
      SDL_DrawGPUPrimitives(pass, pitchSide.count, 1, pitchSide.first, 0);
    }
  }

  void drawOpaque(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    if (opaqueBuffer == nullptr || totalOpaqueVerts == 0U)
    {
      return;
    }
    SDL_BindGPUGraphicsPipeline(pass, opaquePipeline);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &style, sizeof(style));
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
    const auto visible = [&](Stadium3D::Side side)
    {
      using enum Stadium3D::Side;
      if (side == SOUTH && eye.y < -S::SIDE_FRONT) return false;
      if (side == NORTH && eye.y > WIDTH + S::SIDE_FRONT) return false;
      if (side == WEST && eye.x < -S::END_FRONT) return false;
      if (side == EAST && eye.x > LENGTH + S::END_FRONT) return false;
      return true;
    };
    for (std::size_t i = 0; i < sideRanges.size(); ++i)
    {
      const DrawRange& range = sideRanges[i];
      if (range.count > 0U && visible(static_cast<Stadium3D::Side>(i)))
      {
        SDL_DrawGPUPrimitives(pass, range.count, 1, range.first, 0);
      }
    }
  }

  void drawTransparent(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    if (netBuffer == nullptr || totalNetVerts == 0U)
    {
      return;
    }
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

    std::array<std::vector<StadiumVertex>, 5> buckets;
    std::vector<NetVertex> transparent;

    // 1. Stands, roofs, concourse boxes, and floodlight masts/heads.
    for (const Stadium3D::Section& section : geom.sections)
    {
      auto& out = buckets[sideBucket(section.side)];
      const bool isMast = section.side == Stadium3D::Side::NONE;
      const std::uint32_t count = section.faceEnd - section.faceBegin;
      for (std::uint32_t fi = section.faceBegin; fi < section.faceEnd; ++fi)
      {
        const Stadium3D::Face& face = geom.faces[fi];
        const std::size_t local = fi - section.faceBegin;
        float mat = MAT_CONCRETE;
        if (isMast)
        {
          // Last two faces of a floodlight section are the lamp housing back
          // and the glowing lamp panel front.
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
        const float w = RenderMath::length(face.corners[1] - face.corners[0]);
        const float h = RenderMath::length(face.corners[3] - face.corners[0]);
        const std::array<std::array<float, 2>, 4> uvs{
            {{0.0F, 0.0F}, {w, 0.0F}, {w, h}, {0.0F, h}}};

        // Use clean physical base colours (the GPU lights them dynamically!).
        std::array<std::array<float, 4>, 4> cols{};
        for (std::size_t k = 0; k < 4; ++k)
        {
          if (mat == MAT_ROOF_UNDER)
          {
            cols[k] = style.roofUnderTint;
          }
          else if (mat == MAT_ROOF_TOP)
          {
            cols[k] = style.roofTopTint;
          }
          else if (mat == MAT_CONCRETE)
          {
            cols[k] = style.concreteTint;
          }
          else if (mat == MAT_TERRACE)
          {
            // Deep architectural seating deck under the instanced crowd.
            cols[k] = {0.032F, 0.040F, 0.058F, 1.0F};
          }
          else if (mat == MAT_MAST)
          {
            cols[k] = {0.20F, 0.22F, 0.25F, 1.0F};
          }
          else if (mat == MAT_LAMP_PANEL)
          {
            cols[k] = {0.95F, 0.94F, 0.88F, 1.0F};
          }
          else
          {
            cols[k] = linearColor(face.colors[k]);
          }
          cols[k][3] = mat;
        }
        pushQuad(out, face.corners, face.normal, uvs, cols);
      }
    }

    auto& common = buckets[sideBucket(Stadium3D::Side::NONE)];

    // 2. Perimeter LED advertising boards (atlas front + dark structural back).
    using B = MatchRender3DTuning::Boards;
    for (const Stadium3D::AdBoard& board : geom.boards)
    {
      const Vec3 up{.x = 0.0F, .y = 0.0F, .z = B::HEIGHT};
      const Vec3 b0 = board.origin;
      const Vec3 b1 = board.origin + board.right * board.length;
      const Vec3 b2 = b1 + up;
      const Vec3 b3 = b0 + up;
      const float row = static_cast<float>(board.sponsor % BOARD_ROWS);
      const float v0 = (row + 0.03F) / static_cast<float>(BOARD_ROWS);
      const float v1 = (row + 0.97F) / static_cast<float>(BOARD_ROWS);
      const std::array<float, 4> adCol{1.0F, 1.0F, 1.0F, MAT_AD_BOARD};
      pushQuad(common, {b0, b1, b2, b3}, board.normal,
               {{{0.0F, v1}, {1.0F, v1}, {1.0F, v0}, {0.0F, v0}}},
               {adCol, adCol, adCol, adCol});
      // Solid dark rear housing & slim top cap so boards have real depth.
      const Vec3 depth = board.normal * -0.18F;
      const std::array<float, 4> backCol{0.035F, 0.038F, 0.045F, MAT_CONCRETE};
      pushQuad(common, {b1 + depth, b0 + depth, b3 + depth, b2 + depth},
               board.normal * -1.0F,
               {{{0.0F, 0.0F},
                 {board.length, 0.0F},
                 {board.length, B::HEIGHT},
                 {0.0F, B::HEIGHT}}},
               {backCol, backCol, backCol, backCol});
      pushQuad(common, {b3, b2, b2 + depth, b3 + depth},
               {.x = 0.0F, .y = 0.0F, .z = 1.0F},
               {{{0.0F, 0.0F},
                 {board.length, 0.0F},
                 {board.length, 0.18F},
                 {0.0F, 0.18F}}},
               {backCol, backCol, backCol, backCol});
    }

    // 3. Touchline dugouts & tunnel portal (opaque structure + perspex glass).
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
        pushBox(common, box, MAT_CONCRETE);
      }
    }

    // 4. Goals: true cylindrical posts, crossbar, stanchions & subdivided nets.
    using G = MatchRender3DTuning::Goal;
    const std::array<float, 4> postCol{0.86F, 0.87F, 0.88F, MAT_GOAL_POST};
    const std::array<float, 4> rodCol{0.12F, 0.13F, 0.15F, MAT_MAST};
    const float postR = G::POST_SIZE * 0.5F;
    for (std::size_t gi = 0; gi < geom.goals.size(); ++gi)
    {
      const Stadium3D::Goal& goal = geom.goals[gi];
      const float lineX =
          gi == 0U ? 0.0F : MatchTuning::Pitch::MATCH_LENGTH_METRES;
      const float halfW = MatchTuning::Pitch::MATCH_WIDTH_METRES * 0.5F;
      const float yL = halfW - (G::WIDTH * 0.5F);
      const float yR = halfW + (G::WIDTH * 0.5F);
      pushCylinder(common, {lineX, yL, 0.0F}, {lineX, yL, G::HEIGHT + postR},
                   postR, postCol);
      pushCylinder(common, {lineX, yR, 0.0F}, {lineX, yR, G::HEIGHT + postR},
                   postR, postCol);
      pushCylinder(common, {lineX, yL - postR, G::HEIGHT},
                   {lineX, yR + postR, G::HEIGHT}, postR, postCol);
      // Back top & base ground support bars + diagonal side stanchions.
      pushCylinder(common, goal.supports[0][0], goal.supports[0][1], 0.032F,
                   rodCol, 8);
      pushCylinder(common, goal.supports[1][0], goal.supports[1][1], 0.038F,
                   rodCol, 8);
      pushCylinder(common, goal.supports[0][0], goal.supports[1][0], 0.032F,
                   rodCol, 8);
      pushCylinder(common, goal.supports[0][1], goal.supports[1][1], 0.032F,
                   rodCol, 8);
      pushCylinder(common, {lineX, yL, G::HEIGHT}, goal.supports[0][0], 0.032F,
                   rodCol, 8);
      pushCylinder(common, {lineX, yR, G::HEIGHT}, goal.supports[0][1], 0.032F,
                   rodCol, 8);

      // Subdivided net panels (6x10) so goal impact wave ripples smoothly.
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

    // 5. Corner flag poles (opaque) + animated cloth flags (transparent).
    using CF = MatchRender3DTuning::CornerFlag;
    const auto flagCol = linearColor(CF::FLAG_COLOR);
    for (const Vec3& corner : geom.cornerFlags)
    {
      pushCylinder(common, corner,
                   corner + Vec3{.x = 0.0F, .y = 0.0F, .z = CF::POLE_HEIGHT},
                   0.022F, postCol, 8);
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

    // Flatten the 5 side buckets into one immutable vertex buffer.
    std::vector<StadiumVertex> merged;
    std::size_t total = 0;
    for (const auto& b : buckets) total += b.size();
    merged.reserve(total);
    for (std::size_t i = 0; i < buckets.size(); ++i)
    {
      sideRanges[i].first = static_cast<std::uint32_t>(merged.size());
      sideRanges[i].count = static_cast<std::uint32_t>(buckets[i].size());
      merged.insert(merged.end(), buckets[i].begin(), buckets[i].end());
    }
    totalOpaqueVerts = static_cast<std::uint32_t>(merged.size());
    totalNetVerts = static_cast<std::uint32_t>(transparent.size());
    if (!merged.empty())
    {
      opaqueBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_VERTEX, merged);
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
  std::array<DrawRange, 5> sideRanges{};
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
