#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

struct CrowdFlag
{
  vec4 baseMeta;   // xyz base, w phase + flags * 16
  vec4 alongSeed;  // xyz along row, w seed
  vec4 primary;
  vec4 secondary;
};

layout(set = 0, binding = 0, std430) readonly buffer Flags
{
  CrowdFlag flags[];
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
layout(location = 3) out vec4 colA;
layout(location = 4) out vec4 colB;

void main()
{
  CrowdFlag f = flags[gl_InstanceIndex];
  float phase = mod(f.baseMeta.w, 16.0);
  uint fl = uint(floor(f.baseMeta.w / 16.0 + 0.1));
  bool cheersHome = (fl & 4u) != 0u;
  bool cheersAway = (fl & 8u) != 0u;
  float cheer = (style.mood.z > 0.5 ? cheersHome : cheersAway) ? style.mood.y : 0.0;
  float t = style.mood.w > 0.5 ? 0.0 : frame.eye.w;
  float seed = f.alongSeed.w;

  vec3 along = normalize(f.alongSeed.xyz);
  vec3 outDir = normalize(cross(along, vec3(0.0, 0.0, 1.0)));
  vec3 base = f.baseMeta.xyz;
  float poleH = 1.65 + cheer * 0.35;
  float tilt = sin(t * (2.6 + cheer * 4.0) + phase * 0.45) * (0.14 + cheer * 0.18);
  vec3 poleTop = base + vec3(0.0, 0.0, poleH) + along * (tilt * poleH);

  int vi = gl_VertexIndex;
  if (vi < 6)  // Slender flag pole
  {
    const vec2 Q[6] = vec2[](vec2(-1,0), vec2(1,0), vec2(1,1), vec2(-1,0), vec2(1,1), vec2(-1,1));
    vec2 q = Q[vi];
    world = mix(base, poleTop, q.y) + outDir * (q.x * 0.025);
    normal = outDir;
    uv = vec2(-1.0, q.y);
    colA = vec4(0.14, 0.13, 0.12, 1.0);
    colB = colA;
    gl_Position = frame.viewProjection * vec4(world, 1.0);
    return;
  }

  // Subdivided 6-segment waving cloth banner (36 verts = 6 quads).
  int ci = vi - 6;
  int seg = ci / 6;
  int corner = ci % 6;
  const ivec2 CQ[6] = ivec2[](ivec2(0,0), ivec2(1,0), ivec2(1,1), ivec2(0,0), ivec2(1,1), ivec2(0,1));
  float u = float(seg + CQ[corner].x) / 6.0;
  float v = float(CQ[corner].y);

  float clothLen = 0.92;
  float clothH = 0.56;
  float wave = sin(t * (4.2 + cheer * 4.5) - u * 5.2 + seed * 6.28) * (0.16 + cheer * 0.12) * u;
  vec3 clothTop = poleTop + along * (u * clothLen) + outDir * wave - vec3(0.0, 0.0, u * 0.12);
  world = clothTop - vec3(0.0, 0.0, (1.0 - v) * clothH);
  float dw = cos(t * (4.2 + cheer * 4.5) - u * 5.2 + seed * 6.28) * 0.6 * u;
  normal = normalize(outDir - along * dw);
  uv = vec2(u, v);
  colA = f.primary;
  colB = f.secondary;
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
