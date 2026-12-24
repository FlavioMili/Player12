#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

// The picture built over several frames, crisped a little for the screen.
layout(set = 2, binding = 0) uniform sampler2D picture;

layout(set = 3, binding = 1, std140) uniform Display
{
  vec4 display;  // x highlight headroom, y linear output, z crispness
} screen;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;

void main()
{
  ivec2 at = ivec2(gl_FragCoord.xy);
  ivec2 top = textureSize(picture, 0) - 1;
  vec4 here = texelFetch(picture, at, 0);
  vec3 c = here.rgb;
  // Alpha marks players: lashes and hair would sparkle.
  float crispness = screen.display.z * (here.a > 0.5 ? 0.35 : 1.0);
  vec3 n = texelFetch(picture, ivec2(at.x, max(at.y - 1, 0)), 0).rgb;
  vec3 s = texelFetch(picture, ivec2(at.x, min(at.y + 1, top.y)), 0).rgb;
  vec3 w = texelFetch(picture, ivec2(max(at.x - 1, 0), at.y), 0).rgb;
  vec3 e = texelFetch(picture, ivec2(min(at.x + 1, top.x), at.y), 0).rgb;
  vec3 low = min(c, min(min(n, s), min(w, e)));
  vec3 high = max(c, max(max(n, s), max(w, e)));
  // Never beyond the neighbours: no halos, no sparkling specks.
  vec3 crisp = clamp(c + (c - 0.25 * (n + s + w + e)) * crispness, low, high);
  crisp += (hash12(gl_FragCoord.xy) - 0.5) / 255.0;
  if (screen.display.y > 0.5)
  {
    crisp = max(crisp, vec3(0.0));
    crisp = mix(crisp / 12.92, pow((crisp + 0.055) / 1.055, vec3(2.4)), step(0.04045, crisp));
  }
  outColor = vec4(crisp, 1.0);
}
