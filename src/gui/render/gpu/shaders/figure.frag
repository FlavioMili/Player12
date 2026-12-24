#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"
layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 albedo;
layout(location = 0) out vec4 color;
void main() { color = opaqueOutput(shade(albedo, normalize(normal), world, 0.7, 0.04), world); }
