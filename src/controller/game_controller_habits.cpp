// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Skill training: teaching managed players new positions and habits.

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "model/player_habits.h"
#include "model/world_rng.h"

SkillTrainingForecast GameController::getSkillTrainingForecast(
    PlayerID player_id, SkillTrainingKind kind, std::uint8_t target) const
{
  SkillTrainingForecast refused;
  refused.error = SkillTrainingError::UnknownPlayer;
  const auto team = managedClub();
  if (!team || !gamedata) return refused;
  const auto player = gamedata->getPlayer(player_id);
  if (!player) return refused;
  if (player->get().getTeamId() != team->get().getId())
  {
    refused.error = SkillTrainingError::NotYourPlayer;
    return refused;
  }
  return SkillTrainingSystem::forecast(*gamedata, player->get(), kind, target,
                                       dayOrdinal(getCurrentDate()));
}

SkillTrainingError GameController::startSkillTraining(PlayerID player_id,
                                                      SkillTrainingKind kind,
                                                      std::uint8_t target)
{
  const auto team = managedClub();
  if (!team || !gamedata) return SkillTrainingError::UnknownPlayer;
  auto& players = gamedata->getPlayers();
  const auto found = players.find(player_id);
  if (found == players.end()) return SkillTrainingError::UnknownPlayer;
  if (found->second.getTeamId() != team->get().getId())
    return SkillTrainingError::NotYourPlayer;
  return SkillTrainingSystem::start(*gamedata, found->second, kind, target,
                                    dayOrdinal(getCurrentDate()));
}

bool GameController::stopSkillTraining(PlayerID player_id)
{
  const auto team = managedClub();
  if (!team || !gamedata) return false;
  auto& players = gamedata->getPlayers();
  const auto found = players.find(player_id);
  if (found == players.end() ||
      found->second.getTeamId() != team->get().getId() ||
      !found->second.getSkillset().training.active())
    return false;
  SkillTrainingSystem::stop(found->second);
  return true;
}
