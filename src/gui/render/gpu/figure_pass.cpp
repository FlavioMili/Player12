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
#include <string>
#include <vector>

#include "gui/render/gpu/gpu_passes.h"
#include "gui/render/gpu/head_model.h"
#include "gui/render/gpu/print_font.h"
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
constexpr float SKIN_ALBEDO = 0.56F;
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
constexpr std::uint32_t DIGIT_W = 96;
constexpr std::uint32_t DIGIT_H = 144;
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
  std::array<float, 4> hands{};   // rgb linear hands/gloves, a whose head
  std::array<float, 4> print{};   // rgb linear squad print, a two-tone shirt
  /** x, y where the eyes point (metres on the face), z lids 0 open .. 1 shut,
   * w mouth 0 shut .. 1 panting. */
  std::array<float, 4> face{};
  /** x -1 crushed .. 1 beaming, y skin photo of the detailed head. */
  std::array<float, 4> mood{};
};

/** Eyes on the ball, blinking, panting and the mood of the moment. */
void expressionOf(const MatchFigure& f, const MatchWorld& scene,
                  FigureInstance& inst)
{
  const Vec3 right = RenderMath::cross(f.headForward, f.headUp);
  const Vec3 to = f.lookAt - f.headCentre;
  const float ahead = std::max(RenderMath::dot(to, f.headForward), 0.3F);
  // An eyeball of 12 mm turned towards the target.
  inst.face[0] = std::clamp(0.012F * RenderMath::dot(to, right) / ahead,
                            -0.0050F, 0.0050F);
  inst.face[1] = std::clamp(0.012F * RenderMath::dot(to, f.headUp) / ahead,
                            -0.0022F, 0.0018F);
  const float own = static_cast<float>(f.seed % 1009U);
  if (!scene.reducedMotion)
  {
    // A blink of a fifth of a second every three to five.
    const float every = 3.0F + (static_cast<float>(f.seed % 7U) * 0.33F);
    const float since = std::fmod(scene.seconds + (own * 0.17F), every);
    inst.face[2] = since < 0.20F
                       ? std::sin(since / 0.20F * std::numbers::pi_v<float>)
                       : 0.0F;
  }
  const float pant =
      scene.reducedMotion
          ? 0.6F
          : 0.6F + (0.4F * std::sin((scene.seconds * 5.3F) + own));
  inst.face[3] = std::clamp(
      std::max(f.breathless * pant, f.joy > 0.0F ? f.joy * 0.8F : 0.0F), 0.0F,
      1.0F);
  inst.mood[0] = f.joy;
}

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

/** Squad digits 0..9 side by side, in the game's bold typeface. */
std::vector<std::byte> bakeDigitAtlas()
{
  std::vector<std::byte> rgba(
      static_cast<std::size_t>(DIGIT_ATLAS_W) * DIGIT_H * 4U, std::byte{0});
  constexpr int MARGIN_X = 7;
  constexpr int MARGIN_Y = 10;
  constexpr int INK_H = static_cast<int>(DIGIT_H) - (2 * MARGIN_Y);
  constexpr int MAX_INK_W = static_cast<int>(DIGIT_W) - (2 * MARGIN_X);
  const PrintFont font;
  for (std::uint32_t digit = 0; digit < 10U; ++digit)
  {
    const Ink full = font.ink(std::to_string(digit));
    if (full.height == 0) continue;
    const Ink ink = full.scaledTo(
        std::min(MAX_INK_W, full.width * INK_H / full.height), INK_H);
    const auto left = (digit * DIGIT_W) +
                      ((DIGIT_W - static_cast<std::uint32_t>(ink.width)) / 2U);
    for (std::size_t i = 0; i < ink.coverage.size(); ++i)
    {
      const std::size_t x = left + (i % static_cast<std::size_t>(ink.width));
      const std::size_t y =
          MARGIN_Y + (i / static_cast<std::size_t>(ink.width));
      const std::size_t at = ((y * DIGIT_ATLAS_W) + x) * 4U;
      std::fill_n(rgba.begin() + static_cast<std::ptrdiff_t>(at), 4,
                  static_cast<std::byte>(ink.coverage[i]));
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

/** Weight of `bone` in a two-bone skin. */
float weightOf(const std::array<float, 4>& skin, float bone)
{
  return (skin[0] == bone ? skin[1] : 0.0F) +
         (skin[2] == bone ? 1.0F - skin[1] : 0.0F);
}

/** Blends two skins that share a pair of bones; else the nearer one. */
std::array<float, 4> mixSkin(const std::array<float, 4>& from,
                             const std::array<float, 4>& to, float t)
{
  const auto covers = [](const auto& pair, const auto& other)
  {
    return weightOf(other, pair[0]) +
               (pair[2] != pair[0] ? weightOf(other, pair[2]) : 0.0F) >
           0.999F;
  };
  const bool useFrom = covers(from, to);
  if (from[3] != to[3] || (!useFrom && !covers(to, from)))
  {
    return t < 0.5F ? from : to;
  }
  const auto& pair = useFrom ? from : to;
  return {pair[0], std::lerp(weightOf(from, pair[0]), weightOf(to, pair[0]), t),
          pair[2], pair[3]};
}

/**
 * Rounds a loft: `steps` - 1 new rings between each pair, on a curve through
 * the given ones that never overshoots them (hems stay crisp).
 */
std::vector<SampledPoint> roundedRings(const std::vector<SampledPoint>& grid,
                                       std::size_t cols, int steps)
{
  const std::size_t rings = grid.size() / cols;
  std::vector<SampledPoint> out;
  out.reserve(((rings - 1U) * static_cast<std::size_t>(steps) + 1U) * cols);
  const auto curve = [](float p0, float p1, float p2, float p3, float t)
  {
    const float value =
        0.5F * ((2.0F * p1) + (p2 - p0) * t +
                (2.0F * p0 - 5.0F * p1 + 4.0F * p2 - p3) * t * t +
                (3.0F * p1 - p0 - 3.0F * p2 + p3) * t * t * t);
    return std::clamp(value, std::min(p1, p2), std::max(p1, p2));
  };
  for (std::size_t ring = 0; ring + 1U < rings; ++ring)
  {
    for (int step = 0; step < steps; ++step)
    {
      const float t = static_cast<float>(step) / static_cast<float>(steps);
      for (std::size_t col = 0; col < cols; ++col)
      {
        const auto at = [&](std::size_t index) -> const SampledPoint&
        { return grid[(index * cols) + col]; };
        const SampledPoint& p0 = at(ring > 0U ? ring - 1U : ring);
        const SampledPoint& p1 = at(ring);
        const SampledPoint& p2 = at(ring + 1U);
        const SampledPoint& p3 = at(std::min(ring + 2U, rings - 1U));
        SampledPoint point = p1;
        if (step > 0)
        {
          point.pos = {curve(p0.pos.x, p1.pos.x, p2.pos.x, p3.pos.x, t),
                       curve(p0.pos.y, p1.pos.y, p2.pos.y, p3.pos.y, t),
                       curve(p0.pos.z, p1.pos.z, p2.pos.z, p3.pos.z, t)};
          point.skin = mixSkin(p1.skin, p2.skin, t);
          if (p1.skin[3] == p2.skin[3])
          {
            for (std::size_t axis = 0; axis < 3U; ++axis)
            {
              point.localRef[axis] =
                  std::lerp(p1.localRef[axis], p2.localRef[axis], t);
            }
            point.vCoord = std::lerp(p1.vCoord, p2.vCoord, t);
          }
          else if (t >= 0.5F)
          {
            point.localRef = p2.localRef;
            point.vCoord = p2.vCoord;
          }
        }
        out.push_back(point);
      }
    }
  }
  out.insert(out.end(), grid.end() - static_cast<std::ptrdiff_t>(cols),
             grid.end());
  return out;
}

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
                bool flipWinding, int steps)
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

  if (steps > 1)
  {
    grid = roundedRings(grid, static_cast<std::size_t>(cols), steps);
    ringCount = grid.size() / static_cast<std::size_t>(cols);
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

/** How finely a footballer is modelled. */
struct FigureDetail
{
  /** Multiplies the corners around body and limbs. */
  float roundness;
  /** Curve segments between two modelled rings. */
  int steps;
  bool fingers;
  /** Rings and corners of the plain head. */
  int headRings;
  int headSectors;
  /** Used for figures at least this tall on screen (pixels). */
  float minPixels;
};

/** Close-up, normal play, far away and shadows. */
constexpr std::array<FigureDetail, 3> FIGURE_DETAILS{{
    {.roundness = 1.6F,
     .steps = 3,
     .fingers = true,
     .headRings = 30,
     .headSectors = 30,
     .minPixels = 300.0F},
    {.roundness = 0.9F,
     .steps = 1,
     .fingers = true,
     .headRings = 26,
     .headSectors = 26,
     .minPixels = 95.0F},
    {.roundness = 0.45F,
     .steps = 1,
     .fingers = false,
     .headRings = 11,
     .headSectors = 11,
     .minPixels = 0.0F},
}};

/** The nearest levels wear the heads of HeadModel when it is there. */
constexpr std::size_t DETAILED_HEAD_LEVELS = 2;

/** Outline of the head at one height (bind metres). */
struct HeadRing
{
  float z;
  float halfWidth;
  /** Front and back of the skull along Y. */
  float front;
  float back;
};

constexpr std::array<HeadRing, 15> HEAD_OUTLINE{{
    {.z = 1.5790F, .halfWidth = 0.004F, .front = 0.066F, .back = 0.050F},
    {.z = 1.5830F, .halfWidth = 0.021F, .front = 0.083F, .back = 0.034F},
    {.z = 1.5900F, .halfWidth = 0.034F, .front = 0.0885F, .back = 0.012F},
    {.z = 1.6000F, .halfWidth = 0.046F, .front = 0.0890F, .back = -0.018F},
    {.z = 1.6140F, .halfWidth = 0.056F, .front = 0.0870F, .back = -0.046F},
    {.z = 1.6320F, .halfWidth = 0.0635F, .front = 0.0880F, .back = -0.066F},
    {.z = 1.6520F, .halfWidth = 0.0690F, .front = 0.0885F, .back = -0.080F},
    {.z = 1.6720F, .halfWidth = 0.0735F, .front = 0.0880F, .back = -0.092F},
    {.z = 1.6930F, .halfWidth = 0.0755F, .front = 0.0875F, .back = -0.099F},
    {.z = 1.7130F, .halfWidth = 0.0770F, .front = 0.0900F, .back = -0.102F},
    {.z = 1.7360F, .halfWidth = 0.0770F, .front = 0.0870F, .back = -0.101F},
    {.z = 1.7580F, .halfWidth = 0.0720F, .front = 0.0755F, .back = -0.093F},
    {.z = 1.7780F, .halfWidth = 0.0580F, .front = 0.0540F, .back = -0.073F},
    {.z = 1.7920F, .halfWidth = 0.0360F, .front = 0.0270F, .back = -0.046F},
    {.z = 1.7990F, .halfWidth = 0.0020F, .front = -0.0080F, .back = -0.012F},
}};

float bump(float x, float z, float atX, float atZ, float wide, float tall)
{
  const float dx = (x - atX) / wide;
  const float dz = (z - atZ) / tall;
  return std::exp(-0.5F * ((dx * dx) + (dz * dz)));
}

/** How far the features stand out of the plain skull (metres along Y). */
float faceRelief(float x, float z)
{
  const float side = std::abs(x);
  float out = 0.0F;
  // Brow, sockets, and the eyeballs under their lids.
  out += 0.0040F * bump(side, z, 0.027F, 1.7110F, 0.017F, 0.0055F);
  out -= 0.0105F * bump(side, z, 0.0300F, 1.6955F, 0.0130F, 0.0085F);
  out += 0.0048F * bump(side, z, 0.0310F, 1.6925F, 0.0085F, 0.0055F);
  // Nose: a ridge growing towards the tip, wings beside it.
  const float along = std::clamp((1.7070F - z) / 0.0500F, 0.0F, 1.0F);
  const float under = smoothStep(1.6420F, 1.6525F, z);
  const float ridge = 0.0215F * std::pow(along, 1.15F) * under;
  const float ridgeWide = 0.0050F + (0.0042F * along);
  out += ridge * std::exp(-0.5F * (side / ridgeWide) * (side / ridgeWide));
  out += 0.0085F * bump(side, z, 0.0115F, 1.6525F, 0.0048F, 0.0050F);
  // Cheekbones over slightly hollow cheeks.
  out += 0.0050F * bump(side, z, 0.0450F, 1.6735F, 0.0130F, 0.0100F);
  out -= 0.0035F * bump(side, z, 0.0450F, 1.6390F, 0.0110F, 0.0130F);
  // Mouth: rounded over the teeth, two lips, the line between them.
  out += 0.0040F * bump(side, z, 0.0F, 1.6270F, 0.0230F, 0.0150F);
  out += 0.0030F * bump(side, z, 0.0F, 1.6292F, 0.0150F, 0.0030F);
  out += 0.0038F * bump(side, z, 0.0F, 1.6197F, 0.0130F, 0.0034F);
  out -= 0.0034F * bump(side, z, 0.0F, 1.6248F, 0.0190F, 0.0013F);
  out -= 0.0012F * bump(side, z, 0.0F, 1.6370F, 0.0030F, 0.0050F);
  // The fold under the lip and the chin.
  out -= 0.0034F * bump(side, z, 0.0F, 1.6095F, 0.0150F, 0.0036F);
  out += 0.0046F * bump(side, z, 0.0F, 1.5950F, 0.0130F, 0.0070F);
  return out;
}

/** Point of the head's skin at a height and an angle (pi / 2: the face). */
Vec3 headPoint(float z, float angle)
{
  std::size_t next = 1;
  while (next + 1U < HEAD_OUTLINE.size() && HEAD_OUTLINE[next].z < z) ++next;
  const HeadRing& low = HEAD_OUTLINE[next - 1U];
  const HeadRing& high = HEAD_OUTLINE[next];
  const HeadRing& before = HEAD_OUTLINE[next > 1U ? next - 2U : 0U];
  const HeadRing& after =
      HEAD_OUTLINE[std::min(next + 1U, HEAD_OUTLINE.size() - 1U)];
  const float t = std::clamp((z - low.z) / (high.z - low.z), 0.0F, 1.0F);
  // Hermite curve through uneven heights.
  const auto curve = [&](float HeadRing::* of)
  {
    const float span = high.z - low.z;
    const float in = (high.*of - before.*of) / (high.z - before.z) * span;
    const float out = (after.*of - low.*of) / (after.z - low.z) * span;
    const float t2 = t * t;
    const float t3 = t2 * t;
    return ((2.0F * t3) - (3.0F * t2) + 1.0F) * low.*of +
           (t3 - (2.0F * t2) + t) * in +
           ((3.0F * t2) - (2.0F * t3)) * high.*of + (t3 - t2) * out;
  };
  const float halfWidth = std::max(curve(&HeadRing::halfWidth), 0.001F);
  const float front = curve(&HeadRing::front);
  const float back = curve(&HeadRing::back);
  const float ca = std::cos(angle);
  const float sa = std::sin(angle);
  // A little squarer than an ellipse, as skulls are.
  const auto square = [](float value)
  { return std::copysign(std::pow(std::abs(value), 0.90F), value); };
  Vec3 p{.x = halfWidth * square(ca),
         .y = ((front + back) * 0.5F) + ((front - back) * 0.5F * square(sa)),
         .z = z};
  const float facing = smoothStep(0.10F, 0.55F, sa);
  p.y += faceRelief(p.x, z) * facing;
  return p;
}

/** Metres above the hairline (negative: bare skin). */
float aboveHairline(Vec3 p)
{
  // Forehead, a corner at the temple, sideburns before the ear, the nape.
  const float side = std::abs(p.x);
  const float forehead = 1.7500F + (0.0050F * smoothStep(0.020F, 0.045F, side));
  const float sideburn = 1.6760F;
  const float nape = 1.6300F;
  const float toSide = smoothStep(0.048F, 0.022F, p.y);
  const float toBack = smoothStep(-0.012F, -0.050F, p.y);
  const float behindEar = 0.024F * smoothStep(0.0F, -0.014F, p.y) *
                          smoothStep(-0.050F, -0.026F, p.y);
  const float line =
      std::lerp(std::lerp(forehead, sideburn, toSide), nape, toBack) +
      behindEar;
  return p.z - line;
}

/** Skull with its face, both ears, and the hair as a layer over the skull. */
void appendHead(std::vector<SkinVertex>& verts,
                std::vector<std::uint16_t>& indices, const FigureDetail& detail)
{
  const auto refOf = [](Vec3 p) -> std::array<float, 3>
  {
    return {(p.x - BIND_HEAD.x) * 10.0F, (p.y - BIND_HEAD.y) * 10.0F,
            (p.z - BIND_HEAD.z) * 10.0F};
  };
  // Half of the corners sit on the front third, where the features are.
  const auto facing = [](float a) { return a + (0.50F * std::cos(a)); };
  const auto last = static_cast<float>(detail.headRings - 1);
  // Rings crowd between chin and brow.
  const auto heightOf = [&](std::size_t ring, float bottom)
  {
    const float t = static_cast<float>(ring) / last;
    constexpr float TAU = 2.0F * std::numbers::pi_v<float>;
    const float crowd = bottom < 1.60F ? 0.55F : 0.0F;
    const float at =
        t -
        (crowd / TAU * (std::sin(TAU * (t - 0.30F)) + std::sin(TAU * 0.30F)));
    return std::lerp(bottom, HEAD_OUTLINE.back().z, at);
  };
  appendLoft(
      verts, indices, static_cast<std::size_t>(detail.headRings),
      detail.headSectors,
      [&](std::size_t ring, float a) -> SampledPoint
      {
        const Vec3 p =
            headPoint(heightOf(ring, HEAD_OUTLINE.front().z), facing(a));
        return {.pos = p,
                .skin = {BONE_HEAD, 1.0F, BONE_HEAD, REG_HEAD},
                .localRef = refOf(p),
                .vCoord = aboveHairline(p)};
      },
      false, 1);
  // figure.vert lifts this copy of the skull off the skin where hair grows.
  constexpr float HAIR_BOTTOM = 1.6050F;
  appendLoft(
      verts, indices, static_cast<std::size_t>(detail.headRings),
      detail.headSectors,
      [&](std::size_t ring, float a) -> SampledPoint
      {
        const Vec3 p = headPoint(heightOf(ring, HAIR_BOTTOM), facing(a));
        return {.pos = p,
                .skin = {BONE_HEAD, 1.0F, BONE_HEAD, REG_HAIR},
                .localRef = refOf(p),
                .vCoord = aboveHairline(p)};
      },
      false, 1);
  if (!detail.fingers) return;
  // Ears: thin tilted shells; vCoord 2 tells the shader.
  const int around = std::max(detail.headSectors / 4, 8);
  constexpr std::array<float, 7> UP_EAR{-1.0F, -0.86F, -0.45F, 0.0F,
                                        0.45F, 0.86F,  1.0F};
  for (const float xSign : {-1.0F, 1.0F})
  {
    appendLoft(
        verts, indices, UP_EAR.size(), around,
        [&](std::size_t ring, float a) -> SampledPoint
        {
          const float up = UP_EAR[ring];
          const float round = std::sqrt(std::max(1.0F - (up * up), 0.0004F));
          // Wider at the top than at the lobe.
          const float deep = 0.0165F * round * (0.82F + (0.22F * up));
          const float thin = 0.0050F * round;
          const float along = std::sin(a) * deep;
          const float out = std::cos(a) * thin;
          const Vec3 p{
              .x = xSign * (0.0785F + (0.0035F * up) - (along * 0.42F)) + out,
              .y = -0.0130F + (along * 0.90F) - (0.0060F * up),
              .z = 1.6800F + (up * 0.0300F)};
          return {.pos = p,
                  .skin = {BONE_HEAD, 1.0F, BONE_HEAD, REG_HEAD},
                  .localRef = refOf(p),
                  .vCoord = 2.0F + (round * std::sin(a))};
        },
        false, 1);
  }
}

/** How far the shirt's collar and the neck lie back (m): a neck rises
 * forwards. The detailed heads are baked to it (build_match_heads.py). */
float neckLean(float z)
{
  constexpr float NECK_LEAN = 0.024F;
  return NECK_LEAN * smoothStep(1.400F, 1.505F, z) *
         (1.0F - smoothStep(1.505F, 1.600F, z));
}

/**
 * Builds ONE unified, seamless, anatomically sculpted 13-bone GPU-skinned
 * footballer mesh (pelvis-torso-neck-head + 3D layered hair + 2 continuous
 * shorts/thigh/knee/calf/sock/boot legs + 2 continuous shoulder/sleeve/arm/
 * elbow/wrist/hand arms) at one
 * level of detail.
 */
MeshSlice buildCharacter(std::vector<SkinVertex>& verts,
                         std::vector<std::uint16_t>& indices,
                         const FigureDetail& detail, bool slimNeck)
{
  MeshSlice playerSlice{};
  playerSlice.firstIndex = static_cast<std::uint32_t>(indices.size());
  const auto loft =
      [&](std::size_t rings, int sectors,
          const std::function<SampledPoint(std::size_t, float)>& eval,
          bool flipWinding = false)
  {
    const auto around = static_cast<int>(
        std::lround(static_cast<float>(sectors) * detail.roundness));
    appendLoft(verts, indices, rings, std::max(around, 5), eval, flipWinding,
               detail.steps);
  };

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
      {1.516F, 0.058F, 0.058F, -0.003F, BONE_TORSO, 0.62F, BONE_HEAD, REG_NECK},
      {1.545F, 0.052F, 0.055F, -0.003F, BONE_TORSO, 0.34F, BONE_HEAD, REG_NECK},
      {1.568F, 0.050F, 0.055F, -0.001F, BONE_TORSO, 0.12F, BONE_HEAD, REG_NECK},
      // Runs up inside the head.
      {1.600F, 0.047F, 0.050F, -0.006F, BONE_HEAD, 1.00F, BONE_HEAD, REG_NECK},
      {1.625F, 0.030F, 0.030F, -0.010F, BONE_HEAD, 1.00F, BONE_HEAD, REG_NECK},
  };

  loft(coreRings.size(), 32,
       [&](std::size_t r, float a) -> SampledPoint
       {
         const BodyRing& sp = coreRings[r];
         const float ca = std::cos(a);
         const float sa = std::sin(a);
         float rx = sp.rx;
         float ry = sp.ry;
         float yOff = sp.yOff;
         float z = sp.z;
         if (slimNeck && sp.region == REG_NECK)
         {
           // Stays inside the neck of the detailed head.
           rx *= 0.72F;
           ry *= 0.72F;
           z = std::min(z, 1.552F + (0.05F * (z - 1.552F)));
         }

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
         Vec3 p{.x = rx * ca, .y = (ry * sa) + yOff, .z = z};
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
         else  // REG_NECK
         {
           const float nz = std::clamp((z - 1.50F) / 0.095F, 0.0F, 1.0F);
           ref = {ca, sa, nz * 2.0F - 1.0F};
           vCoord = nz;
         }
         // The print stays where it was on the cloth.
         p.y -= neckLean(z);
         return {.pos = p,
                 .skin = {sp.bone0, sp.weight0, sp.bone1, sp.region},
                 .localRef = ref,
                 .vCoord = vCoord};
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

    loft(legRings.size(), 16,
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
    loft(
        bootRings.size(), 14,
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
      {0.822F, 0.006F, 0.020F, 0.000F, 0.006F, 0.00F, 0.00F, REG_ARM, 0.0F},
      {0.830F, 0.014F, 0.038F, 0.000F, 0.006F, 0.00F, 0.00F, REG_ARM, 0.0F},
      {0.848F, 0.017F, 0.040F, 0.000F, 0.006F, 0.00F, 0.00F, REG_ARM, 0.0F},
      {0.868F, 0.019F, 0.034F, 0.000F, 0.004F, 0.00F, 0.00F, REG_ARM, 0.0F},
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

    loft(armRings.size(), 14,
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
           const float tArm = std::clamp((sp.z - 0.77F) / 0.71F, 0.0F, 1.0F);
           return {.pos = p,
                   .skin = {bone0, w0, bone1, sp.region},
                   .localRef = {xSign * ca, sa, sp.z},
                   .vCoord = tArm};
         });

    // Four slightly curled fingers and a thumb, tip to knuckle along +Z.
    struct Digit
    {
      Vec3 tip;
      Vec3 knuckle;
      float radius;
    };
    constexpr std::array<Digit, 5> HAND{{
        {{0.016F, -0.028F, 0.772F}, {0.0F, -0.024F, 0.836F}, 0.0082F},
        {{0.018F, -0.008F, 0.758F}, {0.0F, -0.005F, 0.836F}, 0.0092F},
        {{0.018F, 0.013F, 0.756F}, {0.0F, 0.014F, 0.836F}, 0.0094F},
        {{0.015F, 0.034F, 0.766F}, {0.0F, 0.032F, 0.836F}, 0.0090F},
        {{0.012F, 0.060F, 0.806F}, {0.0F, 0.030F, 0.866F}, 0.0108F},
    }};
    constexpr std::array<float, 5> ALONG{0.0F, 0.06F, 0.45F, 0.80F, 1.0F};
    constexpr std::array<float, 5> GIRTH{0.15F, 0.80F, 1.0F, 1.08F, 1.0F};
    for (const Digit& digit : HAND)
    {
      if (!detail.fingers) break;
      loft(ALONG.size(), 6,
           [&](std::size_t r, float a) -> SampledPoint
           {
             const Vec3 axis =
                 RenderMath::lerp(digit.tip, digit.knuckle, ALONG[r]);
             const float girth = digit.radius * GIRTH[r];
             // Curled towards the body, whose side is -xSign.
             const Vec3 p{.x = shX - (xSign * axis.x) + (girth * std::cos(a)),
                          .y = axis.y + (girth * std::sin(a)),
                          .z = axis.z};
             return {.pos = p,
                     .skin = {bFore, 1.0F, bFore, REG_ARM},
                     .localRef = {std::cos(a), std::sin(a), p.z},
                     .vCoord = 0.0F};
           });
    }
  }

  playerSlice.indexCount =
      static_cast<std::uint32_t>(indices.size()) - playerSlice.firstIndex;
  return playerSlice;
}

/** The ball as its shadow sees it; the picture has a perfect one, ball.vert. */
MeshSlice buildBall(std::vector<SkinVertex>& verts,
                    std::vector<std::uint16_t>& indices)
{
  MeshSlice ballSlice{};
  ballSlice.firstIndex = static_cast<std::uint32_t>(indices.size());
  constexpr int STACKS = 12;
  constexpr int SECTORS = 20;
  const float pi = std::numbers::pi_v<float>;
  appendLoft(
      verts, indices, static_cast<std::size_t>(STACKS + 1), SECTORS,
      [&](std::size_t r, float a) -> SampledPoint
      {
        const float t = static_cast<float>(r) / static_cast<float>(STACKS);
        const float phi = (t - 0.5F) * pi;
        const float c = std::max(std::cos(phi), 0.004F);
        const float s = std::sin(phi);
        const Vec3 p{.x = c * std::cos(a), .y = c * std::sin(a), .z = s};
        return {.pos = p,
                .skin = {0.0F, 1.0F, 0.0F, REG_BALL},
                .localRef = {p.x, p.y, p.z},
                .vCoord = t};
      },
      false, 1);
  ballSlice.indexCount =
      static_cast<std::uint32_t>(indices.size()) - ballSlice.firstIndex;
  return ballSlice;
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
  const Vec3 headFwd = RenderMath::normalize(f.headForward);
  const Vec3 headUp = RenderMath::normalize(perpOf(f.headUp, headFwd));
  const Vec3 headRight = RenderMath::cross(headFwd, headUp);
  bones[BONE_HEAD] = makeBone(BIND_HEAD, f.headCentre - torsoUp * (0.016F * s),
                              headRight, headFwd, headUp, s, s, s);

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

    if (context.temporal())
    {
      PipelineDesc motion = desc;
      motion.vertex = "figure_motion.vert";
      motion.fragment = "motion.frag";
      motion.vertexResources = {.storageBuffers = 2, .uniformBuffers = 2};
      motion.fragmentResources = {.uniformBuffers = 0};
      motion.motion = true;
      motion.depthWrite = false;
      motionPipeline = context.pipeline(motion);
      if (motionPipeline == nullptr) return false;
    }

    PipelineDesc ball;
    ball.vertex = "ball.vert";
    ball.fragment = "ball.frag";
    ball.vertexResources = {.storageBuffers = 1, .uniformBuffers = 1};
    ball.fragmentResources = {.samplers = 1, .uniformBuffers = 2};
    ball.cull = SDL_GPU_CULLMODE_NONE;
    ballPipeline = context.pipeline(ball);
    PipelineDesc rim = ball;
    rim.fragment = "ball_rim.frag";
    rim.blend = Blend::ALPHA;
    ballRimPipeline = context.pipeline(rim);
    if (context.temporal())
    {
      PipelineDesc moved = ball;
      moved.fragment = "ball_motion.frag";
      moved.fragmentResources = {.uniformBuffers = 2};
      moved.motion = true;
      moved.depthWrite = false;
      ballMotionPipeline = context.pipeline(moved);
      if (ballMotionPipeline == nullptr) return false;
    }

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

    heads.create(context);
    std::vector<SkinVertex> verts;
    std::vector<std::uint16_t> indices;
    for (std::size_t level = 0; level < FIGURE_DETAILS.size(); ++level)
    {
      const bool detailed = heads.ready() && level < DETAILED_HEAD_LEVELS;
      playerSlices[level] =
          buildCharacter(verts, indices, FIGURE_DETAILS[level], detailed);
      headSlices[level].firstIndex = static_cast<std::uint32_t>(indices.size());
      appendHead(verts, indices, FIGURE_DETAILS[level]);
      headSlices[level].indexCount =
          static_cast<std::uint32_t>(indices.size()) -
          headSlices[level].firstIndex;
    }
    ballSlice = buildBall(verts, indices);
    vertexBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_VERTEX, verts);
    indexBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_INDEX, indices);

    const std::vector<std::byte> digits = bakeDigitAtlas();
    digitAtlas = context.texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                                 DIGIT_ATLAS_W, DIGIT_H, digits, true);
    digitSampler =
        context.sampler(SDL_GPU_FILTER_LINEAR,
                        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, true, false);

    return pipeline != nullptr && shadowPipeline != nullptr &&
           discPipeline != nullptr && ballPipeline != nullptr &&
           ballRimPipeline != nullptr && vertexBuffer != nullptr &&
           indexBuffer != nullptr && digitAtlas != nullptr &&
           digitSampler != nullptr;
  }

  void release(const Context& context) override
  {
    SDL_ReleaseGPUGraphicsPipeline(context.device(), pipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), shadowPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), discPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), motionPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), ballPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), ballRimPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), ballMotionPipeline);
    oldInstances.release(context);
    SDL_ReleaseGPUBuffer(context.device(), vertexBuffer);
    SDL_ReleaseGPUBuffer(context.device(), indexBuffer);
    SDL_ReleaseGPUTexture(context.device(), digitAtlas);
    SDL_ReleaseGPUSampler(context.device(), digitSampler);
    heads.release(context);
    instances.release(context);
    discs.release(context);
  }

  void upload(const Frame& frame, SDL_GPUCopyPass* copy) override
  {
    figList.clear();
    seeds.clear();
    discList.clear();
    figList.reserve(frame.scene.figures.size() + 1U);

    // Nearest first: the fine models, then the plain ones, front to back.
    byDistance.clear();
    for (const MatchFigure& figure : frame.scene.figures)
    {
      byDistance.push_back(&figure);
    }
    const auto distanceOf = [&frame](const MatchFigure* figure)
    { return RenderMath::length(figure->pelvis - frame.scene.eye); };
    std::ranges::sort(byDistance, {}, distanceOf);
    levelCounts = {};
    for (const MatchFigure* figure : byDistance)
    {
      constexpr float HEIGHT = 1.8F;
      const float pixels = frame.uniforms.forward[3] * HEIGHT /
                           std::max(distanceOf(figure), 0.1F);
      std::size_t level = 0;
      const float share = frame.context.graphics().figureDetail;
      while (pixels * share < FIGURE_DETAILS[level].minPixels) ++level;
      ++levelCounts[level];
    }

    detailedHeads = 0;
    for (std::size_t level = 0; heads.ready() && level < DETAILED_HEAD_LEVELS;
         ++level)
    {
      detailedHeads += levelCounts[level];
    }
    wearers.clear();
    seenWearers.clear();
    const Frustum view =
        Frustum::fromViewProjection(frame.uniforms.viewProjection);

    for (const MatchFigure* figure : byDistance)
    {
      const MatchFigure& f = *figure;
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
      expressionOf(f, frame.scene, inst);
      if (figList.size() < detailedHeads)
      {
        const HeadModel::Choice head = heads.choose(f);
        inst.hands[3] = static_cast<float>(head.person);
        inst.mood[1] = static_cast<float>(head.photo);
        const HeadModel::Wearer wearer{
            .instance = static_cast<std::uint32_t>(figList.size()),
            .head = head};
        wearers.push_back(wearer);
        constexpr float ROOM = 0.35F;
        const Vec3 around{.x = ROOM, .y = ROOM, .z = ROOM};
        if (view.intersectsBox(f.headCentre - around, f.headCentre + around))
        {
          seenWearers.push_back(wearer);
        }
      }
      figList.push_back(inst);
      seeds.push_back(f.seed);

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
    if (frame.temporal != nullptr) uploadOld(frame, copy);
    discs.uploadOf(frame.context, copy, discList);
  }

  void drawShadow(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    SDL_BindGPUGraphicsPipeline(pass, shadowPipeline);
    drawAll(pass, true);
    heads.drawShadow(frame, pass, instances.get(), wearers);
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
    drawAll(pass, false);
    drawBall(frame, pass, ballPipeline);
    heads.draw(frame, pass, instances.get(), seenWearers);
  }

  void drawMotion(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    if (figList.empty() || frame.temporal == nullptr) return;
    const HeadModel::Steps steps{
        .now = frame.steadyView, .before = frame.temporal->before, .sheet = {}};
    SDL_BindGPUGraphicsPipeline(pass, motionPipeline);
    SDL_PushGPUVertexUniformData(frame.commands, 1, &steps, sizeof(steps));
    SDL_GPUBuffer* old = oldInstances.get();
    SDL_BindGPUVertexStorageBuffers(pass, 1, &old, 1);
    drawAll(pass, false);
    if (hasBall)
    {
      const BallSteps ballSteps{.now = steps.now,
                                .before = steps.before,
                                .bone = oldList.back().bones[0]};
      SDL_BindGPUGraphicsPipeline(pass, ballMotionPipeline);
      SDL_PushGPUFragmentUniformData(frame.commands, 1, &ballSteps,
                                     sizeof(ballSteps));
      SDL_GPUBuffer* now = instances.get();
      SDL_BindGPUVertexStorageBuffers(pass, 0, &now, 1);
      SDL_DrawGPUPrimitives(pass, 6, 1, 0, playerCount);
    }
    heads.drawMotion(frame, pass, steps, instances.get(), old, seenWearers);
  }

  void drawTransparent(const Frame& frame, SDL_GPURenderPass* pass) override
  {
    if (!discList.empty())
    {
      SDL_BindGPUGraphicsPipeline(pass, discPipeline);
      SDL_GPUBuffer* buf = discs.get();
      SDL_BindGPUVertexStorageBuffers(pass, 0, &buf, 1);
      SDL_DrawGPUPrimitives(pass, 6, static_cast<Uint32>(discList.size()), 0,
                            0);
    }
    drawBall(frame, pass, ballRimPipeline);
  }

 private:
  /** Of ball_motion.frag. */
  struct BallSteps
  {
    decltype(HeadModel::Steps::now) now{};
    decltype(HeadModel::Steps::before) before{};
    BoneMat bone{};
  };

  void drawBall(const Frame& frame, SDL_GPURenderPass* pass,
                SDL_GPUGraphicsPipeline* look) const
  {
    if (!hasBall) return;
    SDL_BindGPUGraphicsPipeline(pass, look);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &style, sizeof(style));
    SDL_BindGPUFragmentSamplers(pass, 0, &frame.shadowMap, 1);
    SDL_GPUBuffer* all = instances.get();
    SDL_BindGPUVertexStorageBuffers(pass, 0, &all, 1);
    SDL_DrawGPUPrimitives(pass, 6, 1, 0, playerCount);
  }

  /** The same figures in the same order, bent as they were a frame ago. */
  void uploadOld(const Frame& frame, SDL_GPUCopyPass* copy)
  {
    oldList = figList;
    const auto whereOf = [](const FigureInstance& f)
    {
      const BoneMat& hips = f.bones[0];
      return Vec3{.x = hips.r0[3], .y = hips.r1[3], .z = hips.r2[3]};
    };
    // Further than this in one frame is a jump, not a step.
    constexpr float JUMP = 2.0F;
    const auto restore = [&](std::size_t at,
                             const std::vector<FigureInstance>& from,
                             std::size_t place)
    {
      if (RenderMath::length(whereOf(figList[at]) - whereOf(from[place])) <
          JUMP)
      {
        oldList[at].bones = from[place].bones;
      }
    };
    const bool cut = frame.temporal->jitter[2] > 0.5F;
    for (std::size_t at = 0; at < seeds.size() && !cut; ++at)
    {
      const auto found = std::ranges::find(lastSeeds, seeds[at]);
      if (found != lastSeeds.end())
      {
        restore(at, lastList,
                static_cast<std::size_t>(found - lastSeeds.begin()));
      }
    }
    if (!cut && hasBall && lastHadBall)
    {
      restore(figList.size() - 1U, lastList, lastList.size() - 1U);
    }
    oldInstances.uploadOf(frame.context, copy, oldList);
    lastList = figList;
    lastSeeds = seeds;
    lastHadBall = hasBall;
  }

  void drawAll(SDL_GPURenderPass* pass, bool shadow) const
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
    const auto drawSlice = [pass](const MeshSlice& slice, std::uint32_t count,
                                  std::uint32_t firstFigure)
    {
      if (count > 0U)
      {
        SDL_DrawGPUIndexedPrimitives(pass, slice.indexCount, count,
                                     slice.firstIndex, 0, firstFigure);
      }
    };
    if (shadow)
    {
      drawSlice(playerSlices.back(), playerCount, 0U);
      drawSlice(headSlices.back(), playerCount - detailedHeads, detailedHeads);
    }
    std::uint32_t first = 0;
    for (std::size_t level = 0; level < playerSlices.size() && !shadow; ++level)
    {
      drawSlice(playerSlices[level], levelCounts[level], first);
      if (first >= detailedHeads)
      {
        drawSlice(headSlices[level], levelCounts[level], first);
      }
      first += levelCounts[level];
    }
    if (hasBall && shadow)
    {
      SDL_DrawGPUIndexedPrimitives(pass, ballSlice.indexCount, 1U,
                                   ballSlice.firstIndex, 0, playerCount);
    }
  }

  FigureStyle style = DEFAULT_STYLE;
  SDL_GPUGraphicsPipeline* pipeline = nullptr;
  SDL_GPUGraphicsPipeline* shadowPipeline = nullptr;
  SDL_GPUGraphicsPipeline* discPipeline = nullptr;
  SDL_GPUGraphicsPipeline* ballPipeline = nullptr;
  SDL_GPUGraphicsPipeline* ballRimPipeline = nullptr;
  SDL_GPUGraphicsPipeline* ballMotionPipeline = nullptr;
  SDL_GPUBuffer* vertexBuffer = nullptr;
  SDL_GPUBuffer* indexBuffer = nullptr;
  SDL_GPUTexture* digitAtlas = nullptr;
  SDL_GPUSampler* digitSampler = nullptr;
  std::array<MeshSlice, FIGURE_DETAILS.size()> playerSlices{};
  /** Figures drawn at each level, in the order of the instances. */
  std::array<std::uint32_t, FIGURE_DETAILS.size()> levelCounts{};
  std::array<MeshSlice, FIGURE_DETAILS.size()> headSlices{};
  HeadModel heads;
  /** The first so many instances wear detailed heads. */
  std::uint32_t detailedHeads = 0;
  std::vector<HeadModel::Wearer> wearers;
  std::vector<HeadModel::Wearer> seenWearers;
  std::vector<const MatchFigure*> byDistance;
  MeshSlice ballSlice{};
  StreamBuffer instances{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
  StreamBuffer discs{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
  std::vector<FigureInstance> figList;
  std::vector<ContactDisc> discList;
  SDL_GPUGraphicsPipeline* motionPipeline = nullptr;
  StreamBuffer oldInstances{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ};
  /** Who the instances are, and all of it a frame ago. */
  std::vector<std::uint32_t> seeds;
  std::vector<FigureInstance> oldList;
  std::vector<FigureInstance> lastList;
  std::vector<std::uint32_t> lastSeeds;
  bool lastHadBall = false;
  std::uint32_t playerCount = 0;
  bool hasBall = false;
};
}  // namespace

std::unique_ptr<Pass> makeFigurePass()
{
  return std::make_unique<FigurePass>();
}
}  // namespace MatchGpu
