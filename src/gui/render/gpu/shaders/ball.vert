#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "figure_data.glsl"

// The ball is a flat square turned to the eye; the fragment shaders work out
// where each pixel meets a perfect sphere, so it is round at any size.
layout(location = 0) out vec3 at;            // on the square
layout(location = 1) flat out vec4 ball;     // xyz centre, w radius
layout(location = 2) flat out mat3 turned;   // world to the ball's own axes
layout(location = 5) flat out vec3 panels;
layout(location = 6) flat out vec3 patches;
layout(location = 7) flat out vec3 rings;

const vec2 CORNERS[6] = vec2[](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));

void main()
{
  FigureInstance f = figures[gl_InstanceIndex];
  BoneMat m = f.bones[0];
  float radius = length(vec3(m.r0.x, m.r1.x, m.r2.x));
  ball = vec4(m.r0.w, m.r1.w, m.r2.w, radius);
  turned = mat3(m.r0.xyz, m.r1.xyz, m.r2.xyz) / radius;
  panels = f.shirt.rgb;
  patches = f.trim.rgb;
  rings = f.print.rgb;

  vec3 ahead = ball.xyz - frame.eye.xyz;
  float away = max(length(ahead), radius * 1.05);
  ahead = normalize(ahead);
  vec3 side = normalize(cross(ahead, abs(ahead.z) < 0.99 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0)));
  vec3 up = cross(side, ahead);
  // Seen from near a sphere looks wider than its middle; two pixels more
  // leave room for the soft edge.
  float reach = radius * away / sqrt(away * away - radius * radius) + 2.0 * away / frame.forward.w;
  vec2 corner = CORNERS[gl_VertexIndex] * reach;
  at = ball.xyz + side * corner.x + up * corner.y;
  gl_Position = frame.viewProjection * vec4(at, 1.0);
}
