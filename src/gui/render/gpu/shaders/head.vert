#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "head_shape.glsl"

layout(set = 1, binding = 1, std140) uniform Heads
{
  vec4 skinMean[3];
  vec4 sheet;  // z corners, w people
} heads;

layout(location = 0) out vec3 world;
layout(location = 1) out vec3 normal;
layout(location = 2) out vec3 bindPos;     // metres from the centre of the head
layout(location = 3) out vec3 bindNormal;
layout(location = 4) out vec3 uvBeard;
layout(location = 5) flat out ivec4 what;  // kind, tile, skin photo, hair style
layout(location = 6) flat out vec4 skin;   // rgb, wears a beard
layout(location = 7) flat out vec4 hair;   // rgb, seed
layout(location = 8) flat out vec4 life;   // gaze, blood in the face, mood

void main()
{
  FigureInstance f = figures[gl_InstanceIndex];
  int corners = int(heads.sheet.z + 0.5);
  bindPos = headCorner(f, corners, int(heads.sheet.w + 0.5));
  bindNormal = headNormal(f, corners);
  world = headWorld(f, bindPos);
  float share = float(inInfo.z) / 255.0;
  normal = normalize(mix(applyBoneDir(f.bones[1], bindNormal), applyBoneDir(f.bones[2], bindNormal), share));
  uvBeard = vec3(inUv, float(inInfo.y) / 255.0);
  what = ivec4(inInfo.x, inInfo.w, int(f.mood.y + 0.5), int(f.socks.a + 0.5));
  skin = f.skin;
  hair = f.hair;
  life = vec4(f.face.xy, f.face.w, f.mood.x);
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
