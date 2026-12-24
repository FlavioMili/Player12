// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/scenes/team_talk_dialog.h"

#include <fmt/printf.h>

#include <algorithm>
#include <optional>
#include <utility>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "global/language_manager.h"
#include "gui/widgets/theme.h"
#include "gui/widgets/widgets.h"
#include "model/match_engine.h"

namespace
{
constexpr const char* POPUP_ID = "###team_talk_dialog";
constexpr float DIALOG_WIDTH = 560.0F;
constexpr float VIEWPORT_WIDTH_SHARE = 0.94F;
constexpr float VIEWPORT_HEIGHT_SHARE = 0.9F;
constexpr float BUTTON_WIDTH = 150.0F;
constexpr float SHARE_BAR_WIDTH = 72.0F;
constexpr float SHARE_BAR_HEIGHT = 5.0F;
/** The pre-match talk is offered in the first minute and withdrawn after
 * the third; the half-time talk is withdrawn five minutes into the second
 * half (match clock). */
constexpr float PRE_MATCH_OFFER_MINUTES = 1.0F;
constexpr float PRE_MATCH_LAPSE_MINUTES = 3.0F;
constexpr float HALF_TIME_LAPSE_MINUTES = 50.0F;

float scaled(float value) { return value * Theme::scale(); }

ImVec4 hintColor(TalkHint hint)
{
  const Theme::Palette& palette = Theme::palette();
  using enum TalkHint;
  switch (hint)
  {
    case LikelyPositive:
      return palette.positive;
    case Uncertain:
      return palette.muted;
    case Risky:
      break;
  }
  return palette.warning;
}

/** Opens the window of the modal dialog; false once it is gone. */
bool beginTalkPopup()
{
  const ImGuiViewport* viewport = ImGui::GetMainViewport();
  const float width = std::min(scaled(DIALOG_WIDTH),
                               viewport->WorkSize.x * VIEWPORT_WIDTH_SHARE);
  ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always,
                          ImVec2(0.5F, 0.5F));
  ImGui::SetNextWindowSizeConstraints(
      ImVec2(width, 0.0F),
      ImVec2(width, viewport->WorkSize.y * VIEWPORT_HEIGHT_SHARE));
  return ImGui::BeginPopupModal(POPUP_ID, nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize |
                                    ImGuiWindowFlags_NoTitleBar |
                                    ImGuiWindowFlags_NoSavedSettings);
}

/** The talk due now, if any; marks it as offered. */
std::optional<TeamTalkMoment> momentToOffer(bool& pre_offered,
                                            bool& half_offered,
                                            MatchState state, int period,
                                            float minute)
{
  if (!pre_offered && period == 1 && minute < PRE_MATCH_OFFER_MINUTES)
  {
    pre_offered = true;
    return TeamTalkMoment::PreMatch;
  }
  if (!half_offered && (state == MatchState::HALF_TIME || period >= 2))
  {
    pre_offered = true;
    half_offered = true;
    return TeamTalkMoment::HalfTime;
  }
  return std::nullopt;
}

bool talkLapsed(TeamTalkMoment moment, MatchState state, int period,
                float minute)
{
  using enum TeamTalkMoment;
  return state == MatchState::FULL_TIME ||
         (moment == PreMatch &&
          (period > 1 || minute >= PRE_MATCH_LAPSE_MINUTES)) ||
         (moment == HalfTime && period >= 2 &&
          minute >= HALF_TIME_LAPSE_MINUTES);
}

/** Effect in a half of the talks given to an isolated match. */
float isolatedModifier(const std::array<float, 2>& modifiers, int half)
{
  const float total =
      half == 1 ? modifiers[0] : (.5f * modifiers[0]) + modifiers[1];
  return std::clamp(total, -Interactions::TALK_CAP, Interactions::TALK_CAP);
}
}  // namespace

void TeamTalkDialog::open(const GameController& controller, TeamTalkMoment when,
                          int own, int other)
{
  moment = when;
  own_goals = own;
  other_goals = other;
  has_result = false;
  const TeamTalkContext context =
      controller.getTeamTalkContext(moment, own_goals, other_goals);

  title = LOC(moment == TeamTalkMoment::PreMatch ? "TEAMTALK_TITLE_PRE"
                                                 : "TEAMTALK_TITLE_HALF");
  if (moment == TeamTalkMoment::HalfTime)
  {
    const char* state_key = "TEAMTALK_LEVEL";
    if (own_goals > other_goals)
    {
      state_key = "TEAMTALK_LEADING";
    }
    else if (own_goals < other_goals)
    {
      state_key = "TEAMTALK_TRAILING";
    }
    situation = fmt::sprintf(LOC("TEAMTALK_SCORE"), own_goals, other_goals,
                             LOC(state_key));
  }
  else
  {
    const char* expect_key = "TEAMTALK_EXPECT_EVEN";
    if (context.expected_points >= 1.9F)
    {
      expect_key = "TEAMTALK_EXPECT_FAVOURITE";
    }
    else if (context.expected_points <= 1.0F)
    {
      expect_key = "TEAMTALK_EXPECT_UNDERDOG";
    }
    situation = LOC(expect_key);
  }
  tags.clear();
  if (context.final_match)
  {
    tags.emplace_back(LOC("TEAMTALK_TAG_FINAL"));
  }
  if (context.cup && !context.final_match)
  {
    tags.emplace_back(LOC("TEAMTALK_TAG_CUP"));
  }
  if (context.derby)
  {
    tags.emplace_back(LOC("TEAMTALK_TAG_DERBY"));
  }

  const DressingRoom room = controller.getDressingRoom();
  mood =
      fmt::sprintf(LOC("TEAMTALK_MOOD"), LOC(Interactions::moodKey(room.mood)));
  leaders.clear();
  const auto gamedata = controller.getGameData();
  for (const LeaderInfo& leader : room.leaders)
  {
    const auto player = gamedata->getPlayer(leader.player_id);
    if (!player)
    {
      continue;
    }
    if (!leaders.empty())
    {
      leaders += ", ";
    }
    leaders += player->get().getName();
  }
  if (!leaders.empty())
  {
    leaders = fmt::sprintf(LOC("TEAMTALK_LEADERS"), leaders.c_str());
  }

  rows.clear();
  for (const TeamTalkPrediction& prediction :
       Interactions::predictTeamTalk(context))
  {
    ToneRow row;
    row.tone = prediction.tone;
    row.label = LOC(Interactions::toneKey(prediction.tone));
    row.description = LOC(Interactions::toneDescriptionKey(prediction.tone));
    row.hint = LOC(Interactions::hintKey(prediction.hint));
    row.hint_color = hintColor(prediction.hint);
    row.positive = prediction.positive_share;
    row.negative = prediction.negative_share;
    rows.push_back(std::move(row));
  }
  open_requested = true;
}

void TeamTalkDialog::syncVisibility(bool embedded)
{
  if (open_requested)
  {
    open_requested = false;
    if (embedded)
    {
      visible = true;
    }
    else
    {
      ImGui::OpenPopup(POPUP_ID);
    }
  }
  if (!embedded)
  {
    visible = ImGui::IsPopupOpen(POPUP_ID);
  }
}

void TeamTalkDialog::renderHeading() const
{
  const Theme::Palette& palette = Theme::palette();
  {
    Theme::ScopedText heading(Theme::Text::TITLE);
    UI::textFitted(title, ImGui::GetContentRegionAvail().x, palette.text);
  }
  UI::textFitted(situation, ImGui::GetContentRegionAvail().x, palette.muted);
  for (std::size_t index = 0; index < tags.size(); ++index)
  {
    if (index > 0)
    {
      ImGui::SameLine();
    }
    UI::badge(tags[index].c_str(), palette.accent);
  }
  ImGui::PushTextWrapPos(0.0F);
  ImGui::TextColored(palette.muted, "%s", mood.c_str());
  if (!leaders.empty())
  {
    ImGui::TextColored(palette.muted, "%s", leaders.c_str());
  }
  ImGui::PopTextWrapPos();
  ImGui::Separator();
}

bool TeamTalkDialog::render(GameController& controller, bool embedded)
{
  syncVisibility(embedded);
  if (!visible)
  {
    return false;
  }

  if (!embedded && !beginTalkPopup())
  {
    visible = false;
    return false;
  }
  if (dismiss_requested)
  {
    dismiss_requested = false;
    if (!embedded)
    {
      ImGui::CloseCurrentPopup();
    }
    if (!embedded)
    {
      ImGui::EndPopup();
    }
    visible = false;
    return false;
  }
  renderHeading();

  const bool had_result = has_result;
  if (has_result)
  {
    renderResult();
  }
  else
  {
    renderOptions(controller);
  }

  ImGui::Dummy(ImVec2(0.0F, scaled(Theme::Space::S)));
  const ImVec2 buttonSize(
      std::min(scaled(BUTTON_WIDTH), ImGui::GetContentRegionAvail().x), 0.0F);
  const bool close = has_result
                         ? UI::primaryButton(LOC("TALK_CLOSE"), buttonSize)
                         : ImGui::Button(LOC("TEAMTALK_SKIP"), buttonSize);
  if (!has_result && ImGui::IsItemHovered())
  {
    ImGui::SetTooltip("%s", LOC("TEAMTALK_SKIP_HINT"));
  }
  if (close || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
  {
    if (!embedded)
    {
      ImGui::CloseCurrentPopup();
    }
    visible = false;
  }
  if (!embedded)
  {
    ImGui::EndPopup();
  }
  return has_result && !had_result;
}

void TeamTalkDialog::renderOptions(GameController& controller)
{
  const Theme::Palette& palette = Theme::palette();
  const float lineHeight = ImGui::GetTextLineHeight();
  const float padding = scaled(Theme::Space::S);
  const float rowHeight = (2.0F * lineHeight) + (2.0F * padding);
  std::optional<TeamTalkTone> chosen;
  for (const ToneRow& row : rows)
  {
    ImGui::PushID(static_cast<int>(std::to_underlying(row.tone)));
    const float width = ImGui::GetContentRegionAvail().x;
    const ImVec2 start = ImGui::GetCursorScreenPos();
    if (ImGui::Selectable("##tone", false, ImGuiSelectableFlags_None,
                          ImVec2(width, rowHeight)))
    {
      chosen = row.tone;
    }
    if (ImGui::IsItemHovered())
    {
      ImGui::SetTooltip("%s", row.description.c_str());
    }
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    // Right column: the hint above a bar of the predicted reception.
    const float barWidth = std::min(scaled(SHARE_BAR_WIDTH), width * 0.3F);
    const float hintWidth = std::max(
        barWidth,
        std::min(ImGui::CalcTextSize(row.hint.c_str()).x, width * 0.35F));
    const float rightX = start.x + width - padding - hintWidth;
    UI::drawTextFitted(drawList, ImVec2(rightX, start.y + padding),
                       Theme::toU32(row.hint_color), row.hint, hintWidth);
    const float barY = start.y + padding + lineHeight + scaled(4.0F);
    const float barHeight = scaled(SHARE_BAR_HEIGHT);
    const ImVec2 barStart(start.x + width - padding - barWidth, barY);
    drawList->AddRectFilled(
        barStart, ImVec2(barStart.x + barWidth, barY + barHeight),
        Theme::toU32(palette.faint, 0.35F), barHeight * 0.5F);
    drawList->AddRectFilled(
        barStart,
        ImVec2(barStart.x + (barWidth * std::clamp(row.positive, 0.0F, 1.0F)),
               barY + barHeight),
        Theme::toU32(palette.positive), barHeight * 0.5F);
    if (const float negativeWidth =
            barWidth * std::clamp(row.negative, 0.0F, 1.0F);
        negativeWidth > 0.5F)
    {
      drawList->AddRectFilled(
          ImVec2(barStart.x + barWidth - negativeWidth, barY),
          ImVec2(barStart.x + barWidth, barY + barHeight),
          Theme::toU32(palette.negative), barHeight * 0.5F);
    }

    const float textWidth =
        std::max(0.0F, width - hintWidth - (3.0F * padding));
    UI::drawTextFitted(drawList, ImVec2(start.x + padding, start.y + padding),
                       Theme::toU32(palette.text), row.label, textWidth);
    UI::drawTextFitted(
        drawList, ImVec2(start.x + padding, start.y + padding + lineHeight),
        Theme::toU32(palette.muted), row.description, textWidth);
    ImGui::PopID();
  }
  if (!chosen)
  {
    return;
  }
  const auto result =
      isolated
          ? std::optional<TeamTalkResult>(Interactions::evaluateTeamTalk(
                controller.getTeamTalkContext(moment, own_goals, other_goals),
                *chosen, controller.getWorldSeed()))
          : controller.giveTeamTalk(moment, *chosen, own_goals, other_goals);
  if (isolated && result)
  {
    local_modifiers[moment == TeamTalkMoment::PreMatch ? 0 : 1] =
        result->modifier;
  }
  if (!result)
  {
    return;
  }
  result_summary = LOC(result->summary_key.c_str());
  result_counts = fmt::sprintf(LOC("TEAMTALK_RESULT_COUNTS"), result->positive,
                               result->neutral, result->negative);
  result_morale =
      fmt::sprintf(LOC("TEAMTALK_RESULT_MORALE"), result->morale_delta);
  result_color = result->positive >= result->negative ? palette.positive
                                                      : palette.negative;
  has_result = true;
}

void TeamTalkDialog::renderResult() const
{
  const Theme::Palette& palette = Theme::palette();
  ImGui::Dummy(ImVec2(0.0F, scaled(Theme::Space::XS)));
  ImGui::PushTextWrapPos(0.0F);
  ImGui::TextColored(result_color, "%s", result_summary.c_str());
  ImGui::TextUnformatted(result_counts.c_str());
  ImGui::TextColored(palette.muted, "%s", result_morale.c_str());
  ImGui::PopTextWrapPos();
}

void TeamTalkDialog::prepareForMatch(GameController& controller,
                                     MatchEngine& engine, TeamID home_id,
                                     TeamID away_id)
{
  using enum TeamTalkMoment;
  const auto team = controller.getManagedTeam();
  const TeamID managed = team ? team->get().getId() : 0;
  const MatchState state = engine.getState();
  const int period = engine.getPeriod();
  const float minute = engine.getMatchTimeMinutes();
  if (team && (managed == home_id || managed == away_id) && !visible &&
      !open_requested && state != MatchState::FULL_TIME)
  {
    offerDueTalk(controller, engine, managed == home_id);
  }
  // An unanswered talk lapses once play has moved on.
  if (const bool lapsed = talkLapsed(moment, state, period, minute);
      lapsed && (visible || open_requested))
  {
    open_requested = false;
    dismiss_requested = visible;
  }
  // The talks' outcome plays its part in the match: only changes reach the
  // engine (each one resets its look-ahead).
  if (team && (managed == home_id || managed == away_id))
  {
    sendTalkModifiers(controller, engine, managed, managed == home_id);
  }
}

void TeamTalkDialog::offerDueTalk(GameController& controller,
                                  MatchEngine& engine, bool home)
{
  using enum TeamTalkMoment;
  const MatchState state = engine.getState();
  const int period = engine.getPeriod();
  const float minute = engine.getMatchTimeMinutes();
  const int own = home ? engine.getHomeScore() : engine.getAwayScore();
  const int other = home ? engine.getAwayScore() : engine.getHomeScore();
  const std::optional<TeamTalkMoment> offered =
      momentToOffer(pre_offered, half_offered, state, period, minute);
  if (offered && (isolated || controller.canGiveTeamTalk(*offered)))
  {
    if (*offered == PreMatch)
    {
      open(controller, *offered);
    }
    else
    {
      open(controller, *offered, own, other);
    }
  }
}

void TeamTalkDialog::sendTalkModifiers(GameController& controller,
                                       MatchEngine& engine, TeamID managed,
                                       bool managedHome)
{
  for (int half = 1; half <= 2; ++half)
  {
    const float modifier = isolated
                               ? isolatedModifier(local_modifiers, half)
                               : controller.getTeamTalkModifier(managed, half);
    float& applied = applied_talk[static_cast<std::size_t>(half - 1)];
    if (modifier == applied)
    {
      continue;
    }
    applied = modifier;
    engine.setTeamTalkModifier(managedHome, half, modifier);
  }
}

void TeamTalkDialog::renderForMatch(GameController& controller,
                                    MatchEngine& engine, TeamID home_id,
                                    TeamID away_id, bool embedded)
{
  prepareForMatch(controller, engine, home_id, away_id);
  render(controller, embedded);
  prepareForMatch(controller, engine, home_id, away_id);
}
