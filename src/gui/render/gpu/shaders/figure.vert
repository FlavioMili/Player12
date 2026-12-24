#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

struct BoneMat
{
  vec4 r0;
  vec4 r1;
  vec4 r2;
};

struct FigureInstance
{
  BoneMat bones[13];
  vec4 shirt;   // rgb shirt, a squadNumber
  vec4 trim;    // rgb trim, a goalkeeper
  vec4 shorts;  // rgb shorts, a touchline
  vec4 socks;   // rgb socks, a hairStyle
  vec4 skin;    // rgb skin, a beard
  vec4 hair;    // rgb hair, a seed
  vec4 boots;   // rgb boots, a isBall
  vec4 hands;   // rgb hands/gloves, a pad
  vec4 print;   // rgb print, a two-tone shirt
  vec4 face;    // xy gaze (metres), z lids shut, w mouth open
  vec4 mood;    // x -1 crushed .. 1 beaming
};

layout(set = 0, binding = 0, std430) readonly buffer Figures
{
  FigureInstance figures[];
};

#ifdef SHADOW
layout(set = 1, binding = 1) uniform Which { uint light; } which;
#endif

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inSkin;      // x bone0, y weight0, z bone1, w regionId
layout(location = 4) in vec3 inLocalRef;  // region-local coordinates

layout(location = 0) out vec3 world;
layout(location = 1) out vec3 normal;
layout(location = 2) out vec3 localRef;
layout(location = 3) out vec2 uv;
layout(location = 4) out vec4 colA;  // rgb primary, a regionId
layout(location = 5) out vec4 colB;  // rgb secondary, a param0
layout(location = 6) out vec4 colC;  // rgb accent/print, a param1
layout(location = 8) flat out int part;  // regions never blend
layout(location = 9) flat out vec4 life;  // xy gaze, z lids shut, w mouth open
layout(location = 7) out vec4 meta;  // x number/hairStyle, y gk/beard, z touchline/seed, w seed

vec3 applyBonePos(BoneMat m, vec3 p)
{
  vec4 p4 = vec4(p, 1.0);
  return vec3(dot(m.r0, p4), dot(m.r1, p4), dot(m.r2, p4));
}

vec3 applyBoneDir(BoneMat m, vec3 n)
{
  return vec3(dot(m.r0.xyz, n), dot(m.r1.xyz, n), dot(m.r2.xyz, n));
}

float sq(float v) { return v * v; }

// Thickness of the hair over the skull; below the hairline it dives under it.
float hairLift(vec3 p, float aboveLine, int style, float seed)
{
  if (style == 4) return -0.006;
  // Hairlines recede differently; long hair falls lower at the back.
  float front = smoothstep(0.02, 0.06, p.y);
  float temple = front * smoothstep(0.018, 0.045, abs(p.x));
  aboveLine -= front * 0.006 * fract(seed * 13.7) + temple * 0.014 * fract(seed * 29.3);
  float back = 1.0 - smoothstep(-0.05, 0.01, p.y);
  if (style == 3) aboveLine += back * 0.022;
  float top = smoothstep(1.735, 1.785, p.z);
  float side = 1.0 - smoothstep(1.70, 1.745, p.z);
  float locks = sin(atan(p.x, p.y) * 9.0 + seed * 40.0 + p.z * 60.0) *
                sin(p.z * 190.0 + p.x * 70.0 + seed * 17.0);
  float thick = 0.0075 + top * 0.0045;
  float rough = 0.0012;
  if (style == 1) { thick = 0.0026; rough = 0.0; }
  else if (style == 2)
  {
    thick = 0.0060 + top * (0.013 + 0.012 * smoothstep(-0.03, 0.05, p.y));
    rough = 0.0030;
  }
  else if (style == 3) { thick = 0.0125 + top * 0.003 + back * 0.006; rough = 0.0022; }
  else thick *= 1.0 - 0.45 * side;  // clipped sides
  float grown = smoothstep(-0.002, 0.016, aboveLine);
  return mix(-0.0045, thick + rough * locks, grown);
}

// No two faces alike: breadth, jaw, nose, chin and brow from the player's own
// number; then the mouth opens and its corners follow the mood.
vec3 ownFace(vec3 p, float seed, float open, float joy, bool isEar)
{
  vec4 own = fract(vec4(seed) * vec4(17.13, 41.77, 73.31, 97.61)) * 2.0 - 1.0;
  float side = abs(p.x);
  float jaw = 1.0 - smoothstep(1.600, 1.665, p.z);
  float face = smoothstep(0.03, 0.08, p.y);
  if (!isEar)
  {
    float nose = exp(-0.5 * sq(side / 0.012)) * smoothstep(1.640, 1.654, p.z) *
                 (1.0 - smoothstep(1.660, 1.705, p.z)) * face;
    p.y += nose * (0.0032 * own.z);
    p.x *= 1.0 + 0.16 * own.w * nose;
    p.y += 0.0040 * own.x * face * (1.0 - smoothstep(1.592, 1.612, p.z));  // chin
    p.y += 0.0020 * own.y * face * exp(-0.5 * sq((p.z - 1.711) / 0.006));  // brow

    float lower = face * (1.0 - smoothstep(1.6236, 1.6254, p.z));
    p.z -= lower * open * 0.0105 * (1.0 - smoothstep(0.012, 0.050, side));
    p.y -= lower * open * 0.0030;
    float corner = exp(-0.5 * (sq((side - 0.023) / 0.009) + sq((p.z - 1.6250) / 0.007))) * face;
    p.z += corner * joy * 0.0042;
    p.x += sign(p.x) * corner * max(joy, 0.0) * 0.0035;
    float cheek = exp(-0.5 * (sq((side - 0.038) / 0.012) + sq((p.z - 1.660) / 0.011))) * face;
    p.y += cheek * max(joy, 0.0) * 0.0030;
    p.x *= 1.0 + jaw * (0.050 * own.x + 0.030 * own.w);
  }
  p.x *= 1.0 + 0.030 * own.y;
  p.z = 1.69 + (p.z - 1.69) * (1.0 + 0.030 * own.z * jaw);
  return p;
}

void main()
{
  FigureInstance f = figures[gl_InstanceIndex];
  vec3 bindPos = inPos;
  int region = int(inSkin.w + 0.5);
  part = region;

  life = f.face;
  if (region == 4 || region == 5)
  {
    bool isEar = inUv.y > 0.9;
    if (region == 5) bindPos += inNormal * hairLift(bindPos, inUv.y, int(f.socks.a + 0.5), f.hair.a);
    bindPos = ownFace(bindPos, f.hair.a, f.face.w, f.mood.x, isEar);
  }

  // Smooth 2-bone linear blend skinning (zero joint cracks or pinches!).
  int b0 = clamp(int(inSkin.x + 0.5), 0, 12);
  int b1 = clamp(int(inSkin.z + 0.5), 0, 12);
  float w0 = clamp(inSkin.y, 0.0, 1.0);
  float w1 = 1.0 - w0;

  vec3 posW = applyBonePos(f.bones[b0], bindPos) * w0;
  vec3 normW = applyBoneDir(f.bones[b0], inNormal) * w0;
  if (w1 > 0.001)
  {
    posW += applyBonePos(f.bones[b1], bindPos) * w1;
    normW += applyBoneDir(f.bones[b1], inNormal) * w1;
  }

  world = posW;
  normal = normalize(normW);
  localRef = inLocalRef;
  uv = inUv;

  // Pack the region's relevant linear colours for the fragment shader.
  vec3 cA = f.shirt.rgb;
  vec3 cB = f.trim.rgb;
  vec3 cC = f.print.rgb;
  vec4 m = vec4(f.shirt.a, f.trim.a, f.shorts.a, f.hair.a);

  if (region == 2)  // Shorts pelvis
  {
    cA = f.shorts.rgb;
    cB = f.trim.rgb;
    cC = f.shorts.rgb;
  }
  else if (region == 3)  // Neck
  {
    cA = f.skin.rgb;
    cB = f.trim.rgb;
    cC = f.skin.rgb;
  }
  else if (region == 4 || region == 5)  // Head & 3D Hair
  {
    cA = f.skin.rgb;
    cB = f.hair.rgb;
    cC = f.hair.rgb;
    m = vec4(f.socks.a, f.skin.a, f.hair.a, f.mood.x);
  }
  else if (region == 6)  // Continuous leg: shorts -> thigh -> knee -> sock/calf
  {
    cA = f.shorts.rgb;
    cB = f.skin.rgb;
    cC = f.socks.rgb;
    // Pack trim luminance/hue via colB.a and colC.a? No, pass trim cleanly!
    // Wait: we have colA, colB, colC; for legs we pack trim in meta.xyz?
    // Even cleaner: socks = cC, skin = cB, shorts = cA; sock top stripe uses
    // f.trim via a subtle harmonic or pack trim in meta.xyz for legs!
    m = vec4(f.trim.rgb, f.shorts.a);
  }
  else if (region == 7)  // Sleek football cleat
  {
    cA = f.boots.rgb;
    cB = f.trim.rgb;
    cC = vec3(0.035, 0.038, 0.044);
  }
  else if (region == 8)  // Continuous arm + hand/GK glove (zero wrist seam!)
  {
    // A two-tone shirt has contrast sleeves.
    cA = mix(f.shirt.rgb, f.trim.rgb, f.print.a);
    cB = f.skin.rgb;
    cC = f.hands.rgb;
    m = vec4(mix(f.trim.rgb, f.shirt.rgb, f.print.a), max(f.trim.a, f.shorts.a));
  }
  else if (region == 10)  // Geodesic match football
  {
    cA = f.shirt.rgb;
    cB = f.trim.rgb;
    cC = f.print.rgb;
  }

  colA = vec4(cA, inSkin.w);
  colB = vec4(cB, f.trim.a);
  colC = vec4(cC, region == 1 ? f.print.a : f.shorts.a);
  meta = m;

#ifdef SHADOW
  gl_Position = frame.lightViewProjection[which.light] * vec4(world, 1.0);
#else
  gl_Position = frame.viewProjection * vec4(world, 1.0);
#endif
}
