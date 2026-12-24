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

void main()
{
  FigureInstance f = figures[gl_InstanceIndex];
  vec3 bindPos = inPos;
  int region = int(inSkin.w + 0.5);
  part = region;

  // Per-player 3D hair silhouette shaping in bind space (0 short fade, 1 buzz,
  // 2 textured volume/quiff, 3 longer flowing nape, 4 shaved tucked in).
  if (region == 5)
  {
    int hairStyle = int(f.socks.a + 0.5);
    vec3 headCentre = vec3(0.0, 0.0, 1.69);
    vec3 d = bindPos - headCentre;
    if (hairStyle == 4)
    {
      // Shaved head: tuck hair cap cleanly beneath skull surface.
      bindPos = headCentre + d * 0.86;
    }
    else if (hairStyle == 1)
    {
      // Close-cropped buzz cut.
      bindPos = headCentre + d * 0.945;
    }
    else if (hairStyle == 2)
    {
      // Athletic textured volume / fuller crown & slight front lift.
      float topBoost = smoothstep(0.02, 0.11, d.z);
      d.z += topBoost * 0.020;
      d.xy *= 1.0 + topBoost * 0.06;
      bindPos = headCentre + d;
    }
    else if (hairStyle == 3)
    {
      // Longer flowing hair extending down nape & covering upper sides.
      float backMask = smoothstep(0.02, -0.06, d.y);
      float lowMask = 1.0 - smoothstep(-0.02, 0.06, d.z);
      d.z -= backMask * lowMask * 0.048;
      d.xy *= 1.04 + backMask * 0.04;
      bindPos = headCentre + d;
    }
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
    m = vec4(f.socks.a, f.skin.a, f.hair.a, f.hair.a);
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
