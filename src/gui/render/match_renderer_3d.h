// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <memory>

#include "gui/render/imatch_renderer.h"
#include "gui/render/match_scene_painter.h"

/**
 * Stylised 3D broadcast renderer.
 *
 * Projects a metric world through a perspective camera on the CPU and draws
 * the result as ImDrawList triangles, so it shares the SDL_Renderer/ImGui
 * path with the 2D view. Static geometry (pitch, markings, stands, crowd,
 * boards, goals) is built once and only re-projected; players, ball and goal
 * parts are depth-sorted back to front each frame (painter's algorithm) with
 * near-plane clipping for ground polygons. Consumes only the read-only
 * snapshot and never touches the simulation.
 */
class MatchRenderer3D final : public IMatchRenderer
{
 public:
  MatchRenderer3D();
  ~MatchRenderer3D() override;
  MatchRenderer3D(const MatchRenderer3D&) = delete;
  MatchRenderer3D& operator=(const MatchRenderer3D&) = delete;
  MatchRenderer3D(MatchRenderer3D&&) = delete;
  MatchRenderer3D& operator=(MatchRenderer3D&&) = delete;

  void render(const MatchRenderSnapshot& snapshot,
              const MatchRenderOptions& options,
              const MatchViewport& viewport) override;
  /** Paints matches with this instead of in software (null: in software).
   * Training grounds are always drawn in software. */
  void setPainter(std::unique_ptr<IMatchScenePainter> scenePainter);
  /** Matches are painted elsewhere: false in software, also once a painter
   * failed and was dropped. */
  [[nodiscard]] bool hasPainter() const;
  bool projectPitch(PitchPoint pitch, float heightMetres, float& screenX,
                    float& screenY) const override;

 private:
  struct State;
  std::unique_ptr<State> state;
};
