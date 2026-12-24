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
layout(location = 8) flat in int part;
layout(location = 9) flat in vec4 life;  // xy gaze, z lids shut, w mouth open

layout(location = 0) out vec4 outColor;

// Sample a 1- or 2-digit squad number cleanly on the back of the jersey.
float sampleSquadNumber(vec2 backUv, int num, vec2 dx, vec2 dy)
{
  if (num <= 0 || num > 99) return 0.0;
  if (backUv.x < 0.0 || backUv.x > 1.0 || backUv.y < 0.0 || backUv.y > 1.0) return 0.0;
  if (num < 10)
  {
    float u = (backUv.x - 0.25) * 2.0;
    if (u < 0.0 || u > 1.0) return 0.0;
    return textureGrad(digitAtlas, vec2((float(num) + u) * 0.1, 1.0 - backUv.y), dx, dy).r;
  }
  int tens = num / 10;
  int ones = num % 10;
  if (backUv.x < 0.5)
  {
    float u = backUv.x * 2.0;
    return textureGrad(digitAtlas, vec2((float(tens) + u) * 0.1, 1.0 - backUv.y), dx, dy).r;
  }
  float u = (backUv.x - 0.5) * 2.0;
  return textureGrad(digitAtlas, vec2((float(ones) + u) * 0.1, 1.0 - backUv.y), dx, dy).r;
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

// Normal of a surface raised by `height` metres (screen-space surface
// gradient), fading out once the relief is finer than a pixel.
vec3 relief(vec3 n, float height)
{
  vec3 dx = dFdx(world);
  vec3 dy = dFdy(world);
  vec3 r1 = cross(dy, n);
  vec3 r2 = cross(n, dx);
  float det = dot(dx, r1);
  vec3 gradient = sign(det) * (dFdx(height) * r1 + dFdy(height) * r2);
  float seen = 1.0 - smoothstep(0.006, 0.020, length(dx) + length(dy));
  return normalize(mix(n, normalize(abs(det) * n - gradient + n * 1e-9), seen));
}

// Soft folds of hanging cloth, in metres.
float folds(vec2 p, float seed)
{
  p += seed * 17.0;
  float warp = valueNoise(p * 0.9);
  float broad = valueNoise(p + vec2(warp * 1.8, warp));
  float fine = valueNoise(p * 2.7 + vec2(warp * 2.0, -warp));
  return broad * 0.0190 + fine * 0.0060;
}

float sq(float v) { return v * v; }

// Dark hair must keep some colour to read as hair and not as a hole.
vec3 hairColour(vec3 c) { return c * 0.50 + vec3(0.0030, 0.0022, 0.0016); }

// Skin, eyes, brows, lips and beard of the head at p (metres from its centre,
// +y the face). `line` is the height above the hairline; 2 and up are ears.
vec3 paintFace(vec3 p, float line, float grain, inout float rough, inout float spec, inout float skinMask)
{
  int hairStyle = int(meta.x + 0.5);
  float seed = meta.z;
  float joy = meta.w;
  vec3 skin = colA.rgb;
  vec3 hair = hairColour(colB.rgb);
  float light = dot(skin, vec3(0.3, 0.6, 0.1));
  float side = abs(p.x);
  float aa = clamp(grain * 0.5, 0.00025, 0.004);  // half a pixel, in metres
  float mottle = fbm(p.xz * 85.0 + p.y * 60.0 + seed * 40.0);
  vec3 col = skin * (0.90 + 0.20 * mottle);

  if (line > 0.95)
  {
    // Ear: redder, dark in the bowl, lit on the rim.
    float rim = abs(line - 2.0);
    col *= vec3(1.04, 0.86, 0.82) * mix(0.55, 1.0, smoothstep(0.25, 0.80, rim));
    return col;
  }

  float face = smoothstep(0.020, 0.055, p.y);
  // Blood close to the skin: cheeks and nose; a sallow brow.
  float flush = exp(-0.5 * (sq((side - 0.043) / 0.016) + sq((p.z + 0.026) / 0.014))) +
                0.8 * exp(-0.5 * (sq(p.x / 0.013) + sq((p.z + 0.037) / 0.010)));
  col *= mix(vec3(1.0), vec3(1.08, 0.86, 0.80), clamp(flush, 0.0, 1.0) * face * (0.45 + 0.35 * life.w));

  // Baked shade: sockets, beside and under the nose, under the lip and jaw.
  float socket = exp(-0.5 * (sq((side - 0.0285) / 0.015) + sq((p.z - 0.0065) / 0.0090)));
  float flank = exp(-0.5 * (sq((side - 0.0165) / 0.0042) + sq((p.z + 0.0345) / 0.0085)));
  float underNose = exp(-0.5 * (sq(p.x / 0.012) + sq((p.z + 0.0480) / 0.0036)));
  float underLip = exp(-0.5 * (sq(p.x / 0.015) + sq((p.z + 0.0800) / 0.0034)));
  col *= 1.0 - face * (0.30 * socket + 0.24 * flank + 0.20 * underNose + 0.26 * underLip);
  col *= mix(0.62, 1.0, smoothstep(-0.108, -0.094, p.z));

  if (face > 0.01)
  {
    // Smile lines from the nose past the mouth.
    float foldX = 0.0185 + (-0.040 - p.z) * 0.42;
    float fold = (1.0 - smoothstep(0.0008, 0.0042, abs(side - foldX))) *
                 smoothstep(-0.070, -0.060, p.z) * (1.0 - smoothstep(-0.046, -0.036, p.z));
    col *= 1.0 - fold * face * (0.13 + 0.22 * max(joy, 0.0));

    // Eyes: an almond opening whose upper lid closes for a blink.
    vec2 e = vec2(side - 0.0310, p.z - 0.0025);
    float t = clamp(e.x / 0.0142, -1.0, 1.0);
    float arch = 1.0 - t * t;
    float tilt = 0.0008 * t;
    float squint = clamp(0.30 * max(joy, 0.0) + 0.15 * frame.params.x, 0.0, 0.5);
    float upper = tilt + 0.0058 * pow(arch, 0.75) * (1.0 - 0.35 * squint);
    float lower = tilt - 0.0042 * arch * (1.0 - 0.5 * squint);
    upper = mix(upper, lower + 0.0004, life.z);
    float inside = smoothstep(-aa, aa, upper - e.y) * smoothstep(-aa, aa, e.y - lower) *
                   smoothstep(-aa, aa, 0.0138 - abs(e.x));
    // Which way both eyes look: x runs to his right on both sides.
    vec2 gaze = vec2(life.x * sign(p.x), life.y);
    vec2 toIris = e - gaze - vec2(0.0, 0.0004);
    float d = length(toIris);
    vec3 eye = vec3(0.50, 0.46, 0.43) * (1.0 - 0.30 * abs(t));
    vec3 irisCol = fract(seed * 53.0) > 0.70 && light > 0.16 ? vec3(0.070, 0.115, 0.135)
                   : (fract(seed * 53.0) > 0.45 && light > 0.12 ? vec3(0.075, 0.060, 0.022)
                                                                : vec3(0.036, 0.017, 0.008));
    irisCol *= 0.65 + 0.7 * smoothstep(0.0018, 0.0052, d);
    eye = mix(eye, irisCol, 1.0 - smoothstep(0.0058 - aa, 0.0058 + aa, d));
    eye = mix(eye, vec3(0.004), 1.0 - smoothstep(0.0024 - aa, 0.0024 + aa, d));
    // Shade of the upper lid, a wet glint.
    eye *= mix(0.45, 1.0, smoothstep(0.0, 0.0040, upper - e.y));
    float glint = 1.0 - smoothstep(0.0006, 0.0014 + aa, length(toIris - vec2(0.0016 * sign(p.x), 0.0020)));
    eye += vec3(0.55) * glint * (1.0 - smoothstep(0.0003, 0.0012, aa));
    float lash = (1.0 - smoothstep(0.0007, 0.0015 + aa, abs(e.y - upper))) *
                 smoothstep(-aa, aa, 0.0146 - abs(e.x));
    float crease = (1.0 - smoothstep(0.0005, 0.0016 + aa, abs(e.y - tilt - 0.0058 * pow(arch, 0.75) - 0.0030))) *
                   smoothstep(0.0, 0.3, arch);
    float bag = (1.0 - smoothstep(0.0010, 0.0032, abs(e.y - tilt + 0.0042 * arch + 0.0040))) * smoothstep(0.0, 0.5, arch);
    col *= 1.0 - 0.30 * crease * face - 0.12 * bag * face;
    col = mix(col, eye, inside * face);
    col = mix(col, vec3(0.010, 0.007, 0.005), lash * 0.80 * face);
    rough = mix(rough, 0.12, inside * face);
    spec = mix(spec, 0.045, inside * face);
    skinMask *= 1.0 - inside * face;

    // Brows: hairs in a tapering arc, drawn together when he is down.
    float b = clamp((side - 0.0125) / 0.0330, 0.0, 1.0);
    float browZ = 0.0168 + 0.0050 * sin(b * 2.5) - 0.0030 * b + 0.0016 * (fract(seed * 7.9) - 0.5) +
                  0.0022 * joy * (1.0 - 2.0 * b) * step(joy, 0.0) * -1.0;
    float browHalf = mix(0.0031, 0.0012, b) * (0.80 + 0.50 * fract(seed * 23.0));
    float browHair = 0.70 + 0.50 * valueNoise(vec2(p.x * 1500.0 + p.z * 900.0, p.z * 500.0)) ;
    float brow = (1.0 - smoothstep(browHalf - aa, browHalf + 0.0010 + aa, abs(p.z - browZ))) *
                 smoothstep(0.0095, 0.0145, side) * (1.0 - smoothstep(0.0420, 0.0470, side));
    col = mix(col, hair * 0.75, clamp(brow * browHair, 0.0, 1.0) * 0.82 * face);

    // Nostrils.
    float nostril = 1.0 - smoothstep(0.55, 1.25, length(vec2((side - 0.0062) / 0.0036, (p.z + 0.0455) / 0.0020)));
    col *= 1.0 - 0.78 * nostril * face;

    // Lips, darker above than below; teeth and dark inside when they part.
    float w = clamp(side / 0.0240, 0.0, 1.0);
    float m = p.z + 0.0652;
    float top = 0.0068 * (1.0 - pow(w, 2.2)) - 0.0012 * exp(-sq(side / 0.0032));
    float bottom = -0.0088 * (1.0 - pow(w, 2.6));
    float lips = smoothstep(-0.0010 - aa, aa, top - m) * smoothstep(-0.0010 - aa, aa, m - bottom) * step(side, 0.0245);
    vec3 lipCol = skin * mix(vec3(0.95, 0.56, 0.52), vec3(0.78, 0.44, 0.42), step(0.0, m));
    lipCol = mix(lipCol, skin * vec3(0.72, 0.55, 0.52), smoothstep(0.16, 0.05, light));
    col = mix(col, lipCol, lips * 0.72 * face);
    rough = mix(rough, 0.42, lips * face);
    float parting = (1.0 - smoothstep(0.0005, 0.0013 + aa, abs(m))) * (1.0 - smoothstep(0.0225, 0.0250, side));
    vec3 inner = mix(vec3(0.022, 0.006, 0.005), vec3(0.42, 0.40, 0.36),
                     smoothstep(0.05, 0.35, life.w) * step(0.0002, m) * (1.0 - smoothstep(0.55, 0.75, w)));
    col = mix(col, mix(skin * vec3(0.24, 0.12, 0.11), inner, smoothstep(0.05, 0.30, life.w)), parting * face * 0.92);
  }

  // Hair growing out of the skin: scalp under the hair, sideburns, beard.
  float scalp = smoothstep(-0.001, 0.008, line);
  float stubble = 0.75 + 0.5 * valueNoise(p.xz * 900.0 + p.y * 700.0);
  col = mix(col, hair, scalp * (hairStyle == 4 ? 0.30 : 0.80) * stubble);
  bool beard = meta.y > 0.5;
  float jawLine = smoothstep(-0.034, -0.050, p.z + 0.35 * max(0.048 - side, 0.0)) * smoothstep(-0.012, 0.010, p.y);
  float moustache = smoothstep(0.0275, 0.0225, side) * smoothstep(-0.0590, -0.0565, p.z) *
                    (1.0 - smoothstep(-0.0510, -0.0485, p.z)) * face;
  float lipGap = face * smoothstep(1.35, 0.95, length(vec2(side / 0.0245, (p.z + 0.0660) / 0.0098)));
  float grows = clamp(max(jawLine, moustache) * (1.0 - lipGap), 0.0, 1.0);
  // Everybody has a trace of it; some wear it.
  float amount = beard ? 0.86 : 0.17 * fract(seed * 61.0) * smoothstep(0.30, 0.02, dot(hair, vec3(0.6)));
  col = mix(col, hair * 0.9, clamp(grows * amount * stubble, 0.0, 0.92));
  skinMask *= 1.0 - max(scalp * 0.7, grows * amount * 0.7);

  // Pores catch the light unevenly; sweat after a sprint.
  float pores = valueNoise(p.xz * 1400.0 + p.y * 900.0);
  col *= 1.0 + (pores - 0.5) * 0.09 * (1.0 - smoothstep(0.0008, 0.0025, grain));
  if (rough > 0.45) rough = clamp(rough - 0.06 + 0.10 * pores - 0.16 * life.w, 0.34, 0.9);
  return col;
}

void main()
{
  int region = part;
  // Continuous gradients: the lookup jumps from one digit to the next.
  vec2 printDx = vec2(dFdx(localRef.x) * 0.148, -dFdx(localRef.z) / 0.94);
  vec2 printDy = vec2(dFdy(localRef.x) * 0.148, -dFdy(localRef.z) / 0.94);
  // Metres per pixel: finer detail appears as the camera closes in.
  float grain = length(fwidth(world));
  float closeUp = 1.0 - smoothstep(0.0022, 0.0060, grain);
  vec3 n = normalize(normal);
  vec3 albedo = colA.rgb;
  float rough = style.roughness.x;
  float spec = 0.020;
  float skinMask = 0.0;
  float clothMask = 0.0;
  float wetness = clamp(frame.params.y, 0.0, 1.0);
  float height = 0.0;  // relief of cloth and body in metres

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
    // Folds fall from the shoulders and bunch above the hem.
    height = folds(vec2(localRef.x * 2.1 + z * 0.9, z * 1.5 - abs(localRef.x) * 1.2 +
                        localRef.y * 0.8), meta.w) *
             mix(1.35, 0.55, smoothstep(-0.7, 0.7, z));
    albedo *= weave * crease * waistAo * armpitAo * jacquard;
    if (closeUp > 0.01)
    {
      // Knit holes, side and shoulder seams, and the double-stitched hem.
      vec2 knit = vec2(uv.x * 190.0, z * 52.0);
      knit.x += 0.5 * mod(floor(knit.y), 2.0);
      float hole = 1.0 - smoothstep(0.12, 0.34, length(fract(knit) - 0.5));
      float seam = 1.0 - smoothstep(0.006, 0.022, abs(localRef.y + 0.10)) ;
      seam *= step(0.5, abs(localRef.x));
      float stitch = (1.0 - smoothstep(0.004, 0.014, abs(abs(z + 0.93) - 0.022))) *
                     smoothstep(-0.2, 0.2, sin(uv.x * 900.0));
      albedo *= 1.0 - closeUp * (0.20 * hole + 0.30 * seam + 0.28 * stitch);
      height -= seam * 0.0012 * closeUp;
    }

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
      vec2 crestP = vec2((localRef.x + 0.42) / 0.075, (z - 0.50) / 0.085);
      float shield = max(abs(crestP.x), max(crestP.y, -crestP.y - 0.25 + abs(crestP.x) * 0.6));
      if (shield < 1.0)
      {
        float rim = smoothstep(0.68, 0.90, shield);
        float sash = smoothstep(-0.15, 0.15, crestP.x - crestP.y * 0.6);
        vec3 badge = mix(colC.rgb * 0.75, colB.rgb * 0.45 + colA.rgb * 0.20, sash);
        albedo = mix(badge, colC.rgb, rim * 0.85);
      }
    }

    // Crisp squad number printed on the back (-Y back: +X is left-to-right from behind!).
    if (num > 0 && localRef.y < -0.18)
    {
      vec2 numUv = vec2(localRef.x * 0.74 + 0.5, (z + 0.42) / 0.94);
      float ink = sampleSquadNumber(numUv, num, printDx, printDy);
      albedo = mix(albedo, colC.rgb, ink * style.detail.y);
      rough = mix(rough, 0.52, ink);
    }
  }
  else if (region == 2)  // Tailored athletic shorts pelvis
  {
    clothMask = 1.0;
    height = folds(vec2(localRef.x * 2.4, localRef.z * 1.2 + localRef.y), 0.37);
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
  else if (region == 4)  // Head
  {
    skinMask = 1.0;
    rough = style.roughness.y;
    spec = 0.026;
    albedo = paintFace(localRef * 0.1, uv.y, grain, rough, spec, skinMask);
  }
  else if (region == 5)  // Hair
  {
    vec3 p = localRef * 0.1;
    float around = atan(p.x, p.y + 0.01);
    // Strands run from the crown down.
    float lock_ = valueNoise(vec2(around * 11.0 + meta.z * 31.0, p.z * 34.0));
    float strand = valueNoise(vec2(around * 62.0 + lock_ * 2.0, p.z * 55.0 + meta.z * 13.0));
    float fine = valueNoise(vec2(around * 190.0 + lock_ * 3.0, p.z * 90.0));
    // On the crown they fall outwards instead of meeting in a point.
    float crown = smoothstep(0.052, 0.085, p.z);
    vec2 combed = vec2(p.x * 520.0 + lock_ * 2.0, p.y * 90.0 + meta.z * 13.0);
    strand = mix(strand, valueNoise(combed), crown);
    fine = mix(fine, valueNoise(combed * vec2(2.7, 1.8)), crown);
    float root = smoothstep(-0.002, 0.020, uv.y);
    albedo = hairColour(colB.rgb) * (0.55 + 0.38 * lock_ + 0.42 * strand + 0.25 * fine * closeUp) *
             mix(0.62, 1.0, root);
    height = (lock_ * 0.0016 + strand * 0.0007);
    rough = 0.52;
    spec = 0.040;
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

      // Loose shorts, ribbed socks over shin pads, kneecap and thigh muscle.
      vec2 kneeAt = vec2(localRef.x * 1.1, (z - 0.478) / 0.042);
      float knee = (localRef.y > 0.0) ? exp(-dot(kneeAt, kneeAt) * 1.6) * 0.0075 : 0.0;
      float quad = max(localRef.y, 0.0) * 0.0035 *
                   (cos(localRef.x * 6.0) * 0.5 + 0.5) * smoothstep(0.52, 0.60, z);
      height = folds(vec2(localRef.x * 1.8 + z * 5.0, z * 9.0 + localRef.y * 1.4), 0.71) * inShorts +
               (knee + quad) * isSkin +
               (sin(uv.x * 201.0) * 0.00010 +
                smoothstep(0.35, 0.95, localRef.y) * smoothstep(0.12, 0.17, z) *
                    (1.0 - smoothstep(0.31, 0.36, z)) * 0.0035) * inSock;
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
    height = folds(vec2(localRef.x * 1.5 + z * 7.0, z * 13.0 + localRef.y * 1.3), 0.13) * inSleeve * 0.8;
    // Fingers darken towards the palm and between each other.
    float fingers = 1.0 - smoothstep(0.826, 0.846, z);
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
      albedo *= mix(vec3(1.0), vec3(0.90, 0.80, 0.76), fingers);
      albedo *= 1.0 - 0.22 * fingers * abs(localRef.y);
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

  if (skinMask > 0.5 && closeUp > 0.01 && region != 4)
  {
    // Pores and faint mottling.
    float pores = valueNoise(localRef.xy * 95.0 + localRef.z * 61.0);
    albedo *= 1.0 + (pores - 0.5) * 0.10 * closeUp;
    rough = mix(rough, 0.56, closeUp * 0.7);
  }
  n = relief(n, height);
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
