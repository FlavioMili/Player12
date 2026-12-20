// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/scenes/licence_course_card.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <format>

#include "global/language_manager.h"
#include "gui/widgets/format.h"
#include "gui/widgets/theme.h"
#include "gui/widgets/widgets.h"
#include "model/calendar.h"
#include "model/inbox.h"
#include "model/manager_career.h"
#include "model/world_rng.h"

namespace
{
constexpr int COURSE_MONTH_DAYS = 30;
constexpr float KEY_WIDTH = 190.0f;
constexpr float PROGRESS_HEIGHT = 6.0f;

std::string percent(float share)
{
  return std::format("{:.0f}%", static_cast<double>(share) * 100.0);
}

void wrapped(const ImVec4& color, const std::string& text)
{
  ImGui::PushTextWrapPos(0.0f);
  ImGui::TextColored(color, "%s", text.c_str());
  ImGui::PopTextWrapPos();
}

void gap() { ImGui::Dummy(ImVec2(0.0f, Theme::Space::XS * Theme::scale())); }
}  // namespace

std::string BoardText::months(int days)
{
  return std::to_string(
      std::max(1, (days + COURSE_MONTH_DAYS / 2) / COURSE_MONTH_DAYS));
}

std::string BoardText::promise(BoardPromiseKind kind, std::int64_t value)
{
  return formatLocalized(
      BoardRequestModel::promiseKey(kind),
      {kind == BoardPromiseKind::CashBalance ? Format::money(value)
                                             : std::to_string(value)});
}

std::string BoardText::reason(BoardReason reason,
                              const std::optional<GameDateValue>& open_from)
{
  if (open_from &&
      (reason == BoardReason::Cooldown || reason == BoardReason::BrokenPromise))
    return std::format(
        "{} {}", LOC(BoardRequestModel::reasonKey(reason)),
        formatLocalized("BOARD_REQ_OPEN_FROM", {Format::date(*open_from)}));
  return LOC(BoardRequestModel::reasonKey(reason));
}

BoardText::Answer BoardText::answer(const BoardRequestRecord& record)
{
  Answer result;
  result.negative = record.verdict == BoardVerdict::Refused;
  const char* key = "BOARD_ANSWER_REFUSED";
  if (record.verdict == BoardVerdict::Approved)
    key = "BOARD_ANSWER_APPROVED";
  else if (!result.negative)
    key = "BOARD_ANSWER_OFFER";
  result.text =
      formatLocalized(key, {LOC(BoardRequestModel::kindKey(record.kind)),
                            LOC(BoardRequestModel::reasonKey(record.reason))});
  return result;
}

void LicenceCourseCard::refresh(const GameController& controller,
                                const GameController::BoardDeskView& desk)
{
  *this = {};
  const LicenceCourseQuote& licence = desk.licence;
  open = licence.obstacle != BoardReason::TopLicence;
  if (const ManagerProfile* profile = controller.getManagerProfile())
    held = LOC(ManagerMarketModel::licenceKey(profile->licence));
  for (const BoardRequestRecord& record : desk.history)
  {
    if (record.kind != BoardRequestKind::LicenceCourse ||
        record.state != BoardRequestState::Pending)
      continue;
    Offer offer;
    offer.id = record.id;
    offer.reason = LOC(BoardRequestModel::reasonKey(record.reason));
    if (record.promise != BoardPromiseKind::None)
      offer.terms = formatLocalized(
          "BOARD_OFFER_ONLY_IF",
          {BoardText::promise(record.promise, record.promise_value)});
    offer.expires =
        formatLocalized("BOARD_OFFER_EXPIRES",
                        {Format::date(SeasonCalendar::addDays(
                            record.date, BoardRequestModel::OFFER_DAYS))});
    offers.push_back(std::move(offer));
  }
  if (desk.course)
  {
    const LicenceCourse& course = *desk.course;
    const int total =
        std::max(1, dayOrdinal(course.end) - dayOrdinal(course.start));
    progress =
        std::clamp(static_cast<float>(dayOrdinal(controller.getCurrentDate()) -
                                      dayOrdinal(course.start)) /
                       static_cast<float>(total),
                   0.0f, 1.0f);
    status = formatLocalized(
        course.funded ? "BOARD_COURSE_RUNNING_CLUB" : "BOARD_COURSE_RUNNING",
        {LOC(ManagerMarketModel::licenceKey(course.target)),
         Format::date(course.end)});
    return;
  }
  if (!open)
  {
    status = LOC("BOARD_REASON_TOP_LICENCE");
    return;
  }
  status =
      formatLocalized("BOARD_COURSE_NEXT",
                      {LOC(ManagerMarketModel::licenceKey(licence.target))});
  own_terms = formatLocalized(
      "BOARD_COURSE_PRIVATE",
      {Format::money(licence.cost), BoardText::months(licence.private_days),
       percent(licence.private_chance), Format::money(licence.savings)});
  if (licence.retake_from)
    own_blocked = formatLocalized("BOARD_COURSE_RETAKE",
                                  {Format::date(*licence.retake_from)});
  else if (licence.savings < licence.cost)
    own_blocked = LOC("BOARD_REASON_NO_SAVINGS");
  for (const GameController::BoardOptionView& option : desk.options)
  {
    if (option.ask.kind != BoardRequestKind::LicenceCourse) continue;
    club_terms = formatLocalized(
        "BOARD_COURSE_CLUB",
        {Format::money(option.ask.cost), BoardText::months(option.ask.days),
         percent(licence.funded_chance)});
    if (licence.retake_from)
      club_blocked = own_blocked;
    else if (option.obstacle)
      club_blocked = BoardText::reason(*option.obstacle, option.open_from);
  }
}

std::optional<BoardText::Answer> LicenceCourseCard::render(
    GameController& controller, float width, bool with_offers)
{
  const Theme::Palette& palette = Theme::palette();
  UI::beginAutoHeightCard("licence_course", LOC("BOARD_COURSE_TITLE"), width);
  UI::keyValue(LOC("BOARD_COURSE_HELD"), held.c_str(),
               KEY_WIDTH * Theme::scale());
  wrapped(palette.text, status);
  std::optional<BoardText::Answer> result;
  if (progress >= 0.0f)
  {
    ImGui::ProgressBar(progress,
                       ImVec2(-FLT_MIN, PROGRESS_HEIGHT * Theme::scale()), "");
  }
  else if (open)
  {
    if (with_offers) result = renderOffers(controller);
    if (!result) result = renderChoices(controller);
  }
  gap();
  wrapped(palette.faint, LOC("BOARD_COURSE_EXPLAIN"));
  UI::endCard();
  return result;
}

std::optional<BoardText::Answer> LicenceCourseCard::renderOffers(
    GameController& controller) const
{
  const Theme::Palette& palette = Theme::palette();
  std::optional<BoardText::Answer> result;
  for (const Offer& offer : offers)
  {
    ImGui::PushID(static_cast<int>(offer.id));
    gap();
    wrapped(palette.muted, offer.reason);
    if (!offer.terms.empty()) wrapped(palette.warning, offer.terms);
    wrapped(palette.faint, offer.expires);
    const bool accepted = UI::primaryButton(
        LOC("BOARD_OFFER_ACCEPT"), ImVec2(0, 0), UI::ButtonSize::COMPACT);
    UI::sameLineIfFits(
        UI::buttonWidth(LOC("BOARD_OFFER_DECLINE"), UI::ButtonSize::COMPACT));
    const bool declined = UI::secondaryButton(
        LOC("BOARD_OFFER_DECLINE"), ImVec2(0, 0), UI::ButtonSize::COMPACT);
    ImGui::PopID();
    if (!accepted && !declined) continue;
    const bool done = accepted ? controller.acceptBoardOffer(offer.id)
                               : controller.declineBoardOffer(offer.id);
    const char* key =
        accepted ? "BOARD_OFFER_ACCEPTED" : "BOARD_OFFER_DECLINED";
    result = {LOC(done ? key : "BOARD_OFFER_GONE"), !done};
  }
  return result;
}

std::optional<BoardText::Answer> LicenceCourseCard::renderChoices(
    GameController& controller) const
{
  const Theme::Palette& palette = Theme::palette();
  std::optional<BoardText::Answer> result;
  if (!club_terms.empty())
  {
    gap();
    wrapped(palette.muted, club_terms);
    if (!club_blocked.empty()) wrapped(palette.warning, club_blocked);
    ImGui::BeginDisabled(!club_blocked.empty());
    if (UI::primaryButton(LOC("BOARD_COURSE_ASK_CLUB"), ImVec2(0, 0),
                          UI::ButtonSize::COMPACT))
      result = BoardText::answer(
          controller.submitBoardRequest(BoardRequestKind::LicenceCourse, 0));
    ImGui::EndDisabled();
  }
  gap();
  wrapped(palette.muted, own_terms);
  if (!own_blocked.empty()) wrapped(palette.warning, own_blocked);
  ImGui::BeginDisabled(!own_blocked.empty());
  if (UI::secondaryButton(LOC("BOARD_COURSE_PAY_SELF"), ImVec2(0, 0),
                          UI::ButtonSize::COMPACT))
  {
    const std::optional<BoardReason> refused = controller.enrolLicenceCourse();
    result = {LOC(refused ? BoardRequestModel::reasonKey(*refused)
                          : "BOARD_COURSE_STARTED"),
              refused.has_value()};
  }
  ImGui::EndDisabled();
  return result;
}
