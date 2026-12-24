#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(set = 3, binding = 1, std140) uniform SkyStyle
{
  vec4 dayZenith;
  vec4 dayHorizon;
  vec4 nightZenith;
  vec4 nightHorizon;
  vec4 air;
} style;

layout(location = 0) in vec2 uv;
layout(location = 1) in float kind;

layout(location = 0) out vec4 outColor;

void main()
{
  float rain = clamp(frame.params.w, 0.0, 1.0);
  float sunset = clamp(frame.weather.x, 0.0, 1.0);
  float snow = clamp(frame.weather.y, 0.0, 1.0);
  float overcast = clamp(frame.weather.w, 0.0, 1.0);
  float lampsOn = clamp(max(1.0 - frame.params.x, max(sunset * 0.58, overcast * 0.62)), 0.0, 1.0);
  float precipHaze = clamp(rain * 0.90 + snow * 0.85, 0.0, 1.25);

  vec3 beamCol = mix(vec3(0.74, 0.84, 1.0), vec3(1.0, 0.88, 0.72), sunset * 0.45);
  if (kind < 0.5)
  {
    // Ultra-soft volumetric stadium haze fan (never a hard cartoon flashlight cone!).
    float ux = clamp(abs(uv.x), 0.0, 1.0);
    float uy = clamp(uv.y, 0.0, 1.0);
    float radial = exp(-ux * ux * 6.5) * (1.0 - smoothstep(0.65, 1.0, ux));
    // Soft subtle multi-ray floodlight shaft variation inside the mist.
    float shafts = 0.80 + 0.20 * cos(uv.x * 18.0);
    float lengthFade = smoothstep(0.0, 0.14, uy) * pow(max(1.0 - uy, 0.0), 2.4);
    float mist = style.air.y * (0.24 + precipHaze * 0.72) * lampsOn;
    float alpha = clamp(radial * shafts * lengthFade * mist, 0.0, 0.22);
    if (alpha < 0.001) discard;
    outColor = vec4(packLight(beamCol), alpha);
    return;
  }

  float r = clamp(length(uv), 0.0, 1.5);
  // Natural optical floodlight glow + delicate subtle broadcast lens cross-glare.
  float core = exp(-r * r * 12.0) * 0.58 + exp(-r * 3.8) * 0.22;
  float crossRay = (exp(-abs(uv.y) * 28.0 - abs(uv.x) * 3.6) * 0.16 +
                    exp(-abs(uv.x) * 32.0 - abs(uv.y) * 4.5) * 0.08);
  float edge = 1.0 - smoothstep(0.78, 1.0, r);
  float alpha = clamp((core + crossRay) * style.air.z * lampsOn * (1.0 + precipHaze * 0.45) * edge,
                      0.0, 0.85);
  if (alpha < 0.001) discard;
  vec3 haloCol = mix(vec3(0.98, 0.97, 0.92), vec3(1.0, 0.92, 0.78), sunset * 0.45);
  outColor = vec4(packLight(haloCol), alpha);
}
