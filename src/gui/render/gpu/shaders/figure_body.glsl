// A footballer or the ball, bent by his joints. With MOTION: only how far
// each spot moved since the last picture.

#include "figure_data.glsl"


#ifdef MOTION
layout(set = 0, binding = 1, std430) readonly buffer OldFigures
{
  FigureInstance oldFigures[];
};
layout(set = 1, binding = 1, std140, row_major) uniform Steps
{
  mat4 now;     // world to this picture, without its shift
  mat4 before;  // and to the last one
  vec4 sheet;   // z corners, w people of the detailed heads
} steps;
layout(location = 0) out vec3 seenNow;
layout(location = 1) out vec3 seenBefore;

// Same place as in the picture; a hair nearer, to win against itself.
void placeMotion(vec3 world, vec3 old)
{
  seenNow = (steps.now * vec4(world, 1.0)).xyw;
  seenBefore = (steps.before * vec4(old, 1.0)).xyw;
  gl_Position = frame.viewProjection * vec4(world, 1.0);
  gl_Position.z -= 2e-6 * gl_Position.w;
}
#endif

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inSkin;      // x bone0, y weight0, z bone1, w regionId
layout(location = 4) in vec3 inLocalRef;  // region-local coordinates

#ifndef MOTION
layout(location = 0) out vec3 world;
layout(location = 1) out vec3 normal;
layout(location = 2) out vec3 localRef;
layout(location = 3) out vec2 uv;
layout(location = 4) out vec4 colA;  // rgb primary, a regionId
layout(location = 5) out vec4 colB;  // rgb secondary, a param0
layout(location = 6) out vec4 colC;  // rgb accent/print, a param1
layout(location = 8) flat out int part;  // regions never blend
layout(location = 7) out vec4 meta;  // x number/hairStyle, y gk/beard, z touchline/seed, w seed
#endif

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

void main()
{
  FigureInstance f = figures[gl_InstanceIndex];
  vec3 bindPos = inPos;
  int region = int(inSkin.w + 0.5);

  if (region == 5)
  {
    bindPos += inNormal * hairLift(bindPos, inUv.y, int(f.socks.a + 0.5), f.hair.a);
  }

  // Smooth 2-bone linear blend skinning (zero joint cracks or pinches!).
  int b0 = clamp(int(inSkin.x + 0.5), 0, 12);
  int b1 = clamp(int(inSkin.z + 0.5), 0, 12);
  float w0 = clamp(inSkin.y, 0.0, 1.0);
  float w1 = 1.0 - w0;

#ifdef MOTION
  FigureInstance o = oldFigures[gl_InstanceIndex];
  placeMotion(applyBonePos(f.bones[b0], bindPos) * w0 + applyBonePos(f.bones[b1], bindPos) * w1,
              applyBonePos(o.bones[b0], bindPos) * w0 + applyBonePos(o.bones[b1], bindPos) * w1);
#else
  part = region;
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

  gl_Position = frame.viewProjection * vec4(world, 1.0);
#endif
}
