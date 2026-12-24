#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(set = 3, binding = 1, std140) uniform SkyStyle
{
  vec4 dayZenith;
  vec4 dayHorizon;
  vec4 nightZenith;
  vec4 nightHorizon;
  vec4 air;  // x cloud coverage, y cone strength, z glare, w reducedMotion
} style;

layout(location = 0) in vec2 ndc;
layout(location = 0) out vec4 outColor;

// Stepped jagged lightning bolt in sky azimuth/elevation space.
float lightningBolt(float az, float elev, float seed, float centerAz)
{
  if (elev < 0.03 || elev > 0.44) return 0.0;
  float u = (elev - 0.03) / 0.41;  // 0 horizon .. 1 cloud base
  // Multi-octave angular zig-zag displacement.
  float zig = (valueNoise(vec2(u * 9.0, seed * 13.7)) - 0.5) * 0.14 +
              (valueNoise(vec2(u * 23.0, seed * 29.1)) - 0.5) * 0.055 +
              (valueNoise(vec2(u * 52.0, seed * 53.3)) - 0.5) * 0.018;
  float spine = centerAz + zig * (1.0 - 0.25 * u);
  float dMain = abs(az - spine);
  float core = exp(-dMain * 560.0) * 2.2 + exp(-dMain * 95.0) * 0.36;

  // Two natural branching forks peeling off the main trunk.
  float branch = 0.0;
  if (u < 0.72 && u > 0.16)
  {
    float bt = (0.72 - u) / 0.56;
    float bZig = (valueNoise(vec2(bt * 16.0, seed * 41.3)) - 0.5) * 0.045;
    float b1 = spine + bt * 0.13 + bZig;
    float dB1 = abs(az - b1);
    branch += (exp(-dB1 * 620.0) * 1.15 + exp(-dB1 * 120.0) * 0.18) * (1.0 - bt * 0.65);
  }
  if (u < 0.54 && u > 0.10)
  {
    float bt = (0.54 - u) / 0.44;
    float bZig = (valueNoise(vec2(bt * 14.0, seed * 71.9)) - 0.5) * 0.04;
    float b2 = spine - bt * 0.11 + bZig;
    float dB2 = abs(az - b2);
    branch += (exp(-dB2 * 640.0) * 0.90 + exp(-dB2 * 130.0) * 0.15) * (1.0 - bt * 0.70);
  }

  float env = smoothstep(0.03, 0.09, elev) * (1.0 - smoothstep(0.36, 0.44, elev));
  return (core + branch) * env;
}

void main()
{
  // Reconstruct world ray through inverse view-projection.
  vec4 farW = frame.inverseViewProjection * vec4(ndc, 1.0, 1.0);
  vec3 dir = normalize(farW.xyz / farW.w - frame.eye.xyz);
  float elev = clamp(dir.z, 0.0, 1.0);
  float day = clamp(frame.params.x, 0.0, 1.0);
  float rain = clamp(frame.params.w, 0.0, 1.0);
  float sunset = clamp(frame.weather.x, 0.0, 1.0);
  float snow = clamp(frame.weather.y, 0.0, 1.0);
  float lightning = clamp(frame.weather.z, 0.0, 1.0);
  float overcast = clamp(frame.weather.w, 0.0, 1.0);
  float t = style.air.w > 0.5 ? 0.0 : frame.eye.w;

  // Dual-layer procedural clouds with guarded cirrus & directional lighting so
  // night/heavy-overcast skies skip unused fbm octaves (~55% less ALU).
  vec2 drift = vec2(t * 0.0045, t * 0.0018);
  vec2 cloudUv = dir.xy / (elev + 0.19) * 0.46 + drift;
  float cBase = fbm(cloudUv * 2.0);
  float cFine = valueNoise(cloudUv * 5.6 + vec2(3.1, 1.7));
  float cloudDensity = cBase * 0.72 + cFine * 0.28;

  float coverBias = overcast * 0.20 + rain * 0.12 + snow * 0.14;
  float cloudMask = smoothstep(0.46 - coverBias, 0.78 - coverBias * 0.65, cloudDensity);
  cloudMask *= smoothstep(0.015, 0.18, elev);

  bool hasSunSky = (sunset > 0.25) || (day > 0.25);
  float cirrusMask = 0.0;
  if (hasSunSky && overcast < 0.80 && elev > 0.04)
  {
    float cWisp = fbm(dir.xy / (elev + 0.34) * 0.92 - drift * 0.5 + vec2(7.4, 2.3));
    cirrusMask = smoothstep(0.50, 0.80, cWisp) * smoothstep(0.04, 0.24, elev) * (1.0 - overcast * 0.75);
  }

  vec3 sunDir = frame.lightPosition[0].w < 0.5
                    ? normalize(frame.lightPosition[0].xyz)
                    : normalize(vec3(0.72, 0.64, 0.21));
  float mu = max(dot(dir, sunDir), 0.0);
  float sunAzMatch = max(dot(normalize(dir.xy + vec2(1e-5)), normalize(sunDir.xy + vec2(1e-5))), 0.0);

  // Offset cloud sample toward the sun only on sunlit/sunset skies (3 fast octaves).
  float cloudLitFactor = 0.55;
  if (hasSunSky && elev > 0.015)
  {
    vec2 sp = (cloudUv + sunDir.xy * 0.085) * 2.0;
    float cTowardsSun = 0.5 * valueNoise(sp) +
                        0.25 * valueNoise(sp * 2.03 + 17.1) +
                        0.125 * valueNoise(sp * 4.12 + 51.8);
    cloudLitFactor = clamp(0.55 + (cloudDensity - cTowardsSun * 1.12) * 2.4, 0.0, 1.0);
  }

  vec3 sky;
  if (sunset > 0.25)
  {
    // Photographic golden-hour Rayleigh/Mie sunset dome: deep sapphire twilight
    // zenith -> soft atmospheric slate-lavender mid-sky -> glowing apricot-gold
    // solar horizon (natural broadcast sky, never neon magenta).
    vec3 zen = mix(vec3(0.024, 0.072, 0.225), vec3(0.08, 0.10, 0.16), overcast * 0.7);
    vec3 midSky = mix(vec3(0.24, 0.22, 0.34), vec3(0.18, 0.17, 0.22), overcast * 0.65);
    vec3 antiHor = mix(vec3(0.22, 0.24, 0.38), vec3(0.19, 0.20, 0.25), overcast * 0.6);
    vec3 sunHor = mix(vec3(1.08, 0.48, 0.15), vec3(0.56, 0.32, 0.18), overcast * 0.65);
    vec3 hor = mix(antiHor, sunHor, pow(sunAzMatch, 1.8));

    float lowBand = pow(elev, 0.46);
    sky = mix(hor, midSky, smoothstep(0.0, 0.34, lowBand));
    sky = mix(sky, zen, smoothstep(0.22, 0.86, lowBand));

    // Focused setting sun disc + warm apricot-gold Mie scattering aureole.
    float clearSun = 1.0 - overcast * 0.72;
    vec3 mieGlow = vec3(0.95, 0.44, 0.14) * pow(mu, 7.0) * 0.34 +
                   vec3(1.55, 0.84, 0.32) * pow(mu, 48.0) * 0.68 +
                   vec3(2.80, 2.15, 1.25) * pow(mu, 360.0) * 2.2;
    sky += mieGlow * clearSun;

    // Wispy high cirrus bands catching warm peach-gold sunset light.
    vec3 cirrusCol = mix(vec3(0.46, 0.36, 0.46), vec3(1.22, 0.68, 0.30), pow(sunAzMatch, 1.5));
    sky = mix(sky, cirrusCol, cirrusMask * 0.44);

    // Sculpted evening stratocumulus: cool slate-indigo shadow cores with warm
    // golden-peach sunlit rims.
    float sunsetCloudMask = smoothstep(0.40 - coverBias * 0.7, 0.74 - coverBias * 0.5, cloudDensity) *
                            smoothstep(0.02, 0.18, elev);
    vec3 cloudShadow = mix(vec3(0.085, 0.095, 0.165), vec3(0.10, 0.11, 0.15), overcast);
    vec3 cloudFlame = mix(vec3(0.76, 0.40, 0.24), vec3(1.48, 0.78, 0.30),
                          clamp(pow(mu, 2.2) * 0.70 + cloudLitFactor * 0.55, 0.0, 1.0));
    float rimLit = smoothstep(0.24, 0.82, cloudLitFactor) * (0.20 + 0.80 * pow(sunAzMatch, 1.5));
    vec3 sunsetCloud = mix(cloudShadow, cloudFlame, clamp(rimLit, 0.0, 1.0));
    sky = mix(sky, sunsetCloud, sunsetCloudMask * mix(0.78, 0.92, overcast));
  }
  else if (day > 0.25)
  {
    // Afternoon sun or moody overcast / snowy daylight sky.
    float dull = clamp(overcast * 0.85 + rain * 0.35 + snow * 0.30, 0.0, 1.0);
    vec3 zen = mix(style.dayZenith.rgb,
                   mix(vec3(0.14, 0.18, 0.24), vec3(0.26, 0.32, 0.40), snow), dull);
    vec3 hor = mix(style.dayHorizon.rgb,
                   mix(vec3(0.28, 0.32, 0.38), vec3(0.50, 0.56, 0.64), snow), dull);
    // Darken significantly if a daytime thunderstorm rolls in.
    float stormDark = smoothstep(0.65, 1.0, overcast) * rain;
    zen = mix(zen, vec3(0.055, 0.072, 0.105), stormDark * 0.72);
    hor = mix(hor, vec3(0.14, 0.17, 0.22), stormDark * 0.68);
    sky = mix(hor, zen, pow(elev, 0.52));

    // Warm sunlit Mie halo & crisp solar disc on clear afternoons.
    vec3 sunGlow = vec3(1.05, 0.88, 0.62) *
                   (pow(mu, 9.0) * 0.28 + pow(mu, 140.0) * 1.45) * (1.0 - dull * 0.88);
    sky += sunGlow;

    // Wispy high clouds + volumetric cumulus with sunlit silver-cream edges.
    sky = mix(sky, vec3(0.86, 0.90, 0.95), cirrusMask * 0.25 * (1.0 - dull));
    vec3 cDark = mix(vec3(0.42, 0.49, 0.59), vec3(0.13, 0.16, 0.21), dull);
    cDark = mix(cDark, vec3(0.38, 0.44, 0.52), snow * 0.7);
    vec3 cBright = mix(vec3(1.12, 1.06, 0.96), vec3(0.32, 0.36, 0.42), dull);
    cBright = mix(cBright, vec3(0.60, 0.66, 0.74), snow * 0.65);
    vec3 cloudCol = mix(cDark, cBright, clamp(0.35 + 0.65 * cloudLitFactor * (0.4 + 0.6 * pow(mu, 1.5)), 0.0, 1.0));
    sky = mix(sky, cloudCol, cloudMask * mix(style.air.x, 0.92, dull));
  }
  else
  {
    // Floodlit night sky with urban/stadium horizon spill & layered night clouds.
    vec3 zen = mix(style.nightZenith.rgb, vec3(0.018, 0.026, 0.042), snow * 0.65);
    vec3 hor = mix(style.nightHorizon.rgb, vec3(0.062, 0.078, 0.112), snow * 0.65);
    sky = mix(hor, zen, pow(elev, 0.46));
    float glowBand = exp(-elev * 7.2);
    sky += mix(vec3(0.032, 0.038, 0.056), vec3(0.055, 0.068, 0.095), snow) * glowBand;
    // Delicate pinpoint stars on crisp clear nights.
    if (overcast < 0.25 && rain < 0.05 && snow < 0.05 && elev > 0.14)
    {
      vec2 starP = dir.xy / (elev + 0.18) * 165.0;
      vec2 starCell = floor(starP);
      vec2 starOff = fract(starP) - 0.5;
      float h = hash12(starCell);
      float dotMask = smoothstep(0.24, 0.04, length(starOff));
      float star = step(0.992, h) * dotMask * (0.45 + 0.55 * fract(h * 73.1));
      sky += vec3(0.24, 0.30, 0.44) * star * smoothstep(0.14, 0.42, elev) * (1.0 - cloudMask);
    }
    vec3 nightCloud = mix(vec3(0.022, 0.032, 0.058),
                          mix(vec3(0.068, 0.078, 0.105), vec3(0.11, 0.13, 0.17), snow),
                          glowBand * 0.85 + rain * 0.35 + snow * 0.45);
    sky = mix(sky, nightCloud, cloudMask * (0.50 + rain * 0.35 + snow * 0.35));
  }

  // Thunderstorm localized cloud-sheet flash & razor-sharp forked lightning bolt.
  // Keep outer night sky deep brooding charcoal so the bolt snaps with cinema drama.
  if (lightning > 0.01)
  {
    float az = atan(dir.y, dir.x);
    float cycle = floor((t + 2.1) / 8.5);
    float boltAz = style.air.w > 0.5 || t < 0.001
                       ? 0.88
                       : 0.74 + (hash12(vec2(cycle, 3.7)) - 0.5) * 0.52;
    float dAz = az - boltAz;
    float localizedCell = exp(-(dAz * dAz) * 14.0 - pow(elev - 0.24, 2.0) * 18.0);
    // Backlit cloud breaks glow intense electric violet-blue while thick cloud
    // bellies stay dark ominous silhouettes in front of the flash.
    float cloudBreak = smoothstep(0.72, 0.32, cloudDensity);
    float sheetGlow = (0.04 + 0.96 * localizedCell) * (0.28 + 0.72 * cloudBreak);
    sky += vec3(0.30, 0.42, 0.85) * lightning * sheetGlow * (0.65 + 0.45 * (1.0 - day));
    if (lightning > 0.28)
    {
      float boltStrength = smoothstep(0.28, 0.75, lightning);
      float bolt = lightningBolt(az, elev, cycle + 1.0, boltAz);
      sky += vec3(2.8, 3.8, 6.5) * bolt * boltStrength;
    }
  }

  // Subtle distant treeline / urban skyline silhouette right at the horizon
  // so open stadium corners feel grounded in a real city rather than a void.
  if (elev < 0.045)
  {
    float az = atan(dir.y, dir.x);
    float hLine = 0.009 + 0.012 * valueNoise(vec2(az * 16.0, 2.1)) +
                  0.008 * step(0.68, hash12(vec2(floor(az * 42.0), 5.3)));
    float sil = 1.0 - smoothstep(hLine - 0.004, hLine + 0.004, elev);
    vec3 silCol = mix(frame.fog.rgb * 0.55, vec3(0.012, 0.016, 0.026), 1.0 - day * 0.65);
    // Faint distant warm city lights along the skyline at night / dusk.
    float cityDot = step(0.92, hash12(vec2(floor(az * 110.0), floor(elev * 320.0))));
    silCol += vec3(0.35, 0.24, 0.10) * cityDot * (1.0 - day) * smoothstep(0.0, 0.016, elev);
    sky = mix(sky, silCol, sil * 0.85);
  }

  // Write large depth in alpha so post-process knows this pixel is sky.
  outColor = vec4(packLight(sky), 900.0);
}
