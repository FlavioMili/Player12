// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <imgui.h>

#include <cstdint>
#include <functional>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "audio/match_audio.h"
#include "global/background_task.h"
#include "gui/gui_scene.h"
#include "gui/render/imatch_renderer.h"
#include "gui/render/match_play_overlay.h"
#include "gui/render/match_renderer_3d.h"
#include "gui/scenes/match_analysis_panel.h"
#include "gui/scenes/match_play_controller.h"
#include "gui/scenes/match_play_prediction.h"
#include "gui/scenes/match_scene_tuning.h"
#include "gui/scenes/match_subs_panel.h"
#include "gui/scenes/match_tactics_panel.h"
#include "gui/scenes/match_touchline.h"
#include "gui/scenes/team_talk_dialog.h"
#include "model/match_engine.h"
#include "model/match_tuning.h"

/** Which renderer presents the live match. */
enum class MatchViewMode : std::uint8_t
{
  PITCH_2D,
  BROADCAST_3D,
};

/**
 * Live match of the managed club (or any two clubs for tooling).
 *
 * Before kick-off the managed selection is validated for the fixture: an
 * injured or suspended player blocks the match until the lineup is fixed
 * (auto-fix or the lineup screen). The engine then starts with every
 * player's persistent condition, the AI substitutes only for the opponent
 * unless the manager lets the assistant handle changes, and the finished
 * match is recorded with its full engine report and consequences.
 *
 * Play mode: the manager can play his club's match himself (Play, or Take
 * control while watching), driving one footballer at a time on the same
 * simulation (see MatchPlayController), and hand it back to the AI at a
 * stoppage or from the pause menu.
 */
class MatchScene : public GUIScene
{
 public:
  /**
   * A match played outside the career (the match sandbox): nothing is
   * recorded, and full time hands the engine to `on_finish` instead.
   */
  struct Sandbox
  {
    /**
     * Builds the engine (seed, condition, familiarity included) in place of
     * the fixture's setup, so a replay can build the same match again.
     */
    std::function<std::unique_ptr<MatchEngine>()> make_engine;
    /** Called once with the finished engine, in place of the result. */
    std::function<void(const MatchEngine&)> on_finish;
    /** Observer attached to the engine for the whole match (may be null). */
    MatchRecorder* recorder = nullptr;
    /** Draws the sandbox's own windows over the match each frame; it may
     * pause the match (`paused`) and step the engine while paused. */
    std::function<void(MatchEngine&, bool& paused)> on_render;
    /** Draws the sandbox's own buttons in the match controls (after Leave),
     * on the same line as them. */
    std::function<void()> on_controls;
    /**
     * Set: the side panel is one scrolling column of collapsible sections
     * (statistics, events, then these, drawn by the sandbox; it may pause
     * the match and step the engine while paused).
     */
    std::function<void(MatchEngine&, bool& paused)> on_side_panel;
    /** Embedded analysis area beside the pitch. */
    std::function<void(MatchEngine&, bool&)> on_debug_panel;
    std::function<bool()> debugger_visible;
    std::function<void(bool)> set_debugger;
    std::function<void(bool)> set_true_view;
    std::function<void(bool)> engine_tools_visible;
    /** The moment the pitch shows in place of the live match (a rewound
     * review), or null for the live match. */
    std::function<const MatchEngine*()> shown_engine;
    /** True: the pitch is the 3D view with no figures (the sandbox's true
     * view draws the engine's shapes in their place). */
    std::function<bool()> true_view;
    /** A click on the pitch (released without a drag), for the overlay. */
    struct ViewClick
    {
      bool clicked = false;
      bool ctrl = false;
      float x = 0.0F;
      float y = 0.0F;
    };
    /** Draws over the pitch just rendered, inside its clip (the true view's
     * shapes, the inspector's overlays), from the engine and snapshot it
     * shows. */
    std::function<void(const IMatchRenderer&, const MatchEngine&,
                       const MatchRenderSnapshot&, const ViewClick&)>
        on_view_overlay;
  };

  MatchScene(class GUIView* guiView_ptr, uint16_t home_id, uint16_t away_id);
  MatchScene(class GUIView* guiView_ptr, uint16_t home_id, uint16_t away_id,
             Sandbox sandbox);

  void onEnter() override;
  void handleEvent(const SDL_Event& event) override;
  void update(float deltaTime) override;
  void render() override;
  void onExit() override;
  SceneID getID() const override;

 private:
  friend class GameFlowTest_GUIFlowLifecycle_Test;
  friend class GameFlowTest_ManagedMatchIntegration_Test;
  friend class GameFlowTest_ManagementScreensMidSeason_Test;
  friend class GameFlowTest_WatchedMatchSeedIsDeterministic_Test;
  friend class GameFlowTest_WatchedCupTieIsPlayedToAWinner_Test;
  friend class MatchRenderer3DSceneTest_SwitchesViewsAndCapturesFrames_Test;

  /** A selected player who may not take part in today's fixture. */
  struct LineupProblem
  {
    PlayerID id{};
    std::string name;
    std::string reason;
    /** The assistant's pick for the slot (empty: none or bench only). */
    std::string replacement;
  };

  // What the assistant may decide for the manager; kept for the session.
  /** Substitutions for the managed side (off: only the manager's). The
   * lineup assistant lives in the game (GameController). */
  inline static bool assistant_substitutions = false;

  uint16_t home_team_id;
  uint16_t away_team_id;
  /** Set for a sandbox match (see Sandbox). */
  std::optional<Sandbox> sandbox;

  std::string home_name;
  std::string away_name;

  /** Side of the managed club, if it plays in this match. */
  std::optional<bool> managed_is_home;
  /** Type of today's calendar fixture between the teams, if there is one. */
  std::optional<MatchType> fixture_type;
  /** Weekday, date and kick-off of that fixture ("Sun 17 Aug 20:45"). */
  std::string fixture_when;
  std::vector<LineupProblem> lineup_problems;
  std::string lineup_status;
  /** What the assistant changed before kick-off, shown in the HUD. */
  std::string pre_match_note;

  std::unique_ptr<MatchEngine> engine;
  /** Quick result running on a worker thread (declared after the engine
   * so it is joined before the engine is destroyed). */
  std::jthread quick_result_worker;
  std::future<void> quick_result;
  /** Crowd, whistle and ball sounds of the live match. */
  std::unique_ptr<MatchAudio> audio;
  /** Seconds the "skipping to the next highlight" note stays visible. */
  float skip_indicator_seconds = 0.0F;
  std::unique_ptr<IMatchRenderer> renderer_2d;
  std::unique_ptr<MatchRenderer3D> renderer_3d;
  /** The graphics card view is set up once a match, when 3D is first drawn. */
  bool gpu_painter_tried = false;
  MatchViewMode view_mode = MatchViewMode::PITCH_2D;
  MatchCameraMode camera_mode = MatchCameraMode::BROADCAST;
  bool show_player_names = false;
  /** Kick-off of today's fixture (minutes after midnight, -1 unknown). */
  int kickoff_minutes = -1;
  /** Daylight 3D presentation (default for day kick-offs). */
  bool day_look = false;
  /** Time-of-day and weather overrides for the 3D view. */
  MatchTimeOfDay time_of_day = MatchTimeOfDay::AUTO;
  MatchWeather match_weather = MatchWeather::CLEAR;
  /** Pitch-control overlay on the 2D view. */
  bool pressure_overlay = false;
  float pending_zoom_steps = 0.0F;
  float watch_zoom_2d = 1.0F;
  float play_zoom_2d = 1.0F;
  /** Mouse input over the 3D view waiting for the next rendered frame. */
  MatchCameraInput pending_camera_input;
  /** The free camera orbits the moving ball (B). */
  bool free_follow_ball = false;
  /** "Pitch focus": the view fills the window under a compact HUD (F). */
  bool pitch_focus = false;
  /** Statistics and events hidden so the view gets the whole width. */
  bool side_panels_hidden = false;
  /** Width of the focus HUD's control strip last frame (right-aligned). */
  float focus_controls_width = 0.0F;
  float frame_seconds = 0.0F;

  bool match_finished = false;
  /** "a.e.t." / "4-3 on penalties" under the full-time score (built once). */
  std::string decided_by;
  bool decided_by_ready = false;

  /** Multiplier of the engine's real-time pace (1x = real time). */
  float match_speed = 1.0F;
  bool highlights_only = false;
  bool is_paused = false;
  TeamTalkDialog team_talk;
  MatchAnalysisPanel analysis_panel;

  bool show_substitutions = false;
  /** Substitutions dialog: planned changes, swaps and the assistant. */
  MatchSubsPanel subs_panel;
  bool show_tactics = false;
  /** Tactics dialog: style, instructions and formation during play. */
  MatchTacticsPanel tactics_panel;
  /** Play was paused by opening a matchday dialog (resumes on close). */
  bool paused_for_dialog = false;
  /** The match was in a break (half-time, around extra time, shootout)
   * last frame: entering one pauses the managed club's match. */
  bool in_break = false;
  /** The last update skipped ahead: the next frame's time (which includes
   * the skip's own work) is clamped so play does not jump. */
  bool skipped_last_update = false;
#ifdef DEBUG
  bool show_ai_debug = false;
#endif

  // --- Play mode -------------------------------------------------------------
  /** Devices, buttons and the active footballer of the human's side. */
  MatchPlayController play;
  /** Draws his man without the delay of the simulation steps. */
  MatchPlayPrediction play_prediction;
  /** Applies it to the picture about to be drawn. */
  void predictPlay();
  /** "Take control" asked: the paused match waits on the confirmation. */
  bool play_confirm = false;
  /** The play-mode pause menu is open. */
  bool play_menu = false;
  /** The pause control was pressed again with the menu open: it closes
   * (from inside the popup) and play resumes. */
  bool play_menu_resume = false;
  /** Matchday dialog to open once the pause menu has closed. */
  enum class PlayMenuNext : std::uint8_t
  {
    NONE,
    TACTICS,
    SUBSTITUTIONS
  };
  PlayMenuNext play_menu_next = PlayMenuNext::NONE;
  /** How the match was being watched, restored on hand-back. */
  float watch_speed = 1.0F;
  bool watch_highlights = false;
  MatchCameraMode watch_camera = MatchCameraMode::BROADCAST;
  bool watch_focus = false;
  /** ImGui keyboard navigation is off while the keys drive the pitch. */
  bool nav_keyboard_suspended = false;
  /** Damped centre of the zoomed 2D play view (metres). */
  PitchPoint play_follow{MatchTuning::Pitch::MATCH_CENTRE_X_METRES,
                         MatchTuning::Pitch::MATCH_CENTRE_Y_METRES};
  bool play_follow_ready = false;
  /** Stick-to-pitch mapping of the view on screen (last frame). */
  PlayScreenBasis play_basis;
  /** Render snapshot refilled every frame (no per-frame allocation). */
  MatchRenderSnapshot snapshot;

  std::string substitution_status;
  /** Feed rows: indices into the engine's events (key moments by default). */
  std::vector<std::size_t> visible_events;
  std::size_t indexed_events = 0;
  bool show_all_events = false;
  bool indexed_show_all = false;
  bool substitution_refused = false;
  std::string debug_status;
  float scene_entry_milliseconds = 0.0F;
  float last_update_milliseconds = 0.0F;
  float maximum_update_milliseconds = 0.0F;
  std::uint64_t slow_update_count = 0;
  float last_render_milliseconds = 0.0F;
  float average_render_milliseconds = 0.0F;

  /** Re-checks the managed selection against today's fixture. */
  void refreshLineupProblems();
  /** Lets the assistant replace unavailable players (notes the changes). */
  void applyLineupFix();
  /** Builds the engine once the selection is valid. */
  void startMatch();
  /** AI substitutions: opponent always, managed side only via assistant. */
  void applySubstitutionPolicy();
  /** Performs a manual change now; false (with a reason) when refused. */
  bool substitute(PlayerID outgoing, PlayerID incoming);
  /** The managed side's touchline (only when the managed club plays). */
  [[nodiscard]] std::optional<TouchlineContext> touchline();
  /** Shows or hides a matchday dialog (pausing play if the user wants). */
  void showSubstitutions(bool show);
  void showTactics(bool show);
  /** Resumes play once no matchday dialog is left open. */
  void dialogClosed();
  /** The view with the shouts bar under it (managed matches). */
  void renderPitchArea(ImVec2 size);
  /** Shouts chip in the bottom-right corner of the focus view. */
  void renderFocusShouts(ImVec2 origin, ImVec2 size);
  /** Records the result with the full engine report and shows the report. */
  bool finishMatch();
  /** Plays the rest of the match instantly, then finishes it. */
  bool quickResult();
  [[nodiscard]] std::string clockText() const;
  [[nodiscard]] ImU32 teamColor(bool home) const;

  /** Pauses the managed club's match when it has just reached a break. */
  void pauseAtBreak();

  // Play mode (match_scene_play.cpp).
  [[nodiscard]] MatchPlayController::Options playOptions() const;
  /** The managed club's live match can be taken over now. */
  [[nodiscard]] bool canTakeControl() const;
  /** Pauses and asks for confirmation before control is taken. */
  void requestTakeControl();
  /** Hands the managed side's active footballer to the human. */
  void startPlaying();
  /** At a stoppage or while paused the AI can take the team back. */
  [[nodiscard]] bool canHandBack() const;
  void handBack();
  void openPlayMenu();
  void closePlayMenu();
  /** Device input and switching before the engine advances. */
  void updatePlay(float deltaTime);
  /** ImGui keyboard navigation off while the keys drive the pitch. */
  void suspendKeyboardNavigation(bool suspend);
  /** Marker, labels, power bar and radar over the view; stick mapping. */
  void renderPlayOverlay(const IMatchRenderer& renderer, ImVec2 viewMin,
                         ImVec2 viewMax);
  /** Zoomed 2D viewport following the ball and the active footballer. */
  [[nodiscard]] MatchViewport playViewport2D(const MatchViewport& fitted,
                                             ImVec2 viewMin, ImVec2 viewMax);
  /** Play / Take control / Hand back / Menu buttons; an overlay sized by its
   * content keeps them on @p oneLine. */
  void renderPlayButtons(bool oneLine);
  void renderPlayConfirm();
  void renderPlayMenu();
  /** Keyboard and gamepad layout, as text rows. */
  void renderPlayControlsHelp() const;
  void setPlaybackSpeed(float speed);
  void setHighlightsOnly(bool enabled);
  void setViewMode(MatchViewMode mode);
  void setCameraMode(MatchCameraMode mode);
  /** Enters or leaves pitch focus (full-window view with overlay HUD). */
  void setPitchFocus(bool enabled);
  void setSidePanelsHidden(bool hidden);
  /** Hands the 3D view to the free camera from the pose on screen. */
  void takeFreeCamera();
  void setFreeFollowBall(bool follow);
  /** Toggles the real window between windowed and full screen. */
  void toggleWindowFullscreen();
  /** Orbit, pan, zoom and double-click over the view (last item). */
  void handleViewInput();
  /** Zoom about the pitch centre; 1x restores the full stadium view. */
  MatchViewport watchViewport2D(const MatchViewport& fitted, ImVec2 viewSize,
                                float wheelSteps);
  void renderPitchFocus();
  void renderFocusHud(ImVec2 origin, ImVec2 size);
  void renderLineupGate();
  void renderQuickResultProgress();
  void renderSandboxMatch();
  void renderSandboxOverview(float width);
  void renderSandboxTouchline(float width, float height);
  void renderSandboxRoster();
  void loadSandboxFonts();
  ImFont* sandbox_regular = nullptr;
  ImFont* sandbox_bold = nullptr;
  int sandbox_tab = 0;
  bool sandbox_ui_ready = false;
  float sandbox_normal_toolbar = 32;
  void renderScoreboard();
  void renderTimeline();
  /** Appends new engine events to the (optionally filtered) feed. */
  void refreshVisibleEvents();
  void renderControls();
  /** The sandbox's windows over the match (see Sandbox::on_render). */
  void renderSandboxTools();
  /** A sandbox's side panel: statistics, events and its own sections in
   * one scrolling column (Sandbox::on_side_panel). */
  void renderSandboxPanel(ImVec2 size);
  /** A sandbox match showing its true view (Sandbox::true_view). */
  [[nodiscard]] bool sandboxTrueView() const;
  /** The view's own controls, against the right edge of the toolbar. */
  void renderViewControls();
  [[nodiscard]] float viewControlsWidth() const;
  /** The speeds fold into a list when the toolbar is short of room. */
  [[nodiscard]] bool speedNeedsList() const;
  [[nodiscard]] bool settingsAvailable() const;
  /** View and assistant choices behind the Options button. */
  void renderOptionsPopup(ImVec2 topRight);
  void renderFreeCameraOptions();
  /** Time of day and weather, as far as the active 3D view can show them. */
  void renderSkyOptions();
  void prepareGpuPainter();
  void renderPitch(ImVec2 size);
  void renderStatistics(ImVec2 size);
  void renderEvents(ImVec2 size);
  void renderSubstitutionsModal();
  void renderTacticsModal();
#ifdef DEBUG
  void renderDebugLines();
  void exportDebugSnapshot();
#endif
};
