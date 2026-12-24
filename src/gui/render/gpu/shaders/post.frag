#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"

layout(set = 2, binding = 0) uniform sampler2D picture;
layout(set = 2, binding = 1) uniform sampler2D bloomTex;

layout(set = 3, binding = 1, std140) uniform PostStyle
{
  vec4 exposure;    // x dayExp, y nightExp, z thresh, w knee
  vec4 look;        // x dayBloom, y nightBloom, z vignette, w saturation
  vec4 lens;        // x focusDist, y dofStrength, z contrast, w sharpen
  vec4 dayGrade;
  vec4 nightGrade;
  vec4 display;     // x highlight headroom, y linear output
} style;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;

vec3 acesFilmic(vec3 x)
{
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main()
{
  vec3 center = unpackLight(texture(picture, uv).rgb);
  vec3 hdr = any(isnan(center)) || any(isinf(center)) ? vec3(0.0) : max(center, vec3(0.0));
  vec2 px = frame.viewport.zw;

  if (style.lens.w > 0.001)
  {
    // Tack-sharp isotropic broadcast clarity using 2 bilinear half-texel taps
    // across all camera distances (eliminates ghosting & 12-tap DoF cost).
    vec3 before = unpackLight(texture(picture, uv - px * 0.5).rgb);
    vec3 after = unpackLight(texture(picture, uv + px * 0.5).rgb);
    vec3 sharp = hdr + (hdr - 0.5 * (before + after)) * (style.lens.w * 1.35);
    // Never beyond the neighbourhood: overshoot turns small bright faces into
    // white specks with dark, coloured rims.
    hdr = clamp(sharp, min(hdr, min(before, after)), max(hdr, max(before, after)));
  }

  float day = clamp(frame.params.x, 0.0, 1.0);
  float sunset = clamp(frame.weather.x, 0.0, 1.0);
  float snow = clamp(frame.weather.y, 0.0, 1.0);
  float lightning = clamp(frame.weather.z, 0.0, 1.0);
  float overcast = clamp(frame.weather.w, 0.0, 1.0);

  float bloomAmt = mix(style.look.y, style.look.x, day);
  bloomAmt = mix(bloomAmt, 0.21, sunset * 0.80);
  bloomAmt += lightning * 0.14;
  hdr += texture(bloomTex, uv).rgb * bloomAmt;

  // Broadcast exposure & atmospheric time-of-day / weather colour grading.
  float expScale = mix(style.exposure.y, style.exposure.x, day);
  expScale = mix(expScale, 1.02, sunset * 0.75);
  expScale *= (1.0 - snow * 0.14);
  expScale *= (1.0 + lightning * 0.10);

  vec3 grade = mix(style.nightGrade.rgb, style.dayGrade.rgb, day);
  grade = mix(grade, vec3(1.03, 0.99, 0.95), sunset * 0.70);
  grade = mix(grade, vec3(0.94, 0.98, 1.06), overcast * 0.45 * (1.0 - sunset));
  grade = mix(grade, vec3(0.95, 0.99, 1.06), snow * 0.55 * (1.0 - sunset));
  grade = mix(grade, vec3(0.94, 0.98, 1.10), lightning * 0.35);
  vec3 x = hdr * expScale * grade;

  // Filmic tone mapping.
  vec3 mapped = acesFilmic(x);

  // Subtle saturation.
  float luma = dot(mapped, vec3(0.2126, 0.7152, 0.0722));
  float sat = style.look.w * mix(1.0, 1.08, sunset) * mix(1.0, 0.92, overcast * 0.65);
  mapped = mix(vec3(luma), mapped, sat);
  mapped = clamp(mapped, 0.0, 1.0);

  // Subtle TV broadcast lens edge vignette.
  vec2 centered = uv * 2.0 - 1.0;
  float vig = 1.0 - dot(centered * vec2(0.85, 1.0), centered * vec2(0.85, 1.0)) * style.look.z;
  mapped *= clamp(vig, 0.78, 1.0);

  // sRGB conversion + 1-LSB dithering to eliminate banding in twilight skies.
  vec3 srgb = pow(max(mapped, vec3(0.0)), vec3(1.0 / 2.2));
  // Contrast is an S-curve on the encoded signal: it keeps black, mid-grey and
  // white in place, so dark turf and shadows keep all three channels.
  srgb = mix(srgb, srgb * srgb * (3.0 - 2.0 * srgb), style.lens.z);
  float dither = (hash12(gl_FragCoord.xy) - 0.5) / 255.0;
  srgb = clamp(srgb + dither, 0.0, 1.0);
  if (style.display.x > 1.001)
  {
    // On an HDR screen light beyond paper white (floodlights, sun on white
    // cloth, the ball) keeps getting brighter instead of flattening out.
    float over = max(dot(x, vec3(0.2126, 0.7152, 0.0722)) - 0.75, 0.0);
    float gain = 1.0 + (style.display.x - 1.0) * (over / (over + 1.5));
    srgb *= pow(gain, 1.0 / 2.2);
  }
  outColor = vec4(srgb, 1.0);
}
