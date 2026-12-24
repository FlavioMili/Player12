#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(location = 0) in vec2 uv;
layout(location = 1) in float intensity;

layout(location = 0) out vec4 outColor;

void main()
{
  float taper = (1.0 - uv.x * uv.x) * (1.0 - uv.y * uv.y);
  float flash = frame.weather.z;
  float alpha = taper * intensity * (mix(0.16, 0.12, frame.params.x) + flash * 0.10);
  if (alpha < 0.008) discard;
  vec3 dropCol = mix(vec3(0.76, 0.84, 0.96), vec3(0.78, 0.83, 0.89), frame.params.x);
  dropCol = mix(dropCol, vec3(1.0, 0.82, 0.65), frame.weather.x * 0.60);
  dropCol += vec3(0.55, 0.68, 0.95) * flash;
  outColor = vec4(packLight(dropCol), clamp(alpha, 0.0, 0.45));
}
