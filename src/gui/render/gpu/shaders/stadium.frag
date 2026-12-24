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
  bool isStandStruct = (mat <= 4 || mat == 8);

  if (mat == 0)  // Concrete walls, fascia, tunnel, dugout backs
  {
    float panelX = abs(fract(uv.x / 3.4) - 0.5);
    float panelY = abs(fract(uv.y / 1.8) - 0.5);
    float fw = max(fwidth(uv.x) / 3.4, fwidth(uv.y) / 1.8);
    float seam = smoothstep(0.49 - fw, 0.50, max(panelX, panelY)) * (1.0 - smoothstep(0.08, 0.35, fw));
    // Structural vertical bay ribs every 10.2 m on concourse & fascia walls.
    float pillar = 1.0 - smoothstep(0.22, 0.36, abs(fract(uv.x / 10.2) - 0.5) * 10.2);
    float grain = (valueNoise(uv * 1.4) - 0.5) * 0.14;
    float baseAo = smoothstep(0.0, 1.4, world.z);
    albedo *= (1.0 + grain) * mix(0.72, 1.0, baseAo) * mix(1.0, 0.74, seam) * mix(1.0, 0.78, pillar * 0.6);
    roughness = 0.88;
  }
  else if (mat == 1)  // Stepped stadium seating tiers + stair aisles
  {
    float rowCoord = uv.y / 0.95;
    float rowF = fract(rowCoord);
    float rowFw = fwidth(rowCoord);
    float stepShadow = mix(0.55, 1.0, smoothstep(0.0, 0.25 + rowFw, rowF));
    float seatCoord = uv.x / 0.55;
    float seatFw = fwidth(seatCoord);
    float seatGap = mix(1.0, 0.76 + 0.24 * smoothstep(0.08, 0.28, fract(seatCoord)),
                        1.0 - smoothstep(0.15, 0.65, seatFw));
    float aisleX = abs(fract(uv.x / 11.5) - 0.5) * 11.5;
    float isAisle = 1.0 - smoothstep(0.52, 0.68, aisleX);
    vec3 concreteStep = style.concreteTint.rgb * mix(0.58, 0.96, stepShadow);
    float stepNose = (1.0 - smoothstep(0.06, 0.16 + rowFw, rowF)) * (1.0 - smoothstep(0.15, 0.5, rowFw));
    concreteStep = mix(concreteStep, vec3(0.32, 0.26, 0.06), stepNose * 0.55 * style.strengths.z);
    float depthAo = mix(0.95, 0.38, clamp(uv.y / 22.0, 0.0, 1.0));
    albedo = mix(albedo * stepShadow * seatGap, concreteStep, isAisle) * depthAo;
    roughness = mix(0.68, 0.88, isAisle);
  }
  else if (mat == 2)  // Cantilevered steel roof underside with girders & trusses
  {
    float girderX = abs(fract(uv.x / 6.5) - 0.5) * 6.5;
    float isGirder = 1.0 - smoothstep(0.16, 0.30, girderX);
    float purlinY = abs(fract(uv.y / 3.2) - 0.5) * 3.2;
    float isPurlin = 1.0 - smoothstep(0.10, 0.19, purlinY);
    float rib = 0.88 + 0.12 * sin(uv.x * 8.0) * (1.0 - smoothstep(0.1, 0.5, fwidth(uv.x)));
    albedo *= rib * mix(1.0, 0.45, max(isGirder, isPurlin * 0.75));
    roughness = 0.55;
    spec = 0.08;
  }
  else if (mat == 3)  // Roof top cladding
  {
    float seamX = abs(fract(uv.x / 2.2) - 0.5);
    float fw = fwidth(uv.x) / 2.2;
    float seam = smoothstep(0.46 - fw, 0.50, seamX) * (1.0 - smoothstep(0.1, 0.4, fw));
    albedo *= mix(1.0, 0.76, seam);
    roughness = 0.48;
    spec = 0.08;
  }
  else if (mat == 4)  // Executive concourse glass boxes (dark glass + warm interior)
  {
    float paneX = abs(fract(uv.x / 1.9) - 0.5);
    float paneY = abs(fract(uv.y / 1.5) - 0.5);
    float mFw = max(fwidth(uv.x) / 1.9, fwidth(uv.y) / 1.5);
    float mullion = smoothstep(0.44 - mFw, 0.49, max(paneX, paneY)) * (1.0 - smoothstep(0.12, 0.45, mFw));
    float roomSeed = hash12(floor(vec2(uv.x / 5.7, world.x * 0.02 + world.y * 0.02)));
    float interiorGrad = smoothstep(0.1, 0.9, fract(uv.y / 1.8));
    if (day > 0.5)
    {
      albedo = mix(vec3(0.035, 0.052, 0.075), vec3(0.03, 0.032, 0.038), mullion);
      roughness = mix(0.12, 0.65, mullion);
      spec = mix(0.16, 0.04, mullion);
    }
    else
    {
      float litRoom = smoothstep(0.15, 0.95, roomSeed) * (0.35 + 0.65 * interiorGrad);
      albedo = vec3(0.025, 0.028, 0.035);
      emissive = style.windowNightGlow.rgb * litRoom * (1.0 - mullion);
      roughness = 0.20;
    }
  }
  else if (mat == 5)  // Floodlight steel lattice masts & goal stanchions
  {
    float band = abs(fract(uv.y / 2.5) - 0.5);
    float brace = 1.0 - smoothstep(0.42, 0.48, band);
    albedo *= mix(0.68, 1.05, brace);
    roughness = 0.42;
    spec = 0.14;
  }
  else if (mat == 6)  // Floodlight head bank (LED bulb matrix)
  {
    vec2 cell = fract(vec2(uv.x / 0.85, uv.y / 0.85)) - 0.5;
    float bulb = 1.0 - smoothstep(0.28, 0.36, length(cell));
    if (day > 0.5)
    {
      albedo = mix(vec3(0.06, 0.07, 0.09), vec3(0.38, 0.40, 0.42), bulb);
      roughness = mix(0.55, 0.18, bulb);
      spec = mix(0.06, 0.18, bulb);
    }
    else
    {
      albedo = vec3(0.05, 0.05, 0.06);
      emissive = vec3(1.0, 0.98, 0.93) * style.strengths.y * (0.22 + 0.78 * bulb);
      roughness = 0.35;
    }
  }
  else if (mat == 7)  // Cylindrical painted aluminum goalposts & corner poles
  {
    roughness = 0.25;
    spec = 0.06;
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
    // Compress extreme white/yellow linear luminance slightly so LEDs read crisply.
    vec3 balanced = boardCol / (vec3(1.0) + boardCol * 0.38);
    if (day > 0.5)
    {
      albedo = balanced * 0.55;
      emissive = balanced * 0.16;
      roughness = 0.36;
      spec = 0.06;
    }
    else
    {
      albedo = balanced * 0.12;
      emissive = balanced * style.strengths.x;
      roughness = 0.32;
    }
  }

  vec3 toEye = normalize(frame.eye.xyz - world);
  if (dot(n, toEye) < 0.0) n = -n;

  vec3 lit = shade(albedo, n, world, roughness, spec);

  // At night, stand architecture falls off naturally away from the floodlit pitch,
  // while roof undersides catch subtle upward pitch/stadium bounce so they never clip black.
  if (day < 0.5 && isStandStruct)
  {
    float pitchEdge = max(max(-world.x, world.x - 105.0), max(-world.y, world.y - 68.0));
    float standFalloff = mix(0.62, 0.32, smoothstep(6.0, 38.0, pitchEdge));
    lit *= standFalloff;
    if (mat == 2)
    {
      lit += albedo * vec3(0.55, 0.62, 0.72);
    }
    else if (mat == 1 || mat == 0)
    {
      lit += albedo * vec3(0.08, 0.10, 0.14);
    }
  }

  lit += emissive;
  outColor = opaqueOutput(lit, world);
}
