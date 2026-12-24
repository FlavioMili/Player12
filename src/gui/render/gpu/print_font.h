// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "global/logger.h"
#include "global/paths.h"

/** Lettering baked into the match view's textures (shirts, boards). */
namespace MatchGpu
{
/** Coverage (0..255) of a piece of text, cropped to its ink. */
struct Ink
{
  int width = 0;
  int height = 0;
  std::vector<std::uint8_t> coverage;

  /** Area-averaged resampling to the given size. */
  [[nodiscard]] Ink scaledTo(int newWidth, int newHeight) const
  {
    Ink out{.width = newWidth, .height = newHeight, .coverage = {}};
    if (width <= 0 || height <= 0 || newWidth <= 0 || newHeight <= 0)
    {
      return {};
    }
    constexpr int TAPS = 4;
    out.coverage.reserve(static_cast<std::size_t>(newWidth) *
                         static_cast<std::size_t>(newHeight));
    for (int y = 0; y < newHeight; ++y)
    {
      for (int x = 0; x < newWidth; ++x)
      {
        int sum = 0;
        for (int tap = 0; tap < TAPS * TAPS; ++tap)
        {
          const int sx = ((x * TAPS + tap % TAPS) * width) / (newWidth * TAPS);
          const int sy =
              ((y * TAPS + tap / TAPS) * height) / (newHeight * TAPS);
          sum += coverage[(static_cast<std::size_t>(sy) *
                           static_cast<std::size_t>(width)) +
                          static_cast<std::size_t>(sx)];
        }
        out.coverage.push_back(static_cast<std::uint8_t>(sum / (TAPS * TAPS)));
      }
    }
    return out;
  }
};

/** The game's bold typeface, open for as long as textures are baked. */
class PrintFont final
{
 public:
  PrintFont() : started(TTF_Init())
  {
    if (started)
    {
      constexpr float SIZE = 160.0F;
      font = TTF_OpenFont(
          AssetPaths::file("assets/fonts/Manrope-Bold.ttf").c_str(), SIZE);
    }
    if (font == nullptr)
    {
      Logger::warn(std::string("GPU match view: no print font: ") +
                   SDL_GetError());
    }
  }
  PrintFont(const PrintFont&) = delete;
  PrintFont& operator=(const PrintFont&) = delete;
  PrintFont(PrintFont&&) = delete;
  PrintFont& operator=(PrintFont&&) = delete;
  ~PrintFont()
  {
    if (font != nullptr) TTF_CloseFont(font);
    if (started) TTF_Quit();
  }

  /** Empty when the font is missing. */
  [[nodiscard]] Ink ink(const std::string& text) const
  {
    Ink result;
    if (font == nullptr) return result;
    SDL_Surface* drawn = TTF_RenderText_Blended(font, text.c_str(), 0,
                                                SDL_Color{255, 255, 255, 255});
    SDL_Surface* rgba = drawn != nullptr
                            ? SDL_ConvertSurface(drawn, SDL_PIXELFORMAT_RGBA32)
                            : nullptr;
    SDL_DestroySurface(drawn);
    if (rgba == nullptr) return result;
    const auto alphaAt = [rgba](int x, int y)
    {
      return static_cast<const std::uint8_t*>(
          rgba->pixels)[(y * rgba->pitch) + (x * 4) + 3];
    };
    int left = rgba->w;
    int right = -1;
    int top = rgba->h;
    int bottom = -1;
    for (int y = 0; y < rgba->h; ++y)
    {
      for (int x = 0; x < rgba->w; ++x)
      {
        if (alphaAt(x, y) < 32) continue;
        left = std::min(left, x);
        right = std::max(right, x);
        top = std::min(top, y);
        bottom = std::max(bottom, y);
      }
    }
    if (right >= left)
    {
      result.width = right - left + 1;
      result.height = bottom - top + 1;
      for (int y = top; y <= bottom; ++y)
      {
        for (int x = left; x <= right; ++x)
        {
          result.coverage.push_back(alphaAt(x, y));
        }
      }
    }
    SDL_DestroySurface(rgba);
    return result;
  }

 private:
  bool started = false;
  TTF_Font* font = nullptr;
};
}  // namespace MatchGpu
