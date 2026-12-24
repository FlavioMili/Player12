// What the solid parts and the hair of a detailed head share.
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 2, binding = 1) uniform sampler2D skinSheet;  // three men; a scalp
layout(set = 2, binding = 2) uniform sampler2D hairSheet;  // r strands, a cut-out

layout(set = 3, binding = 1, std140) uniform Heads
{
  vec4 skinMean[3];  // a of the first: number of haircuts
  vec4 sheet;  // x samples a pixel, y pictures in the hair sheet
} heads;

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 bindPos;
layout(location = 3) in vec3 bindNormal;
layout(location = 4) in vec4 uvBeard;  // w how much of the skin photo shows
layout(location = 5) flat in ivec4 what;
layout(location = 6) flat in vec4 skin;
layout(location = 7) flat in vec4 hair;
layout(location = 8) flat in vec4 life;

layout(location = 0) out vec4 outColor;

float sq(float v) { return v * v; }

// Dark hair must keep some colour to read as hair and not as a hole.
vec3 hairColour(vec3 c)
{
  float grey = dot(c, vec3(0.30, 0.59, 0.11));
  return mix(vec3(grey), c, 0.82) * 0.50 + vec3(0.0030, 0.0022, 0.0016);
}

// Normal of a surface raised by `height` metres, fading out once the relief
// is finer than a pixel.
vec3 relief(vec3 n, float height)
{
  vec3 dx = dFdx(world);
  vec3 dy = dFdy(world);
  vec3 r1 = cross(dy, n);
  vec3 r2 = cross(n, dx);
  float det = dot(dx, r1);
  vec3 gradient = sign(det) * (dFdx(height) * r1 + dFdy(height) * r2);
  float seen = 1.0 - smoothstep(0.0015, 0.0060, length(dx) + length(dy));
  return normalize(mix(n, normalize(abs(det) * n - gradient + n * 1e-9), seen));
}
