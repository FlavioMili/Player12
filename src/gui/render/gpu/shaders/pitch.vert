#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(location = 0) out vec3 world;

void main()
{
  vec2 corner = vec2((gl_VertexIndex & 1), (gl_VertexIndex >> 1) & 1);
  // Wide enough to cover the entire stadium footprint and surround out to the
  // outer walls without clipping at any camera angle.
  world = vec3(mix(vec2(-80.0, -75.0), vec2(185.0, 143.0), corner), 0.0);
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
