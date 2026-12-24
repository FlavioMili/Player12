#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "ball_shape.glsl"

// How far each spot of the ball moved since the last picture.
layout(set = 3, binding = 1, std140, row_major) uniform BallSteps
{
  mat4 now;      // world to this picture, without its shift
  mat4 before;   // and to the last one
  vec4 bone[3];  // the ball a frame ago
} steps;

layout(location = 0) out vec4 outColor;

void main()
{
  vec3 normal;
  if (meetBall(normal) < LEAST_COVER) discard;
  vec3 world = ball.xyz + normal * ball.w;
  // A hair nearer, to win against itself.
  gl_FragDepth = depthOf(world) - 2e-6;
  vec4 own = vec4(turned * normal, 1.0);
  vec4 new = steps.now * vec4(world, 1.0);
  vec4 old = steps.before * vec4(dot(steps.bone[0], own), dot(steps.bone[1], own), dot(steps.bone[2], own), 1.0);
  vec2 way = new.xy / new.w - old.xy / max(old.w, 1e-3);
  outColor = vec4(way * vec2(0.5, -0.5), 0.0, 1.0);
}
