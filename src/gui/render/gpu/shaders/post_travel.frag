#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

// Once per drawn pixel, for all screen pixels it covers: how far what is seen
// there has travelled across the screen since the last picture.
layout(set = 2, binding = 0) uniform sampler2D depths;
layout(set = 2, binding = 1) uniform sampler2D motion;  // of players and ball

layout(set = 3, binding = 1, std140, row_major) uniform Temporal
{
  mat4 before;  // world to the last picture
  vec4 jitter;  // xy offset of this frame in its pixels, z 1 start afresh
  vec4 shown;   // full size and its inverse
} temporal;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;  // xy way in uv, z 1 a player or the ball, w 0 unseen before

const ivec2 CROSS[4] = ivec2[](ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1));

void main()
{
  vec2 size = frame.viewport.xy;
  ivec2 top = ivec2(size) - 1;
  ivec2 mid = ivec2(gl_FragCoord.xy);
  // Outlines move with what stands in front.
  ivec2 front = mid;
  float closest = texelFetch(depths, mid, 0).r;
  for (int i = 0; i < 4; ++i)
  {
    ivec2 t = clamp(mid + CROSS[i], ivec2(0), top);
    float z = texelFetch(depths, t, 0).r;
    if (z < closest) { closest = z; front = t; }
  }
  vec2 way = texelFetch(motion, front, 0).xy;
  if (way.x > -9.0)
  {
    outColor = vec4(way, 1.0, 1.0);
    return;
  }
  // The rest stands still: only the camera moved.
  vec2 drawn = (vec2(front) + 0.5) / size;
  vec4 spot = frame.inverseViewProjection * vec4(drawn.x * 2.0 - 1.0, 1.0 - drawn.y * 2.0, closest, 1.0);
  vec4 old = temporal.before * vec4(spot.xyz / spot.w, 1.0);
  vec2 oldUv = vec2(old.x / old.w * 0.5 + 0.5, 0.5 - old.y / old.w * 0.5);
  outColor = vec4(drawn - temporal.jitter.xy / size - oldUv, 0.0, old.w > 0.0 ? 1.0 : 0.0);
}
