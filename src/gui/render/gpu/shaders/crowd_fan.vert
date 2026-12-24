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

// The part of each picture of the sheet with someone in it.
struct Outline
{
  vec4 box;  // left, bottom, right, top (0..1 of the picture)
  vec4 cut;  // corners cut off: bottom left, bottom right, top right, top left
};

layout(set = 0, binding = 1, std430) readonly buffer Outlines
{
  Outline outlines[];
};

layout(set = 1, binding = 1, std140) uniform CrowdStyle
{
  vec4 mood;
  vec4 shape;
  vec4 homeShirt;
  vec4 homeTrim;
  vec4 awayShirt;
  vec4 awayTrim;
  vec4 sheet;
  vec4 place;
} style;

layout(location = 0) out vec3 world;
layout(location = 1) out vec2 uv;
layout(location = 2) out vec2 local;
layout(location = 3) flat out vec4 bodyCol;
layout(location = 4) flat out vec4 headCol;
layout(location = 5) flat out vec4 fanState;  // x flags, y rowAo, z person, w holds a scarf up
layout(location = 6) flat out vec4 facing;    // xy to the right on screen, z -1 mirrored

// Rows of the sheet (scripts/build_match_crowd.py).
const float SIT_LEAN = 1.0;
const float STAND = 3.0;
const float CLAP_OPEN = 4.0;
const float CLAP_SHUT = 5.0;
const float ARMS_UP = 6.0;
const float SCARF_UP = 7.0;
const float FIST = 8.0;
const float HANDS_ON_HEAD = 9.0;

const int FAN_OF[18] = int[](0, 1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 5, 0, 5, 6, 0, 6, 7);

void main()
{
  Spectator fan = fans[gl_InstanceIndex];
  float phase = mod(fan.posMeta.w, 16.0);
  uint flags = uint(floor(fan.posMeta.w / 16.0 + 0.1));
  float seed = fan.body.a;
  float seed2 = fan.head.a;
  float nerve = fract(seed * 17.31 + seed2 * 5.17);
  float t = style.mood.w > 0.5 ? 0.0 : frame.eye.w;

  bool cheersHome = (flags & 4u) != 0u;
  bool cheersAway = (flags & 8u) != 0u;
  bool isTeam = (flags & 3u) != 0u;
  bool hasScarf = (flags & 16u) != 0u;
  bool celebrates = style.mood.z > 0.5 ? cheersHome : cheersAway;
  float cheer = celebrates ? style.mood.y : 0.0;
  float dismay = !celebrates && (cheersHome || cheersAway) ? style.mood.y : 0.0;
  float excited = max(cheer, style.mood.x * ((cheersHome || cheersAway) ? 0.9 : 0.5));

  // Everyone changes how they sit now and then, and gets up in their own time.
  float turn = floor(t / (9.0 + 14.0 * seed) + seed2 * 7.0);
  float mind = hash12(vec2(seed * 531.0 + turn, seed2 * 217.0));
  float pose = mind < 0.45 ? 0.0 : (mind < 0.68 ? SIT_LEAN : 2.0);
  float lift = 0.0;
  float upAt = 0.10 + 0.62 * nerve;
  bool stands = excited > upAt || nerve < 0.025;
  if (stands)
  {
    float up = nerve < 0.025 ? 1.0 : smoothstep(upAt, upAt + 0.12, excited);
    pose = STAND;
    if (cheer > 0.15)
    {
      float how = hash12(vec2(seed2 * 713.0, seed * 91.0 + floor(t / 2.6 + seed * 3.0)));
      bool beat = fract(t * (2.7 + seed * 0.9) + seed2) < 0.45;
      pose = how < 0.36 ? (beat ? CLAP_SHUT : CLAP_OPEN) : (how < 0.72 ? ARMS_UP : FIST);
      if (hasScarf && isTeam && nerve < 0.75) pose = SCARF_UP;
      lift += cheer * style.shape.w * abs(sin(t * (6.2 + seed * 1.8) + phase * 0.61)) * step(0.35, how);
    }
    else if (mind > 0.80)
    {
      pose = mind > 0.92 ? ARMS_UP : CLAP_SHUT;
    }
    lift -= 0.42 * (1.0 - up);
  }
  else if (dismay > 0.2 + 0.6 * seed && seed2 < 0.38)
  {
    pose = HANDS_ON_HEAD;
  }

  // Which side of them is seen. The far side is the near one mirrored.
  vec3 base = fan.posMeta.xyz + vec3(0.0, 0.0, lift);
  vec2 toEye = normalize(frame.eye.xy - base.xy + vec2(1e-4));
  vec2 ahead = normalize(fan.normalAo.xy + vec2(1e-5));
  float glance = (seed2 - 0.5) * 0.5;
  ahead = vec2(ahead.x * cos(glance) - ahead.y * sin(glance), ahead.x * sin(glance) + ahead.y * cos(glance));
  float off = degrees(atan(toEye.x * ahead.y - toEye.y * ahead.x, dot(toEye, ahead)));
  float mirrored = off < 0.0 ? -1.0 : 1.0;
  float side = min(floor(abs(off) / style.place.w + 0.5), style.sheet.z - 1.0);

  float person = floor(fract(seed * 7.77 + seed2 * 3.33) * style.sheet.x);
  float column = person * style.sheet.z + side;
  Outline outline = outlines[int(pose * style.sheet.x * style.sheet.z + column)];

  vec4 b = outline.box;
  // The wall in front of the first row hides their shins.
  if (fan.normalAo.w < 0.0) b.y = max(b.y, 0.128);
  vec4 c = outline.cut;
  float wide = style.place.x / style.place.y;  // a cut is as wide as it is tall
  vec2 corner[8] = vec2[](
      vec2(b.x + c.x / wide, b.y), vec2(b.z - c.y / wide, b.y), vec2(b.z, b.y + c.y), vec2(b.z, b.w - c.z),
      vec2(b.z - c.z / wide, b.w), vec2(b.x + c.w / wide, b.w), vec2(b.x, b.w - c.w), vec2(b.x, b.y + c.x));
  local = corner[FAN_OF[gl_VertexIndex]];

  float size = style.shape.y * (0.93 + 0.12 * seed);
  vec2 q = vec2((local.x - 0.5) * mirrored * style.place.x * (0.96 + 0.10 * seed2),
                local.y * style.place.y - style.place.z) * size;
  q.x += sin(t * (0.7 + seed * 0.5) + phase * 0.39) * style.shape.z * max(q.y, 0.0);
  vec2 right = vec2(-toEye.y, toEye.x);
  world = base + vec3(right * q.x, q.y);

  uv = vec2((column + local.x) / (style.sheet.x * style.sheet.z), (pose + 1.0 - local.y) / style.sheet.y);
  bodyCol = fan.body;
  headCol = fan.head;
  fanState = vec4(float(flags), abs(fan.normalAo.w), person, pose == SCARF_UP ? 1.0 : 0.0);
  facing = vec4(right, mirrored, 0.0);
  gl_Position = frame.viewProjection * vec4(world, 1.0);
  // Knees reach over the step in front, which the flat picture would sink into.
  vec4 nearer = frame.viewProjection * vec4(world + normalize(frame.eye.xyz - world) * 0.42, 1.0);
  gl_Position.z = nearer.z / nearer.w * gl_Position.w;
}
