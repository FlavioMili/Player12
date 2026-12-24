#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(set = 1, binding = 1) uniform Which { uint light; } which;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inColor;

void main()
{
  gl_Position = frame.lightViewProjection[which.light] * vec4(inPos, 1.0);
}
