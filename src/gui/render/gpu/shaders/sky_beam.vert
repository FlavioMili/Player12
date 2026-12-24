#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(location = 0) out vec2 uv;
layout(location = 1) out float kind;  // 0 = volumetric cone, 1 = lamp halo

const vec2 Q[6] = vec2[](
    vec2(-1.0, 0.0), vec2(1.0, 0.0), vec2(1.0, 1.0),
    vec2(-1.0, 0.0), vec2(1.0, 1.0), vec2(-1.0, 1.0));

// Physical floodlight lamp-head centres matching Stadium3D & MatchRender3DTuning.
const vec3 MASTS[4] = vec3[](
    vec3(-32.0, -30.0, 61.0),
    vec3(137.0, -30.0, 61.0),
    vec3(-32.0, 98.0, 61.0),
    vec3(137.0, 98.0, 61.0));

void main()
{
  int idx = gl_InstanceIndex;
  int light = idx % 4;
  vec3 lamp = MASTS[light];
  vec3 pitchCentre = vec3(52.5, 34.0, 0.0);
  vec2 q = Q[gl_VertexIndex];

  if (idx < 4)  // Soft volumetric light cone aimed from mast toward pitch centre
  {
    vec3 axis = normalize(pitchCentre - lamp);
    vec3 midPt = lamp + axis * 34.0;
    vec3 toEye = normalize(frame.eye.xyz - midPt);
    vec3 crossV = cross(axis, toEye);
    float cLen = length(crossV);
    vec3 side = cLen > 1e-4 ? crossV / cLen : vec3(1.0, 0.0, 0.0);
    float distAlong = q.y * 74.0;
    float halfW = mix(5.5, 35.0, q.y);
    vec3 world = lamp + axis * distAlong + side * (q.x * halfW);
    uv = vec2(q.x, q.y);
    kind = 0.0;
    gl_Position = frame.viewProjection * vec4(world, 1.0);
    return;
  }

  // Soft glare halo billboard right in front of the floodlight lamp bank.
  vec3 toEye = normalize(frame.eye.xyz - lamp);
  vec3 right = normalize(cross(vec3(0.0, 0.0, 1.0), toEye));
  vec3 up = cross(toEye, right);
  float r = 14.5;
  vec2 c = vec2(q.x, q.y * 2.0 - 1.0);
  vec3 world = lamp + toEye * 1.4 + right * (c.x * r) + up * (c.y * r);
  uv = c;
  kind = 1.0;
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
