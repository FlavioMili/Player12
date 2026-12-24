#version 450
// How far this spot moved across the screen since the last picture (uv).
layout(location = 0) in vec3 seenNow;
layout(location = 1) in vec3 seenBefore;
layout(location = 0) out vec4 outColor;

void main()
{
  vec2 now = seenNow.xy / seenNow.z;
  vec2 before = seenBefore.xy / max(seenBefore.z, 1e-3);
  outColor = vec4((now - before) * vec2(0.5, -0.5), 0.0, 1.0);
}
