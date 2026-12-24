#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

#include "figure_data.glsl"
layout(set = 1, binding = 1) uniform Which { uint light; } which;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inSkin;
layout(location = 4) in vec3 inLocalRef;

void main()
{
  FigureInstance f = figures[gl_InstanceIndex];
  int b0 = clamp(int(inSkin.x + 0.5), 0, 12);
  int b1 = clamp(int(inSkin.z + 0.5), 0, 12);
  float w0 = clamp(inSkin.y, 0.0, 1.0);
  float w1 = 1.0 - w0;

  vec3 world = applyBonePos(f.bones[b0], inPos) * w0;
  if (w1 > 0.001)
  {
    world += applyBonePos(f.bones[b1], inPos) * w1;
  }
  gl_Position = frame.lightViewProjection[which.light] * vec4(world, 1.0);
}
