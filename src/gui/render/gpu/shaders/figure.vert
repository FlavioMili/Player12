#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

struct Part
{
  vec4 origin;    // xyz centre, w halfLength / scaleZ
  vec4 axisX;     // xyz side, w radiusFrom / scaleX
  vec4 axisY;     // xyz forward, w radiusTo / scaleY
  vec4 axisZ;     // xyz along/up, w partKind
  vec4 primary;
  vec4 secondary;
  vec4 accent;
  vec4 extra;
};

layout(set = 0, binding = 0, std430) readonly buffer Parts { Part parts[]; };

#ifdef SHADOW
layout(set = 1, binding = 1) uniform Which { uint light; } which;
#endif

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;

layout(location = 0) out vec3 world;
layout(location = 1) out vec3 normal;
layout(location = 2) out vec3 localPos;
layout(location = 3) out vec2 uv;
layout(location = 4) out vec4 colA;
layout(location = 5) out vec4 colB;
layout(location = 6) out vec4 colC;
layout(location = 7) out vec4 meta;

void main()
{
  Part p = parts[gl_InstanceIndex];
  float kind = p.axisZ.w;
  vec3 scaled;
  vec3 nLocal = inNormal;

  // Capsules taper smoothly from axisX.w (from-end) to axisY.w (to-end).
  bool isCapsule = (kind < 0.5) || (kind > 2.5 && kind < 6.5);
  if (isCapsule)
  {
    float t = clamp(inPos.z * 0.5 + 0.5, 0.0, 1.0);
    float r = mix(p.axisX.w, p.axisY.w, t);
    scaled = vec3(inPos.x * r, inPos.y * r, inPos.z * p.origin.w);
    nLocal = normalize(vec3(inNormal.x / max(r, 0.01), inNormal.y / max(r, 0.01),
                            inNormal.z / max(p.origin.w, 0.01)));
  }
  else
  {
    scaled = vec3(inPos.x * p.axisX.w, inPos.y * p.axisY.w, inPos.z * p.origin.w);
    nLocal = normalize(vec3(inNormal.x / max(p.axisX.w, 0.01),
                            inNormal.y / max(p.axisY.w, 0.01),
                            inNormal.z / max(p.origin.w, 0.01)));
  }

  mat3 basis = mat3(p.axisX.xyz, p.axisY.xyz, p.axisZ.xyz);
  world = p.origin.xyz + basis * scaled;
  normal = normalize(basis * nLocal);
  localPos = inPos;
  uv = inUv;
  colA = vec4(p.primary.rgb, kind);
  colB = p.secondary;
  colC = p.accent;
  meta = p.extra;

#ifdef SHADOW
  gl_Position = frame.lightViewProjection[which.light] * vec4(world, 1.0);
#else
  gl_Position = frame.viewProjection * vec4(world, 1.0);
#endif
}
