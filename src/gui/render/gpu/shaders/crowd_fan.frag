#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 2, binding = 1) uniform sampler2D partsSheet;  // top, skin, hair or hat, anything
layout(set = 2, binding = 2) uniform sampler2D shapeSheet;  // normal right, up, shade, scarf

layout(set = 3, binding = 1, std140) uniform CrowdStyle
{
  vec4 mood;
  vec4 shape;
  vec4 homeShirt;
  vec4 homeTrim;
  vec4 awayShirt;
  vec4 awayTrim;
  vec4 sheet;  // people, poses, sides, least coverage drawn
  vec4 place;  // width, height, seat above the lower edge (m), degrees between sides
} style;

layout(location = 0) in vec3 world;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec2 local;
layout(location = 3) flat in vec4 bodyCol;
layout(location = 4) flat in vec4 headCol;
layout(location = 5) flat in vec4 fanState;  // x flags, y rowAo, z person, w holds a scarf up
layout(location = 6) flat in vec4 facing;    // xy to the right on screen, z -1 mirrored

layout(location = 0) out vec4 outColor;

const vec3 LUMA = vec3(0.2126, 0.7152, 0.0722);

void main()
{
  vec4 parts = texture(partsSheet, uv);
  float cover = parts.a;
  // Pictures built over many frames get soft edges from changing samples.
  float needed = frame.quality.y > 0.5
                     ? 0.06 + 0.88 * fract(hash12(gl_FragCoord.xy) + frame.quality.y * 0.618034)
                     : style.sheet.w;
  if (cover < needed)
  {
    discard;
  }
  vec4 form = texture(shapeSheet, uv);

  uint flags = uint(fanState.x + 0.1);
  bool homeFan = (flags & 1u) != 0u;
  bool isTeam = (flags & 3u) != 0u;
  float seed = bodyCol.a;
  float seed2 = headCol.a;
  float snow = frame.weather.y;
  float day = frame.params.x;

  vec3 shirt = homeFan ? style.homeShirt.rgb : style.awayShirt.rgb;
  vec3 trim = homeFan ? style.homeTrim.rgb : style.awayTrim.rgb;
  vec3 cloth;
  if (isTeam)
  {
    // Shirts of many seasons: stripes, hoops, plain and the other colour.
    float cut = fract(seed * 23.7 + seed2 * 3.1);
    float at = cut < 0.32 ? local.x * 22.0 : local.y * 26.0;
    float mixed = clamp(fwidth(at) * 1.4, 0.0, 1.0);
    float second = cut < 0.50 ? mix(step(0.5, fract(at)), 0.5, mixed) : step(0.80, cut);
    cloth = mix(shirt, trim, second);
    cloth = mix(cloth, bodyCol.rgb, 0.18);
    cloth = mix(vec3(dot(cloth, LUMA)), cloth, 0.90) * (0.50 + 0.26 * seed2);
  }
  else
  {
    // Coats and jumpers: charcoal, navy, slate, some white and muted red.
    cloth = mix(vec3(dot(bodyCol.rgb, LUMA)), bodyCol.rgb, 0.62) * 0.52;
    float coldCoat = clamp(frame.params.w * 0.35 + snow * 0.65, 0.0, 0.75);
    if (seed > 0.42 - coldCoat * 0.25) cloth = mix(cloth, vec3(0.025, 0.032, 0.048), 0.62);
  }
  float legs = fract(seed * 5.3 + seed2 * 11.9);
  vec3 trousers = legs < 0.45 ? vec3(0.030, 0.048, 0.090)
                              : (legs < 0.80 ? vec3(0.018, 0.019, 0.023) : vec3(0.105, 0.088, 0.064));
  vec3 hair = seed2 < 0.72 ? mix(vec3(0.012, 0.010, 0.008), vec3(0.060, 0.034, 0.017), seed2)
                           : mix(vec3(0.16, 0.10, 0.045), vec3(0.20, 0.19, 0.18), step(0.88, seed2));
  if (mod(fanState.z, 4.0) > 2.5)  // these people wear a hat
  {
    hair = isTeam ? shirt * 0.56 : vec3(0.026, 0.032, 0.044);
  }
  // Scarves in club colours; those of nobody's fans are plain.
  float along = fanState.w > 0.5 ? local.x * 14.0 : local.y * 17.0;
  float blur = clamp(fwidth(along) * 1.4, 0.0, 1.0);
  float stripe = mix(step(0.5, fract(along)), 0.5, blur);
  vec3 scarf = isTeam ? mix(shirt, trim, stripe) * 0.78 : cloth * 0.55 + 0.012;

  float other = max(cover - parts.r - parts.g - parts.b - form.a, 0.0);
  vec3 albedo = (cloth * parts.r + headCol.rgb * 0.40 * parts.g + hair * parts.b + scarf * form.a +
                 trousers * other) / cover;
  albedo *= form.b * 1.5;
  // The row in front keeps the light from the legs.
  albedo *= mix(0.42, 1.0, smoothstep(0.02, 0.30, local.y));
  float tierAo = mix(1.0, 0.84, clamp(world.z / 32.0, 0.0, 1.0));
  albedo *= fanState.y * tierAo;

  vec2 slope = form.rg * 2.0 - 1.0;
  slope.x *= facing.z;
  float outwards = sqrt(max(1.0 - dot(slope, slope), 0.0));
  vec2 towards = vec2(facing.y, -facing.x);
  vec3 n = normalize(vec3(facing.xy * slope.x + towards * outwards, slope.y));
  vec3 lit;
  if (frame.lightPosition[0].w < 0.5)
  {
    // Sunlit afternoon, sunset, or overcast: fast matte Lambertian fabric
    // with 1-tap hardware sun shadow + warm canopy bounce under stadium roof!
    vec3 skyBounce = mix(frame.groundAmbient.rgb, frame.skyAmbient.rgb, n.z * 0.5 + 0.5);
    lit = albedo * skyBounce * 1.15 +
          albedo * (frame.skyAmbient.rgb * 0.50 + frame.groundAmbient.rgb * 0.28);
    // Warm architectural under-roof fill keeps shaded daytime upper tiers alive!
    if (world.z > 10.0)
    {
      lit += albedo * (frame.skyAmbient.rgb * 0.45 + vec3(0.11, 0.115, 0.12));
    }
    if (frame.weather.z > 0.005)
    {
      lit += albedo * vec3(0.48, 0.62, 0.95) * (frame.weather.z * (0.16 + 0.28 * max(n.z, 0.0)));
    }
    int lights = int(frame.params.z);
    for (int light = 0; light < lights; ++light)
    {
      vec4 place = frame.lightPosition[light];
      vec3 toLight = place.w > 0.5 ? normalize(place.xyz - world) : place.xyz;
      float ndl = max(dot(n, toLight), 0.0);
      if (ndl <= 0.0) continue;
      float vis = (light == 0 && frame.lightColor[0].w > 0.5)
                      ? shadowOfFast(0, world, n)
                      : 1.0;
      lit += albedo * frame.lightColor[light].rgb * (ndl * vis * 0.72);
    }
  }
  else
  {
    // Night: vibrant floodlit lower stands + canopy-lit upper bowl (no black void!).
    lit = albedo * mix(frame.groundAmbient.rgb, frame.skyAmbient.rgb, n.z * 0.5 + 0.5) * 1.55;
    if (frame.weather.z > 0.005)
    {
      lit += albedo * vec3(0.55, 0.68, 0.98) * (frame.weather.z * 0.28);
    }
    int lights = int(frame.params.z);
    for (int light = 0; light < lights; ++light)
    {
      vec3 toLight = normalize(frame.lightPosition[light].xyz - world);
      float ndl = max(dot(n, toLight), 0.0);
      lit += albedo * frame.lightColor[light].rgb * (ndl * 0.72);
    }
    float pitchEdge = max(max(-world.x, world.x - 105.0), max(-world.y, world.y - 68.0));
    float standFalloff = mix(0.84, 0.54, smoothstep(6.0, 42.0, pitchEdge));
    vec3 frontBounce = vec3(0.016, 0.025, 0.018) * exp(-max(world.z - 1.5, 0.0) * 0.16);
    vec3 canopyFill = albedo * vec3(0.38, 0.42, 0.52);
    lit = lit * standFalloff + frontBounce + canopyFill;
  }

  // Subtle iconic matchday camera-flash sparkles popping across packed stands
  // at night and sunset (deterministic, frozen when reducedMotion is enabled).
  float darkCrowd = clamp(1.0 - day + frame.weather.x * 0.45, 0.0, 1.0);
  if (darkCrowd > 0.25 && style.mood.w < 0.5)
  {
    float slot = floor(frame.eye.w * 4.5 + seed * 37.0);
    float trigger = hash12(vec2(seed * 913.7 + seed2 * 419.3, slot));
    float exciteBoost = 0.0022 * (style.mood.x + style.mood.y);
    if (trigger > 0.9984 - exciteBoost)
    {
      float localPhase = fract(frame.eye.w * 4.5 + seed * 37.0);
      float flashPop = exp(-pow((localPhase - 0.15) * 9.0, 2.0));
      float centerSpot = 1.0 - smoothstep(0.05, 0.36, length(local - vec2(0.5, 0.45)));
      lit += vec3(3.4, 3.6, 4.2) * (flashPop * centerSpot * darkCrowd);
    }
  }

  // Alpha is coverage here, not depth.
  outColor = vec4(packLight(applyFog(lit, world)), cover);
}
