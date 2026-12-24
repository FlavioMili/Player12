#version 450
#extension GL_GOOGLE_include_directive : require
#include "head_surface.glsl"
#include "head_cutout.glsl"

void main()
{
  vec4 strand;
  float order;
  float cover = hairMass(hairSheet, uvBeard.xy, strand);
  int hairCuts = int(heads.skinMean[0].a + 0.5);
  bool isHair = what.y < hairCuts;
  bool isLash = what.y == int(heads.sheet.y + 0.5) - 1;
  int samples = int(heads.sheet.x + 0.5);
  int filled = hairSamples(cover, what.y, hairCuts, heads.sheet, order);
  if (filled <= 0) discard;
  int first = int(order * 97.0) % samples;
  int mask = 0;
  for (int i = 0; i < filled && i < samples; ++i) mask |= 1 << ((first + i) % samples);
  gl_SampleMask[0] = mask;

  // Cards stand at all angles; the head under them gives the light its shape.
  vec3 n = normalize(normal);
  if (!gl_FrontFacing) n = -n;
  vec3 toEye = normalize(frame.eye.xyz - world);
  if (dot(n, toEye) < 0.0) n = normalize(n - 2.0 * dot(n, toEye) * toEye);
  vec3 colour = hairColour(hair.rgb);
  vec3 albedo = colour * (0.62 + 0.75 * strand.r);
  if (!isHair) albedo = isLash ? vec3(0.006, 0.005, 0.004) : colour * 0.90 + skin.rgb * 0.05;
  // Roots are in the shade of the rest.
  if (isHair) albedo *= mix(0.60, 1.0, smoothstep(0.070, 0.105, length(bindPos - vec3(0.0, -0.01, 0.02))));
  n = relief(n, strand.r * 0.0010);
  float primaryVis = 1.0;
  vec3 lit = shadeEx(albedo, n, world, isHair ? 0.50 : 0.90, isHair ? 0.028 : 0.0, true, primaryVis);
  outColor = opaqueOutput(lit, world);
}
