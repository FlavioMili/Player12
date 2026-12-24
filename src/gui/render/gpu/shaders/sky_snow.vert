#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(set = 1, binding = 1, std140) uniform SkyStyle
{
  vec4 dayZenith;
  vec4 dayHorizon;
  vec4 nightZenith;
  vec4 nightHorizon;
  vec4 air;
} style;

layout(location = 0) out vec2 uv;
layout(location = 1) out float intensity;

const vec2 Q[6] = vec2[](
    vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(1.0, 1.0),
    vec2(-1.0, -1.0), vec2(1.0, 1.0), vec2(-1.0, 1.0));

void main()
{
  float id = float(gl_InstanceIndex);
  float rx = hash12(vec2(id * 0.23, 2.7));
  float ry = hash12(vec2(id * 0.41, 6.1));
  float rz = hash12(vec2(id * 0.67, 9.5));
  float phase = hash12(vec2(id * 0.13, 15.3)) * 6.28318;
  float sizeRand = hash12(vec2(id * 0.29, 21.7));
  float t = style.air.w > 0.5 ? 0.0 : frame.eye.w;

  // Camera-wrapped 48x48x24 m volume of gently drifting 3D snowflakes.
  vec3 span = vec3(48.0, 48.0, 24.0);
  vec3 fallVel = vec3(-1.35, 0.45, -2.35 - sizeRand * 0.85);
  vec3 local = mod(vec3(rx, ry, rz) * span + fallVel * t - frame.eye.xyz, span) - span * 0.5;
  // Soft sinusoidal lateral flutter so snowflakes swirl naturally.
  local.x += sin(t * 1.65 + phase + local.z * 0.35) * 0.48;
  local.y += cos(t * 1.30 + phase * 1.3 + local.z * 0.28) * 0.42;

  vec3 centre = frame.eye.xyz + local;
  centre.z = max(centre.z, 0.20);

  vec3 toEye = normalize(frame.eye.xyz - centre);
  vec3 right = normalize(cross(vec3(0.0, 0.0, 1.0), toEye));
  vec3 up = cross(toEye, right);
  float radius = 0.020 + 0.026 * sizeRand;
  vec2 q = Q[gl_VertexIndex];
  vec3 world = centre + right * (q.x * radius) + up * (q.y * radius);

  float camDist = length(frame.eye.xyz - centre);
  float distFade = smoothstep(3.5, 9.0, camDist) * (1.0 - smoothstep(20.0, 36.0, camDist));
  uv = q;
  intensity = distFade * clamp(frame.weather.y, 0.0, 1.0) * (0.65 + 0.35 * sizeRand);
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
