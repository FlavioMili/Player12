#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(set = 2, binding = 0) uniform sampler2D picture;
layout(set = 3, binding = 1, std140) uniform Blur
{
  vec4 step;  // xy invSrcSize, z threshold, w knee
} blur;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;

vec3 softExtract(vec3 c, float thresh, float knee)
{
  float br = max(c.r, max(c.g, c.b));
  float soft = clamp(br - thresh + knee, 0.0, 2.0 * knee);
  soft = (soft * soft) / max(4.0 * knee, 1e-4);
  float contrib = max(soft, br - thresh) / max(br, 1e-4);
  return c * max(contrib, 0.0);
}

vec3 sanitize(vec3 c)
{
  if (any(isnan(c)) || any(isinf(c))) return vec3(0.0);
  return clamp(unpackLight(c), vec3(0.0), vec3(24.0));
}

void main()
{
  vec2 d = frame.viewport.zw;
  vec3 c = 0.25 * (
      sanitize(texture(picture, uv + vec2(-d.x, -d.y)).rgb) +
      sanitize(texture(picture, uv + vec2( d.x, -d.y)).rgb) +
      sanitize(texture(picture, uv + vec2(-d.x,  d.y)).rgb) +
      sanitize(texture(picture, uv + vec2( d.x,  d.y)).rgb));
  outColor = vec4(softExtract(c, blur.step.z, blur.step.w), 1.0);
}
