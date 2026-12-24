// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <memory>

#include "gui/render/gpu/gpu_context.h"

/** The layers of the picture; each lives in its own file and shaders. */
namespace MatchGpu
{
std::unique_ptr<Pass> makePitchPass();
std::unique_ptr<Pass> makeFigurePass();
std::unique_ptr<Pass> makeStadiumPass();
std::unique_ptr<Pass> makeCrowdPass();
/** Sky (opaque, drawn last) and air: haze, light beams, rain. */
std::unique_ptr<Pass> makeSkyPass();

/** Turns the linear picture into the one shown. */
class PostProcess
{
 public:
  virtual ~PostProcess() = default;
  virtual bool create(const Context& context) = 0;
  virtual void release(const Context& context) = 0;
  /** `hdr`: linear colour, alpha the view depth in metres (sampler-ready).
   * Runs its own render passes and ends in `output` (OUTPUT_FORMAT). */
  virtual void run(const Frame& frame, SDL_GPUTexture* hdr,
                   SDL_GPUTexture* output) = 0;
};
std::unique_ptr<PostProcess> makePostProcess();
}  // namespace MatchGpu
