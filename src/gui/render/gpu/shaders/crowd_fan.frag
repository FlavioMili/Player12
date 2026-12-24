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
  float x = (uv.x - 0.5) * 2.0;  // -1..1
  float y = uv.y;                // 0..1
  float seed = bodyCol.a;

  // Cohesive, organic seated/standing spectator silhouette.
  float torsoTop = 0.61;
  float shoulderCurve = 1.0 - 0.30 * pow(max(0.0, y - 0.40) / 0.22, 2.0);
  float shoulderHalf = mix(0.76, 0.56, smoothstep(0.32, torsoTop, y)) * shoulderCurve;
  bool inTorso = y <= torsoTop && abs(x) <= shoulderHalf;

  vec2 headPos = vec2(x / 0.23, (y - 0.74) / 0.13);
  bool inHead = length(headPos) <= 1.0;
  bool inNeck = y > 0.58 && y < 0.66 && abs(x) < 0.12;

  bool inArms = cheer > 0.25 && y > 0.48 && y < 0.94 && abs(x) > 0.48 && abs(x) < 0.67;
  bool inScarf = hasScarf && cheer > 0.32 && y > 0.84 && y < 0.96 && abs(x) < 0.88;

  if (!inTorso && !inHead && !inNeck && !inArms && !inScarf)
  {
    discard;
  }

  // Deepen & subtly desaturate spectator clothing so stands read as a rich
  // stadium crowd rather than bright confetti competing with the pitch.
  vec3 rawCloth = bodyCol.rgb;
  float luma = dot(rawCloth, vec3(0.2126, 0.7152, 0.0722));
  bool isTeam = homeFan || awayFan;
  vec3 cloth = mix(vec3(luma), rawCloth, isTeam ? 0.82 : 0.52) * (isTeam ? 0.56 : 0.42);
  // Subtle dark jacket / winter coat variety on non-team fans.
  if (!isTeam && seed > 0.55)
  {
    cloth *= 0.55;
  }

  vec3 albedo = cloth;
  float rough = 0.88;
  if (inScarf)
  {
    vec3 p = homeFan ? style.homeShirt.rgb : style.awayShirt.rgb;
    vec3 s = homeFan ? style.homeTrim.rgb : style.awayTrim.rgb;
    albedo = (mod(floor((x + 1.0) * 5.0), 2.0) < 0.5 ? p : s) * 0.65;
  }
  else if (inHead)
  {
    // Broadcast camera looks down on heads: hair covers the upper 60%.
    vec3 hairCol = mix(vec3(0.015, 0.012, 0.010), vec3(0.09, 0.06, 0.03), headCol.a);
    bool isHair = headPos.y > -0.05 || (headPos.y > -0.35 && abs(headPos.x) > 0.68);
    albedo = isHair ? hairCol : headCol.rgb * 0.62;
    albedo *= 0.80 + 0.20 * (1.0 - headPos.x * headPos.x);
    rough = 0.78;
  }
  else if (inNeck)
  {
    albedo = headCol.rgb * 0.42;
  }
  else
  {
    if (isTeam && y > 0.50 && abs(x) < 0.22)
    {
      albedo = mix(albedo, (homeFan ? style.homeTrim.rgb : style.awayTrim.rgb) * 0.55, 0.45);
    }
    // Strong seated-row inter-spectator ambient occlusion (legs/lap darker).
    float edgeAo = 0.68 + 0.32 * (1.0 - clamp(x * x, 0.0, 1.0));
    float rowStepAo = mix(0.45, 1.0, smoothstep(0.0, 0.34, y));
    albedo *= edgeAo * rowStepAo;
  }

  // Distance softening: blend toward a darker cohesive mid-tone far away so
  // distant upper tiers never shimmer or turn into harsh pixel noise.
  float farSoft = smoothstep(42.0, 125.0, fanState.w);
  albedo = mix(albedo, mix(albedo, vec3(0.045, 0.052, 0.065), 0.38), farSoft);

  // Deeper shadow under upper-tier roof & bowl depth.
  float tierAo = mix(0.92, 0.48, clamp(world.z / 30.0, 0.0, 1.0));
  albedo *= fanState.z * tierAo;

  vec3 n = normalize(normal);
  vec3 lit;
  if (frame.params.x > 0.5)
  {
    // Day: full sun + real stadium roof shadow map, with soft sky bounce so
    // shaded upper-tier roofs stay natural rather than crushed black.
    lit = shade(albedo, n, world, rough, 0.025) + albedo * vec3(0.14, 0.17, 0.22);
  }
  else
  {
    // Night: fast analytical 4-floodlight diffuse + bowl falloff + gentle
    // stadium-canopy ambient bounce so upper tiers read cleanly in twilight.
    lit = albedo * mix(frame.groundAmbient.rgb, frame.skyAmbient.rgb, n.z * 0.5 + 0.5) * 1.45;
    int lights = int(frame.params.z);
    for (int light = 0; light < lights; ++light)
    {
      vec3 toLight = normalize(frame.lightPosition[light].xyz - world);
      float ndl = max(dot(n, toLight), 0.0);
      lit += albedo * frame.lightColor[light].rgb * (ndl * 0.65);
    }
    float pitchEdge = max(max(-world.x, world.x - 105.0), max(-world.y, world.y - 68.0));
    float standFalloff = mix(0.60, 0.30, smoothstep(6.0, 38.0, pitchEdge)) *
                         mix(1.0, 0.72, smoothstep(10.0, 30.0, world.z));
    vec3 frontBounce = vec3(0.010, 0.016, 0.012) * exp(-max(world.z - 1.5, 0.0) * 0.20);
    vec3 canopyFill = albedo * vec3(0.09, 0.11, 0.16);
    lit = lit * standFalloff + frontBounce + canopyFill;
  }

  outColor = opaqueOutput(lit, world);
}
