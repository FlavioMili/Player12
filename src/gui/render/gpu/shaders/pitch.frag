#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"
layout(location = 0) in vec3 world;
layout(location = 0) out vec4 color;
void main()
{
  float stripe = mod(floor(world.x / 5.25), 2.0);
  vec3 albedo = mix(vec3(0.045, 0.13, 0.025), vec3(0.06, 0.17, 0.03), stripe);
  color = opaqueOutput(shade(albedo, vec3(0, 0, 1), world, 0.9, 0.02), world);
}
