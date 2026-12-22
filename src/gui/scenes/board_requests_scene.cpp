// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/scenes/board_requests_scene.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <format>
#include <optional>
#include <utility>

#include "database/gamedata.h"
#include "global/language_manager.h"
#include "gui/gui_view.h"
#include "gui/widgets/format.h"
#include "gui/widgets/theme.h"
#include "gui/widgets/widgets.h"
#include "model/calendar.h"
#include "model/inbox.h"
#include "model/manager_career.h"

namespace
{
constexpr float TWO_COLUMN_MIN_WIDTH = 980.0f;
constexpr float KEY_WIDTH = 190.0f;
constexpr float SEGMENTED_WIDTH = 420.0f;
constexpr float HIGH_TRUST = 60.0f;
constexpr float LOW_TRUST = 40.0f;
/** Trust points shown as neutral. */
constexpr float NEUTRAL_POINTS = 0.5f;
constexpr std::size_t HISTORY_LINES = 12;
constexpr std::size_t PROMISE_LINES = 8;
constexpr std::array<const char*, 3> SIZE_KEYS = {
    "BOARD_REQ_SIZE_SMALL", "BOARD_REQ_SIZE_MEDIUM", "BOARD_REQ_SIZE_LARGE"};
constexpr std::array<const char*, 2> YOUTH_KEYS = {
    "BOARD_REQ_PITCH_FACILITIES", "BOARD_REQ_PITCH_RECRUITMENT"};

/** An amount of a kind: money, seats, levels or the course itself. */
std::string amountText(BoardRequestKind kind, std::int64_t amount)
{
  using enum BoardRequestKind;
  switch (kind)
  {
    case TransferBudget:
      return Format::money(amount);
    case WageBudget:
    case StaffBudget:
      return formatLocalized("BOARD_REQ_AMOUNT_WEEKLY",
                             {Format::money(amount)});
    case StadiumExpansion:
      return formatLocalized("BOARD_REQ_AMOUNT_SEATS",
                             {Format::thousands(amount)});
    case YouthInvestment:
    case TrainingGround:
    case MedicalCentre:
      return formatLocalized("BOARD_REQ_AMOUNT_LEVELS",
                             {std::to_string(amount)});
    case LicenceCourse:
    case COUNT:
      break;
  }
  return LOC("BOARD_REQ_AMOUNT_COURSE");
}

const char* aboutKey(BoardRequestKind kind)
{
  using enum BoardRequestKind;
  switch (kind)
  {
    case TransferBudget:
      return "BOARD_REQ_ABOUT_TRANSFER";
    case WageBudget:
      return "BOARD_REQ_ABOUT_WAGES";
    case StaffBudget:
      return "BOARD_REQ_ABOUT_STAFF";
    case YouthInvestment:
      return "BOARD_REQ_ABOUT_YOUTH";
    case TrainingGround:
      return "BOARD_REQ_ABOUT_TRAINING";
    case MedicalCentre:
      return "BOARD_REQ_ABOUT_MEDICAL";
    case StadiumExpansion:
    case LicenceCourse:
    case COUNT:
      break;
  }
  return "BOARD_REQ_ABOUT_STADIUM";
}

const ImVec4& trustColor(float trust)
{
  const Theme::Palette& palette = Theme::palette();
  if (trust >= HIGH_TRUST) return palette.positive;
  return trust >= LOW_TRUST ? palette.warning : palette.negative;
}

void wrapped(const ImVec4& color, const std::string& text)
{
  ImGui::PushTextWrapPos(0.0f);
  ImGui::TextColored(color, "%s", text.c_str());
  ImGui::PopTextWrapPos();
}

void gap() { ImGui::Dummy(ImVec2(0.0f, Theme::Space::XS * Theme::scale())); }

std::string requestAbout(const GameController::BoardDeskView& desk,
                         BoardRequestKind kind)
{
  std::string about = LOC(aboutKey(kind));
  if (kind == BoardRequestKind::StaffBudget)
    about += " " + formatLocalized("BOARD_REQ_STAFF_NOW",
                                   {Format::money(desk.staff_wages),
                                    Format::money(desk.staff_budget)});
  return about;
}

const char* sizeKey(const BoardAsk& ask)
{
  if (ask.kind == BoardRequestKind::YouthInvestment)
    return YOUTH_KEYS[std::min<std::size_t>(ask.size, 1)];
  return SIZE_KEYS[std::min<std::size_t>(ask.size, 2)];
}

std::string requestDetail(const BoardAsk& ask)
{
  const std::string amount = amountText(ask.kind, ask.amount);
  return ask.days > 0 ? formatLocalized("BOARD_REQ_DETAIL_WORKS",
                                        {amount, Format::money(ask.cost),
                                         BoardText::months(ask.days)})
                      : formatLocalized("BOARD_REQ_DETAIL_BUDGET",
                                        {amount, Format::money(ask.cost)});
}

std::string offerTerms(const BoardRequestRecord& record)
{
  if (record.promise == BoardPromiseKind::None)
    return formatLocalized("BOARD_OFFER_LESS",
                           {amountText(record.kind, record.asked)});
  return formatLocalized(
      "BOARD_OFFER_ONLY_IF",
      {BoardText::promise(record.promise, record.promise_value)});
}

std::string promiseStateText(const BoardPromise& promise)
{
  if (promise.state == BoardPromiseState::Open)
    return formatLocalized("BOARD_PROMISE_DUE",
                           {std::format("{}/{:02}", promise.due_year,
                                        (promise.due_year + 1) % 100)});
  return LOC(BoardRequestModel::promiseStateKey(promise.state));
}
}  // namespace

BoardRequestsScene::BoardRequestsScene(GUIView* parent)
    : ManagementScene(parent)
{
}

void BoardRequestsScene::refresh()
{
  using enum BoardRequestKind;
  const GameController& controller = guiView->getController();
  const GameController::BoardDeskView desk = controller.getBoardDesk();
  has_club = desk.has_club;
  trust = desk.trust.total();
  trust_lines.clear();
  requests.clear();
  offers.clear();
  promises.clear();
  history.clear();

  const auto addTrust =
      [this](const char* key, float points, bool absolute = false)
  {
    TrustLine line;
    line.label = LOC(key);
    line.points = absolute ? 0.0f : points;
    line.value = absolute ? std::format("{:.0f}", points)
                          : std::format("{:+.0f}", std::round(points) + 0.0f);
    trust_lines.push_back(std::move(line));
  };
  addTrust("BOARD_TRUST_RESULTS", desk.trust.confidence, true);
  addTrust("BOARD_TRUST_FINANCES", desk.trust.finances);
  addTrust("BOARD_TRUST_SUPPORTERS", desk.trust.supporters);
  addTrust("BOARD_TRUST_PROMISES", desk.trust.promises);
  addTrust("BOARD_TRUST_LICENCE", desk.trust.licence);

  for (const GameController::BoardOptionView& option : desk.options)
  {
    const BoardAsk& ask = option.ask;
    if (ask.kind == LicenceCourse) continue;  // On the licence card.
    const std::string blocked =
        option.obstacle ? BoardText::reason(*option.obstacle, option.open_from)
                        : std::string();
    if (requests.empty() || requests.back().kind != ask.kind)
    {
      RequestLine line;
      line.kind = ask.kind;
      line.name = LOC(BoardRequestModel::kindKey(ask.kind));
      line.about = requestAbout(desk, ask.kind);
      requests.push_back(std::move(line));
    }
    OptionLine line;
    line.size = ask.size;
    line.blocked = blocked;
    line.label = LOC(sizeKey(ask));
    line.detail = requestDetail(ask);
    requests.back().options.push_back(std::move(line));
  }

  for (const BoardRequestRecord& record : desk.history)
  {
    const std::string name = LOC(BoardRequestModel::kindKey(record.kind));
    if (record.state == BoardRequestState::Pending)
    {
      OfferLine line;
      line.id = record.id;
      line.title = formatLocalized(
          "BOARD_OFFER_TITLE", {name, amountText(record.kind, record.offered)});
      line.reason = LOC(BoardRequestModel::reasonKey(record.reason));
      line.terms = offerTerms(record);
      line.expires =
          formatLocalized("BOARD_OFFER_EXPIRES",
                          {Format::date(SeasonCalendar::addDays(
                              record.date, BoardRequestModel::OFFER_DAYS))});
      offers.push_back(std::move(line));
      continue;
    }
    if (history.size() >= HISTORY_LINES) continue;
    HistoryLine line;
    line.title = std::format("{}  ·  {}  ·  {}", Format::date(record.date),
                             name, amountText(record.kind, record.asked));
    line.answer =
        std::format("{}. {}", LOC(BoardRequestModel::stateKey(record.state)),
                    LOC(BoardRequestModel::reasonKey(record.reason)));
    line.positive = record.state == BoardRequestState::Granted ||
                    record.state == BoardRequestState::Accepted;
    history.push_back(std::move(line));
  }

  for (const BoardPromise& promise : desk.promises)
  {
    if (promises.size() >= PROMISE_LINES) break;
    PromiseLine line;
    line.value = promise.state;
    line.text = BoardText::promise(promise.kind, promise.value);
    line.state = promiseStateText(promise);
    promises.push_back(std::move(line));
  }

  licence_card.refresh(controller, desk);
}

void BoardRequestsScene::renderContent()
{
  UI::pageHeader(LOC("BOARD_REQ_TITLE"), LOC("BOARD_REQ_SUBTITLE"));
  if (!answer_text.empty())
  {
    const Theme::Palette& palette = Theme::palette();
    wrapped(answer_negative ? palette.warning : palette.positive, answer_text);
    gap();
  }
  const float available = ImGui::GetContentRegionAvail().x;
  if (!has_club)
  {
    renderLicence(available);
    return;
  }
  const float spacing = ImGui::GetStyle().ItemSpacing.x;
  const bool two_columns = available >= TWO_COLUMN_MIN_WIDTH * Theme::scale();
  const float left =
      two_columns ? std::floor((available - spacing) * 0.58f) : available;
  const float right = two_columns ? available - spacing - left : available;
  // An action rebuilds the lines, so each card is drawn from settled data.
  if (two_columns) ImGui::BeginGroup();
  renderOffers(left);
  if (!two_columns) renderTrust(left);
  renderRequests(left);
  if (two_columns)
  {
    ImGui::EndGroup();
    ImGui::SameLine();
    ImGui::BeginGroup();
    renderTrust(right);
  }
  renderLicence(right);
  renderPromises(right);
  renderHistory(right);
  if (two_columns) ImGui::EndGroup();
}

void BoardRequestsScene::renderTrust(float width)
{
  const Theme::Palette& palette = Theme::palette();
  UI::beginAutoHeightCard("board_trust", LOC("BOARD_TRUST_TITLE"), width);
  const float key = KEY_WIDTH * Theme::scale();
  const std::string value = std::format("{:.0f}", trust);
  UI::meter(LOC("BOARD_TRUST_TOTAL"), trust / 100.0f, key, trustColor(trust),
            value.c_str());
  gap();
  for (const TrustLine& line : trust_lines)
  {
    const ImVec4* color = &palette.text;
    if (line.points > NEUTRAL_POINTS)
      color = &palette.positive;
    else if (line.points < -NEUTRAL_POINTS)
      color = &palette.negative;
    UI::summaryRow(line.label.c_str(), line.value.c_str(), color);
  }
  gap();
  wrapped(palette.faint, LOC("BOARD_TRUST_EXPLAIN"));
  UI::endCard();
}

void BoardRequestsScene::renderOffers(float width)
{
  if (offers.empty()) return;
  GameController& controller = guiView->getController();
  const Theme::Palette& palette = Theme::palette();
  UI::beginAutoHeightCard("board_offers", LOC("BOARD_OFFERS_TITLE"), width);
  std::optional<std::pair<std::uint32_t, bool>> answer;
  for (const OfferLine& line : offers)
  {
    ImGui::PushID(static_cast<int>(line.id));
    {
      Theme::ScopedText title(Theme::Text::TITLE);
      wrapped(palette.text, line.title);
    }
    wrapped(palette.muted, line.reason);
    wrapped(palette.warning, line.terms);
    wrapped(palette.faint, line.expires);
    if (UI::primaryButton(LOC("BOARD_OFFER_ACCEPT"), ImVec2(0, 0),
                          UI::ButtonSize::COMPACT))
      answer = {line.id, true};
    UI::sameLineIfFits(
        UI::buttonWidth(LOC("BOARD_OFFER_DECLINE"), UI::ButtonSize::COMPACT));
    if (UI::secondaryButton(LOC("BOARD_OFFER_DECLINE"), ImVec2(0, 0),
                            UI::ButtonSize::COMPACT))
      answer = {line.id, false};
    gap();
    ImGui::PopID();
  }
  UI::endCard();
  if (!answer) return;
  const auto [id, accepted] = *answer;
  const bool done = accepted ? controller.acceptBoardOffer(id)
                             : controller.declineBoardOffer(id);
  answer_negative = !done;
  if (!done)
    answer_text = LOC("BOARD_OFFER_GONE");
  else
    answer_text =
        LOC(accepted ? "BOARD_OFFER_ACCEPTED" : "BOARD_OFFER_DECLINED");
  showToast(answer_text, !done);
  refresh();
}

void BoardRequestsScene::renderRequests(float width)
{
  const Theme::Palette& palette = Theme::palette();
  UI::beginAutoHeightCard("board_requests", LOC("BOARD_REQ_CARD"), width);
  std::optional<std::pair<BoardRequestKind, std::uint8_t>> asked;
  for (const RequestLine& line : requests)
  {
    ImGui::PushID(static_cast<int>(std::to_underlying(line.kind)));
    {
      Theme::ScopedText title(Theme::Text::TITLE);
      wrapped(palette.text, line.name);
    }
    wrapped(palette.muted, line.about);
    int& selected =
        choice[static_cast<std::size_t>(std::to_underlying(line.kind))];
    selected =
        std::clamp(selected, 0, static_cast<int>(line.options.size()) - 1);
    if (line.options.size() > 1)
    {
      std::vector<const char*> labels;
      for (const OptionLine& option : line.options)
        labels.push_back(option.label.c_str());
      UI::segmented("##size", selected, labels,
                    std::min(ImGui::GetContentRegionAvail().x,
                             SEGMENTED_WIDTH * Theme::scale()));
    }
    const OptionLine& option = line.options[static_cast<std::size_t>(selected)];
    wrapped(palette.text, option.detail);
    if (!option.blocked.empty()) wrapped(palette.warning, option.blocked);
    ImGui::BeginDisabled(!option.blocked.empty());
    if (UI::secondaryButton(LOC("BOARD_REQ_ASK"), ImVec2(0, 0),
                            UI::ButtonSize::COMPACT))
      asked = {line.kind, option.size};
    ImGui::EndDisabled();
    gap();
    ImGui::PopID();
  }
  UI::endCard();
  if (asked) ask(asked->first, asked->second);
}

void BoardRequestsScene::renderLicence(float width)
{
  const auto answer = licence_card.render(guiView->getController(), width);
  if (!answer) return;
  answer_text = answer->text;
  answer_negative = answer->negative;
  showToast(answer_text, answer_negative);
  refresh();
}

void BoardRequestsScene::renderPromises(float width) const
{
  const Theme::Palette& palette = Theme::palette();
  UI::beginAutoHeightCard("board_promises", LOC("BOARD_PROMISES_TITLE"), width);
  if (promises.empty()) wrapped(palette.muted, LOC("BOARD_PROMISES_EMPTY"));
  for (const PromiseLine& line : promises)
  {
    wrapped(palette.text, line.text);
    const ImVec4* color = &palette.muted;
    if (line.value == BoardPromiseState::Kept)
      color = &palette.positive;
    else if (line.value == BoardPromiseState::Broken)
      color = &palette.negative;
    wrapped(*color, line.state);
    gap();
  }
  UI::endCard();
}

void BoardRequestsScene::renderHistory(float width) const
{
  const Theme::Palette& palette = Theme::palette();
  UI::beginAutoHeightCard("board_history", LOC("BOARD_HISTORY_TITLE"), width);
  if (history.empty()) wrapped(palette.muted, LOC("BOARD_HISTORY_EMPTY"));
  for (const HistoryLine& line : history)
  {
    wrapped(palette.muted, line.title);
    wrapped(line.positive ? palette.positive : palette.text, line.answer);
    gap();
  }
  UI::endCard();
}

void BoardRequestsScene::ask(BoardRequestKind kind, std::uint8_t size)
{
  showAnswer(guiView->getController().submitBoardRequest(kind, size));
  refresh();
}

void BoardRequestsScene::showAnswer(const BoardRequestRecord& record)
{
  const BoardText::Answer answer = BoardText::answer(record);
  answer_text = answer.text;
  answer_negative = answer.negative;
  showToast(answer_text, answer_negative);
}
