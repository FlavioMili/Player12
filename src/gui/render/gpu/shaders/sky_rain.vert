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
  float rx = hash12(vec2(id * 0.17, 1.3));
  float ry = hash12(vec2(id * 0.31, 4.7));
  float rz = hash12(vec2(id * 0.53, 8.9));
  float t = style.air.w > 0.5 ? 0.0 : frame.eye.w;
  float storm = smoothstep(0.75, 1.0, frame.weather.w);

  // Scroll a camera-local 50x50x25 m volume of wind-driven rain streaks.
  vec3 span = vec3(50.0, 50.0, 25.0);
  vec3 wind = mix(vec3(-5.2, 1.6, -15.5), vec3(-9.4, 2.8, -19.5), storm);
  vec3 local = mod(vec3(rx, ry, rz) * span + wind * t - frame.eye.xyz, span) - span * 0.5;
  vec3 centre = frame.eye.xyz + local;
  centre.z = max(centre.z, 0.25);

  vec3 streakDir = normalize(wind);
  vec3 toEye = normalize(frame.eye.xyz - centre);
  vec3 side = normalize(cross(streakDir, toEye));
  vec2 q = Q[gl_VertexIndex];
  float len = (0.14 + 0.11 * hash12(vec2(id, 13.1))) * (1.0 + storm * 0.35);
  float halfW = 0.0034;
  vec3 world = centre + side * (q.x * halfW) + streakDir * (q.y * len);

  float camDist = length(frame.eye.xyz - centre);
  float distFade = smoothstep(4.0, 10.0, camDist) * (1.0 - smoothstep(22.0, 38.0, camDist));
  uv = q;
  intensity = distFade * clamp(frame.params.w, 0.0, 1.0);
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
