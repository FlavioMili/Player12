#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
layout(location = 0) out vec3 world;
void main()
{
  vec2 corner = vec2((gl_VertexIndex & 1), (gl_VertexIndex >> 1) & 1);
  world = vec3(mix(vec2(-60.0), vec2(165.0, 128.0), corner), 0.0);
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
