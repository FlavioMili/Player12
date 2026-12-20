// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "model/squad_registration.h"

RegistrationOverview GameController::getRegistration(
    RegistrationScope scope) const
{
  if (!game || !hasSelectedTeam()) return {};
  return game->getRegistration().overview(game->getManagedTeamId(), scope,
                                          game->getCurrentDate());
}

RegistrationProblem GameController::setPlayerRegistered(RegistrationScope scope,
                                                        PlayerID player_id,
                                                        bool registered)
{
  if (!game || !hasSelectedTeam()) return RegistrationProblem::NoRules;
  return game->getRegistration().setRegistered(game->getManagedTeamId(), scope,
                                               player_id, registered,
                                               game->getCurrentDate());
}

RegistrationProblem GameController::autoPickRegistration(
    RegistrationScope scope)
{
  if (!game || !hasSelectedTeam()) return RegistrationProblem::NoRules;
  return game->getRegistration().autoPick(game->getManagedTeamId(), scope,
                                          game->getCurrentDate());
}

bool GameController::isRegisteredFor(PlayerID player_id, MatchType type) const
{
  if (!game || !gamedata) return true;
  const auto player = gamedata->getPlayer(player_id);
  return !player || game->getRegistration().mayPlay(player->get(), type);
}

std::optional<Lineup> GameController::getRegisteredLineup(TeamID team_id,
                                                          MatchType type) const
{
  return game ? game->registeredLineup(team_id, type) : std::nullopt;
}
