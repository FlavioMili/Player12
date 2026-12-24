#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(location = 0) in vec2 uv;
layout(location = 1) in float intensity;

layout(location = 0) out vec4 outColor;

void main()
{
  float r2 = dot(uv, uv);
  if (r2 > 1.0) discard;
  float softDisc = pow(1.0 - r2, 1.4);
  float alpha = softDisc * intensity * mix(0.62, 0.46, frame.params.x);
  if (alpha < 0.01) discard;
  // Bright snowflakes catch stadium floodlights at night or sunset gold at dusk.
  vec3 col = mix(vec3(0.92, 0.96, 1.05), vec3(0.95, 0.97, 1.0), frame.params.x);
  col = mix(col, vec3(1.05, 0.88, 0.72), frame.weather.x * 0.55);
  col += vec3(0.50, 0.62, 0.90) * frame.weather.z;
  outColor = vec4(packLight(col), clamp(alpha, 0.0, 0.72));
}
