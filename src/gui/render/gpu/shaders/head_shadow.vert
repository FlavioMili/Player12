#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "head_shape.glsl"

layout(set = 1, binding = 1) uniform Which { uint light; } which;
layout(set = 1, binding = 2, std140) uniform Heads
{
  vec4 skinMean[3];
  vec4 sheet;  // z corners, w people
} heads;

layout(location = 0) out vec2 uv;  // for the cut-out of the hair

void main()
{
  FigureInstance f = figures[gl_InstanceIndex];
  vec3 p = cornerAt(int(f.hands.a + 0.5), int(heads.sheet.z + 0.5));
  uv = inUv;
  gl_Position = frame.lightViewProjection[which.light] * vec4(headWorld(f, p), 1.0);
}
