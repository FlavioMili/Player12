#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

struct Disc
{
  vec4 posRadius;
  vec4 alpha;
};

layout(set = 0, binding = 0, std430) readonly buffer Discs { Disc discs[]; };

layout(location = 0) out vec2 uv;
layout(location = 1) out float strength;

const vec2 Q[6] = vec2[](
    vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(1.0, 1.0),
    vec2(-1.0, -1.0), vec2(1.0, 1.0), vec2(-1.0, 1.0));

void main()
{
  Disc d = discs[gl_InstanceIndex];
  vec2 q = Q[gl_VertexIndex];
  vec3 world = d.posRadius.xyz + vec3(q * d.posRadius.w, 0.0);
  uv = q;
  strength = d.alpha.x;
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
