#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

struct BoneMat
{
  vec4 r0;
  vec4 r1;
  vec4 r2;
};

struct FigureInstance
{
  BoneMat bones[13];
  vec4 shirt;
  vec4 trim;
  vec4 shorts;
  vec4 socks;
  vec4 skin;
  vec4 hair;
  vec4 boots;
  vec4 hands;
  vec4 print;
  vec4 face;
  vec4 mood;
};

layout(set = 0, binding = 0, std430) readonly buffer Figures
{
  FigureInstance figures[];
};
layout(set = 1, binding = 1) uniform Which { uint light; } which;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inSkin;
layout(location = 4) in vec3 inLocalRef;

vec3 applyBonePos(BoneMat m, vec3 p)
{
  vec4 p4 = vec4(p, 1.0);
  return vec3(dot(m.r0, p4), dot(m.r1, p4), dot(m.r2, p4));
}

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
