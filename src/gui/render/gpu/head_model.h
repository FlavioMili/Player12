// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <SDL3/SDL_gpu.h>

#include <array>
#include <cstdint>
#include <vector>

#include "gui/render/gpu/gpu_context.h"

namespace MatchGpu
{
/** Detailed heads for the figures near the camera, baked by
 * scripts/build_match_heads.py: several men sharing one mesh, with
 * expressions, eyes, brows and haircuts. */
class HeadModel
{
 public:
  /** Whose head a figure wears. `person` also goes into its instance. */
  struct Choice
  {
    std::uint32_t person = 0;
    /** Skin photo: 0 light, 1 dark, 2 east asian. */
    std::uint32_t photo = 0;
    std::uint32_t brow = 0;
    /** Index of the haircut, -1 for none but the scalp's own. */
    int hair = -1;
  };

  /** False when the files are missing: figures then keep plain heads. */
  bool create(const Context& context);
  void release(const Context& context);
  [[nodiscard]] bool ready() const { return loaded; }

  /** The same head for the same player, matching his skin and hair. */
  [[nodiscard]] Choice choose(const MatchFigure& figure) const;

  /** One head: `instance` is its place in the `figures` buffer. */
  struct Wearer
  {
    std::uint32_t instance = 0;
    Choice head;
  };
  void draw(const Frame& frame, SDL_GPURenderPass* pass, SDL_GPUBuffer* figures,
            const std::vector<Wearer>& wearers) const;
  void drawShadow(const Frame& frame, SDL_GPURenderPass* pass,
                  SDL_GPUBuffer* figures,
                  const std::vector<Wearer>& wearers) const;

  /** Uniform 1 of the motion shaders. */
  struct Steps
  {
    FrameUniforms::Mat4 now{};
    FrameUniforms::Mat4 before{};
    std::array<float, 4> sheet{};
  };
  /** `oldFigures`: the same instances as they were a frame ago. */
  void drawMotion(const Frame& frame, SDL_GPURenderPass* pass, Steps steps,
                  SDL_GPUBuffer* figures, SDL_GPUBuffer* oldFigures,
                  const std::vector<Wearer>& wearers) const;

 private:
  struct Range
  {
    std::uint32_t first = 0;
    std::uint32_t count = 0;
  };
  /** Mirrors `Heads` in head.frag. */
  struct Look
  {
    /** rgb average colour of each skin photo, linear; a of the first: the
     * number of haircuts. */
    std::array<std::array<float, 4>, 3> skinMean{};
    /** x samples a pixel, y pictures in the hair sheet. */
    std::array<float, 4> sheet{1.0F, 1.0F, 0.0F, 0.0F};
  };
  bool read(const Context& context);
  void bind(SDL_GPURenderPass* pass, SDL_GPUBuffer* figures) const;
  void bindHairSheet(SDL_GPURenderPass* pass) const;
  /** The haircut of one head, if it wears any. */
  void drawHaircut(SDL_GPURenderPass* pass, const Wearer& wearer) const;
  static void drawRange(SDL_GPURenderPass* pass, const Range& range,
                        std::uint32_t instance);

  bool loaded = false;
  /** Solid parts, lashes, then every brow and every haircut. */
  std::vector<Range> ranges;
  std::vector<std::uint32_t> races;
  std::uint32_t hairs = 0;
  std::uint32_t brows = 0;
  Look look;
  SDL_GPUGraphicsPipeline* solidPipeline = nullptr;
  SDL_GPUGraphicsPipeline* hairPipeline = nullptr;
  SDL_GPUGraphicsPipeline* shadowPipeline = nullptr;
  SDL_GPUGraphicsPipeline* motionPipeline = nullptr;
  /** The cards of hair, brows and lashes, cut out as in the picture. */
  SDL_GPUGraphicsPipeline* hairShadowPipeline = nullptr;
  SDL_GPUGraphicsPipeline* hairMotionPipeline = nullptr;
  SDL_GPUBuffer* cornerBuffer = nullptr;
  SDL_GPUBuffer* shapeBuffer = nullptr;
  SDL_GPUBuffer* indexBuffer = nullptr;
  SDL_GPUTexture* skinSheet = nullptr;
  SDL_GPUTexture* hairSheet = nullptr;
  SDL_GPUSampler* sheetSampler = nullptr;
};
}  // namespace MatchGpu
