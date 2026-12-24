#version 450

layout(location = 0) in vec2 uv;
layout(location = 1) in float strength;
layout(location = 0) out vec4 outColor;

void main()
{
  float r2 = dot(uv, uv);
  if (r2 >= 1.0) discard;
  float alpha = exp(-r2 * 3.4) * (1.0 - r2) * strength;
  outColor = vec4(0.0, 0.0, 0.0, alpha);
}
