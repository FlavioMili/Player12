// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "settings_manager.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

#include "global/language_manager.h"
#include "global/paths.h"
#include "global/runtime_paths.h"
#include "model/match_tuning.h"

using json = nlohmann::json;

namespace
{
void readDisplay(const json& j, Settings& settings)
{
  settings.language = j.value("language", settings.language);
  const auto resolution = j.value(
      "resolution",
      std::vector<int>{settings.resolution_width, settings.resolution_height});
  if (constexpr int MAX_RESOLUTION = 16384;
      resolution.size() == 2 && resolution[0] >= 640 && resolution[1] >= 480 &&
      resolution[0] <= MAX_RESOLUTION && resolution[1] <= MAX_RESOLUTION)
  {
    settings.resolution_width = resolution[0];
    settings.resolution_height = resolution[1];
  }
  settings.fullscreen = j.value("fullscreen", settings.fullscreen);
  settings.vsync = j.value("vsync", settings.vsync);
  settings.show_fps = j.value("show_fps", settings.show_fps);
  settings.match_detail =
      std::clamp(j.value("match_detail", settings.match_detail), 0, 2);
  settings.match_resolution = std::clamp(
      j.value("match_resolution", settings.match_resolution), 50, 100);
  settings.fps_limit =
      std::clamp(j.value("fps_limit", settings.fps_limit), 15, 360);
  settings.theme_preset =
      std::clamp(j.value("theme_preset", settings.theme_preset), 0, 5);
  settings.club_accent = j.value("club_accent", settings.club_accent);
  settings.accent_rgb = j.value("accent_rgb", settings.accent_rgb) & 0xFFFFFFU;
  const float scale = j.value("ui_scale", settings.ui_scale);
  settings.ui_scale = scale <= 0.0f ? 0.0f : std::clamp(scale, 0.75f, 2.0f);
  settings.compact_density =
      j.value("compact_density", settings.compact_density);
  settings.reduced_motion = j.value("reduced_motion", settings.reduced_motion);
  settings.color_vision =
      std::clamp(j.value("color_vision", settings.color_vision), 0, 2);
  settings.text_scale =
      std::clamp(j.value("text_scale", settings.text_scale), 0.85f, 1.5f);
  settings.screen_tips = j.value("screen_tips", settings.screen_tips);
  settings.screen_tips_seen =
      j.value("screen_tips_seen", settings.screen_tips_seen);
}

/** Saving and sound. */
void readSaveAndAudio(const json& j, Settings& settings)
{
  settings.autosave_frequency = std::clamp(
      j.value("autosave_frequency", settings.autosave_frequency), 0, 5);
  settings.autosave_backups =
      std::clamp(j.value("autosave_backups", settings.autosave_backups), 0, 9);
  settings.master_volume =
      std::clamp(j.value("master_volume", settings.master_volume), 0.0f, 1.0f);
  settings.crowd_volume =
      std::clamp(j.value("crowd_volume", settings.crowd_volume), 0.0f, 1.0f);
  settings.effects_volume = std::clamp(
      j.value("effects_volume", settings.effects_volume), 0.0f, 1.0f);
  settings.audio_muted = j.value("audio_muted", settings.audio_muted);
}

/** Live match and play mode. */
void readMatch(const json& j, Settings& settings)
{
  settings.pause_for_match_changes =
      j.value("pause_for_match_changes", settings.pause_for_match_changes);
  settings.pause_at_breaks =
      j.value("pause_at_breaks", settings.pause_at_breaks);
  settings.play_half_minutes =
      std::clamp(j.value("play_half_minutes", settings.play_half_minutes),
                 MatchTuning::Timing::MIN_PLAY_HALF_MINUTES,
                 MatchTuning::Timing::MAX_PLAY_HALF_MINUTES);
  settings.play_mode = j.value("play_mode", settings.play_mode);
  settings.play_auto_switch =
      std::clamp(j.value("play_auto_switch", settings.play_auto_switch), 0, 2);
  settings.play_pass_assist =
      std::clamp(j.value("play_pass_assist", settings.play_pass_assist), 0, 2);
  settings.play_dead_zone = std::clamp(
      j.value("play_dead_zone", settings.play_dead_zone), 0.05f, 0.5f);
}

void readKeyBindings(const json& j, Settings& settings)
{
  settings.key_bindings.clear();
  const auto bindings = j.find("key_bindings");
  if (bindings == j.end() || !bindings->is_object()) return;
  for (const auto& [action, chords] : bindings->items())
  {
    if (!chords.is_array()) continue;
    std::vector<std::string> names;
    for (const auto& chord : chords)
      names.push_back(chord.is_string() ? chord.get<std::string>() : "");
    settings.key_bindings[action] = std::move(names);
  }
}

void readHiddenColumns(const json& j, Settings& settings)
{
  settings.hidden_columns.clear();
  const auto views = j.find("hidden_columns");
  if (views == j.end() || !views->is_object()) return;
  for (const auto& [table, columns] : views->items())
  {
    if (!columns.is_array()) continue;
    std::vector<std::string> keys;
    for (const auto& column : columns)
      if (column.is_string()) keys.push_back(column.get<std::string>());
    if (!keys.empty()) settings.hidden_columns[table] = std::move(keys);
  }
}

// The read order is kept: a bad value leaves the later settings untouched.
void readSettings(const json& j, Settings& settings)
{
  readDisplay(j, settings);
  readSaveAndAudio(j, settings);
  readMatch(j, settings);
  readKeyBindings(j, settings);
  readHiddenColumns(j, settings);
}
}  // namespace

SettingsManager::SettingsManager() = default;

SettingsManager* SettingsManager::instance()
{
  static SettingsManager instance;
  return &instance;
}

void SettingsManager::load()
{
  std::ifstream in(RuntimePaths::settingsPath());
  if (!in)
  {
    std::cerr << "Settings file not found, using defaults.\n";
    return;
  }

  try
  {
    json j;
    in >> j;

    readSettings(j, settings_);
  }
  catch (const json::exception& exception)
  {
    std::cerr << "Invalid settings file, using defaults: " << exception.what()
              << '\n';
  }

  LanguageManager::instance().loadLanguage(settings_.language);
}

void SettingsManager::save() const
{
  json j;
  j["language"] = settings_.language;
  j["resolution"] = {settings_.resolution_width, settings_.resolution_height};
  j["fullscreen"] = settings_.fullscreen;
  j["fps_limit"] = settings_.fps_limit;
  j["vsync"] = settings_.vsync;
  j["show_fps"] = settings_.show_fps;
  j["match_detail"] = settings_.match_detail;
  j["match_resolution"] = settings_.match_resolution;
  j["theme_preset"] = settings_.theme_preset;
  j["club_accent"] = settings_.club_accent;
  j["accent_rgb"] = settings_.accent_rgb;
  j["ui_scale"] = settings_.ui_scale;
  j["compact_density"] = settings_.compact_density;
  j["reduced_motion"] = settings_.reduced_motion;
  j["color_vision"] = settings_.color_vision;
  j["text_scale"] = settings_.text_scale;
  j["screen_tips"] = settings_.screen_tips;
  j["screen_tips_seen"] = settings_.screen_tips_seen;
  j["autosave_frequency"] = settings_.autosave_frequency;
  j["autosave_backups"] = settings_.autosave_backups;
  j["master_volume"] = settings_.master_volume;
  j["crowd_volume"] = settings_.crowd_volume;
  j["effects_volume"] = settings_.effects_volume;
  j["audio_muted"] = settings_.audio_muted;
  j["pause_for_match_changes"] = settings_.pause_for_match_changes;
  j["pause_at_breaks"] = settings_.pause_at_breaks;
  j["play_half_minutes"] = settings_.play_half_minutes;
  j["play_mode"] = settings_.play_mode;
  j["play_auto_switch"] = settings_.play_auto_switch;
  j["play_pass_assist"] = settings_.play_pass_assist;
  j["play_dead_zone"] = settings_.play_dead_zone;
  j["key_bindings"] = settings_.key_bindings;
  j["hidden_columns"] = json::object();
  for (const auto& [table, columns] : settings_.hidden_columns)
    j["hidden_columns"][table] = columns;

  // Written next to the file and renamed over it, so a crash mid-write
  // never leaves a truncated settings file.
  const std::filesystem::path path = RuntimePaths::settingsPath();
  std::filesystem::path temporary = path;
  temporary += ".tmp";
  {
    std::ofstream out(temporary, std::ios::trunc);
    if (!out) return;
    out << j.dump(2);
    out.flush();
    if (!out) return;
  }
  std::error_code error;
  std::filesystem::rename(temporary, path, error);
  if (error)
  {
    std::cerr << "Could not save settings: " << error.message() << '\n';
    std::filesystem::remove(temporary, error);
  }
}

void SettingsManager::apply(SDL_Window* window) const
{
  if (!window) return;

  SDL_SetWindowFullscreen(window, settings_.fullscreen);
  // Window size (GUIView::applyWindowSettings), fps limit (main loop) and
  // VSync (renderer) are applied by the GUI.

  LanguageManager::instance().loadLanguage(settings_.language);
}
