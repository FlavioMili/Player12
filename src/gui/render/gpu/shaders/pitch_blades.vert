#version 450
#define VERTEX
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

// Real blades of grass around the point a close camera looks at. Each cell of
// a grid fixed to the ground grows one, so nothing swims as the camera moves;
// pitch.frag colours them exactly like the turf they stand on.
layout(set = 1, binding = 1, std140) uniform Blades
{
  vec4 patch_;  // xy centre, z radius, w cell size
  vec4 shape;   // x blades per side, y height, z width, w reach from the eye
} blades;

layout(location = 0) out vec3 world;

void main()
{
  int side = int(blades.shape.x);
  int blade = gl_VertexIndex / 3;
  int corner = gl_VertexIndex % 3;
  float cell = blades.patch_.w;
  vec2 at = floor(blades.patch_.xy / cell) + vec2(blade % side, blade / side) - float(side / 2);
  float a = hash12(at);
  float b = hash12(at + 71.3);
  float c = hash12(at + 193.7);
  vec2 root = (at + vec2(a, b)) * cell;

  float near = 1.0 - smoothstep(0.70, 1.0, length(root - blades.patch_.xy) / blades.patch_.z);
  near *= 1.0 - smoothstep(0.60, 1.0, length(vec3(root, 0.0) - frame.eye.xyz) / blades.shape.w);
  bool onTurf = root.x > -4.6 && root.x < 109.6 && root.y > -4.4 && root.y < 72.4;
  float height = onTurf ? blades.shape.y * (0.55 + 0.75 * c) * near : 0.0;

  float turn = a * 6.2831853;
  // Face the camera at least partly, or half the blades are edge-on lines.
  vec2 across = normalize(vec2(cos(turn), sin(turn)) +
                          normalize(vec2(root.y - frame.eye.y, frame.eye.x - root.x) + 1e-4));
  vec2 lean = vec2(cos(turn * 3.0), sin(turn * 3.0)) * (0.25 + 0.55 * b) * height;
  world = vec3(root, 0.0);
  if (corner == 2)
    world += vec3(lean, height);
  else
    world.xy += across * (blades.shape.z * near * (corner == 0 ? -0.5 : 0.5));
  gl_Position = frame.viewProjection * vec4(world, 1.0);
}
