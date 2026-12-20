// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "model/manager_contracts.h"

#include <algorithm>
#include <cmath>

#include "model/world_rng.h"

namespace
{
constexpr int WEEKS_PER_SEASON = 52;
constexpr int DAYS_PER_WEEK = 7;

/** Bonuses in weeks of wages. [P] */
constexpr std::int64_t OBJECTIVE_BONUS_WEEKS = 8;
constexpr std::int64_t TROPHY_BONUS_WEEKS = 12;
/** A win pays a tenth of a week's wage. [P] */
constexpr std::int64_t WIN_BONUS_DIVISOR = 10;

/** Resigning: share of the wages left, its cap and the free final weeks. */
constexpr std::int64_t RESIGNATION_DIVISOR = 4;
constexpr std::int64_t RESIGNATION_MAX_WEEKS = 13;
constexpr int RESIGNATION_FREE_WEEKS = 8;

/** Weight of a release clause below the usual one in the package. [P] */
constexpr std::int64_t RELEASE_DISCOUNT_DIVISOR = 4;

constexpr std::uint8_t TALK_ROUNDS = 3;
constexpr int SEASON_START_MONTH = 7;

std::int64_t roundTo(std::int64_t amount, std::int64_t step)
{
  return amount / step * step;
}

/** Yearly package value of the demand beyond the offer, per week. */
std::int64_t weeklyExtras(const ContractTalk& talk,
                          const ContractDemand& demand)
{
  const std::int64_t bonus =
      (demand.objective_bonus - talk.objective_bonus) / WEEKS_PER_SEASON;
  const std::int64_t usual =
      ManagerContractModel::standardRelease(demand.weekly_wage, demand.years);
  const std::int64_t weeks =
      static_cast<std::int64_t>(WEEKS_PER_SEASON) * demand.years;
  const std::int64_t discount =
      std::max<std::int64_t>(0, usual - demand.release_compensation) / weeks /
      RELEASE_DISCOUNT_DIVISOR;
  return bonus + discount;
}
}  // namespace

namespace ManagerContractModel
{
ManagerContractTerms standardTerms(std::int64_t weekly_wage)
{
  ManagerContractTerms terms;
  terms.objective_bonus = weekly_wage * OBJECTIVE_BONUS_WEEKS;
  terms.win_bonus = weekly_wage / WIN_BONUS_DIVISOR;
  terms.trophy_bonus = weekly_wage * TROPHY_BONUS_WEEKS;
  terms.severance_weeks = MAX_SEVERANCE_WEEKS;
  return terms;
}

void setObjective(ManagerContractTerms& terms, int expected_position,
                  int league_size, std::uint16_t season_year)
{
  terms.objective = BoardModel::objectiveFor(expected_position, league_size);
  terms.objective_position =
      BoardModel::targetPosition(terms.objective, league_size);
  terms.objective_season = season_year;
}

bool objectiveMet(const ManagerContractTerms& terms, int position,
                  std::uint16_t season_year)
{
  return terms.objective_position > 0 &&
         terms.objective_season == season_year && position > 0 &&
         position <= static_cast<int>(terms.objective_position);
}

std::int64_t objectivePayout(const ManagerContract& contract,
                             std::uint16_t season_year)
{
  const bool joined_late = contract.start.year > season_year &&
                           contract.start.month < SEASON_START_MONTH;
  return joined_late ? contract.terms.objective_bonus / 2
                     : contract.terms.objective_bonus;
}

std::int64_t standardRelease(std::int64_t weekly_wage, std::uint8_t years)
{
  return weekly_wage * WEEKS_PER_SEASON * years / 2;
}

int weeksLeft(const ManagerContract& contract, const GameDateValue& date)
{
  return std::max(
      0, (dayOrdinal(contract.expires) - dayOrdinal(date)) / DAYS_PER_WEEK);
}

int severanceWeeks(const ManagerContract& contract, const GameDateValue& date)
{
  return std::min(weeksLeft(contract, date),
                  static_cast<int>(contract.terms.severance_weeks));
}

std::int64_t severance(const ManagerContract& contract,
                       const GameDateValue& date)
{
  return contract.weekly_wage * severanceWeeks(contract, date);
}

std::int64_t resignationCompensation(const ManagerContract& contract,
                                     const GameDateValue& date)
{
  const int weeks = weeksLeft(contract, date);
  if (weeks < RESIGNATION_FREE_WEEKS) return 0;
  return std::min(contract.weekly_wage * weeks / RESIGNATION_DIVISOR,
                  contract.weekly_wage * RESIGNATION_MAX_WEEKS);
}

OfferReply answerDemand(ContractTalk& talk, const ContractDemand& demand)
{
  ContractDemand asked = demand;
  asked.weekly_wage = std::max<std::int64_t>(asked.weekly_wage, 0);
  asked.years = std::clamp<std::uint8_t>(asked.years, 1, MAX_YEARS);
  asked.objective_bonus = std::max<std::int64_t>(asked.objective_bonus, 0);
  asked.release_compensation =
      std::max<std::int64_t>(asked.release_compensation, 0);
  const std::int64_t extras = weeklyExtras(talk, asked);
  const std::int64_t package = asked.weekly_wage + extras;
  if (package <= talk.max_wage && asked.years <= talk.max_years)
  {
    talk.weekly_wage = std::max(asked.weekly_wage, talk.weekly_wage / 2);
    talk.years = asked.years;
    talk.objective_bonus = asked.objective_bonus;
    talk.release_compensation = asked.release_compensation;
    // What the extras cost is no longer there for a higher wage.
    talk.max_wage -= std::max<std::int64_t>(extras, 0);
    talk.rounds_left = 0;
    return OfferReply::Accepted;
  }
  // Outrageous demands end the talks at once.
  const int cost = package > talk.max_wage * 8 / 5 ? 2 : 1;
  if (talk.rounds_left <= cost) return OfferReply::Withdrawn;
  talk.rounds_left = static_cast<std::uint8_t>(talk.rounds_left - cost);
  talk.weekly_wage = roundTo(
      std::min(talk.max_wage, (talk.weekly_wage + asked.weekly_wage) / 2), 100);
  talk.years = std::min(asked.years, talk.max_years);
  // Any room left under the ceiling goes to the bonus, half way at most.
  const std::int64_t room =
      (talk.max_wage - talk.weekly_wage) * WEEKS_PER_SEASON;
  const std::int64_t raise = std::clamp<std::int64_t>(
      (asked.objective_bonus - talk.objective_bonus) / 2, 0,
      std::max<std::int64_t>(room, 0));
  talk.objective_bonus += raise;
  talk.max_wage -= raise / WEEKS_PER_SEASON;
  talk.release_compensation = standardRelease(talk.weekly_wage, talk.years);
  return OfferReply::Improved;
}

ContractRenewal renewalProposal(const ManagerContract& current,
                                std::int64_t going_rate, float confidence,
                                const GameDateValue& date, bool requested)
{
  ContractRenewal renewal;
  renewal.active = true;
  renewal.requested = requested;
  renewal.expires = date + static_cast<std::size_t>(RENEWAL_VALID_DAYS);
  // The board never proposes a pay cut; trust earns up to a tenth more.
  const float trust =
      std::clamp((confidence - RENEWAL_MIN_CONFIDENCE) / RENEWAL_MIN_CONFIDENCE,
                 0.0f, 1.0f);
  const auto offered = static_cast<std::int64_t>(std::llround(
      static_cast<double>(std::max(current.weekly_wage, going_rate)) *
      (1.0 + 0.1 * static_cast<double>(trust))));
  renewal.talk.weekly_wage =
      std::max(current.weekly_wage, roundTo(offered, 100));
  renewal.talk.max_wage = renewal.talk.weekly_wage * 6 / 5;
  renewal.talk.years = confidence >= RENEWAL_OFFER_CONFIDENCE ? 3 : 2;
  renewal.talk.max_years = static_cast<std::uint8_t>(renewal.talk.years + 1);
  renewal.talk.rounds_left = TALK_ROUNDS;
  renewal.talk.release_compensation =
      standardRelease(renewal.talk.weekly_wage, renewal.talk.years);
  renewal.talk.objective_bonus =
      standardTerms(renewal.talk.weekly_wage).objective_bonus;
  return renewal;
}

const char* renewalAnswerKey(RenewalAnswer answer)
{
  using enum RenewalAnswer;
  switch (answer)
  {
    case Opened:
      return "CONTRACT_RENEWAL_OPENED_TOAST";
    case NoJob:
      return "CONTRACT_RENEWAL_NO_JOB_TOAST";
    case AlreadyOpen:
      return "CONTRACT_RENEWAL_OPEN_TOAST";
    case SignedRecently:
      return "CONTRACT_RENEWAL_RECENT_TOAST";
    case Cooldown:
      return "CONTRACT_RENEWAL_COOLDOWN_TOAST";
    case NotConvinced:
      break;
  }
  return "CONTRACT_RENEWAL_REFUSED_TOAST";
}
}  // namespace ManagerContractModel
