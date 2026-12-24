#version 450
// The motion of hair, brows and lashes, only where the picture shows them.
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "head_cutout.glsl"
#include "motion.glsl"

layout(set = 2, binding = 0) uniform sampler2D hairSheet;
layout(set = 3, binding = 1, std140) uniform Heads
{
  vec4 skinMean[3];  // a of the first: number of haircuts
  vec4 sheet;  // x samples a pixel, y pictures in the hair sheet
} heads;

layout(location = 2) in vec2 uv;
layout(location = 3) flat in int tile;
layout(location = 0) out vec4 outColor;

void main()
{
  vec4 strand;
  float order;
  float cover = hairMass(hairSheet, uv, strand);
  if (hairSamples(cover, tile, int(heads.skinMean[0].a + 0.5), heads.sheet, order) <= 0) discard;
  outColor = wayMoved();
}
