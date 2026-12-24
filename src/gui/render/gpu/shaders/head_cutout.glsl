// Where the cards of hair, brows and lashes are there at all: the picture,
// the motion and the shadows must agree on it. Needs frame.glsl before it.

// How much of this spot strands cover; `strand` is the sheet there.
float hairMass(sampler2D sheet, vec2 uv, out vec4 strand)
{
  float level = clamp(textureQueryLod(sheet, uv).y, 0.0, 4.0);
  strand = textureLod(sheet, uv, level);
  // Smaller pictures average the strands away: keep the mass of the hair.
  return clamp(strand.a * (1.0 + 0.22 * level), 0.0, 1.0);
}

// How many of the pixel's samples the card fills. `sheet`: x samples a pixel,
// y pictures in the hair sheet; `order` changes by pixel.
int hairSamples(float cover, int tile, int hairCuts, vec4 sheet, out float order)
{
  bool isHair = tile < hairCuts;
  bool isLash = tile == int(sheet.y + 0.5) - 1;
  if (!isHair) cover *= isLash ? 0.62 : 0.72;  // brows let the skin through
  float soft = max(fwidth(cover), isHair ? 0.35 : 0.80);
  cover = clamp((cover - 0.45) / soft + 0.5, 0.0, 1.0);
  // Soft edges: only a share of the samples; which ones changes by pixel.
  order = fract(hash12(gl_FragCoord.xy) + frame.quality.y * 0.618034);
  return int(cover * floor(sheet.x + 0.5) + (frame.quality.y > 0.5 ? order : mix(0.25, 0.75, order)));
}
