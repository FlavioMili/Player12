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

  vec3 beamCol = mix(vec3(0.76, 0.84, 0.98), vec3(1.0, 0.86, 0.66), sunset * 0.52);
  if (kind < 0.5)
  {
    float ux = clamp(abs(uv.x), 0.0, 1.0);
    float uy = clamp(uv.y, 0.0, 1.0);
    float radial = 1.0 - smoothstep(0.0, 1.0, ux);
    radial = radial * radial * radial;
    float lengthFade = smoothstep(0.0, 0.10, uy) * pow(max(1.0 - uy, 0.0), 2.1);
    float mist = style.air.y * (0.28 + precipHaze * 0.82) * lampsOn;
    float alpha = clamp(radial * lengthFade * mist, 0.0, 0.34);
    if (alpha < 0.001) discard;
    outColor = vec4(beamCol, alpha);
    return;
  }

  float r = clamp(length(uv), 0.0, 1.5);
  float core = exp(-r * r * 11.0) * 0.65 + exp(-r * 4.2) * 0.22;
  float alpha = clamp(core * style.air.z * lampsOn * (1.0 + precipHaze * 0.45) *
                      (1.0 - smoothstep(0.82, 1.0, r)), 0.0, 0.85);
  if (alpha < 0.001) discard;
  vec3 haloCol = mix(vec3(1.0, 0.97, 0.90), vec3(1.0, 0.90, 0.74), sunset * 0.45);
  outColor = vec4(haloCol, alpha);
}
