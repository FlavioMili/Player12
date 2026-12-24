#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 2, binding = 1) uniform sampler2D boardAtlas;

layout(set = 3, binding = 1, std140) uniform StadiumStyle
{
  vec4 concreteTint;
  vec4 roofUnderTint;
  vec4 roofTopTint;
  vec4 windowNightGlow;
  vec4 strengths;  // x LED boost, y floodlight intensity, z stairs, w net alpha
} style;

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 colorMat;

layout(location = 0) out vec4 outColor;

void main()
{
  int mat = int(colorMat.a + 0.5);
  vec3 albedo = colorMat.rgb;
  vec3 n = normalize(normal);
  float roughness = 0.85;
  float spec = 0.04;
  vec3 emissive = vec3(0.0);
  float day = frame.params.x;
  float sunset = frame.weather.x;
  float snow = frame.weather.y;
  float overcast = frame.weather.w;
  float lampsOn = clamp(max(1.0 - day, max(sunset * 0.72, overcast * 0.65)), 0.0, 1.0);
  bool isStandStruct = (mat <= 4 || mat == 8 || mat == 11);

  if (mat == 0)  // Architectural concrete walls, tunnel, dugout backs
  {
    float panelX = abs(fract(uv.x / 3.4) - 0.5);
    float panelY = abs(fract(uv.y / 1.8) - 0.5);
    float fw = max(fwidth(uv.x) / 3.4, fwidth(uv.y) / 1.8);
    float seam = smoothstep(0.49 - fw, 0.50, max(panelX, panelY)) * (1.0 - smoothstep(0.08, 0.35, fw));
    float pillar = 1.0 - smoothstep(0.22, 0.36, abs(fract(uv.x / 10.2) - 0.5) * 10.2);
    float grain = (valueNoise(uv * 1.4) - 0.5) * 0.14;
    float baseAo = smoothstep(0.0, 1.4, world.z);
    albedo *= (1.0 + grain) * mix(0.68, 1.0, baseAo) * mix(1.0, 0.72, seam) * mix(1.0, 0.76, pillar * 0.6);
    roughness = 0.88;
  }
  else if (mat == 1)  // Stepped stadium tiers, yellow-nosed stair aisles & recessed vomitories
  {
    float rowCoord = uv.y / 0.95;
    float rowF = fract(rowCoord);
    float rowFw = fwidth(rowCoord);
    float stepShadow = mix(0.52, 1.0, smoothstep(0.0, 0.25 + rowFw, rowF));
    float seatCoord = uv.x / 0.55;
    float seatFw = fwidth(seatCoord);
    float seatGap = mix(1.0, 0.74 + 0.26 * smoothstep(0.08, 0.28, fract(seatCoord)),
                        1.0 - smoothstep(0.15, 0.65, seatFw));
    float aisleX = abs(fract((uv.x + 6.5) / 13.0) - 0.5) * 13.0;
    float isAisle = (1.0 - smoothstep(0.50, 0.66, aisleX)) * smoothstep(0.9, 1.4, uv.y);

    // Recessed vomitory entrance tunnels centered on each stair aisle.
    float vomY = abs(uv.y - 7.8);
    float isVomitory = (1.0 - smoothstep(1.15, 1.32, aisleX)) * (1.0 - smoothstep(1.35, 1.55, vomY));
    float vomFrame = (1.0 - smoothstep(1.30, 1.55, aisleX)) * (1.0 - smoothstep(1.50, 1.75, vomY)) * (1.0 - isVomitory);

    vec3 concreteStep = style.concreteTint.rgb * mix(0.56, 0.98, stepShadow);
    float stepNose = (1.0 - smoothstep(0.06, 0.16 + rowFw, rowF)) * (1.0 - smoothstep(0.15, 0.5, rowFw));
    concreteStep = mix(concreteStep, vec3(0.32, 0.26, 0.06), stepNose * 0.55 * style.strengths.z);
    float depthAo = mix(0.95, 0.40, clamp(uv.y / 22.0, 0.0, 1.0));
    albedo = mix(albedo * stepShadow * seatGap, concreteStep, isAisle) * depthAo;
    albedo = mix(albedo, style.concreteTint.rgb * 1.15, vomFrame);
    albedo = mix(albedo, vec3(0.008, 0.010, 0.014), isVomitory);
    // Warm subtle concourse light spilling inside dark vomitory tunnels at dusk/night.
    emissive += vec3(0.22, 0.16, 0.09) * isVomitory * smoothstep(0.2, 1.2, vomY) * lampsOn;
    roughness = mix(0.68, 0.88, max(isAisle, vomFrame));
  }
  else if (mat == 2)  // Cantilevered steel roof underside with corrugated ribs
  {
    float girderX = abs(fract(uv.x / 6.5) - 0.5) * 6.5;
    float isGirder = 1.0 - smoothstep(0.16, 0.30, girderX);
    float purlinY = abs(fract(uv.y / 3.2) - 0.5) * 3.2;
    float isPurlin = 1.0 - smoothstep(0.10, 0.19, purlinY);
    float rib = 0.88 + 0.12 * sin(uv.x * 8.0) * (1.0 - smoothstep(0.1, 0.5, fwidth(uv.x)));
    albedo *= rib * mix(1.0, 0.46, max(isGirder, isPurlin * 0.75));
    roughness = 0.52;
    spec = 0.09;
  }
  else if (mat == 3)  // Roof top cladding (accumulates patchy snow in winter)
  {
    float seamX = abs(fract(uv.x / 2.2) - 0.5);
    float fw = fwidth(uv.x) / 2.2;
    float seam = smoothstep(0.46 - fw, 0.50, seamX) * (1.0 - smoothstep(0.1, 0.4, fw));
    albedo *= mix(1.0, 0.76, seam);
    if (snow > 0.02)
    {
      float drift = smoothstep(0.22, 0.72, valueNoise(uv * 0.22) * 0.7 + 0.3) * snow;
      albedo = mix(albedo, vec3(0.76, 0.80, 0.86), drift * 0.88);
    }
    roughness = mix(0.48, 0.84, snow);
    spec = 0.08;
  }
  else if (mat == 4)  // Reflective executive skybox glazing
  {
    float paneX = abs(fract(uv.x / 1.9) - 0.5);
    float paneY = abs(fract(uv.y / 1.5) - 0.5);
    float mFw = max(fwidth(uv.x) / 1.9, fwidth(uv.y) / 1.5);
    float mullion = smoothstep(0.44 - mFw, 0.49, max(paneX, paneY)) * (1.0 - smoothstep(0.12, 0.45, mFw));
    float roomSeed = hash12(floor(vec2(uv.x / 5.7, world.x * 0.02 + world.y * 0.02)));
    float interiorGrad = smoothstep(0.1, 0.9, fract(uv.y / 1.8));
    // Sky reflection tint on dark architectural glazing.
    vec3 glassTint = mix(vec3(0.03, 0.045, 0.068), vec3(0.14, 0.08, 0.05), sunset);
    albedo = mix(glassTint, vec3(0.025, 0.028, 0.034), mullion);
    roughness = mix(0.12, 0.65, mullion);
    spec = mix(0.18, 0.04, mullion);
    if (lampsOn > 0.15)
    {
      float litRoom = smoothstep(0.18, 0.92, roomSeed) * (0.35 + 0.65 * interiorGrad);
      emissive = style.windowNightGlow.rgb * litRoom * (1.0 - mullion) * lampsOn;
    }
  }
  else if (mat == 5)  // Structural steel trusses, girders, lattice floodlight towers
  {
    float grain = 0.92 + 0.08 * valueNoise(uv * 2.0);
    albedo *= grain;
    roughness = 0.40;
    spec = 0.16;
  }
  else if (mat == 6)  // Floodlight head bank (LED bulb matrix)
  {
    vec2 cell = fract(vec2(uv.x / 0.85, uv.y / 0.85)) - 0.5;
    float bulb = 1.0 - smoothstep(0.26, 0.35, length(cell));
    albedo = mix(vec3(0.04, 0.045, 0.055), vec3(0.36, 0.38, 0.42), bulb);
    roughness = mix(0.55, 0.18, bulb);
    spec = mix(0.06, 0.18, bulb);
    if (lampsOn > 0.15)
    {
      emissive = vec3(1.0, 0.98, 0.92) * style.strengths.y * lampsOn * (0.20 + 0.80 * bulb);
    }
  }
  else if (mat == 7)  // Cylindrical painted aluminum goalposts & corner poles
  {
    roughness = 0.24;
    spec = 0.07;
  }
  else if (mat == 8)  // Home-end club banner
  {
    float fold = 0.92 + 0.08 * sin(uv.x * 2.4);
    albedo *= fold * 0.62;
    roughness = 0.78;
  }
  else if (mat == 9)  // Glowing perimeter LED advertising boards
  {
    vec3 boardCol = texture(boardAtlas, uv).rgb;
    float pxFw = fwidth(uv.y) * 512.0;
    float scan = mix(0.92 + 0.08 * sin(uv.y * 512.0 * 3.14159), 1.0, smoothstep(0.4, 1.8, pxFw));
    boardCol *= scan;
    vec3 balanced = boardCol / (vec3(1.0) + boardCol * 0.40);
    float ledBoost = mix(0.22, style.strengths.x, lampsOn);
    albedo = balanced * mix(0.52, 0.12, lampsOn);
    emissive = balanced * ledBoost;
    roughness = 0.34;
    spec = 0.06;
  }
  else if (mat == 10)  // Architectural roof-edge LED floodlight strip
  {
    albedo = vec3(0.22, 0.24, 0.28);
    if (lampsOn > 0.15)
    {
      emissive = vec3(1.0, 0.96, 0.88) * (3.2 * lampsOn);
    }
    roughness = 0.25;
  }
  else if (mat == 11)  // Dark architectural steel roof fascia with horizontal ribs
  {
    float ribY = abs(fract(uv.y / 0.35) - 0.5);
    float fw = fwidth(uv.y) / 0.35;
    float flute = mix(0.84, 1.08, smoothstep(0.2, 0.48, ribY)) * (1.0 - smoothstep(0.15, 0.5, fw)) +
                  smoothstep(0.15, 0.5, fw);
    float joint = 1.0 - smoothstep(0.47, 0.495, abs(fract(uv.x / 6.5) - 0.5));
    albedo *= flute * mix(0.75, 1.0, joint);
    roughness = 0.44;
    spec = 0.12;
  }
  else if (mat == 12)  // Giant corner stadium LED Jumbotron display
  {
    vec2 su = uv;
    // Deep OLED stadium slate with sleek dark-glass broadcast ribbon & graphic wave.
    vec3 bg = mix(vec3(0.006, 0.011, 0.024), vec3(0.012, 0.022, 0.044), su.y);
    float wave = pow(0.5 + 0.5 * sin(su.x * 11.0 - su.y * 5.0), 3.0);
    float wave2 = pow(0.5 + 0.5 * sin(su.x * 6.0 + su.y * 7.0 + 1.4), 4.0);
    vec3 screenCol = bg + vec3(0.010, 0.055, 0.090) * wave + vec3(0.050, 0.032, 0.008) * wave2;
    // Top & bottom hairline broadcast ticker bars.
    float topLine = smoothstep(0.84, 0.86, su.y) * (1.0 - smoothstep(0.88, 0.90, su.y));
    float botBar = 1.0 - smoothstep(0.14, 0.16, su.y);
    screenCol = mix(screenCol, vec3(0.02, 0.03, 0.055), botBar * 0.85);
    screenCol += vec3(0.12, 0.34, 0.52) * topLine;
    // Sleek central matchday graphic card (dark glass plate + crisp accent trim).
    float card = smoothstep(0.12, 0.14, su.x) * (1.0 - smoothstep(0.86, 0.88, su.x)) *
                 smoothstep(0.28, 0.30, su.y) * (1.0 - smoothstep(0.72, 0.74, su.y));
    float midClock = smoothstep(0.43, 0.44, su.x) * (1.0 - smoothstep(0.56, 0.57, su.x)) *
                     smoothstep(0.35, 0.37, su.y) * (1.0 - smoothstep(0.65, 0.67, su.y));
    float leftStrip = smoothstep(0.14, 0.15, su.x) * (1.0 - smoothstep(0.17, 0.18, su.x)) *
                      smoothstep(0.32, 0.34, su.y) * (1.0 - smoothstep(0.68, 0.70, su.y));
    float rightStrip = smoothstep(0.82, 0.83, su.x) * (1.0 - smoothstep(0.85, 0.86, su.x)) *
                       smoothstep(0.32, 0.34, su.y) * (1.0 - smoothstep(0.68, 0.70, su.y));
    screenCol = mix(screenCol, vec3(0.014, 0.020, 0.036), card * 0.75);
    screenCol = mix(screenCol, vec3(0.03, 0.18, 0.11), midClock * 0.88);
    screenCol += vec3(0.36, 0.38, 0.42) * leftStrip + vec3(0.48, 0.34, 0.06) * rightStrip;
    // Subtle micro-LED scanline grid.
    float scan = 0.90 + 0.10 * sin(su.y * 160.0) * sin(su.x * 280.0);
    screenCol *= scan;
    float glow = mix(0.42, 0.82, lampsOn);
    albedo = screenCol * 0.14;
    emissive = screenCol * glow;
    // Matte anti-glare LED louver finish so opposite floodlights never bleach the screen.
    roughness = 0.78;
    spec = 0.02;
  }

  vec3 toEye = normalize(frame.eye.xyz - world);
  if (dot(n, toEye) < 0.0) n = -n;

  // Snow accumulates realistically on exposed surfaces (roof tops, low dugout
  // roofs, and only a light wind-blown frost on the exposed front rows under
  // open sky — covered upper & mid tiers stay dry beneath the stadium roof!).
  if (snow > 0.02 && n.z > 0.65 && mat != 6 && mat != 9 && mat != 10 && mat != 12)
  {
    float exposed = 1.0;
    if (mat == 1)
    {
      // Roof covers upper tier & back of lower tier; only front edge catches frost.
      exposed = (1.0 - smoothstep(0.8, 3.2, world.z)) * 0.45;
    }
    else if (mat == 0)
    {
      exposed = 1.0 - smoothstep(4.0, 12.0, world.z);
    }
    float ledgeSnow = smoothstep(0.65, 0.92, n.z) * snow * exposed * 0.76;
    albedo = mix(albedo, vec3(0.76, 0.80, 0.86), ledgeSnow);
    roughness = mix(roughness, 0.85, ledgeSnow);
  }

  // At night, shadow maps only contain pitch-side fixtures (goals/boards/masts),
  // so stadium stands skip all 4 floodlight shadow fetches with zero visual loss.
  bool receiveShadows = !(isStandStruct && frame.lightPosition[0].w > 0.5);
  float unusedVis = 1.0;
  vec3 lit = shadeEx(albedo, n, world, roughness, spec, receiveShadows, unusedVis);

  // Subtle upward sky-and-pitch bounce inside the roofed upper bowl so roof-shaded
  // concrete and trusses retain crisp architectural depth instead of crushing black.
  if (isStandStruct && world.z > 12.0)
  {
    lit += albedo * (frame.skyAmbient.rgb * 0.18 + vec3(0.014, 0.018, 0.024));
  }

  // At night, stand architecture falls off away from the pitch while steel roof
  // trusses catch subtle upward canopy light so they read cleanly.
  if (day < 0.35 && isStandStruct)
  {
    float nightBlend = 1.0 - day / 0.35;
    float pitchEdge = max(max(-world.x, world.x - 105.0), max(-world.y, world.y - 68.0));
    float standFalloff = mix(0.64, 0.32, smoothstep(6.0, 38.0, pitchEdge));
    lit = mix(lit, lit * standFalloff, nightBlend);
    if (mat == 2 || mat == 11)
    {
      lit += albedo * vec3(0.55, 0.62, 0.74) * nightBlend;
    }
    else if (mat == 1 || mat == 0)
    {
      lit += albedo * vec3(0.08, 0.10, 0.14) * nightBlend;
    }
  }

  lit += emissive;
  outColor = opaqueOutput(lit, world);
}
