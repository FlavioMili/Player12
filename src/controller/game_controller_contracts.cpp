// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Manager contracts of the GameController: renewals, compensation, the record
// against clubs and the managers of a league.

#include <algorithm>

#include "controller/game_controller.h"
#include "database/gamedata.h"
#include "model/game.h"

const ContractRenewal* GameController::getContractRenewal() const
{
  if (!hasCareer() || !hasSelectedTeam()) return nullptr;
  const ContractRenewal& renewal = game->getCareer().getRenewal();
  return renewal.active ? &renewal : nullptr;
}

RenewalAnswer GameController::requestContractRenewal()
{
  if (!hasCareer() || !hasSelectedTeam()) return RenewalAnswer::NoJob;
  return game->getCareer().requestRenewal(
      game->getCurrentDate(), game->getWorld().getBoardState().confidence);
}

OfferReply GameController::negotiateContractRenewal(
    const ContractDemand& demand)
{
  if (!hasCareer()) return OfferReply::Withdrawn;
  return game->getCareer().negotiateRenewal(demand, game->getCurrentDate());
}

bool GameController::acceptContractRenewal()
{
  return hasCareer() &&
         game->getCareer().acceptRenewal(game->getCurrentDate(),
                                         game->getWorld().getInbox());
}

bool GameController::declineContractRenewal()
{
  return hasCareer() &&
         game->getCareer().declineRenewal(game->getCurrentDate());
}

OfferReply GameController::negotiateJobOffer(std::uint32_t offer_id,
                                             const ContractDemand& demand)
{
  if (!game) return OfferReply::Withdrawn;
  return game->getCareer().negotiate(offer_id, demand, game->getCurrentDate());
}

std::int64_t GameController::getResignationCost() const
{
  return hasCareer() ? game->getCareer().resignationCost(game->getCurrentDate())
                     : 0;
}

std::int64_t GameController::getManagerSeverance() const
{
  if (!hasCareer() || !hasSelectedTeam()) return 0;
  return ManagerContractModel::severance(
      game->getCareer().getProfile().contract, game->getCurrentDate());
}

const std::vector<ManagerOpponentRecord>& GameController::getManagerOpponents()
    const
{
  static const std::vector<ManagerOpponentRecord> NONE;
  return game ? game->getCareer().getOpponents() : NONE;
}

std::vector<GameController::ClubManagerView> GameController::getLeagueManagers(
    LeagueID league_id) const
{
  std::vector<ClubManagerView> views;
  if (!game) return views;
  const auto league = gamedata->getLeague(league_id);
  if (!league) return views;
  for (const TeamID team_id : league->get().getTeamIDs())
  {
    ClubManagerView view;
    view.team_id = team_id;
    if (const AiManager* manager = game->getCareer().clubManager(team_id))
    {
      view.name = manager->name();
      view.style = manager->style;
      view.reputation = manager->reputation;
      view.confidence = manager->confidence;
      view.contract = manager->contract;
    }
    else if (hasCareer() && hasSelectedTeam() &&
             game->getManagedTeamId() == team_id)
    {
      const ManagerProfile& profile = game->getCareer().getProfile();
      view.name = profile.name();
      view.style = profile.style;
      view.reputation = profile.reputation;
      view.confidence = game->getWorld().getBoardState().confidence;
      view.contract = profile.contract;
      view.human = true;
    }
    else
    {
      view.vacant = true;
    }
    views.push_back(std::move(view));
  }
  std::ranges::sort(views,
                    [](const ClubManagerView& a, const ClubManagerView& b)
                    {
                      return a.reputation != b.reputation
                                 ? a.reputation > b.reputation
                                 : a.team_id < b.team_id;
                    });
  return views;
}

NationalApplyResult GameController::acceptNationalJobLeavingClub(
    std::uint32_t offer_id)
{
  using enum NationalApplyResult;
  if (!game || !hasCareer()) return NoProfile;
  if (!hasSelectedTeam() || canCombineClubAndNation())
    return acceptNationalJobOffer(offer_id);
  // Nothing may fail once he has left his club.
  const NationalManagement& market = game->getNationalJob();
  const GameDateValue today = game->getCurrentDate();
  if (market.hasJob()) return AlreadyInCharge;
  if (const NationalJobOffer* offer = market.findOffer(offer_id);
      !offer || offer->expires < today)
    return NoOffer;
  ManagerCareer& career = game->getCareer();
  const TeamID club = game->getManagedTeamId();
  career.receiveCompensation(
      club, career.getProfile().contract.release_compensation, today);
  game->leaveManagedTeam(DepartureReason::Moved);
  return acceptNationalJobOffer(offer_id);
}
