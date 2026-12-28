// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

#include "database/save_manager.h"

class DatabaseConnection;

/**
 * Writes autosaves to disk on a thread of its own, so the simulation does not
 * wait for the disk or for the check of the written file.
 *
 * It works on a private copy of the career (SaveManager::snapshot) and goes
 * through SaveManager::persist, like any other save. Files are written one at
 * a time and in order. Destroying the writer waits for the file being written.
 */
class SaveWriter
{
 public:
  /** What became of a save: its timings, or why it failed. */
  using Finished = std::function<void(const SaveTimings& timings,
                                      const std::optional<SaveError>& error)>;

  /**
   * Starts writing @p snapshot to @p file, once the previous one is written.
   * @p finished is called on the writer's thread; it must not use the writer.
   */
  void start(std::shared_ptr<DatabaseConnection> snapshot,
             std::filesystem::path file, int backups, Finished finished);

  /** Returns once nothing is being written; its Finished call is over too. */
  void wait() const;

 private:
  mutable std::mutex mutex;
  mutable std::jthread worker;
};
