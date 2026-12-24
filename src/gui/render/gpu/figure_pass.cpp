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
#include <functional>
#include <numbers>
#include <vector>

#include "gui/render/gpu/gpu_passes.h"
#include "gui/render/match_kit_colors.h"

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
  std::array<float, 4> roughness{0.88F, 0.72F, 0.34F, 0.24F};
  /** x: kit fabric fold strength, y: shirt print contrast, z: contact shadow
   * alpha, w: skin subsurface wrap. */
  std::array<float, 4> detail{0.10F, 1.0F, 0.48F, 0.36F};
};

constexpr FigureStyle DEFAULT_STYLE{};
/** Painted skin tones to diffuse reflectance: fair skin returns about half
 * of the red light, not 80 %. */
constexpr float SKIN_ALBEDO = 0.66F;
/** Shirts nearer than this to a skin tone look like bare skin from the stand.
 */
constexpr float SKIN_LIKE_DISTANCE = 85.0F;

/** Whether a shirt needs its trim colour on it to read as a shirt at all. */
bool readsAsSkin(ImU32 shirt, ImU32 trim)
{
  constexpr std::array<ImU32, 5> TONES{
      IM_COL32(244, 210, 184, 255), IM_COL32(214, 166, 126, 255),
      IM_COL32(190, 138, 98, 255), IM_COL32(160, 110, 74, 255),
      IM_COL32(128, 86, 58, 255)};
  return kitColorDistance(shirt, trim) >= KIT_CLASH_DISTANCE &&
         std::ranges::any_of(
             TONES, [shirt](ImU32 tone)
             { return kitColorDistance(shirt, tone) < SKIN_LIKE_DISTANCE; });
}
constexpr std::uint32_t DIGIT_W = 48;
constexpr std::uint32_t DIGIT_H = 72;
constexpr std::uint32_t DIGIT_ATLAS_W = DIGIT_W * 10U;

constexpr std::size_t BONE_COUNT = 13;

enum BoneId : int
{
  BONE_PELVIS = 0,
  BONE_TORSO = 1,
  BONE_HEAD = 2,
  BONE_L_THIGH = 3,
  BONE_L_CALF = 4,
  BONE_L_FOOT = 5,
  BONE_R_THIGH = 6,
  BONE_R_CALF = 7,
  BONE_R_FOOT = 8,
  BONE_L_UARM = 9,
  BONE_L_FARM = 10,
  BONE_R_UARM = 11,
  BONE_R_FARM = 12,
};

// Material/shading region IDs packed in vertex.skin.w.
constexpr float REG_TORSO = 1.0F;
constexpr float REG_SHORTS = 2.0F;
constexpr float REG_NECK = 3.0F;
constexpr float REG_HEAD = 4.0F;
constexpr float REG_HAIR = 5.0F;
constexpr float REG_LEG = 6.0F;
constexpr float REG_BOOT = 7.0F;
constexpr float REG_ARM = 8.0F;
constexpr float REG_HAND = 9.0F;
constexpr float REG_BALL = 10.0F;

/** One vertex of the unified continuous GPU-skinned footballer (or ball). */
struct SkinVertex
{
  std::array<float, 3> pos{};     // Bind-pose metres (+X right, +Y fwd, +Z up)
  std::array<float, 3> normal{};  // Bind-pose outward smooth normal
  std::array<float, 2> uv{};      // (u circumference 0..1, v local)
  std::array<float, 4> skin{};    // x bone0, y weight0, z bone1, w regionId
  std::array<float, 3> localRef{};  // Canonical region-local coords for shading
};

struct MeshSlice
{
  std::uint32_t firstIndex = 0;
  std::uint32_t indexCount = 0;
};

/** 3x4 affine bone transform (3 row-major vec4s, std430 aligned). */
struct BoneMat
{
  std::array<float, 4> r0{};
  std::array<float, 4> r1{};
  std::array<float, 4> r2{};
};

/** One instanced skinned footballer or the match ball (std430, 768 bytes). */
struct FigureInstance
{
  std::array<BoneMat, BONE_COUNT> bones{};
  std::array<float, 4> shirt{};   // rgb linear shirt, a squadNumber (0..99)
  std::array<float, 4> trim{};    // rgb linear trim, a goalkeeper (0/1)
  std::array<float, 4> shorts{};  // rgb linear shorts, a touchline (0/1)
  std::array<float, 4> socks{};   // rgb linear socks, a hairStyle (0..4)
  std::array<float, 4> skin{};    // rgb linear skin, a beard (0/1)
  std::array<float, 4> hair{};    // rgb linear hair, a seed (0..1)
  std::array<float, 4> boots{};   // rgb linear boots, a isBall (0/1)
  std::array<float, 4> hands{};   // rgb linear hands/gloves, a pad
  std::array<float, 4> print{};   // rgb linear squad print, a two-tone shirt
};

/** Ground contact ambient occlusion disc under each figure and the ball. */
struct ContactDisc
{
  std::array<float, 4> posRadius{};  // xyz ground pos, w radius
  std::array<float, 4> alpha{};      // x strength
};

// Canonical 1.80 m right-handed bind-pose joint coordinates (+X right, +Y fwd,
// +Z up).
constexpr Vec3 BIND_PELVIS{.x = 0.0F, .y = 0.0F, .z = 0.93F};
constexpr Vec3 BIND_WAIST{.x = 0.0F, .y = 0.0F, .z = 0.98F};
constexpr Vec3 BIND_HEAD{.x = 0.0F, .y = 0.0F, .z = 1.69F};
constexpr float BIND_HIP_X = 0.095F;
constexpr float BIND_HIP_Z = 0.93F;
constexpr float BIND_KNEE_Z = 0.47F;
constexpr float BIND_ANKLE_Z = 0.085F;
constexpr float BIND_SHDR_X = 0.215F;
constexpr float BIND_SHDR_Z = 1.45F;
constexpr float BIND_ELBOW_Z = 1.15F;
constexpr float BIND_WRIST_Z = 0.88F;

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
  // Upsample 5x7 masks onto a crisp 48x72-per-digit athletic jersey font with
  // smooth rounded bevels (zero blocky pixels up close!).
  std::vector<float> maskBuf(static_cast<std::size_t>(DIGIT_ATLAS_W) * DIGIT_H,
                             0.0F);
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
        const std::uint32_t px0 = d * DIGIT_W + 4U + gx * 8U;
        const std::uint32_t py0 = 8U + gy * 8U;
        for (std::uint32_t dy = 0; dy < 8U; ++dy)
        {
          for (std::uint32_t dx = 0; dx < 8U; ++dx)
          {
            const std::uint32_t x = px0 + dx;
            const std::uint32_t y = py0 + dy;
            if (x < DIGIT_ATLAS_W && y < DIGIT_H)
            {
              maskBuf[(static_cast<std::size_t>(y) * DIGIT_ATLAS_W) + x] = 1.0F;
            }
          }
        }
      }
    }
  }
  // Separable smooth box filter + crisp threshold creates clean athletic
  // rounded strokes without chunky stair-stepping.
  std::vector<float> tmp(maskBuf.size(), 0.0F);
  for (std::uint32_t y = 0; y < DIGIT_H; ++y)
  {
    for (std::uint32_t x = 0; x < DIGIT_ATLAS_W; ++x)
    {
      float sum = 0.0F;
      for (int k = -2; k <= 2; ++k)
      {
        const int sx = std::clamp(static_cast<int>(x) + k, 0,
                                  static_cast<int>(DIGIT_ATLAS_W) - 1);
        sum += maskBuf[(static_cast<std::size_t>(y) * DIGIT_ATLAS_W) +
                       static_cast<std::size_t>(sx)];
      }
      tmp[(static_cast<std::size_t>(y) * DIGIT_ATLAS_W) + x] = sum * 0.2F;
    }
  }
  std::vector<std::byte> rgba(
      static_cast<std::size_t>(DIGIT_ATLAS_W) * DIGIT_H * 4U, std::byte{0});
  for (std::uint32_t y = 0; y < DIGIT_H; ++y)
  {
    for (std::uint32_t x = 0; x < DIGIT_ATLAS_W; ++x)
    {
      float sum = 0.0F;
      for (int k = -2; k <= 2; ++k)
      {
        const int sy = std::clamp(static_cast<int>(y) + k, 0,
                                  static_cast<int>(DIGIT_H) - 1);
        sum += tmp[(static_cast<std::size_t>(sy) * DIGIT_ATLAS_W) + x];
      }
      const float blurred = sum * 0.2F;
      const float aa =
          std::clamp((blurred - 0.34F) / (0.64F - 0.34F), 0.0F, 1.0F);
      const auto val = static_cast<std::byte>(std::lround(aa * 255.0F));
      const std::size_t i =
          ((static_cast<std::size_t>(y) * DIGIT_ATLAS_W) + x) * 4U;
      rgba[i + 0U] = val;
      rgba[i + 1U] = val;
      rgba[i + 2U] = val;
      rgba[i + 3U] = val;
    }
  }
  return rgba;
}

float smoothStep(float edge0, float edge1, float x)
{
  const float t = std::clamp((x - edge0) / (edge1 - edge0), 0.0F, 1.0F);
  return t * t * (3.0F - 2.0F * t);
}

struct SampledPoint
{
  Vec3 pos;
  std::array<float, 4> skin;      // bone0, weight0, bone1, regionId
  std::array<float, 3> localRef;  // region-local reference coordinates
  float vCoord = 0.0F;
};

/**
 * Appends a smooth, closed CCW lofted sub-surface into the shared skinned
 * character buffer, computing smooth finite-difference outward normals.
 * Rings must progress along the outward right-handed sweep direction
 * (bottom -> top around +Z, or back -> front around +Y for boots).
 */
void appendLoft(std::vector<SkinVertex>& verts,
                std::vector<std::uint16_t>& indices, std::size_t ringCount,
                int sectors,
                const std::function<SampledPoint(std::size_t, float)>& eval,
                bool flipWinding = false)
{
  const auto baseVertex = static_cast<std::uint16_t>(verts.size());
  const float twoPi = 2.0F * std::numbers::pi_v<float>;
  const int cols = sectors + 1;

  std::vector<SampledPoint> grid(ringCount * static_cast<std::size_t>(cols));
  for (std::size_t r = 0; r < ringCount; ++r)
  {
    for (int s = 0; s <= sectors; ++s)
    {
      const float a =
          (static_cast<float>(s % sectors) / static_cast<float>(sectors)) *
          twoPi;
      grid[(r * static_cast<std::size_t>(cols)) + static_cast<std::size_t>(s)] =
          eval(r, a);
    }
  }

  for (std::size_t r = 0; r < ringCount; ++r)
  {
    const std::size_t rPrev = r > 0U ? r - 1U : r;
    const std::size_t rNext = r + 1U < ringCount ? r + 1U : r;
    for (int s = 0; s <= sectors; ++s)
    {
      const int sPrev = (s == 0) ? (sectors - 1) : (s - 1);
      const int sNext = (s == sectors) ? 1 : (s + 1);
      const SampledPoint& sp = grid[(r * static_cast<std::size_t>(cols)) +
                                    static_cast<std::size_t>(s)];
      const Vec3 dA = grid[(r * static_cast<std::size_t>(cols)) +
                           static_cast<std::size_t>(sNext)]
                          .pos -
                      grid[(r * static_cast<std::size_t>(cols)) +
                           static_cast<std::size_t>(sPrev)]
                          .pos;
      const Vec3 dR = grid[(rNext * static_cast<std::size_t>(cols)) +
                           static_cast<std::size_t>(s)]
                          .pos -
                      grid[(rPrev * static_cast<std::size_t>(cols)) +
                           static_cast<std::size_t>(s)]
                          .pos;
      Vec3 n =
          flipWinding ? RenderMath::cross(dR, dA) : RenderMath::cross(dA, dR);
      const float nLen = RenderMath::length(n);
      if (nLen > 1e-6F)
      {
        n = n * (1.0F / nLen);
      }
      else
      {
        const float endSign = (r == 0U) ? -1.0F : 1.0F;
        n = {.x = 0.0F, .y = 0.0F, .z = flipWinding ? -endSign : endSign};
      }
      const float u = static_cast<float>(s) / static_cast<float>(sectors);
      verts.push_back({.pos = {sp.pos.x, sp.pos.y, sp.pos.z},
                       .normal = {n.x, n.y, n.z},
                       .uv = {u, sp.vCoord},
                       .skin = sp.skin,
                       .localRef = sp.localRef});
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
      if (!flipWinding)
      {
        indices.push_back(a);
        indices.push_back(b);
        indices.push_back(d);
        indices.push_back(a);
        indices.push_back(d);
        indices.push_back(c);
      }
      else
      {
        indices.push_back(a);
        indices.push_back(d);
        indices.push_back(b);
        indices.push_back(a);
        indices.push_back(c);
        indices.push_back(d);
      }
    }
  }
}

struct BodyRing
{
  float z;
  float rx;
  float ry;
  float yOff;
  float bone0;
  float weight0;
  float bone1;
  float region;
};

/**
 * Builds ONE unified, seamless, anatomically sculpted 13-bone GPU-skinned
 * footballer mesh (pelvis-torso-neck-head + 3D layered hair + 2 continuous
 * shorts/thigh/knee/calf/sock/boot legs + 2 continuous shoulder/sleeve/arm/
 * elbow/wrist/hand arms) AND the geodesic match football in one GPU buffer.
 */
void buildCharacterAndBall(std::vector<SkinVertex>& verts,
                           std::vector<std::uint16_t>& indices,
                           MeshSlice& playerSlice, MeshSlice& ballSlice)
{
  playerSlice.firstIndex = static_cast<std::uint32_t>(indices.size());

  // --- 1. CONTINUOUS PELVIS -> WAIST -> JERSEY TORSO -> COLLAR -> NECK ->
  //        SCULPTED ANATOMICAL HEAD (ZERO waist or neck seams!) ---
  const std::vector<BodyRing> coreRings{
      // Tailored athletic shorts pelvis (z = 0.78 .. 0.97)
      {0.775F, 0.010F, 0.010F, -0.010F, BONE_PELVIS, 1.00F, BONE_PELVIS,
       REG_SHORTS},
      {0.805F, 0.148F, 0.098F, -0.008F, BONE_PELVIS, 1.00F, BONE_PELVIS,
       REG_SHORTS},
      {0.865F, 0.168F, 0.112F, -0.010F, BONE_PELVIS, 1.00F, BONE_PELVIS,
       REG_SHORTS},
      {0.930F, 0.164F, 0.106F, -0.006F, BONE_PELVIS, 0.85F, BONE_TORSO,
       REG_SHORTS},
      {0.968F, 0.152F, 0.098F, -0.002F, BONE_PELVIS, 0.55F, BONE_TORSO,
       REG_SHORTS},
      // Draped athletic jersey hem stepping subtly proud over shorts waistband
      {0.978F, 0.163F, 0.105F, -0.002F, BONE_PELVIS, 0.42F, BONE_TORSO,
       REG_TORSO},
      {1.040F, 0.158F, 0.103F, 0.000F, BONE_PELVIS, 0.16F, BONE_TORSO,
       REG_TORSO},
      {1.140F, 0.164F, 0.108F, 0.003F, BONE_TORSO, 1.00F, BONE_TORSO,
       REG_TORSO},
      {1.250F, 0.184F, 0.118F, 0.007F, BONE_TORSO, 1.00F, BONE_TORSO,
       REG_TORSO},
      {1.350F, 0.210F, 0.124F, 0.009F, BONE_TORSO, 1.00F, BONE_TORSO,
       REG_TORSO},
      {1.430F, 0.222F, 0.114F, 0.004F, BONE_TORSO, 1.00F, BONE_TORSO,
       REG_TORSO},
      // Sloping trapezius into tight ribbed jersey collar
      {1.474F, 0.162F, 0.092F, 0.000F, BONE_TORSO, 0.94F, BONE_HEAD, REG_TORSO},
      {1.505F, 0.078F, 0.070F, -0.002F, BONE_TORSO, 0.80F, BONE_HEAD,
       REG_TORSO},
      // Natural athletic neck length (no elongated giraffe cylinder!)
      {1.516F, 0.062F, 0.060F, -0.003F, BONE_TORSO, 0.62F, BONE_HEAD, REG_NECK},
      {1.545F, 0.058F, 0.058F, -0.003F, BONE_TORSO, 0.34F, BONE_HEAD, REG_NECK},
      {1.568F, 0.060F, 0.062F, -0.001F, BONE_TORSO, 0.12F, BONE_HEAD, REG_NECK},
      // Sculpted anatomical head seated naturally above collar
      {1.584F, 0.056F, 0.076F, 0.012F, BONE_HEAD, 1.00F, BONE_HEAD, REG_HEAD},
      {1.612F, 0.071F, 0.088F, 0.008F, BONE_HEAD, 1.00F, BONE_HEAD, REG_HEAD},
      {1.644F, 0.079F, 0.094F, 0.004F, BONE_HEAD, 1.00F, BONE_HEAD, REG_HEAD},
      {1.676F, 0.083F, 0.098F, 0.002F, BONE_HEAD, 1.00F, BONE_HEAD, REG_HEAD},
      {1.706F, 0.084F, 0.099F, 0.000F, BONE_HEAD, 1.00F, BONE_HEAD, REG_HEAD},
      {1.738F, 0.083F, 0.099F, -0.004F, BONE_HEAD, 1.00F, BONE_HEAD, REG_HEAD},
      {1.766F, 0.074F, 0.090F, -0.006F, BONE_HEAD, 1.00F, BONE_HEAD, REG_HEAD},
      {1.788F, 0.050F, 0.060F, -0.005F, BONE_HEAD, 1.00F, BONE_HEAD, REG_HEAD},
      {1.798F, 0.008F, 0.008F, -0.003F, BONE_HEAD, 1.00F, BONE_HEAD, REG_HEAD},
  };

  appendLoft(
      verts, indices, coreRings.size(), 22,
      [&](std::size_t r, float a) -> SampledPoint
      {
        const BodyRing& sp = coreRings[r];
        const float ca = std::cos(a);
        const float sa = std::sin(a);
        float rx = sp.rx;
        float ry = sp.ry;
        float yOff = sp.yOff;
        float z = sp.z;

        // Subtle athletic glute contour on shorts posterior (-Y).
        if (sp.region == REG_SHORTS && r >= 1U && r <= 3U && sa < 0.0F)
        {
          ry += 0.009F * (-sa) * (0.45F + 0.55F * std::abs(ca));
        }
        // Sculpted pectorals (+Y) and spine channel (-Y) on jersey torso.
        if (sp.region == REG_TORSO && r >= 7U && r <= 10U)
        {
          const float chestAmt = (r == 9U) ? 0.014F : 0.007F;
          if (sa > 0.0F)
          {
            ry += chestAmt * sa * (0.40F + 0.60F * std::abs(ca));
          }
          else
          {
            ry -=
                0.008F * (-sa) * (1.0F - std::min(1.0F, std::abs(ca) * 1.65F));
          }
          rx *= 1.0F + 0.012F * std::sin(a * 4.0F + z * 10.0F);
        }
        // Anatomical head sculpting: V-chin, nose bridge, eye sockets, ears.
        if (sp.region == REG_HEAD)
        {
          if (r <= 17U && sa > 0.0F)
          {
            rx *= 0.84F;  // Taper chin & lower jaw instead of egg blob.
          }
          // Subtle jawline dip under chin on anterior face.
          if (r == 16U && sa > 0.25F)
          {
            z -= 0.008F * sa;
          }
          // Sculpted nose bridge & tip on +Y centerline.
          if (sa > 0.72F && r >= 18U && r <= 20U)
          {
            const float center = std::max(0.0F, 1.0F - std::abs(ca) * 4.2F);
            const float peak =
                (r == 19U) ? 0.017F : ((r == 20U) ? 0.009F : 0.005F);
            ry += peak * center;
          }
          // Gentle eye-socket recesses beside nose bridge.
          if (sa > 0.65F && r == 20U && std::abs(ca) > 0.18F &&
              std::abs(ca) < 0.56F)
          {
            ry -= 0.0055F;
          }
          // Subtle anatomical ears on +/-X sides.
          if (std::abs(ca) > 0.88F && sa > -0.35F && sa < 0.25F &&
              (r == 19U || r == 20U))
          {
            rx += 0.010F;
          }
        }

        const Vec3 p{.x = rx * ca, .y = (ry * sa) + yOff, .z = z};
        std::array<float, 3> ref{0.0F, 0.0F, 0.0F};
        float vCoord = 0.0F;
        if (sp.region == REG_TORSO)
        {
          // Normalized torso coords: x in [-1, 1], y in [-1, 1], z in [-1, 1].
          const float tz = std::clamp((z - 0.975F) / 0.525F, 0.0F, 1.0F);
          ref = {p.x / 0.205F, p.y / 0.125F, tz * 2.0F - 1.0F};
          vCoord = tz;
        }
        else if (sp.region == REG_SHORTS)
        {
          const float sz = std::clamp((z - 0.78F) / 0.195F, 0.0F, 1.0F);
          ref = {p.x / 0.17F, p.y / 0.115F, sz * 2.0F - 1.0F};
          vCoord = sz;
        }
        else if (sp.region == REG_NECK)
        {
          const float nz = std::clamp((z - 1.50F) / 0.095F, 0.0F, 1.0F);
          ref = {ca, sa, nz * 2.0F - 1.0F};
          vCoord = nz;
        }
        else  // REG_HEAD
        {
          ref = {(p.x - BIND_HEAD.x) / 0.084F, (p.y - BIND_HEAD.y) / 0.098F,
                 (p.z - BIND_HEAD.z) / 0.112F};
          vCoord = std::clamp((z - 1.59F) / 0.212F, 0.0F, 1.0F);
        }
        return {.pos = p,
                .skin = {sp.bone0, sp.weight0, sp.bone1, sp.region},
                .localRef = ref,
                .vCoord = vCoord};
      });

  // --- 2. 3D SCULPTED LAYERED HAIR VOLUME CAP (skinned 100% to Head bone;
  //        shaped per hairStyle in figure.vert so players have real 3D hair!)
  const std::vector<std::array<float, 4>> hairRings{
      // z, rx, ry, yOff (aligned cleanly to lowered athletic head crown)
      {1.652F, 0.078F, 0.090F, -0.008F},  // nape / sideburn taper edge
      {1.685F, 0.086F, 0.099F, -0.006F},  // temple / upper ear fade
      {1.718F, 0.091F, 0.106F, -0.004F},  // forehead hairline & sides
      {1.750F, 0.090F, 0.108F, -0.003F},  // textured top volume
      {1.780F, 0.078F, 0.095F, -0.003F},  // upper crown
      {1.802F, 0.050F, 0.062F, -0.002F},  // crown peak
      {1.812F, 0.008F, 0.008F, -0.002F},  // apex
  };
  appendLoft(verts, indices, hairRings.size(), 18,
             [&](std::size_t r, float a) -> SampledPoint
             {
               const auto& hr = hairRings[r];
               const float ca = std::cos(a);
               const float sa = std::sin(a);
               float z = hr[0];
               float rx = hr[1];
               float ry = hr[2];
               // Natural forehead hairline arches higher in front (+Y) and
               // drops lower at the nape (-Y) so face stays completely clear!
               if (r == 0U)
               {
                 z += 0.062F * smoothStep(-0.15F, 0.55F, sa);
                 rx *= 0.96F;
                 ry *= 0.96F;
               }
               else if (r == 1U)
               {
                 z += 0.036F * smoothStep(0.05F, 0.65F, sa);
               }
               else if (r == 2U && sa > 0.35F)
               {
                 z += 0.012F * sa;
               }
               // Subtle sculpted hair lock undulation across top & sides.
               const float tuft =
                   0.0035F * std::sin(a * 7.0F + static_cast<float>(r) * 1.4F);
               rx += tuft;
               ry += tuft;
               const Vec3 p{.x = rx * ca, .y = (ry * sa) + hr[3], .z = z};
               const std::array<float, 3> ref{(p.x - BIND_HEAD.x) / 0.090F,
                                              (p.y - BIND_HEAD.y) / 0.105F,
                                              (p.z - BIND_HEAD.z) / 0.126F};
               return {.pos = p,
                       .skin = {BONE_HEAD, 1.0F, BONE_HEAD, REG_HAIR},
                       .localRef = ref,
                       .vCoord = static_cast<float>(r) /
                                 static_cast<float>(hairRings.size() - 1U)};
             });

  // --- 3. CONTINUOUS LEFT & RIGHT LEGS: SHORTS LEG -> THIGH -> SEAMLESS KNEE
  //        -> FOLDED SOCK -> MUSCULAR CALF -> SLIM ANKLE (ZERO knee pinch!) ---
  struct LegRing
  {
    float z;
    float rx;
    float ry;
    float yOff;
    float wPelvis;  // blends hip into pelvis shorts
    float wThigh;   // thigh vs calf blend at knee (1=thigh, 0=calf)
    float wFoot;    // ankle collar blend into foot bone
  };
  // Ordered bottom (ankle/boot collar) -> top (inside pelvis shorts) so rings
  // progress strictly along +Z (outward CCW winding!).
  const std::vector<LegRing> legRings{
      {0.055F, 0.010F, 0.010F, 0.000F, 0.00F, 0.00F, 1.00F},   // inside cleat
      {0.072F, 0.039F, 0.044F, 0.000F, 0.00F, 0.00F, 0.85F},   // ankle collar
      {0.095F, 0.037F, 0.042F, 0.000F, 0.00F, 0.00F, 0.45F},   // slim ankle
      {0.145F, 0.042F, 0.048F, 0.002F, 0.00F, 0.00F, 0.08F},   // lower shin
      {0.235F, 0.054F, 0.062F, -0.003F, 0.00F, 0.00F, 0.00F},  // mid shin guard
      {0.315F, 0.064F, 0.071F, -0.009F, 0.00F, 0.00F, 0.00F},  // calf bulge -Y
      {0.390F, 0.059F, 0.062F, 0.000F, 0.00F, 0.05F, 0.00F},   // sock cuff lip
      {0.402F, 0.053F, 0.056F, 0.002F, 0.00F, 0.14F, 0.00F},   // below knee
      {0.445F, 0.054F, 0.058F, 0.005F, 0.00F, 0.36F, 0.00F},   // lower kneecap
      {0.475F, 0.057F, 0.061F, 0.006F, 0.00F, 0.55F, 0.00F},   // kneecap center
      {0.515F, 0.062F, 0.066F, 0.004F, 0.00F, 0.82F, 0.00F},   // upper knee
      {0.585F, 0.072F, 0.078F, 0.005F, 0.00F, 1.00F, 0.00F},   // lower quad
      {0.675F, 0.080F, 0.086F, 0.005F, 0.00F, 1.00F, 0.00F},   // upper quad
      // 3D tailored shorts hem draping cleanly proud over bare thigh!
      {0.688F, 0.097F, 0.099F, 0.000F, 0.00F, 1.00F, 0.00F},  // shorts hem
      {0.775F, 0.102F, 0.105F, -0.003F, 0.10F, 1.00F, 0.00F},
      {0.875F, 0.101F, 0.106F, -0.006F, 0.38F, 1.00F, 0.00F},  // hip socket
      {0.945F, 0.084F, 0.090F, -0.005F, 0.72F, 1.00F, 0.00F},  // inside pelvis
      {0.965F, 0.010F, 0.010F, -0.004F, 0.85F, 1.00F, 0.00F},
  };

  for (int sideIdx = 0; sideIdx < 2; ++sideIdx)
  {
    const float xSign = (sideIdx == 0) ? -1.0F : 1.0F;
    const float hipX = xSign * BIND_HIP_X;
    const auto bThigh =
        static_cast<float>(sideIdx == 0 ? BONE_L_THIGH : BONE_R_THIGH);
    const auto bCalf =
        static_cast<float>(sideIdx == 0 ? BONE_L_CALF : BONE_R_CALF);
    const auto bFoot =
        static_cast<float>(sideIdx == 0 ? BONE_L_FOOT : BONE_R_FOOT);

    appendLoft(
        verts, indices, legRings.size(), 16,
        [&](std::size_t r, float a) -> SampledPoint
        {
          const LegRing& sp = legRings[r];
          const float ca = std::cos(a);
          const float sa = std::sin(a);
          const Vec3 p{
              .x = hipX + sp.rx * ca, .y = sp.ry * sa + sp.yOff, .z = sp.z};
          float bone0 = bCalf;
          float w0 = 1.0F;
          float bone1 = bCalf;
          if (sp.wFoot > 0.001F)
          {
            bone0 = bFoot;
            w0 = sp.wFoot;
            bone1 = bCalf;
          }
          else if (sp.wPelvis > 0.001F)
          {
            bone0 = static_cast<float>(BONE_PELVIS);
            w0 = sp.wPelvis;
            bone1 = bThigh;
          }
          else if (sp.wThigh > 0.001F && sp.wThigh < 0.999F)
          {
            bone0 = bThigh;
            w0 = sp.wThigh;
            bone1 = bCalf;
          }
          else if (sp.wThigh >= 0.999F)
          {
            bone0 = bThigh;
            w0 = 1.0F;
            bone1 = bThigh;
          }
          // localRef: x = outward side sign*ca, y = anterior sa, z =
          // height
          const float tLeg = std::clamp((sp.z - 0.085F) / 0.845F, 0.0F, 1.0F);
          return {.pos = p,
                  .skin = {bone0, w0, bone1, REG_LEG},
                  .localRef = {xSign * ca, sa, sp.z},
                  .vCoord = tLeg};
        });

    // --- 4. SLEEK SCULPTED MODERN FOOTBALL CLEAT (welded around ankle,
    //        resting cleanly on z = 0.00 with flat studded soleplate) ---
    struct BootRing
    {
      float y;  // -0.075 heel .. +0.195 toe tip (progresses along +Y!)
      float rx;
      float rz;
      float zCenter;
    };
    const std::vector<BootRing> bootRings{
        {-0.078F, 0.006F, 0.006F, 0.042F},  // heel cap
        {-0.064F, 0.036F, 0.036F, 0.044F},  // rounded heel counter
        {-0.020F, 0.043F, 0.044F, 0.050F},  // ankle collar seat
        {0.035F, 0.045F, 0.038F, 0.042F},   // midfoot / laces instep
        {0.105F, 0.044F, 0.026F, 0.028F},   // forefoot vamp
        {0.158F, 0.034F, 0.017F, 0.019F},   // sleek toe box
        {0.188F, 0.018F, 0.010F, 0.013F},   // toe tip
        {0.196F, 0.005F, 0.004F, 0.011F},   // front cap
    };
    // Rings sweep along +Y: x = rx*cos(a), z = zCenter + rz*sin(a).
    // Check normal: dA = (-sin, 0, cos), dR = (0, +1, 0).
    // cross(dR, dA) = (cos, 0, sin) = OUTWARD! So flipWinding = true!
    appendLoft(
        verts, indices, bootRings.size(), 14,
        [&](std::size_t r, float a) -> SampledPoint
        {
          const BootRing& br = bootRings[r];
          const float ca = std::cos(a);
          const float sa = std::sin(a);
          float z = br.zCenter + br.rz * sa;
          // Crisp flat soleplate resting cleanly on grass at z = 0.003.
          if (sa < -0.20F)
          {
            z = std::max(z, 0.003F);
          }
          const Vec3 p{.x = hipX + br.rx * ca, .y = br.y, .z = z};
          // Canonical boot local coords matching figure.frag expectations:
          // x in [-1,1] width, y in [-1,1] height, z in [-1,1] heel->toe.
          const float bz =
              std::clamp((br.y + 0.075F) / 0.270F, 0.0F, 1.0F) * 2.0F - 1.0F;
          const float by =
              std::clamp((z - 0.003F) / 0.088F, 0.0F, 1.0F) * 2.0F - 1.0F;
          return {.pos = p,
                  .skin = {bFoot, 1.0F, bFoot, REG_BOOT},
                  .localRef = {ca, by, bz},
                  .vCoord = (bz + 1.0F) * 0.5F};
        },
        true);
  }

  // --- 5. CONTINUOUS LEFT & RIGHT ARMS: DELTOID SHOULDER -> FLARED JERSEY
  //        SLEEVE -> BICEP -> SEAMLESS ELBOW -> FOREARM -> WRIST -> SCULPTED
  //        HAND / GK GLOVE (ZERO detached shoulder or elbow pinches!) ---
  struct ArmRing
  {
    float z;
    float rx;
    float ry;
    float xOff;  // offset outward (* xSign)
    float yOff;
    float wTorso;   // deltoid blend into torso
    float wUpper;   // upper arm vs forearm blend at elbow
    float region;   // REG_ARM or REG_HAND
    float sleeveH;  // 1 on short-sleeve flare so GK/touchline can smooth it
  };
  // Ordered bottom (fingertips) -> top (deltoid embedded in torso) along +Z!
  // All arm + hand rings share REG_ARM so wrist shading never has a region
  // seam.
  const std::vector<ArmRing> armRings{
      {0.778F, 0.005F, 0.008F, 0.000F, 0.006F, 0.00F, 0.00F, REG_ARM, 0.0F},
      {0.794F, 0.015F, 0.030F, 0.000F, 0.006F, 0.00F, 0.00F, REG_ARM, 0.0F},
      {0.826F, 0.019F, 0.040F, 0.000F, 0.007F, 0.00F, 0.00F, REG_ARM, 0.0F},
      {0.862F, 0.022F, 0.042F, 0.000F, 0.006F, 0.00F, 0.00F, REG_ARM, 0.0F},
      {0.890F, 0.029F, 0.033F, 0.000F, 0.000F, 0.00F, 0.00F, REG_ARM,
       0.0F},  // athletic wrist
      {0.955F, 0.037F, 0.040F, 0.000F, 0.002F, 0.00F, 0.00F, REG_ARM,
       0.0F},  // mid forearm
      {1.050F, 0.046F, 0.049F, 0.000F, 0.003F, 0.00F, 0.04F, REG_ARM,
       0.0F},  // upper forearm muscle
      {1.120F, 0.043F, 0.045F, 0.000F, 0.000F, 0.00F, 0.28F, REG_ARM,
       0.0F},  // lower elbow
      {1.150F, 0.043F, 0.045F, 0.000F, -0.002F, 0.00F, 0.52F, REG_ARM,
       0.0F},  // elbow center
      {1.185F, 0.047F, 0.050F, 0.000F, 0.002F, 0.00F, 0.80F, REG_ARM,
       0.0F},  // lower bicep
      {1.255F, 0.050F, 0.053F, 0.000F, 0.003F, 0.00F, 1.00F, REG_ARM,
       0.0F},  // muscular bicep just under sleeve
      // Flared short-sleeve jersey hem stepping out cleanly over bare bicep!
      {1.270F, 0.062F, 0.064F, 0.002F, 0.002F, 0.00F, 1.00F, REG_ARM, 1.0F},
      {1.345F, 0.066F, 0.068F, 0.000F, 0.002F, 0.06F, 1.00F, REG_ARM, 0.0F},
      {1.425F, 0.070F, 0.072F, -0.012F, 0.002F, 0.36F, 1.00F, REG_ARM,
       0.0F},  // broad deltoid cap
      {1.468F, 0.058F, 0.062F, -0.040F, 0.000F, 0.72F, 1.00F, REG_ARM,
       0.0F},  // seamlessly tucked into torso shoulder!
      {1.482F, 0.010F, 0.010F, -0.052F, 0.000F, 0.88F, 1.00F, REG_ARM, 0.0F},
  };

  for (int sideIdx = 0; sideIdx < 2; ++sideIdx)
  {
    const float xSign = (sideIdx == 0) ? -1.0F : 1.0F;
    const float shX = xSign * BIND_SHDR_X;
    const auto bUpper =
        static_cast<float>(sideIdx == 0 ? BONE_L_UARM : BONE_R_UARM);
    const auto bFore =
        static_cast<float>(sideIdx == 0 ? BONE_L_FARM : BONE_R_FARM);

    appendLoft(verts, indices, armRings.size(), 14,
               [&](std::size_t r, float a) -> SampledPoint
               {
                 const ArmRing& sp = armRings[r];
                 const float ca = std::cos(a);
                 const float sa = std::sin(a);
                 const Vec3 p{.x = shX + (sp.xOff * xSign) + sp.rx * ca,
                              .y = sp.ry * sa + sp.yOff,
                              .z = sp.z};
                 float bone0 = bFore;
                 float w0 = 1.0F;
                 float bone1 = bFore;
                 if (sp.wTorso > 0.001F)
                 {
                   bone0 = static_cast<float>(BONE_TORSO);
                   w0 = sp.wTorso;
                   bone1 = bUpper;
                 }
                 else if (sp.wUpper > 0.001F && sp.wUpper < 0.999F)
                 {
                   bone0 = bUpper;
                   w0 = sp.wUpper;
                   bone1 = bFore;
                 }
                 else if (sp.wUpper >= 0.999F)
                 {
                   bone0 = bUpper;
                   w0 = 1.0F;
                   bone1 = bUpper;
                 }
                 const float tArm =
                     std::clamp((sp.z - 0.77F) / 0.71F, 0.0F, 1.0F);
                 return {.pos = p,
                         .skin = {bone0, w0, bone1, sp.region},
                         .localRef = {xSign * ca, sa, sp.z},
                         .vCoord = tArm};
               });
  }

  playerSlice.indexCount =
      static_cast<std::uint32_t>(indices.size()) - playerSlice.firstIndex;

  // --- 6. GEODESIC MATCH FOOTBALL (unit sphere, skinned to bone 0) ---
  ballSlice.firstIndex = static_cast<std::uint32_t>(indices.size());
  constexpr int STACKS = 14;
  constexpr int SECTORS = 22;
  const float pi = std::numbers::pi_v<float>;
  appendLoft(verts, indices, static_cast<std::size_t>(STACKS + 1), SECTORS,
             [&](std::size_t r, float a) -> SampledPoint
             {
               const float t =
                   static_cast<float>(r) / static_cast<float>(STACKS);
               const float phi = (t - 0.5F) * pi;
               const float c = std::max(std::cos(phi), 0.004F);
               const float s = std::sin(phi);
               const Vec3 p{.x = c * std::cos(a), .y = c * std::sin(a), .z = s};
               return {.pos = p,
                       .skin = {0.0F, 1.0F, 0.0F, REG_BALL},
                       .localRef = {p.x, p.y, p.z},
                       .vCoord = t};
             });
  ballSlice.indexCount =
      static_cast<std::uint32_t>(indices.size()) - ballSlice.firstIndex;
}

/** Projects vector `v` perpendicular to unit vector `axis`. */
Vec3 perpOf(Vec3 v, Vec3 axis) { return v - axis * RenderMath::dot(v, axis); }

/** Safe right-handed bone transform mapping bind point `p` -> world space:
 *  world = worldOrigin + ax*(sx*(p.x-bindOrigin.x)) + ay*(sy*...) + az*(sz*...)
 */
BoneMat makeBone(Vec3 bindOrigin, Vec3 worldOrigin, Vec3 ax, Vec3 ay, Vec3 az,
                 float sx, float sy, float sz)
{
  // Enforce strictly right-handed orthonormal frame for CULLMODE_BACK.
  if (RenderMath::dot(RenderMath::cross(ax, ay), az) < 0.0F)
  {
    ax = ax * -1.0F;
  }
  const Vec3 c0 = ax * sx;
  const Vec3 c1 = ay * sy;
  const Vec3 c2 = az * sz;
  const Vec3 tx =
      worldOrigin - (c0 * bindOrigin.x + c1 * bindOrigin.y + c2 * bindOrigin.z);
  return {
      .r0 = {c0.x, c1.x, c2.x, tx.x},
      .r1 = {c0.y, c1.y, c2.y, tx.y},
      .r2 = {c0.z, c1.z, c2.z, tx.z},
  };
}

/** Builds a gimbal-lock-free right-handed limb frame pointing UP along
 *  `(start - end)` (matching bind +Z), aligned with anatomical `prefRight`. */
void limbFrame(Vec3 start, Vec3 end, Vec3 prefRight, Vec3 prefFwd, Vec3& outX,
               Vec3& outY, Vec3& outZ, float& outLen)
{
  const Vec3 down = end - start;
  outLen = std::max(RenderMath::length(down), 0.04F);
  outZ = down * (-1.0F / outLen);  // +Z points from end -> start (up limb)

  Vec3 xCand = perpOf(prefRight, outZ);
  if (RenderMath::length(xCand) > 0.22F)
  {
    outX = RenderMath::normalize(xCand);
    outY = RenderMath::normalize(RenderMath::cross(outZ, outX));
    return;
  }
  // Arm stretched purely sideways: align forward first so wrist never flips.
  Vec3 yCand = perpOf(prefFwd, outZ);
  if (RenderMath::length(yCand) < 0.10F)
  {
    const Vec3 ref = std::abs(outZ.z) > 0.85F
                         ? Vec3{.x = 0.0F, .y = 1.0F, .z = 0.0F}
                         : Vec3{.x = 0.0F, .y = 0.0F, .z = 1.0F};
    yCand = perpOf(ref, outZ);
  }
  outY = RenderMath::normalize(yCand);
  outX = RenderMath::normalize(RenderMath::cross(outY, outZ));
}

/** Builds all 13 world-space skinning matrices for one MatchFigure. */
void buildFigureBones(const MatchFigure& f,
                      std::array<BoneMat, BONE_COUNT>& bones)
{
  const float s = f.scale;
  const float b = f.bulk;
  // In MatchRenderer3D, `side` = cross(up, forward) = player's LEFT (-X).
  // So player's RIGHT (+X) is `-side` = cross(forward, up), strictly
  // right-handed with (right, forward, up).
  const Vec3 pelvUp = RenderMath::normalize(f.up);
  const Vec3 pelvFwd = RenderMath::normalize(perpOf(f.forward, pelvUp));
  const Vec3 pelvRight =
      RenderMath::normalize(RenderMath::cross(pelvFwd, pelvUp));

  const Vec3 torsoDelta = f.chest - f.waist;
  const float torsoLen = std::max(RenderMath::length(torsoDelta), 0.20F);
  const Vec3 torsoUp = torsoDelta * (1.0F / torsoLen);
  Vec3 torsoFwd = perpOf(f.torsoForward, torsoUp);
  if (RenderMath::length(torsoFwd) < 0.05F)
  {
    torsoFwd = perpOf(pelvFwd, torsoUp);
  }
  torsoFwd = RenderMath::normalize(torsoFwd);
  const Vec3 torsoRight =
      RenderMath::normalize(RenderMath::cross(torsoFwd, torsoUp));

  // 0: Pelvis
  bones[BONE_PELVIS] = makeBone(BIND_PELVIS, f.pelvis, pelvRight, pelvFwd,
                                pelvUp, b * s, b * s, s);
  // 1: Torso (maps BIND_WAIST -> f.waist and BIND_CHEST -> f.chest exactly)
  bones[BONE_TORSO] = makeBone(BIND_WAIST, f.waist, torsoRight, torsoFwd,
                               torsoUp, b * s, b * s, torsoLen / 0.52F);
  // 2: Head (seat 1.6 cm lower onto natural athletic neck)
  bones[BONE_HEAD] = makeBone(BIND_HEAD, f.headCentre - torsoUp * (0.016F * s),
                              torsoRight, torsoFwd, torsoUp, s, s, s);

  for (int sideIdx = 0; sideIdx < 2; ++sideIdx)
  {
    const float xSign = (sideIdx == 0) ? -1.0F : 1.0F;
    const Vec3 jHip{.x = xSign * BIND_HIP_X, .y = 0.0F, .z = BIND_HIP_Z};
    const Vec3 jKnee{.x = xSign * BIND_HIP_X, .y = 0.0F, .z = BIND_KNEE_Z};
    const Vec3 jAnkle{.x = xSign * BIND_HIP_X, .y = 0.0F, .z = BIND_ANKLE_Z};
    const Vec3 jShdr{.x = xSign * BIND_SHDR_X, .y = 0.0F, .z = BIND_SHDR_Z};
    const Vec3 jElbow{.x = xSign * BIND_SHDR_X, .y = 0.0F, .z = BIND_ELBOW_Z};

    // Thigh (hip -> knee)
    Vec3 tx, ty, tz;
    float tLen = 0.46F;
    limbFrame(f.hip[static_cast<std::size_t>(sideIdx)],
              f.knee[static_cast<std::size_t>(sideIdx)], pelvRight, pelvFwd, tx,
              ty, tz, tLen);
    bones[static_cast<std::size_t>(sideIdx == 0 ? BONE_L_THIGH
                                                : BONE_R_THIGH)] =
        makeBone(jHip, f.hip[static_cast<std::size_t>(sideIdx)], tx, ty, tz,
                 b * s, b * s, tLen / (BIND_HIP_Z - BIND_KNEE_Z));

    // Calf (knee -> ankle)
    Vec3 cx, cy, cz;
    float cLen = 0.385F;
    limbFrame(f.knee[static_cast<std::size_t>(sideIdx)],
              f.ankle[static_cast<std::size_t>(sideIdx)], pelvRight, pelvFwd,
              cx, cy, cz, cLen);
    bones[static_cast<std::size_t>(sideIdx == 0 ? BONE_L_CALF : BONE_R_CALF)] =
        makeBone(jKnee, f.knee[static_cast<std::size_t>(sideIdx)], cx, cy, cz,
                 b * s, b * s, cLen / (BIND_KNEE_Z - BIND_ANKLE_Z));

    // Foot / Cleat (oriented cleanly along footForward)
    const Vec3 footFwd =
        RenderMath::normalize(f.footForward[static_cast<std::size_t>(sideIdx)]);
    Vec3 fx = perpOf(pelvRight, footFwd);
    if (RenderMath::length(fx) < 0.15F)
    {
      fx = RenderMath::cross(footFwd, Vec3{.x = 0.0F, .y = 0.0F, .z = 1.0F});
    }
    fx = RenderMath::normalize(fx);
    Vec3 fz = RenderMath::normalize(RenderMath::cross(fx, footFwd));
    if (fz.z < 0.0F && !f.seated && cz.z > 0.2F)
    {
      fx = fx * -1.0F;
      fz = fz * -1.0F;
    }
    bones[static_cast<std::size_t>(sideIdx == 0 ? BONE_L_FOOT : BONE_R_FOOT)] =
        makeBone(jAnkle, f.ankle[static_cast<std::size_t>(sideIdx)], fx,
                 footFwd, fz, s, s, s);

    // Upper Arm (shoulder -> elbow; pull slightly into torso shoulder seat)
    const Vec3 shWorld = RenderMath::lerp(
        f.shoulder[static_cast<std::size_t>(sideIdx)], f.chest, 0.06F);
    Vec3 ux, uy, uz;
    float uLen = 0.30F;
    limbFrame(shWorld, f.elbow[static_cast<std::size_t>(sideIdx)], torsoRight,
              torsoFwd, ux, uy, uz, uLen);
    bones[static_cast<std::size_t>(sideIdx == 0 ? BONE_L_UARM : BONE_R_UARM)] =
        makeBone(jShdr, shWorld, ux, uy, uz, b * s, b * s,
                 uLen / (BIND_SHDR_Z - BIND_ELBOW_Z));

    // Forearm + Hand (elbow -> wrist)
    Vec3 ax, ay, az;
    float aLen = 0.27F;
    limbFrame(f.elbow[static_cast<std::size_t>(sideIdx)],
              f.wrist[static_cast<std::size_t>(sideIdx)], torsoRight, torsoFwd,
              ax, ay, az, aLen);
    const float handScale = f.goalkeeper ? 1.15F : 1.0F;
    bones[static_cast<std::size_t>(sideIdx == 0 ? BONE_L_FARM : BONE_R_FARM)] =
        makeBone(jElbow, f.elbow[static_cast<std::size_t>(sideIdx)], ax, ay, az,
                 b * s * handScale, b * s * handScale,
                 aLen / (BIND_ELBOW_Z - BIND_WRIST_Z));
  }
}

/** Unified GPU-skinned continuous footballers and geodesic 3D match ball. */
class FigurePass final : public Pass
{
 public:
  bool create(const Context& context) override
  {
    const std::vector<SDL_GPUVertexBufferDescription> vbuf{
        {.slot = 0,
         .pitch = sizeof(SkinVertex),
         .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
         .instance_step_rate = 0}};
    const std::vector<SDL_GPUVertexAttribute> vattrs{
        {.location = 0,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = static_cast<Uint32>(offsetof(SkinVertex, pos))},
        {.location = 1,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = static_cast<Uint32>(offsetof(SkinVertex, normal))},
        {.location = 2,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
         .offset = static_cast<Uint32>(offsetof(SkinVertex, uv))},
        {.location = 3,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,
         .offset = static_cast<Uint32>(offsetof(SkinVertex, skin))},
        {.location = 4,
         .buffer_slot = 0,
         .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
         .offset = static_cast<Uint32>(offsetof(SkinVertex, localRef))},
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

    std::vector<SkinVertex> verts;
    std::vector<std::uint16_t> indices;
    buildCharacterAndBall(verts, indices, playerSlice, ballSlice);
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
    figList.clear();
    discList.clear();
    figList.reserve(frame.scene.figures.size() + 1U);

    for (const MatchFigure& f : frame.scene.figures)
    {
      FigureInstance inst{};
      buildFigureBones(f, inst.bones);

      const auto shirt = linearColor(f.shirt);
      const auto trim = linearColor(f.trim);
      const auto shorts = linearColor(f.shorts);
      const auto socks = linearColor(f.socks);
      auto skin = linearColor(f.skin);
      for (std::size_t c = 0; c < 3; ++c)
      {
        skin[c] *= SKIN_ALBEDO;
      }
      const auto hair = linearColor(f.hair);
      const auto boots = linearColor(f.boots);
      const auto hands = linearColor(f.hands);
      const auto print = linearColor(f.print);
      const float seed = static_cast<float>(f.seed & 0xFFFFU) / 65535.0F;

      inst.shirt = {shirt[0], shirt[1], shirt[2],
                    f.touchline ? 0.0F : static_cast<float>(f.number)};
      inst.trim = {trim[0], trim[1], trim[2], f.goalkeeper ? 1.0F : 0.0F};
      inst.shorts = {shorts[0], shorts[1], shorts[2],
                     f.touchline ? 1.0F : 0.0F};
      inst.socks = {socks[0], socks[1], socks[2],
                    static_cast<float>(f.hairStyle)};
      inst.skin = {skin[0], skin[1], skin[2], f.beard ? 1.0F : 0.0F};
      inst.hair = {hair[0], hair[1], hair[2], seed};
      inst.boots = {boots[0], boots[1], boots[2], 0.0F};
      inst.hands = {hands[0], hands[1], hands[2], 0.0F};
      inst.print = {print[0], print[1], print[2],
                    !f.touchline && readsAsSkin(f.shirt, f.trim) ? 1.0F : 0.0F};
      figList.push_back(inst);

      // Soft ground contact AO under each standing/running figure.
      const float lift = std::max(0.0F, f.pelvis.z - 0.90F * f.scale);
      const float ao =
          std::clamp(style.detail[2] * std::exp(-lift * 1.4F), 0.0F, 0.52F);
      if (ao > 0.03F)
      {
        discList.push_back(
            {.posRadius = {f.root.x, f.root.y, 0.012F, 0.44F * f.scale},
             .alpha = {ao, 0.0F, 0.0F, 0.0F}});
      }
    }

    playerCount = static_cast<std::uint32_t>(figList.size());
    hasBall = frame.scene.ballVisible;

    if (hasBall)
    {
      const Vec3 bPos = frame.scene.ballCentre;
      const float r = frame.scene.ballRadius;
      FigureInstance ball{};
      ball.bones[0] =
          makeBone({0.0F, 0.0F, 0.0F}, bPos, frame.scene.ballAxes[0],
                   frame.scene.ballAxes[1], frame.scene.ballAxes[2], r, r, r);
      ball.shirt = {0.88F, 0.89F, 0.88F, 0.0F};    // white panels
      ball.trim = {0.032F, 0.042F, 0.072F, 0.0F};  // dark navy pentagons
      ball.print = {0.82F, 0.16F, 0.06F, 0.0F};    // crimson accent ring
      ball.boots = {0.0F, 0.0F, 0.0F, 1.0F};       // isBall = 1
      figList.push_back(ball);

      // Strong crisp contact shadow right under the football so it sits firmly
      // on the grass!
      const float bLift = std::max(0.0F, bPos.z - r);
      const float bAo =
          std::clamp(0.68F * std::exp(-bLift * 0.72F), 0.0F, 0.72F);
      if (bAo > 0.02F)
      {
        discList.push_back(
            {.posRadius = {bPos.x, bPos.y, 0.014F, r * (1.75F + bLift * 0.30F)},
             .alpha = {bAo, 0.0F, 0.0F, 0.0F}});
      }
    }

    instances.uploadOf(frame.context, copy, figList);
    discs.uploadOf(frame.context, copy, discList);
  }

  void drawShadow(const Frame& /*frame*/, SDL_GPURenderPass* pass) override
  {
    SDL_BindGPUGraphicsPipeline(pass, shadowPipeline);
    drawAll(pass);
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
    drawAll(pass);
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
  void drawAll(SDL_GPURenderPass* pass) const
  {
    if (figList.empty())
    {
      return;
    }
    const SDL_GPUBufferBinding vbind{.buffer = vertexBuffer, .offset = 0};
    const SDL_GPUBufferBinding ibind{.buffer = indexBuffer, .offset = 0};
    SDL_BindGPUVertexBuffers(pass, 0, &vbind, 1);
    SDL_BindGPUIndexBuffer(pass, &ibind, SDL_GPU_INDEXELEMENTSIZE_16BIT);
    SDL_GPUBuffer* storage = instances.get();
    SDL_BindGPUVertexStorageBuffers(pass, 0, &storage, 1);
    if (playerCount > 0U)
    {
      SDL_DrawGPUIndexedPrimitives(pass, playerSlice.indexCount, playerCount,
                                   playerSlice.firstIndex, 0, 0);
    }
    if (hasBall)
    {
      SDL_DrawGPUIndexedPrimitives(pass, ballSlice.indexCount, 1U,
                                   ballSlice.firstIndex, 0, playerCount);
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
  MeshSlice playerSlice{};
  MeshSlice ballSlice{};
  StreamBuffer instances{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
  StreamBuffer discs{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
  std::vector<FigureInstance> figList;
  std::vector<ContactDisc> discList;
  std::uint32_t playerCount = 0;
  bool hasBall = false;
};
}  // namespace

std::unique_ptr<Pass> makeFigurePass()
{
  return std::make_unique<FigurePass>();
}
}  // namespace MatchGpu
