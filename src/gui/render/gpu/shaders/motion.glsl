// How far a spot of a player or the ball moved since the last picture.
#ifdef VERTEX
layout(set = 1, binding = 1, std140, row_major) uniform Steps
{
  mat4 now;     // world to this picture, without its shift
  mat4 before;  // and to the last one
  vec4 sheet;   // z corners, w people of the detailed heads
} steps;
layout(location = 0) out vec3 seenNow;
layout(location = 1) out vec3 seenBefore;

// Same place as in the picture; a hair nearer, to win against itself.
void placeMotion(vec3 world, vec3 old)
{
  seenNow = (steps.now * vec4(world, 1.0)).xyw;
  seenBefore = (steps.before * vec4(old, 1.0)).xyw;
  gl_Position = frame.viewProjection * vec4(world, 1.0);
  gl_Position.z -= 2e-6 * gl_Position.w;
}
#else
layout(location = 0) in vec3 seenNow;
layout(location = 1) in vec3 seenBefore;

// Across the screen, in uv.
vec4 wayMoved()
{
  vec2 now = seenNow.xy / seenNow.z;
  vec2 before = seenBefore.xy / max(seenBefore.z, 1e-3);
  return vec4((now - before) * vec2(0.5, -0.5), 0.0, 1.0);
}
#endif
