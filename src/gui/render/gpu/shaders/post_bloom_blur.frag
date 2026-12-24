#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(set = 2, binding = 0) uniform sampler2D picture;
layout(set = 3, binding = 1, std140) uniform Blur
{
  vec4 step;  // xy blur offset step
} blur;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;

void main()
{
  vec2 s = blur.step.xy + frame.viewport.zw * 0.0;
  vec3 sum = texture(picture, uv).rgb * 0.227027;
  sum += (texture(picture, uv + s * 1.384615).rgb +
          texture(picture, uv - s * 1.384615).rgb) * 0.316216;
  sum += (texture(picture, uv + s * 3.230769).rgb +
          texture(picture, uv - s * 3.230769).rgb) * 0.070270;
  outColor = vec4(sum, 1.0);
}
