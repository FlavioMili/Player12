#version 450
#extension GL_GOOGLE_include_directive : require
#include "head_surface.glsl"

void main()
{
  vec2 lod = textureQueryLod(hairSheet, uvBeard.xy);
  vec4 strand = textureLod(hairSheet, uvBeard.xy, min(lod.y, 4.0));
  // Smaller pictures average the strands away: keep the mass of the hair.
  float cover = clamp(strand.a * (1.0 + 0.22 * clamp(lod.y, 0.0, 4.0)), 0.0, 1.0);
  int hairCuts = int(heads.skinMean[0].a + 0.5);
  bool isHair = what.y < hairCuts;
  bool isLash = what.y == int(heads.sheet.y + 0.5) - 1;
  if (!isHair) cover *= isLash ? 0.62 : 0.72;  // brows let the skin through
  int samples = int(heads.sheet.x + 0.5);
  float soft = max(fwidth(cover), isHair ? 0.35 : 0.80);
  cover = clamp((cover - 0.45) / soft + 0.5, 0.0, 1.0);
  // Soft edges: only a share of the samples; which ones changes by pixel.
  float order = fract(hash12(gl_FragCoord.xy) + frame.quality.y * 0.618034);
  int filled = int(cover * float(samples) + (frame.quality.y > 0.5 ? order : mix(0.25, 0.75, order)));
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
