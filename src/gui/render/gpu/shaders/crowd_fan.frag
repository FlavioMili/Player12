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

  // Per-spectator horizontal sway, shoulder breadth & slight head offset break
  // up uniform peg rows into a believable living crowd.
  float leanX = (seed - 0.5) * 0.16 * uv.y;
  float x = (uv.x - 0.5) * 2.0 + leanX;
  float y = uv.y;

  // Implicit shapes, positive inside; divided by their own screen gradient they
  // become soft edge coverage instead of a hard cut-out.
  float torsoTop = 0.60 + (seed2 - 0.5) * 0.06;
  float shoulderW = 0.62 + seed * 0.16;
  float halfTorso = mix(shoulderW * 0.90, shoulderW, smoothstep(0.0, 0.34, y));
  float torso = 1.0 - length(vec2(x / halfTorso, max(y - 0.34, 0.0) / (torsoTop - 0.34)));

  float headY = torsoTop + 0.125;
  vec2 headPos = vec2((x - (seed2 - 0.5) * 0.06) / (0.265 + seed * 0.03),
                      (y - headY) / 0.130);
  float head = 1.0 - length(headPos);
  float neck = min((0.13 - abs(x)) * 4.0, min(y - torsoTop + 0.08, headY - y) * 4.0);

  float torsoCover = clamp(torso / max(fwidth(torso), 1e-4) + 0.5, 0.0, 1.0);
  float headCover = clamp(head / max(fwidth(head), 1e-4) + 0.5, 0.0, 1.0);
  float neckCover = clamp(neck / max(fwidth(neck), 1e-4) + 0.5, 0.0, 1.0);

  bool inArms = cheer > 0.25 && y > 0.46 && y < 0.94 && abs(x) > 0.46 && abs(x) < 0.66;
  bool inScarf = hasScarf && cheer > 0.32 && y > 0.84 && y < 0.96 && abs(x) < 0.88;
  // An edge pixel belongs to the part that covers most of it.
  bool inHead = headCover > 0.0 && headCover >= max(torsoCover, neckCover);
  bool inNeck = !inHead && neckCover > torsoCover;

  float cover = max(max(torsoCover, headCover), neckCover);
  if (inArms || inScarf) cover = 1.0;
  // How much of one person a pixel spans: small printed detail fades with it.
  float detail = 1.0 - smoothstep(0.10, 0.28, fwidth(uv.y) * 2.0);
  // Pictures built over many frames get soft edges from changing samples.
  float needed = frame.quality.y > 0.5
                     ? 0.04 + 0.92 * fract(hash12(gl_FragCoord.xy) + frame.quality.y * 0.618034)
                     : 0.08;
  if (cover < needed)
  {
    discard;
  }

  vec3 rawCloth = bodyCol.rgb;
  float luma = dot(rawCloth, vec3(0.2126, 0.7152, 0.0722));
  bool isTeam = homeFan || awayFan;
  // Authentic packed European stadium palette: bold home/away club jerseys &
  // scarves contrasted against crisp dark navy/charcoal/denim jackets (no
  // washed-out beige wall).
  float coldCoat = clamp(frame.params.w * 0.35 + snow * 0.65, 0.0, 0.75);
  vec3 cloth;
  if (isTeam)
  {
    vec3 teamShirt = homeFan ? style.homeShirt.rgb : style.awayShirt.rgb;
    vec3 teamTrim = homeFan ? style.homeTrim.rgb : style.awayTrim.rgb;
    // Blend stored colour with canonical club kit so colours stay punchy & rich.
    vec3 vivid = mix(rawCloth, (seed > 0.78 ? teamTrim : teamShirt), 0.55);
    cloth = mix(vec3(dot(vivid, vec3(0.2126, 0.7152, 0.0722))), vivid, 0.90) * (0.46 + 0.26 * seed2);
  }
  else
  {
    // Authentic casual stadium coats (charcoal, navy, slate, white, muted red).
    vec3 casual = mix(vec3(luma), rawCloth, 0.52) * 0.48;
    if (seed > 0.42 - coldCoat * 0.25)
    {
      casual = mix(casual, vec3(0.025, 0.032, 0.048), 0.62);
    }
    cloth = casual;
  }

  vec3 albedo = cloth;
  if (inScarf)
  {
    vec3 p = homeFan ? style.homeShirt.rgb : style.awayShirt.rgb;
    vec3 s = homeFan ? style.homeTrim.rgb : style.awayTrim.rgb;
    albedo = (mod(floor((x + 1.0) * 5.0), 2.0) < 0.5 ? p : s) * 0.76;
  }
  else if (inHead)
  {
    vec3 hairCol = mix(vec3(0.012, 0.010, 0.008), vec3(0.095, 0.062, 0.030), seed2);
    // Caps / club beanies for natural stadium variety (especially in winter/rain).
    bool wearsHat = (snow > 0.25 && seed > 0.44) || (seed > 0.84);
    if (wearsHat)
    {
      hairCol = isTeam ? (homeFan ? style.homeShirt.rgb : style.awayShirt.rgb) * 0.56
                       : vec3(0.026, 0.032, 0.044);
    }
    bool isHair = headPos.y > (wearsHat ? -0.14 : -0.04) ||
                  (headPos.y > -0.36 && abs(headPos.x) > 0.64);
    albedo = isHair ? hairCol : headCol.rgb * 0.27;
    if (!isHair)
    {
      // Eyes and the shade of nose and mouth, for the front rows.
      vec2 eyeAt = vec2((abs(headPos.x) - 0.36) / 0.16, (headPos.y + 0.22) / 0.10);
      float eyes = 1.0 - smoothstep(0.6, 1.2, length(eyeAt));
      float mouth = (1.0 - smoothstep(0.22, 0.34, abs(headPos.x))) *
                    (1.0 - smoothstep(0.03, 0.09, abs(headPos.y + 0.66)));
      albedo *= 1.0 - detail * max(eyes * 0.80, mouth * 0.45);
    }
    albedo *= 0.62 + 0.38 * (1.0 - headPos.x * headPos.x);
  }
  else if (inNeck)
  {
    albedo = headCol.rgb * 0.20;
  }
  else
  {
    // Club scarf draped around neck or jacket zipper/collar detail.
    if (y > torsoTop - 0.14 && abs(x) < 0.30)
    {
      vec3 trimC = isTeam ? (homeFan ? style.homeTrim.rgb : style.awayTrim.rgb) * 0.66
                          : cloth * 0.62;
      albedo = mix(albedo, trimC, (hasScarf ? 0.78 : 0.42) * detail);
    }
    // Subtle jersey stripe / hoodie pocket / coat shading & deep seated-row AO.
    float cylShade = 0.62 + 0.38 * (1.0 - clamp(x * x, 0.0, 1.0));
    float fold = 0.90 + 0.10 * sin(x * 10.0 + seed * 6.28);
    float lapAo = mix(0.38, 1.0, smoothstep(0.0, 0.38, y));
    // Arms hang beside the chest and meet in the lap.
    float reach = abs(x) / halfTorso;
    float armGap = smoothstep(0.60, 0.68, reach) * (1.0 - smoothstep(0.70, 0.80, reach)) *
                   (1.0 - smoothstep(0.40, 0.50, y));
    albedo *= 1.0 - 0.50 * armGap * detail;
    // Folded in the lap: one shape in the middle, never two spots.
    vec2 handAt = vec2((x - (seed2 - 0.5) * 0.16) / 0.20, (y - 0.17) / 0.036);
    float hands = (1.0 - smoothstep(0.5, 1.3, length(handAt))) * detail * step(0.35, fract(seed * 7.3));
    albedo *= cylShade * fold * lapAo;
    albedo = mix(albedo, headCol.rgb * 0.15, hands * 0.8);
    // Trousers over the edge of the seat.
    albedo = mix(albedo, vec3(0.018, 0.022, 0.034) * (0.6 + seed), (1.0 - smoothstep(0.08, 0.13, y)) * 0.85);
  }

  // Keep upper tiers rich & colourful instead of crushing into grey shadow!
  float tierAo = mix(1.0, 0.84, clamp(world.z / 32.0, 0.0, 1.0));
  albedo *= fanState.z * tierAo;

  vec3 n = normalize(normal);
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
  if (darkCrowd > 0.25 && style.mood.w < 0.5 && !inHead)
  {
    float slot = floor(frame.eye.w * 4.5 + seed * 37.0);
    float trigger = hash12(vec2(seed * 913.7 + seed2 * 419.3, slot));
    float exciteBoost = 0.0022 * (style.mood.x + style.mood.y);
    if (trigger > 0.9984 - exciteBoost)
    {
      float localPhase = fract(frame.eye.w * 4.5 + seed * 37.0);
      float flashPop = exp(-pow((localPhase - 0.15) * 9.0, 2.0));
      float centerSpot = 1.0 - smoothstep(0.05, 0.36, length(uv - vec2(0.5, 0.55)));
      lit += vec3(3.4, 3.6, 4.2) * (flashPop * centerSpot * darkCrowd);
    }
  }

  // Alpha is coverage here, not depth.
  outColor = vec4(packLight(applyFog(lit, world)), cover);
}
