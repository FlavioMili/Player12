// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "global/types.h"
#include "model/delegation.h"
#include "model/gamedate.h"
#include "model/staff.h"

class GameData;
class Inbox;

/**
 * @namespace StaffCareers
 * @brief Coaching responsibilities, contract talks and staff moving between
 * clubs. [P] marks tunable estimates.
 */
namespace StaffCareers
{
// ---- Specialities and responsibilities ----

/** Areas one coach can lead before the workload costs quality. */
inline constexpr int COMFORTABLE_AREAS = 2;
/** Bonus of a coach working in his speciality. [P] */
inline constexpr float SPECIALITY_BONUS = 1.05f;
/** Quality lost per area led beyond the comfortable ones. [P] */
inline constexpr float OVERLOAD_PENALTY = 0.08f;

/** Attribute that decides the quality of coaching in an area. */
StaffAttribute attributeOf(CoachingArea area);
/** The role that works on an area when nobody is put in charge. */
StaffRole naturalRole(CoachingArea area);
/** True for the roles that run training sessions. */
bool isCoach(StaffRole role);
/** True if the member may be put in charge of the area. */
bool canLead(const StaffMember& member, CoachingArea area);
/**
 * What a coach is best at: his highest coaching attribute (tactics is
 * general knowledge and never a speciality). nullopt for other staff.
 */
std::optional<CoachingArea> speciality(const StaffMember& member);
/** Quality (0-1) of a coach working in an area. */
float areaQuality(const StaffMember& member, CoachingArea area);
/** areaQuality() with the workload of every area he leads. */
float leadQuality(const StaffMember& member, CoachingArea area);

/**
 * Puts @p staff_id in charge of an area of the club, replacing the current
 * lead; 0 returns the area to the automatic choice. False if he is not a
 * coach of the club.
 */
bool setLead(StaffRoster& roster, TeamID club_id, CoachingArea area,
             StaffID staff_id);
/** The coach the manager put in charge (nullptr = automatic). */
const StaffMember* leadOf(const StaffRoster& roster, TeamID club_id,
                          CoachingArea area);

/** How well (0-100) a member handles a delegated duty. */
std::uint8_t dutySkill(const StaffMember& member, Duty duty);
/** Names who handles a delegated duty; 0 = the assistant manager. */
bool setDutyHolder(StaffRoster& roster, TeamID club_id, Duty duty,
                   StaffID staff_id);
/** The named holder of a duty (nullptr = nobody was named). */
const StaffMember* dutyHolder(const StaffRoster& roster, TeamID club_id,
                              Duty duty);

/** Language key of an area ("STAFF_AREA_TACTICS"...). */
const char* areaKey(CoachingArea area);

// ---- Contract talks ----

/** Proposals a member listens to before he ends the talks. */
inline constexpr int MAX_TALK_ROUNDS = 3;
/** Days before he is willing to talk again. */
inline constexpr int TALKS_COOLDOWN_DAYS = 30;
inline constexpr std::uint8_t MAX_CONTRACT_YEARS = 5;

/** What a member asks of a club today. */
struct Demand
{
  bool interested = true; /*!< False: the club is too small for him. */
  bool talking = true;    /*!< False: he ended the talks recently. */
  std::uint32_t wage = 0; /*!< Asked now; drops as the talks go on. */
  std::uint8_t years = 2; /*!< Seasons he would like. */
  /** Owed to his current club (0 on the market and for own staff). */
  std::int64_t compensation = 0;
  int rounds_left = MAX_TALK_ROUNDS;
};

/** @brief Answer to a contract proposal. */
enum class TalkReply : std::uint8_t
{
  Accepted = 0,
  Countered, /*!< Refused; he names new terms. */
  EndedTalks /*!< Refused for good, for now. */
};

/** Demand of @p member towards @p club_id on day @p today. */
Demand demandFor(const GameData& gamedata, const StaffMember& member,
                 TeamID club_id, std::int32_t today);

/**
 * Answers a proposal and records the round on the member. The contract
 * itself is signed by the caller once he accepted.
 */
TalkReply propose(const GameData& gamedata, StaffMember& member, TeamID club_id,
                  std::uint32_t wage, std::uint8_t years, std::int32_t today);

// ---- Moves between clubs ----

/** Days the manager has to answer another club's approach. */
inline constexpr int APPROACH_DAYS = 14;

/**
 * Moves a member to a club: compensation is booked at both clubs and his
 * old tasks end. Does not check whether the club can afford it.
 */
void moveTo(GameData& gamedata, StaffMember& member, TeamID club_id,
            std::uint32_t wage, std::uint8_t years, std::int64_t compensation,
            const GameDateValue& date);

/** Dismisses a member with his severance pay. */
void dismiss(GameData& gamedata, StaffMember& member,
             const GameDateValue& date);

/** Keeps a wanted member on the terms of the approach. */
bool matchApproach(GameData& gamedata, StaffID staff_id);
/** Lets a wanted member go for the compensation. */
bool acceptApproach(GameData& gamedata, StaffID staff_id,
                    const GameDateValue& date);

/**
 * Daily staff business: overdue approaches are settled, and on the first of
 * the month AI clubs fill vacancies, replace weak staff and approach better
 * staff of smaller clubs. News about the managed club goes to @p inbox.
 */
void onDayAdvanced(GameData& gamedata, const GameDateValue& date,
                   TeamID managed_team_id, Inbox& inbox);
}  // namespace StaffCareers
