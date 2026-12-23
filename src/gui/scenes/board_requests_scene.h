// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "controller/game_controller.h"
#include "gui/scenes/licence_course_card.h"
#include "gui/scenes/management_scene.h"
#include "model/board_requests.h"

/**
 * @brief The board room: the board's trust and what it is made of, every
 * request with its price and what stands in its way, offers waiting for an
 * answer, promises, coaching courses and the record of past answers. Out of
 * work only the coaching courses are shown.
 */
class BoardRequestsScene : public ManagementScene
{
 public:
  explicit BoardRequestsScene(GUIView* parent);

  void update(float /*deltaTime*/) override
  {
    // The desk changes only through requests and the calendar.
  }
  [[nodiscard]] SceneID getID() const override
  {
    return SceneID::BOARD_REQUESTS;
  }

 protected:
  void renderContent() override;
  [[nodiscard]] NavSection navSection() const override
  {
    return NavSection::BOARD_REQUESTS;
  }
  void refresh() override;

 private:
  /** @brief One size of a request, formatted. */
  struct OptionLine
  {
    std::string label;
    std::string detail;
    std::string blocked; /**< Why it cannot be asked today (empty: open). */
    std::uint8_t size = 0;
  };
  /** @brief One kind of request with its sizes. */
  struct RequestLine
  {
    BoardRequestKind kind = BoardRequestKind::TransferBudget;
    std::string name;
    std::string about;
    std::vector<OptionLine> options;
  };
  /** @brief A counter-offer or condition waiting for an answer. */
  struct OfferLine
  {
    std::uint32_t id = 0;
    std::string title;
    std::string reason;
    std::string terms;
    std::string expires;
  };
  struct PromiseLine
  {
    std::string text;
    std::string state;
    BoardPromiseState value = BoardPromiseState::Open;
  };
  struct HistoryLine
  {
    std::string title;
    std::string answer;
    bool positive = false;
  };
  struct TrustLine
  {
    std::string label;
    std::string value;
    float points = 0.0f;
  };

  void renderTrust(float width);
  void renderOffers(float width);
  void renderRequests(float width);
  void renderLicence(float width);
  void renderPromises(float width) const;
  void renderHistory(float width) const;
  void ask(BoardRequestKind kind, std::uint8_t size);
  void showAnswer(const BoardRequestRecord& record);

  bool has_club = false;
  float trust = 0.0f;
  std::vector<TrustLine> trust_lines;
  std::vector<RequestLine> requests;
  std::array<int, BOARD_REQUEST_KINDS> choice{};
  std::vector<OfferLine> offers;
  std::vector<PromiseLine> promises;
  std::vector<HistoryLine> history;
  LicenceCourseCard licence_card;
  std::string answer_text;
  bool answer_negative = false;
};
