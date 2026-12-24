#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

// Builds the full picture over several frames. Each frame draws fewer pixels,
// a fraction of a pixel beside the last ones; here every pixel of the screen
// looks up where its spot was a frame ago and adds what is new.
layout(set = 2, binding = 0) uniform sampler2D picture;  // this frame, small
layout(set = 2, binding = 1) uniform sampler2D travel;   // see post_travel.frag
layout(set = 2, binding = 2) uniform sampler2D history;  // all before, full size

layout(set = 3, binding = 1, std140, row_major) uniform Temporal
{
  mat4 before;      // world to the last picture
  vec4 jitter;      // xy offset of this frame in its pixels, z 1 start afresh
  vec4 shown;       // full size and its inverse
  vec4 display;     // x highlight headroom, y linear output, z crispness
} temporal;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;   // the picture so far
layout(location = 1) out vec4 outScreen;  // the same crisped for the screen

void show(vec3 c)
{
  c += (hash12(gl_FragCoord.xy) - 0.5) / 255.0;
  if (temporal.display.y > 0.5)
  {
    c = max(c, vec3(0.0));
    c = mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
  }
  outScreen = vec4(c, 1.0);
}

// Smooth (Catmull-Rom) reading of the history in five taps.
// Alpha is that of the middle tap. Also what lies around it, and the least and
// the most of that.
vec4 smoothHistory(vec2 at, out vec3 around, out vec3 low, out vec3 high)
{
  vec2 p = at * temporal.shown.xy;
  vec2 centre = floor(p - 0.5) + 0.5;
  vec2 f = p - centre;
  vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f));
  vec2 w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
  vec2 w2 = f * (0.5 + f * (2.0 - 1.5 * f));
  vec2 w3 = f * f * (-0.5 + 0.5 * f);
  vec2 w12 = w1 + w2;
  vec2 t0 = (centre - 1.0) * temporal.shown.zw;
  vec2 t3 = (centre + 2.0) * temporal.shown.zw;
  vec2 t12 = (centre + w2 / w12) * temporal.shown.zw;
  float a = w12.x * w0.y;
  float b = w0.x * w12.y;
  float c = w12.x * w12.y;
  float d = w3.x * w12.y;
  float e = w12.x * w3.y;
  vec4 middle = textureLod(history, t12, 0.0);
  vec3 north = textureLod(history, vec2(t12.x, t0.y), 0.0).rgb;
  vec3 west = textureLod(history, vec2(t0.x, t12.y), 0.0).rgb;
  vec3 east = textureLod(history, vec2(t3.x, t12.y), 0.0).rgb;
  vec3 south = textureLod(history, vec2(t12.x, t3.y), 0.0).rgb;
  vec3 sum = north * a + west * b + middle.rgb * c + east * d + south * e;
  around = 0.25 * (north + west + east + south);
  low = min(min(north, south), min(west, east));
  high = max(max(north, south), max(west, east));
  return vec4(max(sum / (a + b + c + d + e), vec3(0.0)), middle.a);
}

const ivec2 CROSS[5] = ivec2[](ivec2(0, 0), ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1));

void main()
{
  vec2 size = frame.viewport.xy;
  ivec2 top = ivec2(size) - 1;
  // Where this pixel lies among the ones drawn now.
  vec2 at = uv * size + temporal.jitter.xy;
  ivec2 mid = ivec2(floor(at));
  vec2 inside = at - vec2(mid) - 0.5;

  vec3 sum = vec3(0.0);
  vec3 mean = vec3(0.0);
  vec3 square = vec3(0.0);
  float total = 0.0;
  float sure = 0.0;
  for (int i = 0; i < 5; ++i)
  {
    vec3 c = texelFetch(picture, clamp(mid + CROSS[i], ivec2(0), top), 0).rgb;
    vec2 d = vec2(CROSS[i]) - inside;
    float w = exp(-2.3 * dot(d, d));
    if (i == 0) sure = w;
    sum += c * w;
    total += w;
    mean += c;
    square += c * c;
  }
  vec3 now = sum / total;
  vec4 way = texelFetch(travel, clamp(mid, ivec2(0), top), 0);
  float moving = way.z;
  vec2 from = uv - way.xy;
  if (temporal.jitter.z > 0.5 || way.w < 0.5 || any(lessThan(from, vec2(0.0))) ||
      any(greaterThan(from, vec2(1.0))))
  {
    outColor = vec4(now, moving);
    show(now);
    return;
  }

  // Alpha remembers who covered a pixel: grass a player has just left has no
  // past worth keeping.
  vec3 around;
  vec3 low;
  vec3 high;
  vec4 past = smoothHistory(from, around, low, high);
  if (past.a > 0.5 && moving < 0.5)
  {
    outColor = vec4(now, moving);
    show(now);
    return;
  }

  // What was hidden or has changed shows as a colour nothing here has.
  vec3 kept = past.rgb;
  mean *= 0.2;
  vec3 spread = sqrt(max(square * 0.2 - mean * mean, vec3(0.0)));
  vec3 room = spread * mix(1.75, 1.15, moving) + 0.004;
  vec3 off = kept - mean;
  vec3 units = abs(off) / room;
  float most = max(units.r, max(units.g, units.b));
  if (most > 1.0) kept = mean + off / most;

  // A sample that falls right on this pixel counts for more.
  float share = mix(0.045, 0.13, sure);
  // The quicker it moves, the sooner the past is wrong about it.
  float pace = clamp(length(way.xy * temporal.shown.xy) / 6.0, 0.0, 1.0);
  share = mix(share, max(share, mix(0.07, 0.16, pace)), moving);
  vec3 result = mix(kept, now, share);
  outColor = vec4(result, moving);
  // Never beyond what lies around: no halos, no sparkling specks. Lashes and
  // hair of the players would sparkle all the same.
  float crispness = temporal.display.z * (moving > 0.5 ? 0.35 : 1.0);
  show(clamp(result + (result - around) * crispness, min(low, result), max(high, result)));
}
