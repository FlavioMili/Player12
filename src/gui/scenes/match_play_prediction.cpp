// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/scenes/match_play_prediction.h"

#include <algorithm>
#include <cmath>

#include "gui/render/match_render_math.h"
#include "model/match_tuning.h"
#include "model/player.h"

namespace
{
/** How soon the drawn man takes up a new lead, and gives up an old one, 1/s:
 * quick enough to feel direct, slow enough to hide a wrong guess. */
constexpr float TAKE_RATE = 24.0F;
constexpr float LEAVE_RATE = 9.0F;
/** What a footballer can change of his velocity in a second (m/s). */
constexpr float ACCELERATION = 7.5F;
constexpr float TURN_RATE = 8.0F;
/** Never drawn further than this from where the match has him. */
constexpr float MAX_LEAD_METRES = 1.2F;
/** Moved further than this in one step he was put there, he did not run. */
constexpr float JUMP_METRES = 2.0F;

struct Flat
{
  float x = 0.0F;
  float y = 0.0F;
};

/** Ground covered in `seconds` from `velocity` while turning it to `wanted`. */
Flat travelled(Flat velocity, Flat wanted, float seconds)
{
  const Flat change{.x = wanted.x - velocity.x, .y = wanted.y - velocity.y};
  const float size = std::hypot(change.x, change.y);
  const float needed = size / ACCELERATION;
  const float changing = std::min(seconds, needed);
  const float share =
      size > 1e-4F ? 0.5F * ACCELERATION * changing * changing / size : 0.0F;
  const float after = seconds - changing;
  return {
      .x = (velocity.x * changing) + (change.x * share) + (wanted.x * after),
      .y = (velocity.y * changing) + (change.y * share) + (wanted.y * after)};
}
}  // namespace

void MatchPlayPrediction::clear()
{
  leads.clear();
  ballX = 0.0F;
  ballY = 0.0F;
}

void MatchPlayPrediction::apply(MatchRenderSnapshot& snapshot, const Man& man,
                                float seconds)
{
  if (man.player != 0 &&
      std::ranges::find(leads, man.player, &Lead::player) == leads.end())
  {
    leads.push_back({.player = man.player});
  }
  const PlayerID atFeet = snapshot.ball.possessedBy != nullptr
                              ? snapshot.ball.possessedBy->getId()
                              : 0;
  Flat ballLead;
  const float take = RenderMath::dampingFactor(TAKE_RATE, seconds);
  const float leave = RenderMath::dampingFactor(LEAVE_RATE, seconds);
  for (MatchRenderPlayer& player : snapshot.players)
  {
    const PlayerID id = player.player != nullptr ? player.player->getId() : 0;
    const auto lead = std::ranges::find(leads, id, &Lead::player);
    if (id == 0 || lead == leads.end())
    {
      continue;
    }
    constexpr float STEP = MatchTuning::Timing::FIXED_STEP_SECONDS;
    const Flat moved{.x = player.currentPosition.x - player.previousPosition.x,
                     .y = player.currentPosition.y - player.previousPosition.y};
    Lead wanted;
    const bool leads_now = id == man.player && player.onPitch &&
                           !player.fallen &&
                           std::hypot(moved.x, moved.y) < JUMP_METRES;
    if (leads_now)
    {
      const float ahead = snapshot.interpolationAlpha * STEP;
      const Flat velocity{.x = moved.x / STEP, .y = moved.y / STEP};
      const float stick = std::hypot(man.input.moveX, man.input.moveY);
      const float jog = MatchTuning::Control::JOG_SPEED_SHARE;
      const float speed = man.maxSpeed * (man.input.sprint ? 1.0F : jog);
      Flat going{.x = man.input.moveX * speed, .y = man.input.moveY * speed};
      // Left alone he may still run to a ball played to him.
      if (stick < 0.01F && atFeet != id && !man.defending)
      {
        going = velocity;
      }
      const Flat run = travelled(velocity, going, ahead);
      const float behind = 1.0F - snapshot.interpolationAlpha;
      wanted.x = run.x + (moved.x * behind);
      wanted.y = run.y + (moved.y * behind);
      if (const float size = std::hypot(wanted.x, wanted.y);
          size > MAX_LEAD_METRES)
      {
        wanted.x *= MAX_LEAD_METRES / size;
        wanted.y *= MAX_LEAD_METRES / size;
      }
      const float turned = RenderMath::wrapAngle(player.currentFacingAngle -
                                                 player.previousFacingAngle);
      wanted.turn = turned * behind;
      if (stick > 0.2F && !man.input.jockey)
      {
        const float left =
            RenderMath::wrapAngle(std::atan2(man.input.moveY, man.input.moveX) -
                                  player.currentFacingAngle);
        wanted.turn += std::clamp(left, -TURN_RATE * ahead, TURN_RATE * ahead);
      }
    }
    const float rate = leads_now ? take : leave;
    lead->x += (wanted.x - lead->x) * rate;
    lead->y += (wanted.y - lead->y) * rate;
    lead->turn += (wanted.turn - lead->turn) * rate;
    player.previousPosition.x += lead->x;
    player.previousPosition.y += lead->y;
    player.currentPosition.x += lead->x;
    player.currentPosition.y += lead->y;
    player.previousFacingAngle += lead->turn;
    player.currentFacingAngle += lead->turn;
    if (atFeet == id)
    {
      ballLead = {.x = lead->x, .y = lead->y};
    }
  }
  // At his feet the ball goes with him; struck, it eases back to its flight.
  const float ballRate = atFeet != 0 && atFeet == man.player ? take : leave;
  ballX += (ballLead.x - ballX) * ballRate;
  ballY += (ballLead.y - ballY) * ballRate;
  snapshot.ball.previousPosition.x += ballX;
  snapshot.ball.previousPosition.y += ballY;
  snapshot.ball.currentPosition.x += ballX;
  snapshot.ball.currentPosition.y += ballY;
  std::erase_if(leads,
                [&](const Lead& lead)
                {
                  return lead.player != man.player &&
                         std::hypot(lead.x, lead.y) < 0.01F &&
                         std::abs(lead.turn) < 0.01F;
                });
}
