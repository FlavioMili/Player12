// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <filesystem>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "database/world/world_document.h"
#include "global/background_task.h"
#include "global/crash_report.h"
#include "gui/gui_scene.h"
#include "gui/gui_view.h"
#include "gui/scenes/world_choice_dialog.h"

/**
 * @brief Scene for the main menu.
 */
class MainMenuScene : public GUIScene
{
 public:
  /**
   * @brief Constructs a new MainMenuScene.
   * @param guiView_ptr Pointer to the GUIView.
   */
  explicit MainMenuScene(GUIView* guiView_ptr);

  /**
   * @brief Destroys the MainMenuScene.
   */
  ~MainMenuScene() override = default;

  /** Starts a new career in @p slot with @p world (null: built-in world) on
   * the next frames, with the usual loading screen. */
  void beginCareer(int slot, std::shared_ptr<const World::Document> world);

  /** Opens the new-career slot picker; the chosen slot starts a career in
   * @p world (null: the world choice is asked first). */
  void chooseSlotFor(std::shared_ptr<const World::Document> world);

  /** Drag and drop: world databases are accepted when a new career is
   * being started. */
  void handleEvent(const SDL_Event& event) override;

  /**
   * @brief Populated when the scene is entered. Caches the save slot metadata.
   */
  void onEnter() override;

  /**
   * @brief Updates scene logic.
   * @param deltaTime Time elapsed since last update.
   */
  void update(float deltaTime) override;

  /**
   * @brief Renders the scene.
   */
  void render() override;

  /**
   * @brief Gets the ID of this scene.
   * @return The SceneID (MAIN_MENU).
   */
  [[nodiscard]] SceneID getID() const override;
  /** Still unless a career is loading. */
  [[nodiscard]] bool isStill() const override { return loading_slot == 0; }

 private:
  friend class GameFlowTest_GUIFlowLifecycle_Test;
  bool is_new_game = false;
  bool slot_picker_requested = false; /**< Opens on the next frame. */
  int loading_slot = 0;
  bool is_loading_rendered = false;
  bool loading_operation_started = false;
  std::jthread loading_worker;
  std::future<bool> loading_operation;
  std::vector<GameController::SaveSlotMetadata> cached_metadata;
  int latest_career_slot = 0; /**< Most recently saved career, 0 = none. */
  int overwrite_slot = 0;     /**< Occupied slot awaiting confirmation. */

  // Save management: backups, restore, delete and load errors.
  int backups_slot = 0; /**< Slot whose backups dialog is open. */
  bool backups_requested = false;
  std::vector<SaveBackup> backups; /**< Read when the dialog opens. */
  std::vector<std::string> backup_labels;
  std::filesystem::path restore_candidate; /**< Awaiting confirmation. */
  std::filesystem::path pending_restore;   /**< Restored by the loader. */
  int delete_slot = 0; /**< Slot awaiting delete confirmation. */
  std::string delete_text;
  int load_error_slot = 0; /**< Slot whose load just failed. */
  bool load_error_requested = false;
  std::string load_error_text;
  std::filesystem::path recovery_backup; /**< Newest usable backup, offered. */
  std::string recovery_text;

  // Report of a crashed earlier session, shown once until acknowledged.
  std::optional<CrashReport::Pending> crash_notice;
  bool crash_notice_requested = false;
  std::string crash_notice_text;

  /** Why some or all texts are English, empty when nothing fell back. */
  std::string language_notice;

  // New-career world choice.
  WorldChoiceDialog world_choice;
  int world_slot = 0; /**< Slot the world choice is for. */
  /** World the career being started is built from (null: built-in). */
  std::shared_ptr<const World::Document> start_world;
  /** World already chosen (World editor): the slot picker then starts it. */
  std::shared_ptr<const World::Document> pending_world;
  /** File dropped before a slot was chosen; imported by the world choice. */
  std::filesystem::path dropped_file;

  void loadCachedMetadata();
  void renderBackdrop() const;
  void renderSlotPicker();
  void renderSlotActions(int slot,
                         const GameController::SaveSlotMetadata& metadata);
  void renderBackups();
  void renderLoadError();
  void renderCrashNotice();
  void renderVersion() const;
  void renderLanguageNotice() const;
  void openBackups(int slot);
  /** Opens the load error dialog for @p slot with its recovery offer. */
  void showLoadError(int slot, std::string text);
  void startSlot(int slot, bool newGame);
  /** A slot was chosen for a new career: start it or ask for the world. */
  void beginNewCareer(int slot);
  void handleWorldChoice(const WorldChoiceDialog::Result& choice);
};
