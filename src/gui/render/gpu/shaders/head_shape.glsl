// The shared mesh of the detailed heads in one man's shape and expression.
#include "figure_data.glsl"

// Eight bytes a corner: every person, then the four expressions as offsets.
layout(set = 0, binding = 1, std430) readonly buffer Shapes { uvec2 shapes[]; };

layout(location = 0) in vec2 inUv;
layout(location = 1) in uvec4 inInfo;  // kind, beard, share of the head bone, tile (skin: share of the photo)

const float UNIT = 1.0 / 100000.0;
const vec3 HEAD_CENTRE = vec3(0.0, 0.0, 1.69);

int low16(uint v) { return int(v << 16) >> 16; }
int high16(uint v) { return int(v) >> 16; }

vec3 cornerAt(int man, int corners)
{
  uvec2 raw = shapes[man * corners + gl_VertexIndex];
  return vec3(low16(raw.x), high16(raw.x), low16(raw.y)) * UNIT;
}

// Bind pose, metres from the centre of the head.
vec3 headCorner(FigureInstance f, int corners, int people)
{
  vec3 p = cornerAt(int(f.hands.a + 0.5), corners);
  if (f.face.z > 0.001) p += cornerAt(people, corners) * f.face.z;
  float joy = f.mood.x;
  float open = f.face.w * (1.0 - 0.8 * max(joy, 0.0));
  if (open > 0.001) p += cornerAt(people + 1, corners) * open;
  if (joy > 0.001) p += cornerAt(people + 2, corners) * joy;
  if (joy < -0.001) p -= cornerAt(people + 3, corners) * joy;
  return p;
}

vec3 headNormal(FigureInstance f, int corners)
{
  uint raw = shapes[int(f.hands.a + 0.5) * corners + gl_VertexIndex].y >> 16;
  vec2 o = vec2(int(raw << 24) >> 24, int(raw << 16) >> 24) / 127.0;
  vec3 n = vec3(o, 1.0 - abs(o.x) - abs(o.y));
  if (n.z < 0.0) n.xy = (1.0 - abs(n.yx)) * vec2(o.x >= 0.0 ? 1.0 : -1.0, o.y >= 0.0 ? 1.0 : -1.0);
  return normalize(n);
}

vec3 headWorld(FigureInstance f, vec3 p)
{
  float share = float(inInfo.z) / 255.0;
  vec3 bind = p + HEAD_CENTRE;
  return mix(applyBonePos(f.bones[1], bind), applyBonePos(f.bones[2], bind), share);
}
