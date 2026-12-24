#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(set = 1, binding = 1, std140) uniform NetUniforms
{
  vec4 impact;  // xyz impact, w seconds (< 0 inactive)
  vec4 params;  // x reducedMotion, y net opacity, z wind, w unused
} net;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;
layout(location = 3) in vec4 inMeta;

layout(location = 0) out vec3 world;
layout(location = 1) out vec3 normal;
layout(location = 2) out vec2 uv;
layout(location = 3) out vec4 meta;

void main()
{
  vec3 p = inPos;
  vec3 n = inNormal;
  float kind = inMeta.a;
  float t = net.params.x > 0.5 ? 0.0 : frame.eye.w;

  if (kind < 0.5)  // Goal net: subtle breeze + physical ripple on goal impact
  {
    // Anchor net along goal line (x near 0 or 105) and ground (z near 0).
    float edgeX = min(abs(p.x), abs(p.x - 105.0));
    float looseness = clamp(edgeX * 1.1, 0.0, 1.0) * clamp(p.z * 0.7, 0.0, 1.0);
    float breeze = sin(t * 2.2 + p.y * 1.3 + p.z * 1.7) * 0.025 * looseness * net.params.z;
    p.x += (p.x < 52.5 ? -breeze : breeze);
    if (net.impact.w >= 0.0 && net.impact.w < 3.0 && net.params.x < 0.5)
    {
      float dist = length(p - net.impact.xyz);
      float wave = sin(dist * 5.0 - net.impact.w * 14.0) *
                   exp(-dist * 0.65 - net.impact.w * 1.9);
      p += n * (wave * 0.35 * looseness);
    }
  }
  else if (kind > 1.5)  // Waving corner flag cloth
  {
    float flutter = inUv.x * inUv.x * 0.11 * sin(t * 5.4 - inUv.x * 6.0 + p.x * 0.13);
    p.y += flutter;
    n = normalize(vec3(0.0, -1.0, flutter * 1.5));
  }

  world = p;
  normal = n;
  uv = inUv;
  meta = inMeta;
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
