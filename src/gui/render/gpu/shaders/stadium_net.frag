#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 3, binding = 1, std140) uniform NetUniforms
{
  vec4 impact;
  vec4 params;
} net;

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 meta;

layout(location = 0) out vec4 outColor;

void main()
{
  vec3 n = normalize(normal);
  vec3 toEye = normalize(frame.eye.xyz - world);
  if (dot(n, toEye) < 0.0) n = -n;
  float kind = meta.a;

  if (kind < 0.5)  // Anti-aliased woven goal net mesh (12 cm squares)
  {
    vec2 cell = uv / 0.12;
    vec2 dist = abs(fract(cell) - 0.5);
    vec2 fw = max(fwidth(cell), vec2(0.01));
    float halfCord = 0.042;
    float strandX = smoothstep(0.5 - halfCord - fw.x, 0.5 - halfCord + fw.x * 0.5, dist.x);
    float strandY = smoothstep(0.5 - halfCord - fw.y, 0.5 - halfCord + fw.y * 0.5, dist.y);
    float cord = max(strandX, strandY);
    float farAvg = clamp(0.14 + 0.07 * (1.0 - abs(dot(n, toEye))), 0.12, 0.26);
    float fade = smoothstep(0.32, 1.15, max(fw.x, fw.y));
    float alpha = mix(cord * net.params.y * 0.72, farAvg * net.params.y * 0.72, fade);
    if (alpha < 0.02) discard;
    vec3 lit = shade(meta.rgb, n, world, 0.72, 0.04);
    outColor = vec4(packLight(applyFog(lit, world)), alpha);
    return;
  }

  if (kind < 1.5)  // Dugout translucent perspex
  {
    float fresnel = pow(1.0 - max(dot(n, toEye), 0.0), 3.0);
    vec3 lit = shade(meta.rgb, n, world, 0.12, 0.12);
    outColor = vec4(packLight(applyFog(lit, world)), clamp(0.22 + fresnel * 0.45, 0.18, 0.72));
    return;
  }

  // Waving corner flag cloth
  vec3 lit = shade(meta.rgb, n, world, 0.74, 0.03);
  outColor = vec4(packLight(applyFog(lit, world)), 1.0);
}
