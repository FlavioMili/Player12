#version 450
#extension GL_GOOGLE_include_directive : require
#include "head_surface.glsl"

const vec2 PLAIN_SKIN = vec2(0.10, 0.50);  // see build_match_heads.py

// Eyeball seen from ahead: `dir` is the way out of its centre, bind pose.
vec3 paintEye(vec3 dir)
{
  // The gaze comes as millimetres on an eyeball of 12.
  vec3 ahead = normalize(vec3(life.x / 0.012, 1.0, life.y / 0.012));
  float away = acos(clamp(dot(dir, ahead), -1.0, 1.0));
  float aa = max(fwidth(away), 0.004);
  float roll = fract(hair.a * 53.0);
  float light = dot(skin.rgb, vec3(0.3, 0.6, 0.1));
  vec3 iris = roll > 0.70 && light > 0.20 ? vec3(0.090, 0.150, 0.190)
              : (roll > 0.45 && light > 0.15 ? vec3(0.110, 0.085, 0.032)
                                             : vec3(0.060, 0.026, 0.011));
  vec3 across = dir - ahead * dot(dir, ahead);
  float spokes = valueNoise(vec2(atan(across.z, across.x) * 9.0, away * 6.0));
  iris *= (0.55 + 0.9 * spokes) * mix(1.35, 0.45, smoothstep(0.20, 0.44, away));
  // White, pinker towards the corners.
  vec3 white = mix(vec3(0.50, 0.46, 0.43), vec3(0.42, 0.26, 0.22), smoothstep(0.45, 1.0, abs(dir.x)));
  vec3 col = mix(iris, white, smoothstep(0.43 - aa, 0.46 + aa, away));
  col = mix(vec3(0.003), col, smoothstep(0.17 - aa, 0.19 + aa, away));
  // The lids and lashes shade it.
  col *= mix(0.30, 1.0, smoothstep(0.42, 0.10, dir.z)) * mix(0.60, 1.0, smoothstep(0.95, 0.45, abs(dir.x)));
  return col;
}

void main()
{
  float grain = length(fwidth(world));
  vec3 n = normalize(normal);
  int kind = what.x;
  float rough = 0.60;
  float spec = 0.026;
  float skinMask = 0.0;
  float glint = 0.0;
  vec3 albedo;

  if (kind == 3)
  {
    vec3 dir = normalize(bindNormal);
    albedo = paintEye(dir);
    rough = 0.16;
    spec = 0.040;
    // The sky in the wet eye.
    vec3 ahead = normalize(vec3(life.x / 0.012, 1.0, life.y / 0.012));
    glint = 1.0 - smoothstep(0.05, 0.11, length(dir.xz - ahead.xz - vec2(0.10, 0.15)));
  }
  else if (kind == 2)
  {
    float tooth = abs(fract(uvBeard.x * 9.0) - 0.5) * 2.0;
    albedo = vec3(0.50, 0.47, 0.41) * mix(1.0, 0.62, smoothstep(0.86, 1.0, tooth));
    albedo *= mix(1.0, 0.35, sq(uvBeard.x * 2.0 - 1.0)) * mix(0.55, 1.0, smoothstep(0.0, 0.5, uvBeard.y));
    rough = 0.30;
  }
  else if (kind == 1)
  {
    // Inside of the mouth.
    albedo = vec3(0.050, 0.012, 0.010);
  }
  else
  {
    skinMask = 1.0;
    int photo = what.z;
    bool beard = skin.a > 0.5;
    vec2 at = vec2((clamp(uvBeard.x, 0.002, 0.998) + float(photo)) / 3.0, uvBeard.y);
    vec4 painted = texture(skinSheet, at);
    // The photo ends on the neck: plain skin from there, without an edge.
    vec3 plain = textureLod(skinSheet, vec2((PLAIN_SKIN.x + float(photo)) / 3.0, PLAIN_SKIN.y), 0.0).rgb;
    painted.rgb = mix(plain, painted.rgb, uvBeard.w);
    painted.a *= smoothstep(0.0, 0.3, uvBeard.w);
    // The photo's detail in the player's own tone.
    vec3 detail = painted.rgb / heads.skinMean[photo].rgb;
    albedo = skin.rgb * mix(vec3(1.0), detail, 0.92);
    float height = clamp(dot(detail, vec3(0.33)), 0.0, 2.0) * 0.00045;

    float line = painted.a;
    vec3 grown = hairColour(hair.rgb);
    float seen = 1.0 - smoothstep(0.0006, 0.0030, grain);
    float bristle = mix(1.0, 0.55 + 0.90 * valueNoise(bindPos.xz * 1500.0 + bindPos.y * 1100.0), seen);
    // On a dark man the photo already shows his scalp.
    float cover = what.w == 4 ? 0.30 : 0.93;
    vec3 bare = photo == 1 ? skin.rgb * 0.86 : albedo;
    albedo = mix(mix(albedo, bare, line), grown * bristle, clamp(line * cover, 0.0, 0.97));

    // Lips stay clean of the beard.
    vec2 lip = (uvBeard.xy - vec2(0.757, 0.500)) / vec2(0.036, 0.053);
    float lips = 1.0 - smoothstep(0.80, 1.10, length(lip));
    float amount = beard ? 0.88 : 0.20 * fract(hair.a * 61.0);
    float beardHere = clamp(uvBeard.z * (1.0 - lips) * amount * mix(1.0, bristle, 0.8), 0.0, 0.95);
    albedo = mix(albedo, grown * 0.95, beardHere);
    skinMask *= 1.0 - max(line * cover, beardHere) * 0.8;
    height += bristle * 0.00035 * max(line * cover, beardHere);

    // Blood in the cheeks and sweat after a sprint.
    float cheek = exp(-0.5 * (sq((abs(bindPos.x) - 0.045) / 0.018) + sq((bindPos.z + 0.030) / 0.018))) *
                  smoothstep(0.02, 0.06, bindPos.y);
    albedo *= mix(vec3(1.0), vec3(1.08, 0.84, 0.78), cheek * life.z * 0.7);
    float pores = valueNoise(bindPos.xz * 1400.0 + bindPos.y * 900.0);
    rough = mix(0.58 + 0.10 * pores - 0.16 * life.z, 0.40, lips * 0.7);
    // Under the collar and the chin little light arrives.
    albedo *= mix(0.55, 1.0, smoothstep(-0.200, -0.165, bindPos.z));
    n = relief(n, height);
  }
  float wetness = clamp(frame.params.y, 0.0, 1.0);
  rough *= mix(1.0, 0.72, wetness);

  float primaryVis = 1.0;
  vec3 lit = shadeEx(albedo, n, world, rough, spec, true, primaryVis);
  if (skinMask > 0.01)
  {
    // Light that went under the skin comes out again round the edge of shade.
    vec4 p0 = frame.lightPosition[0];
    vec3 l0 = p0.w > 0.5 ? normalize(p0.xyz - world) : p0.xyz;
    float wrap = clamp((dot(n, l0) + 0.45) / 1.45, 0.0, 1.0) - max(dot(n, l0), 0.0);
    lit += albedo * vec3(1.15, 0.55, 0.38) * frame.lightColor[0].rgb *
           (max(wrap, 0.0) * primaryVis * skinMask * 0.32);
  }
  lit += frame.skyAmbient.rgb * glint * 0.9;
  outColor = opaqueOutput(lit, world);
}
