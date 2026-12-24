#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(location = 0) in vec2 uv;
layout(location = 1) in float intensity;

layout(location = 0) out vec4 outColor;

void main()
{
  float taper = (1.0 - uv.x * uv.x) * (1.0 - uv.y * uv.y);
  float alpha = taper * intensity * (frame.params.x > 0.5 ? 0.11 : 0.15);
  if (alpha < 0.008) discard;
  vec3 dropCol = frame.params.x > 0.5 ? vec3(0.76, 0.82, 0.88) : vec3(0.76, 0.84, 0.96);
  outColor = vec4(dropCol, alpha);
}
