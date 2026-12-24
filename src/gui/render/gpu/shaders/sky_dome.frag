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

void main()
{
  // Reconstruct world ray through inverse view-projection.
  vec4 farW = frame.inverseViewProjection * vec4(ndc, 1.0, 1.0);
  vec3 dir = normalize(farW.xyz / farW.w - frame.eye.xyz);
  float elev = clamp(dir.z, 0.0, 1.0);
  float rain = clamp(frame.params.w, 0.0, 1.0);
  float t = style.air.w > 0.5 ? 0.0 : frame.eye.w;

  // Projected cloud dome coordinates (smoothly fading near horizon).
  vec2 cloudUv = dir.xy / (elev + 0.22) * 0.48 + vec2(t * 0.004, t * 0.0015);
  float c1 = fbm(cloudUv * 2.1);
  float c2 = valueNoise(cloudUv * 5.4 + vec2(3.1, 1.7));
  float cloudMask = smoothstep(0.46 - rain * 0.16, 0.78 - rain * 0.12, c1 * 0.75 + c2 * 0.25);
  cloudMask *= smoothstep(0.02, 0.22, elev);

  vec3 sky;
  if (frame.params.x > 0.5)
  {
    vec3 zen = mix(style.dayZenith.rgb, vec3(0.16, 0.20, 0.25), rain * 0.75);
    vec3 hor = mix(style.dayHorizon.rgb, vec3(0.28, 0.32, 0.36), rain * 0.75);
    sky = mix(hor, zen, pow(elev, 0.55));

    // Warm sunlit Mie halo & subtle solar disc.
    vec3 sunDir = normalize(frame.lightPosition[0].xyz);
    float mu = max(dot(dir, sunDir), 0.0);
    vec3 sunGlow = vec3(1.0, 0.82, 0.56) * (pow(mu, 10.0) * 0.28 + pow(mu, 140.0) * 1.4) * (1.0 - rain * 0.8);
    sky += sunGlow;

    // Soft autumn clouds lit warmly on the sunward side.
    vec3 cloudLit = mix(vec3(0.56, 0.62, 0.70), vec3(1.15, 1.06, 0.94), 0.45 + 0.55 * pow(mu, 2.0));
    cloudLit = mix(cloudLit, vec3(0.24, 0.27, 0.31), rain * 0.75);
    sky = mix(sky, cloudLit, cloudMask * style.air.x);
  }
  else
  {
    sky = mix(style.nightHorizon.rgb, style.nightZenith.rgb, pow(elev, 0.48));
    // Warm stadium/city upward glow near the low horizon.
    float glowBand = exp(-elev * 7.5);
    sky += vec3(0.032, 0.036, 0.052) * glowBand;
    // Subtle floodlit under-lit night clouds.
    vec3 nightCloud = mix(vec3(0.025, 0.035, 0.062), vec3(0.065, 0.072, 0.095), glowBand + rain * 0.4);
    sky = mix(sky, nightCloud, cloudMask * (0.45 + rain * 0.35));
  }

  // Write large depth in alpha so post-process knows this pixel is sky.
  outColor = vec4(sky, 900.0);
}
