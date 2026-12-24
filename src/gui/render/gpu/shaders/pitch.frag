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

// Continuous metric AA filter width computed from world.xy avoids fwidth(d)
// discontinuities across early-exit bounding-box branches.
float aaLine(float dist, float halfWidth, float pxWidth)
{
  return 1.0 - smoothstep(halfWidth - pxWidth * 0.55, halfWidth + pxWidth * 0.65, dist);
}

// Axis-aligned segment distance helpers (zero divisions or dot products).
float vSegDist(vec2 p, float x, float yMin, float yMax)
{
  float dx = abs(p.x - x);
  float dy = max(0.0, max(yMin - p.y, p.y - yMax));
  return dy <= 0.0 ? dx : length(vec2(dx, dy));
}

float hSegDist(vec2 p, float y, float xMin, float xMax)
{
  float dy = abs(p.y - y);
  float dx = max(0.0, max(xMin - p.x, p.x - xMax));
  return dx <= 0.0 ? dy : length(vec2(dx, dy));
}

float dashedAxisSeg(float perp, float along, float len, float dashLen)
{
  if (along < -0.2 || along > len + 0.2) return 100.0;
  float cycle = mod(max(along, 0.0), dashLen * 2.0);
  float endDist = max(0.0, max(-along, along - len));
  float dashDist = max(0.0, cycle - dashLen);
  return length(vec2(perp, max(endDist, dashDist)));
}

float pitchMarkings(vec2 p, float pxWidth)
{
  // Fast reject far outside the playing area & technical zones.
  if (p.x < -1.5 || p.x > PITCH_L + 1.5 || p.y < -4.0 || p.y > PITCH_W + 1.5)
  {
    return 0.0;
  }
  vec2 q = vec2(min(p.x, PITCH_L - p.x), abs(p.y - HALF_W));

  // Outer pitch boundary + halfway line (cheap axis-aligned bounds).
  float d = min(vSegDist(q, 0.0, 0.0, HALF_W), hSegDist(q, HALF_W, 0.0, HALF_L));
  d = min(d, vSegDist(q, HALF_L, 0.0, HALF_W));
  float spots = 0.0;

  // Centre circle & spot: only evaluate within bounding box around midfield.
  if (abs(p.x - HALF_L) < 10.2 && q.y < 10.2)
  {
    float cDist = length(p - vec2(HALF_L, HALF_W));
    d = min(d, abs(cDist - 9.15));
    spots = aaLine(cDist, 0.22, pxWidth);
  }

  // Penalty area, goal area, penalty spot & D-arc: only evaluate near ends.
  if (q.x < 21.0 && q.y < 21.2)
  {
    d = min(d, hSegDist(q, 20.16, 0.0, 16.5));
    d = min(d, vSegDist(q, 16.5, 0.0, 20.16));
    if (q.x < 6.5 && q.y < 10.2)
    {
      d = min(d, hSegDist(q, 9.16, 0.0, 5.5));
      d = min(d, vSegDist(q, 5.5, 0.0, 9.16));
    }
    if (q.x > 9.5 && q.y < 10.2)
    {
      float penDist = length(q - vec2(11.0, 0.0));
      spots = max(spots, aaLine(penDist, 0.22, pxWidth));
      if (q.x >= 16.5 - LINE_HALF)
      {
        d = min(d, abs(penDist - 9.15));
      }
    }
  }
  if (q.x >= 0.0 && q.y <= HALF_W && q.x < 1.3 && q.y > HALF_W - 1.3)
  {
    d = min(d, abs(length(q - vec2(0.0, HALF_W)) - 1.0));
  }
  if (p.y < -0.5 && p.x > 31.5 && p.x < 73.5)
  {
    d = min(d, dashedAxisSeg(abs(p.y + 1.0), p.x - 32.0, 13.0, 0.6));
    d = min(d, dashedAxisSeg(abs(p.x - 32.0), -1.0 - p.y, 2.4, 0.6));
    d = min(d, dashedAxisSeg(abs(p.x - 45.0), -1.0 - p.y, 2.4, 0.6));
    d = min(d, dashedAxisSeg(abs(p.y + 1.0), p.x - 60.0, 13.0, 0.6));
    d = min(d, dashedAxisSeg(abs(p.x - 60.0), -1.0 - p.y, 2.4, 0.6));
    d = min(d, dashedAxisSeg(abs(p.x - 73.0), -1.0 - p.y, 2.4, 0.6));
  }
  return max(aaLine(d, LINE_HALF, pxWidth), spots);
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
  // Continuous pixel footprint in metres (computed before any branches).
  float pxWidth = max(max(fwidth(p.x), fwidth(p.y)), 0.0015);
  vec3 toEye = normalize(frame.eye.xyz - world);
  vec2 toEyeXY = normalize(frame.eye.xy - p + vec2(1e-5));
  float camDist = length(frame.eye.xyz - world);

  // Anisotropic sampling only on fine/mid blade detail; low-frequency mottling
  // (broad/macro) uses explicit textureLod to bypass expensive anisotropic taps.
  vec4 fine = texture(grassDetail, p * 1.15);
  vec4 mid = texture(grassDetail, p * 0.24 + vec2(0.37, 0.61));
  vec4 broad = textureLod(grassDetail, p * 0.085 + vec2(0.67, 0.29), 2.0);
  vec4 macro = textureLod(grassDetail, p * 0.032 + vec2(0.19, 0.73), 3.0);
  float nearDetail = 1.0 - smoothstep(14.0, 92.0, camDist);
  float midDetail = 1.0 - smoothstep(38.0, 145.0, camDist);

  // Pitch boundary, trimmed turf apron (to boards), and stadium track surround.
  float inPitch = smoothstep(-0.08, 0.08, p.x) * (1.0 - smoothstep(PITCH_L - 0.08, PITCH_L + 0.08, p.x)) *
                  smoothstep(-0.08, 0.08, p.y) * (1.0 - smoothstep(PITCH_W - 0.08, PITCH_W + 0.08, p.y));
  float inApron = smoothstep(-5.0, -4.6, p.x) * (1.0 - smoothstep(PITCH_L + 4.6, PITCH_L + 5.0, p.x)) *
                  smoothstep(-4.8, -4.4, p.y) * (1.0 - smoothstep(PITCH_W + 4.4, PITCH_W + 4.8, p.y));

  // Dark stadium synthetic track / concrete surround outside the boards.
  vec2 slab = abs(fract(p * 0.22) - 0.5);
  float seam = 1.0 - smoothstep(0.475, 0.496, max(slab.x, slab.y));
  vec3 trackAlbedo = style.trackColor.rgb * (0.86 + 0.20 * mid.a) * mix(0.86, 1.0, seam);

  vec3 albedo = trackAlbedo;
  float wear = 0.0;
  float chalk = 0.0;
  float mowMix = 0.5;
  float dirX = 1.0;
  float playCorridor = 0.0;
  float boardDist = min(min(abs(p.y + 4.5), abs(p.y - (PITCH_W + 4.5))),
                        min(abs(p.x + 5.0), abs(p.x - (PITCH_L + 5.0))));

  // Skip mowing stripes, wear blobs and chalk markings outside the turf apron.
  if (inApron > 0.001)
  {
    // 18 mowed stripes along X + subtle cross-mow along Y with organic feathering
    // and faint mower-roller wheel seams along each band edge.
    float edgeJitter = (mid.b - 0.5) * 0.018;
    float sx = p.x / (PITCH_L / 18.0) + edgeJitter;
    float fx = max(fwidth(sx), 0.012);
    float fracX = fract(sx);
    float sEdgeX = smoothstep(0.0, fx * 2.1, fracX) - smoothstep(1.0 - fx * 2.1, 1.0, fracX);
    dirX = mod(floor(sx), 2.0) * 2.0 - 1.0;
    float bandX = mix(0.5, dirX > 0.0 ? 1.0 : 0.0, sEdgeX);
    float mowerTrack = 1.0 - smoothstep(0.0, 0.035, min(fracX, 1.0 - fracX));

    float sy = p.y / (PITCH_W / 12.0) + (broad.b - 0.5) * 0.015;
    float fy = max(fwidth(sy), 0.012);
    float fracY = fract(sy);
    float sEdgeY = smoothstep(0.0, fy * 2.1, fracY) - smoothstep(1.0 - fy * 2.1, 1.0, fracY);
    float dirY = mod(floor(sy), 2.0) * 2.0 - 1.0;
    float bandY = mix(0.5, dirY > 0.0 ? 1.0 : 0.0, sEdgeY);

    float viewShift = clamp(toEyeXY.y * dirX * style.detail.y, -0.24, 0.24);
    mowMix = clamp(bandX + (bandY - 0.5) * style.detail.x + viewShift, 0.0, 1.0);

    vec3 pitchAlbedo = mix(style.grassDark.rgb, style.grassLight.rgb, mowMix);

    // Subtle colour hue shift across the lawn (richer deep emerald vs sun-warmed olive patches).
    vec3 lushShift = vec3(-0.004, 0.007, -0.001) * (macro.a - 0.5) * 1.4;
    vec3 warmShift = vec3(0.008, 0.004, -0.003) * (broad.a - 0.5) * 1.2;
    pitchAlbedo += lushShift + warmShift;

    // Multi-scale organic turf grain that stays tangible even on wide TV cameras.
    float variation = (macro.a - 0.5) * 0.24 +
                      (broad.a - 0.5) * 0.18 +
                      (mid.a - 0.5) * 0.24 * midDetail +
                      (fine.b - 0.5) * 0.46 * nearDetail;
    pitchAlbedo *= (1.0 + variation);
    pitchAlbedo *= (1.0 - mowerTrack * 0.018 * midDetail);

    // Subtle sunlit warm chlorophyll tips on plush grass blades + faint match-play
    // corridor darkening through central midfield and wings.
    pitchAlbedo += vec3(0.010, 0.008, -0.002) * clamp(fine.b - 0.50, 0.0, 0.50) * nearDetail;
    playCorridor = exp(-pow((p.y - HALF_W) / 14.0, 2.0)) *
                   smoothstep(10.0, 28.0, p.x) * (1.0 - smoothstep(77.0, 95.0, p.x));
    float turfScuff = playCorridor * smoothstep(0.45, 0.78, broad.b * 0.6 + mid.b * 0.4);
    pitchAlbedo = mix(pitchAlbedo, pitchAlbedo * vec3(0.95, 0.90, 0.80), turfScuff * 0.28);

    vec3 apronAlbedo = style.surroundGrass.rgb *
                       (0.92 + (macro.a - 0.5) * 0.20 + (broad.a - 0.5) * 0.14 +
                        (fine.b - 0.5) * 0.26 * nearDetail);

    albedo = mix(trackAlbedo, mix(apronAlbedo, pitchAlbedo, inPitch), inApron);

    // Organic patchy match wear: bounded early-reject skips 85% of the field.
    vec2 q = vec2(min(p.x, PITCH_L - p.x), abs(p.y - HALF_W));
    bool nearWear = (q.x < 13.5 && q.y < 8.5) ||
                    (abs(p.x - HALF_L) < 3.6 && q.y < 3.2) ||
                    (p.y < 1.2 || p.y > PITCH_W - 1.2);
    if (nearWear)
    {
      float wobble = (mid.b - 0.5) * 0.55 + (macro.a - 0.5) * 0.38;
      if (q.x < 13.5 && q.y < 8.5)
      {
        wear = max(wear, wearBlob(q, vec2(1.85, 0.0), vec2(2.4, 3.6), wobble) * 0.90);
        wear = max(wear, wearBlob(q, vec2(5.5, 0.0), vec2(2.2, 4.8), wobble) * 0.34);
        wear = max(wear, wearBlob(q, vec2(11.0, 0.0), vec2(1.35, 1.2), wobble) * 0.70);
      }
      if (abs(p.x - HALF_L) < 3.6 && q.y < 3.2)
      {
        wear = max(wear, wearBlob(p, vec2(HALF_L, HALF_W), vec2(1.7, 1.4), wobble) * 0.48);
      }
      if (p.y < 1.2 && p.x > HALF_L && p.x < PITCH_L)
      {
        wear = max(wear, wearBlob(p, vec2(p.x, -0.85), vec2(4.0, 0.6), wobble) * 0.44);
      }
      if (p.y > PITCH_W - 1.2 && p.x > 0.0 && p.x < HALF_L)
      {
        wear = max(wear, wearBlob(p, vec2(p.x, PITCH_W + 0.85), vec2(4.0, 0.6), wobble) * 0.44);
      }
      // Tuft break-up: isolated clumps of grass survive inside worn soil patches.
      float tuftBreak = smoothstep(0.26, 0.76, fine.b * 0.65 + mid.b * 0.35);
      wear = clamp(wear * (1.15 - 0.52 * tuftBreak) * style.detail.w * inApron, 0.0, 1.0);
      vec3 wearCol = mix(style.wearStraw.rgb, style.wearSoil.rgb, smoothstep(0.24, 0.72, wear));
      albedo = mix(albedo, wearCol, wear * 0.84);
    }

    // Painted chalk markings with realistic grass blade breakthrough & subtle scuff wear.
    float lineMask = pitchMarkings(p, pxWidth) * inApron;
    float chalkBreak = mix(0.92, 0.68 + 0.32 * smoothstep(0.22, 0.65, fine.b), nearDetail);
    chalkBreak *= (1.0 - wear * 0.32);
    chalk = lineMask * chalkBreak;
    albedo = mix(albedo, style.chalkColor.rgb, chalk * 0.92);
  }

  // Ambient occlusion right along the perimeter board line.
  albedo *= mix(0.74, 1.0, smoothstep(0.0, 1.15, boardDist));

  // Winter snow accumulation: crisp heavy drifts along outer track & touchlines,
  // wind-swept patchy frost across the pitch so rich emerald mowed turf & lines shine through.
  float snow = clamp(frame.weather.y, 0.0, 1.0);
  float snowMask = 0.0;
  if (snow > 0.01)
  {
    float driftNoise = macro.a * 0.42 + broad.a * 0.34 + mid.b * 0.24;
    float edgeDrift = 1.0 - smoothstep(0.0, 5.5, boardDist);
    float pitchDust = smoothstep(0.56 - snow * 0.16, 0.86 - snow * 0.08, driftNoise);
    // Keep heavily trodden central corridor & goalmouth mostly cleared of thick snow.
    pitchDust *= (1.0 - playCorridor * 0.42 - wear * 0.42);
    // Fine grass blades poke through thin pitch frost so it reads as real snowy turf.
    float bladePoke = mix(0.88, 0.65 + 0.35 * fine.b, nearDetail);
    float apronCover = smoothstep(0.32 - snow * 0.15, 0.72 - snow * 0.10, driftNoise + edgeDrift * 0.25);
    float trackCover = smoothstep(0.20 - snow * 0.12, 0.58 - snow * 0.10, driftNoise + 0.16);
    snowMask = mix(trackCover, mix(apronCover, pitchDust * 0.64 * bladePoke + edgeDrift * 0.24, inPitch), inApron);
    // Keep touchlines & penalty lines swept clean for match readability.
    snowMask *= (1.0 - chalk * 0.70);
    snowMask = clamp(snowMask * snow, 0.0, 0.88);
    vec3 snowCol = vec3(0.68, 0.74, 0.82) * (0.94 + 0.10 * fine.b);
    albedo = mix(albedo, snowCol, snowMask);
  }

  // Perturbed blade/tuft normal (maintains directional mowing lean + micro-blade relief).
  vec2 nXY = (fine.rg * 2.0 - 1.0) * 0.70 + (mid.rg * 2.0 - 1.0) * 0.30;
  float nScale = style.detail.z * mix(0.22, 1.0, nearDetail) * mix(0.32, 1.0, inApron) *
                 (1.0 - chalk * 0.40) * (1.0 - snowMask * 0.55);
  // Subtle directional blade tilt from mowing stripes so grazing light catches bands naturally.
  vec2 mowTilt = vec2(0.0, dirX * 0.075 * inPitch * (1.0 - snowMask));
  vec3 normal = normalize(vec3(nXY * nScale + mowTilt, 1.0));

  // Wetness & rain: darker damp turf, broken micro-glisten and scattered puddles.
  float wetness = clamp(frame.params.y, 0.0, 1.0) * (1.0 - snowMask * 0.75);
  float rain = clamp(frame.params.w, 0.0, 1.0);
  float puddle = smoothstep(0.56, 0.82, broad.a * 0.50 + mid.a * 0.35 + macro.a * 0.15) * wetness * 0.78;
  albedo *= mix(1.0, 0.74, wetness * 0.62 + puddle * 0.38);

  float roughness = mix(style.surface.x, mix(0.32, style.surface.y, puddle), wetness * 0.72 + puddle * 0.28);
  roughness = mix(roughness, 0.92, clamp(wear * 0.55 * (1.0 - wetness), 0.0, 0.55));
  roughness = mix(roughness, 0.78, chalk * (1.0 - wetness * 0.45));
  roughness = mix(roughness, 0.88, snowMask);
  roughness = mix(0.72 * (1.0 - wetness * 0.42), roughness, inApron);
  float spec = mix(style.surface.z, style.surface.w, wetness * 0.55 + puddle * 0.45);
  spec = mix(spec, 0.032, snowMask);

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

  float primaryVis = 1.0;
  vec3 lit = shadeEx(albedo, normal, world, roughness, spec, true, primaryVis);

  // Physical grass blade grazing velvet sheen (subsurface chlorophyll scatter
  // at low view angles so the turf feels alive and fibrous instead of painted).
  float grassMask = inApron * (1.0 - chalk * 0.85) * (1.0 - wear * 0.75) * (1.0 - snowMask * 0.85);
  if (grassMask > 0.01)
  {
    float nv = clamp(dot(normal, toEye), 0.0, 1.0);
    float grazing = pow(1.0 - nv, 2.75);
    vec3 sheenLight = frame.skyAmbient.rgb * 0.55;
    if (frame.lightPosition[0].w < 0.5)
    {
      // Reuse primaryVis computed in shadeEx (avoids duplicate shadow map taps).
      vec3 sunDir = frame.lightPosition[0].xyz;
      float backScatter = pow(clamp(dot(-toEye, sunDir) * 0.5 + 0.5, 0.0, 1.0), 2.5);
      sheenLight += frame.lightColor[0].rgb * (0.14 + 0.34 * backScatter) * primaryVis;
    }
    else
    {
      sheenLight += frame.lightColor[0].rgb * 0.24;
    }
    vec3 bladeSheenCol = vec3(0.095, 0.145, 0.028) * (0.82 + 0.36 * mowMix);
    lit += bladeSheenCol * sheenLight * grazing * grassMask * (0.48 + 0.35 * fine.b);
  }

  // Subtle ice-crystal sparkle on snow-covered patches up close.
  if (snowMask > 0.15 && nearDetail > 0.1)
  {
    float sparkle = pow(clamp(fine.b, 0.0, 1.0), 14.0) * snowMask * nearDetail;
    lit += (frame.skyAmbient.rgb + frame.lightColor[0].rgb * 0.25) * sparkle * 0.45;
  }

  // Smooth floodlight falloff well outside the playing surface when darker.
  float nightAmt = clamp(1.0 - frame.params.x, 0.0, 1.0);
  if (nightAmt > 0.05)
  {
    vec2 outside = max(vec2(0.0), abs(p - vec2(HALF_L, HALF_W)) - vec2(HALF_L + 8.0, HALF_W + 8.0));
    float outerFade = exp(-dot(outside, outside) * 0.0009);
    lit *= mix(1.0, mix(0.42, 1.0, outerFade), nightAmt);
  }

  color = opaqueOutput(lit, world);
}
