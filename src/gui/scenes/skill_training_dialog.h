// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "global/types.h"
#include "model/player_habits.h"

class GameController;
class Player;

/**
 * @brief Popup teaching one player of the managed club a position or a trait.
 *
 * Self-contained: keep one instance in the hosting screen, call open() from a
 * button next to the player and render() every frame. A player who is
 * learning something shows his progress and can stop.
 */
class SkillTrainingDialog
{
 public:
  void open(PlayerID player);

  /**
   * Draws the dialog while open.
   * @return True on frames where a programme started or stopped.
   */
  bool render(GameController& controller);

 private:
  bool renderRunning(GameController& controller, const Player& player);
  bool renderNew(GameController& controller);
  /** Positions or traits he could be taught (or drop). */
  [[nodiscard]] std::vector<std::uint8_t> targets(
      const GameController& controller) const;

  bool open_requested = false;
  PlayerID player_id = 0;
  SkillTrainingKind kind = SkillTrainingKind::LearnPosition;
  std::uint8_t target = 0;
  std::string message;
  bool message_error = false;
};
