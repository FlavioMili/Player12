// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "database/save_writer.h"

#include <exception>
#include <utility>

#include "database/database_connection.h"

void SaveWriter::start(std::shared_ptr<DatabaseConnection> snapshot,
                       std::filesystem::path file, int backups,
                       Finished finished)
{
  const std::scoped_lock lock(mutex);
  if (worker.joinable()) worker.join();
  worker = std::jthread(
      [snapshot = std::move(snapshot), file = std::move(file), backups,
       finished = std::move(finished)]() mutable
      {
        SaveTimings timings;
        std::optional<SaveError> error;
        try
        {
          timings = SaveManager::persist(*snapshot, file, backups);
        }
        catch (const SaveFailure& failure)
        {
          error = failure.error;
        }
        catch (const std::exception& exception)
        {
          error.emplace();
          error->kind = SaveErrorKind::Io;
          error->detail = exception.what();
        }
        // The copy is as large as the career: free it before reporting.
        snapshot.reset();
        finished(timings, error);
      });
}

void SaveWriter::wait() const
{
  const std::scoped_lock lock(mutex);
  if (worker.joinable()) worker.join();
}
