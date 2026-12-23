// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "controller/game_controller.h"
#include "model/board_requests.h"

/** @brief Wording of the board's answers, shared by the screens showing them.
 */
namespace BoardText
{
struct Answer
{
  std::string text;
  bool negative = false;
};

/** Days as a number of months, at least one. */
std::string months(int days);
std::string promise(BoardPromiseKind kind, std::int64_t value);
/** Why something is refused, with the day it can be asked again. */
std::string reason(BoardReason reason,
                   const std::optional<GameDateValue>& open_from);
Answer answer(const BoardRequestRecord& record);
}  // namespace BoardText

/**
 * @brief The manager's coaching licence: the course he is on, or the next one
 * with its price, paid by the club or by himself. Used by the Manager screen
 * and the board room; call refresh() when the hosting screen refreshes.
 */
class LicenceCourseCard
{
 public:
  void refresh(const GameController& controller,
               const GameController::BoardDeskView& desk);

  /**
   * Draws the card.
   * @param with_offers Also list the board's offers about a course, for
   * screens without a card of their own for offers.
   * @return What came of a button pressed this frame; refresh the screen.
   */
  std::optional<BoardText::Answer> render(GameController& controller,
                                          float width,
                                          bool with_offers = false);

 private:
  /** @brief A condition of the board waiting for an answer. */
  struct Offer
  {
    std::uint32_t id = 0;
    std::string reason;
    std::string terms;
    std::string expires;
  };

  std::optional<BoardText::Answer> renderOffers(
      GameController& controller) const;
  std::optional<BoardText::Answer> renderChoices(
      GameController& controller) const;

  std::vector<Offer> offers;
  std::string held;
  std::string status;
  std::string own_terms;
  std::string own_blocked;
  std::string club_terms; /**< Empty without a club to ask. */
  std::string club_blocked;
  float progress = -1.0f; /**< Negative without a course. */
  bool open = false;      /**< A further licence exists. */
};
