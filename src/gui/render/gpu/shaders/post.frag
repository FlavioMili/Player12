#version 450
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 color;
layout(set = 2, binding = 0) uniform sampler2D picture;
void main()
{
  vec3 x = texture(picture, uv).rgb;
  x = clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
  color = vec4(pow(x, vec3(1.0 / 2.2)), 1.0);
}
