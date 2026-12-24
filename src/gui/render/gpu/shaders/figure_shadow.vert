#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

struct Part
{
  vec4 origin;
  vec4 axisX;
  vec4 axisY;
  vec4 axisZ;
  vec4 primary;
  vec4 secondary;
  vec4 accent;
  vec4 extra;
};

layout(set = 0, binding = 0, std430) readonly buffer Parts { Part parts[]; };
layout(set = 1, binding = 1) uniform Which { uint light; } which;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;

void main()
{
  Part p = parts[gl_InstanceIndex];
  float kind = p.axisZ.w;
  bool isCapsule = (kind < 0.5) || (kind > 2.5 && kind < 6.5);
  vec3 scaled;
  if (isCapsule)
  {
    float t = clamp(inPos.z * 0.5 + 0.5, 0.0, 1.0);
    float r = mix(p.axisX.w, p.axisY.w, t);
    scaled = vec3(inPos.x * r, inPos.y * r, inPos.z * p.origin.w);
  }
  else
  {
    scaled = vec3(inPos.x * p.axisX.w, inPos.y * p.axisY.w, inPos.z * p.origin.w);
  }
  mat3 basis = mat3(p.axisX.xyz, p.axisY.xyz, p.axisZ.xyz);
  vec3 world = p.origin.xyz + basis * scaled;
  gl_Position = frame.lightViewProjection[which.light] * vec4(world, 1.0);
}
