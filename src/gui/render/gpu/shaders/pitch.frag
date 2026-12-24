#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 2, binding = 1) uniform sampler2D grassDetail;
layout(set = 2, binding = 2) uniform sampler2D turfRelief;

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
  vec4 relief;   // x tuft slope, y tuft shade, z mown lean, w light through blades
  vec4 ground;   // x colour patches, y mower passes, z divots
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

float wearBlob(vec2 p, vec2 centre, vec2 radii, float wobble)
{
  vec2 d = (p - centre) / radii;
  float r = length(d) + wobble;
  return 1.0 - smoothstep(0.18, 1.05, r);
}

void main()
{
  vec2 p = world.xy;
  float pxWidth = max(max(fwidth(p.x), fwidth(p.y)) * frame.quality.z, 0.0015);
  vec3 toEye = normalize(frame.eye.xyz - world);
  vec2 toEyeXY = normalize(frame.eye.xy - p + vec2(1e-5));
  float camDist = length(frame.eye.xyz - world);

  // Multi-scale real-blade turf samples (rotated mid layer eliminates tiling!).
  vec4 fine = texture(grassDetail, p * 0.56);
  vec2 rotP = vec2(p.x * 0.80 - p.y * 0.60, p.x * 0.60 + p.y * 0.80);
  vec4 mid = texture(grassDetail, rotP * 0.21 + vec2(0.37, 0.61));
  vec4 broad = textureLod(grassDetail, p * 0.064 + vec2(0.67, 0.29), 2.0);
  vec4 macro = textureLod(grassDetail, p * 0.024 + vec2(0.19, 0.73), 3.0);
  float nearDetail = 1.0 - smoothstep(24.0, 130.0, camDist);
  float closeBlade = 1.0 - smoothstep(4.0, 28.0, camDist);
  float midDetail = 1.0 - smoothstep(60.0, 190.0, camDist);

  // Two-layer parallax grass-blade shell up close creates genuine 3D grass pile
  // depth (sunlit upper blades standing proud above dark inter-blade root beds).
  float bladeH = mix(fine.b, mid.b, 0.28);
  vec2 bladeN = fine.rg * 0.72 + mid.rg * 0.28;
  if (closeBlade > 0.02)
  {
    vec2 viewRay = -toEye.xy / max(toEye.z, 0.28);
    vec4 topBlades = texture(grassDetail, (p + viewRay * 0.032) * 0.68 + vec2(0.29, 0.53));
    float upperMask = smoothstep(0.36, 0.88, topBlades.b);
    bladeH = mix(bladeH, max(bladeH * 0.68, topBlades.b * 1.08), closeBlade * 0.85);
    bladeN = mix(bladeN, topBlades.rg, upperMask * closeBlade * 0.60);
  }

  // Tufts: what gives the turf body from the stands. A second, turned and
  // larger reading breaks the repeat.
  const float TILE = 1.0 / 7.3;
  vec4 tuft = vec4(0.5);
  vec4 clumps = vec4(0.5);
  vec2 slope = vec2(0.0);
  float body = 0.5;
  float tuftShade = 0.30;
  vec4 sun = frame.lightPosition[0];
  vec3 toSun = sun.w > 0.5 ? normalize(sun.xyz - world) : sun.xyz;
  if (frame.quality.x > 0.5)
  {
    tuft = texture(turfRelief, p * TILE);
    float tuftLod = max(log2(pxWidth * TILE * 1024.0), 0.0);
    clumps = textureLod(turfRelief, vec2(p.x * 0.94 + p.y * 0.34, p.y * 0.94 - p.x * 0.34) * (TILE * 0.31),
                             max(tuftLod - 1.7, 0.0));
    slope = (tuft.rg * 2.0 - 1.0) + (clumps.rg * 2.0 - 1.0) * 0.22;
    body = tuft.b * 0.80 + clumps.b * 0.20;
    // Neighbours standing between a tuft and the light put it in the shade.
    float ahead = textureLod(turfRelief, (p + normalize(toSun.xy + 1e-4) * 0.03) * TILE, tuftLod).b;
    tuftShade = clamp((ahead - tuft.b) * 1.5 + 0.10, 0.0, 1.0) * length(toSun.xy) *
                      (sun.w > 0.5 ? 0.55 : 1.0);
    tuftShade = max(tuftShade, (1.0 - smoothstep(0.05, 0.62, tuft.b)) * 0.75);
  }

  float inPitch = smoothstep(-0.08, 0.08, p.x) * (1.0 - smoothstep(PITCH_L - 0.08, PITCH_L + 0.08, p.x)) *
                  smoothstep(-0.08, 0.08, p.y) * (1.0 - smoothstep(PITCH_W - 0.08, PITCH_W + 0.08, p.y));
  float inApron = smoothstep(-5.0, -4.6, p.x) * (1.0 - smoothstep(PITCH_L + 4.6, PITCH_L + 5.0, p.x)) *
                  smoothstep(-4.8, -4.4, p.y) * (1.0 - smoothstep(PITCH_W + 4.4, PITCH_W + 4.8, p.y));

  vec2 slab = abs(fract(p * 0.22) - 0.5);
  float seam = 1.0 - smoothstep(0.475, 0.496, max(slab.x, slab.y));
  vec3 trackAlbedo = style.trackColor.rgb * (0.86 + 0.20 * mid.a) * mix(0.86, 1.0, seam);

  vec3 albedo = trackAlbedo;
  float wear = 0.0;
  float chalk = 0.0;
  float mowMix = 0.5;
  float smoothDirX = 0.0;
  float playCorridor = 0.0;
  float boardDist = min(min(abs(p.y + 4.5), abs(p.y - (PITCH_W + 4.5))),
                        min(abs(p.x + 5.0), abs(p.x - (PITCH_L + 5.0))));

  if (inApron > 0.001)
  {
    // 18 mowed stripes along X + subtle cross-mow along Y with organic feathered
    // boundaries and continuous smoothDirX (ZERO artificial stripe border line!).
    float edgeJitter = (tuft.b - 0.5) * 0.030 + (clumps.b - 0.5) * 0.020;
    float sx = p.x / (PITCH_L / 18.0) + edgeJitter;
    float fx = max(fwidth(p.x) * (18.0 / PITCH_L), 0.004);
    float fracX = fract(sx);
    float sEdgeX = smoothstep(0.0, fx * 3.4, fracX) - smoothstep(1.0 - fx * 3.4, 1.0, fracX);
    float rawDirX = mod(floor(sx), 2.0) * 2.0 - 1.0;
    float bandX = mix(0.5, rawDirX > 0.0 ? 1.0 : 0.0, sEdgeX);
    smoothDirX = bandX * 2.0 - 1.0;

    float sy = p.y / (PITCH_W / 12.0) + (broad.b - 0.5) * 0.026;
    float fy = max(fwidth(p.y) * (12.0 / PITCH_W), 0.007);
    float fracY = fract(sy);
    float sEdgeY = smoothstep(0.0, fy * 3.4, fracY) - smoothstep(1.0 - fy * 3.4, 1.0, fracY);
    float rawDirY = mod(floor(sy), 2.0) * 2.0 - 1.0;
    float bandY = mix(0.5, rawDirY > 0.0 ? 1.0 : 0.0, sEdgeY);

    float viewShift = clamp(toEyeXY.y * smoothDirX * style.detail.y, -0.22, 0.22);
    mowMix = clamp(bandX + (bandY - 0.5) * style.detail.x + viewShift, 0.0, 1.0);

    vec3 pitchAlbedo = mix(style.grassDark.rgb, style.grassLight.rgb, mowMix);

    // Each stripe is three passes of the mower: none cuts quite like the
    // next, and the rollers press a thin line where two meet.
    float passes = sx * 3.0;
    float passTone = hash12(vec2(floor(passes), 7.0)) - 0.5;
    float passEdge = abs(fract(passes) - 0.5) * 2.0;
    float pressed = smoothstep(0.93, 0.985, passEdge) * (1.0 - smoothstep(0.03, 0.09, pxWidth));
    pitchAlbedo *= 1.0 + style.ground.y * (passTone - 0.9 * pressed);

    // Rich botanical hue variety across the pitch (cool lush emerald pockets vs
    // subtle sun-kissed olive ryegrass patches).
    vec3 lushShift = vec3(-0.003, 0.006, 0.002) * (macro.a - 0.5) * 1.6;
    vec3 warmShift = vec3(0.006, 0.004, -0.002) * (broad.a - 0.5) * 1.3;
    pitchAlbedo += lushShift + warmShift;
    // Grass plants differ: blue-green, fresh green and straw side by side.
    float plant = (tuft.a - 0.5) * 0.45 + (clumps.a - 0.5) * 0.16 + (broad.a - 0.5) * 0.9 +
                  (macro.a - 0.5) * 0.8;
    pitchAlbedo *= 1.0 + style.ground.x * plant * vec3(0.62, 0.20, 0.05);

    // Deep inter-blade root cavity AO + crisp individual sunlit grass blade tops.
    float rootAo = mix(1.0, mix(0.44, 1.30, smoothstep(0.12, 0.86, bladeH)), nearDetail * 0.90);
    float broadcastGrain = mix(1.0, 0.80 + 0.40 * mid.b, midDetail * 0.85);
    float variation = (macro.a - 0.5) * 0.24 + (broad.a - 0.5) * 0.18;
    pitchAlbedo *= (1.0 + variation) * rootAo * broadcastGrain;

    // Sunlit ryegrass chlorophyll tips & sparse dry-thatch micro-blades up close.
    float tipGlow = smoothstep(0.60, 0.94, bladeH) * nearDetail;
    pitchAlbedo += vec3(0.008, 0.012, 0.001) * tipGlow;
    float thatch = smoothstep(0.86, 0.98, fine.b * 0.55 + mid.b * 0.45) * closeBlade;
    pitchAlbedo = mix(pitchAlbedo, style.wearStraw.rgb * 0.65, thatch * 0.22);

    // Subtle match-play cleat scuffing through central midfield & wing channels.
    playCorridor = exp(-pow((p.y - HALF_W) / 14.0, 2.0)) *
                   smoothstep(10.0, 28.0, p.x) * (1.0 - smoothstep(77.0, 95.0, p.x));
    float turfScuff = playCorridor * smoothstep(0.44, 0.78, broad.b * 0.55 + mid.b * 0.45);
    pitchAlbedo = mix(pitchAlbedo, pitchAlbedo * vec3(0.95, 0.89, 0.78), turfScuff * 0.30);

    // Divots: studs tear out small strips, mostly where play is thickest.
    vec2 divotCell = floor(p / 1.3);
    vec2 pick = vec2(hash12(divotCell), hash12(divotCell + 31.7));
    if (frame.quality.x > 0.5 && hash12(divotCell + 77.1) < 0.16 + 0.34 * playCorridor)
    {
      vec2 off = p - (divotCell + 0.2 + 0.6 * pick) * 1.3;
      float turn = pick.x * 6.28;
      off = vec2(off.x * cos(turn) + off.y * sin(turn), off.y * cos(turn) - off.x * sin(turn));
      float hole = length(off / vec2(0.11, 0.045) / (0.6 + 0.6 * pick.y)) + (tuft.b - 0.5) * 0.7;
      float torn = (1.0 - smoothstep(0.55, 1.05, hole)) * style.ground.z * (1.0 - smoothstep(0.02, 0.055, pxWidth));
      pitchAlbedo = mix(pitchAlbedo, style.wearSoil.rgb * 0.72, torn);
    }

    vec3 apronAlbedo = style.surroundGrass.rgb *
                       (0.90 + (macro.a - 0.5) * 0.22 + (broad.a - 0.5) * 0.16) *
                       mix(1.0, mix(0.56, 1.22, bladeH), nearDetail * 0.78);

    albedo = mix(trackAlbedo, mix(apronAlbedo, pitchAlbedo, inPitch), inApron);

    // Organic patchy match wear in goalmouths, penalty spots, centre spot & touchlines.
    vec2 q = vec2(min(p.x, PITCH_L - p.x), abs(p.y - HALF_W));
    bool nearWear = (q.x < 13.5 && q.y < 8.5) ||
                    (abs(p.x - HALF_L) < 3.6 && q.y < 3.2) ||
                    (p.y < 1.2 || p.y > PITCH_W - 1.2);
    if (nearWear)
    {
      float wobble = (mid.b - 0.5) * 0.55 + (macro.a - 0.5) * 0.38;
      if (q.x < 13.5 && q.y < 8.5)
      {
        wear = max(wear, wearBlob(q, vec2(1.85, 0.0), vec2(2.4, 3.6), wobble) * 0.92);
        wear = max(wear, wearBlob(q, vec2(5.5, 0.0), vec2(2.2, 4.8), wobble) * 0.36);
        wear = max(wear, wearBlob(q, vec2(11.0, 0.0), vec2(1.35, 1.2), wobble) * 0.72);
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
      float tuftBreak = smoothstep(0.24, 0.78, bladeH * 0.65 + mid.b * 0.35);
      wear = clamp(wear * (1.16 - 0.54 * tuftBreak) * style.detail.w * inApron, 0.0, 1.0);
      vec3 wearCol = mix(style.wearStraw.rgb, style.wearSoil.rgb, smoothstep(0.24, 0.72, wear));
      albedo = mix(albedo, wearCol, wear * 0.85);
    }

    // Organic spray-painted chalk lines: visible fibrous grass-blade jagged
    // edges & green grass tufts poking through paint up close!
    vec2 bladeJitter = (bladeN - 0.5) * (0.055 * closeBlade) + (mid.rg - 0.5) * (0.020 * nearDetail);
    float lineMask = pitchMarkings(p + bladeJitter, pxWidth) * inApron;
    float bladePoke = smoothstep(0.20, 0.78, bladeH);
    float chalkBreak = mix(0.92, 0.40 + 0.60 * bladePoke, nearDetail);
    chalkBreak *= (1.0 - wear * 0.42);
    chalk = lineMask * chalkBreak;
    vec3 paintedChalk = style.chalkColor.rgb * mix(1.0, 0.76 + 0.28 * bladeH, closeBlade);
    albedo = mix(albedo, paintedChalk, chalk * 0.90);
  }

  // Standing blades (close cameras): dark at the root, sunlit at the tip.
  if (world.z > 0.0002)
  {
    albedo *= mix(0.93, 1.32, smoothstep(0.0, 0.026, world.z));
  }

  // Tufts shading one another and the dark between them.
  float turfBody = inApron * (1.0 - chalk * 0.75) * (1.0 - wear * 0.55);
  albedo *= 1.0 - style.relief.y * tuftShade * turfBody;
  albedo *= 1.0 + 0.30 * (body - 0.5) * turfBody;

  // Ground ambient occlusion right along perimeter LED boards.
  albedo *= mix(0.72, 1.0, smoothstep(0.0, 1.20, boardDist));

  // Winter snow accumulation: crisp heavy drifts along outer track & touchlines,
  // wind-swept patchy frost across the pitch so rich emerald turf & lines shine.
  float snow = clamp(frame.weather.y, 0.0, 1.0);
  float snowMask = 0.0;
  if (snow > 0.01)
  {
    float driftNoise = macro.a * 0.42 + broad.a * 0.34 + mid.b * 0.24;
    float edgeDrift = 1.0 - smoothstep(0.0, 5.5, boardDist);
    float pitchDust = smoothstep(0.56 - snow * 0.16, 0.86 - snow * 0.08, driftNoise);
    pitchDust *= (1.0 - playCorridor * 0.42 - wear * 0.42);
    float bladePoke = mix(0.88, 0.62 + 0.38 * bladeH, nearDetail);
    float apronCover = smoothstep(0.32 - snow * 0.15, 0.72 - snow * 0.10, driftNoise + edgeDrift * 0.25);
    float trackCover = smoothstep(0.20 - snow * 0.12, 0.58 - snow * 0.10, driftNoise + 0.16);
    snowMask = mix(trackCover, mix(apronCover, pitchDust * 0.64 * bladePoke + edgeDrift * 0.24, inPitch), inApron);
    snowMask *= (1.0 - chalk * 0.70);
    snowMask = clamp(snowMask * snow, 0.0, 0.88);
    vec3 snowCol = vec3(0.68, 0.74, 0.82) * (0.94 + 0.10 * bladeH);
    albedo = mix(albedo, snowCol, snowMask);
  }

  // Perturbed blade/tuft normal with continuous smoothDirX mowing lean.
  vec2 nXY = (bladeN * 2.0 - 1.0);
  float nScale = style.detail.z * mix(0.24, 1.0, nearDetail) * mix(0.32, 1.0, inApron) *
                 (1.0 - chalk * 0.35) * (1.0 - snowMask * 0.55);
  vec2 mowTilt = vec2(0.0, smoothDirX * style.relief.z * inPitch * (1.0 - snowMask));
  mowTilt += slope * (style.relief.x * turfBody * (1.0 - snowMask * 0.7));
  vec3 normal = normalize(vec3(nXY * nScale + mowTilt, 1.0));

  float wetness = clamp(frame.params.y, 0.0, 1.0) * (1.0 - snowMask * 0.75);
  float rain = clamp(frame.params.w, 0.0, 1.0);
  float puddle = smoothstep(0.56, 0.82, broad.a * 0.50 + mid.a * 0.35 + macro.a * 0.15) * wetness * 0.78;
  albedo *= mix(1.0, 0.74, wetness * 0.62 + puddle * 0.38);

  float roughness = mix(style.surface.x, mix(0.32, style.surface.y, puddle), wetness * 0.72 + puddle * 0.28);
  roughness = mix(roughness, 0.92, clamp(wear * 0.55 * (1.0 - wetness), 0.0, 0.55));
  roughness = mix(roughness, 0.80, chalk * (1.0 - wetness * 0.45));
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

  // Physical grass-blade grazing velvet sheen (cool silvery-emerald blade glint
  // at shallow broadcast view angles).
  float grassMask = inApron * (1.0 - chalk * 0.82) * (1.0 - wear * 0.75) * (1.0 - snowMask * 0.85);
  if (grassMask > 0.01)
  {
    float nv = clamp(dot(normal, toEye), 0.0, 1.0);
    float grazing = pow(1.0 - nv, 2.65);
    vec3 sheenLight = frame.skyAmbient.rgb * 0.52;
    if (frame.lightPosition[0].w < 0.5)
    {
      sheenLight += frame.lightColor[0].rgb * (0.28 * primaryVis);
    }
    else
    {
      sheenLight += vec3(0.28, 0.32, 0.38);
    }
    vec3 bladeTint = mix(vec3(0.036, 0.088, 0.018), vec3(0.054, 0.116, 0.024), mowMix);
    float tipCatch = 0.65 + 0.55 * bladeH;
    if (sun.w < 0.5)
    {
      // Blades between the eye and the sun glow; more so on upright tufts.
      float against = max(-dot(toEyeXY, normalize(toSun.xy + 1e-4)), 0.0) * (0.35 + 0.65 * (1.0 - toEye.z));
      lit += albedo * vec3(1.15, 1.10, 0.35) * frame.lightColor[0].rgb *
             (style.relief.w * against * against * primaryVis * (0.4 + 0.9 * body) * grassMask);
    }
    lit += bladeTint * sheenLight * (grazing * tipCatch * grassMask * (1.0 - wetness * 0.40) * 0.72);
  }

  // Subtle perimeter LED board light bounce onto the adjacent turf apron at night/dusk.
  float lampsOn = clamp(max(1.0 - frame.params.x, frame.weather.x * 0.55), 0.0, 1.0);
  if (lampsOn > 0.15 && boardDist < 3.0)
  {
    float spill = exp(-boardDist * 1.15) * lampsOn;
    lit += vec3(0.032, 0.036, 0.044) * spill;
  }

  color = opaqueOutput(lit, world);
}
