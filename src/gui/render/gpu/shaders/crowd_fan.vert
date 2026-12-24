#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

struct Spectator
{
  vec4 posMeta;
  vec4 body;
  vec4 head;
  vec4 normalAo;
};

layout(set = 0, binding = 0, std430) readonly buffer Spectators
{
  Spectator fans[];
};

layout(set = 1, binding = 1, std140) uniform CrowdStyle
{
  vec4 mood;
  vec4 shape;
  vec4 homeShirt;
  vec4 homeTrim;
  vec4 awayShirt;
  vec4 awayTrim;
} style;

layout(location = 0) out vec3 world;
layout(location = 1) out vec3 normal;
layout(location = 2) out vec2 uv;
layout(location = 3) out vec4 bodyCol;
layout(location = 4) out vec4 headCol;
layout(location = 5) out vec4 fanState;  // x cheer, y flags, z rowAo, w camDist

const vec2 QUAD[6] = vec2[](
    vec2(-1.0, 0.0), vec2(1.0, 0.0), vec2(1.0, 1.0),
    vec2(-1.0, 0.0), vec2(1.0, 1.0), vec2(-1.0, 1.0));

void main()
{
  Spectator fan = fans[gl_InstanceIndex];
  float packed = fan.posMeta.w;
  float phase = mod(packed, 16.0);
  uint flags = uint(floor(packed / 16.0 + 0.1));
  float seed = fan.body.a;
  float seed2 = fan.head.a;
  float t = style.mood.w > 0.5 ? 0.0 : frame.eye.w;

  bool cheersHome = (flags & 4u) != 0u;
  bool cheersAway = (flags & 8u) != 0u;
  bool hasScarf = (flags & 16u) != 0u;
  bool celebrates = style.mood.z > 0.5 ? cheersHome : cheersAway;
  float cheer = celebrates ? style.mood.y : 0.0;
  float tension = style.mood.x * ((cheersHome || cheersAway) ? 1.0 : 0.5);

  // Natural seated/standing height, posture lean and organic micro-sway.
  float postureLean = (seed2 - 0.5) * 0.11;
  float sway = sin(t * (1.1 + seed * 0.7) + phase * 0.39) * style.shape.z;
  float hopWave = abs(sin(t * (7.2 + seed * 2.4) + phase * 0.61));
  float standing = seed > 0.86 ? 0.10 : 0.0;
  float lift = standing + tension * 0.14 + cheer * (0.12 + style.shape.w * hopWave);

  float height = style.shape.y * (0.84 + seed * 0.24);
  float halfW = style.shape.x * (hasScarf && cheer > 0.2 ? 0.90 : 0.54) * (0.86 + seed2 * 0.28);
  float quadH = height * (cheer > 0.15 || tension > 0.4 ? 1.24 : 1.02);

  vec3 base = fan.posMeta.xyz + vec3(0.0, 0.0, lift);
  vec2 toEyeXY = frame.eye.xy - base.xy;
  float horizDist = max(length(toEyeXY), 0.1);
  vec3 right = vec3(-toEyeXY.y / horizDist, toEyeXY.x / horizDist, 0.0);

  vec2 q = QUAD[gl_VertexIndex];
  world = base + right * (q.x * halfW + sway + postureLean * q.y) + vec3(0.0, 0.0, q.y * quadH);
  vec3 cylNormal = normalize(vec3(toEyeXY / horizDist, 0.28) + right * (q.x * 0.48));
  normal = normalize(mix(fan.normalAo.xyz, cylNormal, 0.58));
  uv = vec2(q.x * 0.5 + 0.5, q.y);
  bodyCol = fan.body;
  headCol = fan.head;
  fanState = vec4(max(cheer, tension * 0.45), float(flags), fan.normalAo.w, length(frame.eye.xyz - base));
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
