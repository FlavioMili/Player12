// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/widgets/face.h"

#include <imgui.h>

#include <cmath>
#include <numbers>

#include "gui/widgets/theme.h"

namespace
{
constexpr float PI = std::numbers::pi_v<float>;
constexpr std::uint32_t EYE_WHITE = 0xF2EFEA;
constexpr std::uint32_t PUPIL = 0x14100E;

ImU32 colour(std::uint32_t rgb, float shade = 1.0f, int alpha = 255)
{
  const auto channel = [rgb, shade](int shift)
  {
    return static_cast<int>(static_cast<float>((rgb >> shift) & 0xFFU) * shade);
  };
  return IM_COL32(channel(16), channel(8), channel(0), alpha);
}

/** Drawing in face units: (0, 0) is the top left, (1, 1) the bottom right. */
struct Canvas
{
  ImDrawList* list;
  ImVec2 origin;
  float size;

  ImVec2 at(float x, float y) const
  {
    return {origin.x + x * size, origin.y + y * size};
  }
  void ellipse(float x, float y, float rx, float ry, ImU32 fill) const
  {
    list->AddEllipseFilled(at(x, y), ImVec2(rx * size, ry * size), fill);
  }
  /** Half ellipse: upper when @p upper, lower otherwise. */
  void half(float x, float y, float rx, float ry, bool upper, ImU32 fill) const
  {
    list->PathEllipticalArcTo(at(x, y), ImVec2(rx * size, ry * size), 0.0f,
                              upper ? PI : 0.0f, upper ? 2.0f * PI : PI);
    list->PathFillConvex(fill);
  }
  void line(float x0, float y0, float x1, float y1, ImU32 stroke,
            float width) const
  {
    list->AddLine(at(x0, y0), at(x1, y1), stroke, width * size);
  }
};

void drawHair(const Canvas& face, const PlayerFace::Spec& spec,
              float half_width, float top, ImU32 hair)
{
  using PlayerFace::HairStyle;
  using PlayerFace::HairTexture;

  const bool shaved = spec.style == HairStyle::Shaved;
  const bool coiled = spec.texture == HairTexture::Coiled;

  // Hair on top; a receding hairline shows more forehead.
  const float hairline = 0.34f - 0.09f * spec.recession;
  float volume = 0.04f;
  if (shaved)
  {
    volume = 0.0f;
  }
  else if (coiled)
  {
    volume = 0.07f;
  }
  const ImU32 top_hair = shaved ? colour(spec.hair, 1.0f, 110) : hair;
  face.half(0.5f, hairline, half_width + 0.005f + volume * 0.4f,
            hairline - top + volume, true, top_hair);
  if (!shaved)
  {
    // Sideburns.
    for (const float side : {-1.0f, 1.0f})
      face.line(0.5f + side * (half_width - 0.012f), hairline - 0.01f,
                0.5f + side * (half_width - 0.012f), 0.46f, hair, 0.035f);
    if (spec.style == HairStyle::Fringe && spec.recession < 0.3f)
      face.half(0.47f, hairline - 0.005f, half_width * 0.7f, 0.06f, false,
                hair);
    if (spec.style == HairStyle::Swept)
      face.ellipse(0.55f, top + 0.02f, half_width * 0.75f, 0.075f, hair);
    // Curls and waves break the outline.
    if (coiled || spec.texture == HairTexture::Wavy)
    {
      constexpr int CURLS = 9;
      const float radius = coiled ? 0.045f : 0.028f;
      for (int i = 0; i < CURLS; ++i)
      {
        const float angle = PI + PI * (static_cast<float>(i) + 0.5f) / CURLS;
        face.ellipse(0.5f + std::cos(angle) * half_width,
                     hairline + std::sin(angle) * (hairline - top + volume),
                     radius, radius, hair);
      }
    }
  }
}
}  // namespace

namespace UI
{
void playerFace(const PlayerFace::Spec& spec, float size)
{
  using PlayerFace::Beard;
  using PlayerFace::HairStyle;

  const Canvas face{ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(),
                    size};
  ImGui::Dummy(ImVec2(size, size));
  face.list->AddRectFilled(face.origin, face.at(1.0f, 1.0f),
                           Theme::toU32(Theme::palette().raised), 0.12f * size);
  face.list->PushClipRect(face.origin, face.at(1.0f, 1.0f), true);

  const float half_width = 0.23f + 0.07f * spec.head_width;
  const float top = 0.17f;
  const float middle = 0.47f;
  const float chin = 0.80f;
  const ImU32 skin = colour(spec.skin);
  const ImU32 shadow = colour(spec.skin, 0.78f);
  const ImU32 hair = colour(spec.hair);
  // Long hair falls behind the head.
  if (spec.style == HairStyle::Long)
    face.ellipse(0.5f, middle + 0.02f, half_width + 0.08f, 0.38f, hair);

  // Shoulders, neck and ears.
  face.half(0.5f, 1.03f, 0.42f, 0.22f, true,
            Theme::toU32(Theme::palette().accent));
  face.list->AddRectFilled(face.at(0.40f, 0.66f), face.at(0.60f, 0.86f), shadow,
                           0.05f * size);
  const float ear = 0.045f + 0.025f * spec.ears;
  face.ellipse(0.5f - half_width, middle + 0.03f, ear, ear * 1.4f, skin);
  face.ellipse(0.5f + half_width, middle + 0.03f, ear, ear * 1.4f, skin);

  // Skull, then a jaw that narrows towards the chin.
  face.half(0.5f, middle, half_width, middle - top, true, skin);
  const float jaw = half_width * (0.55f + 0.30f * spec.jaw);
  face.list->PathLineTo(face.at(0.5f - half_width, middle - 0.005f));
  face.list->PathLineTo(face.at(0.5f + half_width, middle - 0.005f));
  face.list->PathLineTo(face.at(0.5f + half_width * 0.94f, 0.62f));
  face.list->PathLineTo(face.at(0.5f + jaw, 0.73f));
  face.list->PathLineTo(face.at(0.5f + jaw * 0.45f, chin));
  face.list->PathLineTo(face.at(0.5f - jaw * 0.45f, chin));
  face.list->PathLineTo(face.at(0.5f - jaw, 0.73f));
  face.list->PathLineTo(face.at(0.5f - half_width * 0.94f, 0.62f));
  face.list->PathFillConvex(skin);

  // Beard under the mouth and nose.
  if (spec.beard == Beard::Stubble || spec.beard == Beard::Full)
    face.half(0.5f, 0.66f, jaw + 0.02f,
              spec.beard == Beard::Full ? 0.17f : 0.14f, false,
              colour(spec.hair, 1.0f, spec.beard == Beard::Full ? 255 : 80));
  if (spec.beard == Beard::Goatee)
    face.ellipse(0.5f, 0.75f, 0.075f, 0.055f, hair);

  // Eyes and brows.
  const float spread = 0.095f + 0.035f * spec.eye_spacing;
  const float eye = 0.032f + 0.012f * spec.eye_size;
  const float brow = 0.014f + 0.018f * spec.brows;
  for (const float side : {-1.0f, 1.0f})
  {
    const float x = 0.5f + side * spread;
    face.ellipse(x, 0.49f, eye * 1.35f, eye * 0.8f, colour(EYE_WHITE));
    face.ellipse(x, 0.49f, eye * 0.68f, eye * 0.72f, colour(spec.eyes));
    face.ellipse(x, 0.49f, eye * 0.3f, eye * 0.32f, colour(PUPIL));
    face.line(x - 0.05f, 0.43f, x + 0.05f, 0.43f, colour(spec.hair, 0.8f),
              brow);
  }

  // Nose and mouth.
  const float nose = 0.025f + 0.03f * spec.nose;
  face.line(0.5f, 0.52f, 0.5f - nose * 0.4f, 0.61f, shadow, 0.014f);
  face.line(0.5f - nose * 0.4f, 0.61f, 0.5f + nose, 0.61f, shadow, 0.018f);
  const float mouth = 0.06f + 0.045f * spec.mouth;
  face.line(0.5f - mouth, 0.695f, 0.5f + mouth, 0.695f,
            colour(spec.skin, 0.55f), 0.022f);

  // Age.
  if (spec.lines > 0.0f)
  {
    const ImU32 crease =
        colour(spec.skin, 0.6f, static_cast<int>(180.0f * spec.lines));
    face.line(0.40f, 0.33f, 0.60f, 0.33f, crease, 0.008f);
    face.line(0.40f, 0.62f, 0.37f, 0.70f, crease, 0.008f);
    face.line(0.60f, 0.62f, 0.63f, 0.70f, crease, 0.008f);
  }

  drawHair(face, spec, half_width, top, hair);
  face.list->PopClipRect();
}
}  // namespace UI
