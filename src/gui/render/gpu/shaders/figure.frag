#version 450
#extension GL_GOOGLE_include_directive : require
#include "frame.glsl"
#include "lighting.glsl"

layout(set = 2, binding = 1) uniform sampler2D digitAtlas;

layout(set = 3, binding = 1, std140) uniform FigureStyle
{
  vec4 roughness;  // x kit, y skin, z boot, w ball
  vec4 detail;     // x fabric fold, y print contrast, z contact shadow, w skin wrap
} style;

layout(location = 0) in vec3 world;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 localRef;
layout(location = 3) in vec2 uv;
layout(location = 4) in vec4 colA;  // rgb primary, a regionId
layout(location = 5) in vec4 colB;  // rgb secondary, a gkFlag
layout(location = 6) in vec4 colC;  // rgb accent/print, a touchlineFlag (torso: two-tone shirt)
layout(location = 7) in vec4 meta;

layout(location = 0) out vec4 outColor;

// Sample a 1- or 2-digit squad number cleanly on the back of the jersey.
float sampleSquadNumber(vec2 backUv, int num)
{
  if (num <= 0 || num > 99) return 0.0;
  if (backUv.x < 0.0 || backUv.x > 1.0 || backUv.y < 0.0 || backUv.y > 1.0) return 0.0;
  if (num < 10)
  {
    float u = (backUv.x - 0.25) * 2.0;
    if (u < 0.0 || u > 1.0) return 0.0;
    return texture(digitAtlas, vec2((float(num) + u) * 0.1, 1.0 - backUv.y)).r;
  }
  int tens = num / 10;
  int ones = num % 10;
  if (backUv.x < 0.5)
  {
    float u = backUv.x * 2.0;
    return texture(digitAtlas, vec2((float(tens) + u) * 0.1, 1.0 - backUv.y)).r;
  }
  float u = (backUv.x - 0.5) * 2.0;
  return texture(digitAtlas, vec2((float(ones) + u) * 0.1, 1.0 - backUv.y)).r;
}

// Analytical truncated-icosahedron match-ball panels in local sphere space.
float icosaPatch(vec3 p)
{
  const float phi = 1.61803399;
  vec3 dirs[6] = vec3[](
      normalize(vec3(0.0, 1.0, phi)),
      normalize(vec3(0.0, -1.0, phi)),
      normalize(vec3(1.0, phi, 0.0)),
      normalize(vec3(-1.0, phi, 0.0)),
      normalize(vec3(phi, 0.0, 1.0)),
      normalize(vec3(phi, 0.0, -1.0)));
  float m = 0.0;
  for (int i = 0; i < 6; ++i)
  {
    m = max(m, abs(dot(p, dirs[i])));
  }
  return m;
}

void main()
{
  int region = int(colA.a + 0.5);
  vec3 n = normalize(normal);
  vec3 albedo = colA.rgb;
  float rough = style.roughness.x;
  float spec = 0.020;
  float skinMask = 0.0;
  float clothMask = 0.0;
  float wetness = clamp(frame.params.y, 0.0, 1.0);

  if (region == 1)  // Athletic knit football jersey torso
  {
    clothMask = 1.0;
    float z = localRef.z;  // -1 waist hem .. +1 collar top
    if (colC.a > 0.5)
    {
      // Broad front stripes; the back stays plain so the number is readable.
      float across = abs(fract(localRef.x * 1.5) - 0.5);
      float edge = max(fwidth(localRef.x) * 1.5, 0.01);
      float stripe = smoothstep(0.25 - edge, 0.25 + edge, across);
      albedo = mix(albedo, colB.rgb, stripe * smoothstep(-0.15, -0.05, localRef.y));
    }
    float weave = 0.975 + 0.025 * sin(uv.x * 180.0) * sin(z * 120.0);
    float crease = 1.0 + style.detail.x * (
        0.55 * sin(uv.x * 18.8 + z * 5.0) +
        0.45 * sin(uv.x * 31.4 - z * 7.2 + meta.w * 6.28));
    // Soft ambient occlusion at jersey hem & under armpits.
    float waistAo = mix(0.78, 1.0, smoothstep(-1.0, -0.76, z));
    float armpitAo = 1.0 - 0.14 * smoothstep(0.35, 0.72, z) * smoothstep(0.75, 1.05, abs(localRef.x));
    float jacquard = 0.965 + 0.035 * smoothstep(-0.2, 0.2, sin(localRef.x * 20.0));
    albedo *= weave * crease * waistAo * armpitAo * jacquard;

    // Clean, tight ribbed crew collar strictly around the neck opening
    // (fixed: strictly circular neck band + subtle genuine V-dip downward).
    float neckR = length(localRef.xy);
    float crewBand = smoothstep(0.90, 0.96, z) * (1.0 - smoothstep(0.38, 0.48, neckR));
    float frontVDip = (localRef.y > 0.20)
                          ? smoothstep(0.84, 0.92, z - abs(localRef.x) * 0.45) *
                                (1.0 - smoothstep(0.18, 0.28, abs(localRef.x))) *
                                (1.0 - smoothstep(0.94, 0.99, z))
                          : 0.0;
    albedo = mix(albedo, colB.rgb, clamp(max(crewBand, frontVDip), 0.0, 1.0) * 0.92);

    // Slim athletic side ventilation panel.
    float sidePanel = (abs(localRef.y) < 0.14 && abs(localRef.x) > 0.78 && z < 0.56) ? 1.0 : 0.0;
    albedo = mix(albedo, colB.rgb, sidePanel * 0.76);

    // Subtle woven club crest shield on left chest (+Y front, -X player left).
    int num = int(meta.x + 0.5);
    if (num > 0 && localRef.y > 0.25)
    {
      vec2 crestP = vec2((localRef.x + 0.42) / 0.11, (z - 0.46) / 0.12);
      float shield = max(abs(crestP.x), max(crestP.y, -crestP.y - 0.25 + abs(crestP.x) * 0.6));
      if (shield < 1.0)
      {
        float rim = smoothstep(0.68, 0.90, shield);
        float sash = smoothstep(-0.15, 0.15, crestP.x - crestP.y * 0.6);
        vec3 badge = mix(colA.rgb * 0.45 + vec3(0.02), colB.rgb, sash * 0.75);
        albedo = mix(badge, colC.rgb, rim * 0.85);
      }
    }

    // Crisp squad number printed on the back (-Y back: +X is left-to-right from behind!).
    if (num > 0 && localRef.y < -0.18)
    {
      vec2 numUv = vec2(localRef.x * 0.74 + 0.5, (z + 0.42) / 0.94);
      float ink = sampleSquadNumber(numUv, num);
      albedo = mix(albedo, colC.rgb, ink * style.detail.y);
      rough = mix(rough, 0.52, ink);
    }
  }
  else if (region == 2)  // Tailored athletic shorts pelvis
  {
    clothMask = 1.0;
    float fold = 0.96 + 0.04 * sin(uv.x * 24.0 + localRef.z * 4.0);
    float waistShadow = mix(1.0, 0.74, smoothstep(0.65, 0.98, localRef.z));
    if (abs(localRef.y) < 0.14 && abs(localRef.x) > 0.80)
    {
      albedo = mix(albedo, colB.rgb, 0.78);
    }
    albedo *= fold * waistShadow;
  }
  else if (region == 3)  // Seamless anatomical neck
  {
    skinMask = 1.0;
    rough = style.roughness.y;
    spec = 0.022;
    float chinAo = mix(1.0, 0.78, smoothstep(0.35, 0.95, localRef.z));
    float collarAo = mix(0.80, 1.0, smoothstep(-0.95, -0.35, localRef.z));
    albedo *= chinAo * collarAo;
  }
  else if (region == 4)  // Sculpted anatomical head & natural face
  {
    int hairStyle = int(meta.x + 0.5);
    bool hasBeard = meta.y > 0.5;
    vec3 p = normalize(localRef);
    skinMask = 1.0;
    rough = style.roughness.y;
    spec = 0.022;
    vec3 skinCol = colA.rgb;
    vec3 hairBase = colB.rgb * 0.44;
    float strand = valueNoise(vec2(atan(p.x, p.y) * 28.0, p.z * 18.0 + meta.z * 11.0));

    // Clean buzz/fade stubble on scalp under/around the 3D hair cap.
    float fadeLine = hairStyle == 4 ? 0.55 : (hairStyle == 1 ? 0.28 : 0.22);
    float backLine = hairStyle == 3 ? -0.50 : -0.22;
    float hairCut = mix(backLine, fadeLine, clamp(p.y * 0.5 + 0.5, 0.0, 1.0));
    float fadeStubble = smoothstep(hairCut - 0.14, hairCut + 0.08, p.z) *
                        (hairStyle == 4 ? 0.28 : 0.58);
    vec3 faceCol = mix(skinCol, hairBase * (0.85 + 0.30 * strand), fadeStubble);

    // Refined, understated natural facial features on anterior face (+Y).
    if (p.y > 0.35)
    {
      // Soft eyebrows.
      float browY = abs(p.z - 0.22);
      float browX = abs(abs(p.x) - 0.28);
      float brow = (1.0 - smoothstep(0.022, 0.050, browY)) * (1.0 - smoothstep(0.10, 0.16, browX));
      faceCol = mix(faceCol, hairBase * 0.75, brow * 0.58);

      // Subtle shaded eyes & sockets.
      vec2 eyeD = vec2((abs(p.x) - 0.28) / 0.095, (p.z - 0.09) / 0.060);
      float eyeR = length(eyeD);
      float socket = 1.0 - smoothstep(0.75, 1.9, eyeR);
      float pupil = 1.0 - smoothstep(0.28, 0.68, eyeR);
      faceCol *= mix(1.0, 0.86, socket * 0.50);
      faceCol = mix(faceCol, vec3(0.022, 0.018, 0.016), pupil * 0.80);

      // Subtle nose shadow, mouth, and natural cheek warmth.
      float underNose = (1.0 - smoothstep(0.025, 0.075, abs(p.z + 0.14))) *
                        (1.0 - smoothstep(0.07, 0.14, abs(p.x)));
      float mouth = (1.0 - smoothstep(0.018, 0.045, abs(p.z + 0.35))) *
                    (1.0 - smoothstep(0.11, 0.20, abs(p.x)));
      faceCol *= mix(1.0, 0.84, underNose * 0.45);
      faceCol = mix(faceCol, skinCol * vec3(0.74, 0.50, 0.46), mouth * 0.55);
      float cheek = 1.0 - smoothstep(0.15, 0.42, length(vec2(abs(p.x) - 0.42, p.z + 0.08)));
      faceCol *= mix(vec3(1.0), vec3(1.05, 0.94, 0.90), cheek * 0.32);
    }

    // Natural trimmed athletic beard / jawline stubble.
    if (hasBeard && p.y > 0.05 && p.z < -0.16 && p.z > -0.92)
    {
      float beardMask = smoothstep(0.05, 0.30, p.y) * smoothstep(-0.16, -0.34, p.z) *
                        (0.68 + 0.32 * strand);
      faceCol = mix(faceCol, hairBase * 0.88, beardMask * 0.68);
    }
    albedo = faceCol;
    skinMask = 1.0 - fadeStubble * 0.7;
  }
  else if (region == 5)  // 3D Sculpted Layered Hair Crown
  {
    vec3 p = normalize(localRef);
    float strand = valueNoise(vec2(atan(p.x, p.y) * 34.0, p.z * 22.0 + meta.z * 13.0));
    float fineStrand = valueNoise(vec2(atan(p.x, p.y) * 72.0, p.z * 38.0));
    float crownShade = mix(0.76, 1.12, smoothstep(-0.1, 0.85, p.z));
    albedo = colB.rgb * 0.42 * (0.76 + 0.32 * strand + 0.14 * fineStrand) * crownShade;
    rough = 0.74;
    spec = 0.042;
  }
  else if (region == 6)  // Continuous Leg: shorts leg -> bare thigh & knee -> high sock
  {
    float z = localRef.z;  // bind height 0.055 .. 0.965
    bool touchline = meta.w > 0.5;
    if (touchline)
    {
      clothMask = 1.0;
      albedo = colA.rgb * (0.95 + 0.05 * sin(uv.x * 16.0));
    }
    else
    {
      // Shorts hem at z = 0.682, high sock cuff top at z = 0.398.
      float inShorts = smoothstep(0.674, 0.690, z);
      float inSock = 1.0 - smoothstep(0.390, 0.406, z);
      float isSkin = clamp(1.0 - inShorts - inSock, 0.0, 1.0);

      // Shorts hem trim & side accent stripe.
      float hemTrim = inShorts * (1.0 - smoothstep(0.700, 0.720, z));
      float sideStripe = inShorts * smoothstep(0.74, 0.90, localRef.x) *
                         (1.0 - smoothstep(0.20, 0.34, abs(localRef.y)));
      vec3 shortsCol = mix(colA.rgb, meta.rgb, max(hemTrim * 0.62, sideStripe * 0.75));
      shortsCol *= 0.95 + 0.05 * sin(uv.x * 22.0 + z * 18.0);

      // Knitted football sock + folded top accent band.
      float sockBand = inSock * smoothstep(0.348, 0.358, z) * (1.0 - smoothstep(0.382, 0.392, z));
      float sockRib = 0.95 + 0.05 * sin(uv.x * 78.0);
      vec3 sockCol = mix(colC.rgb, meta.rgb, sockBand * 0.88) * sockRib;

      albedo = shortsCol * inShorts + colB.rgb * isSkin + sockCol * inSock;

      // Crisp natural occlusion shadow directly beneath the flared shorts hem & sock cuff.
      float shortsAo = 1.0 - 0.30 * (1.0 - inShorts) * smoothstep(0.615, 0.676, z);
      float cuffAo = 1.0 - 0.14 * (1.0 - inSock) * (1.0 - smoothstep(0.402, 0.435, z));
      albedo *= shortsAo * cuffAo;

      skinMask = isSkin;
      clothMask = 1.0 - isSkin;
      rough = mix(style.roughness.x, style.roughness.y, isSkin);
      spec = mix(0.018, 0.022, isSkin);
    }
  }
  else if (region == 7)  // Sleek sculpted football cleat
  {
    float sole = 1.0 - smoothstep(-0.66, -0.44, localRef.y);
    float diag = abs((localRef.z * 0.65 - localRef.y * 0.55) - 0.08);
    float stripe = (1.0 - smoothstep(0.07, 0.14, diag)) * (1.0 - sole);
    float laces = (1.0 - smoothstep(0.18, 0.28, abs(localRef.x))) *
                  smoothstep(-0.35, -0.10, localRef.z) * (1.0 - smoothstep(0.35, 0.55, localRef.z)) *
                  smoothstep(0.25, 0.55, localRef.y);
    albedo = mix(colA.rgb, colB.rgb, stripe * 0.72);
    albedo = mix(albedo, colB.rgb * 0.85, laces * 0.58);
    albedo = mix(albedo, colC.rgb, sole);
    rough = mix(style.roughness.z, 0.76, sole);
    spec = mix(0.065, 0.025, sole);
  }
  else if (region == 8)  // Continuous Arm + Hand/GK Glove (zero wrist seam!)
  {
    float z = localRef.z;  // bind height 0.78 fingertips .. 1.48 shoulder
    bool longSleeve = meta.w > 0.5;
    bool isGk = colB.a > 0.5;
    float inSleeve = longSleeve ? smoothstep(0.875, 0.895, z) : smoothstep(1.258, 1.274, z);
    float cuff = inSleeve * (longSleeve
                                 ? (1.0 - smoothstep(0.905, 0.925, z))
                                 : (1.0 - smoothstep(1.280, 1.300, z)));
    vec3 sleeveCol = mix(colA.rgb, meta.rgb, cuff * 0.78);
    sleeveCol *= 0.96 + 0.04 * sin(uv.x * 20.0 + z * 16.0);
    if (isGk)
    {
      float inGlove = 1.0 - smoothstep(0.870, 0.892, z);
      float strap = smoothstep(0.858, 0.876, z) * inGlove;
      vec3 gloveCol = mix(colC.rgb, meta.rgb, strap * 0.65);
      albedo = mix(sleeveCol, gloveCol, inGlove);
      clothMask = 1.0 - inGlove;
      rough = mix(style.roughness.x, 0.46, inGlove);
      spec = mix(0.018, 0.045, inGlove);
    }
    else
    {
      albedo = mix(colB.rgb, sleeveCol, inSleeve);
      float sleeveAo = longSleeve ? 1.0 : (1.0 - 0.26 * (1.0 - inSleeve) * smoothstep(1.210, 1.262, z));
      albedo *= sleeveAo;
      skinMask = 1.0 - inSleeve;
      clothMask = inSleeve;
      rough = mix(style.roughness.y, style.roughness.x, inSleeve);
      spec = mix(0.022, 0.018, inSleeve);
    }
  }
  else if (region == 10)  // Thermally-bonded geodesic match football
  {
    vec3 p = normalize(localRef);
    float patchVal = icosaPatch(p);
    float fw = max(fwidth(patchVal), 0.004);
    float pentagon = smoothstep(0.905 - fw, 0.915 + fw, patchVal);
    float ring = smoothstep(0.885 - fw, 0.895, patchVal) * (1.0 - smoothstep(0.902, 0.912 + fw, patchVal));
    float seam = smoothstep(0.790 - fw, 0.798, patchVal) * (1.0 - smoothstep(0.802, 0.812 + fw, patchVal));
    float winterBall = smoothstep(0.25, 0.65, frame.weather.y);
    vec3 baseCol = mix(colA.rgb, vec3(0.96, 0.34, 0.025), winterBall);
    vec3 patchCol = mix(colB.rgb, vec3(0.035, 0.055, 0.14), winterBall);
    albedo = mix(baseCol, patchCol, pentagon * 0.92);
    albedo = mix(albedo, colC.rgb, ring * 0.85);
    albedo *= mix(1.0, 0.56, seam);
    rough = style.roughness.w * mix(1.0, 0.55, wetness);
    spec = mix(0.055, 0.095, wetness);
  }

  rough *= mix(1.0, 0.72, wetness);
  float primaryVis = 1.0;
  vec3 lit = shadeEx(albedo, n, world, rough, spec, true, primaryVis);

  vec3 toEye = normalize(frame.eye.xyz - world);
  float nv = clamp(dot(n, toEye), 0.0, 1.0);
  // Warm subtle skin subsurface scatter wrap (eliminates glossy plastic look).
  if (skinMask > 0.01)
  {
    vec4 p0 = frame.lightPosition[0];
    vec3 l0 = p0.w > 0.5 ? normalize(p0.xyz - world) : p0.xyz;
    float wrap = clamp((dot(n, l0) + 0.52) / 1.52, 0.0, 1.0) - max(dot(n, l0), 0.0);
    lit += albedo * vec3(1.15, 0.62, 0.44) * frame.lightColor[0].rgb *
           (max(wrap, 0.0) * primaryVis * skinMask * style.detail.w);
  }
  // Matte knit jersey micro-fuzz rim sheen under floodlights & stadium sky.
  if (clothMask > 0.01)
  {
    float rim = pow(1.0 - nv, 3.0);
    lit += albedo * (frame.skyAmbient.rgb + vec3(0.04, 0.045, 0.05)) * (rim * 0.30 * clothMask);
  }

  outColor = opaqueOutput(lit, world);
}
