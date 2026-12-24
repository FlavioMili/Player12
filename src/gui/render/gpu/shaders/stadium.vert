#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inColor;

layout(location = 0) out vec3 world;
layout(location = 1) out vec3 normal;
layout(location = 2) out vec2 uv;
layout(location = 3) out vec4 colorMat;

void main()
{
  world = inPos;
  normal = inNormal;
  uv = inUv;
  colorMat = inColor;
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
