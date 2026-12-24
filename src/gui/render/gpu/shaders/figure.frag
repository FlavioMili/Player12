#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 2, binding = 1) uniform sampler2D digitAtlas;

layout(set = 3, binding = 1, std140) uniform FigureStyle
{
  vec4 roughness;  // x kit, y skin, z boot, w ball
  vec4 detail;     // x fabric weave, y print contrast, z contact shadow, w unused
} style;

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 localPos;
layout(location = 3) in vec2 uv;
layout(location = 4) in vec4 colA;  // rgb primary, a partKind
layout(location = 5) in vec4 colB;  // rgb secondary
layout(location = 6) in vec4 colC;  // rgb accent/print/hair
layout(location = 7) in vec4 meta;  // x number, y flag/hairStyle, z beard/seed, w unused

layout(location = 0) out vec4 outColor;

// Sample a 1- or 2-digit squad number cleanly on the back of the jersey.
float sampleSquadNumber(vec2 backUv, int num)
{
  if (num <= 0 || num > 99) return 0.0;
  if (backUv.x < 0.0 || backUv.x > 1.0 || backUv.y < 0.0 || backUv.y > 1.0) return 0.0;
  if (num < 10)
  {
    float u = (backUv.x - 0.25) * 2.0;
    if (u < 0.0 || u > 1.0) return 0.0;
    return texture(digitAtlas, vec2((float(num) + u) * 0.1, 1.0 - backUv.y)).r;
  }
  int tens = num / 10;
  int ones = num % 10;
  if (backUv.x < 0.5)
  {
    float u = backUv.x * 2.0;
    return texture(digitAtlas, vec2((float(tens) + u) * 0.1, 1.0 - backUv.y)).r;
  }
  float u = (backUv.x - 0.5) * 2.0;
  return texture(digitAtlas, vec2((float(ones) + u) * 0.1, 1.0 - backUv.y)).r;
}

// Analytical truncated-icosahedron match-ball panels in local sphere space.
float icosaPatch(vec3 p)
{
  const float phi = 1.61803399;
  vec3 dirs[6] = vec3[](
      normalize(vec3(0.0, 1.0, phi)),
      normalize(vec3(0.0, -1.0, phi)),
      normalize(vec3(1.0, phi, 0.0)),
      normalize(vec3(-1.0, phi, 0.0)),
      normalize(vec3(phi, 0.0, 1.0)),
      normalize(vec3(phi, 0.0, -1.0)));
  float m = 0.0;
  for (int i = 0; i < 6; ++i)
  {
    m = max(m, abs(dot(p, dirs[i])));
  }
  return m;
}

void main()
{
  int kind = int(colA.a + 0.5);
  vec3 n = normalize(normal);
  vec3 albedo = colA.rgb;
  float rough = style.roughness.x;
  float spec = 0.04;
  float wetness = clamp(frame.params.y, 0.0, 1.0);

  if (kind == 1)  // Athletic jersey torso (collar, trim stripes, back number)
  {
    float z = localPos.z;  // -1 waist .. +1 neck
    // Subtle athletic fabric fold variation.
    float fold = 1.0 + style.detail.x * sin(uv.x * 18.84 + z * 4.0) * 0.5;
    albedo *= fold;
    // Neck collar ring & side trim stripes.
    if (z > 0.80)
    {
      albedo = mix(albedo, colB.rgb, smoothstep(0.80, 0.90, z));
    }
    if (abs(localPos.y) < 0.18 && abs(localPos.x) > 0.72)
    {
      albedo = mix(albedo, colB.rgb, 0.85);
    }
    // Crisp squad number printed on the back (-Y is back, +Y is chest).
    int num = int(meta.x + 0.5);
    if (num > 0 && localPos.y < -0.15)
    {
      vec2 numUv = vec2(localPos.x * 0.85 + 0.5, (z + 0.48) / 0.95);
      float ink = sampleSquadNumber(numUv, num);
      albedo = mix(albedo, colC.rgb, ink * style.detail.y);
      rough = mix(rough, 0.45, ink);
    }
    // Subtle club crest patch on left chest (+Y front).
    if (num > 0 && localPos.y > 0.25 && localPos.x > 0.18 && localPos.x < 0.46 &&
        z > 0.24 && z < 0.52)
    {
      albedo = mix(albedo, colB.rgb, 0.85);
    }
  }
  else if (kind == 2)  // Shorts pelvis
  {
    if (abs(localPos.y) < 0.16 && abs(localPos.x) > 0.76)
    {
      albedo = mix(albedo, colB.rgb, 0.85);
    }
    albedo *= 0.94 + 0.06 * smoothstep(-1.0, 1.0, localPos.z);
  }
  else if (kind == 3)  // Thigh (top half shorts, lower half bare skin)
  {
    float t = localPos.z * 0.5 + 0.5;  // 0 hip -> 1 knee
    float shortCut = meta.y > 0.5 ? 1.1 : 0.46;
    float isSkin = smoothstep(shortCut - 0.04, shortCut + 0.04, t);
    albedo = mix(colA.rgb, colB.rgb, isSkin);
    // Subtle shorts hem shadow right on the bare thigh.
    float hemAo = 1.0 - 0.22 * smoothstep(shortCut, shortCut + 0.06, t) * (1.0 - smoothstep(shortCut + 0.06, shortCut + 0.18, t));
    albedo *= hemAo;
    rough = mix(style.roughness.x, style.roughness.y, isSkin);
  }
  else if (kind == 4)  // Shin (knee skin, turned-down sock band, sock calf)
  {
    float t = localPos.z * 0.5 + 0.5;  // 0 knee -> 1 ankle
    if (meta.y > 0.5)
    {
      albedo = colA.rgb;  // Tracksuit/trouser leg for touchline staff
    }
    else
    {
      float sockTop = 0.16;
      float bandEnd = 0.27;
      float inSock = smoothstep(sockTop - 0.03, sockTop + 0.03, t);
      float inBand = inSock * (1.0 - smoothstep(bandEnd - 0.03, bandEnd + 0.03, t));
      albedo = mix(colB.rgb, colA.rgb, inSock);
      albedo = mix(albedo, colC.rgb, inBand * 0.9);
      rough = mix(style.roughness.y, style.roughness.x, inSock);
    }
  }
  else if (kind == 5)  // Upper arm (jersey sleeve -> bare skin, or long sleeve)
  {
    float t = localPos.z * 0.5 + 0.5;  // 0 shoulder -> 1 elbow
    float sleeveCut = meta.y > 0.5 ? 1.1 : 0.54;
    float isSkin = smoothstep(sleeveCut - 0.04, sleeveCut + 0.04, t);
    float cuff = (1.0 - isSkin) * smoothstep(sleeveCut - 0.12, sleeveCut - 0.04, t);
    albedo = mix(colA.rgb, colC.rgb, cuff * 0.75);
    albedo = mix(albedo, colB.rgb, isSkin);
    rough = mix(style.roughness.x, style.roughness.y, isSkin);
  }
  else if (kind == 6)  // Forearm (bare skin or GK long sleeve + gloves)
  {
    float t = localPos.z * 0.5 + 0.5;  // 0 elbow -> 1 wrist/hand
    float gloveCut = meta.y > 0.5 ? 0.68 : 0.82;
    float isHand = smoothstep(gloveCut - 0.04, gloveCut + 0.04, t);
    albedo = mix(colA.rgb, colB.rgb, isHand);
    rough = mix(meta.y > 0.5 ? style.roughness.x : style.roughness.y,
                meta.y > 0.5 ? 0.45 : style.roughness.y, isHand);
  }
  else if (kind == 7)  // Sculpted head (hairstyle + beard + facial accents)
  {
    int hairStyle = int(meta.y + 0.5);
    bool hasBeard = meta.z > 0.5;
    vec3 p = normalize(localPos);
    rough = style.roughness.y;
    vec3 skinCol = colA.rgb;
    vec3 hairCol = colB.rgb * 0.45;

    // Realistic hairline covering crown, sides and nape of neck.
    float frontLine = hairStyle == 1 ? 0.44 : (hairStyle == 2 ? 0.16 : 0.24);
    float backLine = hairStyle == 3 ? -0.68 : (hairStyle == 1 ? 0.08 : -0.34);
    float hairCut = mix(backLine, frontLine, clamp(p.y * 0.5 + 0.5, 0.0, 1.0));
    float sideBurn = (abs(p.x) > 0.62 && p.y < 0.35 && p.z > -0.25) ? 0.85 : 0.0;
    float isHair = max(smoothstep(hairCut - 0.06, hairCut + 0.06, p.z), sideBurn);
    if (hairStyle == 1)
    {
      isHair *= 0.65;
    }
    albedo = mix(skinCol, hairCol, isHair);
    rough = mix(rough, 0.74, isHair);

    if (hasBeard && p.y > 0.08 && p.z < -0.14 && p.z > -0.85)
    {
      float beardMask = smoothstep(0.08, 0.32, p.y) * smoothstep(-0.14, -0.30, p.z);
      albedo = mix(albedo, hairCol, beardMask * 0.82);
    }
    if (p.y > 0.55 && abs(p.z - 0.06) < 0.16 && abs(p.x) > 0.16 && abs(p.x) < 0.52)
    {
      float eye = 1.0 - smoothstep(0.06, 0.14, length(vec2(abs(p.x) - 0.32, p.z - 0.05)));
      albedo *= mix(1.0, 0.35, eye * 0.80);
    }
  }
  else if (kind == 8)  // Sculpted football boot
  {
    // Dark studded sole on bottom (-Y of boot frame), bright upper + heel stripe.
    float sole = 1.0 - smoothstep(-0.48, -0.26, localPos.y);
    float stripe = smoothstep(0.10, 0.24, abs(localPos.z)) * (1.0 - smoothstep(0.24, 0.38, abs(localPos.z)));
    albedo = mix(colA.rgb, colB.rgb, stripe * 0.55);
    albedo = mix(albedo, colC.rgb, sole);
    rough = mix(style.roughness.z, 0.72, sole);
    spec = 0.06;
  }
  else if (kind == 9)  // Geodesic match football (pentagon/hexagon panels)
  {
    vec3 p = normalize(localPos);
    float patchVal = icosaPatch(p);
    float fw = max(fwidth(patchVal), 0.004);
    float pentagon = smoothstep(0.905 - fw, 0.915 + fw, patchVal);
    float ring = smoothstep(0.885 - fw, 0.895, patchVal) * (1.0 - smoothstep(0.902, 0.912 + fw, patchVal));
    float seam = smoothstep(0.790 - fw, 0.798, patchVal) * (1.0 - smoothstep(0.802, 0.812 + fw, patchVal));
    // High-visibility winter orange match ball in snow so it pops against dusted turf.
    float winterBall = smoothstep(0.25, 0.65, frame.weather.y);
    vec3 baseCol = mix(colA.rgb, vec3(0.96, 0.34, 0.025), winterBall);
    vec3 patchCol = mix(colB.rgb, vec3(0.035, 0.055, 0.14), winterBall);
    albedo = mix(baseCol, patchCol, pentagon * 0.92);
    albedo = mix(albedo, colC.rgb, ring * 0.85);
    albedo *= mix(1.0, 0.62, seam);
    rough = style.roughness.w * mix(1.0, 0.55, wetness);
    spec = mix(0.055, 0.095, wetness);
  }

  // Slight rain sheen on kits and skin.
  rough *= mix(1.0, 0.68, wetness);
  vec3 lit = shade(albedo, n, world, rough, spec);
  outColor = opaqueOutput(lit, world);
}
