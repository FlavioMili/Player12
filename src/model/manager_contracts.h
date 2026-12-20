// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>

#include "global/types.h"
#include "model/board.h"
#include "model/gamedate.h"

/**
 * @struct ManagerContractTerms
 * @brief What a manager's contract holds besides wage and length: the league
 * objective, the bonuses that pay out and the severance cap. Human and
 * computer managers sign the same terms.
 */
struct ManagerContractTerms
{
  BoardObjective objective = BoardObjective::MidTable;
  /** Worst league finish that meets the objective (0 = not set yet). */
  std::uint8_t objective_position = 0;
  /** Start year of the season the objective is for (0 = not set yet). */
  std::uint16_t objective_season = 0;
  std::int64_t objective_bonus = 0;  /*!< Per season the objective is met. */
  std::int64_t win_bonus = 0;        /*!< Per competitive win. */
  std::int64_t trophy_bonus = 0;     /*!< Per league title or domestic cup. */
  std::uint8_t severance_weeks = 52; /*!< Most weeks paid after a sacking. */
  /** Wins whose bonus is still due (computer managers: paid yearly). */
  std::uint16_t unpaid_wins = 0;
};

/** @brief Terms of a manager's employment. */
struct ManagerContract
{
  std::int64_t weekly_wage = 0;
  GameDateValue start = GameDateValue();
  GameDateValue expires = GameDateValue(); /*!< 30 June of the final season. */
  std::int64_t release_compensation = 0;   /*!< Paid by a club poaching him. */
  ManagerContractTerms terms;
};

/** @brief What a manager asks for in contract talks. */
struct ContractDemand
{
  std::int64_t weekly_wage = 0;
  std::uint8_t years = 1;
  std::int64_t objective_bonus = 0;
  /** Release clause; a low one makes leaving easier and costs wage. */
  std::int64_t release_compensation = 0;
};

enum class OfferReply : std::uint8_t
{
  Accepted = 0, /*!< Terms agreed, the offer now carries them. */
  Improved,     /*!< The board moved towards the demand. */
  Withdrawn     /*!< The board walked away. */
};

/** @brief The negotiable part of an offer, new job or renewal. */
struct ContractTalk
{
  std::int64_t weekly_wage = 0;
  std::uint8_t years = 2;
  std::int64_t release_compensation = 0;
  std::int64_t objective_bonus = 0;
  std::int64_t max_wage = 0; /*!< Hidden ceiling of the board. */
  std::uint8_t max_years = 3;
  std::uint8_t rounds_left = 3;
};

/** @brief The board's proposal to extend the current contract. */
struct ContractRenewal
{
  bool active = false;
  bool requested = false; /*!< The manager asked for it. */
  GameDateValue expires = GameDateValue();
  ContractTalk talk;
  /** Day ordinal before which the board does not talk again (0 = any). */
  std::int32_t next_talks_day = 0;
  /** He turned down the board's last proposal for the running contract. */
  bool turned_down = false;
};

/** @brief The board's answer to a request for a new contract. */
enum class RenewalAnswer : std::uint8_t
{
  Opened = 0,     /*!< A proposal is on the table. */
  NoJob,          /*!< Out of work. */
  AlreadyOpen,    /*!< The proposal is still waiting for an answer. */
  SignedRecently, /*!< The running contract is less than three months old. */
  Cooldown,       /*!< Talks failed recently. */
  NotConvinced    /*!< The board does not trust the manager enough. */
};

/** @brief The human manager's competitive record against one club. */
struct ManagerOpponentRecord
{
  TeamID team_id = 0;
  std::string club_name;
  std::uint16_t played = 0;
  std::uint16_t won = 0;
  std::uint16_t drawn = 0;
  std::uint16_t lost = 0;
  std::uint16_t goals_for = 0;
  std::uint16_t goals_against = 0;
};

/**
 * Pure rules of managers' contracts, shared by the human and the computer
 * managers. [P] marks tunable estimates.
 */
namespace ManagerContractModel
{
/** Longest contract a club signs. */
inline constexpr std::uint8_t MAX_YEARS = 4;
/** Most weeks of wages a sacked manager receives. */
inline constexpr std::uint8_t MAX_SEVERANCE_WEEKS = 52;
/** Board confidence needed to open renewal talks. [P] */
inline constexpr float RENEWAL_MIN_CONFIDENCE = 50.0f;
/** Boards propose a renewal themselves from this confidence on. [P] */
inline constexpr float RENEWAL_OFFER_CONFIDENCE = 58.0f;
/** Days between signing a contract and talking about the next one. */
inline constexpr int RENEWAL_MIN_CONTRACT_DAYS = 90;
/** Days without talks after they failed or were declined. */
inline constexpr int RENEWAL_COOLDOWN_DAYS = 60;
/** Days a renewal proposal stays on the table. */
inline constexpr int RENEWAL_VALID_DAYS = 30;

/** Bonuses and severance that go with a weekly wage; no objective yet. */
ManagerContractTerms standardTerms(std::int64_t weekly_wage);

/** Sets the league objective for the season starting in @p season_year. */
void setObjective(ManagerContractTerms& terms, int expected_position,
                  int league_size, std::uint16_t season_year);

/** Whether @p position meets the objective of @p season_year. */
bool objectiveMet(const ManagerContractTerms& terms, int position,
                  std::uint16_t season_year);

/** Objective bonus for a season: halved when the contract began in its
 * second half. */
std::int64_t objectivePayout(const ManagerContract& contract,
                             std::uint16_t season_year);

/** Release clause a club writes for this wage and length. */
std::int64_t standardRelease(std::int64_t weekly_wage, std::uint8_t years);

/** Whole weeks left on the contract (0 once it has run out). */
int weeksLeft(const ManagerContract& contract, const GameDateValue& date);

/** Weeks paid if the club ends the contract on @p date. */
int severanceWeeks(const ManagerContract& contract, const GameDateValue& date);
/** Money paid if the club ends the contract on @p date. */
std::int64_t severance(const ManagerContract& contract,
                       const GameDateValue& date);

/**
 * What a manager owes his club for walking out: a quarter of the wages left,
 * at most thirteen weeks of pay, nothing in the last eight weeks. [P]
 */
std::int64_t resignationCompensation(const ManagerContract& contract,
                                     const GameDateValue& date);

/**
 * Answers a demand. The board weighs the whole package: a bigger objective
 * bonus or a lower release clause has to fit under the same ceiling as the
 * wage. Outrageous demands cost two rounds.
 */
OfferReply answerDemand(ContractTalk& talk, const ContractDemand& demand);

/** Proposal for a manager the board wants to keep. */
ContractRenewal renewalProposal(const ManagerContract& current,
                                std::int64_t going_rate, float confidence,
                                const GameDateValue& date, bool requested);

/** Language key of a renewal answer (toast text). */
const char* renewalAnswerKey(RenewalAnswer answer);
}  // namespace ManagerContractModel
