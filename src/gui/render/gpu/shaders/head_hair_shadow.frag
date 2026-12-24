#version 450
// Haircuts shade by their strands, not by the cards these are painted on.
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "head_cutout.glsl"

layout(set = 2, binding = 0) uniform sampler2D hairSheet;
layout(location = 0) in vec2 uv;

void main()
{
  // A hard edge: one that changes by frame would make the shadow flicker.
  vec4 strand;
  if (hairMass(hairSheet, uv, strand) < 0.45) discard;
}
