// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "global/types.h"
#include "model/gamedate.h"
#include "model/manager_career.h"

class DatabaseConnection;
class GameData;
class Team;
class WorldSimulation;

/** @brief What a manager can ask his board for (values are persisted). */
enum class BoardRequestKind : std::uint8_t
{
  TransferBudget = 0,
  WageBudget,
  StaffBudget,
  YouthInvestment,
  TrainingGround,
  MedicalCentre,
  StadiumExpansion,
  LicenceCourse,
  COUNT
};

inline constexpr std::size_t BOARD_REQUEST_KINDS =
    static_cast<std::size_t>(std::to_underlying(BoardRequestKind::COUNT));

/** @brief The board's answer (values are persisted). */
enum class BoardVerdict : std::uint8_t
{
  Approved = 0,
  CounterOffer, /*!< Less than asked; the manager may take it. */
  Conditional,  /*!< Everything, against a promise. */
  Refused
};

/** @brief Why the board answered as it did (values are persisted). */
enum class BoardReason : std::uint8_t
{
  Trusted = 0,
  LimitedFunds,
  LimitedTrust,
  NeedsPromise,
  LowTrust,
  CannotAfford,
  Embargo,
  Cooldown,
  BrokenPromise,
  AlreadyRunning,
  TooManyProjects,
  AtMaximum,
  NotNeeded,
  OfferOpen,
  NoAssistant,
  OnCourse,
  TopLicence,
  NoSavings,
  NoClub,
  COUNT
};

/** @brief What became of a request (values are persisted). */
enum class BoardRequestState : std::uint8_t
{
  Granted = 0,
  Refused,
  Pending, /*!< An offer waits for the manager's answer. */
  Accepted,
  Declined,
  Expired,
  COUNT
};

/** @brief What the manager promised (values are persisted). */
enum class BoardPromiseKind : std::uint8_t
{
  None = 0,
  LeaguePosition, /*!< Finish in the top N. */
  CashBalance,    /*!< End the season with at least this much cash. */
  YoungRegulars,  /*!< Give this many young players a regular place. */
  COUNT
};

/** @brief How a promise ended (values are persisted). */
enum class BoardPromiseState : std::uint8_t
{
  Open = 0,
  Kept,
  Broken,
  Void, /*!< The manager who made it left the club. */
  COUNT
};

/** @brief One request and the board's answer, as remembered. */
struct BoardRequestRecord
{
  std::uint32_t id = 0;
  TeamID team_id = 0;
  BoardRequestKind kind = BoardRequestKind::TransferBudget;
  std::uint8_t size = 0; /*!< Which option of the kind was asked. */
  GameDateValue date = GameDateValue();
  std::int64_t asked = 0;   /*!< Euros, facility levels or seats. */
  std::int64_t offered = 0; /*!< What the board grants or offers. */
  std::uint8_t offered_size = 0;
  BoardVerdict verdict = BoardVerdict::Refused;
  BoardReason reason = BoardReason::LowTrust;
  BoardPromiseKind promise = BoardPromiseKind::None;
  std::int64_t promise_value = 0;
  BoardRequestState state = BoardRequestState::Refused;
};

/** @brief A promise made to a board, judged when its season ends. */
struct BoardPromise
{
  std::uint32_t id = 0;
  TeamID team_id = 0;
  std::uint32_t manager_id = 0; /*!< AiManager::id, 0 for the human. */
  LeagueID league_id = 0;       /*!< Division it was made in. */
  BoardRequestKind request = BoardRequestKind::TransferBudget;
  BoardPromiseKind kind = BoardPromiseKind::None;
  std::int64_t value = 0;
  GameDateValue made = GameDateValue();
  std::uint16_t due_year = 0; /*!< Start year of the season judged. */
  BoardPromiseState state = BoardPromiseState::Open;
};

/** @brief The parts of the board's trust, in points. */
struct BoardTrust
{
  float confidence = 60.0f; /*!< Results against expectations (0-100). */
  float finances = 0.0f;
  float supporters = 0.0f;
  float promises = 0.0f;
  float licence = 0.0f;

  /** The trust requests are weighed with, 0-100. */
  float total() const;
};

/** @brief One option of a request with its size and price. */
struct BoardAsk
{
  BoardRequestKind kind = BoardRequestKind::TransferBudget;
  std::uint8_t size = 0;
  std::int64_t amount = 0; /*!< Euros (weekly for wages), levels, seats. */
  std::int64_t cost = 0;   /*!< Yearly cost to the club. */
  int days = 0;            /*!< Duration of works and courses. */
};

/** @brief What the board weighs, gathered from the club. */
struct BoardAnswerInputs
{
  float trust = 60.0f;
  float mood = 0.0f; /*!< Small seeded swing of the meeting, in points. */
  double income = 1.0;
  std::int64_t affordable = 0; /*!< Largest amount the cash covers. */
  bool tight_owner = false;
  bool promises_full = false; /*!< No further promise is accepted. */
  int expected_position = 10;
  int target_position = 10;
  int young_target = 0;
  std::int64_t balance = 0;
  std::uint8_t licence_level = 0; /*!< Level a course leads to. */
};

/** @brief The board's decision on one ask. */
struct BoardAnswer
{
  BoardVerdict verdict = BoardVerdict::Refused;
  BoardReason reason = BoardReason::LowTrust;
  std::int64_t offered = 0;
  BoardPromiseKind promise = BoardPromiseKind::None;
  std::int64_t promise_value = 0;
};

/** @brief A coaching course under way. */
struct LicenceCourse
{
  CoachingLicence target = CoachingLicence::None;
  GameDateValue start = GameDateValue();
  GameDateValue end = GameDateValue();
  TeamID team_id = 0;  /*!< Club that pays it. */
  bool funded = false; /*!< Paid by the club, with time off. */
};

/** @brief Terms of the next coaching course. */
struct LicenceCourseQuote
{
  CoachingLicence target = CoachingLicence::None;
  std::int64_t cost = 0;
  int funded_days = 0;
  int private_days = 0;
  float funded_chance = 0.0f;
  float private_chance = 0.0f;
  std::int64_t savings = 0; /*!< What the manager can pay himself. */
  /** Why no course can start now (either way). */
  std::optional<BoardReason> obstacle;
  std::optional<GameDateValue> retake_from; /*!< After a failed exam. */
};

/**
 * @namespace BoardRequestModel
 * @brief Pure rules of board requests, the same for every manager.
 *
 * [P] marks tunable estimates.
 */
namespace BoardRequestModel
{
inline constexpr float NEUTRAL_PROMISE_SCORE = 60.0f;
inline constexpr float KEPT_SCORE = 12.0f;
inline constexpr float BROKEN_SCORE = -20.0f;
/** Confidence moved by a judged promise. [P] */
inline constexpr float KEPT_CONFIDENCE = 6.0f;
inline constexpr float BROKEN_CONFIDENCE = -12.0f;
/** Pushing a board that does not trust the manager costs a little. [P] */
inline constexpr float REFUSED_CONFIDENCE = -1.0f;
inline constexpr float FAILED_COURSE_CONFIDENCE = -3.0f;
inline constexpr std::size_t MAX_OPEN_PROMISES = 2;
inline constexpr int OFFER_DAYS = 14;
inline constexpr int GRANTED_COOLDOWN_DAYS = 120;
inline constexpr int REFUSED_COOLDOWN_DAYS = 60;
inline constexpr int DECLINED_COOLDOWN_DAYS = 30;
/** After a broken promise the board hears no request at all. */
inline constexpr int BREACH_COOLDOWN_DAYS = 120;
inline constexpr int RETAKE_DAYS = 45;
/** Coaching days that count as experience in an exam. */
inline constexpr std::uint16_t MAX_EXPERIENCE_DAYS = 365;
/** What a manager has put aside before his first contract. [P] */
inline constexpr std::int64_t STARTING_SAVINGS = 20'000;

/** Options a kind offers (small, medium, large; pitches of investment). */
std::size_t sizeCount(BoardRequestKind kind);

/** Trust needed for an ask to be granted without strings. */
float requiredTrust(const BoardAsk& ask, double income,
                    std::uint8_t licence_level);

/** The board's decision: same inputs, same answer. */
BoardAnswer answer(const BoardAsk& ask, const BoardAnswerInputs& inputs);

/** Trust points from the books. */
float financeTrust(std::int64_t balance, std::int64_t weekly_payroll,
                   std::int64_t wage_budget);
/** Trust points from the supporters' mood (0-100). */
float supporterTrust(float mood);
/** Trust points from the record of promises (0-100). */
float promiseTrust(float score);
/** Trust points lost for each licence level missing at the club. */
float licenceTrust(CoachingLicence held, CoachingLicence required);

/** First season a promise made on @p date can be judged fairly in: late
 * promises count for the next season. */
std::uint16_t promiseSeason(const GameDateValue& date);

/** Course to the level @p target: price, days and chance to pass. */
std::int64_t courseCost(CoachingLicence target);
int courseDays(CoachingLicence target, bool funded);
float passChance(CoachingLicence target, std::uint16_t experience_days,
                 bool funded, int failures);

/** Development multiplier of a head coach's qualification (B is neutral). */
float coachingMultiplier(CoachingLicence licence);

/** Language keys. */
const char* kindKey(BoardRequestKind kind);
const char* reasonKey(BoardReason reason);
const char* stateKey(BoardRequestState state);
const char* promiseKey(BoardPromiseKind kind);
const char* promiseStateKey(BoardPromiseState state);
}  // namespace BoardRequestModel

/**
 * @class BoardRequests
 * @brief The board's desk: requests, offers, promises and coaching courses.
 *
 * Every request is answered at once from the board's trust (confidence,
 * finances, supporters, kept promises, licence), the club's cash and the
 * price, with a seeded mood per month, so the same situation always gets
 * the same answer. Counter-offers and conditions wait two weeks for the
 * manager. Promises are judged when the season ends and move the board's
 * confidence and its trust in later promises; after a broken one it hears no
 * request for a while. Computer managers ask under the same rules.
 */
class BoardRequests
{
 public:
  /** @brief The parts of the career the desk works on. */
  struct Access
  {
    GameData& gamedata;
    WorldSimulation& world;
    ManagerCareer& career;
    GameDateValue today;
    TeamID managed_team_id = 0;
    float supporters = 55.0f; /*!< Mood of the managed club's supporters. */
  };

  /** Trust of @p team_id's board in its manager. */
  BoardTrust trust(const Access& access, TeamID team_id) const;

  /** Amount, price and duration of an option today. */
  BoardAsk ask(const Access& access, TeamID team_id, BoardRequestKind kind,
               std::uint8_t size) const;

  /** Why a kind cannot be discussed today (nullopt when it can). */
  std::optional<BoardReason> obstacle(const Access& access, TeamID team_id,
                                      BoardRequestKind kind,
                                      std::uint8_t size) const;
  /** Day a kind is open again after a cooldown. */
  std::optional<GameDateValue> openFrom(TeamID team_id, BoardRequestKind kind,
                                        const GameDateValue& today) const;

  /** The human asks his board; the answer is recorded and, when approved,
   * carried out at once. */
  BoardRequestRecord submit(const Access& access, BoardRequestKind kind,
                            std::uint8_t size);
  /** Takes a pending counter-offer or condition. False when it is gone or
   * the club can no longer carry it out. */
  bool accept(const Access& access, std::uint32_t record_id);
  bool decline(const Access& access, std::uint32_t record_id);

  /** Terms of the next coaching course of the human. */
  LicenceCourseQuote courseQuote(const Access& access) const;
  /** The human pays the next course himself and studies in his free time.
   * nullopt when it started, otherwise the reason. */
  std::optional<BoardReason> enrolPrivately(const Access& access);

  /** Forgets what belonged to a manager who has left. */
  void sync(const Access& access);
  /** Offers running out, exams and the requests of computer managers. */
  void onDay(const Access& access);
  /**
   * Judges the promises due for the season that began in @p start_year
   * from the final tables, before clubs change division.
   */
  void onSeasonEnd(const Access& access, std::uint16_t start_year,
                   const std::function<int(TeamID)>& positions,
                   const std::function<int(TeamID)>& young_regulars);

  /** Requests of a club's human manager, newest first. */
  std::vector<BoardRequestRecord> history(TeamID team_id) const;
  /** Promises of a club, open ones first, then the newest. */
  std::vector<BoardPromise> promisesOf(TeamID team_id) const;
  const std::vector<BoardPromise>& allPromises() const { return promises; }
  const std::optional<LicenceCourse>& course() const { return current_course; }

  /** Record of promises of a club's manager, 0-100. */
  float promiseScore(TeamID team_id) const;

  /**
   * Weekly staff wages the board added to the club's normal staff budget
   * this season (0 when nothing was granted).
   */
  std::int64_t staffBudgetAllowance(TeamID team_id) const;
  /** Weekly wages a club may pay its football staff: the normal bill of its
   * stature with some room, plus staffBudgetAllowance(). */
  std::int64_t staffBudget(const GameData& gamedata, TeamID team_id) const;

  void clear();
  void load(const std::shared_ptr<DatabaseConnection>& db_conn);
  void save(const std::shared_ptr<DatabaseConnection>& db_conn) const;

 private:
  BoardAnswer decide(const Access& access, TeamID team_id,
                     const BoardAsk& request) const;
  /** Carries out what was granted; false when nothing could be done. */
  bool carryOut(const Access& access, TeamID team_id, BoardRequestKind kind,
                std::uint8_t size, std::int64_t amount);
  void promise(const Access& access, TeamID team_id, BoardRequestKind request,
               BoardPromiseKind kind, std::int64_t value);
  void computerRequests(const Access& access);
  void computerRequest(const Access& access, TeamID team_id);
  void sitExam(const Access& access);
  void coolDown(TeamID team_id, BoardRequestKind kind,
                const GameDateValue& today, int days);
  void moveConfidence(const Access& access, TeamID team_id, float delta) const;
  void startCourse(const Access& access, bool funded);
  bool holdsPromise(const Access& access, const BoardPromise& entry) const;
  BoardRequestRecord* find(std::uint32_t record_id);
  std::size_t openPromises(TeamID team_id) const;

  std::vector<BoardRequestRecord> records;
  std::vector<BoardPromise> promises;
  /** Kind COUNT stands for every kind (a broken promise). */
  std::map<std::pair<TeamID, std::uint8_t>, GameDateValue> cooldowns;
  std::map<TeamID, float> scores;
  std::map<TeamID, std::int64_t> staff_allowances;
  std::optional<LicenceCourse> current_course;
  std::optional<GameDateValue> retake_from;
  int course_failures = 0;
  std::int64_t course_spending = 0; /*!< Paid by the manager himself. */
  TeamID human_team = 0;            /*!< Club the human's records belong to. */
  std::uint32_t next_id = 1;
};
