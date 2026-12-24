#version 450
#define SHADOW
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
struct Bone { vec4 from; vec4 to; vec4 color; };
layout(set = 0, binding = 0, std430) readonly buffer Bones { Bone bones[]; };
#ifdef SHADOW
layout(set = 1, binding = 1) uniform Which { uint light; } which;
#endif
layout(location = 0) out vec3 world;
layout(location = 1) out vec3 normal;
layout(location = 2) out vec3 albedo;
const vec3 FACES[6] = vec3[](vec3(1,0,0), vec3(-1,0,0), vec3(0,1,0), vec3(0,-1,0), vec3(0,0,1), vec3(0,0,-1));
const vec2 QUAD[6] = vec2[](vec2(-1,-1), vec2(1,-1), vec2(1,1), vec2(-1,-1), vec2(1,1), vec2(-1,1));
void main()
{
  Bone bone = bones[gl_InstanceIndex];
  vec3 n = FACES[gl_VertexIndex / 6];
  vec3 u = n.yzx;
  vec3 v = cross(n, u);
  vec2 q = QUAD[gl_VertexIndex % 6];
  vec3 p = n + u * q.x + v * q.y;
  vec3 axis = bone.to.xyz - bone.from.xyz;
  vec3 along = normalize(axis);
  vec3 a = normalize(cross(along, abs(along.z) > 0.9 ? vec3(1,0,0) : vec3(0,0,1)));
  vec3 b = cross(along, a);
  mat3 turn = mat3(a, b, along);
  vec3 centre = (bone.from.xyz + bone.to.xyz) * 0.5;
  world = centre + turn * (p * vec3(bone.from.w, bone.from.w, length(axis) * 0.5));
  normal = turn * n;
  albedo = bone.color.rgb;
#ifdef SHADOW
  gl_Position = frame.lightViewProjection[which.light] * vec4(world, 1.0);
#else
  gl_Position = frame.viewProjection * vec4(world, 1.0);
#endif
}
