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
} style;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;

vec3 acesFilmic(vec3 x)
{
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main()
{
  vec4 center = texture(picture, uv);
  vec3 hdr = any(isnan(center.rgb)) || any(isinf(center.rgb)) ? vec3(0.0) : max(center.rgb, vec3(0.0));
  float depth = center.a;
  vec2 px = frame.viewport.zw;

  // Creamy broadcast telephoto depth-of-field on close-up replay cameras.
  float dof = style.lens.y;
  if (dof > 0.01)
  {
    float coc = clamp(abs(depth - style.lens.x) / max(style.lens.x * 0.85, 5.0), 0.0, 1.0) * dof;
    if (coc > 0.03)
    {
      float r = coc * 5.6;
      const vec2 OFF[12] = vec2[](
          vec2(1.0, 0.0), vec2(-1.0, 0.0), vec2(0.0, 1.0), vec2(0.0, -1.0),
          vec2(0.707, 0.707), vec2(-0.707, 0.707), vec2(0.707, -0.707), vec2(-0.707, -0.707),
          vec2(0.5, 0.0), vec2(-0.5, 0.0), vec2(0.0, 0.5), vec2(0.0, -0.5));
      vec3 acc = hdr;
      float wSum = 1.0;
      for (int i = 0; i < 12; ++i)
      {
        vec4 tap = texture(picture, uv + OFF[i] * px * r);
        vec3 tapRgb = any(isnan(tap.rgb)) || any(isinf(tap.rgb)) ? hdr : max(tap.rgb, vec3(0.0));
        float w = tap.a >= depth - 2.0 ? 1.0 : 0.20;
        acc += tapRgb * w;
        wSum += w;
      }
      hdr = acc / wSum;
    }
  }
  else if (style.lens.w > 0.001)
  {
    // Subtle broadcast clarity on wide camera views.
    vec3 blur = 0.25 * (
        texture(picture, uv + vec2(px.x, 0.0)).rgb +
        texture(picture, uv - vec2(px.x, 0.0)).rgb +
        texture(picture, uv + vec2(0.0, px.y)).rgb +
        texture(picture, uv - vec2(0.0, px.y)).rgb);
    hdr = max(vec3(0.0), hdr + (hdr - blur) * style.lens.w);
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
  grade = mix(grade, vec3(1.07, 0.96, 0.86), sunset * 0.75);
  grade = mix(grade, vec3(0.94, 0.98, 1.06), overcast * 0.45 * (1.0 - sunset));
  grade = mix(grade, vec3(0.95, 0.99, 1.06), snow * 0.55 * (1.0 - sunset));
  grade = mix(grade, vec3(0.94, 0.98, 1.10), lightning * 0.35);
  vec3 x = hdr * expScale * grade;

  // Filmic tone mapping.
  vec3 mapped = acesFilmic(x);

  // Subtle saturation & gentle broadcast contrast.
  float luma = dot(mapped, vec3(0.2126, 0.7152, 0.0722));
  float sat = style.look.w * mix(1.0, 1.08, sunset) * mix(1.0, 0.92, overcast * 0.65);
  mapped = mix(vec3(luma), mapped, sat);
  mapped = clamp((mapped - 0.5) * style.lens.z + 0.5, 0.0, 1.0);

  // Subtle TV broadcast lens edge vignette.
  vec2 centered = uv * 2.0 - 1.0;
  float vig = 1.0 - dot(centered * vec2(0.85, 1.0), centered * vec2(0.85, 1.0)) * style.look.z;
  mapped *= clamp(vig, 0.78, 1.0);

  // sRGB conversion + 1-LSB dithering to eliminate banding in twilight skies.
  vec3 srgb = pow(max(mapped, vec3(0.0)), vec3(1.0 / 2.2));
  float dither = (hash12(gl_FragCoord.xy) - 0.5) / 255.0;
  outColor = vec4(clamp(srgb + dither, 0.0, 1.0), 1.0);
}
