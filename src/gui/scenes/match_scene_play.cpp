// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Play mode of the live match: taking control of the managed club's side,
// the pause menu with the assistance options, the zoomed 2D follow view and
// the overlay (active-player marker, power bar, radar).

#include <fmt/printf.h>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>

#include "global/language_manager.h"
#include "gui/gui_view.h"
#include "gui/input_actions.h"
#include "gui/render/match_kit_colors.h"
#include "gui/render/match_renderer_2d.h"
#include "gui/scenes/match_scene.h"
#include "gui/widgets/theme.h"
#include "gui/widgets/widgets.h"
#include "model/match_tuning.h"
#include "model/settings_manager.h"

namespace
{
/** Zoom of the 2D play view over the fitted pitch. */
constexpr float PLAY_ZOOM_2D = 2.0F;
/** Share of the gap to the follow point closed per second (2D). */
constexpr float FOLLOW_RATE_PER_SECOND = 4.0F;
/** The follow point leans this much toward the ball (0 = active player). */
constexpr float FOLLOW_BALL_SHARE = 0.55F;

float scaled(float value) { return value * Theme::scale(); }

PlayAutoSwitch autoSwitchFrom(int value)
{
  return static_cast<PlayAutoSwitch>(std::clamp(value, 0, 2));
}

/** Closed from outside the popup (full time, hand-back): close it in ImGui
 * too, so it does not block the other dialogs. */
void discardPlayMenuPopup(const char* id)
{
  if (ImGui::IsPopupOpen(id) &&
      ImGui::BeginPopupModal(id, nullptr, ImGuiWindowFlags_NoSavedSettings))
  {
    ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
  }
}

/** Opens and begins the modal pause menu; false while it is not shown. */
bool beginPlayMenuPopup(const char* id)
{
  if (!ImGui::IsPopupOpen(id))
  {
    ImGui::OpenPopup(id);
  }
  const ImGuiViewport* viewport = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always,
                          ImVec2(0.5F, 0.5F));
  ImGui::SetNextWindowSize(
      ImVec2(std::min(scaled(560.0F), viewport->WorkSize.x * 0.92F), 0.0F));
  const std::string title = std::string(LOC("PLAY_MENU_TITLE")) + id;
  return ImGui::BeginPopupModal(
      title.c_str(), nullptr,
      ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize);
}

/** Keeps the next menu button on the line (wrapping when embedded). */
void nextMenuButton(bool embedded)
{
  if (embedded)
  {
    UI::sameLineIfFits(scaled(130.0F));
  }
  else
  {
    ImGui::SameLine();
  }
}

/** A labelled three-way radio row. */
void renderAssistChoice(const char* label, int& value,
                        const std::array<const char*, 3>& options,
                        bool embedded, bool& changed)
{
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(label);
  for (int index = 0; index < 3; ++index)
  {
    if (!embedded)
    {
      ImGui::SameLine();
    }
    else if (index > 0)
    {
      UI::sameLineIfFits(
          ImGui::CalcTextSize(options[static_cast<std::size_t>(index)]).x +
          scaled(32));
    }
    ImGui::PushID(label);
    ImGui::PushID(index);
    if (ImGui::RadioButton(options[static_cast<std::size_t>(index)],
                           value == index))
    {
      value = index;
      changed = true;
    }
    ImGui::PopID();
    ImGui::PopID();
  }
}
}  // namespace

MatchPlayController::Options MatchScene::playOptions() const
{
  const Settings& settings = SettingsManager::instance()->get();
  MatchPlayController::Options options;
  options.autoSwitch = autoSwitchFrom(settings.play_auto_switch);
  options.passAssist =
      static_cast<std::uint8_t>(std::clamp(settings.play_pass_assist, 0, 2));
  options.deadZone = std::clamp(settings.play_dead_zone, 0.05F, 0.5F);
  return options;
}

bool MatchScene::canTakeControl() const
{
  return SettingsManager::instance()->get().play_mode && engine &&
         managed_is_home.has_value() && !match_finished &&
         !quick_result.valid() && !play.isActive() &&
         engine->getState() != MatchState::FULL_TIME;
}

void MatchScene::requestTakeControl()
{
  if (!canTakeControl())
  {
    return;
  }
  // The match stops first; the manager starts playing when ready.
  is_paused = true;
  paused_for_dialog = false;
  play_confirm = true;
}

void MatchScene::startPlaying()
{
  play_confirm = false;
  if (!canTakeControl())
  {
    return;
  }
  watch_speed = match_speed;
  watch_highlights = highlights_only;
  watch_camera = camera_mode;
  watch_focus = pitch_focus;
  engine->setPlayHalfMinutes(
      SettingsManager::instance()->get().play_half_minutes);
  // Physics and inputs stay in real time; only the match clock is compressed.
  match_speed = 1.0F;
  highlights_only = false;
  engine->setPlaybackMode(MatchPlaybackMode::FULL_MATCH);
  engine->setPlaybackSpeed(1.0F);
  engine->setHighlightPlaybackSpeed(1.0F);
  camera_mode = MatchCameraMode::PLAY;
  free_follow_ball = false;
  setPitchFocus(true);
  play_follow_ready = false;
  play.begin(*engine, *managed_is_home, playOptions());
  is_paused = false;
  paused_for_dialog = false;
}

bool MatchScene::canHandBack() const
{
  return play.isActive() && engine &&
         (is_paused || engine->getState() != MatchState::PLAYING);
}

void MatchScene::handBack()
{
  if (!play.isActive() || !engine)
  {
    return;
  }
  engine->setPlayHalfMinutes(0);
  play.end(*engine);
  play_menu = false;
  suspendKeyboardNavigation(false);
  setPlaybackSpeed(watch_speed);
  setHighlightsOnly(watch_highlights);
  camera_mode = watch_camera;
  setPitchFocus(watch_focus);
}

void MatchScene::openPlayMenu()
{
  if (!play.isActive() || match_finished)
  {
    return;
  }
  play_menu = true;
  play_menu_resume = false;
  is_paused = true;
  paused_for_dialog = false;
  play.clearPresses();
}

void MatchScene::closePlayMenu()
{
  play_menu = false;
  play_menu_resume = false;
  play.clearPresses();
}

void MatchScene::suspendKeyboardNavigation(bool suspend)
{
  if (suspend == nav_keyboard_suspended)
  {
    return;
  }
  ImGuiIO& io = ImGui::GetIO();
  if (suspend)
  {
    io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
  }
  else
  {
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  }
  nav_keyboard_suspended = suspend;
}

void MatchScene::updatePlay(float deltaTime)
{
  if (!play.isActive() || !engine)
  {
    return;
  }
  if (match_finished)
  {
    // Full time: the result is recorded with every player back to the AI.
    handBack();
    return;
  }
  const bool dialog = play_menu || play_confirm || show_substitutions ||
                      show_tactics || team_talk.isOpen();
  // The pause control (Esc, P, Start) opens the menu and, pressed again,
  // closes it: the same press never does both, since the menu itself does
  // not listen to Esc.
  if (play.takePauseRequest())
  {
    if (play_menu)
    {
      play_menu_resume = true;
    }
    else if (!dialog)
    {
      openPlayMenu();
    }
  }
  const bool driving = !is_paused && !dialog;
  suspendKeyboardNavigation(driving);
  // Real time while playing (the speed controls are hidden).
  // Buttons pressed while paused or in a dialog do nothing on the pitch.
  if (driving)
  {
    play.update(*engine, deltaTime, play_basis);
  }
  else
  {
    play.clearPresses();
  }
}

void MatchScene::predictPlay()
{
  if (!play.isActive() || !engine)
  {
    play_prediction.clear();
    return;
  }
  MatchPlayPrediction::Man man;
  const PlayerID current = engine->getControlledPlayer();
  if (engine->getState() == MatchState::PLAYING)
  {
    const Player* carrier = engine->getPossessionAttachment();
    for (const MatchPlayer& player : engine->getPlayers())
    {
      if (player.player == nullptr)
      {
        continue;
      }
      if (player.player == carrier && player.isHomeTeam != play.controlsHome())
      {
        man.defending = true;
      }
      if (player.player->getId() == current)
      {
        man.player = current;
        man.maxSpeed = player.maxSpeed;
      }
    }
    man.input = play.liveInput(play_basis, man.defending);
  }
  // Paused, the picture stands still.
  const bool still = is_paused || play_menu || play_confirm ||
                     show_substitutions || show_tactics || team_talk.isOpen();
  play_prediction.apply(snapshot, man, still ? 0.0F : frame_seconds);
}

void MatchScene::onExit()
{
  if (play.isActive() && engine && !quick_result.valid())
  {
    play.end(*engine);
  }
  suspendKeyboardNavigation(false);
  GUIScene::onExit();
}

MatchViewport MatchScene::playViewport2D(const MatchViewport& fitted,
                                         ImVec2 viewMin, ImVec2 viewMax)
{
  // Follow a point between the active footballer and the ball, damped with
  // real frame time so the camera glides at any frame rate.
  PitchPoint focus = engine->getBall().position;
  const PlayerID active = engine->getControlledPlayer();
  for (const MatchPlayer& player : engine->getPlayers())
  {
    if (active != 0 && (player.player != nullptr) &&
        player.player->getId() == active)
    {
      focus =
          PitchPoint{player.position.x +
                         ((focus.x - player.position.x) * FOLLOW_BALL_SHARE),
                     player.position.y +
                         ((focus.y - player.position.y) * FOLLOW_BALL_SHARE)};
    }
  }
  if (!play_follow_ready)
  {
    play_follow = focus;
    play_follow_ready = true;
  }
  else
  {
    const float blend = 1.0F - std::exp(-FOLLOW_RATE_PER_SECOND *
                                        std::min(frame_seconds, 0.1F));
    play_follow.x += (focus.x - play_follow.x) * blend;
    play_follow.y += (focus.y - play_follow.y) * blend;
  }
  MatchViewport zoomed = fitted;
  const float maxZoom = std::min((viewMax.x - viewMin.x) / fitted.width,
                                 (viewMax.y - viewMin.y) / fitted.height) /
                        PLAY_ZOOM_2D;
  const float wheelSteps = sandbox ? pending_zoom_steps : 0.0F;
  play_zoom_2d = std::clamp(play_zoom_2d * std::pow(1.15F, wheelSteps),
                            std::min(0.5F, maxZoom), maxZoom);
  zoomed.width = fitted.width * PLAY_ZOOM_2D * play_zoom_2d;
  zoomed.height = fitted.height * PLAY_ZOOM_2D * play_zoom_2d;
  const float centreX = (viewMin.x + viewMax.x) * 0.5F;
  const float centreY = (viewMin.y + viewMax.y) * 0.5F;
  // Follow the action within any space left around the whole pitch.
  const auto place =
      [](float centre, float span, float follow, float low, float high)
  {
    const float origin = centre - (follow * span);
    return std::clamp(origin, low, std::max(low, high - span));
  };
  zoomed.x = place(centreX, zoomed.width,
                   MatchPitch::matchSize().fractionX(play_follow.x), viewMin.x,
                   viewMax.x);
  zoomed.y = place(centreY, zoomed.height,
                   MatchPitch::matchSize().fractionY(play_follow.y), viewMin.y,
                   viewMax.y);
  return zoomed;
}

void MatchScene::renderPlayOverlay(const IMatchRenderer& renderer,
                                   ImVec2 viewMin, ImVec2 viewMax)
{
  if (!play.isActive())
  {
    return;
  }
  const PlayerID active = engine->getControlledPlayer();
  // The stick follows the screen: screen pixels per metre along the pitch's
  // length and width at the active footballer, from the view's projection.
  for (const MatchPlayer& player : engine->getPlayers())
  {
    if ((player.player == nullptr) || player.player->getId() != active)
    {
      continue;
    }
    float originX = 0.0F;
    float originY = 0.0F;
    float lengthX = 0.0F;
    float lengthY = 0.0F;
    float widthX = 0.0F;
    float widthY = 0.0F;
    constexpr float METRE_X = 1.0F / MatchTuning::Pitch::MATCH_LENGTH_METRES;
    constexpr float METRE_Y = 1.0F / MatchTuning::Pitch::MATCH_WIDTH_METRES;
    if (renderer.projectPitch(player.position, 0.0F, originX, originY) &&
        renderer.projectPitch(
            PitchPoint{player.position.x + METRE_X, player.position.y}, 0.0F,
            lengthX, lengthY) &&
        renderer.projectPitch(
            PitchPoint{player.position.x, player.position.y + METRE_Y}, 0.0F,
            widthX, widthY))
    {
      play_basis = {.lengthX = lengthX - originX,
                    .lengthY = lengthY - originY,
                    .widthX = widthX - originX,
                    .widthY = widthY - originY};
    }
  }
  MatchPlayOverlayState state;
  state.activePlayer = active;
  state.nextSwitch = play.nextSwitch();
  state.charging = play.isCharging();
  state.power = play.chargeShare(*engine);
  // Radar dots in the shirt colours, as the players appear in either view.
  const MatchKits kits = chooseMatchKits(home_team_id, away_team_id);
  state.homeColor = kits.home.shirt;
  state.awayColor = kits.away.shirt;
  drawMatchPlayOverlay(*ImGui::GetWindowDrawList(), renderer, snapshot, state,
                       viewMin, viewMax);
}

void MatchScene::renderPlayButtons(bool oneLine)
{
  if (!engine || !managed_is_home.has_value() || match_finished ||
      quick_result.valid())
  {
    return;
  }
  // The toolbar's height and natural widths.
  using enum UI::ButtonSize;
  const ImVec2 size(0.0F, ImGui::GetFrameHeight());
  const float group = scaled(Theme::Space::L);
  const auto place = [oneLine](const char* label, float gap)
  {
    if (oneLine)
    {
      ImGui::SameLine(0.0F, gap);
    }
    else
    {
      UI::sameLineIfFits(UI::buttonWidth(label, COMPACT), gap);
    }
  };
  if (!play.isActive())
  {
    if (!canTakeControl())
    {
      return;
    }
    // Before the first whistle this is the matchday "Play"; later it takes
    // over a watched match.
    const bool beforeKickOff = engine->getState() == MatchState::KICK_OFF &&
                               engine->getSimulatedSteps() == 0;
    const char* label =
        beforeKickOff ? LOC("MATCH_PLAY") : LOC("MATCH_TAKE_CONTROL");
    place(label, group);
    if (UI::primaryButton(label, size, COMPACT))
    {
      requestTakeControl();
    }
    if (ImGui::IsItemHovered())
    {
      ImGui::SetTooltip("%s", LOC("MATCH_PLAY_HINT"));
    }
    return;
  }
  place(LOC("PLAY_MENU"), group);
  if (UI::secondaryButton(LOC("PLAY_MENU"), size, COMPACT))
  {
    openPlayMenu();
  }
  place(LOC("MATCH_HAND_BACK"), -1.0F);
  ImGui::BeginDisabled(!canHandBack());
  if (UI::secondaryButton(LOC("MATCH_HAND_BACK"), size, COMPACT))
  {
    handBack();
  }
  ImGui::EndDisabled();
  if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
  {
    ImGui::SetTooltip("%s", LOC("MATCH_HAND_BACK_HINT"));
  }
}

void MatchScene::renderPlayControlsHelp() const
{
  const ImVec4 muted = Theme::palette().muted;
  ImGui::TextColored(muted, "%s", LOC("PLAY_CONTROLS_KEYBOARD"));
  // The keys as bound in Settings > Controls (the help is only built while
  // a dialog shows it).
  namespace Ids = Input::Ids;
  const auto key = [](std::string_view id)
  {
    const auto action = Input::registry().find(id);
    return action ? Input::registry().label(*action) : std::string("-");
  };
  const std::string pass = key(Ids::PLAY_PASS);
  const std::string shoot = key(Ids::PLAY_SHOOT);
  ImGui::TextWrapped(
      "%s",
      fmt::sprintf(LOC("PLAY_KEYS_TEXT"), key(Ids::PLAY_UP).c_str(),
                   key(Ids::PLAY_LEFT).c_str(), key(Ids::PLAY_DOWN).c_str(),
                   key(Ids::PLAY_RIGHT).c_str(), pass.c_str(), shoot.c_str(),
                   key(Ids::PLAY_THROUGH).c_str(), key(Ids::PLAY_LOB).c_str(),
                   key(Ids::PLAY_SWITCH).c_str(), key(Ids::PLAY_JOCKEY).c_str(),
                   pass.c_str(), shoot.c_str(), key(Ids::PLAY_PAUSE).c_str())
          .c_str());
  ImGui::Spacing();
  ImGui::TextColored(muted, "%s", LOC("PLAY_CONTROLS_GAMEPAD"));
  ImGui::TextWrapped("%s", LOC("PLAY_PAD_TEXT"));
  ImGui::Spacing();
  if (play.hasGamepad())
  {
    ImGui::TextUnformatted(
        fmt::sprintf(LOC("PLAY_GAMEPAD_CONNECTED"), play.gamepadName())
            .c_str());
  }
  else
  {
    ImGui::TextColored(muted, "%s", LOC("PLAY_NO_GAMEPAD"));
  }
}

void MatchScene::renderPlayConfirm()
{
  if (!play_confirm)
  {
    return;
  }
  const bool embedded = sandbox.has_value();
  constexpr const char* ID = "###play_confirm";
  if (!embedded)
  {
    if (!ImGui::IsPopupOpen(ID))
    {
      ImGui::OpenPopup(ID);
    }
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always,
                            ImVec2(0.5F, 0.5F));
    ImGui::SetNextWindowSize(
        ImVec2(std::min(scaled(560.0F), viewport->WorkSize.x * 0.92F), 0.0F));
    const std::string title = std::string(LOC("PLAY_CONFIRM_TITLE")) + ID;
    if (!ImGui::BeginPopupModal(
            title.c_str(), nullptr,
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize))
    {
      return;
    }
  }
  const std::string& club = *managed_is_home ? home_name : away_name;
  ImGui::TextWrapped(
      "%s", fmt::sprintf(LOC("PLAY_CONFIRM_TEXT"), club.c_str()).c_str());
  ImGui::Spacing();
  renderPlayControlsHelp();
  ImGui::Spacing();
  if (UI::primaryButton(LOC("PLAY_START")))
  {
    if (!embedded)
    {
      ImGui::CloseCurrentPopup();
    }
    startPlaying();
  }
  ImGui::SameLine();
  if (UI::secondaryButton(LOC("PLAY_CANCEL")) ||
      ImGui::IsKeyPressed(ImGuiKey_Escape, false))
  {
    if (!embedded)
    {
      ImGui::CloseCurrentPopup();
    }
    play_confirm = false;
  }
  if (!embedded)
  {
    ImGui::EndPopup();
  }
}

void MatchScene::renderPlayMenu()
{
  const bool embedded = sandbox.has_value();
  // A dialog chosen from the menu opens once the menu has gone.
  if (!play_menu && play_menu_next != PlayMenuNext::NONE &&
      !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId))
  {
    if (play_menu_next == PlayMenuNext::TACTICS)
    {
      showTactics(true);
    }
    else
    {
      showSubstitutions(true);
    }
    play_menu_next = PlayMenuNext::NONE;
  }
  constexpr const char* ID = "###play_menu";
  if (!play_menu)
  {
    if (!embedded)
    {
      discardPlayMenuPopup(ID);
    }
    return;
  }
  if (!embedded && !beginPlayMenuPopup(ID))
  {
    return;
  }
  const auto close = [this, embedded]
  {
    if (!embedded)
    {
      ImGui::CloseCurrentPopup();
    }
    closePlayMenu();
  };
  if (UI::primaryButton(LOC("MATCH_RESUME")) || play_menu_resume)
  {
    close();
    is_paused = false;
  }
  nextMenuButton(embedded);
  if (UI::secondaryButton(LOC("MATCH_TACTICS_TITLE")))
  {
    close();
    play_menu_next = PlayMenuNext::TACTICS;
  }
  nextMenuButton(embedded);
  if (UI::secondaryButton(LOC("SUBSTITUTION_TITLE")))
  {
    close();
    play_menu_next = PlayMenuNext::SUBSTITUTIONS;
  }
  nextMenuButton(embedded);
  if (UI::secondaryButton(LOC("MATCH_HAND_BACK")))
  {
    close();
    handBack();
  }

  // Assistance: saved with the settings and applied at once.
  ImGui::SeparatorText(LOC("PLAY_ASSISTANCE"));
  Settings& settings = SettingsManager::instance()->get();
  bool changed = false;
  renderAssistChoice(LOC("PLAY_AUTO_SWITCH"), settings.play_auto_switch,
                     {LOC("PLAY_SWITCH_MANUAL"), LOC("PLAY_SWITCH_ASSISTED"),
                      LOC("PLAY_SWITCH_AUTO")},
                     embedded, changed);
  if (ImGui::IsItemHovered())
  {
    ImGui::SetTooltip("%s", LOC("PLAY_AUTO_SWITCH_HINT"));
  }
  renderAssistChoice(LOC("PLAY_PASS_ASSIST"), settings.play_pass_assist,
                     {LOC("PLAY_ASSIST_NONE"), LOC("PLAY_ASSIST_NORMAL"),
                      LOC("PLAY_ASSIST_STRONG")},
                     embedded, changed);
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(LOC("PLAY_DEAD_ZONE"));
  ImGui::SameLine();
  ImGui::SetNextItemWidth(scaled(180.0F));
  // The slider applies while dragged and is saved when let go.
  if (ImGui::SliderFloat("##play_dead_zone", &settings.play_dead_zone, 0.05F,
                         0.5F, "%.2f"))
  {
    play.setOptions(playOptions());
  }
  if (ImGui::IsItemDeactivatedAfterEdit())
  {
    changed = true;
  }
  if (changed)
  {
    SettingsManager::instance()->save();
    play.setOptions(playOptions());
  }

  ImGui::SeparatorText(LOC("PLAY_CONTROLS"));
  renderPlayControlsHelp();
  if (!embedded)
  {
    ImGui::EndPopup();
  }
}
