#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

// Fast approximate anti-aliasing of the finished picture. MSAA only smooths
// triangle edges; this also catches edges painted by shaders (crowd, kits,
// boards, shadows).
layout(set = 2, binding = 0) uniform sampler2D picture;

layout(set = 3, binding = 1, std140) uniform Display
{
  vec4 display;  // x highlight headroom, y linear output
} screen;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;

const float MIN_CONTRAST = 0.031;
const float RELATIVE_CONTRAST = 0.110;
const float TURF_CONTRAST = 0.38;
const float SUBPIXEL = 0.60;
const int STEPS = 8;
const float STRIDE[STEPS] = float[](1.0, 1.0, 1.5, 2.0, 2.0, 2.0, 4.0, 8.0);

float lumaOf(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
float lumaAt(vec2 at) { return lumaOf(textureLod(picture, at, 0.0).rgb); }

vec4 shown(vec3 c)
{
  if (screen.display.y > 0.5)
  {
    // The exact sRGB curve, so shadows match the normal picture.
    c = max(c, vec3(0.0));
    c = mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
  }
  return vec4(c, 1.0);
}

void main()
{
  vec2 px = frame.viewport.zw;
  vec3 centre = textureLod(picture, uv, 0.0).rgb;
  float m = lumaOf(centre);
  float n = lumaAt(uv + vec2(0.0, -px.y));
  float s = lumaAt(uv + vec2(0.0, px.y));
  float w = lumaAt(uv + vec2(-px.x, 0.0));
  float e = lumaAt(uv + vec2(px.x, 0.0));
  float high = max(m, max(max(n, s), max(w, e)));
  float low = min(m, min(min(n, s), min(w, e)));
  float range = high - low;
  // Turf is meant to be rough: only real edges on it (lines, players) count.
  bool turf = centre.g > centre.r * 1.12 && centre.g > centre.b * 1.35;
  if (range < max(MIN_CONTRAST, high * (turf ? TURF_CONTRAST : RELATIVE_CONTRAST)))
  {
    outColor = shown(centre);
    return;
  }

  float nw = lumaAt(uv + vec2(-px.x, -px.y));
  float ne = lumaAt(uv + vec2(px.x, -px.y));
  float sw = lumaAt(uv + vec2(-px.x, px.y));
  float se = lumaAt(uv + vec2(px.x, px.y));

  // Isolated pixels (fine detail smaller than the grid) blend with their
  // neighbourhood.
  float mean = (2.0 * (n + s + w + e) + nw + ne + sw + se) / 12.0;
  float lone = smoothstep(0.0, 1.0, clamp(abs(mean - m) / range, 0.0, 1.0));
  float subpixel = lone * lone * SUBPIXEL;

  float alongX = abs(nw + sw - 2.0 * w) + 2.0 * abs(n + s - 2.0 * m) + abs(ne + se - 2.0 * e);
  float alongY = abs(nw + ne - 2.0 * n) + 2.0 * abs(w + e - 2.0 * m) + abs(sw + se - 2.0 * s);
  bool horizontal = alongX >= alongY;

  float before = horizontal ? n : w;
  float after = horizontal ? s : e;
  float slopeBefore = abs(before - m);
  float slopeAfter = abs(after - m);
  bool towardsBefore = slopeBefore >= slopeAfter;
  float slope = 0.25 * max(slopeBefore, slopeAfter);
  float edge = 0.5 * ((towardsBefore ? before : after) + m);
  vec2 across = horizontal ? vec2(0.0, px.y) : vec2(px.x, 0.0);
  if (towardsBefore) across = -across;
  vec2 along = horizontal ? vec2(px.x, 0.0) : vec2(0.0, px.y);

  // Walk both ways along the edge to find where the staircase steps.
  vec2 start = uv + across * 0.5;
  vec2 left = start;
  vec2 right = start;
  float endLeft = 0.0;
  float endRight = 0.0;
  bool doneLeft = false;
  bool doneRight = false;
  for (int i = 0; i < STEPS && !(doneLeft && doneRight); ++i)
  {
    if (!doneLeft)
    {
      left -= along * STRIDE[i];
      endLeft = lumaAt(left) - edge;
      doneLeft = abs(endLeft) >= slope;
    }
    if (!doneRight)
    {
      right += along * STRIDE[i];
      endRight = lumaAt(right) - edge;
      doneRight = abs(endRight) >= slope;
    }
  }
  float toLeft = horizontal ? uv.x - left.x : uv.y - left.y;
  float toRight = horizontal ? right.x - uv.x : right.y - uv.y;
  float nearest = min(toLeft, toRight);
  float endNear = toLeft < toRight ? endLeft : endRight;
  bool crosses = (endNear < 0.0) != (m - edge < 0.0);
  float shift = crosses ? 0.5 - nearest / (toLeft + toRight) : 0.0;

  outColor = shown(textureLod(picture, uv + across * max(shift, subpixel), 0.0).rgb);
}
