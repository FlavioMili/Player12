// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Board requests, promises and coaching courses of GameController.

#include <utility>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "model/board_requests.h"

GameController::BoardDeskView GameController::getBoardDesk() const
{
  BoardDeskView view;
  if (!game) return view;
  const BoardRequests& desk = game->getBoardRequests();
  const BoardRequests::Access access = game->boardAccess();
  view.licence = desk.courseQuote(access);
  view.course = desk.course();
  const auto team = managedClub();
  if (!team) return view;
  const TeamID team_id = team->get().getId();
  view.has_club = true;
  view.trust = desk.trust(access, team_id);
  view.history = desk.history(team_id);
  view.promises = desk.promisesOf(team_id);
  view.staff_budget = desk.staffBudget(*gamedata, team_id);
  view.staff_wages =
      std::as_const(*gamedata).getStaff().effects(team_id).weekly_payroll;
  for (std::size_t index = 0; index < BOARD_REQUEST_KINDS; ++index)
  {
    const auto kind = static_cast<BoardRequestKind>(index);
    for (std::size_t size = 0; size < BoardRequestModel::sizeCount(kind);
         ++size)
    {
      BoardOptionView option;
      option.ask =
          desk.ask(access, team_id, kind, static_cast<std::uint8_t>(size));
      option.obstacle = desk.obstacle(access, team_id, kind, option.ask.size);
      option.open_from = desk.openFrom(team_id, kind, access.today);
      view.options.push_back(option);
    }
  }
  return view;
}

BoardRequestRecord GameController::submitBoardRequest(BoardRequestKind kind,
                                                      std::uint8_t size)
{
  if (!game || !managedClub())
  {
    BoardRequestRecord record;
    record.kind = kind;
    record.reason = BoardReason::NoClub;
    return record;
  }
  return game->getBoardRequests().submit(game->boardAccess(), kind, size);
}

bool GameController::acceptBoardOffer(std::uint32_t record_id)
{
  return game && managedClub() &&
         game->getBoardRequests().accept(game->boardAccess(), record_id);
}

bool GameController::declineBoardOffer(std::uint32_t record_id)
{
  return game && managedClub() &&
         game->getBoardRequests().decline(game->boardAccess(), record_id);
}

std::optional<BoardReason> GameController::enrolLicenceCourse()
{
  if (!game) return BoardReason::NoClub;
  return game->getBoardRequests().enrolPrivately(game->boardAccess());
}

bool GameController::staffBudgetAllows(std::int64_t extra_wages) const
{
  const auto team = managedClub();
  if (!team || !game) return true;
  const TeamID team_id = team->get().getId();
  const std::int64_t wages =
      std::as_const(*gamedata).getStaff().effects(team_id).weekly_payroll;
  return wages + extra_wages <=
         game->getBoardRequests().staffBudget(*gamedata, team_id);
}
