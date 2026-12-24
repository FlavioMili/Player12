#version 450
#define VERTEX
#define MOTION
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "head_shape.glsl"

layout(set = 0, binding = 2, std430) readonly buffer OldFigures
{
  FigureInstance oldFigures[];
};

#ifdef MOTION
layout(set = 1, binding = 1, std140, row_major) uniform Steps
{
  mat4 now;     // world to this picture, without its shift
  mat4 before;  // and to the last one
  vec4 sheet;   // z corners, w people of the detailed heads
} steps;
layout(location = 0) out vec3 seenNow;
layout(location = 1) out vec3 seenBefore;

// Same place as in the picture; a hair nearer, to win against itself.
void placeMotion(vec3 world, vec3 old)
{
  seenNow = (steps.now * vec4(world, 1.0)).xyw;
  seenBefore = (steps.before * vec4(old, 1.0)).xyw;
  gl_Position = frame.viewProjection * vec4(world, 1.0);
  gl_Position.z -= 2e-6 * gl_Position.w;
}
#endif

void main()
{
  FigureInstance f = figures[gl_InstanceIndex];
  vec3 p = headCorner(f, int(steps.sheet.z + 0.5), int(steps.sheet.w + 0.5));
  placeMotion(headWorld(f, p), headWorld(oldFigures[gl_InstanceIndex], p));
}
