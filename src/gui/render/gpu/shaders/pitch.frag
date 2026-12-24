#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 2, binding = 1) uniform sampler2D grassDetail;

layout(set = 3, binding = 1, std140) uniform PitchStyle
{
  vec4 grassDark;
  vec4 grassLight;
  vec4 surroundGrass;
  vec4 trackColor;
  vec4 wearSoil;
  vec4 wearStraw;
  vec4 chalkColor;
  vec4 detail;   // x cross-stripe, y anisotropy, z normal strength, w wear
  vec4 surface;  // x dry rough, y wet rough, z dry spec, w wet spec
} style;

layout(location = 0) in vec3 world;
layout(location = 0) out vec4 color;

const float PITCH_L = 105.0;
const float PITCH_W = 68.0;
const float HALF_L = 52.5;
const float HALF_W = 34.0;
const float LINE_HALF = 0.06;

float aaLine(float dist, float halfWidth)
{
  float fw = max(fwidth(dist), 0.0015);
  return 1.0 - smoothstep(halfWidth - fw * 0.55, halfWidth + fw * 0.65, dist);
}

float segDist(vec2 p, vec2 a, vec2 b)
{
  vec2 ab = b - a;
  float t = clamp(dot(p - a, ab) / max(dot(ab, ab), 1e-6), 0.0, 1.0);
  return length(p - (a + ab * t));
}

float dashedSeg(vec2 p, vec2 a, vec2 b, float dashLen)
{
  vec2 ab = b - a;
  float len = length(ab);
  vec2 dir = ab / max(len, 1e-5);
  float along = dot(p - a, dir);
  if (along < -0.2 || along > len + 0.2) return 100.0;
  float perp = abs(dot(p - a, vec2(-dir.y, dir.x)));
  float cycle = mod(max(along, 0.0), dashLen * 2.0);
  float endDist = max(0.0, max(-along, along - len));
  float dashDist = max(0.0, cycle - dashLen);
  return length(vec2(perp, max(endDist, dashDist)));
}

float pitchMarkings(vec2 p)
{
  // Fast reject far outside the playing area & technical zones.
  if (p.x < -1.5 || p.x > PITCH_L + 1.5 || p.y < -4.0 || p.y > PITCH_W + 1.5)
  {
    return 0.0;
  }
  float d = 100.0;
  vec2 q = vec2(min(p.x, PITCH_L - p.x), abs(p.y - HALF_W));

  d = min(d, segDist(q, vec2(0.0, 0.0), vec2(0.0, HALF_W)));
  d = min(d, segDist(q, vec2(0.0, HALF_W), vec2(HALF_L, HALF_W)));
  d = min(d, segDist(q, vec2(HALF_L, 0.0), vec2(HALF_L, HALF_W)));

  float cDist = length(p - vec2(HALF_L, HALF_W));
  d = min(d, abs(cDist - 9.15));
  float spots = aaLine(cDist, 0.22);

  d = min(d, segDist(q, vec2(0.0, 20.16), vec2(16.5, 20.16)));
  d = min(d, segDist(q, vec2(16.5, 0.0), vec2(16.5, 20.16)));
  d = min(d, segDist(q, vec2(0.0, 9.16), vec2(5.5, 9.16)));
  d = min(d, segDist(q, vec2(5.5, 0.0), vec2(5.5, 9.16)));

  float penDist = length(q - vec2(11.0, 0.0));
  spots = max(spots, aaLine(penDist, 0.22));
  if (q.x >= 16.5 - LINE_HALF)
  {
    d = min(d, abs(penDist - 9.15));
  }
  if (q.x >= 0.0 && q.y <= HALF_W && q.x < 1.3 && q.y > HALF_W - 1.3)
  {
    d = min(d, abs(length(q - vec2(0.0, HALF_W)) - 1.0));
  }
  if (p.y < -0.5 && p.x > 31.5 && p.x < 73.5)
  {
    d = min(d, dashedSeg(p, vec2(32.0, -1.0), vec2(45.0, -1.0), 0.6));
    d = min(d, dashedSeg(p, vec2(32.0, -1.0), vec2(32.0, -3.4), 0.6));
    d = min(d, dashedSeg(p, vec2(45.0, -1.0), vec2(45.0, -3.4), 0.6));
    d = min(d, dashedSeg(p, vec2(60.0, -1.0), vec2(73.0, -1.0), 0.6));
    d = min(d, dashedSeg(p, vec2(60.0, -1.0), vec2(60.0, -3.4), 0.6));
    d = min(d, dashedSeg(p, vec2(73.0, -1.0), vec2(73.0, -3.4), 0.6));
  }
  return max(aaLine(d, LINE_HALF), spots);
}

float wearBlob(vec2 p, vec2 centre, vec2 radii, float wobble)
{
  vec2 d = (p - centre) / radii;
  float r = length(d) + wobble;
  return 1.0 - smoothstep(0.18, 1.05, r);
}

void main()
{
  vec2 p = world.xy;
  vec2 toEyeXY = normalize(frame.eye.xy - p + vec2(1e-5));
  float camDist = length(frame.eye.xyz - world);

  // Three non-harmonic hardware-mipmapped texture taps (fast & zero shimmer).
  vec4 fine = texture(grassDetail, p * 0.88);
  vec4 mid = texture(grassDetail, p * 0.16 + vec2(0.37, 0.61));
  vec4 macro = texture(grassDetail, p * 0.042 + vec2(0.19, 0.73));
  float nearDetail = 1.0 - smoothstep(14.0, 82.0, camDist);

  // Pitch boundary, trimmed turf apron (to boards), and stadium track surround.
  float inPitch = smoothstep(-0.08, 0.08, p.x) * (1.0 - smoothstep(PITCH_L - 0.08, PITCH_L + 0.08, p.x)) *
                  smoothstep(-0.08, 0.08, p.y) * (1.0 - smoothstep(PITCH_W - 0.08, PITCH_W + 0.08, p.y));
  float inApron = smoothstep(-5.0, -4.6, p.x) * (1.0 - smoothstep(PITCH_L + 4.6, PITCH_L + 5.0, p.x)) *
                  smoothstep(-4.8, -4.4, p.y) * (1.0 - smoothstep(PITCH_W + 4.4, PITCH_W + 4.8, p.y));

  // 18 mowed stripes along X + subtle cross-mow stripes along Y.
  float sx = p.x / (PITCH_L / 18.0);
  float fx = max(fwidth(sx), 0.002);
  float sEdgeX = smoothstep(0.0, fx * 1.4, fract(sx)) - smoothstep(1.0 - fx * 1.4, 1.0, fract(sx));
  float dirX = mod(floor(sx), 2.0) * 2.0 - 1.0;
  float bandX = mix(0.5, dirX > 0.0 ? 1.0 : 0.0, sEdgeX);

  float sy = p.y / (PITCH_W / 12.0);
  float fy = max(fwidth(sy), 0.002);
  float sEdgeY = smoothstep(0.0, fy * 1.4, fract(sy)) - smoothstep(1.0 - fy * 1.4, 1.0, fract(sy));
  float dirY = mod(floor(sy), 2.0) * 2.0 - 1.0;
  float bandY = mix(0.5, dirY > 0.0 ? 1.0 : 0.0, sEdgeY);

  float viewShift = clamp(toEyeXY.y * dirX * style.detail.y, -0.24, 0.24);
  float mowMix = clamp(bandX + (bandY - 0.5) * style.detail.x + viewShift, 0.0, 1.0);

  vec3 pitchAlbedo = mix(style.grassDark.rgb, style.grassLight.rgb, mowMix);
  float variation = (macro.a - 0.5) * 0.24 + (mid.a - 0.5) * 0.16 + (fine.b - 0.5) * 0.34 * nearDetail;
  pitchAlbedo *= (1.0 + variation);
  // Subtle sunlit warm chlorophyll tips on plush blades up close.
  pitchAlbedo += vec3(0.009, 0.007, -0.002) * clamp(fine.b - 0.52, 0.0, 0.48) * nearDetail;

  vec3 apronAlbedo = style.surroundGrass.rgb * (0.94 + (macro.a - 0.5) * 0.18 + (fine.b - 0.5) * 0.22 * nearDetail);

  // Dark stadium synthetic track / concrete surround outside the boards.
  vec2 slab = abs(fract(p * 0.22) - 0.5);
  float seam = 1.0 - smoothstep(0.475, 0.496, max(slab.x, slab.y));
  vec3 trackAlbedo = style.trackColor.rgb * (0.86 + 0.20 * mid.a) * mix(0.86, 1.0, seam);

  vec3 albedo = mix(trackAlbedo, mix(apronAlbedo, pitchAlbedo, inPitch), inApron);

  // Organic patchy match wear (broken up by fine grass tufts so never a smooth oval).
  float wobble = (mid.b - 0.5) * 0.55 + (macro.a - 0.5) * 0.38;
  vec2 q = vec2(min(p.x, PITCH_L - p.x), abs(p.y - HALF_W));
  float wear = 0.0;
  wear = max(wear, wearBlob(q, vec2(1.85, 0.0), vec2(2.4, 3.6), wobble) * 0.90);
  wear = max(wear, wearBlob(q, vec2(5.5, 0.0), vec2(2.2, 4.8), wobble) * 0.32);
  wear = max(wear, wearBlob(q, vec2(11.0, 0.0), vec2(1.35, 1.2), wobble) * 0.68);
  wear = max(wear, wearBlob(p, vec2(HALF_L, HALF_W), vec2(1.7, 1.4), wobble) * 0.46);
  if (p.x > HALF_L && p.x < PITCH_L)
  {
    wear = max(wear, wearBlob(p, vec2(p.x, -0.85), vec2(4.0, 0.6), wobble) * 0.42);
  }
  if (p.x > 0.0 && p.x < HALF_L)
  {
    wear = max(wear, wearBlob(p, vec2(p.x, PITCH_W + 0.85), vec2(4.0, 0.6), wobble) * 0.42);
  }
  // Tuft break-up: isolated clumps of grass survive inside worn soil patches.
  float tuftBreak = smoothstep(0.28, 0.76, fine.b * 0.65 + mid.b * 0.35);
  wear = clamp(wear * (1.15 - 0.52 * tuftBreak) * style.detail.w * inApron, 0.0, 1.0);
  vec3 wearCol = mix(style.wearStraw.rgb, style.wearSoil.rgb, smoothstep(0.25, 0.72, wear));
  albedo = mix(albedo, wearCol, wear * 0.82);

  // Painted chalk markings with subtle grass blade breakthrough up close.
  float lineMask = pitchMarkings(p) * inApron;
  float chalkBreak = mix(1.0, 0.72 + 0.28 * smoothstep(0.22, 0.65, fine.b), nearDetail);
  float chalk = lineMask * chalkBreak;
  albedo = mix(albedo, style.chalkColor.rgb, chalk * 0.93);

  // Subtle ambient occlusion right along the perimeter board line.
  float boardDist = min(min(abs(p.y + 4.5), abs(p.y - (PITCH_W + 4.5))),
                        min(abs(p.x + 5.0), abs(p.x - (PITCH_L + 5.0))));
  albedo *= mix(0.76, 1.0, smoothstep(0.0, 1.1, boardDist));

  // Perturbed blade/tuft normal (fades smoothly with camera distance).
  vec2 nXY = (fine.rg * 2.0 - 1.0) * 0.72 + (mid.rg * 2.0 - 1.0) * 0.28;
  float nScale = style.detail.z * nearDetail * mix(0.35, 1.0, inApron) * (1.0 - chalk * 0.4);
  vec3 normal = normalize(vec3(nXY * nScale, 1.0));

  // Wetness & rain: darker damp turf, sharp micro-glisten and subtle puddles.
  float wetness = clamp(frame.params.y, 0.0, 1.0);
  float rain = clamp(frame.params.w, 0.0, 1.0);
  float puddle = smoothstep(0.50, 0.76, macro.a * 0.65 + mid.a * 0.35) * wetness;
  albedo *= mix(1.0, 0.76, wetness * 0.65 + puddle * 0.35);

  float roughness = mix(style.surface.x, style.surface.y, wetness * 0.62 + puddle * 0.38);
  roughness = mix(roughness, 0.92, clamp(wear * 0.55 * (1.0 - wetness), 0.0, 0.55));
  roughness = mix(roughness, 0.78, chalk * (1.0 - wetness * 0.45));
  roughness = mix(0.72 * (1.0 - wetness * 0.42), roughness, inApron);
  float spec = mix(style.surface.z, style.surface.w, wetness * 0.55 + puddle * 0.45);

  if (rain > 0.02 && nearDetail > 0.05)
  {
    vec2 cell = floor(p * 3.5);
    vec2 local = fract(p * 3.5) - 0.5;
    float phase = fract(frame.eye.w * 2.2 + hash12(cell));
    float r = length(local);
    float ring = sin((r - phase * 0.48) * 38.0) * exp(-r * 6.0) * (1.0 - phase);
    normal = normalize(normal + vec3(normalize(local + vec2(1e-4)) * ring * 0.14 * rain * puddle * nearDetail, 0.0));
  }
  normal = normalize(mix(normal, vec3(0.0, 0.0, 1.0), puddle * 0.55));

  vec3 lit = shade(albedo, normal, world, roughness, spec);

  // Subtle floodlight falloff well outside the playing surface at night.
  if (frame.params.x < 0.5)
  {
    vec2 outside = max(vec2(0.0), abs(p - vec2(HALF_L, HALF_W)) - vec2(HALF_L + 8.0, HALF_W + 8.0));
    float outerFade = exp(-dot(outside, outside) * 0.0009);
    lit *= mix(0.45, 1.0, outerFade);
  }

  color = opaqueOutput(lit, world);
}
