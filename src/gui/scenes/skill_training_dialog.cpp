// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/scenes/skill_training_dialog.h"

#include <fmt/printf.h>
#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <format>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "global/language_manager.h"
#include "gui/widgets/theme.h"
#include "gui/widgets/widgets.h"
#include "model/player.h"

namespace
{
constexpr const char* POPUP_ID = "###skill_training_dialog";
constexpr float DIALOG_WIDTH = 460.0f;
constexpr float VIEWPORT_WIDTH_SHARE = 0.94f;
constexpr float VIEWPORT_HEIGHT_SHARE = 0.9f;

float scaled(float value) { return value * Theme::scale(); }

void wrapped(const ImVec4& color, const char* text)
{
  ImGui::PushTextWrapPos(0.0f);
  ImGui::TextColored(color, "%s", text);
  ImGui::PopTextWrapPos();
}
}  // namespace

void SkillTrainingDialog::open(PlayerID player)
{
  player_id = player;
  kind = SkillTrainingKind::LearnPosition;
  message.clear();
  open_requested = true;
}

bool SkillTrainingDialog::render(GameController& controller)
{
  if (open_requested)
  {
    open_requested = false;
    ImGui::OpenPopup(POPUP_ID);
  }
  if (!ImGui::IsPopupOpen(POPUP_ID)) return false;

  const ImGuiViewport* viewport = ImGui::GetMainViewport();
  const float width = std::min(scaled(DIALOG_WIDTH),
                               viewport->WorkSize.x * VIEWPORT_WIDTH_SHARE);
  ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always,
                          ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSizeConstraints(
      ImVec2(width, 0.0f),
      ImVec2(width, viewport->WorkSize.y * VIEWPORT_HEIGHT_SHARE));
  if (!ImGui::BeginPopupModal(POPUP_ID, nullptr,
                              ImGuiWindowFlags_AlwaysAutoResize |
                                  ImGuiWindowFlags_NoTitleBar |
                                  ImGuiWindowFlags_NoSavedSettings))
    return false;

  const Theme::Palette& palette = Theme::palette();
  bool changed = false;
  const auto player = controller.getGameData()->getPlayer(player_id);
  if (player)
  {
    {
      Theme::ScopedText heading(Theme::Text::TITLE);
      ImGui::TextUnformatted(
          fmt::sprintf(LOC("SKILL_DIALOG_TITLE"), player->get().getName())
              .c_str());
    }
    wrapped(palette.muted, LOC("SKILL_EXPLAIN"));
    ImGui::Separator();
    changed = player->get().getSkillset().training.active()
                  ? renderRunning(controller, player->get())
                  : renderNew(controller);
  }
  if (!message.empty())
    wrapped(message_error ? palette.negative : palette.positive,
            message.c_str());
  ImGui::Dummy(ImVec2(0.0f, scaled(Theme::Space::S)));
  if (UI::secondaryButton(LOC("TALK_CLOSE")) ||
      ImGui::IsKeyPressed(ImGuiKey_Escape, false) || !player)
    ImGui::CloseCurrentPopup();
  ImGui::EndPopup();
  return changed;
}

bool SkillTrainingDialog::renderRunning(GameController& controller,
                                        const Player& player)
{
  const SkillTraining& training = player.getSkillset().training;
  ImGui::TextUnformatted(
      std::format("{}: {}", LOC(HabitModel::kindKey(training.kind)),
                  HabitModel::targetName(training.kind, training.target))
          .c_str());
  UI::meter("", training.progress, 0.0f, Theme::palette().info,
            std::format("{:.0f}%", training.progress * 100.0f).c_str());
  if (!UI::secondaryButton(LOC("SKILL_STOP"))) return false;
  if (!controller.stopSkillTraining(player_id)) return false;
  message = LOC("SKILL_STOPPED");
  message_error = false;
  return true;
}

std::vector<std::uint8_t> SkillTrainingDialog::targets(
    const GameController& controller) const
{
  const std::size_t count = kind == SkillTrainingKind::LearnPosition
                                ? PlayerSkillset::ROLE_COUNT
                                : PLAYER_HABIT_COUNT;
  std::vector<std::uint8_t> result;
  for (std::size_t index = 0; index < count; ++index)
  {
    const auto option = static_cast<std::uint8_t>(index);
    // Out of the question for him: not listed. What only stands in the way
    // for now is listed with its reason.
    using enum SkillTrainingError;
    switch (controller.getSkillTrainingForecast(player_id, kind, option).error)
    {
      case UnknownPlayer:
      case NotYourPlayer:
      case InvalidTarget:
      case AlreadyKnows:
      case DoesNotHave:
      case WrongPosition:
      case GoalkeeperBarrier:
        break;
      default:
        result.push_back(option);
        break;
    }
  }
  return result;
}

bool SkillTrainingDialog::renderNew(GameController& controller)
{
  const Theme::Palette& palette = Theme::palette();
  ImGui::SetNextItemWidth(-FLT_MIN);
  if (ImGui::BeginCombo("##skill_kind", LOC(HabitModel::kindKey(kind))))
  {
    using enum SkillTrainingKind;
    for (const SkillTrainingKind option :
         {LearnPosition, LearnHabit, UnlearnHabit})
      if (ImGui::Selectable(LOC(HabitModel::kindKey(option)), option == kind))
      {
        kind = option;
        message.clear();
      }
    ImGui::EndCombo();
  }
  const std::vector<std::uint8_t> options = targets(controller);
  if (options.empty())
  {
    wrapped(palette.muted, LOC("SKILL_NOTHING_TO_TEACH"));
    return false;
  }
  if (!std::ranges::contains(options, target)) target = options.front();
  const bool habit = kind != SkillTrainingKind::LearnPosition;
  ImGui::SetNextItemWidth(-FLT_MIN);
  if (ImGui::BeginCombo("##skill_target", HabitModel::targetName(kind, target)))
  {
    for (const std::uint8_t option : options)
      if (ImGui::Selectable(HabitModel::targetName(kind, option),
                            option == target))
      {
        target = option;
        message.clear();
      }
    ImGui::EndCombo();
  }
  if (habit)
    wrapped(palette.muted,
            LOC(HabitModel::descriptionKey(static_cast<PlayerHabit>(target))));

  const SkillTrainingForecast forecast =
      controller.getSkillTrainingForecast(player_id, kind, target);
  const bool possible = forecast.error == SkillTrainingError::None;
  if (possible)
  {
    const auto percent = [](float share)
    { return static_cast<int>(std::lround(share * 100.0f)); };
    wrapped(palette.text,
            fmt::sprintf(LOC("SKILL_FORECAST"), forecast.weeks,
                         percent(forecast.success), percent(forecast.refusal))
                .c_str());
  }
  else if (message.empty())
  {
    wrapped(palette.warning, LOC(HabitModel::errorKey(forecast.error)));
  }
  ImGui::BeginDisabled(!possible);
  const bool start = UI::primaryButton(LOC("SKILL_START"));
  ImGui::EndDisabled();
  if (!start) return false;
  const SkillTrainingError error =
      controller.startSkillTraining(player_id, kind, target);
  message_error = error != SkillTrainingError::None;
  message = LOC(message_error ? HabitModel::errorKey(error) : "SKILL_STARTED");
  return true;
}
