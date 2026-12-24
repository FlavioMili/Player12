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
  vec4 strengths;    // x LED boost, y floodlight intensity, z stairs, w net alpha
  vec4 clubPrimary;  // rgb home shirt, w reducedMotion
  vec4 clubTrim;     // rgb home trim, w crowd excitement/celebration
  vec4 awayPrimary;  // rgb away shirt
  vec4 awayTrim;     // rgb away trim
} style;

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 colorMat;

layout(location = 0) out vec4 outColor;

// Minimal crisp 7-segment display helper for authentic stadium Jumbotron score digits.
float segH(vec2 p, vec2 c, float hw, float hh)
{
  vec2 d = abs(p - c) - vec2(hw, hh);
  return 1.0 - smoothstep(0.0, 0.012, max(d.x, d.y));
}

float drawZeroDigit(vec2 p)
{
  float m = 0.0;
  m = max(m, segH(p, vec2(0.0, 0.42), 0.24, 0.06));
  m = max(m, segH(p, vec2(0.0, -0.42), 0.24, 0.06));
  m = max(m, segH(p, vec2(-0.22, 0.0), 0.06, 0.44));
  m = max(m, segH(p, vec2(0.22, 0.0), 0.06, 0.44));
  return m;
}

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
    albedo *= (1.0 + grain) * mix(0.72, 1.0, baseAo) * mix(1.0, 0.76, seam) * mix(1.0, 0.80, pillar * 0.6);
    roughness = 0.88;
  }
  else if (mat == 1)  // Stepped stadium tiers, yellow-nosed stair aisles & recessed vomitories
  {
    float rowCoord = uv.y / 0.95;
    float rowF = fract(rowCoord);
    float rowFw = fwidth(rowCoord);
    float stepShadow = mix(0.58, 1.0, smoothstep(0.0, 0.25 + rowFw, rowF));
    float seatCoord = uv.x / 0.55;
    float seatFw = fwidth(seatCoord);
    float seatGap = mix(1.0, 0.78 + 0.22 * smoothstep(0.08, 0.28, fract(seatCoord)),
                        1.0 - smoothstep(0.15, 0.65, seatFw));
    float aisleX = abs(fract((uv.x + 6.5) / 13.0) - 0.5) * 13.0;
    float isAisle = (1.0 - smoothstep(0.50, 0.66, aisleX)) * smoothstep(0.9, 1.4, uv.y);

    // Recessed vomitory entrance tunnels centered on each stair aisle.
    float vomY = abs(uv.y - 7.8);
    float isVomitory = (1.0 - smoothstep(1.15, 1.32, aisleX)) * (1.0 - smoothstep(1.35, 1.55, vomY));
    float vomFrame = (1.0 - smoothstep(1.30, 1.55, aisleX)) * (1.0 - smoothstep(1.50, 1.75, vomY)) * (1.0 - isVomitory);

    vec3 concreteStep = style.concreteTint.rgb * mix(0.62, 1.02, stepShadow);
    float stepNose = (1.0 - smoothstep(0.06, 0.16 + rowFw, rowF)) * (1.0 - smoothstep(0.15, 0.5, rowFw));
    concreteStep = mix(concreteStep, vec3(0.36, 0.28, 0.06), stepNose * 0.58 * style.strengths.z);
    // Gentler upper-tier depth falloff so covered stands stay rich and legible.
    float depthAo = mix(0.96, 0.64, clamp(uv.y / 22.0, 0.0, 1.0));
    albedo = mix(albedo * stepShadow * seatGap, concreteStep, isAisle) * depthAo;
    albedo = mix(albedo, style.concreteTint.rgb * 1.18, vomFrame);
    albedo = mix(albedo, vec3(0.008, 0.010, 0.014), isVomitory);
    // Warm concourse light spilling inside dark vomitory tunnels at dusk/night.
    emissive += vec3(0.30, 0.21, 0.11) * isVomitory * smoothstep(0.2, 1.2, vomY) * lampsOn;
    roughness = mix(0.68, 0.88, max(isAisle, vomFrame));
  }
  else if (mat == 2)  // Cantilevered steel roof underside with corrugated ribs
  {
    float girderX = abs(fract(uv.x / 6.5) - 0.5) * 6.5;
    float isGirder = 1.0 - smoothstep(0.16, 0.30, girderX);
    float purlinY = abs(fract(uv.y / 3.2) - 0.5) * 3.2;
    float isPurlin = 1.0 - smoothstep(0.10, 0.19, purlinY);
    float rib = 0.88 + 0.12 * sin(uv.x * 8.0) * (1.0 - smoothstep(0.1, 0.5, fwidth(uv.x)));
    albedo *= rib * mix(1.0, 0.48, max(isGirder, isPurlin * 0.75));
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
    vec3 glassTint = mix(vec3(0.03, 0.050, 0.078), vec3(0.13, 0.09, 0.07), sunset);
    albedo = mix(glassTint, vec3(0.022, 0.026, 0.032), mullion);
    roughness = mix(0.10, 0.65, mullion);
    spec = mix(0.20, 0.04, mullion);
    if (lampsOn > 0.15)
    {
      float litRoom = smoothstep(0.15, 0.92, roomSeed) * (0.40 + 0.60 * interiorGrad);
      emissive = style.windowNightGlow.rgb * litRoom * (1.0 - mullion) * (1.15 * lampsOn);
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
  else if (mat == 8)  // Draped supporter club banners along concourse ledge & home wall
  {
    bool isAway = colorMat.r > 0.5 && colorMat.g > 0.9 && colorMat.b > 0.9;
    bool isHomeLedge = colorMat.r < 0.1 && colorMat.g > 0.9 && colorMat.b > 0.9;
    vec3 pCol = isAway ? style.awayPrimary.rgb : (isHomeLedge ? style.clubPrimary.rgb : albedo);
    vec3 tCol = isAway ? style.awayTrim.rgb : style.clubTrim.rgb;
    float panel = fract(uv.x / 4.2);
    float gap = smoothstep(0.03, 0.06, panel) * (1.0 - smoothstep(0.94, 0.97, panel));
    float stripe = smoothstep(0.36, 0.40, uv.y) * (1.0 - smoothstep(0.60, 0.64, uv.y));
    float vertBand = smoothstep(0.42, 0.46, panel) * (1.0 - smoothstep(0.54, 0.58, panel));
    float fold = 0.90 + 0.10 * sin(uv.x * 3.4 + uv.y * 2.0);
    vec3 fabric = mix(pCol * 0.78, tCol * 0.85, max(stripe * 0.85, vertBand * 0.45)) * fold;
    albedo = mix(style.concreteTint.rgb * 0.75, fabric, gap);
    roughness = 0.80;
  }
  else if (mat == 9)  // Glowing perimeter LED advertising boards
  {
    vec3 boardCol = texture(boardAtlas, uv).rgb;
    float pxFw = fwidth(uv.y) * 512.0;
    float scan = mix(0.92 + 0.08 * sin(uv.y * 512.0 * 3.14159), 1.0, smoothstep(0.4, 1.8, pxFw));
    boardCol *= scan;
    vec3 balanced = boardCol / (vec3(1.0) + boardCol * 0.36);
    float ledBoost = mix(0.28, style.strengths.x * 1.08, lampsOn);
    albedo = balanced * mix(0.54, 0.12, lampsOn);
    emissive = balanced * ledBoost;
    roughness = 0.32;
    spec = 0.06;
  }
  else if (mat == 10)  // Architectural roof-edge LED floodlight strip & canopy pods
  {
    float pod = smoothstep(0.30, 0.70, fract(uv.x / 3.2));
    albedo = vec3(0.28, 0.30, 0.34);
    if (lampsOn > 0.10)
    {
      emissive = vec3(1.0, 0.96, 0.90) * ((3.0 + 3.2 * pod) * lampsOn);
    }
    roughness = 0.25;
  }
  else if (mat == 11)  // Dark architectural steel roof fascia with club trim accent
  {
    float ribY = abs(fract(uv.y / 0.35) - 0.5);
    float fw = fwidth(uv.y) / 0.35;
    float flute = mix(0.84, 1.08, smoothstep(0.2, 0.48, ribY)) * (1.0 - smoothstep(0.15, 0.5, fw)) +
                  smoothstep(0.15, 0.5, fw);
    float joint = 1.0 - smoothstep(0.47, 0.495, abs(fract(uv.x / 6.5) - 0.5));
    float trimBand = 1.0 - smoothstep(0.22, 0.34, uv.y);
    vec3 accent = mix(style.clubPrimary.rgb, style.clubTrim.rgb, 0.25);
    albedo = mix(albedo * flute * mix(0.75, 1.0, joint),
                 accent * 0.65 + vec3(0.03), trimBand * 0.90);
    if (lampsOn > 0.15)
    {
      emissive += accent * trimBand * (0.48 * lampsOn);
    }
    roughness = 0.44;
    spec = 0.12;
  }
  else if (mat == 13)  // Bold Glowing Tier-2 mid-bowl stadium LED ribbon board
  {
    float t = style.clubPrimary.w > 0.5 ? 0.0 : frame.eye.w;
    float excite = style.clubTrim.w;
    float scrollX = uv.x + t * (2.8 + excite * 4.0);
    // Crisp dark-backed stadium LED ribbon with vivid club-coloured animated
    // chevrons & broadcast bars (never blows out to flat white!).
    float chevron = sin(scrollX * 0.55 + abs(uv.y - 0.5) * 4.0) * 0.5 + 0.5;
    float block = smoothstep(0.46, 0.54, fract(scrollX / 11.0));
    float bar = smoothstep(0.10, 0.16, uv.y) * (1.0 - smoothstep(0.84, 0.90, uv.y));
    float panelSplit = smoothstep(0.03, 0.06, fract(scrollX / 5.5)) *
                       (1.0 - smoothstep(0.94, 0.97, fract(scrollX / 5.5)));
    vec3 primary = mix(vec3(0.06, 0.16, 0.36), style.clubPrimary.rgb, 0.85);
    vec3 trim = style.clubTrim.rgb * 0.72;
    vec3 darkBg = primary * 0.28 + vec3(0.015, 0.020, 0.032);
    vec3 ledCol = mix(darkBg, primary * 1.10, panelSplit * (0.45 + 0.55 * block));
    ledCol = mix(ledCol, trim, pow(chevron, 5.0) * panelSplit * 0.75);
    float scan = 0.88 + 0.12 * sin(uv.y * 52.0);
    ledCol = mix(vec3(0.012, 0.015, 0.022), ledCol * scan, bar);
    float pulse = 1.0 + excite * (0.40 + 0.25 * sin(t * 9.0));
    float boost = mix(0.50, 1.05, lampsOn) * pulse;
    albedo = ledCol * mix(0.52, 0.12, lampsOn);
    emissive = ledCol * boost;
    roughness = 0.28;
    spec = 0.06;
  }
  else if (mat == 12)  // Giant corner stadium LED Jumbotron display
  {
    vec2 su = uv;
    float t = style.clubPrimary.w > 0.5 ? 0.0 : frame.eye.w;
    // Sleek deep-navy OLED stadium graphic backdrop with dynamic light ribbon.
    vec3 bg = mix(vec3(0.008, 0.016, 0.036), vec3(0.016, 0.032, 0.065), su.y);
    float wave = pow(0.5 + 0.5 * sin(su.x * 9.0 - su.y * 4.5 + t * 0.6), 3.0);
    vec3 homeC = max(style.clubPrimary.rgb, vec3(0.08, 0.18, 0.42));
    vec3 awayC = max(style.awayPrimary.rgb, vec3(0.45, 0.12, 0.10));
    vec3 screenCol = bg + mix(homeC, awayC, su.x) * (0.18 * wave);

    // Top matchday header bar & bottom broadcast ticker.
    float topBar = smoothstep(0.82, 0.84, su.y);
    float botBar = 1.0 - smoothstep(0.16, 0.18, su.y);
    screenCol = mix(screenCol, vec3(0.018, 0.028, 0.052), max(topBar, botBar) * 0.90);
    float accentLine = smoothstep(0.80, 0.82, su.y) * (1.0 - smoothstep(0.83, 0.85, su.y));
    screenCol += mix(style.clubTrim.rgb, vec3(0.25, 0.65, 0.95), 0.5) * accentLine * 0.85;

    // Central matchday scoreboard graphic: Home colour wing | Dark score glass | Away colour wing.
    float cardY = smoothstep(0.26, 0.28, su.y) * (1.0 - smoothstep(0.74, 0.76, su.y));
    float homeWing = smoothstep(0.08, 0.10, su.x) * (1.0 - smoothstep(0.35, 0.37, su.x)) * cardY;
    float scoreBox = smoothstep(0.36, 0.37, su.x) * (1.0 - smoothstep(0.63, 0.64, su.x)) * cardY;
    float awayWing = smoothstep(0.63, 0.65, su.x) * (1.0 - smoothstep(0.90, 0.92, su.x)) * cardY;
    float homeCrest = smoothstep(0.12, 0.13, su.x) * (1.0 - smoothstep(0.16, 0.17, su.x)) *
                      smoothstep(0.34, 0.36, su.y) * (1.0 - smoothstep(0.66, 0.68, su.y));
    float awayCrest = smoothstep(0.83, 0.84, su.x) * (1.0 - smoothstep(0.87, 0.88, su.x)) *
                      smoothstep(0.34, 0.36, su.y) * (1.0 - smoothstep(0.66, 0.68, su.y));

    screenCol = mix(screenCol, homeC * 0.65 + vec3(0.02), homeWing * 0.92);
    screenCol = mix(screenCol, awayC * 0.65 + vec3(0.02), awayWing * 0.92);
    screenCol = mix(screenCol, vec3(0.010, 0.015, 0.026), scoreBox * 0.94);
    screenCol = mix(screenCol, style.clubTrim.rgb * 0.95, homeCrest * 0.90);
    screenCol = mix(screenCol, style.awayTrim.rgb * 0.95, awayCrest * 0.90);

    // Crisp LED score digits & glowing live match-clock pill in the centre.
    vec2 dLeft = (su - vec2(0.435, 0.54)) * vec2(12.5, 5.2);
    vec2 dRight = (su - vec2(0.565, 0.54)) * vec2(12.5, 5.2);
    float digits = max(drawZeroDigit(dLeft), drawZeroDigit(dRight));
    float dash = segH(su, vec2(0.50, 0.54), 0.020, 0.014);
    float clockPill = smoothstep(0.43, 0.44, su.x) * (1.0 - smoothstep(0.56, 0.57, su.x)) *
                      smoothstep(0.29, 0.30, su.y) * (1.0 - smoothstep(0.39, 0.40, su.y));
    screenCol = mix(screenCol, vec3(0.04, 0.38, 0.20), clockPill * 0.92);
    screenCol += vec3(0.92, 0.95, 1.0) * max(digits, dash) * 0.95;

    // Animated bottom ticker shimmer & fine LED louver scanline.
    float ticker = smoothstep(0.40, 0.60, fract(su.x * 6.0 + t * 0.35)) * botBar *
                   smoothstep(0.05, 0.07, su.y) * (1.0 - smoothstep(0.11, 0.13, su.y));
    screenCol += vec3(0.28, 0.34, 0.42) * ticker * 0.35;
    float scan = 0.90 + 0.10 * sin(su.y * 160.0) * sin(su.x * 280.0);
    screenCol *= scan;

    float glow = mix(0.62, 1.05, lampsOn);
    albedo = screenCol * 0.16;
    emissive = screenCol * glow;
    roughness = 0.78;
    spec = 0.02;
  }

  vec3 toEye = normalize(frame.eye.xyz - world);
  if (dot(n, toEye) < 0.0) n = -n;

  // Realistic snow ledges (covered upper & mid tiers stay dry beneath the roof).
  if (snow > 0.02 && n.z > 0.65 && mat != 6 && mat != 9 && mat != 10 && mat != 12 && mat != 13)
  {
    float exposed = 1.0;
    if (mat == 1)
    {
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

  bool receiveShadows = !(isStandStruct && frame.lightPosition[0].w > 0.5);
  float unusedVis = 1.0;
  vec3 lit = shadeEx(albedo, n, world, roughness, spec, receiveShadows, unusedVis);

  // Under-roof canopy architectural illumination keeps upper tiers rich, deep
  // and readable in BOTH daytime roof shadow and night floodlights.
  if (isStandStruct && world.z > 10.0)
  {
    vec3 canopyLight = mix(vec3(0.095, 0.112, 0.145),
                           frame.skyAmbient.rgb * 0.55 + vec3(0.06, 0.065, 0.072),
                           day);
    lit += albedo * canopyLight;
  }

  // At night, stand architecture gently tapers while catching warm canopy &
  // glowing Tier-2 LED ribbon spill.
  if (day < 0.35 && isStandStruct)
  {
    float nightBlend = 1.0 - day / 0.35;
    float pitchEdge = max(max(-world.x, world.x - 105.0), max(-world.y, world.y - 68.0));
    float standFalloff = mix(0.84, 0.56, smoothstep(6.0, 42.0, pitchEdge));
    lit = mix(lit, lit * standFalloff, nightBlend);
    if (mat == 2 || mat == 11)
    {
      lit += albedo * vec3(0.76, 0.82, 0.94) * nightBlend;
    }
    else if (mat == 1 || mat == 0)
    {
      lit += albedo * vec3(0.22, 0.25, 0.32) * nightBlend;
    }
  }

  lit += emissive;
  outColor = opaqueOutput(lit, world);
}
