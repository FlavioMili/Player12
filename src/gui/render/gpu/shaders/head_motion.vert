#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "head_shape.glsl"
#include "motion.glsl"

layout(set = 0, binding = 2, std430) readonly buffer OldFigures
{
  FigureInstance oldFigures[];
};

layout(location = 2) out vec2 uv;         // for the cut-out of the hair
layout(location = 3) flat out int tile;

void main()
{
  FigureInstance f = figures[gl_InstanceIndex];
  vec3 p = headCorner(f, int(steps.sheet.z + 0.5), int(steps.sheet.w + 0.5));
  uv = inUv;
  tile = int(inInfo.w);
  placeMotion(headWorld(f, p), headWorld(oldFigures[gl_InstanceIndex], p));
}
