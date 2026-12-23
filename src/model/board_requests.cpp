// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "model/board_requests.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include "database/gamedata.h"
#include "database/sqlite_rows.h"
#include "model/board.h"
#include "model/calendar.h"
#include "model/club_economy.h"
#include "model/competition.h"
#include "model/facility_projects.h"
#include "model/inbox.h"
#include "model/staff.h"
#include "model/team.h"
#include "model/world_rng.h"
#include "model/world_simulation.h"
#include "model/world_tuning.h"
#include "model/youth_academy.h"

namespace
{
constexpr int WEEKS_PER_YEAR = 52;
/** Shares of a season's income asked for transfers. [P] */
constexpr std::array<double, 3> TRANSFER_SHARES = {0.04, 0.08, 0.15};
/** Rises of the weekly wage budget. [P] */
constexpr std::array<double, 3> WAGE_SHARES = {0.04, 0.08, 0.14};
/** Rises of the normal staff budget. [P] */
constexpr std::array<double, 3> STAFF_SHARES = {0.1, 0.2, 0.35};
/** Staff budget of a club over its normal bill. [P] */
constexpr double STAFF_BUDGET_ROOM = 1.5;
constexpr std::array<std::uint32_t, 3> SEATS = {2'000, 5'000, 10'000};

// Trust needed: a floor plus the share of income an ask costs. [P]
constexpr double BASE_TRUST = 36.0;
constexpr double TRUST_PER_INCOME_SHARE = 200.0;
constexpr float MIN_REQUIRED_TRUST = 40.0f;
constexpr float MAX_REQUIRED_TRUST = 72.0f;
constexpr float COURSE_TRUST_PER_LEVEL = 3.0f;
/** Trust missing up to which a board still talks. [P] */
constexpr float CONDITION_GAP = 22.0f;
constexpr float COUNTER_GAP = 10.0f;
constexpr float COUNTER_SHARE = 0.6f;
/** Below this share of the ask the club simply cannot afford it. */
constexpr double MIN_AFFORDABLE_SHARE = 0.3;
constexpr float MOOD_POINTS = 4.0f;
constexpr double TIGHT_OWNER = 0.5;
/** Euros the board rounds an offer down to. */
constexpr std::int64_t MONEY_STEP = 100;

constexpr float SUPPORTER_NEUTRAL = 55.0f;
constexpr float SUPPORTER_WEIGHT = 0.12f;
constexpr float SUPPORTER_LIMIT = 5.0f;
constexpr float PROMISE_WEIGHT = 0.3f;
constexpr float LICENCE_POINTS = -4.0f;
constexpr float LICENCE_LIMIT = -8.0f;
constexpr float NO_CASH_POINTS = -8.0f;
constexpr float OVER_WAGES_POINTS = -5.0f;
constexpr float HEALTHY_CASH_POINTS = 4.0f;
constexpr std::int64_t HEALTHY_CASH_WEEKS = 26;

/** Share of the way back to neutral a promise record drifts per season. */
constexpr float SCORE_DRIFT = 0.2f;
/** Promises made from this month count for the next season. */
constexpr std::uint8_t LATE_SEASON_MONTH = 3;
constexpr std::uint8_t SEASON_FIRST_MONTH = 7;

/** Monthly chance that a computer manager goes to his board. [P] */
constexpr double COMPUTER_REQUEST_CHANCE = 0.1;
/** Confidence a computer manager needs to give his word. [P] */
constexpr float COMPUTER_PROMISE_CONFIDENCE = 48.0f;

constexpr std::size_t HISTORY_SIZE = 40;
constexpr std::size_t PROMISE_HISTORY = 60;
constexpr std::uint64_t MOOD_SALT = 0x4D4F'4F44ULL;
constexpr std::uint64_t EXAM_SALT = 0x4558'414DULL;

struct CourseTerms
{
  std::int64_t cost;
  int days;
  float chance;
};
/** Courses to the C, B, A and Pro licence. [P, after UEFA course lengths] */
constexpr std::array<CourseTerms, 4> COURSES = {{{1'500, 45, 0.86f},
                                                 {5'000, 90, 0.78f},
                                                 {12'000, 150, 0.70f},
                                                 {25'000, 270, 0.62f}}};
constexpr double PRIVATE_DURATION = 1.4;
constexpr float TIME_OFF_BONUS = 0.10f;
constexpr float EXPERIENCE_BONUS = 0.12f;
constexpr float RETAKE_BONUS = 0.10f;
constexpr float MAX_PASS_CHANCE = 0.97f;
constexpr float COACHING_PER_LICENCE = 0.015f;

template <typename Enum>
Enum enumOr(std::int64_t value, Enum count, Enum fallback)
{
  return value >= 0 &&
                 value < static_cast<std::int64_t>(std::to_underlying(count))
             ? static_cast<Enum>(value)
             : fallback;
}

const CourseTerms& courseTerms(CoachingLicence target)
{
  const auto level = static_cast<std::size_t>(std::to_underlying(target));
  return COURSES[std::clamp<std::size_t>(level, 1, COURSES.size()) - 1];
}

std::int64_t shareOf(double base, double share)
{
  return static_cast<std::int64_t>(
             std::llround(base * share / static_cast<double>(MONEY_STEP))) *
         MONEY_STEP;
}

bool isMoney(BoardRequestKind kind)
{
  using enum BoardRequestKind;
  return kind == TransferBudget || kind == WageBudget || kind == StaffBudget;
}

FacilityProjectType projectType(BoardRequestKind kind)
{
  using enum BoardRequestKind;
  if (kind == TrainingGround) return FacilityProjectType::TrainingGround;
  if (kind == MedicalCentre) return FacilityProjectType::MedicalCentre;
  return FacilityProjectType::StadiumExpansion;
}

AcademyUpgrade academyUpgrade(std::uint8_t size)
{
  return size == 0 ? AcademyUpgrade::Facilities : AcademyUpgrade::Recruitment;
}

std::uint32_t seatsFor(BoardRequestKind kind, std::uint8_t size)
{
  return kind == BoardRequestKind::StadiumExpansion
             ? SEATS[std::min<std::size_t>(size, SEATS.size() - 1)]
             : 0;
}

/** What stops a facility project other than trust. */
std::optional<BoardReason> projectObstacle(ProjectVerdict verdict)
{
  switch (verdict)
  {
    case ProjectVerdict::AlreadyRunning:
      return BoardReason::AlreadyRunning;
    case ProjectVerdict::TooManyProjects:
      return BoardReason::TooManyProjects;
    case ProjectVerdict::Cooldown:
      return BoardReason::Cooldown;
    case ProjectVerdict::AtMaximum:
      return BoardReason::AtMaximum;
    case ProjectVerdict::NotNeeded:
      return BoardReason::NotNeeded;
    case ProjectVerdict::Approved:
    case ProjectVerdict::LowConfidence:
    case ProjectVerdict::CannotAfford:
      break;
  }
  return std::nullopt;
}

std::optional<BoardReason> academyObstacle(UpgradeRequestResult verdict)
{
  switch (verdict)
  {
    case UpgradeRequestResult::NoClub:
      return BoardReason::NoClub;
    case UpgradeRequestResult::InProgress:
      return BoardReason::AlreadyRunning;
    case UpgradeRequestResult::TooSoon:
      return BoardReason::Cooldown;
    case UpgradeRequestResult::AtMaximum:
      return BoardReason::AtMaximum;
    case UpgradeRequestResult::BeyondStature:
      return BoardReason::NotNeeded;
    case UpgradeRequestResult::Approved:
    case UpgradeRequestResult::CannotAfford:
    case UpgradeRequestResult::NoConfidence:
      break;
  }
  return std::nullopt;
}

void post(Inbox& inbox, const GameDateValue& date, InboxCategory category,
          const char* title, const char* body, std::vector<std::string> args,
          TeamID team_id)
{
  InboxMessage message;
  message.date = date;
  message.category = category;
  message.title_key = title;
  message.body_key = body;
  message.args = std::move(args);
  if (team_id != FREE_AGENTS_TEAM_ID) message.team_id = team_id;
  inbox.add(std::move(message));
}

std::string promiseValueText(BoardPromiseKind kind, std::int64_t value)
{
  return kind == BoardPromiseKind::CashBalance ? formatMoney(value)
                                               : std::to_string(value);
}

/** Normal weekly wage bill of a club's football staff. */
double normalStaffWages(const GameData& gamedata, const Team& team)
{
  std::vector<std::uint8_t> reputations;
  if (const auto league = gamedata.getLeague(team.getLeagueId()))
    for (const TeamID team_id : league->get().getTeamIDs())
      if (const auto other = gamedata.getTeam(team_id))
        reputations.push_back(other->get().getReputation());
  return ClubEconomy::monthlyStaffCosts(
             makeLeagueEconomy(team.getLeagueId(), reputations),
             team.getReputation()) *
         StaffModel::FOOTBALL_STAFF_SHARE * 12.0 / WEEKS_PER_YEAR;
}

int daysOf(int days, bool funded)
{
  return funded ? days : static_cast<int>(std::lround(days * PRIVATE_DURATION));
}
}  // namespace

float BoardTrust::total() const
{
  return std::clamp(confidence + finances + supporters + promises + licence,
                    0.0f, 100.0f);
}

// ---------------------------------------------------------------------------
// Rules
// ---------------------------------------------------------------------------

namespace BoardRequestModel
{
std::size_t sizeCount(BoardRequestKind kind)
{
  using enum BoardRequestKind;
  switch (kind)
  {
    case TransferBudget:
    case WageBudget:
    case StaffBudget:
    case StadiumExpansion:
      return 3;
    case YouthInvestment:
      return 2;
    case TrainingGround:
    case MedicalCentre:
    case LicenceCourse:
    case COUNT:
      break;
  }
  return 1;
}

float requiredTrust(const BoardAsk& ask, double income,
                    std::uint8_t licence_level)
{
  if (ask.kind == BoardRequestKind::LicenceCourse)
    return MIN_REQUIRED_TRUST +
           COURSE_TRUST_PER_LEVEL * static_cast<float>(licence_level);
  const double share = static_cast<double>(ask.cost) / std::max(income, 1.0);
  return std::clamp(
      static_cast<float>(BASE_TRUST + TRUST_PER_INCOME_SHARE * share),
      MIN_REQUIRED_TRUST, MAX_REQUIRED_TRUST);
}

BoardAnswer answer(const BoardAsk& ask, const BoardAnswerInputs& inputs)
{
  using enum BoardVerdict;
  BoardAnswer result;
  // Money first: no trust pays for what the club does not have.
  if (static_cast<double>(inputs.affordable) <
      MIN_AFFORDABLE_SHARE * static_cast<double>(ask.amount))
  {
    result.reason = BoardReason::CannotAfford;
    return result;
  }
  const bool money = isMoney(ask.kind);
  const bool short_of_cash = inputs.affordable < ask.amount;
  if (short_of_cash && !money)
  {
    result.reason = BoardReason::CannotAfford;
    return result;
  }
  const float gap = requiredTrust(ask, inputs.income, inputs.licence_level) -
                    (inputs.trust + inputs.mood);
  if (gap <= 0.0f)
  {
    result.offered = ask.amount;
    result.verdict = Approved;
    result.reason = BoardReason::Trusted;
    if (short_of_cash)
    {
      result.offered = inputs.affordable - inputs.affordable % MONEY_STEP;
      result.verdict = CounterOffer;
      result.reason = BoardReason::LimitedFunds;
    }
    return result;
  }
  if (gap > CONDITION_GAP) return result;

  // Careful owners give less, ambitious ones want something in return.
  if (money && (inputs.promises_full || short_of_cash ||
                (inputs.tight_owner && gap <= COUNTER_GAP)))
  {
    const auto reduced = shareOf(static_cast<double>(ask.amount),
                                 static_cast<double>(COUNTER_SHARE));
    result.offered = std::min(reduced, inputs.affordable);
    result.offered -= result.offered % MONEY_STEP;
    result.verdict = CounterOffer;
    result.reason = BoardReason::LimitedTrust;
    return result;
  }
  if (inputs.promises_full) return result;
  result.offered = ask.amount;
  result.verdict = Conditional;
  result.reason = BoardReason::NeedsPromise;
  switch (ask.kind)
  {
    using enum BoardRequestKind;
    case YouthInvestment:
      result.promise = BoardPromiseKind::YoungRegulars;
      result.promise_value = std::max(2, inputs.young_target + 1);
      break;
    case TransferBudget:
    case WageBudget:
    {
      // More money, a better finish than the wage bill explains.
      const int base =
          std::min(inputs.expected_position, inputs.target_position);
      result.promise = BoardPromiseKind::LeaguePosition;
      result.promise_value = std::max(1, base - 1 - base / 8);
      break;
    }
    case LicenceCourse:
      result.promise = BoardPromiseKind::LeaguePosition;
      result.promise_value = std::max(1, inputs.target_position);
      break;
    case StaffBudget:
    case TrainingGround:
    case MedicalCentre:
    case StadiumExpansion:
    case COUNT:
      result.promise = BoardPromiseKind::CashBalance;
      result.promise_value =
          std::max<std::int64_t>(0, (inputs.balance - ask.cost) / 2);
      result.promise_value -= result.promise_value % (MONEY_STEP * 10);
      break;
  }
  return result;
}

float financeTrust(std::int64_t balance, std::int64_t weekly_payroll,
                   std::int64_t wage_budget)
{
  float points = 0.0f;
  if (balance < 0)
    points += NO_CASH_POINTS;
  else if (balance >= HEALTHY_CASH_WEEKS * weekly_payroll)
    points += HEALTHY_CASH_POINTS;
  if (weekly_payroll > wage_budget) points += OVER_WAGES_POINTS;
  return points;
}

float supporterTrust(float mood)
{
  return std::clamp((mood - SUPPORTER_NEUTRAL) * SUPPORTER_WEIGHT,
                    -SUPPORTER_LIMIT, SUPPORTER_LIMIT);
}

float promiseTrust(float score)
{
  return (score - NEUTRAL_PROMISE_SCORE) * PROMISE_WEIGHT;
}

float licenceTrust(CoachingLicence held, CoachingLicence required)
{
  const int missing =
      std::max(0, static_cast<int>(std::to_underlying(required)) -
                      static_cast<int>(std::to_underlying(held)));
  return std::max(LICENCE_LIMIT, LICENCE_POINTS * static_cast<float>(missing));
}

std::uint16_t promiseSeason(const GameDateValue& date)
{
  const std::uint16_t current = SeasonCalendar::seasonStartYear(date);
  const bool late =
      date.month >= LATE_SEASON_MONTH && date.month < SEASON_FIRST_MONTH;
  return static_cast<std::uint16_t>(current + (late ? 1 : 0));
}

std::int64_t courseCost(CoachingLicence target)
{
  return courseTerms(target).cost;
}

int courseDays(CoachingLicence target, bool funded)
{
  return daysOf(courseTerms(target).days, funded);
}

float passChance(CoachingLicence target, std::uint16_t experience_days,
                 bool funded, int failures)
{
  const float experience =
      static_cast<float>(std::min(experience_days, MAX_EXPERIENCE_DAYS)) /
      static_cast<float>(MAX_EXPERIENCE_DAYS);
  return std::min(MAX_PASS_CHANCE,
                  courseTerms(target).chance + EXPERIENCE_BONUS * experience +
                      (funded ? TIME_OFF_BONUS : 0.0f) +
                      RETAKE_BONUS * static_cast<float>(failures));
}

float coachingMultiplier(CoachingLicence licence)
{
  return 1.0f +
         COACHING_PER_LICENCE *
             static_cast<float>(
                 static_cast<int>(std::to_underlying(licence)) -
                 static_cast<int>(std::to_underlying(CoachingLicence::B)));
}

const char* kindKey(BoardRequestKind kind)
{
  using enum BoardRequestKind;
  switch (kind)
  {
    case TransferBudget:
      return "BOARD_REQ_KIND_TRANSFER";
    case WageBudget:
      return "BOARD_REQ_KIND_WAGES";
    case StaffBudget:
      return "BOARD_REQ_KIND_STAFF";
    case YouthInvestment:
      return "BOARD_REQ_KIND_YOUTH";
    case TrainingGround:
      return "PROJECT_TRAINING_GROUND";
    case MedicalCentre:
      return "PROJECT_MEDICAL_CENTRE";
    case StadiumExpansion:
      return "PROJECT_STADIUM_EXPANSION";
    case LicenceCourse:
    case COUNT:
      break;
  }
  return "BOARD_REQ_KIND_LICENCE";
}

const char* reasonKey(BoardReason reason)
{
  using enum BoardReason;
  switch (reason)
  {
    case Trusted:
      return "BOARD_REASON_TRUSTED";
    case LimitedFunds:
      return "BOARD_REASON_LIMITED_FUNDS";
    case LimitedTrust:
      return "BOARD_REASON_LIMITED_TRUST";
    case NeedsPromise:
      return "BOARD_REASON_NEEDS_PROMISE";
    case LowTrust:
      return "BOARD_REASON_LOW_TRUST";
    case CannotAfford:
      return "BOARD_REASON_CANNOT_AFFORD";
    case Embargo:
      return "BOARD_REASON_EMBARGO";
    case Cooldown:
      return "BOARD_REASON_COOLDOWN";
    case BrokenPromise:
      return "BOARD_REASON_BROKEN_PROMISE";
    case AlreadyRunning:
      return "BOARD_REASON_RUNNING";
    case TooManyProjects:
      return "BOARD_REASON_TOO_MANY";
    case AtMaximum:
      return "BOARD_REASON_MAXIMUM";
    case NotNeeded:
      return "BOARD_REASON_NOT_NEEDED";
    case OfferOpen:
      return "BOARD_REASON_OFFER_OPEN";
    case NoAssistant:
      return "BOARD_REASON_NO_ASSISTANT";
    case OnCourse:
      return "BOARD_REASON_ON_COURSE";
    case TopLicence:
      return "BOARD_REASON_TOP_LICENCE";
    case NoSavings:
      return "BOARD_REASON_NO_SAVINGS";
    case NoClub:
    case COUNT:
      break;
  }
  return "BOARD_REASON_NO_CLUB";
}

const char* stateKey(BoardRequestState state)
{
  using enum BoardRequestState;
  switch (state)
  {
    case Granted:
      return "BOARD_REQ_STATE_GRANTED";
    case Pending:
      return "BOARD_REQ_STATE_PENDING";
    case Accepted:
      return "BOARD_REQ_STATE_ACCEPTED";
    case Declined:
      return "BOARD_REQ_STATE_DECLINED";
    case Expired:
      return "BOARD_REQ_STATE_EXPIRED";
    case Refused:
    case COUNT:
      break;
  }
  return "BOARD_REQ_STATE_REFUSED";
}

const char* promiseKey(BoardPromiseKind kind)
{
  using enum BoardPromiseKind;
  switch (kind)
  {
    case CashBalance:
      return "BOARD_PROMISE_CASH";
    case YoungRegulars:
      return "BOARD_PROMISE_YOUTH";
    case None:
    case LeaguePosition:
    case COUNT:
      break;
  }
  return "BOARD_PROMISE_POSITION";
}

const char* promiseStateKey(BoardPromiseState state)
{
  using enum BoardPromiseState;
  switch (state)
  {
    case Open:
      return "BOARD_PROMISE_OPEN";
    case Kept:
      return "BOARD_PROMISE_KEPT";
    case Broken:
      return "BOARD_PROMISE_BROKEN";
    case Void:
    case COUNT:
      break;
  }
  return "BOARD_PROMISE_VOID";
}
}  // namespace BoardRequestModel

// ---------------------------------------------------------------------------
// Trust and asks
// ---------------------------------------------------------------------------

BoardTrust BoardRequests::trust(const Access& access, TeamID team_id) const
{
  using namespace BoardRequestModel;
  BoardTrust result;
  const auto team = std::as_const(access.gamedata).getTeam(team_id);
  if (!team) return result;
  const Team& club = team->get();
  const Finances& finances = club.getFinances();
  result.finances =
      financeTrust(finances.getBalance(),
                   finances.getCurrentWageSpending(access.gamedata, club),
                   finances.getWageBudget());
  result.promises = promiseTrust(promiseScore(team_id));
  if (team_id == access.managed_team_id)
  {
    result.confidence = access.world.getBoardState().confidence;
    result.supporters = supporterTrust(access.supporters);
    result.licence = licenceTrust(
        access.career.getProfile().licence,
        ManagerMarketModel::requiredLicence(
            club.getReputation(),
            Competitions::leagueTier(access.gamedata, club.getLeagueId())));
  }
  else if (const AiManager* manager = access.career.clubManager(team_id))
  {
    result.confidence = manager->confidence;
  }
  return result;
}

BoardAsk BoardRequests::ask(const Access& access, TeamID team_id,
                            BoardRequestKind kind, std::uint8_t size) const
{
  using enum BoardRequestKind;
  BoardAsk result;
  result.kind = kind;
  result.size = static_cast<std::uint8_t>(
      std::min<std::size_t>(size, BoardRequestModel::sizeCount(kind) - 1));
  const auto team = std::as_const(access.gamedata).getTeam(team_id);
  if (!team || team_id == FREE_AGENTS_TEAM_ID) return result;
  const Team& club = team->get();
  switch (kind)
  {
    case TransferBudget:
      result.amount =
          shareOf(FacilityProjects::seasonIncome(access.gamedata, club),
                  TRANSFER_SHARES[result.size]);
      result.cost = result.amount;
      break;
    case WageBudget:
      result.amount =
          shareOf(static_cast<double>(club.getFinances().getWageBudget()),
                  WAGE_SHARES[result.size]);
      result.cost = result.amount * WEEKS_PER_YEAR;
      break;
    case StaffBudget:
      result.amount = shareOf(normalStaffWages(access.gamedata, club),
                              STAFF_SHARES[result.size]);
      result.cost = result.amount * WEEKS_PER_YEAR;
      break;
    case YouthInvestment:
    {
      const UpgradeQuote quote = access.world.getYouth().quote(
          team_id, academyUpgrade(result.size), access.today, 100.0f, false);
      result.amount = std::max(
          0, static_cast<int>(quote.target) - static_cast<int>(quote.current));
      result.cost = quote.cost;
      result.days = quote.days;
      break;
    }
    case TrainingGround:
    case MedicalCentre:
    case StadiumExpansion:
    {
      const ProjectQuote quote = access.world.getFacilityProjects().quote(
          access.gamedata, team_id, projectType(kind),
          seatsFor(kind, result.size));
      result.amount = quote.amount;
      result.cost = quote.cost;
      result.days = quote.days;
      break;
    }
    case LicenceCourse:
    case COUNT:
    {
      const LicenceCourseQuote quote = courseQuote(access);
      result.amount = 1;
      result.cost = quote.cost;
      result.days = quote.funded_days;
      break;
    }
  }
  return result;
}

std::optional<GameDateValue> BoardRequests::openFrom(
    TeamID team_id, BoardRequestKind kind, const GameDateValue& today) const
{
  std::optional<GameDateValue> until;
  for (const BoardRequestKind key : {kind, BoardRequestKind::COUNT})
    if (const auto found = cooldowns.find({team_id, std::to_underlying(key)});
        found != cooldowns.end() && today < found->second &&
        (!until || *until < found->second))
      until = found->second;
  return until;
}

std::optional<BoardReason> BoardRequests::obstacle(const Access& access,
                                                   TeamID team_id,
                                                   BoardRequestKind kind,
                                                   std::uint8_t size) const
{
  using enum BoardRequestKind;
  if (team_id == FREE_AGENTS_TEAM_ID || kind == COUNT ||
      !access.gamedata.getTeam(team_id))
    return BoardReason::NoClub;
  if (std::ranges::any_of(records,
                          [&](const BoardRequestRecord& record)
                          {
                            return record.team_id == team_id &&
                                   record.kind == kind &&
                                   record.state == BoardRequestState::Pending;
                          }))
    return BoardReason::OfferOpen;
  if (const auto breach = cooldowns.find({team_id, std::to_underlying(COUNT)});
      breach != cooldowns.end() && access.today < breach->second)
    return BoardReason::BrokenPromise;
  if (openFrom(team_id, kind, access.today)) return BoardReason::Cooldown;
  if (kind != LicenceCourse && access.world.isTransferEmbargoed(team_id))
    return BoardReason::Embargo;
  switch (kind)
  {
    case YouthInvestment:
      return academyObstacle(
          access.world.getYouth()
              .quote(team_id, academyUpgrade(size), access.today, 100.0f, false)
              .verdict);
    case TrainingGround:
    case MedicalCentre:
    case StadiumExpansion:
      return projectObstacle(access.world.getFacilityProjects().review(
          access.gamedata, 100.0f, team_id, projectType(kind),
          seatsFor(kind, size), access.today));
    case LicenceCourse:
      if (const auto reason = courseQuote(access).obstacle) return reason;
      // Somebody has to take the sessions he misses.
      if (access.gamedata.getStaff().roleCount(
              team_id, StaffRole::AssistantManager) == 0)
        return BoardReason::NoAssistant;
      break;
    case TransferBudget:
    case WageBudget:
    case StaffBudget:
    case COUNT:
      break;
  }
  return std::nullopt;
}

BoardAnswer BoardRequests::decide(const Access& access, TeamID team_id,
                                  const BoardAsk& request) const
{
  using enum BoardRequestKind;
  const auto team = std::as_const(access.gamedata).getTeam(team_id);
  BoardAnswer refused;
  if (!team)
  {
    refused.reason = BoardReason::NoClub;
    return refused;
  }
  const Team& club = team->get();
  const Finances& finances = club.getFinances();
  const std::int64_t payroll =
      finances.getCurrentWageSpending(access.gamedata, club);
  const std::int64_t spare = std::max<std::int64_t>(
      0, finances.getBalance() -
             WorldTuning::Finance::CASH_RESERVE_WEEKS * payroll);

  BoardAnswerInputs inputs;
  inputs.trust = trust(access, team_id).total();
  // One mood per club, kind and month: asking again cannot change it.
  const std::uint64_t month =
      static_cast<std::uint64_t>(access.today.year) * 12U + access.today.month;
  inputs.mood =
      MOOD_POINTS *
      (2.0f * static_cast<float>(WorldRng::hashUniform(
                  access.gamedata.getWorldSeed(), RngDomain::BoardRequests,
                  mixHash(month, MOOD_SALT),
                  mixHash(team_id, std::to_underlying(request.kind)))) -
       1.0f);
  inputs.income = FacilityProjects::seasonIncome(access.gamedata, club);
  inputs.balance = finances.getBalance();
  switch (request.kind)
  {
    case TransferBudget:
      // The budget already promised comes out of the same cash.
      inputs.affordable =
          std::max<std::int64_t>(0, spare - finances.getTransferBudget());
      break;
    case WageBudget:
    case StaffBudget:
      // Half a season of the rise must be in the bank.
      inputs.affordable = spare * 2 / WEEKS_PER_YEAR;
      break;
    case YouthInvestment:
      inputs.affordable =
          access.world.getYouth()
                      .quote(team_id, academyUpgrade(request.size),
                             access.today, 100.0f, false)
                      .verdict == UpgradeRequestResult::Approved
              ? request.amount
              : 0;
      break;
    case TrainingGround:
    case MedicalCentre:
    case StadiumExpansion:
      inputs.affordable =
          access.world.getFacilityProjects().review(
              access.gamedata, 100.0f, team_id, projectType(request.kind),
              seatsFor(request.kind, request.size),
              access.today) == ProjectVerdict::Approved
              ? request.amount
              : 0;
      break;
    case LicenceCourse:
    case COUNT:
      inputs.affordable = finances.getBalance() >= request.cost ? 1 : 0;
      inputs.licence_level = std::to_underlying(courseQuote(access).target);
      break;
  }
  const ClubVision vision = access.career.visionOf(team_id);
  inputs.tight_owner = static_cast<double>(vision.tight_budget) >= TIGHT_OWNER;
  inputs.promises_full =
      openPromises(team_id) >= BoardRequestModel::MAX_OPEN_PROMISES;
  inputs.young_target = BoardModel::youthTargetFor(vision.youth_focus);
  if (team_id == access.managed_team_id)
  {
    const BoardState& board = access.world.getBoardState();
    inputs.expected_position = board.expected_position;
    inputs.target_position = board.target_position;
  }
  else if (const auto league = access.gamedata.getLeague(club.getLeagueId()))
  {
    // Stature stands in for the expected finish of the other clubs.
    int expected = 1;
    for (const TeamID other_id : league->get().getTeamIDs())
      if (const auto other = access.gamedata.getTeam(other_id);
          other && other->get().getReputation() > club.getReputation())
        ++expected;
    const auto size = static_cast<int>(league->get().getTeamIDs().size());
    inputs.expected_position = expected;
    inputs.target_position = BoardModel::targetPosition(
        BoardModel::objectiveFor(expected, size), size);
  }
  return BoardRequestModel::answer(request, inputs);
}

// ---------------------------------------------------------------------------
// The human's requests
// ---------------------------------------------------------------------------

BoardRequestRecord BoardRequests::submit(const Access& access,
                                         BoardRequestKind kind,
                                         std::uint8_t size)
{
  sync(access);
  const TeamID team_id = access.managed_team_id;
  BoardRequestRecord record;
  record.team_id = team_id;
  record.kind = kind;
  record.date = access.today;
  // A closed subject is answered but neither recorded nor held against him.
  if (const auto reason = obstacle(access, team_id, kind, size))
  {
    record.size = size;
    record.reason = *reason;
    return record;
  }
  const BoardAsk request = ask(access, team_id, kind, size);
  record.size = request.size;
  record.offered_size = request.size;
  record.asked = request.amount;
  BoardAnswer reply = decide(access, team_id, request);
  if (kind == BoardRequestKind::StadiumExpansion &&
      reply.reason == BoardReason::CannotAfford)
  {
    // A smaller stand may still be within reach.
    for (std::uint8_t smaller = request.size; smaller > 0; --smaller)
    {
      const auto next = static_cast<std::uint8_t>(smaller - 1);
      const BoardAsk reduced = ask(access, team_id, kind, next);
      if (decide(access, team_id, reduced).verdict != BoardVerdict::Approved)
        continue;
      reply.verdict = BoardVerdict::CounterOffer;
      reply.reason = BoardReason::LimitedFunds;
      reply.offered = reduced.amount;
      record.offered_size = next;
      break;
    }
  }
  record.id = next_id++;
  record.verdict = reply.verdict;
  record.reason = reply.reason;
  record.offered = reply.offered;
  record.promise = reply.promise;
  record.promise_value = reply.promise_value;
  using enum BoardVerdict;
  switch (reply.verdict)
  {
    case Approved:
      if (carryOut(access, team_id, kind, record.offered_size, record.offered))
      {
        record.state = BoardRequestState::Granted;
        coolDown(team_id, kind, access.today,
                 BoardRequestModel::GRANTED_COOLDOWN_DAYS);
      }
      else
      {
        record.verdict = Refused;
        record.reason = BoardReason::CannotAfford;
        record.offered = 0;
      }
      break;
    case CounterOffer:
    case Conditional:
      record.state = BoardRequestState::Pending;
      break;
    case Refused:
      coolDown(team_id, kind, access.today,
               BoardRequestModel::REFUSED_COOLDOWN_DAYS);
      if (reply.reason == BoardReason::LowTrust)
        moveConfidence(access, team_id, BoardRequestModel::REFUSED_CONFIDENCE);
      break;
  }
  records.push_back(record);
  if (records.size() > HISTORY_SIZE) records.erase(records.begin());
  return record;
}

bool BoardRequests::accept(const Access& access, std::uint32_t record_id)
{
  sync(access);
  BoardRequestRecord* record = find(record_id);
  if (!record || record->state != BoardRequestState::Pending ||
      record->team_id != access.managed_team_id)
    return false;
  if (!carryOut(access, record->team_id, record->kind, record->offered_size,
                record->offered))
  {
    record->state = BoardRequestState::Expired;
    return false;
  }
  record->state = BoardRequestState::Accepted;
  if (record->promise != BoardPromiseKind::None)
    promise(access, record->team_id, record->kind, record->promise,
            record->promise_value);
  coolDown(record->team_id, record->kind, access.today,
           BoardRequestModel::GRANTED_COOLDOWN_DAYS);
  return true;
}

bool BoardRequests::decline(const Access& access, std::uint32_t record_id)
{
  sync(access);
  BoardRequestRecord* record = find(record_id);
  if (!record || record->state != BoardRequestState::Pending ||
      record->team_id != access.managed_team_id)
    return false;
  record->state = BoardRequestState::Declined;
  coolDown(record->team_id, record->kind, access.today,
           BoardRequestModel::DECLINED_COOLDOWN_DAYS);
  return true;
}

bool BoardRequests::carryOut(const Access& access, TeamID team_id,
                             BoardRequestKind kind, std::uint8_t size,
                             std::int64_t amount)
{
  using enum BoardRequestKind;
  const auto team = access.gamedata.getTeam(team_id);
  if (!team) return false;
  Finances& finances = team->get().getFinances();
  switch (kind)
  {
    case TransferBudget:
      finances.setTransferBudget(finances.getTransferBudget() + amount);
      return true;
    case WageBudget:
      finances.setWageBudget(finances.getWageBudget() + amount);
      return true;
    case StaffBudget:
      staff_allowances[team_id] += amount;
      return true;
    case YouthInvestment:
    {
      // News of other clubs' academies does not reach the manager.
      Inbox elsewhere;
      return access.world.getYouth().requestUpgrade(
                 access.today, team_id, academyUpgrade(size), 100.0f, false,
                 team_id == access.managed_team_id
                     ? access.world.getInbox()
                     : elsewhere) == UpgradeRequestResult::Approved;
    }
    case TrainingGround:
    case MedicalCentre:
    case StadiumExpansion:
    {
      // The board has already decided: only the club's means count now.
      BoardState decided;
      decided.team_id = team_id;
      decided.confidence = 100.0f;
      return access.world.getFacilityProjects().request(
                 access.gamedata, decided, team_id, projectType(kind),
                 seatsFor(kind, size),
                 access.today) == ProjectVerdict::Approved;
    }
    case LicenceCourse:
    {
      const LicenceCourseQuote quote = courseQuote(access);
      if (quote.obstacle || finances.getBalance() < quote.cost) return false;
      finances.record(access.today, FinanceCategory::Staff, -quote.cost);
      startCourse(access, true);
      return true;
    }
    case COUNT:
      break;
  }
  return false;
}

void BoardRequests::promise(const Access& access, TeamID team_id,
                            BoardRequestKind request, BoardPromiseKind kind,
                            std::int64_t value)
{
  BoardPromise entry;
  entry.id = next_id++;
  entry.team_id = team_id;
  if (team_id != access.managed_team_id)
    if (const AiManager* manager = access.career.clubManager(team_id))
      entry.manager_id = manager->id;
  if (const auto team = access.gamedata.getTeam(team_id))
    entry.league_id = team->get().getLeagueId();
  entry.request = request;
  entry.kind = kind;
  entry.value = value;
  entry.made = access.today;
  entry.due_year = BoardRequestModel::promiseSeason(access.today);
  promises.push_back(entry);
}

// ---------------------------------------------------------------------------
// Coaching courses
// ---------------------------------------------------------------------------

LicenceCourseQuote BoardRequests::courseQuote(const Access& access) const
{
  using namespace BoardRequestModel;
  const ManagerProfile& profile = access.career.getProfile();
  LicenceCourseQuote quote;
  quote.savings = std::max<std::int64_t>(
      0, STARTING_SAVINGS + profile.career_earnings - course_spending);
  if (retake_from && access.today < *retake_from)
    quote.retake_from = retake_from;
  if (profile.licence >= CoachingLicence::Pro)
  {
    quote.target = CoachingLicence::Pro;
    quote.obstacle = BoardReason::TopLicence;
    return quote;
  }
  quote.target =
      static_cast<CoachingLicence>(std::to_underlying(profile.licence) + 1);
  quote.cost = courseCost(quote.target);
  quote.funded_days = courseDays(quote.target, true);
  quote.private_days = courseDays(quote.target, false);
  quote.funded_chance =
      passChance(quote.target, profile.licence_days, true, course_failures);
  quote.private_chance =
      passChance(quote.target, profile.licence_days, false, course_failures);
  if (!profile.exists)
    quote.obstacle = BoardReason::NoClub;
  else if (current_course)
    quote.obstacle = BoardReason::OnCourse;
  else if (quote.retake_from)
    quote.obstacle = BoardReason::Cooldown;
  return quote;
}

std::optional<BoardReason> BoardRequests::enrolPrivately(const Access& access)
{
  sync(access);
  const LicenceCourseQuote quote = courseQuote(access);
  if (quote.obstacle) return quote.obstacle;
  if (quote.savings < quote.cost) return BoardReason::NoSavings;
  course_spending += quote.cost;
  startCourse(access, false);
  // An open offer of the club for the same course has no object any more.
  for (BoardRequestRecord& record : records)
    if (record.kind == BoardRequestKind::LicenceCourse &&
        record.state == BoardRequestState::Pending)
      record.state = BoardRequestState::Declined;
  return std::nullopt;
}

void BoardRequests::startCourse(const Access& access, bool funded)
{
  const CoachingLicence target = courseQuote(access).target;
  LicenceCourse course;
  course.target = target;
  course.start = access.today;
  course.end = SeasonCalendar::addDays(
      access.today, BoardRequestModel::courseDays(target, funded));
  course.team_id = funded ? access.managed_team_id : FREE_AGENTS_TEAM_ID;
  course.funded = funded;
  current_course = course;
}

void BoardRequests::sitExam(const Access& access)
{
  if (!current_course || access.today < current_course->end) return;
  const LicenceCourse course = *current_course;
  current_course.reset();
  Inbox& inbox = access.world.getInbox();
  const std::string licence =
      std::string("@") + ManagerMarketModel::licenceKey(course.target);
  if (const float chance = BoardRequestModel::passChance(
          course.target, access.career.getProfile().licence_days, course.funded,
          course_failures);
      WorldRng::hashUniform(
          access.gamedata.getWorldSeed(), RngDomain::BoardRequests,
          mixHash(static_cast<std::uint64_t>(dayOrdinal(course.end)),
                  EXAM_SALT),
          std::to_underlying(course.target)) < static_cast<double>(chance))
  {
    course_failures = 0;
    retake_from.reset();
    access.career.grantLicence(course.target);
    post(inbox, access.today, InboxCategory::General, "INBOX_LICENCE_TITLE",
         "INBOX_LICENCE_BODY", {licence}, FREE_AGENTS_TEAM_ID);
    return;
  }
  ++course_failures;
  retake_from =
      SeasonCalendar::addDays(access.today, BoardRequestModel::RETAKE_DAYS);
  if (course.funded)
    moveConfidence(access, access.managed_team_id,
                   BoardRequestModel::FAILED_COURSE_CONFIDENCE);
  post(inbox, access.today, InboxCategory::General,
       "INBOX_LICENCE_FAILED_TITLE",
       course.funded ? "INBOX_LICENCE_FAILED_CLUB_BODY"
                     : "INBOX_LICENCE_FAILED_BODY",
       {licence, std::to_string(BoardRequestModel::RETAKE_DAYS)},
       FREE_AGENTS_TEAM_ID);
}

// ---------------------------------------------------------------------------
// Days and seasons
// ---------------------------------------------------------------------------

bool BoardRequests::holdsPromise(const Access& access,
                                 const BoardPromise& entry) const
{
  if (entry.manager_id == 0) return entry.team_id == access.managed_team_id;
  const AiManager* manager = access.career.clubManager(entry.team_id);
  return manager && manager->id == entry.manager_id;
}

void BoardRequests::sync(const Access& access)
{
  for (BoardPromise& entry : promises)
  {
    if (entry.state != BoardPromiseState::Open || holdsPromise(access, entry))
      continue;
    // His word left with him; the successor starts with a clean record.
    entry.state = BoardPromiseState::Void;
    scores.erase(entry.team_id);
  }
  if (human_team == access.managed_team_id) return;
  for (BoardRequestRecord& record : records)
    if (record.state == BoardRequestState::Pending)
      record.state = BoardRequestState::Expired;
  for (const TeamID team_id : {human_team, access.managed_team_id})
  {
    scores.erase(team_id);
    std::erase_if(cooldowns, [team_id](const auto& entry)
                  { return entry.first.first == team_id; });
  }
  // Without the club behind him he goes on with the course on his own.
  if (current_course && current_course->funded)
  {
    current_course->funded = false;
    current_course->team_id = FREE_AGENTS_TEAM_ID;
  }
  human_team = access.managed_team_id;
}

void BoardRequests::onDay(const Access& access)
{
  sync(access);
  for (BoardRequestRecord& record : records)
  {
    if (record.state != BoardRequestState::Pending ||
        access.today < SeasonCalendar::addDays(
                           record.date, BoardRequestModel::OFFER_DAYS + 1))
      continue;
    record.state = BoardRequestState::Expired;
    coolDown(record.team_id, record.kind, access.today,
             BoardRequestModel::DECLINED_COOLDOWN_DAYS);
    post(access.world.getInbox(), access.today, InboxCategory::Board,
         "INBOX_BOARD_OFFER_EXPIRED_TITLE", "INBOX_BOARD_OFFER_EXPIRED_BODY",
         {std::string("@") + BoardRequestModel::kindKey(record.kind)},
         record.team_id);
  }
  sitExam(access);
  // On 1 July the budgets of the new season are about to be set.
  if (access.today.day == 1 && access.today.month != SEASON_FIRST_MONTH)
    computerRequests(access);
}

void BoardRequests::computerRequests(const Access& access)
{
  std::vector<TeamID> clubs;
  for (const auto& [team_id, team] : access.gamedata.getTeams())
    if (team_id != FREE_AGENTS_TEAM_ID && team_id != access.managed_team_id)
      clubs.push_back(team_id);
  std::ranges::sort(clubs);
  for (const TeamID team_id : clubs) computerRequest(access, team_id);
}

void BoardRequests::computerRequest(const Access& access, TeamID team_id)
{
  using enum BoardRequestKind;
  const AiManager* manager = access.career.clubManager(team_id);
  if (!manager) return;
  WorldRng rng = WorldRng::stream(
      access.gamedata.getWorldSeed(), RngDomain::BoardRequests,
      static_cast<std::uint64_t>(dayOrdinal(access.today)), team_id);
  if (!rng.chance(COMPUTER_REQUEST_CHANCE)) return;
  // Money for players while the market is open, the club's future otherwise.
  const bool window = access.today.month == 8 || access.today.month == 1;
  const std::array<BoardRequestKind, 5> kinds =
      window ? std::array{TransferBudget, TransferBudget, WageBudget,
                          TransferBudget, WageBudget}
             : std::array{YouthInvestment, TrainingGround, MedicalCentre,
                          StadiumExpansion, WageBudget};
  const BoardRequestKind kind =
      kinds[static_cast<std::size_t>(rng.uniformInt(0, 4))];
  const auto size = static_cast<std::uint8_t>(rng.uniformInt(
      0, static_cast<int>(BoardRequestModel::sizeCount(kind)) - 1));
  if (obstacle(access, team_id, kind, size)) return;
  const BoardAsk request = ask(access, team_id, kind, size);
  const BoardAnswer reply = decide(access, team_id, request);
  const bool gives_word = manager->confidence >= COMPUTER_PROMISE_CONFIDENCE;
  int days = BoardRequestModel::GRANTED_COOLDOWN_DAYS;
  if (reply.verdict == BoardVerdict::Refused)
  {
    days = BoardRequestModel::REFUSED_COOLDOWN_DAYS;
    if (reply.reason == BoardReason::LowTrust)
      moveConfidence(access, team_id, BoardRequestModel::REFUSED_CONFIDENCE);
  }
  else if (reply.verdict == BoardVerdict::Conditional && !gives_word)
  {
    days = BoardRequestModel::DECLINED_COOLDOWN_DAYS;
  }
  else if (carryOut(access, team_id, kind, request.size, reply.offered) &&
           reply.verdict == BoardVerdict::Conditional)
  {
    promise(access, team_id, kind, reply.promise, reply.promise_value);
  }
  coolDown(team_id, kind, access.today, days);
}

namespace
{
/** Whether a promise that fell due was kept; @p reached gets the figure it
 * is measured against. */
bool judgePromise(const BoardRequests::Access& access,
                  const BoardPromise& entry, const Team& team,
                  const auto& positions, const auto& young_regulars,
                  std::int64_t& reached)
{
  using enum BoardPromiseKind;
  bool kept = false;
  switch (entry.kind)
  {
    case CashBalance:
      reached = team.getFinances().getBalance();
      kept = reached >= entry.value;
      break;
    case YoungRegulars:
      reached = young_regulars(entry.team_id);
      kept = reached >= entry.value;
      break;
    case None:
    case LeaguePosition:
    case COUNT:
    {
      reached = positions(entry.team_id);
      kept = reached > 0 && reached <= entry.value;
      // The division changed since: going up more than keeps the promise,
      // going down breaks it.
      const int made_in =
          Competitions::leagueTier(access.gamedata, entry.league_id);
      if (const int now =
              Competitions::leagueTier(access.gamedata, team.getLeagueId());
          now != made_in)
        kept = now < made_in;
      break;
    }
  }
  return kept;
}

/** Tells the manager how a promise of his ended. */
void announcePromise(const BoardRequests::Access& access,
                     const BoardPromise& entry, bool kept, std::int64_t reached)
{
  post(access.world.getInbox(), access.today, InboxCategory::Board,
       kept ? "INBOX_BOARD_PROMISE_KEPT_TITLE"
            : "INBOX_BOARD_PROMISE_BROKEN_TITLE",
       kept ? "INBOX_BOARD_PROMISE_KEPT_BODY"
            : "INBOX_BOARD_PROMISE_BROKEN_BODY",
       {std::string("@") + BoardRequestModel::kindKey(entry.request),
        std::string("@") + BoardRequestModel::promiseKey(entry.kind) + "_SHORT",
        promiseValueText(entry.kind, entry.value),
        promiseValueText(entry.kind, reached)},
       entry.team_id);
}
}  // namespace

void BoardRequests::onSeasonEnd(
    const Access& access, std::uint16_t start_year,
    const std::function<int(TeamID)>& positions,
    const std::function<int(TeamID)>& young_regulars)
{
  sync(access);
  for (auto& [team_id, score] : scores)
    score += (BoardRequestModel::NEUTRAL_PROMISE_SCORE - score) * SCORE_DRIFT;
  for (BoardPromise& entry : promises)
  {
    if (entry.state != BoardPromiseState::Open || entry.due_year > start_year)
      continue;
    const auto team = access.gamedata.getTeam(entry.team_id);
    if (!team)
    {
      entry.state = BoardPromiseState::Void;
      continue;
    }
    std::int64_t reached = 0;
    const bool kept = judgePromise(access, entry, team->get(), positions,
                                   young_regulars, reached);
    entry.state = kept ? BoardPromiseState::Kept : BoardPromiseState::Broken;
    float& score = scores
                       .try_emplace(entry.team_id,
                                    BoardRequestModel::NEUTRAL_PROMISE_SCORE)
                       .first->second;
    score = std::clamp(score + (kept ? BoardRequestModel::KEPT_SCORE
                                     : BoardRequestModel::BROKEN_SCORE),
                       0.0f, 100.0f);
    moveConfidence(access, entry.team_id,
                   kept ? BoardRequestModel::KEPT_CONFIDENCE
                        : BoardRequestModel::BROKEN_CONFIDENCE);
    if (!kept)
      coolDown(entry.team_id, BoardRequestKind::COUNT, access.today,
               BoardRequestModel::BREACH_COOLDOWN_DAYS);
    if (entry.team_id != access.managed_team_id) continue;
    announcePromise(access, entry, kept, reached);
  }
  // Extra staff money, like the other budgets, is granted for one season.
  staff_allowances.clear();
  std::erase_if(cooldowns, [&access](const auto& entry)
                { return !(access.today < entry.second); });
  while (promises.size() > PROMISE_HISTORY)
  {
    const auto oldest =
        std::ranges::find_if(promises,
                             [&](const BoardPromise& entry)
                             {
                               return entry.state != BoardPromiseState::Open &&
                                      entry.team_id != access.managed_team_id;
                             });
    if (oldest == promises.end()) break;
    promises.erase(oldest);
  }
}

// ---------------------------------------------------------------------------
// Bookkeeping
// ---------------------------------------------------------------------------

std::vector<BoardRequestRecord> BoardRequests::history(TeamID team_id) const
{
  std::vector<BoardRequestRecord> result;
  for (auto it = records.rbegin(); it != records.rend(); ++it)
    if (it->team_id == team_id) result.push_back(*it);
  return result;
}

std::vector<BoardPromise> BoardRequests::promisesOf(TeamID team_id) const
{
  std::vector<BoardPromise> result;
  for (auto it = promises.rbegin(); it != promises.rend(); ++it)
    if (it->team_id == team_id && it->manager_id == 0) result.push_back(*it);
  std::ranges::stable_partition(
      result, [](const BoardPromise& entry)
      { return entry.state == BoardPromiseState::Open; });
  return result;
}

float BoardRequests::promiseScore(TeamID team_id) const
{
  const auto found = scores.find(team_id);
  return found == scores.end() ? BoardRequestModel::NEUTRAL_PROMISE_SCORE
                               : found->second;
}

std::int64_t BoardRequests::staffBudgetAllowance(TeamID team_id) const
{
  const auto found = staff_allowances.find(team_id);
  return found == staff_allowances.end() ? 0 : found->second;
}

std::int64_t BoardRequests::staffBudget(const GameData& gamedata,
                                        TeamID team_id) const
{
  const auto team = gamedata.getTeam(team_id);
  if (!team || team_id == FREE_AGENTS_TEAM_ID) return 0;
  return shareOf(normalStaffWages(gamedata, team->get()), STAFF_BUDGET_ROOM) +
         staffBudgetAllowance(team_id);
}

void BoardRequests::coolDown(TeamID team_id, BoardRequestKind kind,
                             const GameDateValue& today, int days)
{
  cooldowns[{team_id, std::to_underlying(kind)}] =
      SeasonCalendar::addDays(today, days);
}

void BoardRequests::moveConfidence(const Access& access, TeamID team_id,
                                   float delta) const
{
  if (team_id == access.managed_team_id)
    access.world.adjustBoardConfidence(delta);
  else
    access.career.adjustClubManagerConfidence(team_id, delta);
}

BoardRequestRecord* BoardRequests::find(std::uint32_t record_id)
{
  const auto found =
      std::ranges::find(records, record_id, &BoardRequestRecord::id);
  return found == records.end() ? nullptr : std::to_address(found);
}

std::size_t BoardRequests::openPromises(TeamID team_id) const
{
  return static_cast<std::size_t>(
      std::ranges::count_if(promises,
                            [team_id](const BoardPromise& entry)
                            {
                              return entry.team_id == team_id &&
                                     entry.state == BoardPromiseState::Open;
                            }));
}

// ---------------------------------------------------------------------------
// Persistence
// ---------------------------------------------------------------------------

void BoardRequests::clear() { *this = BoardRequests(); }

namespace
{
BoardRequestRecord readRecord(sqlite3_stmt* stmt)
{
  using namespace SqliteRows;
  BoardRequestRecord record;
  record.id = column<std::uint32_t>(stmt, 0);
  record.team_id = column<TeamID>(stmt, 1);
  record.kind = enumOr(column<std::int64_t>(stmt, 2), BoardRequestKind::COUNT,
                       BoardRequestKind::TransferBudget);
  record.size = column<std::uint8_t>(stmt, 3);
  record.date = dateFromInt(column<std::int32_t>(stmt, 4));
  record.asked = column<std::int64_t>(stmt, 5);
  record.offered = column<std::int64_t>(stmt, 6);
  record.offered_size = column<std::uint8_t>(stmt, 7);
  record.verdict = static_cast<BoardVerdict>(
      std::clamp(column<int>(stmt, 8), 0,
                 static_cast<int>(std::to_underlying(BoardVerdict::Refused))));
  record.reason = enumOr(column<std::int64_t>(stmt, 9), BoardReason::COUNT,
                         BoardReason::LowTrust);
  record.promise = enumOr(column<std::int64_t>(stmt, 10),
                          BoardPromiseKind::COUNT, BoardPromiseKind::None);
  record.promise_value = column<std::int64_t>(stmt, 11);
  record.state = enumOr(column<std::int64_t>(stmt, 12),
                        BoardRequestState::COUNT, BoardRequestState::Refused);
  return record;
}

BoardPromise readPromise(sqlite3_stmt* stmt)
{
  using namespace SqliteRows;
  BoardPromise entry;
  entry.id = column<std::uint32_t>(stmt, 0);
  entry.team_id = column<TeamID>(stmt, 1);
  entry.manager_id = column<std::uint32_t>(stmt, 2);
  entry.league_id = column<LeagueID>(stmt, 3);
  entry.request = enumOr(column<std::int64_t>(stmt, 4), BoardRequestKind::COUNT,
                         BoardRequestKind::TransferBudget);
  entry.kind = enumOr(column<std::int64_t>(stmt, 5), BoardPromiseKind::COUNT,
                      BoardPromiseKind::LeaguePosition);
  entry.value = column<std::int64_t>(stmt, 6);
  entry.made = dateFromInt(column<std::int32_t>(stmt, 7));
  entry.due_year = column<std::uint16_t>(stmt, 8);
  entry.state = enumOr(column<std::int64_t>(stmt, 9), BoardPromiseState::COUNT,
                       BoardPromiseState::Void);
  return entry;
}
}  // namespace

void BoardRequests::load(const std::shared_ptr<DatabaseConnection>& db_conn)
{
  using namespace SqliteRows;
  clear();
  const DatabaseConnection& db = *db_conn;
  forEach(db,
          "SELECT id, team_id, kind, size, date, asked, offered, "
          "offered_size, verdict, reason, promise, promise_value, state FROM "
          "BoardRequests ORDER BY id;",
          [this](sqlite3_stmt* stmt)
          {
            const BoardRequestRecord record = readRecord(stmt);
            next_id = std::max(next_id, record.id + 1);
            records.push_back(record);
          });
  forEach(db,
          "SELECT id, team_id, manager_id, league_id, request, kind, value, "
          "made, due_year, state FROM BoardPromises ORDER BY id;",
          [this](sqlite3_stmt* stmt)
          {
            const BoardPromise entry = readPromise(stmt);
            next_id = std::max(next_id, entry.id + 1);
            promises.push_back(entry);
          });
  forEach(
      db, "SELECT team_id, kind, until_date FROM BoardRequestCooldowns;",
      [this](sqlite3_stmt* stmt)
      {
        cooldowns[{column<TeamID>(stmt, 0), column<std::uint8_t>(stmt, 1)}] =
            dateFromInt(column<std::int32_t>(stmt, 2));
      });
  forEach(db, "SELECT team_id, promise_score, staff_allowance FROM BoardTrust;",
          [this](sqlite3_stmt* stmt)
          {
            const auto team_id = column<TeamID>(stmt, 0);
            scores[team_id] = std::clamp(columnFloat(stmt, 1), 0.0f, 100.0f);
            if (const auto extra = column<std::int64_t>(stmt, 2); extra > 0)
              staff_allowances[team_id] = extra;
          });
  forEach(
      db,
      "SELECT team_id, failures, spending, retake_from, target, start_date, "
      "end_date, funded FROM LicenceCourses WHERE id = 1;",
      [this](sqlite3_stmt* stmt)
      {
        using enum CoachingLicence;
        human_team = column<TeamID>(stmt, 0);
        course_failures = std::max(0, column<int>(stmt, 1));
        course_spending = column<std::int64_t>(stmt, 2);
        if (const auto day = column<std::int32_t>(stmt, 3); day > 0)
          retake_from = dateFromInt(day);
        const auto target = enumOr(column<std::int64_t>(stmt, 4), COUNT, None);
        if (target == None) return;
        LicenceCourse course;
        course.target = target;
        course.start = dateFromInt(column<std::int32_t>(stmt, 5));
        course.end = dateFromInt(column<std::int32_t>(stmt, 6));
        course.funded = column<int>(stmt, 7) != 0;
        course.team_id = course.funded ? human_team : TeamID{0};
        current_course = course;
      });
}

void BoardRequests::save(
    const std::shared_ptr<DatabaseConnection>& db_conn) const
{
  using namespace SqliteRows;
  const DatabaseConnection& db = *db_conn;
  for (const char* table :
       {"BoardRequests", "BoardPromises", "BoardRequestCooldowns", "BoardTrust",
        "LicenceCourses"})
    clearTable(db, table);
  insertAll(db,
            "INSERT INTO BoardRequests (id, team_id, kind, size, date, asked, "
            "offered, offered_size, verdict, reason, promise, promise_value, "
            "state) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            records,
            [](sqlite3_stmt* row, const BoardRequestRecord& record)
            {
              sqlite3_bind_int64(row, 1, record.id);
              sqlite3_bind_int(row, 2, record.team_id);
              sqlite3_bind_int(row, 3, std::to_underlying(record.kind));
              sqlite3_bind_int(row, 4, record.size);
              sqlite3_bind_int(row, 5, dateToInt(record.date));
              sqlite3_bind_int64(row, 6, record.asked);
              sqlite3_bind_int64(row, 7, record.offered);
              sqlite3_bind_int(row, 8, record.offered_size);
              sqlite3_bind_int(row, 9, std::to_underlying(record.verdict));
              sqlite3_bind_int(row, 10, std::to_underlying(record.reason));
              sqlite3_bind_int(row, 11, std::to_underlying(record.promise));
              sqlite3_bind_int64(row, 12, record.promise_value);
              sqlite3_bind_int(row, 13, std::to_underlying(record.state));
            });
  insertAll(db,
            "INSERT INTO BoardPromises (id, team_id, manager_id, league_id, "
            "request, kind, value, made, due_year, state) VALUES (?, ?, ?, ?, "
            "?, ?, ?, ?, ?, ?);",
            promises,
            [](sqlite3_stmt* row, const BoardPromise& entry)
            {
              sqlite3_bind_int64(row, 1, entry.id);
              sqlite3_bind_int(row, 2, entry.team_id);
              sqlite3_bind_int64(row, 3, entry.manager_id);
              sqlite3_bind_int(row, 4, entry.league_id);
              sqlite3_bind_int(row, 5, std::to_underlying(entry.request));
              sqlite3_bind_int(row, 6, std::to_underlying(entry.kind));
              sqlite3_bind_int64(row, 7, entry.value);
              sqlite3_bind_int(row, 8, dateToInt(entry.made));
              sqlite3_bind_int(row, 9, entry.due_year);
              sqlite3_bind_int(row, 10, std::to_underlying(entry.state));
            });
  insertAll(db,
            "INSERT INTO BoardRequestCooldowns (team_id, kind, until_date) "
            "VALUES (?, ?, ?);",
            cooldowns,
            [](sqlite3_stmt* row, const auto& entry)
            {
              sqlite3_bind_int(row, 1, entry.first.first);
              sqlite3_bind_int(row, 2, entry.first.second);
              sqlite3_bind_int(row, 3, dateToInt(entry.second));
            });
  std::map<TeamID, std::pair<float, std::int64_t>> clubs;
  for (const auto& [team_id, score] : scores) clubs[team_id] = {score, 0};
  for (const auto& [team_id, extra] : staff_allowances)
    clubs.try_emplace(team_id, promiseScore(team_id), 0).first->second.second =
        extra;
  insertAll(db,
            "INSERT INTO BoardTrust (team_id, promise_score, staff_allowance) "
            "VALUES (?, ?, ?);",
            clubs,
            [](sqlite3_stmt* row, const auto& entry)
            {
              sqlite3_bind_int(row, 1, entry.first);
              sqlite3_bind_double(row, 2,
                                  static_cast<double>(entry.second.first));
              sqlite3_bind_int64(row, 3, entry.second.second);
            });
  insertAll(db,
            "INSERT INTO LicenceCourses (id, team_id, failures, spending, "
            "retake_from, target, start_date, end_date, funded) VALUES (1, ?, "
            "?, ?, ?, ?, ?, ?, ?);",
            std::array{current_course.value_or(LicenceCourse{})},
            [this](sqlite3_stmt* row, const LicenceCourse& course)
            {
              sqlite3_bind_int(row, 1, human_team);
              sqlite3_bind_int(row, 2, course_failures);
              sqlite3_bind_int64(row, 3, course_spending);
              sqlite3_bind_int(row, 4,
                               retake_from ? dateToInt(*retake_from) : 0);
              sqlite3_bind_int(row, 5, std::to_underlying(course.target));
              sqlite3_bind_int(row, 6, dateToInt(course.start));
              sqlite3_bind_int(row, 7, dateToInt(course.end));
              sqlite3_bind_int(row, 8, course.funded ? 1 : 0);
            });
}
