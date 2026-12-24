#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(location = 0) out vec2 ndc;

void main()
{
  const vec2 P[3] = vec2[](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
  ndc = P[gl_VertexIndex];
  // Drawn at far plane z = 1.0 so depth test skips all occluded pixels.
  gl_Position = vec4(ndc, 1.0, 1.0);
}
