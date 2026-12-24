// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Season end and off-season of GameController: the off-season Continue,
// past tables, the season summary and the board's targets.

#include <algorithm>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "model/transfer_negotiation.h"

namespace
{
uint32_t nextMessageId(const Inbox& inbox)
{
  return inbox.getMessages().empty() ? 0 : inbox.getMessages().back().id + 1;
}

bool hasUnreadSince(const Inbox& inbox, uint32_t first_new)
{
  return std::ranges::any_of(
      inbox.getMessages(), [first_new](const InboxMessage& message)
      { return message.id >= first_new && !message.read; });
}

template <typename Fixtures>
bool hasFixtureAhead(const Fixtures& fixtures, const GameDateValue& today)
{
  return std::ranges::any_of(
      fixtures, [&today](const Match& match)
      { return !match.isPlayed() && !(match.getDate() < today); });
}
}  // namespace

int GameController::advanceToNextEvent(int max_days)
{
  const std::scoped_lock runtime_lock(runtime_mutex);
  if (!editor_session.expired()) return 0;
  last_continue_stop = ContinueStop::None;
  if (!game || max_days <= 0 || !hasSelectedTeam()) return 0;
  continue_stop_requested = false;
  const TeamID managed = game->getManagedTeamId();
  const Inbox& inbox = game->getWorld().getInbox();
  game->resetSimulationProgress();
  continue_days_started = 0;
  // The length is not known in advance: the progress card shows the days.
  continue_days_total = 0;
  ContinueStop stop = ContinueStop::None;
  int days = 0;
  // Lives one day; why the run has to end there, if it does.
  const auto liveDay = [&]() -> ContinueStop
  {
    using enum ContinueStop;
    if (days >= max_days) return DayLimit;
    if (continue_stop_requested) return Requested;
    const uint32_t first_new = nextMessageId(inbox);
    const bool window_was_open = isTransferWindowOpen();
    simulateDay();
    ++days;
    const GameDateValue& today = game->getCurrentDate();
    if (game->getManagedTeamId() != managed) return LostJob;
    if (today.month == 7 && today.day == 1) return NewSeason;
    // Bids for the club's players reach the inbox, one unread a week.
    if (game->getLastCareerEvents().new_offer ||
        game->getLastNationalEvents().new_offer ||
        game->getLastNationalEvents().squad_to_pick)
      return Decision;
    // Only news that needs the manager arrives unread.
    if (hasUnreadSince(inbox, first_new)) return Message;
    if (!window_was_open && isTransferWindowOpen()) return WindowOpened;
    if (hasFixtureAhead(getTeamFixtures(managed), today)) return Fixture;
    return None;
  };
  const RunOfDays run(*this);
  while (stop == ContinueStop::None) stop = liveDay();
  endRunOfDays();
  last_continue_stop = stop;
  return days;
}

const char* GameController::continueStopKey(ContinueStop stop)
{
  using enum ContinueStop;
  switch (stop)
  {
    case None:
    case Fixture:
      return "CONTINUE_STOP_FIXTURE";
    case Message:
      return "CONTINUE_STOP_MESSAGE";
    case Decision:
      return "CONTINUE_STOP_DECISION";
    case WindowOpened:
      return "CONTINUE_STOP_WINDOW";
    case NewSeason:
      return "CONTINUE_STOP_NEW_SEASON";
    case LostJob:
      return "CONTINUE_STOP_LOST_JOB";
    case Requested:
      return "CONTINUE_STOP_REQUESTED";
    case DayLimit:
      break;
  }
  return "CONTINUE_STOP_DAY_LIMIT";
}

std::vector<uint16_t> GameController::getArchivedSeasons(
    LeagueID league_id) const
{
  return game ? game->getSeasonArchive().seasonsOf(league_id)
              : std::vector<uint16_t>{};
}

const std::vector<StandingRow>* GameController::getArchivedTable(
    uint16_t season, LeagueID league_id) const
{
  return game ? game->getSeasonArchive().table(season, league_id) : nullptr;
}

uint16_t GameController::getSeasonStartYear(uint16_t season) const
{
  return game ? game->getSeasonArchive().startYear(season) : 0;
}

std::optional<std::pair<LeagueID, uint16_t>> GameController::getArchivedPlacing(
    uint16_t season, TeamID team_id) const
{
  if (!game) return std::nullopt;
  return game->getSeasonArchive().placing(season, team_id);
}

const SeasonReview* GameController::getUnseenSeasonReview() const
{
  return game ? game->getSeasonArchive().unseenReview() : nullptr;
}

void GameController::markSeasonReviewSeen(uint16_t season)
{
  if (game) game->getSeasonArchive().markSeen(season);
}

std::optional<GameController::BoardTargets> GameController::getBoardTargets()
    const
{
  using enum ObjectiveGrade;
  const auto club = managedClub();
  if (!game || !club) return std::nullopt;
  const BoardState& board = game->getWorld().getBoardState();
  if (board.team_id != club->get().getId()) return std::nullopt;
  const Team& team = club->get();
  BoardTargets targets;
  targets.league = board.objective;
  targets.target_position = board.target_position;
  const std::vector<StandingRow> table = getStandings(team.getLeagueId());
  for (const StandingRow& row : table)
    if (row.team_id == team.getId() && row.played > 0)
      targets.position = row.position;
  if (targets.position > 0)
    targets.league_grade =
        BoardModel::gradeLeague(board.target_position, targets.position,
                                static_cast<int>(table.size()));

  const Game::CupRun run = game->cupRun(team.getId());
  targets.cup = board.cup_objective;
  targets.cup_still_in = run.still_in;
  targets.cup_grade =
      BoardModel::gradeCup(board.cup_objective, run.rounds_left, run.won,
                           run.still_in || !run.rounds_left.has_value());

  const Finances& finances = team.getFinances();
  targets.finances = board.finance_objective;
  targets.start_balance = board.start_balance;
  targets.finance_grade = BoardModel::gradeFinances(
      board.finance_objective, finances.getBalance(), board.start_balance,
      finances.getCurrentWageSpending(*gamedata, team) >
          finances.getWageBudget());

  // During the season young players are still earning their places: short
  // of the target is behind schedule, not yet a failure.
  targets.youth_target = board.youth_target;
  targets.young_regulars = game->youngRegulars(team.getId());
  targets.youth_grade =
      BoardModel::gradeYouth(board.youth_target, targets.young_regulars);
  if (targets.youth_grade == Failed) targets.youth_grade = Missed;
  // A board of an older save sets these targets at the next season start;
  // until then they are not judged (SeasonVerdictInputs::targets_set).
  if (!board.targets_set)
  {
    targets.cup_grade = Met;
    targets.finance_grade = Met;
    targets.youth_grade = Met;
  }
  return targets;
}
