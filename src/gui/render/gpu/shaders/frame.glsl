// Shared by every shader of the match view.
// SDL_GPU sets: vertex samplers/storage 0, uniforms 1; fragment
// samplers/storage 2, uniforms 3. Slot 0 of the uniforms is Frame.
#ifdef VERTEX
#define UNIFORM_SET 1
#else
#define UNIFORM_SET 3
#endif
layout(set = UNIFORM_SET, binding = 0, std140, row_major) uniform Frame
{
  mat4 viewProjection;
  mat4 inverseViewProjection;
  mat4 lightViewProjection[4];
  vec4 eye;            // xyz, w seconds
  vec4 forward;        // xyz, w pixels per metre at one metre
  vec4 lightPosition[4];  // xyz, w 1 a lamp, 0 a direction to the light
  vec4 lightColor[4];
  vec4 skyAmbient;
  vec4 groundAmbient;
  vec4 fog;            // rgb, w density per metre
  vec4 params;         // x day, y wetness, z lights, w rain
  vec4 weather;        // x sunset, y snow, z lightning, w overcast
  vec4 viewport;       // width, height, 1/width, 1/height
  vec4 quality;        // x 0 plain .. 1 detailed turf, y number of the frame
                       // (0 when each picture stands alone), z drawn against shown size
} frame;

// Light is stored compressed to 0..1, so that MSAA averages what will be seen:
// one very bright sample must not decide a whole edge pixel.
vec3 packLight(vec3 c)
{
  c = max(c, vec3(0.0));
  return c / (1.0 + max(c.r, max(c.g, c.b)));
}
vec3 unpackLight(vec3 c)
{
  return c / (1.0 - min(max(c.r, max(c.g, c.b)), 0.97));
}

float viewDepth(vec3 world) { return dot(world - frame.eye.xyz, frame.forward.xyz); }

float hash12(vec2 p)
{
  vec3 q = fract(vec3(p.xyx) * 0.1031);
  q += dot(q, q.yzx + 33.33);
  return fract((q.x + q.y) * q.z);
}
float valueNoise(vec2 p)
{
  vec2 i = floor(p);
  vec2 f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash12(i), hash12(i + vec2(1, 0)), f.x),
             mix(hash12(i + vec2(0, 1)), hash12(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p)
{
  float sum = 0.0;
  float share = 0.5;
  for (int octave = 0; octave < 4; ++octave)
  {
    sum += share * valueNoise(p);
    p = p * 2.03 + 17.1;
    share *= 0.5;
  }
  return sum;
}
