#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 3, binding = 1, std140) uniform CrowdStyle
{
  vec4 mood;
  vec4 shape;
  vec4 homeShirt;
  vec4 homeTrim;
  vec4 awayShirt;
  vec4 awayTrim;
} style;

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 bodyCol;
layout(location = 4) in vec4 headCol;
layout(location = 5) in vec4 fanState;  // x cheer, y flags, z rowAo, w camDist

layout(location = 0) out vec4 outColor;

void main()
{
  uint flags = uint(fanState.y + 0.1);
  bool homeFan = (flags & 1u) != 0u;
  bool awayFan = (flags & 2u) != 0u;
  bool hasScarf = (flags & 16u) != 0u;
  float cheer = fanState.x;
  float seed = bodyCol.a;
  float seed2 = headCol.a;
  float snow = frame.weather.y;
  float day = frame.params.x;

  // Slight per-spectator horizontal asymmetry breaks up repetitive peg silhouettes.
  float x = (uv.x - 0.5) * 2.0 + (seed - 0.5) * 0.08 * uv.y;
  float y = uv.y;

  // Rounded organic seated/standing shoulders & torso (no rectangular walls).
  float torsoTop = 0.62;
  float shoulderRound = sqrt(max(0.0, 1.0 - pow(max(0.0, (y - 0.40) / 0.24), 2.0)));
  float bodyHalf = mix(0.76, 0.72, smoothstep(0.0, 0.40, y)) * shoulderRound;
  bool inTorso = y <= torsoTop && abs(x) <= bodyHalf;

  vec2 headPos = vec2(x / 0.22, (y - 0.75) / 0.13);
  bool inHead = length(headPos) <= 1.0;
  bool inNeck = y > 0.57 && y < 0.66 && abs(x) < 0.11;

  bool inArms = cheer > 0.25 && y > 0.48 && y < 0.94 && abs(x) > 0.46 && abs(x) < 0.66;
  bool inScarf = hasScarf && cheer > 0.32 && y > 0.84 && y < 0.96 && abs(x) < 0.88;

  if (!inTorso && !inHead && !inNeck && !inArms && !inScarf)
  {
    discard;
  }

  vec3 rawCloth = bodyCol.rgb;
  float luma = dot(rawCloth, vec3(0.2126, 0.7152, 0.0722));
  bool isTeam = homeFan || awayFan;
  // Muted, realistic European stadium outerwear palette (heavy dark jackets in rain/snow).
  float coldCoat = clamp(frame.params.w * 0.4 + snow * 0.7, 0.0, 0.8);
  vec3 cloth = mix(vec3(luma), rawCloth, isTeam ? 0.78 : 0.45) * (isTeam ? 0.52 : 0.38);
  if (!isTeam && seed > 0.45 - coldCoat * 0.25)
  {
    cloth *= 0.48;
  }

  vec3 albedo = cloth;
  float rough = 0.88;
  if (inScarf)
  {
    vec3 p = homeFan ? style.homeShirt.rgb : style.awayShirt.rgb;
    vec3 s = homeFan ? style.homeTrim.rgb : style.awayTrim.rgb;
    albedo = (mod(floor((x + 1.0) * 5.0), 2.0) < 0.5 ? p : s) * 0.62;
  }
  else if (inHead)
  {
    vec3 hairCol = mix(vec3(0.014, 0.011, 0.009), vec3(0.085, 0.055, 0.028), seed2);
    // In winter/snow matches many fans wear dark or club-coloured knit beanies.
    if (snow > 0.25 && seed > 0.48)
    {
      hairCol = isTeam ? (homeFan ? style.homeShirt.rgb : style.awayShirt.rgb) * 0.48
                       : vec3(0.03, 0.035, 0.045);
    }
    bool isHair = headPos.y > -0.06 || (headPos.y > -0.36 && abs(headPos.x) > 0.66);
    albedo = isHair ? hairCol : headCol.rgb * 0.58;
    albedo *= 0.76 + 0.24 * (1.0 - headPos.x * headPos.x);
    rough = 0.78;
  }
  else if (inNeck)
  {
    albedo = headCol.rgb * 0.38;
  }
  else
  {
    // Subtle jacket zipper / collar / club scarf around the neck.
    if (y > 0.50 && abs(x) < 0.26)
    {
      vec3 trimC = isTeam ? (homeFan ? style.homeTrim.rgb : style.awayTrim.rgb) * 0.52
                          : cloth * 0.65;
      albedo = mix(albedo, trimC, 0.50);
    }
    // Soft cloth shading & strong seated-row ambient occlusion.
    float cylShade = 0.64 + 0.36 * (1.0 - clamp(x * x, 0.0, 1.0));
    float fold = 0.92 + 0.08 * sin(x * 9.0 + seed * 6.28);
    float lapAo = mix(0.42, 1.0, smoothstep(0.0, 0.36, y));
    albedo *= cylShade * fold * lapAo;
  }

  float farSoft = smoothstep(42.0, 125.0, fanState.w);
  albedo = mix(albedo, mix(albedo, vec3(0.042, 0.048, 0.060), 0.38), farSoft);
  float tierAo = mix(0.92, 0.50, clamp(world.z / 30.0, 0.0, 1.0));
  albedo *= fanState.z * tierAo;

  vec3 n = normalize(normal);
  vec3 lit;
  if (frame.lightPosition[0].w < 0.5)
  {
    // Sunlit afternoon, sunset, or overcast: fast matte Lambertian fabric
    // shading with 1-tap hardware-bilinear sun shadow (skips expensive 4-light
    // GGX PBR & 36 shadow taps on distant wool coats).
    lit = albedo * mix(frame.groundAmbient.rgb, frame.skyAmbient.rgb, n.z * 0.5 + 0.5) +
          albedo * (frame.skyAmbient.rgb * 0.42 + frame.groundAmbient.rgb * 0.25);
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
      lit += albedo * frame.lightColor[light].rgb * (ndl * vis * 0.70);
    }
  }
  else
  {
    // Night: fast analytical 4-floodlight diffuse + moody stadium bowl falloff.
    lit = albedo * mix(frame.groundAmbient.rgb, frame.skyAmbient.rgb, n.z * 0.5 + 0.5) * 1.45;
    if (frame.weather.z > 0.005)
    {
      lit += albedo * vec3(0.55, 0.68, 0.98) * (frame.weather.z * 0.28);
    }
    int lights = int(frame.params.z);
    for (int light = 0; light < lights; ++light)
    {
      vec3 toLight = normalize(frame.lightPosition[light].xyz - world);
      float ndl = max(dot(n, toLight), 0.0);
      lit += albedo * frame.lightColor[light].rgb * (ndl * 0.65);
    }
    float pitchEdge = max(max(-world.x, world.x - 105.0), max(-world.y, world.y - 68.0));
    float standFalloff = mix(0.58, 0.28, smoothstep(6.0, 38.0, pitchEdge)) *
                         mix(1.0, 0.72, smoothstep(10.0, 30.0, world.z));
    vec3 frontBounce = vec3(0.010, 0.016, 0.012) * exp(-max(world.z - 1.5, 0.0) * 0.20);
    vec3 canopyFill = albedo * vec3(0.08, 0.10, 0.15);
    lit = lit * standFalloff + frontBounce + canopyFill;
  }

  outColor = opaqueOutput(lit, world);
}
