#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 2, binding = 1) uniform sampler2D grassDetail;
layout(set = 2, binding = 2) uniform sampler2D turfRelief;
// The whole ground, made once in pitch_pass.cpp: r tone, g mown stripes,
// b wear, a damp and hue.
layout(set = 2, binding = 3) uniform sampler2D groundMap;

layout(set = 3, binding = 1, std140) uniform PitchStyle
{
  vec4 grassDark;
  vec4 grassLight;
  vec4 surroundGrass;
  vec4 trackColor;
  vec4 wearSoil;
  vec4 wearStraw;
  vec4 chalkColor;
  vec4 detail;   // x tone, y view anisotropy, z normal strength, w wear
  vec4 surface;  // x dry rough, y wet rough, z dry spec, w wet spec
  vec4 relief;   // x tuft slope, y tuft shade, z mown lean, w light through blades
} style;

layout(location = 0) in vec3 world;
layout(location = 0) out vec4 color;

const float PITCH_L = 105.0;
const float PITCH_W = 68.0;
const float HALF_L = 52.5;
const float HALF_W = 34.0;
const float LINE_HALF = 0.06;
const vec2 MAP_FROM = vec2(-6.0);  // metres; see pitch_pass.cpp
const vec2 MAP_SIZE = vec2(117.0, 80.0);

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
  if (p.x < -1.5 || p.x > PITCH_L + 1.5 || p.y < -4.0 || p.y > PITCH_W + 1.5)
  {
    return 0.0;
  }
  vec2 q = vec2(min(p.x, PITCH_L - p.x), abs(p.y - HALF_W));

  float d = min(vSegDist(q, 0.0, 0.0, HALF_W), hSegDist(q, HALF_W, 0.0, HALF_L));
  d = min(d, vSegDist(q, HALF_L, 0.0, HALF_W));
  float spots = 0.0;

  if (abs(p.x - HALF_L) < 10.2 && q.y < 10.2)
  {
    float cDist = length(p - vec2(HALF_L, HALF_W));
    d = min(d, abs(cDist - 9.15));
    spots = aaLine(cDist, 0.22, pxWidth);
  }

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

void main()
{
  vec2 p = world.xy;
  float pxWidth = max(max(fwidth(p.x), fwidth(p.y)) * frame.quality.z, 0.0015);
  vec3 toEye = frame.eye.xyz - world;
  float camDist = length(toEye);
  toEye /= camDist;
  vec2 toEyeXY = normalize(toEye.xy + vec2(1e-5));
  float nearDetail = 1.0 - smoothstep(18.0, 80.0, camDist);
  float closeBlade = 1.0 - smoothstep(4.0, 28.0, camDist);

  vec4 ground = texture(groundMap, (p - MAP_FROM) / MAP_SIZE);
  vec4 blade = texture(grassDetail, p * 0.56);
  vec4 tuft = vec4(0.5);
  if (frame.quality.x > 0.5) tuft = texture(turfRelief, p * (1.0 / 7.3));
  vec2 slope = tuft.rg * 2.0 - 1.0;

  float inPitch = step(0.0, p.x) * step(p.x, PITCH_L) * step(0.0, p.y) * step(p.y, PITCH_W);
  float inApron = smoothstep(-5.0, -4.6, p.x) * (1.0 - smoothstep(PITCH_L + 4.6, PITCH_L + 5.0, p.x)) *
                  smoothstep(-4.8, -4.4, p.y) * (1.0 - smoothstep(PITCH_W + 4.4, PITCH_W + 4.8, p.y));
  float boardDist = min(min(abs(p.y + 4.5), abs(p.y - (PITCH_W + 4.5))),
                        min(abs(p.x + 5.0), abs(p.x - (PITCH_L + 5.0))));

  vec2 slab = abs(fract(p * 0.22) - 0.5);
  float seam = 1.0 - smoothstep(0.475, 0.496, max(slab.x, slab.y));
  vec3 albedo = style.trackColor.rgb * (0.86 + 0.20 * blade.a) * mix(0.86, 1.0, seam);

  float wear = 0.0;
  float chalk = 0.0;
  float mown = (ground.g * 2.0 - 1.0) * inPitch;
  if (inApron > 0.001)
  {
    // Mown away from the eye a stripe looks light, towards it dark.
    float light = clamp(ground.g + toEyeXY.y * mown * style.detail.y, 0.0, 1.0);
    vec3 turf = mix(style.surroundGrass.rgb, mix(style.grassDark.rgb, style.grassLight.rgb, light), inPitch);
    turf *= 1.0 + style.detail.x * (ground.r * 2.0 - 1.0);
    turf *= 1.0 + vec3(0.10, 0.02, -0.04) * (ground.a + tuft.a - 1.0);
    // Dark between the blades up close, a fine grain from the stands.
    turf *= mix(1.0, mix(0.50, 1.32, smoothstep(0.12, 0.86, blade.b)), nearDetail * 0.85);

    wear = ground.b * (1.16 - 0.54 * smoothstep(0.24, 0.78, blade.b)) * style.detail.w;
    turf = mix(turf, mix(style.wearStraw.rgb, style.wearSoil.rgb, smoothstep(0.24, 0.72, wear)), wear * 0.85);

    // Chalk sits on the blades: ragged edges and green showing through.
    float mask = pitchMarkings(p + (blade.rg - 0.5) * (0.05 * closeBlade), pxWidth);
    chalk = mask * mix(0.94, 0.45 + 0.55 * smoothstep(0.20, 0.78, blade.b), nearDetail) * (1.0 - wear * 0.42);
    turf = mix(turf, style.chalkColor.rgb * mix(1.0, 0.76 + 0.28 * blade.b, closeBlade), chalk * 0.92);
    albedo = mix(albedo, turf, inApron);
  }

  // Standing blades (close cameras): dark at the root, sunlit at the tip.
  if (world.z > 0.0002) albedo *= mix(0.93, 1.32, smoothstep(0.0, 0.026, world.z));

  // The dark between tufts gives the turf body.
  float turfBody = inApron * (1.0 - chalk * 0.75) * (1.0 - wear * 0.55);
  albedo *= 1.0 - style.relief.y * (1.0 - smoothstep(0.05, 0.62, tuft.b)) * turfBody;
  albedo *= mix(0.72, 1.0, smoothstep(0.0, 1.20, boardDist));

  // Snow drifts along the boards and lies thinly on the pitch.
  float snow = clamp(frame.weather.y, 0.0, 1.0);
  float snowMask = 0.0;
  if (snow > 0.01)
  {
    float drift = ground.a * 0.7 + blade.a * 0.3;
    float edge = 1.0 - smoothstep(0.0, 5.5, boardDist);
    float dust = smoothstep(0.56 - snow * 0.16, 0.86 - snow * 0.08, drift) * 0.55 * (0.62 + 0.38 * blade.b);
    float apron = smoothstep(0.32 - snow * 0.15, 0.72 - snow * 0.10, drift + edge * 0.25);
    float track = smoothstep(0.20 - snow * 0.12, 0.58 - snow * 0.10, drift + 0.16);
    snowMask = mix(track, mix(apron, dust + edge * 0.24, inPitch), inApron);
    snowMask = clamp(snowMask * (1.0 - chalk * 0.70) * snow, 0.0, 0.88);
    albedo = mix(albedo, vec3(0.68, 0.74, 0.82) * (0.94 + 0.10 * blade.b), snowMask);
  }

  vec2 tilt = (blade.rg * 2.0 - 1.0) * (style.detail.z * nearDetail * mix(0.32, 1.0, inApron) * (1.0 - chalk * 0.35));
  tilt += vec2(0.0, mown * style.relief.z) + slope * (style.relief.x * turfBody);
  vec3 normal = normalize(vec3(tilt * (1.0 - snowMask * 0.6), 1.0));

  float wetness = clamp(frame.params.y, 0.0, 1.0) * (1.0 - snowMask * 0.75);
  float rain = clamp(frame.params.w, 0.0, 1.0);
  float puddle = smoothstep(0.56, 0.82, ground.a) * wetness * 0.78;
  albedo *= mix(1.0, 0.74, wetness * 0.62 + puddle * 0.38);
  float roughness = mix(style.surface.x, mix(0.32, style.surface.y, puddle), wetness * 0.72 + puddle * 0.28);
  roughness = mix(roughness, 0.88, max(snowMask, chalk * 0.6 * (1.0 - wetness)));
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

  float primaryVis = 1.0;
  vec3 lit = shadeEx(albedo, normal, world, roughness, spec, true, primaryVis);

  float grassMask = inApron * (1.0 - chalk * 0.82) * (1.0 - wear * 0.75) * (1.0 - snowMask * 0.85);
  vec4 sun = frame.lightPosition[0];
  if (sun.w < 0.5)
  {
    // Blades between the eye and the sun glow.
    float against = max(-dot(toEyeXY, normalize(sun.xy + 1e-4)), 0.0) * (0.35 + 0.65 * (1.0 - toEye.z));
    lit += albedo * vec3(1.15, 1.10, 0.35) * frame.lightColor[0].rgb *
           (style.relief.w * against * against * primaryVis * grassMask);
  }

  // The boards light the grass before them once the lamps are on.
  float lampsOn = clamp(max(1.0 - frame.params.x, frame.weather.x * 0.55), 0.0, 1.0);
  lit += vec3(0.032, 0.036, 0.044) * (exp(-boardDist * 1.15) * lampsOn * step(0.15, lampsOn));

  color = opaqueOutput(lit, world);
}
