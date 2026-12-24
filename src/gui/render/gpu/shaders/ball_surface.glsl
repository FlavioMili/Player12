// The match ball. With RIM only its soft outline, laid over what is behind;
// without it all the pixels it covers whole.
#include "frame.glsl"
#include "lighting.glsl"
#include "ball_shape.glsl"

layout(set = 3, binding = 1, std140) uniform FigureStyle
{
  vec4 roughness;  // w ball
  vec4 detail;
} style;

layout(location = 5) flat in vec3 panels;
layout(location = 6) flat in vec3 patches;
layout(location = 7) flat in vec3 rings;

layout(location = 0) out vec4 outColor;

// Nearness to the closest of the twelve dark patches.
float icosaPatch(vec3 p)
{
  const vec2 AXIS = vec2(0.52573111, 0.85065081);  // corners of an icosahedron
  p = abs(p);
  return max(dot(p.yz, AXIS), max(dot(p.xy, AXIS), dot(p.zx, AXIS)));
}

void main()
{
  vec3 normal;
  float cover = meetBall(normal);
  float patchVal = icosaPatch(turned * normal);
  float fw = max(fwidth(patchVal), 0.004);
#ifdef RIM
  if (cover < LEAST_COVER || cover >= 1.0) discard;
#else
  if (cover < 1.0) discard;
#endif
  vec3 world = ball.xyz + normal * ball.w;
  gl_FragDepth = depthOf(world);

  float winter = smoothstep(0.25, 0.65, frame.weather.y);
  vec3 white = mix(panels, vec3(0.96, 0.34, 0.025), winter);
  vec3 dark = mix(patches, vec3(0.035, 0.055, 0.14), winter);
  float ring = smoothstep(0.922 - fw, 0.927, patchVal) * (1.0 - smoothstep(0.932, 0.938 + fw, patchVal));
  // From afar the thin rings would only tint the white, and dark patches on
  // the outline would bite pieces out of the ball against the grass.
  float far = smoothstep(0.02, 0.07, fw);
  float facing = dot(normal, normalize(frame.eye.xyz - world));
  dark = mix(dark, white * 0.55, far * (1.0 - smoothstep(0.15, 0.65, facing)));
  vec3 albedo = mix(white, dark, smoothstep(0.937 - fw, 0.937 + fw, patchVal));
  albedo = mix(albedo, rings, ring * 0.80 * (1.0 - far));

  float wetness = clamp(frame.params.y, 0.0, 1.0);
  float rough = style.roughness.w * mix(1.0, 0.40, wetness);
  vec3 lit = shade(albedo, normal, world, rough, mix(0.055, 0.095, wetness));
  outColor = opaqueOutput(lit, world);
#ifdef RIM
  outColor.a = cover;
#endif
}
