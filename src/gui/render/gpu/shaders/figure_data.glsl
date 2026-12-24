// What the CPU says about each figure; mirrors FigureInstance.
struct BoneMat
{
  vec4 r0;
  vec4 r1;
  vec4 r2;
};

struct FigureInstance
{
  BoneMat bones[13];
  vec4 shirt;   // rgb shirt, a squadNumber
  vec4 trim;    // rgb trim, a goalkeeper
  vec4 shorts;  // rgb shorts, a touchline
  vec4 socks;   // rgb socks, a hairStyle
  vec4 skin;    // rgb skin, a beard
  vec4 hair;    // rgb hair, a seed
  vec4 boots;   // rgb boots, a isBall
  vec4 hands;   // rgb hands/gloves, a whose detailed head
  vec4 print;   // rgb print, a two-tone shirt
  vec4 face;    // xy gaze (metres), z lids shut, w mouth open
  vec4 mood;    // x -1 crushed .. 1 beaming, y skin photo
};

layout(set = 0, binding = 0, std430) readonly buffer Figures
{
  FigureInstance figures[];
};

vec3 applyBonePos(BoneMat m, vec3 p)
{
  vec4 p4 = vec4(p, 1.0);
  return vec3(dot(m.r0, p4), dot(m.r1, p4), dot(m.r2, p4));
}

vec3 applyBoneDir(BoneMat m, vec3 n)
{
  return vec3(dot(m.r0.xyz, n), dot(m.r1.xyz, n), dot(m.r2.xyz, n));
}
