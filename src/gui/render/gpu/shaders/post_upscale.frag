#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

// Enlarges the finished picture to the screen. Each pixel is rebuilt from its
// twelve nearest neighbours with a filter that is narrow across edges and long
// along them, so outlines stay crisp and free of steps.
layout(set = 2, binding = 0) uniform sampler2D picture;

layout(set = 3, binding = 1, std140) uniform Display
{
  vec4 display;  // x highlight headroom, y linear output
} screen;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;

float lumaOf(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }

vec4 shown(vec3 c)
{
  if (screen.display.y > 0.5)
  {
    c = max(c, vec3(0.0));
    c = mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
  }
  return vec4(c, 1.0);
}

// The cross round the 2x2 block the pixel falls into.
const ivec2 TAPS[12] = ivec2[](
    ivec2(0, 0), ivec2(1, 0), ivec2(0, 1), ivec2(1, 1),
    ivec2(0, -1), ivec2(1, -1), ivec2(-1, 0), ivec2(2, 0),
    ivec2(-1, 1), ivec2(2, 1), ivec2(0, 2), ivec2(1, 2));

void main()
{
  vec2 at = uv * frame.viewport.xy - 0.5;
  ivec2 base = ivec2(floor(at));
  vec2 f = at - vec2(base);
  ivec2 top = ivec2(frame.viewport.xy) - 1;

  vec3 c[12];
  float l[12];
  for (int i = 0; i < 4; ++i)
  {
    c[i] = texelFetch(picture, clamp(base + TAPS[i], ivec2(0), top), 0).rgb;
    l[i] = lumaOf(c[i]);
  }
  vec3 low = min(min(c[0], c[1]), min(c[2], c[3]));
  vec3 high = max(max(c[0], c[1]), max(c[2], c[3]));
  vec3 spread = high - low;
  if (max(spread.r, max(spread.g, spread.b)) < 0.012)
  {
    // Nothing to sharpen here.
    outColor = shown(mix(mix(c[0], c[1], f.x), mix(c[2], c[3], f.x), f.y));
    return;
  }
  for (int i = 4; i < 12; ++i)
  {
    c[i] = texelFetch(picture, clamp(base + TAPS[i], ivec2(0), top), 0).rgb;
    l[i] = lumaOf(c[i]);
  }

  // Slope at each of the four middle pixels, weighted by how near they are.
  vec4 near = vec4((1.0 - f.x) * (1.0 - f.y), f.x * (1.0 - f.y), (1.0 - f.x) * f.y, f.x * f.y);
  vec2 slope = near.x * vec2(l[1] - l[6], l[2] - l[4]) +
               near.y * vec2(l[7] - l[0], l[3] - l[5]) +
               near.z * vec2(l[3] - l[8], l[10] - l[0]) +
               near.w * vec2(l[9] - l[2], l[11] - l[1]);
  // Curvature tells a clean edge from texture.
  float rough = near.x * (abs(l[1] + l[6] - 2.0 * l[0]) + abs(l[2] + l[4] - 2.0 * l[0])) +
                near.y * (abs(l[7] + l[0] - 2.0 * l[1]) + abs(l[3] + l[5] - 2.0 * l[1])) +
                near.z * (abs(l[3] + l[8] - 2.0 * l[2]) + abs(l[10] + l[0] - 2.0 * l[2])) +
                near.w * (abs(l[9] + l[2] - 2.0 * l[3]) + abs(l[11] + l[1] - 2.0 * l[3]));
  float steep = length(slope);
  vec2 dir = steep > 1e-4 ? slope / steep : vec2(1.0, 0.0);
  float edge = clamp(steep / (steep + rough + 1e-3), 0.0, 1.0);
  edge = smoothstep(0.25, 0.85, edge);
  // Across the edge the filter keeps its width; along it, up to twice.
  vec2 squeeze = vec2(mix(1.0, 1.12, edge), mix(1.0, 0.52, edge));
  float lobe = mix(0.50, 0.22, edge);
  float reach = 1.0 / lobe;

  vec3 sum = vec3(0.0);
  float total = 0.0;
  for (int i = 0; i < 12; ++i)
  {
    vec2 d = vec2(TAPS[i]) - f;
    vec2 turned = vec2(dot(d, dir), dot(d, vec2(-dir.y, dir.x))) * squeeze;
    float r2 = min(dot(turned, turned), reach);
    float core = 0.4 * r2 - 1.0;
    float window = lobe * r2 - 1.0;
    float w = (1.5625 * core * core - 0.5625) * window * window;
    sum += c[i] * w;
    total += w;
  }
  // No halos beyond what the four middle pixels hold.
  outColor = shown(clamp(sum / total, low, high));
}
