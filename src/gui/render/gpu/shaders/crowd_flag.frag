#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 colA;
layout(location = 4) in vec4 colB;

layout(location = 0) out vec4 outColor;

void main()
{
  vec3 albedo = colA.rgb * 0.55;
  if (uv.x >= 0.0)
  {
    bool stripe = uv.y > 0.34 && uv.y < 0.66;
    albedo = (stripe ? colB.rgb : colA.rgb) * 0.58;
  }
  vec3 n = normalize(normal);
  vec3 toEye = normalize(frame.eye.xyz - world);
  if (dot(n, toEye) < 0.0) n = -n;
  vec3 lit = shade(albedo, n, world, 0.80, 0.03);
  if (frame.params.x < 0.5)
  {
    float pitchEdge = max(max(-world.x, world.x - 105.0), max(-world.y, world.y - 68.0));
    lit *= mix(0.50, 0.18, smoothstep(6.0, 38.0, pitchEdge));
  }
  outColor = opaqueOutput(lit, world);
}
