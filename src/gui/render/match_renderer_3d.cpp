// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/render/match_renderer_3d.h"

#include <fmt/printf.h>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <format>
#include <numbers>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "database/datagenerator.h"
#include "global/language_manager.h"
#include "gui/render/match_camera_3d.h"
#include "gui/render/match_kit_colors.h"
#include "gui/render/match_player_rig.h"
#include "gui/render/match_render_3d_tuning.h"
#include "gui/render/match_render_math.h"
#include "gui/render/match_renderer_2d.h"
#include "gui/render/match_shirt_numbers.h"
#include "gui/render/match_stadium_3d.h"
#include "gui/view_models/match_clock.h"
#include "gui/widgets/theme.h"
#include "model/match_tuning.h"
#include "model/player.h"
#include "model/role_utils.h"

namespace
{
using RenderMath::ScreenPoint;
using RenderMath::Vec3;
using RenderMath::Vec4;
using Tuning = MatchRender3DTuning;

constexpr float LENGTH = MatchTuning::Pitch::MATCH_LENGTH_METRES;
constexpr float WIDTH = MatchTuning::Pitch::MATCH_WIDTH_METRES;
constexpr Vec3 UP{.x = 0.0F, .y = 0.0F, .z = 1.0F};
constexpr float TWO_PI = 2.0F * std::numbers::pi_v<float>;
constexpr std::size_t MAX_POLYGON_POINTS = 13;
constexpr int BATCH_CHUNK_VERTICES = 2048;
/** Spectator heads: a hexagon (across, up) on the unit circle. */
constexpr std::size_t HEAD_SIDES = 6;
constexpr std::array<std::array<float, 2>, HEAD_SIDES> HEAD_SHAPE{{
    {1.0F, 0.0F},
    {0.5F, 0.866F},
    {-0.5F, 0.866F},
    {-1.0F, 0.0F},
    {-0.5F, -0.866F},
    {0.5F, -0.866F},
}};

enum class PrimitiveKind : std::uint8_t
{
  POLYGON,
  LINE,
  HEAD,
  BALL,
  NET,
  BOARD,
  TEXT,
};

/** Screen-space primitive waiting for the back-to-front sort. */
struct Primitive
{
  std::uint32_t firstPoint = 0;
  std::uint16_t pointCount = 0;
  PrimitiveKind kind = PrimitiveKind::POLYGON;
  ImU32 color = 0;
  ImU32 secondaryColor = 0;
  float size = 0.0F;
  std::uint32_t reference = 0;
};

struct SortKey
{
  float objectDepth = 0.0F;
  float localDepth = 0.0F;
  std::uint32_t primitive = 0;
};

struct ClipVertex
{
  Vec4 clip;
  ImU32 color = 0;
};

/** Hair styles drawn on the head disc. */
enum class HairStyle : std::uint8_t
{
  SHORT,
  BUZZ,
  VOLUME,
  LONG,
  SHAVED,
};

/** Head primitives: low bits hold the hair style, then a beard flag; the
 * facing towards the camera (0..255) sits in bits 8-15. */
constexpr std::uint32_t HEAD_STYLE_MASK = 0x0FU;
constexpr std::uint32_t HEAD_BEARD_BIT = 0x10U;
constexpr std::uint32_t HEAD_FACING_SHIFT = 8U;

/** A player's looks, fixed by his id. */
struct PlayerLook
{
  ImU32 skin = 0;
  ImU32 hair = 0;
  ImU32 boots = 0;
  HairStyle hairStyle = HairStyle::SHORT;
  bool beard = false;
  /** Width factor of the build. */
  float bulk = 1.0F;
  std::uint32_t seed = 0;
};

/** How much of a player is modelled, by projected height. */
enum class PlayerLod : std::uint8_t
{
  FAR,
  MID,
  NEAR,
};

/**
 * Joint angles of one frame, blended from the run cycle and the overlays
 * (kick, keeper stances, celebrations). Index 0 is the player's left side.
 */
struct Pose
{
  float lean = 0.0F;
  /** Shoulders turned against the hips (radians, positive = left). */
  float twist = 0.0F;
  float turnRoll = 0.0F;
  float bodyRoll = 0.0F;
  float hipDrop = 0.0F;
  float lift = 0.0F;
  std::array<float, 2> thigh{};
  std::array<float, 2> knee{};
  std::array<float, 2> legSpread{};
  std::array<float, 2> armSwing{};
  std::array<float, 2> armSpread{};
  std::array<float, 2> elbow{};
};

/** Per-snapshot-slot animation memory. */
struct AnimationSlot
{
  const Player* player = nullptr;
  PlayerLook looks;
  Vec3 lastPosition;
  float phase = 0.0F;
  float stride = 0.0F;
  /** Ground speed seen last frame and the smoothed acceleration (m/s^2). */
  float lastSpeed = 0.0F;
  float acceleration = 0.0F;
  /** Smoothed ground speed choosing the walk / jog / sprint blend. */
  float gaitSpeed = 0.0F;
  float lastYaw = 0.0F;
  bool hasYaw = false;
  /** Smoothed turn rate (rad per simulated second, positive = left). */
  float turnRate = 0.0F;
  /** Smoothed direction of travel (unit, horizontal). */
  Vec3 moveDirection{.x = 1.0F, .y = 0.0F, .z = 0.0F};
  /** Planted or swinging feet (index 0 is the left foot). */
  std::array<PlayerRig::FootState, 2> feet{};
  /** The feet as drawn: a boot the gait puts elsewhere at once travels there
   * in a quick step (what is left of the way, and seconds since). */
  std::array<Vec3, 2> drawnFeet{};
  std::array<Vec3, 2> footLag{};
  std::array<Vec3, 2> wantedFeet{};
  std::array<float, 2> footLagSeconds{1.0F, 1.0F};
  /** Gait of the last update: stance share and stance length (m). */
  float duty = 0.5F;
  float stanceLength = 0.0F;
  /** Timed ball action, simulated seconds into it, where the ball was met
   * and where it went, and the acting leg. */
  PlayerRig::Event event = PlayerRig::Event::NONE;
  float eventSeconds = 0.0F;
  Vec3 contact;
  Vec3 eventDirection{.x = 1.0F, .y = 0.0F, .z = 0.0F};
  std::size_t eventLeg = 1;
  float lastTackleCooldown = 0.0F;
  /** Smoothed jump towards a high ball (m). */
  float jump = 0.0F;
  bool leftFooted = false;
  /** Head turned from the chest (smoothed, radians) and 0..1 out of breath. */
  float headYaw = 0.0F;
  float headPitch = 0.0F;
  float breathless = 0.0F;
  /** Hands to the head when the other side scores. */
  bool handsOnHead = false;
  /** Keeper pose blends (0..1; the dive's also lays down anyone fallen)
   * and the current dive. */
  float setBlend = 0.0F;
  float holdBlend = 0.0F;
  float diveBlend = 0.0F;
  PlayerRig::KeeperDive dive;
  /** What was drawn last, so that a new action starts from there: the action,
   * its age, when that was, the pose and the ankles (from the pelvis). */
  PlayerRig::Event shownEvent = PlayerRig::Event::NONE;
  float shownEventSeconds = 0.0F;
  float shownAt = -1.0F;
  Pose shownPose;
  std::array<Vec3, 2> shownAnkle{};
  /** Seconds since the action began, and what is left over from before it. */
  float easeSeconds = 1.0F;
  Pose easePose;
  std::array<Vec3, 2> easeAnkle{};
  /** Printed on the back: shirt number and upper-case surname. */
  int number = 0;
  std::string backName;
};

Pose mixPose(const Pose& from, const Pose& to, float t)
{
  if (t <= 0.0F)
  {
    return from;
  }
  if (t >= 1.0F)
  {
    return to;
  }
  const auto mix = [t](float a, float b) { return a + ((b - a) * t); };
  Pose result;
  result.lean = mix(from.lean, to.lean);
  result.twist = mix(from.twist, to.twist);
  result.turnRoll = mix(from.turnRoll, to.turnRoll);
  result.bodyRoll = mix(from.bodyRoll, to.bodyRoll);
  result.hipDrop = mix(from.hipDrop, to.hipDrop);
  result.lift = mix(from.lift, to.lift);
  for (std::size_t index = 0; index < 2; ++index)
  {
    result.thigh[index] = mix(from.thigh[index], to.thigh[index]);
    result.knee[index] = mix(from.knee[index], to.knee[index]);
    result.legSpread[index] = mix(from.legSpread[index], to.legSpread[index]);
    result.armSwing[index] = mix(from.armSwing[index], to.armSwing[index]);
    result.armSpread[index] = mix(from.armSpread[index], to.armSpread[index]);
    result.elbow[index] = mix(from.elbow[index], to.elbow[index]);
  }
  return result;
}

/** Orthonormal body axes a limb swings in. */
struct BodyFrame
{
  Vec3 up;
  Vec3 forward;
  Vec3 side;
};

/** How the team of a player reacts to the goal being celebrated. */
enum class GoalMood : std::uint8_t
{
  NONE,
  CELEBRATING,
  SCORER,
  DEJECTED,
};

/** The goal currently being celebrated. */
struct GoalMomentState
{
  bool active = false;
  bool byHome = false;
  /** Real seconds since the goal was first shown. */
  float shownSeconds = 0.0F;
  /** Simulated seconds of celebration so far. */
  float celebrationSeconds = 0.0F;
  PlayerID scorer = 0;
  bool ownGoal = false;
  std::string scorerName;
  std::string minute;
  /** Which goal the ball went in and where it hit the net (world). */
  std::size_t goalIndex = 0;
  Vec3 impact;
};

/** "0" to "99" for the shirts. */
constexpr auto NUMBER_TEXT = []
{
  std::array<std::array<char, 3>, 100> table{};
  for (int number = 0; number < 100; ++number)
  {
    const auto digit = [](int value) { return static_cast<char>('0' + value); };
    table[static_cast<std::size_t>(number)] =
        number < 10
            ? std::array<char, 3>{digit(number), '\0', '\0'}
            : std::array<char, 3>{digit(number / 10), digit(number % 10), '\0'};
  }
  return table;
}();

/** Where a player landed on screen, for labels and hover tooltips. */
struct PlayerOnScreen
{
  const MatchRenderPlayer* player = nullptr;
  ImVec2 headTop;
  ImVec2 feet;
  float depth = 0.0F;
  float feetDepth = 0.0F;
};

/** Skin tones from light to dark; the darker half gets darker hair. */
constexpr std::array<ImU32, 8> SKIN_TONES{
    IM_COL32(244, 210, 184, 255), IM_COL32(232, 190, 154, 255),
    IM_COL32(214, 166, 126, 255), IM_COL32(190, 138, 98, 255),
    IM_COL32(160, 110, 74, 255),  IM_COL32(128, 86, 58, 255),
    IM_COL32(100, 66, 44, 255),   IM_COL32(74, 50, 36, 255)};
constexpr std::array<ImU32, 6> HAIR_COLORS{
    IM_COL32(22, 17, 14, 255),   IM_COL32(40, 40, 44, 255),
    IM_COL32(64, 40, 24, 255),   IM_COL32(110, 72, 38, 255),
    IM_COL32(196, 154, 92, 255), IM_COL32(150, 70, 36, 255)};

float signedArea(std::span<const ImVec2> points)
{
  float area = 0.0F;
  for (std::size_t index = 0; index < points.size(); ++index)
  {
    const ImVec2& a = points[index];
    const ImVec2& b = points[(index + 1) % points.size()];
    area += a.x * b.y - b.x * a.y;
  }
  return area;
}

/** Key light of the scene: floodlights at night, the sun by day. */
struct LightRig
{
  Vec3 direction;
  float ambient = 0.0F;
  float diffuse = 0.0F;
  float sky = 0.0F;
};

LightRig nightLight()
{
  using L = Tuning::Light;
  return {.direction = RenderMath::normalize(
              {.x = L::DIRECTION_X, .y = L::DIRECTION_Y, .z = L::DIRECTION_Z}),
          .ambient = L::AMBIENT,
          .diffuse = L::DIFFUSE,
          .sky = L::SKY};
}

LightRig dayLight()
{
  using D = Tuning::Day;
  return {.direction = RenderMath::normalize(
              {.x = D::SUN_X, .y = D::SUN_Y, .z = D::SUN_Z}),
          .ambient = D::AMBIENT,
          .diffuse = D::DIFFUSE,
          .sky = D::SKY};
}

float lighting(Vec3 normal, const LightRig& light)
{
  return light.ambient +
         (light.diffuse *
          std::max(0.0F, RenderMath::dot(normal, light.direction))) +
         (light.sky * std::max(0.0F, normal.z));
}

/** Boot colours: mostly black, some white and the usual bright ones. */
constexpr std::array<ImU32, 9> BOOT_COLORS{
    IM_COL32(26, 26, 30, 255),   IM_COL32(26, 26, 30, 255),
    IM_COL32(26, 26, 30, 255),   IM_COL32(236, 236, 232, 255),
    IM_COL32(236, 222, 40, 255), IM_COL32(246, 112, 42, 255),
    IM_COL32(44, 124, 232, 255), IM_COL32(228, 62, 124, 255),
    IM_COL32(60, 200, 150, 255)};

constexpr std::array<HairStyle, 8> HAIR_STYLES{
    HairStyle::SHORT, HairStyle::SHORT, HairStyle::BUZZ,   HairStyle::VOLUME,
    HairStyle::LONG,  HairStyle::SHORT, HairStyle::SHAVED, HairStyle::BUZZ};

/** Blends the walk, jog and sprint shapes for a ground speed. */
Tuning::Gait::Shape gaitShape(float speed)
{
  using G = Tuning::Gait;
  const auto mix = [](const G::Shape& a, const G::Shape& b, float t)
  {
    const auto lerp = [t](float x, float y) { return x + ((y - x) * t); };
    return G::Shape{.speed = lerp(a.speed, b.speed),
                    .thigh = lerp(a.thigh, b.thigh),
                    .knee = lerp(a.knee, b.knee),
                    .arm = lerp(a.arm, b.arm),
                    .elbow = lerp(a.elbow, b.elbow),
                    .lean = lerp(a.lean, b.lean),
                    .bob = lerp(a.bob, b.bob)};
  };
  if (speed <= G::WALK.speed)
  {
    return G::WALK;
  }
  if (speed <= G::JOG.speed)
  {
    return mix(G::WALK, G::JOG,
               (speed - G::WALK.speed) / (G::JOG.speed - G::WALK.speed));
  }
  return mix(G::JOG, G::SPRINT,
             std::min(1.0F, (speed - G::JOG.speed) /
                                (G::SPRINT.speed - G::JOG.speed)));
}

/** Skin, hair, boots and build, derived deterministically from the id. */
PlayerLook lookFor(std::uint32_t playerId, const Player* player)
{
  const std::uint32_t looks = cosmeticHash(playerId + 17U);
  PlayerLook look;
  look.seed = looks;
  // Staff have no player and keep a roll of their own.
  const std::size_t tone =
      player != nullptr ? std::min<std::size_t>(
                              DataGenerator::skinTone(player->getId(),
                                                      player->getNationality()),
                              SKIN_TONES.size() - 1)
                        : looks % SKIN_TONES.size();
  look.skin = SKIN_TONES[tone];
  // Fair hair and red hair only with fairer skin.
  const std::size_t hairChoices =
      tone < SKIN_TONES.size() / 2 ? HAIR_COLORS.size() : 2U;
  look.hair = HAIR_COLORS[(looks >> 8) % hairChoices];
  look.boots = BOOT_COLORS[(looks >> 16) % BOOT_COLORS.size()];
  look.hairStyle = HAIR_STYLES[(looks >> 20) % HAIR_STYLES.size()];
  look.beard = (looks >> 24) % 4U == 0U;
  look.bulk = Tuning::Rig::MIN_BULK +
              (Tuning::Rig::MAX_BULK - Tuning::Rig::MIN_BULK) *
                  static_cast<float>((looks >> 26) % 16U) / 15.0F;
  return look;
}

/**
 * Direction of a limb in a body frame: `swing` turns it from straight down
 * towards forward, `spread` out to the side.
 */
Vec3 limbDirection(const BodyFrame& frame, float swing, float spread)
{
  return (frame.up * -std::cos(swing) + frame.forward * std::sin(swing)) *
             std::cos(spread) +
         frame.side * std::sin(spread);
}

PlayerRig::KickTiming kickTiming()
{
  using Kk = Tuning::Kick;
  return {.contactHold = Kk::CONTACT_HOLD_SECONDS,
          .followThrough = Kk::FOLLOW_THROUGH_SECONDS,
          .recover = Kk::RECOVER_SECONDS};
}

/** Simulated seconds a timed ball action plays for. */
float eventDuration(PlayerRig::Event event)
{
  using enum PlayerRig::Event;
  using R = Tuning::Rig;
  switch (event)
  {
    case PASS:
    case SHOT:
    case CROSS:
      return kickTiming().total();
    case HEADER:
      return Tuning::Kick::HEADER_SECONDS;
    case TACKLE:
      return R::TACKLE_SECONDS;
    case SLIDE:
      return R::SLIDE_SECONDS;
    case THROW:
      return R::THROW_SECONDS;
    case NONE:
      break;
  }
  return 0.0F;
}

/**
 * How much a timed action owns the body `seconds` into it: in at once for
 * strikes (the ball has already gone), eased in for challenges, eased out
 * at the end.
 */
float eventEnvelope(PlayerRig::Event event, float seconds)
{
  using enum PlayerRig::Event;
  const float total = eventDuration(event);
  if (total <= 0.0F || seconds >= total)
  {
    return 0.0F;
  }
  float in = 0.0F;
  float hold = total * 0.55F;
  switch (event)
  {
    case PASS:
    case SHOT:
    case CROSS:
      hold = Tuning::Kick::CONTACT_HOLD_SECONDS +
             Tuning::Kick::FOLLOW_THROUGH_SECONDS;
      break;
    case HEADER:
      in = 0.05F;
      break;
    case TACKLE:
      in = 0.06F;
      break;
    case SLIDE:
      in = 0.12F;
      hold = total * 0.65F;
      break;
    case THROW:
    case NONE:
      break;
  }
  const float rise = in > 0.0F ? std::clamp(seconds / in, 0.0F, 1.0F) : 1.0F;
  const float fall =
      1.0F - PlayerRig::smoothStep((seconds - hold) / (total - hold));
  return std::min(rise, fall);
}

bool outsideClipVolume(std::span<const ClipVertex> vertices)
{
  bool left = true;
  bool right = true;
  bool bottom = true;
  bool top = true;
  for (const ClipVertex& vertex : vertices)
  {
    left = left && vertex.clip.x < -vertex.clip.w;
    right = right && vertex.clip.x > vertex.clip.w;
    bottom = bottom && vertex.clip.y < -vertex.clip.w;
    top = top && vertex.clip.y > vertex.clip.w;
  }
  return left || right || bottom || top;
}

ImVec2 toImVec(const ScreenPoint& point) { return {point.x, point.y}; }

/// Interpolated ball height above the grass in metres.
float ballHeightMetres(const MatchRenderBall& ball, float alpha)
{
  return std::max(
      0.0F,
      ball.previousHeightMetres +
          ((ball.currentHeightMetres - ball.previousHeightMetres) * alpha));
}

/// The player's standing height in metres (engine value, else his data).
float playerHeightMetres(const MatchRenderPlayer& player)
{
  using P = Tuning::Player;
  float height = player.heightMetres;
  if (height <= 0.0F && (player.player != nullptr) &&
      player.player->getHeight() > 0)
  {
    height = static_cast<float>(player.player->getHeight()) * 0.01F;
  }
  if (height <= 0.0F)
  {
    height = P::REFERENCE_HEIGHT_METRES;
  }
  return std::clamp(height, P::MIN_HEIGHT_METRES, P::MAX_HEIGHT_METRES);
}

/// The rig's heading: his facing; down after a collision, a quarter turn
/// from the way he lies, so that rolling the body onto its side lays it
/// along that way (head first).
float rigYaw(const MatchRenderPlayer& player, float alpha)
{
  if (player.fallen)
  {
    // Getting up, he turns from lying to the way he will face.
    const float lying = RenderMath::worldYawFromFacing(player.lyingAngle) -
                        (0.5F * std::numbers::pi_v<float>);
    return RenderMath::lerpAngle(
        lying, RenderMath::worldYawFromFacing(player.upFacingAngle),
        player.getUpShare);
  }
  return RenderMath::worldYawFromFacing(RenderMath::lerpAngle(
      player.previousFacingAngle, player.currentFacingAngle, alpha));
}
}  // namespace

struct MatchRenderer3D::State
{
  Stadium3D::Geometry geometry;
  bool geometryBuilt = false;
  TeamID homeTeam = 0;
  TeamID awayTeam = 0;
  MatchKits kits;
  MatchCamera3D camera;
  RenderMath::Projection projection;
  /** False until a frame was projected (input maps through it). */
  bool hasProjection = false;
  /** This frame draws no player figures or their shadows (the sandbox's
   * true view draws the engine's shapes in their place). */
  bool hideFigures = false;
  ImDrawList* drawList = nullptr;
  ImVec2 whitePixel;
  float elapsedSeconds = 0.0F;
  /** Real seconds of the current frame. */
  float frameSeconds = 0.0F;
  float attackDirection = 1.0F;
  float directionChangeSeconds = 0.0F;
  /** The play jumped this frame (playback skip): cameras cut, not ease. */
  bool jumped = false;
  /** Daylight preset this frame (kick-off time or the view toggle). */
  bool day = false;
  LightRig light = nightLight();
  /** Ball panel rotation and its on-screen roll direction. */
  float ballSpin = 0.0F;
  Vec3 lastBallWorld;
  ImVec2 ballRoll{1.0F, 0.0F};

  /** Kits indexed home, home keeper, away, away keeper. */
  std::array<KitColors, 4> kitList{};
  std::array<ImU32, 4> numberColors{};
  std::array<ImU32, 4> gloveColors{};
  MatchShirtNumbers numbers;

  // --- per-frame match context --------------------------------------------
  /** Simulated seconds since the previous frame (0 while paused). */
  float simSeconds = 0.0F;
  float lastMatchMinutes = -1.0F;
  bool reducedMotion = false;
  bool livePlay = false;
  Vec3 ballWorld;
  GoalkeeperState homeKeeperState = GoalkeeperState::SET_POSITION;
  GoalkeeperState awayKeeperState = GoalkeeperState::SET_POSITION;
  const std::vector<PlayerMatchStats>* playerStats = nullptr;

  // --- touches and the held ball -----------------------------------------
  /** The kicker's lockout last frame (a rise marks a strike). */
  float lastKickerLockout = 0.0F;
  /** Holding the ball in his hands (keeper, throw-in taker), and where the
   * hands put it this frame. */
  const MatchRenderPlayer* heldBy = nullptr;
  Vec3 heldBallWorld;
  bool heldBallPlaced = false;

  // --- goal presentation --------------------------------------------------
  GoalMomentState goal;
  /** 0..1 weight of the players' goal reactions this frame. */
  float celebrationWeight = 0.0F;
  /** 0..1 weight of the crowd's goal celebration this frame. */
  float crowdCelebration = 0.0F;
  /** Idle sway and celebration hop offsets per crowd phase (metres). */
  std::array<float, Stadium3D::CROWD_PHASES> crowdSway{};
  std::array<float, Stadium3D::CROWD_PHASES> crowdHop{};
  /** 0..1 build-up of the crowd rising for a shot or a chance. */
  float crowdTension = 0.0F;
  std::array<float, Stadium3D::CROWD_PHASES> crowdRise{};
  /** CHEERS_* bit of the celebrating supporters (0: nobody). */
  std::byte cheeringMask = std::byte{0};
  int batchVertices = 0;
  int batchIndices = 0;

  /** Clip-space pitch grid vertices of this frame. */
  std::vector<Vec4> pitchClip;
  std::vector<ImVec2> pitchScreen;
  /** Grid colours with the current stripe tint (rebuilt on change). */
  std::vector<ImU32> pitchColors;
  float pitchSwing = 0.0F;
  bool pitchDay = false;
  std::vector<AnimationSlot> slots;
  std::vector<ImVec2> points;
  std::vector<Primitive> primitives;
  std::vector<SortKey> keys;
  std::vector<const char*> texts;
  std::vector<std::pair<float, std::uint32_t>> sectionOrder;
  std::vector<PlayerOnScreen> playersOnScreen;

  // --- painting elsewhere -------------------------------------------------
  std::unique_ptr<IMatchScenePainter> painter;
  /** What the painter gets; its figures are filled while posing. */
  MatchWorld scene;
  /** Figures are being posed for the painter, not drawn in software. */
  bool collecting = false;
  /** The figure being posed (null: nobody is collecting them). */
  MatchFigure* figure = nullptr;

  State()
  {
    points.reserve(8192);
    primitives.reserve(2048);
    keys.reserve(2048);
    texts.reserve(64);
    sectionOrder.reserve(64);
    playersOnScreen.reserve(32);
    slots.reserve(32);
  }

  // --- frame setup -------------------------------------------------------
  void prepareMatch(const MatchRenderSnapshot& snapshot);
  MatchCameraFocus computeFocus(const MatchRenderSnapshot& snapshot,
                                float deltaSeconds);
  /** Turns the view's mouse input into world-space camera control. */
  [[nodiscard]] MatchCameraControl cameraControl(
      const MatchCameraInput& input) const;

  // --- immediate (unsorted) layers ----------------------------------------
  void drawSky();
  void emitRaw(std::span<const ImVec2> screen, std::span<const ImU32> colors);
  void drawWorldPolygon(std::span<const Vec3> world,
                        std::span<const ImU32> colors, bool antiAliased);
  void drawGroundEllipse(Vec3 centre, Vec3 axisA, Vec3 axisB, ImU32 color);
  /** Radial-gradient ellipse (dark centre, clear rim) for soft shadows. */
  void drawSoftEllipse(Vec3 centre, Vec3 axisA, Vec3 axisB, ImU32 color);
  /** The mown playing surface (vertex grid, per-frame stripe tint). */
  void drawPitch();
  /** A training pitch (training ground plan section 18): plain grass with a
   * margin round it, a netting fence for its walls, and the kit. */
  void drawTrainingGround();
  void addKit(const MatchRenderSnapshot& snapshot);
  void addTrainingGoals(const MatchRenderSnapshot& snapshot);
  /** The world point of an engine pitch point: a training pitch sits
   * centred where the match pitch is, so the cameras frame it unchanged. */
  [[nodiscard]] Vec3 worldOf(PitchPoint pitch, float heightMetres = 0.0F) const
  {
    // A session's zone being drawn: its point placed on the ground first.
    if (zone != nullptr)
    {
      pitch = zone->toGround(pitch);
    }
    return RenderMath::worldFromPitch(
        PitchPoint{pitch.x + zoneOffsetX, pitch.y + zoneOffsetY}, heightMetres);
  }
  /** A training session's zone being drawn (its walls and goals), whose
   * points worldOf places on the ground; none otherwise. */
  const MatchRenderZone* zone = nullptr;
  /** A session's zone: its grass, walls and goals, placed on the ground. */
  void drawZone(const MatchRenderZone& placed);
  /** The walls of the pitch being drawn: see-through netting, open at the
   * goal mouths. */
  void drawFence();
  void addTrainingGoals(const PitchGoal& goal);
  /** Another zone's ball (a session): drawn plainly, without the main
   * ball's roll. */
  void addExtraBall(const MatchRenderBall& ball, float alpha);
  bool training = false;
  float pitchLength = LENGTH;
  float pitchWidth = WIDTH;
  float zoneOffsetX = 0.0F;
  float zoneOffsetY = 0.0F;
  /** Half the goal mouth's width on a training pitch with goals (the fence
   * is open there); 0 without goals. */
  float mouthHalf = 0.0F;
  void drawShadows(const MatchRenderSnapshot& snapshot, float alpha);
  /** The marks on the grass that are no shadows, over a painted picture. */
  void drawPlayerCues(const MatchRenderSnapshot& snapshot, float alpha);
  void drawStadium();
  /** Crowd and pitch geometry go through chunked reservations (16-bit
   * indices); release before any other draw-list call. */
  void reserveBatch(int vertices, int indices);
  void releaseBatch();
  void batchFan(std::span<const ImVec2> screen, std::span<const ImU32> colors);
  void batchQuad(ImVec2 bottomLeft, ImVec2 bottomRight, ImVec2 topRight,
                 ImVec2 topLeft, ImU32 bottom, ImU32 top);
  /** Fills the idle-sway and goal-hop tables for this frame. */
  void updateCrowdMotion();
  void drawCrowd(const Stadium3D::Face& face);
  void drawCrowdFlags(const Stadium3D::Face& face, float upX, float upY);
  void drawVignette();

  // --- sorted layer -------------------------------------------------------
  void addPolygon(std::span<const ScreenPoint> screen, ImU32 color,
                  float objectDepth, float localDepth);
  void addLine(Vec3 from, Vec3 to, ImU32 color, float thickness,
               float objectDepth);
  void addBox(const std::array<Vec3, 8>& corners, ImU32 color,
              float objectDepth);
  /** Lit prism between two rings of the same size (up to 8 sides). */
  void addPrism(std::span<const Vec3> bottom, std::span<const Vec3> top,
                ImU32 color, float objectDepth, bool capBottom, bool capTop);
  /** Oriented box from its centre and three half axes. */
  void orientedBox(Vec3 centre, Vec3 axisA, Vec3 axisB, Vec3 axisC, ImU32 color,
                   float objectDepth);
  /** Limb segment between two joints, tapering from `fromHalf` to `toHalf`
   * (a prism up close, a box further out, a stroke far away). */
  void addSegment(Vec3 from, Vec3 to, float fromHalf, float toHalf, ImU32 color,
                  Vec3 hint, float objectDepth, PlayerLod lod);
  /** Advances a player's gait, planted feet, actions and keeper stances. */
  void updateMotion(const MatchRenderPlayer& player, AnimationSlot& slot,
                    float alpha, float deltaSeconds);
  /** Who holds the ball in his hands this frame (keeper, throw-in). */
  void findBallHolder(const MatchRenderSnapshot& snapshot, float alpha);
  int shirtNumberFor(const MatchRenderPlayer& player);
  [[nodiscard]] GoalMood goalMoodFor(const MatchRenderPlayer& player) const;
  void addPlayer(const MatchRenderPlayer& player, AnimationSlot& slot,
                 float alpha);
  void addBackPrint(const AnimationSlot& slot, std::size_t kitIndex, Vec3 waist,
                    Vec3 torsoUp, Vec3 torsoForward, Vec3 bodySide, float scale,
                    float objectDepth);
  void drawBackText(const Primitive& primitive);
  /** Starts kick, header and tackle poses from the engine's touches. */
  void detectTouches(const MatchRenderSnapshot& snapshot);
  /** Tracks the goal being celebrated (sting, net ripple, reactions). */
  void updateGoalMoment(const MatchRenderSnapshot& snapshot);
  void addGoals();
  void addCornerFlags();
  void addBoards();
  void addFixtures();
  /** Someone round the touchline: a plain figure, seated, standing,
   * walking or lying (no kit numbers, no actions). */
  void addTouchlinePerson(const MatchRenderTouchlinePerson& person,
                          std::size_t index, float alpha);
  void addBall(const MatchRenderSnapshot& snapshot, float alpha);
  void flushSorted();
  void drawHead(const Primitive& primitive);
  void drawBoard(const Primitive& primitive);
  void drawBoardLogo(const Stadium3D::AdBoard& board,
                     const Stadium3D::SponsorStyle& style, Vec3 origin,
                     float width, float height);

  // --- overlays -----------------------------------------------------------
  void drawLabelsAndHover(const MatchRenderOptions& options);
  void drawScoreBug(const MatchRenderSnapshot& snapshot,
                    const MatchRenderOptions& options);
  void drawGoalSting(const MatchRenderSnapshot& snapshot);
};

void MatchRenderer3D::State::prepareMatch(const MatchRenderSnapshot& snapshot)
{
  TeamID home = snapshot.homeTeam;
  TeamID away = snapshot.awayTeam;
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if (player.player == nullptr)
    {
      continue;
    }
    if (player.isHomeTeam && home == 0)
    {
      home = player.player->getTeamId();
    }
    if (!player.isHomeTeam && away == 0)
    {
      away = player.player->getTeamId();
    }
  }
  if (geometryBuilt && home == homeTeam && away == awayTeam)
  {
    // The lighting is baked into the stadium: rebuild on a day/night switch.
    if (geometry.day != day)
    {
      geometry.build(kits, day);
      ++scene.geometryRevision;
    }
    return;
  }
  homeTeam = home;
  awayTeam = away;
  kits = chooseMatchKits(home, away);
  kitList = {kits.home, kits.homeGoalkeeper, kits.away, kits.awayGoalkeeper};
  for (std::size_t index = 0; index < kitList.size(); ++index)
  {
    numberColors[index] = kitNumberColor(kitList[index]);
    gloveColors[index] = goalkeeperGloveColor(kitList[index]);
  }
  numbers.reset(snapshot);
  slots.clear();
  goal = GoalMomentState{};
  // A lockout already running at the first frame is no new strike.
  lastKickerLockout = snapshot.ball.kickerLockout;
  geometry.build(kits, day);
  ++scene.geometryRevision;
  geometryBuilt = true;
}

namespace
{
/** Attack direction comes from where the carrier's own keeper stands, so it
 * stays right even if the engine ever swaps ends. */
float carrierAttackDirection(const MatchRenderSnapshot& snapshot,
                             const MatchRenderPlayer& carrier)
{
  float direction = carrier.isHomeTeam ? 1.0F : -1.0F;
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if (player.isHomeTeam == carrier.isHomeTeam && player.isGoalkeeper &&
        player.onPitch)
    {
      direction = player.currentPosition.x < MatchPitch::matchSize().atX(
                                                 MatchTuning::Pitch::CENTRE)
                      ? 1.0F
                      : -1.0F;
    }
  }
  return direction;
}
}  // namespace

MatchCameraFocus MatchRenderer3D::State::computeFocus(
    const MatchRenderSnapshot& snapshot, float deltaSeconds)
{
  const float alpha = snapshot.interpolationAlpha;
  MatchCameraFocus focus;
  focus.ball = worldOf(lerpRenderPosition(
      snapshot.ball.previousPosition, snapshot.ball.currentPosition, alpha));
  focus.ballVelocity = (worldOf(snapshot.ball.currentPosition) -
                        worldOf(snapshot.ball.previousPosition)) *
                       (1.0F / MatchTuning::Timing::FIXED_STEP_SECONDS);

  const MatchRenderPlayer* carrier = nullptr;
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if (player.possessesBall)
    {
      carrier = &player;
    }
  }
  if (carrier != nullptr)
  {
    focus.hasCarrier = true;
    focus.carrier = worldOf(lerpRenderPosition(
        carrier->previousPosition, carrier->currentPosition, alpha));
    focus.carrierYaw = RenderMath::worldYawFromFacing(RenderMath::lerpAngle(
        carrier->previousFacingAngle, carrier->currentFacingAngle, alpha));
    const float direction = carrierAttackDirection(snapshot, *carrier);
    // Brief turnovers must not swing the end camera around the pitch.
    directionChangeSeconds = direction != attackDirection
                                 ? directionChangeSeconds + deltaSeconds
                                 : 0.0F;
    if (directionChangeSeconds >= Tuning::Camera::ATTACK_SWITCH_SECONDS ||
        (jumped && direction != attackDirection))
    {
      attackDirection = direction;
      directionChangeSeconds = 0.0F;
    }
  }
  focus.attackDirection = attackDirection;
  focus.livePlay = snapshot.state == MatchState::PLAYING;
  focus.shotInFlight = focus.livePlay && snapshot.ball.isShot;
  focus.goalCelebration = goal.active;
  focus.reducedMotion = reducedMotion;
  if (goal.active && !goal.ownGoal && goal.scorer != 0)
  {
    for (const MatchRenderPlayer& player : snapshot.players)
    {
      if ((player.player == nullptr) || player.player->getId() != goal.scorer)
      {
        continue;
      }
      focus.celebration = worldOf(lerpRenderPosition(
          player.previousPosition, player.currentPosition, alpha));
      focus.hasCelebration = true;
    }
  }
  return focus;
}

MatchCameraControl MatchRenderer3D::State::cameraControl(
    const MatchCameraInput& input) const
{
  MatchCameraControl control;
  control.zoomSteps = input.zoomSteps;
  control.orbitYaw = -input.orbitX * Tuning::Free::ORBIT_RADIANS_PER_PIXEL;
  control.orbitPitch = input.orbitY * Tuning::Free::ORBIT_RADIANS_PER_PIXEL;
  control.followBall = input.followBall;
  control.reset = input.reset;
  if (!hasProjection)
  {
    return control;
  }
  if (input.pan)
  {
    // Grab the ground: the point under the cursor follows the cursor. Near
    // the horizon (or over the sky) fall back to a distance-scaled pan.
    Vec3 from;
    Vec3 to;
    if (const float limit = camera.distance() * 0.5F;
        projection.groundPointAt(input.panFromX, input.panFromY, from) &&
        projection.groundPointAt(input.panToX, input.panToY, to) &&
        RenderMath::length(from - to) <= limit)
    {
      control.pan = from - to;
    }
    else
    {
      const float metresPerPixel = camera.distance() / projection.focalPixels;
      const Vec3 flatSide = RenderMath::normalize(
          {.x = projection.side.x, .y = projection.side.y, .z = 0.0F});
      const Vec3 flatForward = RenderMath::normalize(
          {.x = projection.forward.x, .y = projection.forward.y, .z = 0.0F});
      control.pan =
          flatSide * ((input.panFromX - input.panToX) * metresPerPixel) +
          flatForward * ((input.panToY - input.panFromY) * metresPerPixel);
    }
    control.pan.z = 0.0F;
  }
  if (input.retarget)
  {
    control.retarget = projection.groundPointAt(
        input.retargetX, input.retargetY, control.retargetPoint);
  }
  return control;
}

void MatchRenderer3D::State::emitRaw(std::span<const ImVec2> screen,
                                     std::span<const ImU32> colors)
{
  const auto count = static_cast<int>(screen.size());
  drawList->PrimReserve((count - 2) * 3, count);
  const auto base = static_cast<ImDrawIdx>(drawList->_VtxCurrentIdx);
  for (int index = 0; index < count; ++index)
  {
    drawList->PrimWriteVtx(screen[static_cast<std::size_t>(index)], whitePixel,
                           colors[static_cast<std::size_t>(index)]);
  }
  for (int index = 2; index < count; ++index)
  {
    drawList->PrimWriteIdx(base);
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(base + index - 1));
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(base + index));
  }
}

void MatchRenderer3D::State::drawWorldPolygon(std::span<const Vec3> world,
                                              std::span<const ImU32> colors,
                                              bool antiAliased)
{
  std::array<ClipVertex, MAX_POLYGON_POINTS> input{};
  std::array<ClipVertex, MAX_POLYGON_POINTS> clipped{};
  const std::size_t count = std::min(world.size(), MAX_POLYGON_POINTS - 1);
  bool allInFront = true;
  bool anyInFront = false;
  for (std::size_t index = 0; index < count; ++index)
  {
    input[index] = {.clip = projection.toClip(world[index]),
                    .color = colors[index]};
    const bool inFront = input[index].clip.w >= projection.nearPlane;
    allInFront = allInFront && inFront;
    anyInFront = anyInFront || inFront;
  }
  if (!anyInFront)
  {
    return;
  }
  std::span<const ClipVertex> vertices(input.data(), count);
  if (!allInFront)
  {
    const std::size_t clippedCount = RenderMath::clipConvexToNearPlane(
        std::span<const ClipVertex>(input.data(), count),
        std::span<ClipVertex>(clipped), projection.nearPlane,
        [](const ClipVertex& vertex) { return vertex.clip.w; },
        [](const ClipVertex& a, const ClipVertex& b, float t)
        {
          return ClipVertex{.clip = RenderMath::lerp(a.clip, b.clip, t),
                            .color = mixColor(a.color, b.color, t)};
        });
    if (clippedCount < 3)
    {
      return;
    }
    vertices = std::span<const ClipVertex>(clipped.data(), clippedCount);
  }
  if (outsideClipVolume(vertices))
  {
    return;
  }

  std::array<ImVec2, MAX_POLYGON_POINTS> screen{};
  std::array<ImU32, MAX_POLYGON_POINTS> screenColors{};
  for (std::size_t index = 0; index < vertices.size(); ++index)
  {
    screen[index] = toImVec(projection.clipToScreen(vertices[index].clip));
    screenColors[index] = vertices[index].color;
  }
  const std::span<ImVec2> screenSpan(screen.data(), vertices.size());
  if (antiAliased)
  {
    if (signedArea(screenSpan) < 0.0F)
    {
      std::ranges::reverse(screenSpan);
    }
    drawList->AddConvexPolyFilled(
        screen.data(), static_cast<int>(vertices.size()), screenColors[0]);
    return;
  }
  emitRaw(screenSpan,
          std::span<const ImU32>(screenColors.data(), vertices.size()));
}

void MatchRenderer3D::State::drawSky()
{
  const ImVec2 minimum{projection.rect.x, projection.rect.y};
  const ImVec2 maximum{projection.rect.x + projection.rect.width,
                       projection.rect.y + projection.rect.height};
  const Vec3 flatForward = RenderMath::normalize(
      {.x = projection.forward.x, .y = projection.forward.y, .z = 0.0F});
  float horizon = minimum.y;
  if (ScreenPoint horizonPoint; projection.project(
          projection.eye + flatForward * Tuning::Sky::HORIZON_DISTANCE,
          horizonPoint))
  {
    horizon = std::clamp(horizonPoint.y, minimum.y, maximum.y);
  }
  drawList->AddRectFilled({minimum.x, horizon}, maximum,
                          Tuning::Sky::GROUND_COLOR);
  if (horizon <= minimum.y)
  {
    return;
  }
  const float middle = minimum.y + ((horizon - minimum.y) * 0.55F);
  const ImU32 topColor = day ? Tuning::Day::TOP_COLOR : Tuning::Sky::TOP_COLOR;
  const ImU32 middleColor =
      day ? Tuning::Day::MIDDLE_COLOR : Tuning::Sky::MIDDLE_COLOR;
  const ImU32 horizonColor =
      day ? Tuning::Day::HORIZON_COLOR : Tuning::Sky::HORIZON_COLOR;
  const std::array<ImU32, 4> upper{topColor, topColor, middleColor,
                                   middleColor};
  const std::array<ImVec2, 4> upperQuad{
      ImVec2{minimum.x, minimum.y}, ImVec2{maximum.x, minimum.y},
      ImVec2{maximum.x, middle}, ImVec2{minimum.x, middle}};
  emitRaw(upperQuad, upper);
  const std::array<ImU32, 4> lower{middleColor, middleColor, horizonColor,
                                   horizonColor};
  const std::array<ImVec2, 4> lowerQuad{
      ImVec2{minimum.x, middle}, ImVec2{maximum.x, middle},
      ImVec2{maximum.x, horizon}, ImVec2{minimum.x, horizon}};
  emitRaw(lowerQuad, lower);
}

void MatchRenderer3D::State::drawGroundEllipse(Vec3 centre, Vec3 axisA,
                                               Vec3 axisB, ImU32 color)
{
  std::array<Vec3, Tuning::Shadow::SEGMENTS> world{};
  std::array<ImU32, Tuning::Shadow::SEGMENTS> colors{};
  for (std::size_t index = 0; index < world.size(); ++index)
  {
    const float angle =
        TWO_PI * static_cast<float>(index) / static_cast<float>(world.size());
    world[index] = centre + axisA * std::cos(angle) + axisB * std::sin(angle);
    colors[index] = color;
  }
  drawWorldPolygon(world, colors, true);
}

void MatchRenderer3D::State::drawSoftEllipse(Vec3 centre, Vec3 axisA,
                                             Vec3 axisB, ImU32 color)
{
  // A dark core fading through a ring to a clear rim: a soft shadow with a
  // feathered edge that needs no anti-aliasing fringe. Written into the
  // chunked batch; callers release it before other draw-list calls.
  using Sh = Tuning::Shadow;
  constexpr std::size_t RIM = Sh::SEGMENTS;
  const auto alpha = static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFFU);
  const ImU32 core =
      withAlpha(color, static_cast<std::uint8_t>(alpha * Sh::CORE_ALPHA_SHARE));
  const ImU32 clear = withAlpha(color, 0);
  const auto rim = [&](std::size_t index, float share)
  {
    const float angle =
        TWO_PI * static_cast<float>(index % RIM) / static_cast<float>(RIM);
    return centre + (axisA * std::cos(angle) + axisB * std::sin(angle)) * share;
  };
  std::array<ClipVertex, RIM> outer{};
  std::array<Vec4, RIM> inner{};
  const Vec4 middle = projection.toClip(centre);
  bool allInFront = middle.w >= projection.nearPlane;
  for (std::size_t index = 0; index < RIM; ++index)
  {
    outer[index].clip = projection.toClip(rim(index, 1.0F));
    inner[index] = projection.toClip(rim(index, Sh::CORE_RADIUS_SHARE));
    allInFront = allInFront && outer[index].clip.w >= projection.nearPlane &&
                 inner[index].w >= projection.nearPlane;
  }
  if (!allInFront)
  {
    // Rare (a low free camera): clip every piece against the near plane.
    releaseBatch();
    std::array<Vec3, RIM + 2> world{};
    std::array<ImU32, RIM + 2> colors{};
    world[0] = centre;
    colors[0] = color;
    for (std::size_t index = 0; index <= RIM; ++index)
    {
      world[index + 1] = rim(index, Sh::CORE_RADIUS_SHARE);
      colors[index + 1] = core;
    }
    drawWorldPolygon(world, colors, false);
    for (std::size_t index = 0; index < RIM; ++index)
    {
      const std::array<Vec3, 4> quad{rim(index, Sh::CORE_RADIUS_SHARE),
                                     rim(index, 1.0F), rim(index + 1, 1.0F),
                                     rim(index + 1, Sh::CORE_RADIUS_SHARE)};
      const std::array<ImU32, 4> quadColors{core, clear, clear, core};
      drawWorldPolygon(quad, quadColors, false);
    }
    return;
  }
  if (outsideClipVolume(outer))
  {
    return;
  }
  std::array<ImVec2, RIM + 1> fan{};
  std::array<ImU32, RIM + 1> fanColors{};
  std::array<ImVec2, RIM> edge{};
  fan[0] = toImVec(projection.clipToScreen(middle));
  fanColors[0] = color;
  for (std::size_t index = 0; index < RIM; ++index)
  {
    fan[index + 1] = toImVec(projection.clipToScreen(inner[index]));
    fanColors[index + 1] = core;
    edge[index] = toImVec(projection.clipToScreen(outer[index].clip));
  }
  // The fan closes on itself: centre, ring 0..RIM-1, ring 0 again.
  reserveBatch(static_cast<int>(RIM) + 1, static_cast<int>(RIM) * 3);
  const auto first = static_cast<ImDrawIdx>(drawList->_VtxCurrentIdx);
  for (std::size_t index = 0; index <= RIM; ++index)
  {
    drawList->PrimWriteVtx(fan[index], whitePixel, fanColors[index]);
  }
  for (std::size_t index = 0; index < RIM; ++index)
  {
    drawList->PrimWriteIdx(first);
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + 1 + index));
    drawList->PrimWriteIdx(
        static_cast<ImDrawIdx>(first + 1 + ((index + 1) % RIM)));
  }
  batchVertices -= static_cast<int>(RIM) + 1;
  batchIndices -= static_cast<int>(RIM) * 3;
  for (std::size_t index = 0; index < RIM; ++index)
  {
    const std::size_t next = (index + 1) % RIM;
    const std::array<ImVec2, 4> quad{fan[index + 1], edge[index], edge[next],
                                     fan[next + 1]};
    const std::array<ImU32, 4> quadColors{core, clear, clear, core};
    batchFan(quad, quadColors);
  }
}

namespace
{
/** Grid colours with alternate mowing stripes lit and darkened by `swing`. */
void tintPitch(const Stadium3D::PitchGrid& grid, float swing, float sunlit,
               std::vector<ImU32>& colors)
{
  for (int stripe = 0; stripe < grid.stripes; ++stripe)
  {
    const float stripeLight =
        (stripe % 2 == 0 ? 1.0F + swing : 1.0F - swing) * sunlit;
    for (int column = 0; column <= grid.columnsPerStripe; ++column)
    {
      for (int row = 0; row <= grid.rows; ++row)
      {
        const std::size_t index = grid.index(stripe, column, row);
        colors[index] = shadeColor(grid.colors[index], stripeLight);
      }
    }
  }
}

/** One cell of the grass, from the transformed vertices of this frame. */
void drawPitchCell(auto& state, const std::array<std::size_t, 4>& corner)
{
  std::array<ClipVertex, 4> vertices{};
  bool allInFront = true;
  for (std::size_t index = 0; index < 4; ++index)
  {
    vertices[index] = {.clip = state.pitchClip[corner[index]],
                       .color = state.pitchColors[corner[index]]};
    allInFront =
        allInFront && vertices[index].clip.w >= state.projection.nearPlane;
  }
  if (!allInFront)
  {
    // Rare: the cell crosses the near plane (low free camera).
    state.releaseBatch();
    std::array<Vec3, 4> world{};
    std::array<ImU32, 4> colors{};
    for (std::size_t index = 0; index < 4; ++index)
    {
      world[index] = state.geometry.pitch.points[corner[index]];
      colors[index] = vertices[index].color;
    }
    state.drawWorldPolygon(world, colors, false);
    return;
  }
  if (outsideClipVolume(vertices))
  {
    return;
  }
  std::array<ImVec2, 4> screen{};
  std::array<ImU32, 4> colors{};
  for (std::size_t index = 0; index < 4; ++index)
  {
    screen[index] = state.pitchScreen[corner[index]];
    colors[index] = vertices[index].color;
  }
  state.batchFan(screen, colors);
}
}  // namespace

void MatchRenderer3D::State::drawPitch()
{
  using G = Tuning::Grass;
  const Stadium3D::PitchGrid& grid = geometry.pitch;
  if (grid.points.empty())
  {
    return;
  }
  // Blades leaning away from the eye catch more light: the stripe pattern
  // follows the view along the mowing direction (across the pitch).
  const float flat =
      std::max(std::hypot(projection.forward.x, projection.forward.y), 1e-3F);
  const float across = projection.forward.y / flat;
  const float contrast =
      G::STRIPE_CONTRAST *
      (G::STRIPE_SIDE_SHARE + (1.0F - G::STRIPE_SIDE_SHARE) * std::abs(across));
  // Quantised, so the tinted colours are only rebuilt when it changes.
  if (const float swing =
          std::round(contrast * (across >= 0.0F ? 1.0F : -1.0F) * 500.0F) /
          500.0F;
      swing != pitchSwing || day != pitchDay ||
      pitchColors.size() != grid.colors.size())
  {
    pitchSwing = swing;
    pitchDay = day;
    pitchColors.resize(grid.colors.size());
    tintPitch(grid, swing, day ? Tuning::Day::GRASS_LIGHT : 1.0F, pitchColors);
  }
  pitchClip.resize(grid.points.size());
  pitchScreen.resize(grid.points.size());
  for (std::size_t index = 0; index < grid.points.size(); ++index)
  {
    pitchClip[index] = projection.toClip(grid.points[index]);
    if (pitchClip[index].w >= projection.nearPlane)
    {
      pitchScreen[index] = toImVec(projection.clipToScreen(pitchClip[index]));
    }
  }

  for (int stripe = 0; stripe < grid.stripes; ++stripe)
  {
    for (int column = 0; column < grid.columnsPerStripe; ++column)
    {
      for (int row = 0; row < grid.rows; ++row)
      {
        drawPitchCell(*this, {grid.index(stripe, column, row),
                              grid.index(stripe, column + 1, row),
                              grid.index(stripe, column + 1, row + 1),
                              grid.index(stripe, column, row + 1)});
      }
    }
  }
  releaseBatch();
}

namespace
{
/** The kit a player wears: team and outfield or keeper. */
const KitColors& shadowMarkerKit(const MatchKits& kits,
                                 const MatchRenderPlayer& player)
{
  if (player.isHomeTeam)
  {
    return player.isGoalkeeper ? kits.homeGoalkeeper : kits.home;
  }
  return player.isGoalkeeper ? kits.awayGoalkeeper : kits.away;
}

/** Far away, a soft disc in the shirt colour keeps the teams readable. */
void drawFarMarker(auto& state, const MatchRenderPlayer& player, Vec3 root,
                   float pixelHeight)
{
  state.releaseBatch();
  const KitColors& kit = shadowMarkerKit(state.kits, player);
  const float fade =
      std::clamp((Tuning::Player::MARKER_MAX_PIXELS - pixelHeight) /
                     (Tuning::Player::MARKER_MAX_PIXELS * 0.5F),
                 0.0F, 1.0F);
  const float radius = Tuning::Player::MARKER_RADIUS;
  // A shirt close to the grass colour would vanish: use the trim.
  const ImU32 marker = kitColorDistance(kit.shirt, Tuning::Grass::PITCH_COLOR) <
                               KIT_CLASH_DISTANCE
                           ? kit.trim
                           : kit.shirt;
  state.drawGroundEllipse(
      root, {.x = radius, .y = 0.0F, .z = 0.0F},
      {.x = 0.0F, .y = radius, .z = 0.0F},
      withAlpha(marker,
                static_cast<std::uint8_t>(
                    static_cast<float>(Tuning::Player::MARKER_ALPHA) * fade)));
}

/** The single shadow the sun casts. */
void drawSunShadow(auto& state, Vec3 root, Vec3 sunAway, float bladeLength)
{
  using Sh = Tuning::Shadow;
  const Vec3 across{.x = -sunAway.y, .y = sunAway.x, .z = 0.0F};
  state.drawSoftEllipse(root + sunAway * (bladeLength * 0.45F),
                        sunAway * ((bladeLength * 0.55F) + Sh::PENUMBRA),
                        across * (Sh::BLADE_HALF_WIDTH + Sh::PENUMBRA),
                        IM_COL32(0, 0, 0, Sh::SUN_ALPHA));
}

/**
 * Each mast throws a blade as long as its geometry dictates, darker for the
 * nearer (brighter) lamps. Up close the blades fade so the four of them never
 * read as a hard "X" under the boots.
 */
void drawMastShadows(auto& state, const std::array<Vec3, 4>& lights, Vec3 root,
                     float standing, float pixelHeight)
{
  using F = Tuning::Floodlight;
  using Sh = Tuning::Shadow;
  const float close =
      std::clamp((pixelHeight - Sh::CLOSE_FADE_START_PIXELS) /
                     (Sh::CLOSE_FADE_FULL_PIXELS - Sh::CLOSE_FADE_START_PIXELS),
                 0.0F, 1.0F);
  const float closeShare = 1.0F - ((1.0F - Sh::CLOSE_SHARE) * close);
  std::array<float, 4> weight{};
  float weightSum = 0.0F;
  for (std::size_t index = 0; index < lights.size(); ++index)
  {
    const Vec3 offset = root - lights[index];
    weight[index] = 1.0F / std::max(RenderMath::dot(offset, offset), 1.0F);
    weightSum += weight[index];
  }
  for (std::size_t index = 0; index < lights.size(); ++index)
  {
    Vec3 away = root - lights[index];
    const float reach = std::hypot(away.x, away.y);
    away = RenderMath::normalize(away);
    const Vec3 across{.x = -away.y, .y = away.x, .z = 0.0F};
    const float bladeLength = std::clamp(standing * reach / F::MAST_HEIGHT,
                                         Sh::MIN_BLADE, Sh::MAX_BLADE);
    const float share = std::clamp(
        weight[index] / weightSum * static_cast<float>(lights.size()),
        Sh::MIN_LAMP_SHARE, Sh::MAX_LAMP_SHARE);
    const auto darkness = static_cast<std::uint8_t>(
        static_cast<float>(Sh::BLADE_ALPHA) * share * closeShare);
    state.drawSoftEllipse(root + away * (bladeLength * 0.45F),
                          away * ((bladeLength * 0.55F) + Sh::PENUMBRA),
                          across * (Sh::BLADE_HALF_WIDTH + Sh::PENUMBRA),
                          IM_COL32(0, 0, 0, darkness));
  }
}

/** Whether a footballer in front of a spot on the grass hides it. */
bool hiddenByPlayer(const auto& state, const ScreenPoint& spot)
{
  return std::ranges::any_of(
      state.playersOnScreen,
      [&](const PlayerOnScreen& entry)
      {
        if (entry.feetDepth <= 0.0F || entry.feetDepth >= spot.depth)
        {
          return false;
        }
        const float halfWidth = Tuning::Shadow::RING_BODY_HALF_WIDTH *
                                state.projection.focalPixels / entry.feetDepth;
        return std::abs(spot.x - entry.feet.x) < halfWidth &&
               spot.y > entry.headTop.y && spot.y < entry.feet.y;
      });
}

/**
 * The pulsing ring under the player with the ball, if it is all in view. Over
 * a finished picture (the figures are already there) it stops where a body
 * stands in front of it.
 */
void drawPossessionRing(auto& state, Vec3 root, bool overPicture)
{
  using Sh = Tuning::Shadow;
  state.releaseBatch();
  const float radius =
      Sh::RING_RADIUS *
      (1.0F + (state.reducedMotion
                   ? 0.0F
                   : Sh::RING_PULSE * std::sin(state.elapsedSeconds *
                                               Sh::RING_PULSE_SPEED)));
  std::array<ScreenPoint, Sh::RING_SEGMENTS> places{};
  std::array<ImVec2, Sh::RING_SEGMENTS> ring{};
  for (std::size_t index = 0; index < ring.size(); ++index)
  {
    const float angle =
        TWO_PI * static_cast<float>(index) / static_cast<float>(ring.size());
    if (!state.projection.project(root + Vec3{.x = std::cos(angle) * radius,
                                              .y = std::sin(angle) * radius,
                                              .z = 0.0F},
                                  places[index]))
    {
      return;
    }
    ring[index] = toImVec(places[index]);
  }
  const float thickness = Sh::RING_THICKNESS * ImGui::GetStyle().FontScaleDpi;
  if (!overPicture)
  {
    state.drawList->AddPolyline(ring.data(), static_cast<int>(ring.size()),
                                Sh::RING_COLOR, ImDrawFlags_Closed, thickness);
    return;
  }
  for (std::size_t index = 0; index < ring.size(); ++index)
  {
    const std::size_t next = (index + 1U) % ring.size();
    if (!hiddenByPlayer(state, places[index]) &&
        !hiddenByPlayer(state, places[next]))
    {
      state.drawList->AddLine(ring[index], ring[next], Sh::RING_COLOR,
                              thickness);
    }
  }
}

/** Where a player's place on the grass is seen; false when it is not. */
bool playerOnGrass(const auto& state, const MatchRenderPlayer& player,
                   float alpha, Vec3& root, float& pixelHeight)
{
  if (player.hidden)
  {
    return false;
  }
  root = state.worldOf(lerpRenderPosition(player.previousPosition,
                                          player.currentPosition, alpha));
  ScreenPoint screen;
  if (!state.projection.project(root, screen))
  {
    return false;
  }
  pixelHeight =
      playerHeightMetres(player) * state.projection.focalPixels / screen.depth;
  return true;
}
}  // namespace

void MatchRenderer3D::State::drawPlayerCues(const MatchRenderSnapshot& snapshot,
                                            float alpha)
{
  if (hideFigures)
  {
    return;
  }
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    Vec3 root;
    float pixelHeight = 0.0F;
    if (!playerOnGrass(*this, player, alpha, root, pixelHeight))
    {
      continue;
    }
    if (pixelHeight < Tuning::Player::MARKER_MAX_PIXELS)
    {
      drawFarMarker(*this, player, root, pixelHeight);
    }
    if (player.possessesBall)
    {
      drawPossessionRing(*this, root, true);
    }
  }
}

void MatchRenderer3D::State::drawShadows(const MatchRenderSnapshot& snapshot,
                                         float alpha)
{
  // Four floodlight towers cast four faint blades per player plus a darker
  // contact shadow: the classic night-match look. By day the sun casts one.
  using F = Tuning::Floodlight;
  using Sh = Tuning::Shadow;
  const std::array<Vec3, 4> lights{
      Vec3{.x = -F::CORNER_OFFSET_X, .y = -F::CORNER_OFFSET_Y, .z = 0.0F},
      Vec3{.x = LENGTH + F::CORNER_OFFSET_X,
           .y = -F::CORNER_OFFSET_Y,
           .z = 0.0F},
      Vec3{
          .x = -F::CORNER_OFFSET_X, .y = WIDTH + F::CORNER_OFFSET_Y, .z = 0.0F},
      Vec3{.x = LENGTH + F::CORNER_OFFSET_X,
           .y = WIDTH + F::CORNER_OFFSET_Y,
           .z = 0.0F}};
  const Vec3 sunAway = RenderMath::normalize(
      {.x = -light.direction.x, .y = -light.direction.y, .z = 0.0F});
  const float sunLength = Sh::SUN_LENGTH_SHARE *
                          std::hypot(light.direction.x, light.direction.y) /
                          std::max(light.direction.z, 0.2F);
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if (hideFigures)
    {
      break;
    }
    Vec3 root;
    float pixelHeight = 0.0F;
    if (!playerOnGrass(*this, player, alpha, root, pixelHeight))
    {
      continue;
    }
    // Far away, a soft disc in the shirt colour keeps the teams readable.
    if (pixelHeight < Tuning::Player::MARKER_MAX_PIXELS)
    {
      drawFarMarker(*this, player, root, pixelHeight);
    }
    const float standing = playerHeightMetres(player);
    if (!day)
    {
      drawMastShadows(*this, lights, root, standing, pixelHeight);
    }
    else if (!geometry.inStandShadow(root))
    {
      // In a stand's shadow only the contact shadow remains.
      drawSunShadow(*this, root, sunAway, standing * sunLength);
    }
    drawSoftEllipse(root, {.x = Sh::CONTACT_RADIUS, .y = 0.0F, .z = 0.0F},
                    {.x = 0.0F, .y = Sh::CONTACT_RADIUS, .z = 0.0F},
                    Sh::CONTACT_COLOR);
    if (player.possessesBall)
    {
      drawPossessionRing(*this, root, false);
    }
  }

  // A ball held in the hands sits in the holder's own shadow.
  if ((heldBy != nullptr) || snapshot.ball.outOfSight)
  {
    releaseBatch();
    return;
  }
  const PitchPoint ball = lerpRenderPosition(
      snapshot.ball.previousPosition, snapshot.ball.currentPosition, alpha);
  const float height = ballHeightMetres(snapshot.ball, alpha);
  const float radius = Tuning::Ball::SHADOW_RADIUS *
                       (1.0F + height * Tuning::Ball::SHADOW_GROWTH);
  const auto shadowAlpha = static_cast<std::uint8_t>(
      110.0F / (1.0F + height * Tuning::Ball::SHADOW_FADE));
  // By day the lifted ball's shadow slides away from the sun.
  const Vec3 slide = day ? sunAway * (height * sunLength) : Vec3{};
  drawSoftEllipse(worldOf(ball) + slide, {.x = radius, .y = 0.0F, .z = 0.0F},
                  {.x = 0.0F, .y = radius, .z = 0.0F},
                  IM_COL32(0, 0, 0, shadowAlpha));
  releaseBatch();
}

void MatchRenderer3D::State::reserveBatch(int vertices, int indices)
{
  if (vertices <= batchVertices && indices <= batchIndices)
  {
    return;
  }
  releaseBatch();
  // Chunks stay far below the 16-bit index limit of one reservation.
  batchVertices = std::max(vertices, BATCH_CHUNK_VERTICES);
  batchIndices = std::max(indices, BATCH_CHUNK_VERTICES * 3 / 2);
  drawList->PrimReserve(batchIndices, batchVertices);
}

void MatchRenderer3D::State::releaseBatch()
{
  if (batchVertices > 0 || batchIndices > 0)
  {
    drawList->PrimUnreserve(batchIndices, batchVertices);
  }
  batchVertices = 0;
  batchIndices = 0;
}

void MatchRenderer3D::State::batchFan(std::span<const ImVec2> screen,
                                      std::span<const ImU32> colors)
{
  const auto count = static_cast<int>(screen.size());
  reserveBatch(count, (count - 2) * 3);
  const auto first = static_cast<ImDrawIdx>(drawList->_VtxCurrentIdx);
  for (int index = 0; index < count; ++index)
  {
    drawList->PrimWriteVtx(screen[static_cast<std::size_t>(index)], whitePixel,
                           colors[static_cast<std::size_t>(index)]);
  }
  for (int index = 2; index < count; ++index)
  {
    drawList->PrimWriteIdx(first);
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + index - 1));
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + index));
  }
  batchVertices -= count;
  batchIndices -= (count - 2) * 3;
}

void MatchRenderer3D::State::batchQuad(ImVec2 bottomLeft, ImVec2 bottomRight,
                                       ImVec2 topRight, ImVec2 topLeft,
                                       ImU32 bottom, ImU32 top)
{
  const std::array<ImVec2, 4> quad{bottomLeft, bottomRight, topRight, topLeft};
  const std::array<ImU32, 4> colors{bottom, bottom, top, top};
  batchFan(quad, colors);
}

void MatchRenderer3D::State::updateCrowdMotion()
{
  using C = Tuning::Crowd;
  // One small table per frame; every spectator reads its phase from it.
  for (std::size_t phase = 0; phase < Stadium3D::CROWD_PHASES; ++phase)
  {
    const float offset = TWO_PI * static_cast<float>(phase) /
                         static_cast<float>(Stadium3D::CROWD_PHASES);
    const float rate =
        0.75F + (0.5F * static_cast<float>((phase * 7U) % 16U) / 16.0F);
    crowdSway[phase] =
        reducedMotion
            ? 0.0F
            : C::SWAY *
                  std::sin((elapsedSeconds * C::SWAY_SPEED * rate) + offset);
    // Everyone half rises out of the seat while a shot is on its way.
    crowdRise[phase] =
        reducedMotion
            ? 0.0F
            : C::RISE * crowdTension *
                  (0.7F +
                   0.3F * static_cast<float>((phase * 5U) % 16U) / 16.0F);
    crowdHop[phase] =
        reducedMotion ? 0.0F
                      : C::HOP * crowdCelebration *
                            std::abs(std::sin((elapsedSeconds * C::HOP_SPEED *
                                               (0.85F + 0.3F * rate)) +
                                              (offset * 3.0F)));
  }
  cheeringMask = std::byte{0};
  if (goal.active && crowdCelebration > 0.0F)
  {
    cheeringMask = goal.byHome ? Stadium3D::CrowdFlags::CHEERS_HOME
                               : Stadium3D::CrowdFlags::CHEERS_AWAY;
  }
}

namespace
{
/** True when a whole tier, heads and flags included, is out of view. */
bool crowdTierHidden(const RenderMath::Projection& projection,
                     const Stadium3D::Face& face)
{
  using C = Tuning::Crowd;
  std::array<ClipVertex, 8> bounds{};
  bool anyInFront = false;
  for (std::size_t corner = 0; corner < 4; ++corner)
  {
    bounds[corner].clip = projection.toClip(face.corners[corner]);
    bounds[corner + 4].clip = projection.toClip(
        face.corners[corner] + UP * (C::DOT_HEIGHT + C::POLE_HEIGHT));
    anyInFront = anyInFront || bounds[corner].clip.w >= projection.nearPlane ||
                 bounds[corner + 4].clip.w >= projection.nearPlane;
  }
  bool allInFront = true;
  for (const ClipVertex& vertex : bounds)
  {
    allInFront = allInFront && vertex.clip.w >= projection.nearPlane;
  }
  return !anyInFront || (allInFront && outsideClipVolume(bounds));
}

/** What the spectators of one tier share. */
struct CrowdTierView
{
  float upX = 0.0F;
  float upY = 0.0F;
  float acrossX = 0.0F;
  float acrossY = 0.0F;
  float left = 0.0F;
  float right = 0.0F;
  float top = 0.0F;
  float bottom = 0.0F;
  float halfDotFocal = 0.0F;
  bool cheering = false;
};

/** One seated spectator's frame on screen. */
struct SeatFrame
{
  float x = 0.0F;
  float y = 0.0F;
  float acrossX = 0.0F;
  float acrossY = 0.0F;
  float dx = 0.0F;
  float dy = 0.0F;

  [[nodiscard]] ImVec2 at(float across, float up) const
  {
    return ImVec2{x + (acrossX * across) + (dx * up),
                  y + (acrossY * across) + (dy * up)};
  }
};

/** Far: one quad up the tier in the members' average colour. */
void drawFarClump(auto& state, const CrowdTierView& view,
                  const Stadium3D::CrowdClump& clump, const Vec4& clumpClip,
                  float clumpInverse)
{
  using C = Tuning::Crowd;
  const RenderMath::Projection& projection = state.projection;
  const float halfWidth =
      clump.halfWidth * projection.focalPixels * clumpInverse;
  if (halfWidth * 2.0F < C::MIN_CLUMP_PIXELS)
  {
    return;
  }
  const Vec4 topClip = projection.toClip(clump.top);
  if (topClip.w < projection.nearPlane)
  {
    return;
  }
  ScreenPoint base = projection.clipToScreen(clumpClip);
  ScreenPoint upper = projection.clipToScreen(topClip);
  const float topHalf = clump.halfWidth * projection.focalPixels / topClip.w;
  if (std::max(base.x, upper.x) + halfWidth < view.left ||
      std::min(base.x, upper.x) - halfWidth > view.right ||
      std::min(base.y, upper.y) > view.bottom ||
      std::max(base.y, upper.y) < view.top)
  {
    return;
  }
  const bool hopping =
      view.cheering && (clump.flags & state.cheeringMask) != std::byte{0};
  const float hop = (state.crowdRise[clump.phase] +
                     (hopping ? state.crowdHop[clump.phase] : 0.0F)) *
                    C::DOT_HEIGHT * clumpInverse;
  upper.x += view.upX * hop;
  upper.y += view.upY * hop;
  state.batchQuad({base.x - halfWidth, base.y}, {base.x + halfWidth, base.y},
                  {upper.x + topHalf, upper.y}, {upper.x - topHalf, upper.y},
                  shadeColor256(clump.color, 218U), clump.color);
}

/** The clump's own bounds: most of a stand is off screen. */
bool clumpOffScreen(const RenderMath::Projection& projection,
                    const CrowdTierView& view,
                    const Stadium3D::CrowdClump& clump, const Vec4& clumpClip,
                    float clumpInverse)
{
  using C = Tuning::Crowd;
  const ScreenPoint base = projection.clipToScreen(clumpClip);
  const float reach =
      (clump.halfWidth + C::DOT_WIDTH) * projection.focalPixels * clumpInverse;
  const float rise = (C::DOT_HEIGHT * 2.0F +
                      C::ROW_DEPTH * static_cast<float>(C::CLUMP_ROWS)) *
                     projection.focalPixels * clumpInverse;
  return base.x + reach < view.left || base.x - reach > view.right ||
         base.y - rise > view.bottom || base.y + rise < view.top;
}

/** Head-and-shoulders outline: reads as a person, not a block. */
void drawSpectatorOutline(auto& state, const SeatFrame& seat, float halfWidth,
                          ImU32 body, ImU32 head)
{
  using C = Tuning::Crowd;
  const float headHalf = halfWidth * C::HEAD_WIDTH_SHARE;
  const std::array<ImVec2, 6> outline{
      seat.at(-halfWidth, 0.0F),         seat.at(halfWidth, 0.0F),
      seat.at(halfWidth, C::BODY_SHARE), seat.at(headHalf, 1.0F),
      seat.at(-headHalf, 1.0F),          seat.at(-halfWidth, C::BODY_SHARE)};
  const std::array<ImU32, 6> colors{shadeColor256(body, 184U),
                                    shadeColor256(body, 184U),
                                    body,
                                    head,
                                    head,
                                    body};
  state.batchFan(outline, colors);
}

/** A supporter's scarf stretched between the raised hands. */
void drawSpectatorScarf(auto& state, const SeatFrame& seat,
                        const KitColors& kit, float halfWidth, float reach)
{
  using C = Tuning::Crowd;
  const float scarfHalf = halfWidth * C::SCARF_WIDTH_SHARE * 0.5F;
  const float scarfBottom = reach - C::SCARF_HEIGHT_SHARE;
  for (const float sideSign : {-1.0F, 1.0F})
  {
    const ImU32 color = sideSign < 0.0F ? kit.shirt : kit.trim;
    state.batchQuad(seat.at(0.0F, scarfBottom),
                    seat.at(sideSign * scarfHalf, scarfBottom),
                    seat.at(sideSign * scarfHalf, reach), seat.at(0.0F, reach),
                    shadeColor(color, 0.85F), color);
  }
}

/** Arms thrown up over the head, hands in skin colour. */
void drawRaisedArms(auto& state, const SeatFrame& seat,
                    const Stadium3D::CrowdDot& dot, float halfWidth, ImU32 body,
                    ImU32 head)
{
  using C = Tuning::Crowd;
  namespace Flags = Stadium3D::CrowdFlags;
  const float shoulder = C::BODY_SHARE;
  const float narrow = halfWidth * C::SHOULDER_SHARE;
  const float armHalf = halfWidth * C::ARM_WIDTH_SHARE;
  const float reach = 1.0F + C::ARM_REACH;
  for (const float sideSign : {-1.0F, 1.0F})
  {
    const float from = sideSign * narrow;
    const float to = sideSign * halfWidth * 1.15F;
    state.batchQuad(
        seat.at(from - armHalf, shoulder), seat.at(from + armHalf, shoulder),
        seat.at(to + armHalf, reach), seat.at(to - armHalf, reach), body, head);
  }
  if ((dot.flags & Flags::SCARF) != std::byte{0})
  {
    const KitColors& kit = (dot.flags & Flags::AWAY_FAN) != std::byte{0}
                               ? state.kits.away
                               : state.kits.home;
    drawSpectatorScarf(state, seat, kit, halfWidth, reach);
  }
}

void drawSpectatorHead(auto& state, const SeatFrame& seat, float halfWidth,
                       float shoulder, ImU32 head)
{
  using C = Tuning::Crowd;
  const float headRadius = (1.0F - shoulder - C::NECK_GAP) * 0.5F;
  const float headMiddle = 1.0F - headRadius;
  const float headHalf = halfWidth * C::HEAD_WIDTH_SHARE;
  std::array<ImVec2, HEAD_SIDES> outline{};
  std::array<ImU32, HEAD_SIDES> headColors{};
  for (std::size_t corner = 0; corner < HEAD_SIDES; ++corner)
  {
    outline[corner] =
        seat.at(headHalf * HEAD_SHAPE[corner][0],
                headMiddle + (headRadius * HEAD_SHAPE[corner][1]));
    headColors[corner] =
        HEAD_SHAPE[corner][1] < 0.0F ? shadeColor256(head, 210U) : head;
  }
  state.batchFan(outline, headColors);
}

/** A near spectator, its colours faded towards the clump's by `detail`. */
void drawSpectator(auto& state, const CrowdTierView& view,
                   const Stadium3D::CrowdClump& clump,
                   const Stadium3D::CrowdDot& dot, std::uint32_t detail)
{
  using C = Tuning::Crowd;
  const RenderMath::Projection& projection = state.projection;
  const Vec4 clip = projection.toClip(dot.base);
  if (clip.w < projection.nearPlane)
  {
    return;
  }
  ScreenPoint base = projection.clipToScreen(clip);
  const float inverseDepth = 1.0F / clip.w;
  const float halfWidth = view.halfDotFocal * inverseDepth;
  const float dx = view.upX * C::DOT_HEIGHT * inverseDepth;
  const float dy = view.upY * C::DOT_HEIGHT * inverseDepth;
  if (base.x + halfWidth < view.left || base.x - halfWidth > view.right ||
      base.y + dy > view.bottom || base.y < view.top)
  {
    return;
  }
  const bool celebrating =
      view.cheering && (dot.flags & state.cheeringMask) != std::byte{0};
  const float lift = state.crowdSway[dot.phase] + state.crowdRise[dot.phase] +
                     (celebrating ? state.crowdHop[dot.phase] : 0.0F);
  base.x += dx * lift;
  base.y += dy * lift;
  const ImU32 body =
      detail < 256U ? mixColor256(clump.color, dot.body, detail) : dot.body;
  const ImU32 head =
      detail < 256U ? mixColor256(clump.color, dot.head, detail) : dot.head;
  const SeatFrame seat{.x = base.x,
                       .y = base.y,
                       .acrossX = view.acrossX,
                       .acrossY = view.acrossY,
                       .dx = dx,
                       .dy = dy};
  if (halfWidth * 2.0F < C::HEAD_DETAIL_PIXELS)
  {
    drawSpectatorOutline(state, seat, halfWidth, body, head);
    return;
  }
  // A seated silhouette: torso with sloping shoulders and a round head.
  const float shoulder = C::BODY_SHARE;
  const float shoulderLow = shoulder - C::SHOULDER_DROP;
  const float narrow = halfWidth * C::SHOULDER_SHARE;
  const ImU32 lower = shadeColor256(body, 184U);
  const std::array<ImVec2, 6> torso{
      seat.at(-halfWidth, 0.0F),       seat.at(halfWidth, 0.0F),
      seat.at(halfWidth, shoulderLow), seat.at(narrow, shoulder),
      seat.at(-narrow, shoulder),      seat.at(-halfWidth, shoulderLow)};
  const std::array<ImU32, 6> torsoColors{lower, lower, body, body, body, body};
  state.batchFan(torso, torsoColors);
  if (celebrating)
  {
    drawRaisedArms(state, seat, dot, halfWidth, body, head);
  }
  drawSpectatorHead(state, seat, halfWidth, shoulder, head);
}
}  // namespace

void MatchRenderer3D::State::drawCrowd(const Stadium3D::Face& face)
{
  using C = Tuning::Crowd;
  if (face.clumpEnd <= face.clumpBegin || crowdTierHidden(projection, face))
  {
    return;
  }
  const Vec3 centre = (face.corners[0] + face.corners[2]) * 0.5F;
  ScreenPoint centreScreen;
  ScreenPoint aboveScreen;
  if (!projection.project(centre, centreScreen) ||
      !projection.project(centre + UP, aboveScreen))
  {
    return;
  }
  // Screen-space "up" per metre at the face centre, rescaled per depth.
  const float upX = (aboveScreen.x - centreScreen.x) * centreScreen.depth;
  const float upY = (aboveScreen.y - centreScreen.y) * centreScreen.depth;
  const float upLength = std::max(std::hypot(upX, upY), 1e-3F);
  // Screen "across" is perpendicular to up, so tilted views stay upright.
  const CrowdTierView view{
      .upX = upX,
      .upY = upY,
      .acrossX = -upY / upLength,
      .acrossY = upX / upLength,
      .left = projection.rect.x,
      .right = projection.rect.x + projection.rect.width,
      .top = projection.rect.y,
      .bottom = projection.rect.y + projection.rect.height,
      .halfDotFocal = C::DOT_WIDTH * 0.5F * projection.focalPixels,
      .cheering = cheeringMask != std::byte{0}};
  const float seatFocal = C::SEAT_SPACING * projection.focalPixels;

  for (std::uint32_t clumpIndex = face.clumpBegin; clumpIndex < face.clumpEnd;
       ++clumpIndex)
  {
    const Stadium3D::CrowdClump& clump = geometry.clumps[clumpIndex];
    const Vec4 clumpClip = projection.toClip(clump.base);
    if (clumpClip.w < projection.nearPlane)
    {
      continue;
    }
    const float clumpInverse = 1.0F / clumpClip.w;
    const float seatPixels = seatFocal * clumpInverse;
    if (seatPixels < C::CLUMP_PIXELS)
    {
      drawFarClump(*this, view, clump, clumpClip, clumpInverse);
      continue;
    }
    if (clumpOffScreen(projection, view, clump, clumpClip, clumpInverse))
    {
      continue;
    }
    // Near: individual spectators whose colours fade towards the clump
    // average while they are still small (cheap mip-mapping).
    const auto detail = static_cast<std::uint32_t>(
        256.0F * std::clamp((seatPixels - C::CLUMP_PIXELS) /
                                (C::FULL_DETAIL_PIXELS - C::CLUMP_PIXELS),
                            0.0F, 1.0F));
    for (std::uint32_t index = clump.dotBegin; index < clump.dotEnd; ++index)
    {
      drawSpectator(*this, view, clump, geometry.crowd[index], detail);
    }
  }
  drawCrowdFlags(face, upX, upY);
  releaseBatch();
}

void MatchRenderer3D::State::drawCrowdFlags(const Stadium3D::Face& face,
                                            float upX, float upY)
{
  using C = Tuning::Crowd;
  const bool cheering = cheeringMask != std::byte{0};
  for (std::uint32_t index = face.flagBegin; index < face.flagEnd; ++index)
  {
    const Stadium3D::CrowdFlag& flag = geometry.flags[index];
    const Vec4 clip = projection.toClip(flag.base);
    if (clip.w < projection.nearPlane)
    {
      continue;
    }
    const float inverseDepth = 1.0F / clip.w;
    if (C::FLAG_HEIGHT * projection.focalPixels * inverseDepth <
        C::FLAG_MIN_PIXELS)
    {
      continue;
    }
    const bool celebrating =
        cheering && (flag.flags & cheeringMask) != std::byte{0};
    const float energy = celebrating ? 1.0F + crowdCelebration : 1.0F;
    const float lift =
        celebrating ? crowdHop[flag.phase] * C::DOT_HEIGHT : 0.0F;
    const float wavePhase =
        reducedMotion ? static_cast<float>(flag.phase)
                      : (elapsedSeconds * C::FLAG_WAVE_SPEED * energy) +
                            static_cast<float>(flag.phase);
    const Vec3 poleBottom = flag.base + UP * lift;
    const Vec3 poleTop = poleBottom + UP * C::POLE_HEIGHT;
    // Two cloth panels (one per colour) rippling away from the pole.
    std::array<Vec3, 6> cloth{};
    for (std::size_t column = 0; column < 3; ++column)
    {
      const float share = static_cast<float>(column) * 0.5F;
      const float wave =
          C::FLAG_WAVE * energy * share * std::sin(wavePhase + (share * 2.8F));
      const Vec3 edge =
          poleTop + flag.along * (C::FLAG_LENGTH * share) + UP * wave;
      cloth[column] = edge;
      cloth[column + 3] = edge - UP * C::FLAG_HEIGHT;
    }
    std::array<ImVec2, 6> screen{};
    bool visible = true;
    for (std::size_t corner = 0; corner < cloth.size(); ++corner)
    {
      ScreenPoint projected;
      visible = projection.project(cloth[corner], projected);
      if (!visible)
      {
        break;
      }
      screen[corner] = toImVec(projected);
    }
    ScreenPoint bottomScreen;
    if (!visible || !projection.project(poleBottom, bottomScreen))
    {
      continue;
    }
    const float poleHalf = std::max(
        0.5F, C::DOT_WIDTH * 0.08F * projection.focalPixels * inverseDepth);
    const float normal = std::max(std::hypot(upX, upY), 1e-3F);
    const float offsetX = -upY / normal * poleHalf;
    const float offsetY = upX / normal * poleHalf;
    batchQuad({bottomScreen.x - offsetX, bottomScreen.y - offsetY},
              {bottomScreen.x + offsetX, bottomScreen.y + offsetY},
              {screen[0].x + offsetX, screen[0].y + offsetY},
              {screen[0].x - offsetX, screen[0].y - offsetY}, C::POLE_COLOR,
              C::POLE_COLOR);
    for (std::size_t panel = 0; panel < 2; ++panel)
    {
      const ImU32 color = panel == 0 ? flag.primary : flag.secondary;
      batchQuad(screen[panel + 3], screen[panel + 4], screen[panel + 1],
                screen[panel], shadeColor(color, 0.82F), color);
    }
  }
}

namespace
{
void drawFloodGlow(ImDrawList& drawList,
                   const RenderMath::Projection& projection,
                   const Stadium3D::Face& face)
{
  const Vec3 centre = (face.corners[0] + face.corners[2]) * 0.5F;
  ScreenPoint glow;
  if (!projection.project(centre, glow))
  {
    return;
  }
  const float radius =
      Tuning::Floodlight::GLOW_RADIUS * projection.focalPixels / glow.depth;
  drawList.AddCircleFilled(toImVec(glow), radius, withAlpha(face.glow, 34));
  drawList.AddCircleFilled(toImVec(glow), radius * 0.55F,
                           withAlpha(face.glow, 70));
  drawList.AddCircleFilled(toImVec(glow), radius * 0.25F,
                           withAlpha(face.glow, 200));
}
}  // namespace

void MatchRenderer3D::State::drawStadium()
{
  using S = Tuning::Stands;
  using enum Stadium3D::Side;
  const Vec3 eye = projection.eye;
  const bool belowRoofs = eye.z < Tuning::Camera::STAND_CLEAR_HEIGHT;
  sectionOrder.clear();
  for (std::uint32_t index = 0;
       index < static_cast<std::uint32_t>(geometry.sections.size()); ++index)
  {
    const Stadium3D::Section& section = geometry.sections[index];
    // A stand the eye sits in (or behind, below roof level) is never drawn:
    // real broadcasts do not show the gantry's own stand either. High
    // cameras look over the roofs and draw every stand.
    if (belowRoofs &&
        ((section.side == SOUTH && eye.y < -S::SIDE_FRONT) ||
         (section.side == NORTH && eye.y > WIDTH + S::SIDE_FRONT) ||
         (section.side == WEST && eye.x < -S::END_FRONT) ||
         (section.side == EAST && eye.x > LENGTH + S::END_FRONT)))
    {
      continue;
    }
    sectionOrder.emplace_back(projection.depth(section.centre), index);
  }
  std::ranges::sort(sectionOrder, [](const auto& a, const auto& b)
                    { return a.first > b.first; });

  for (const auto& [depth, sectionIndex] : sectionOrder)
  {
    const Stadium3D::Section& section = geometry.sections[sectionIndex];
    for (std::uint32_t faceIndex = section.faceBegin;
         faceIndex < section.faceEnd; ++faceIndex)
    {
      const Stadium3D::Face& face = geometry.faces[faceIndex];
      if (RenderMath::dot(face.normal, eye - face.corners[0]) <= 0.0F)
      {
        continue;
      }
      drawWorldPolygon(face.corners, face.colors, false);
      drawCrowd(face);
      // Floodlights are off by day.
      if (face.glow != 0 && !day)
      {
        drawFloodGlow(*drawList, projection, face);
      }
    }
  }
}

void MatchRenderer3D::State::addPolygon(std::span<const ScreenPoint> screen,
                                        ImU32 color, float objectDepth,
                                        float localDepth)
{
  Primitive primitive;
  primitive.firstPoint = static_cast<std::uint32_t>(points.size());
  primitive.pointCount = static_cast<std::uint16_t>(screen.size());
  primitive.color = color;
  for (const ScreenPoint& point : screen)
  {
    points.push_back(toImVec(point));
  }
  if (const std::span<ImVec2> written(points.data() + primitive.firstPoint,
                                      screen.size());
      signedArea(written) < 0.0F)
  {
    std::ranges::reverse(written);
  }
  keys.push_back({.objectDepth = objectDepth,
                  .localDepth = localDepth,
                  .primitive = static_cast<std::uint32_t>(primitives.size())});
  primitives.push_back(primitive);
}

void MatchRenderer3D::State::addLine(Vec3 from, Vec3 to, ImU32 color,
                                     float thickness, float objectDepth)
{
  ScreenPoint a;
  ScreenPoint b;
  if (!projection.project(from, a) || !projection.project(to, b))
  {
    return;
  }
  Primitive primitive;
  primitive.firstPoint = static_cast<std::uint32_t>(points.size());
  primitive.pointCount = 2;
  primitive.kind = PrimitiveKind::LINE;
  primitive.color = color;
  primitive.size = std::max(
      1.0F, thickness * projection.focalPixels * 2.0F / (a.depth + b.depth));
  points.push_back(toImVec(a));
  points.push_back(toImVec(b));
  keys.push_back({.objectDepth = objectDepth,
                  .localDepth = (a.depth + b.depth) * 0.5F,
                  .primitive = static_cast<std::uint32_t>(primitives.size())});
  primitives.push_back(primitive);
}

void MatchRenderer3D::State::addBox(const std::array<Vec3, 8>& corners,
                                    ImU32 color, float objectDepth)
{
  std::array<ScreenPoint, 8> screen{};
  for (std::size_t index = 0; index < corners.size(); ++index)
  {
    if (!projection.project(corners[index], screen[index]))
    {
      return;
    }
  }
  for (const auto& face : Stadium3D::BOX_FACES)
  {
    const Vec3& v0 = corners[face[0]];
    const Vec3 normal = RenderMath::cross(corners[face[2]] - v0,
                                          corners[face[3]] - corners[face[1]]);
    if (RenderMath::dot(normal, projection.eye - v0) <= 0.0F)
    {
      continue;
    }
    const std::array<ScreenPoint, 4> quad{screen[face[0]], screen[face[1]],
                                          screen[face[2]], screen[face[3]]};
    const float localDepth =
        (quad[0].depth + quad[1].depth + quad[2].depth + quad[3].depth) * 0.25F;
    addPolygon(
        quad, shadeColor(color, lighting(RenderMath::normalize(normal), light)),
        objectDepth, localDepth);
  }
}

void MatchRenderer3D::State::addPrism(std::span<const Vec3> bottom,
                                      std::span<const Vec3> top, ImU32 color,
                                      float objectDepth, bool capBottom,
                                      bool capTop)
{
  constexpr std::size_t MAX_SIDES = 8;
  const std::size_t sides = std::min({bottom.size(), top.size(), MAX_SIDES});
  if (sides < 3)
  {
    return;
  }
  std::array<ScreenPoint, MAX_SIDES> low{};
  std::array<ScreenPoint, MAX_SIDES> high{};
  Vec3 lowCentre;
  Vec3 highCentre;
  for (std::size_t index = 0; index < sides; ++index)
  {
    if (!projection.project(bottom[index], low[index]) ||
        !projection.project(top[index], high[index]))
    {
      return;
    }
    lowCentre = lowCentre + bottom[index];
    highCentre = highCentre + top[index];
  }
  const float inverse = 1.0F / static_cast<float>(sides);
  lowCentre = lowCentre * inverse;
  highCentre = highCentre * inverse;
  const Vec3 axisCentre = (lowCentre + highCentre) * 0.5F;
  for (std::size_t index = 0; index < sides; ++index)
  {
    const std::size_t next = (index + 1) % sides;
    const Vec3 faceCentre =
        (bottom[index] + bottom[next] + top[index] + top[next]) * 0.25F;
    Vec3 normal = RenderMath::cross(bottom[next] - bottom[index],
                                    top[index] - bottom[index]);
    if (RenderMath::dot(normal, faceCentre - axisCentre) < 0.0F)
    {
      normal = normal * -1.0F;
    }
    if (RenderMath::dot(normal, projection.eye - faceCentre) <= 0.0F)
    {
      continue;
    }
    const std::array<ScreenPoint, 4> quad{low[index], low[next], high[next],
                                          high[index]};
    addPolygon(
        quad, shadeColor(color, lighting(RenderMath::normalize(normal), light)),
        objectDepth,
        (quad[0].depth + quad[1].depth + quad[2].depth + quad[3].depth) *
            0.25F);
  }
  const auto cap = [&](const std::array<ScreenPoint, MAX_SIDES>& ring,
                       Vec3 centre, Vec3 outward)
  {
    if (RenderMath::dot(outward, projection.eye - centre) <= 0.0F)
    {
      return;
    }
    float depth = 0.0F;
    for (std::size_t index = 0; index < sides; ++index)
    {
      depth += ring[index].depth;
    }
    addPolygon(
        std::span<const ScreenPoint>(ring.data(), sides),
        shadeColor(color, lighting(RenderMath::normalize(outward), light)),
        objectDepth, depth * inverse);
  };
  if (capTop)
  {
    cap(high, highCentre, highCentre - lowCentre);
  }
  if (capBottom)
  {
    cap(low, lowCentre, lowCentre - highCentre);
  }
}

void MatchRenderer3D::State::orientedBox(Vec3 centre, Vec3 axisA, Vec3 axisB,
                                         Vec3 axisC, ImU32 color,
                                         float objectDepth)
{
  std::array<Vec3, 8> corners{};
  for (std::size_t corner = 0; corner < 8; ++corner)
  {
    corners[corner] = centre + axisA * ((corner & 1U) != 0U ? 1.0F : -1.0F) +
                      axisB * ((corner & 2U) != 0U ? 1.0F : -1.0F) +
                      axisC * ((corner & 4U) != 0U ? 1.0F : -1.0F);
  }
  addBox(corners, color, objectDepth);
}

void MatchRenderer3D::State::findBallHolder(const MatchRenderSnapshot& snapshot,
                                            float alpha)
{
  heldBy = nullptr;
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if (!player.possessesBall || !player.onPitch)
    {
      continue;
    }
    if (player.isGoalkeeper)
    {
      const GoalkeeperState keeperState = player.isHomeTeam
                                              ? snapshot.homeGoalkeeperState
                                              : snapshot.awayGoalkeeperState;
      if (keeperState == GoalkeeperState::HOLD)
      {
        heldBy = &player;
      }
    }
    else if (snapshot.state == MatchState::THROW_IN)
    {
      // The taker picks the ball up once he reaches the spot.
      const Vec3 root = worldOf(lerpRenderPosition(
          player.previousPosition, player.currentPosition, alpha));
      if (PlayerRig::flatDistance(root, ballWorld) <
          Tuning::Rig::THROW_PICKUP_METRES)
      {
        heldBy = &player;
      }
    }
    return;
  }
}

namespace
{
/** A new player in this slot: forget the last one and take on his looks. */
void resetAnimationSlot(auto& state, const MatchRenderPlayer& player,
                        AnimationSlot& slot, Vec3 root, float yaw)
{
  slot = AnimationSlot{};
  slot.player = player.player;
  slot.lastPosition = root;
  slot.lastSpeed = player.speedMetresPerSecond;
  slot.lastTackleCooldown = player.tackleCooldown;
  slot.moveDirection = {.x = std::cos(yaw), .y = std::sin(yaw), .z = 0.0F};
  if (player.player != nullptr)
  {
    const std::uint32_t looks = cosmeticHash(player.player->getId());
    slot.phase = static_cast<float>(looks % 628U) / 100.0F;
    slot.leftFooted = (looks >> 12) % 5U == 0U;
    slot.handsOnHead = (looks >> 14) % 2U == 0U;
    slot.number = state.shirtNumberFor(player);
    slot.backName = player.player->getLastName();
    for (char& letter : slot.backName)
    {
      if (letter >= 'a' && letter <= 'z')
      {
        letter = static_cast<char>(letter - 'a' + 'A');
      }
    }
  }
  slot.looks = lookFor((player.player != nullptr) ? player.player->getId() : 0U,
                       player.player);
}

/**
 * Acceleration and turn rate per simulated second, so a paused match freezes
 * the pose and fast playback does not exaggerate it; also ages the action.
 */
void trackMotionRates(AnimationSlot& slot, float groundSpeed, float yaw,
                      float simSeconds)
{
  using Q = Tuning::Pose;
  if (simSeconds > 0.0F)
  {
    const float rawAcceleration =
        std::clamp((groundSpeed - slot.lastSpeed) / simSeconds, -12.0F, 12.0F);
    slot.acceleration +=
        (rawAcceleration - slot.acceleration) *
        RenderMath::dampingFactor(Q::ACCEL_SMOOTHING, simSeconds);
    const float rawTurn =
        slot.hasYaw
            ? std::clamp(RenderMath::wrapAngle(yaw - slot.lastYaw) / simSeconds,
                         -Q::MAX_TURN_RATE, Q::MAX_TURN_RATE)
            : 0.0F;
    slot.turnRate += (rawTurn - slot.turnRate) *
                     RenderMath::dampingFactor(Q::TURN_SMOOTHING, simSeconds);
    if (slot.event != PlayerRig::Event::NONE)
    {
      slot.eventSeconds += simSeconds;
      if (slot.eventSeconds >= eventDuration(slot.event))
      {
        slot.event = PlayerRig::Event::NONE;
      }
    }
  }
  slot.lastSpeed = groundSpeed;
  slot.lastYaw = yaw;
  slot.hasYaw = true;
}

/**
 * Rise to meet a high ball dropping in nearby (the header itself is the touch
 * event); keepers reach with their arms instead.
 */
float headerJumpTarget(const auto& state, const MatchRenderPlayer& player,
                       Vec3 root, float scale)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  const Vec3 ballWorld = state.ballWorld;
  float jumpTarget = 0.0F;
  if (state.livePlay && !player.isGoalkeeper && player.onPitch &&
      ballWorld.z >= R::HEADER_MIN_BALL && ballWorld.z <= R::HEADER_MAX_BALL &&
      PlayerRig::flatDistance(ballWorld, root) < R::JUMP_REACH)
  {
    const float headHeight = (P::REFERENCE_HEIGHT_METRES - 0.1F) * scale;
    jumpTarget = std::clamp(ballWorld.z - headHeight, 0.0F, R::MAX_JUMP);
  }
  if (state.livePlay && player.isGoalkeeper && player.onPitch &&
      state.heldBy == nullptr &&
      PlayerRig::flatDistance(ballWorld, root) <
          playerHeightMetres(player) *
              MatchTuning::Goalkeeper::HAND_REACH_HEIGHT_SHARE)
  {
    const float standingReach = playerHeightMetres(player) *
                                MatchTuning::Aerial::GOALKEEPER_ARM_REACH_RATIO;
    jumpTarget =
        std::clamp(ballWorld.z - standingReach, 0.0F,
                   MatchTuning::Aerial::GOALKEEPER_BASE_JUMP_METRES +
                       MatchTuning::Aerial::GOALKEEPER_SKILL_JUMP_METRES);
  }
  return jumpTarget;
}

/** Where the keeper stance blends are heading. */
struct KeeperBlends
{
  float set = 0.0F;
  float hold = 0.0F;
  float dive = 0.0F;
};

/** Follows the engine's dive: he goes once he has reacted and has ground to
 * cover, towards where he moves; otherwise he saves standing. */
void trackKeeperDive(const auto& state, const MatchRenderPlayer& player,
                     AnimationSlot& slot, float yaw, float simSeconds)
{
  if (!player.isGoalkeeper || !player.onPitch || player.fallen)
  {
    slot.dive = {};
    return;
  }
  const GoalkeeperState keeperState =
      player.isHomeTeam ? state.homeKeeperState : state.awayKeeperState;
  const Vec3 moving = state.worldOf(player.currentPosition) -
                      state.worldOf(player.previousPosition);
  const Vec3 left{.x = -std::sin(yaw), .y = std::cos(yaw), .z = 0.0F};
  PlayerRig::updateKeeperDive(
      slot.dive,
      {.launch = player.isDiving && keeperState == GoalkeeperState::DIVE &&
                 player.speedMetresPerSecond >= Tuning::Keeper::DIVE_MIN_SPEED,
       .down = player.isDiving,
       .holding = player.possessesBall,
       .side = RenderMath::dot(moving, left) >= 0.0F ? 1.0F : -1.0F,
       .ballHeight = state.ballWorld.z},
      simSeconds);
}

KeeperBlends keeperBlendTargets(const auto& state,
                                const MatchRenderPlayer& player,
                                const AnimationSlot& slot, Vec3 root)
{
  using K = Tuning::Keeper;
  using enum GoalkeeperState;
  KeeperBlends target;
  if (player.isGoalkeeper && player.onPitch)
  {
    const GoalkeeperState keeperState =
        player.isHomeTeam ? state.homeKeeperState : state.awayKeeperState;
    const Vec3 toBall = state.ballWorld - root;
    const float ballDistance = std::hypot(toBall.x, toBall.y);
    // Facing a shot, or just after it, without having to dive.
    const bool facingShot =
        !slot.dive.active && (keeperState == DIVE || keeperState == RECOVER);
    if (player.possessesBall && keeperState == HOLD)
    {
      // Ball in his hands (not at his feet for a goal kick or a dribble).
      target.hold = 1.0F;
    }
    else if (state.livePlay && (keeperState == SET_POSITION || facingShot) &&
             ballDistance < K::SET_DISTANCE)
    {
      target.set = 1.0F;
    }
  }
  // Down after a collision: the same easing lays him on his side. Getting
  // up, he rises over the time it takes.
  if (player.fallen)
  {
    target = {.set = 0.0F, .hold = 0.0F, .dive = 1.0F - player.getUpShare};
  }
  return target;
}

/** Spreads a boot's jump to a new spot over a quick, low step. */
void catchUpFoot(AnimationSlot& slot, std::size_t leg, bool known,
                 float covered, float simSeconds, float liftHeight)
{
  using R = Tuning::Rig;
  const Vec3 wanted = slot.feet[leg].position;
  float& age = slot.footLagSeconds[leg];
  age += simSeconds;
  const auto share = [&]
  { return std::clamp(age / R::CATCH_UP_SECONDS, 0.0F, 1.0F); };
  const auto drawn = [&]
  {
    const float done = share();
    return wanted + (slot.footLag[leg] * (1.0F - PlayerRig::smoothStep(done))) +
           (UP *
            (liftHeight * 0.5F * std::sin(std::numbers::pi_v<float> * done)));
  };
  Vec3 now = share() < 1.0F ? drawn() : wanted;
  // A swinging boot outruns the body, but not by more than this.
  const float stride = R::CATCH_UP_METRES + (R::SWING_SPEED * covered);
  if (!known)
  {
    age = R::CATCH_UP_SECONDS;
    now = wanted;
  }
  else if (PlayerRig::flatDistance(wanted, slot.wantedFeet[leg]) > stride)
  {
    slot.footLag[leg] = slot.drawnFeet[leg] - wanted;
    age = 0.0F;
    now = slot.drawnFeet[leg];
  }
  slot.drawnFeet[leg] = now;
  slot.wantedFeet[leg] = wanted;
}

/**
 * Foot planting: the boots stay where they were put down while the body
 * passes over them, and standing players only shuffle when they drift.
 */
void plantFeet(AnimationSlot& slot, Vec3 root, float yaw, float scale,
               float groundSpeed, float cycleMetres, float covered,
               float simSeconds)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  using K = Tuning::Keeper;
  const Vec3 flatSide{.x = -std::sin(yaw), .y = std::cos(yaw), .z = 0.0F};
  const float duty = PlayerRig::dutyFactor(slot.gaitSpeed);
  const bool idle =
      groundSpeed < P::IDLE_SPEED && slot.gaitSpeed < R::IDLE_GAIT_SPEED;
  const float stance = R::STANCE_WIDTH + (slot.setBlend * K::SET_FOOT_SPREAD);
  for (std::size_t leg = 0; leg < 2; ++leg)
  {
    PlayerRig::StrideInput stride;
    stride.rest =
        root + flatSide * ((leg == 0 ? 1.0F : -1.0F) * stance * scale);
    stride.rest.z = 0.0F;
    stride.forward = slot.moveDirection;
    stride.yaw = yaw;
    stride.legPhase = std::fmod(
        slot.phase + (leg == 0 ? 0.0F : std::numbers::pi_v<float>), TWO_PI);
    stride.duty = duty;
    stride.stanceLength = duty * cycleMetres;
    stride.frontReach = R::FRONT_REACH * scale;
    stride.liftHeight =
        (R::WALK_LIFT + (R::SPRINT_LIFT - R::WALK_LIFT) * slot.stride) * scale;
    stride.maxDrift = R::MAX_DRIFT * scale;
    stride.idle = idle;
    stride.idleStepMetres = R::IDLE_STEP_METRES * scale;
    stride.stepDuration = R::IDLE_STEP_SECONDS;
    stride.otherStepping = slot.feet[1 - leg].stepSeconds > 0.0F;
    stride.deltaSeconds = simSeconds;
    const bool known = slot.feet[leg].valid;
    PlayerRig::stepFoot(slot.feet[leg], stride);
    catchUpFoot(slot, leg, known, covered, simSeconds, stride.liftHeight);
  }
  slot.stanceLength = duty * cycleMetres;
  slot.duty = duty;
}
}  // namespace

void MatchRenderer3D::State::updateMotion(const MatchRenderPlayer& player,
                                          AnimationSlot& slot, float alpha,
                                          float deltaSeconds)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  const Vec3 root = worldOf(lerpRenderPosition(player.previousPosition,
                                               player.currentPosition, alpha));
  const float yaw = rigYaw(player, alpha);
  if (slot.player != player.player)
  {
    resetAnimationSlot(*this, player, slot, root, yaw);
  }
  const float scale =
      P::SCALE * playerHeightMetres(player) / P::REFERENCE_HEIGHT_METRES;
  // The gait (stride length, swing amplitude, idling) comes from the
  // simulated ground speed; the leg phase advances with the distance the
  // player actually covers on screen, so the planted boots match the body.
  Vec3 moved = root - slot.lastPosition;
  moved.z = 0.0F;
  float distance = RenderMath::length(moved);
  if (distance > P::TELEPORT_METRES)
  {
    distance = 0.0F;
    // A jump in the playback: put both feet down where the player is now.
    slot.feet[0].valid = false;
    slot.feet[1].valid = false;
  }
  slot.lastPosition = root;
  const float groundSpeed = player.speedMetresPerSecond;
  const float targetStride =
      groundSpeed < P::IDLE_SPEED
          ? 0.0F
          : std::clamp(groundSpeed / P::FULL_STRIDE_SPEED, 0.0F, 1.0F);
  slot.stride += (targetStride - slot.stride) *
                 RenderMath::dampingFactor(P::STRIDE_RATE, deltaSeconds);
  slot.gaitSpeed +=
      ((groundSpeed < P::IDLE_SPEED ? 0.0F : groundSpeed) - slot.gaitSpeed) *
      RenderMath::dampingFactor(Tuning::Gait::SPEED_RATE, deltaSeconds);
  const float cycleMetres =
      (P::STRIDE_BASE_METRES + P::STRIDE_PER_SPEED * groundSpeed) * scale;
  slot.phase = std::fmod(
      slot.phase +
          (TWO_PI * std::min(distance / cycleMetres, P::MAX_CYCLES_PER_FRAME)),
      TWO_PI);
  if (distance > 1e-4F && groundSpeed >= P::IDLE_SPEED)
  {
    const Vec3 heading = moved * (1.0F / distance);
    slot.moveDirection = RenderMath::normalize(RenderMath::lerp(
        slot.moveDirection, heading,
        RenderMath::dampingFactor(R::DIRECTION_RATE, deltaSeconds)));
  }

  trackMotionRates(slot, groundSpeed, yaw, simSeconds);

  const float jumpTarget = headerJumpTarget(*this, player, root, scale);
  if (simSeconds > 0.0F)
  {
    slot.jump += (jumpTarget - slot.jump) *
                 RenderMath::dampingFactor(R::JUMP_RATE, simSeconds);
  }

  // Keeper stances ease in and out.
  using K = Tuning::Keeper;
  const float blend = RenderMath::dampingFactor(K::STANCE_RATE, deltaSeconds);
  trackKeeperDive(*this, player, slot, yaw, simSeconds);
  const KeeperBlends target = keeperBlendTargets(*this, player, slot, root);
  slot.setBlend += (target.set - slot.setBlend) * blend;
  slot.holdBlend += (target.hold - slot.holdBlend) * blend;
  slot.diveBlend =
      slot.dive.active
          ? PlayerRig::keeperDiveWeight(slot.dive)
          : slot.diveBlend + ((target.dive - slot.diveBlend) * blend);

  plantFeet(slot, root, yaw, scale, groundSpeed, cycleMetres, distance,
            simSeconds);
}

int MatchRenderer3D::State::shirtNumberFor(const MatchRenderPlayer& player)
{
  // Shared with the 2D view, so both show the same numbers.
  return numbers.numberFor(player, playerStats);
}

GoalMood MatchRenderer3D::State::goalMoodFor(
    const MatchRenderPlayer& player) const
{
  using enum GoalMood;
  if (!goal.active || !player.onPitch)
  {
    return NONE;
  }
  if (player.isHomeTeam != goal.byHome)
  {
    return DEJECTED;
  }
  if (!goal.ownGoal && (player.player != nullptr) &&
      player.player->getId() == goal.scorer)
  {
    return SCORER;
  }
  return CELEBRATING;
}

void MatchRenderer3D::State::addSegment(Vec3 from, Vec3 to, float fromHalf,
                                        float toHalf, ImU32 color, Vec3 hint,
                                        float objectDepth, PlayerLod lod)
{
  using P = Tuning::Player;
  const Vec3 span = to - from;
  const float spanLength = RenderMath::length(span);
  if (spanLength < 1e-4F)
  {
    return;
  }
  const Vec3 along = span * (1.0F / spanLength);
  if (lod == PlayerLod::FAR)
  {
    addLine(from, to, color, fromHalf + toHalf, objectDepth);
    return;
  }
  Vec3 acrossA = RenderMath::cross(along, hint);
  if (RenderMath::dot(acrossA, acrossA) < 0.04F)
  {
    acrossA = RenderMath::cross(along, UP);
  }
  if (RenderMath::dot(acrossA, acrossA) < 0.04F)
  {
    acrossA = RenderMath::cross(along, Vec3{.x = 1.0F, .y = 0.0F, .z = 0.0F});
  }
  acrossA = RenderMath::normalize(acrossA);
  const Vec3 acrossB = RenderMath::cross(along, acrossA);
  if (lod == PlayerLod::NEAR)
  {
    std::array<Vec3, P::LIMB_SIDES> top{};
    std::array<Vec3, P::LIMB_SIDES> bottom{};
    for (std::size_t side = 0; side < top.size(); ++side)
    {
      const float angle = TWO_PI * (static_cast<float>(side) + 0.5F) /
                          static_cast<float>(top.size());
      const Vec3 ring = acrossA * std::cos(angle) + acrossB * std::sin(angle);
      top[side] = from + ring * fromHalf;
      bottom[side] = to + ring * toHalf;
    }
    addPrism(bottom, top, color, objectDepth, true, true);
    return;
  }
  // Mid distance: a tapered four-sided limb.
  std::array<Vec3, 8> corners{};
  for (std::size_t corner = 0; corner < 8; ++corner)
  {
    const bool far = (corner & 4U) != 0U;
    const float half = far ? toHalf : fromHalf;
    corners[corner] = (far ? to : from) +
                      acrossA * (((corner & 1U) != 0U ? 1.0F : -1.0F) * half) +
                      acrossB * (((corner & 2U) != 0U ? 1.0F : -1.0F) * half);
  }
  addBox(corners, color, objectDepth);
}

namespace
{
bool figureOffScreen(const ScreenPoint& anchor,
                     const RenderMath::ScreenRect& rect)
{
  using P = Tuning::Player;
  return anchor.x < rect.x - P::CULL_MARGIN_PIXELS ||
         anchor.x > rect.x + rect.width + P::CULL_MARGIN_PIXELS ||
         anchor.y < rect.y - P::CULL_MARGIN_PIXELS ||
         anchor.y > rect.y + rect.height + P::CULL_MARGIN_PIXELS;
}

/** Whether anything within `reach` metres of a point can be in the view. */
bool mayReachView(const RenderMath::Projection& projection, Vec3 centre,
                  float reach)
{
  const Vec3 offset = centre - projection.eye;
  const float depth = RenderMath::dot(offset, projection.forward);
  if (depth < -reach)
  {
    return false;
  }
  const auto beside = [&](float off, float halfPixels)
  {
    const float slope = halfPixels / projection.focalPixels;
    return std::abs(off) - (depth * slope) >
           reach * std::sqrt(1.0F + (slope * slope));
  };
  return !beside(RenderMath::dot(offset, projection.side),
                 projection.rect.width * 0.5F) &&
         !beside(RenderMath::dot(offset, projection.up),
                 projection.rect.height * 0.5F);
}

/** Where a person's hips are on screen, and whether to pose him at all. */
struct FigurePlace
{
  ScreenPoint anchor;
  bool onScreen = false;
  /** On screen, or (for the painter) close enough to cast a shadow into it. */
  bool wanted = false;
};

FigurePlace placeFigure(const auto& state, Vec3 hips)
{
  const RenderMath::Projection& projection = state.projection;
  FigurePlace place;
  const bool ahead = projection.project(hips, place.anchor);
  place.onScreen = ahead && !figureOffScreen(place.anchor, projection.rect);
  place.wanted =
      place.onScreen ||
      (state.collecting &&
       mayReachView(projection, hips, Tuning::Player::SHADOW_REACH_METRES));
  if (!ahead)
  {
    place.anchor.depth = projection.nearPlane;
  }
  return place;
}

PlayerLod figureLod(float pixelHeight)
{
  if (pixelHeight < Tuning::Rig::FAR_PIXELS)
  {
    return PlayerLod::FAR;
  }
  if (pixelHeight < Tuning::Player::ROUND_MIN_PIXELS)
  {
    return PlayerLod::MID;
  }
  return PlayerLod::NEAR;
}

PlayerRig::Mood actionMood(bool celebrating, GoalMood mood)
{
  if (!celebrating)
  {
    return PlayerRig::Mood::NONE;
  }
  return mood == GoalMood::DEJECTED ? PlayerRig::Mood::DEJECTED
                                    : PlayerRig::Mood::CELEBRATE;
}

/** The upper body from the gait, the turning and the braking. */
Pose runPose(const AnimationSlot& slot, const MatchRenderPlayer& player,
             const Tuning::Gait::Shape& gait, float motion, Vec3 root,
             Vec3 forward)
{
  using P = Tuning::Player;
  using Q = Tuning::Pose;
  const float halfStance = std::max(slot.stanceLength * 0.5F, 0.1F);
  Pose pose;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float outward = index == 0 ? 1.0F : -1.0F;
    const float legForward = std::clamp(
        RenderMath::dot(slot.drawnFeet[index] - root, forward) / halfStance,
        -1.0F, 1.0F);
    pose.armSwing[index] = -motion * gait.arm * legForward;
    pose.armSpread[index] = outward * 0.08F;
    pose.elbow[index] = P::ELBOW_BEND + (gait.elbow - P::ELBOW_BEND) * motion;
  }
  // Lean into acceleration, sit back when braking, bank into turns.
  const float accelerationLean = std::clamp(
      slot.acceleration * Q::ACCEL_LEAN, -Q::MAX_BRAKE_LEAN, Q::MAX_ACCEL_LEAN);
  pose.lean = motion * gait.lean + accelerationLean;
  pose.turnRoll =
      std::clamp(slot.turnRate * player.speedMetresPerSecond * Q::TURN_LEAN,
                 -Q::MAX_TURN_LEAN, Q::MAX_TURN_LEAN);
  // Sharp turns lead with the shoulders.
  pose.twist = std::clamp(slot.turnRate * Q::TWIST_PER_TURN_RATE, -Q::MAX_TWIST,
                          Q::MAX_TWIST);
  const float stop = std::clamp(
      (-slot.acceleration - Q::STOP_DECELERATION) / Q::STOP_DECELERATION, 0.0F,
      1.0F);
  pose.hipDrop += stop * Q::STOP_HIP_DROP;
  pose.lift = slot.jump;
  return pose;
}

/**
 * Breathing, shifting weight and the counter-turn of the shoulders: nobody
 * on a pitch is ever quite still.
 */
Pose livingPose(Pose pose, const AnimationSlot& slot, float motion, Vec3 root,
                Vec3 forward, float seconds)
{
  using L = Tuning::Life;
  const float own = static_cast<float>(slot.looks.seed % 997U) * 0.37F;
  const float still = 1.0F - motion;
  const float tired = slot.breathless;
  const float rate = std::lerp(L::BREATH_RATE, L::TIRED_BREATH_RATE, tired);
  const float breath = std::sin((seconds * rate * TWO_PI) + own);
  pose.lean += breath * std::lerp(L::BREATH_LEAN, L::TIRED_BREATH_LEAN, tired) +
               (still * tired * 0.10F);
  const float sway = std::sin((seconds * L::SWAY_RATE) + own) +
                     (0.5F * std::sin((seconds * L::SWAY_RATE * 2.3F) + own));
  pose.bodyRoll += still * L::SWAY_ROLL * sway;
  pose.twist += still * L::SWAY_TWIST *
                std::sin((seconds * L::SWAY_RATE * 0.7F) + (own * 1.7F));
  const float reach = std::max(slot.stanceLength * 0.5F, 0.1F);
  const float left = RenderMath::dot(slot.drawnFeet[0] - root, forward) / reach;
  const float right =
      RenderMath::dot(slot.drawnFeet[1] - root, forward) / reach;
  pose.twist +=
      motion * L::STRIDE_TWIST * std::clamp((left - right) * 0.5F, -1.0F, 1.0F);
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float phase = own + (static_cast<float>(index) * 2.1F);
    pose.armSwing[index] +=
        still * L::IDLE_ARMS * std::sin((seconds * 0.8F) + phase);
    pose.elbow[index] +=
        still * (0.12F + (L::IDLE_ARMS * std::sin((seconds * 0.6F) + phase)));
  }
  return pose;
}

/** Turns `along` about a unit axis. */
Vec3 turned(Vec3 along, Vec3 axis, float angle)
{
  return along * std::cos(angle) +
         RenderMath::cross(axis, along) * std::sin(angle) +
         axis * (RenderMath::dot(axis, along) * (1.0F - std::cos(angle)));
}

struct HeadTurn
{
  float yaw = 0.0F;
  float pitch = 0.0F;
};

/** How a head on these shoulders has to turn to face a point. */
HeadTurn headTurnTo(Vec3 target, Vec3 head, Vec3 up, Vec3 forward, Vec3 side)
{
  using L = Tuning::Life;
  const Vec3 to = target - head;
  const float ahead = RenderMath::dot(to, forward);
  const float left = RenderMath::dot(to, side);
  const float flat = std::max(std::hypot(ahead, left), 0.2F);
  const float yaw = std::atan2(left, ahead);
  // Straight behind him he looks ahead again rather than flicking sides.
  const float behind = std::clamp(
      (std::numbers::pi_v<float> - std::abs(yaw)) / 0.7F, 0.0F, 1.0F);
  return {.yaw = std::clamp(yaw, -L::MAX_HEAD_YAW, L::MAX_HEAD_YAW) * behind,
          .pitch = std::clamp(std::atan2(RenderMath::dot(to, up), flat),
                              -L::MAX_HEAD_DOWN, L::MAX_HEAD_UP) *
                   behind};
}

/** Points the figure's head by yaw and pitch from its chest. */
void aimHead(MatchFigure& figure, HeadTurn turn)
{
  const Vec3 ahead = turned(figure.torsoForward, figure.torsoUp, turn.yaw);
  const Vec3 side =
      RenderMath::normalize(RenderMath::cross(figure.torsoUp, ahead));
  figure.headForward = RenderMath::normalize(turned(ahead, side, -turn.pitch));
  figure.headUp =
      RenderMath::normalize(RenderMath::cross(figure.headForward, side));
}

Pose kickPose(const Pose& pose, const AnimationSlot& slot)
{
  using Kk = Tuning::Kick;
  Pose kick = pose;
  kick.lean =
      slot.event == PlayerRig::Event::PASS ? Kk::PASS_LEAN : Kk::TORSO_LEAN;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float outward = index == 0 ? 1.0F : -1.0F;
    // The arm opposite the kicking leg reaches forward for balance.
    kick.armSwing[index] = index == slot.eventLeg ? -0.25F : 0.5F;
    kick.armSpread[index] = outward * Kk::ARM_ABDUCTION;
    kick.elbow[index] = 0.4F;
  }
  return kick;
}

Pose headerPose(const Pose& pose, float eventTime)
{
  using Kk = Tuning::Kick;
  Pose header = pose;
  // Snap the head through the ball, then recover.
  const float nod = std::clamp(eventTime / Kk::HEADER_NOD_SECONDS, 0.0F, 1.0F);
  header.lean = -0.25F + (Kk::HEADER_NOD + 0.25F) * nod;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float outward = index == 0 ? 1.0F : -1.0F;
    header.armSwing[index] = 0.9F;
    header.armSpread[index] = outward * 0.6F;
    header.elbow[index] = 0.9F;
  }
  return header;
}

Pose tacklePose(const Pose& pose, const AnimationSlot& slot)
{
  using R = Tuning::Rig;
  Pose tackle = pose;
  tackle.lean = R::TACKLE_LEAN;
  tackle.hipDrop = R::TACKLE_HIP_DROP;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float outward = index == 0 ? 1.0F : -1.0F;
    tackle.armSwing[index] = index == slot.eventLeg ? -0.3F : 0.35F;
    tackle.armSpread[index] = outward * 0.7F;
    tackle.elbow[index] = 0.5F;
  }
  return tackle;
}

Pose slidePose(const Pose& pose)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  Pose slide = pose;
  slide.lean = R::SLIDE_LEAN;
  slide.hipDrop = P::HIP_HEIGHT - R::SLIDE_PELVIS;
  slide.lift = 0.0F;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float outward = index == 0 ? 1.0F : -1.0F;
    // Hands back towards the grass to break the fall.
    slide.armSwing[index] = -0.7F;
    slide.armSpread[index] = outward * 0.65F;
    slide.elbow[index] = 0.2F;
  }
  return slide;
}

/** Blends in the timed ball action being played. */
Pose eventPose(const Pose& pose, const AnimationSlot& slot, float eventTime,
               float eventWeight)
{
  using enum PlayerRig::Event;
  switch (slot.event)
  {
    case PASS:
    case SHOT:
    case CROSS:
      return mixPose(pose, kickPose(pose, slot), eventWeight);
    case HEADER:
      return mixPose(pose, headerPose(pose, eventTime), eventWeight);
    case TACKLE:
      return mixPose(pose, tacklePose(pose, slot), eventWeight);
    case SLIDE:
      return mixPose(pose, slidePose(pose), eventWeight);
    case THROW:
    case NONE:
      break;
  }
  return pose;
}

Pose keeperSetPose(const Pose& pose)
{
  using K = Tuning::Keeper;
  Pose set = pose;
  set.hipDrop = K::SET_HIP_DROP;
  set.lean = K::SET_LEAN;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float outward = index == 0 ? 1.0F : -1.0F;
    set.armSwing[index] = K::SET_ARM_FORWARD;
    set.armSpread[index] = outward * K::SET_ARM_SPREAD;
    set.elbow[index] = 0.45F;
  }
  return set;
}

Pose keeperDivePose(const Pose& pose, const PlayerRig::KeeperDive& motion)
{
  Pose dive = pose;
  dive.bodyRoll = PlayerRig::keeperDiveRoll(motion);
  dive.lift = PlayerRig::keeperDiveHip(motion) - PlayerRig::DIVE_STANDING_HIP;
  dive.lean = 0.0F;
  dive.turnRoll = 0.0F;
  dive.twist = 0.0F;
  dive.hipDrop = 0.0F;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float outward = index == 0 ? 1.0F : -1.0F;
    dive.thigh[index] = index == 0 ? 0.15F : -0.1F;
    dive.knee[index] = -0.25F;
    dive.legSpread[index] = outward * 0.06F;
    dive.armSwing[index] = std::numbers::pi_v<float> - 0.1F;
    dive.armSpread[index] = outward * 0.12F;
    dive.elbow[index] = 0.05F;
  }
  return dive;
}

/** Blends in the goalkeeper's set stance and dive. */
Pose keeperPose(Pose pose, const AnimationSlot& slot, float stride)
{
  if (slot.setBlend > 0.01F)
  {
    pose = mixPose(pose, keeperSetPose(pose), slot.setBlend * (1.0F - stride));
  }
  if (slot.dive.active)
  {
    pose = mixPose(pose, keeperDivePose(pose, slot.dive), slot.diveBlend);
  }
  return pose;
}

/** Lying on his side along the ground, legs out, arms loose. */
Pose lyingPose(const Pose& pose)
{
  Pose lie = pose;
  lie.bodyRoll = 0.5F * std::numbers::pi_v<float>;
  lie.lift = Tuning::Keeper::FALLEN_LIFT;
  lie.lean = 0.0F;
  lie.turnRoll = 0.0F;
  lie.twist = 0.0F;
  lie.hipDrop = 0.0F;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float outward = index == 0 ? 1.0F : -1.0F;
    lie.thigh[index] = index == 0 ? 0.25F : -0.05F;
    lie.knee[index] = index == 0 ? -0.6F : -0.2F;
    lie.legSpread[index] = outward * 0.05F;
    lie.armSwing[index] = 0.4F;
    lie.armSpread[index] = outward * 0.3F;
    lie.elbow[index] = 0.6F;
  }
  return lie;
}

/** The keeper's stances, then a player of either kind down on the grass. */
Pose goalkeeperAndFallenPose(Pose pose, const MatchRenderPlayer& player,
                             const AnimationSlot& slot)
{
  if (player.isGoalkeeper)
  {
    pose = keeperPose(pose, slot, slot.stride);
  }
  if (player.fallen && slot.diveBlend > 0.01F)
  {
    pose = mixPose(pose, lyingPose(pose), slot.diveBlend);
  }
  return pose;
}

/** How high a celebrating player is off the ground. */
float celebrationHop(float elapsedSeconds, float stride, std::uint32_t seed)
{
  using C = Tuning::Celebration;
  return C::HOP * (1.0F - stride) *
         std::abs(std::sin((elapsedSeconds * C::HOP_SPEED) +
                           static_cast<float>(seed % 7U)));
}

/** A player's reaction to the goal: head down, wings out or arms up. */
Pose reactionPose(const Pose& pose, GoalMood mood, float hop)
{
  using C = Tuning::Celebration;
  Pose react = pose;
  if (mood == GoalMood::DEJECTED)
  {
    react.lean = C::DEJECTED_LEAN;
    for (std::size_t index = 0; index < 2; ++index)
    {
      react.armSwing[index] = 0.05F;
      react.armSpread[index] = (index == 0 ? 1.0F : -1.0F) * 0.06F;
      react.elbow[index] = 0.15F;
    }
    return react;
  }
  react.lift = std::max(react.lift, hop);
  react.lean = std::min(react.lean, 0.1F);
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float outward = index == 0 ? 1.0F : -1.0F;
    if (mood == GoalMood::SCORER)
    {
      // Arms out like wings on the run to the corner flag.
      react.armSwing[index] = 0.15F;
      react.armSpread[index] = outward * C::WINGS_SPREAD;
      react.elbow[index] = 0.05F;
    }
    else
    {
      react.armSwing[index] = C::ARMS_UP;
      react.armSpread[index] = outward * C::ARMS_SPREAD;
      react.elbow[index] = 0.2F;
    }
  }
  return react;
}

/** Sinks the pelvis just enough that a foot planted ahead stays reachable. */
float reachablePelvisHeight(float pelvisHeight, const AnimationSlot& slot,
                            Vec3 root, Vec3 forward, Vec3 flatSide, float scale)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  const float reach = (P::THIGH_LENGTH + P::SHIN_LENGTH) * scale * 0.995F;
  const float ankleHeight = R::ANKLE_HEIGHT * scale;
  const float lowest = pelvisHeight - (R::MAX_PELVIS_DROP * scale);
  for (std::size_t index = 0; index < 2; ++index)
  {
    const PlayerRig::FootState& foot = slot.feet[index];
    if (!foot.inStance)
    {
      continue;
    }
    const Vec3 hip =
        root + flatSide * ((index == 0 ? 1.0F : -1.0F) * P::HIP_SPREAD * scale);
    if (RenderMath::dot(slot.drawnFeet[index] - hip, forward) <= 0.0F)
    {
      continue;
    }
    const float flat = PlayerRig::flatDistance(slot.drawnFeet[index], hip);
    const float highest =
        ankleHeight +
        std::sqrt(std::max((reach * reach) - (flat * flat), 0.0F));
    pelvisHeight = std::max(lowest, std::min(pelvisHeight, highest));
  }
  return pelvisHeight;
}

/**
 * Stepping into a strike or a block: the body leans out towards a ball beyond
 * easy reach (drawn only; the player stays where the engine has him).
 */
Vec3 strikeLunge(const AnimationSlot& slot, Vec3 root, float eventWeight,
                 float scale)
{
  using R = Tuning::Rig;
  using enum PlayerRig::Event;
  Vec3 lunge;
  if (eventWeight > 0.0F && slot.event != HEADER && slot.event != THROW &&
      slot.event != SLIDE)
  {
    const Vec3 toContact{
        .x = slot.contact.x - root.x, .y = slot.contact.y - root.y, .z = 0.0F};
    const float away = RenderMath::length(toContact);
    if (away > 1e-3F)
    {
      lunge = toContact * (std::clamp(away - (R::LUNGE_FREE * scale), 0.0F,
                                      R::LUNGE_MAX * scale) *
                           eventWeight / away);
    }
  }
  return lunge;
}

/** Hips, where the ankles should go and which boots are on the ground. */
struct LegTargets
{
  std::array<Vec3, 2> hip{};
  std::array<Vec3, 2> ankle{};
  std::array<bool, 2> planted{};
};

/**
 * The planted (or swinging) feet, lifted with the body when airborne and bent
 * by the keeper's dive.
 */
LegTargets legTargets(const AnimationSlot& slot, const Pose& pose,
                      const BodyFrame& frame, Vec3 pelvis, Vec3 root,
                      float scale)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  const float ankleHeight = R::ANKLE_HEIGHT * scale;
  LegTargets legs;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float sideSign = index == 0 ? 1.0F : -1.0F;
    legs.hip[index] = pelvis + frame.side * (sideSign * P::HIP_SPREAD * scale);
    const PlayerRig::FootState& foot = slot.feet[index];
    Vec3 target = slot.drawnFeet[index] + UP * ankleHeight;
    legs.planted[index] = foot.inStance && pose.lift <= 0.01F &&
                          slot.footLagSeconds[index] >= R::CATCH_UP_SECONDS;
    if (pose.lift > 0.0F)
    {
      // Feet tuck under the body in the air.
      target = target + UP * (pose.lift * scale * R::JUMP_TUCK) +
               (root - foot.position) *
                   (R::JUMP_GATHER * std::min(pose.lift * 4.0F, 1.0F));
      target.z = std::max(target.z, foot.position.z + ankleHeight);
    }
    if (slot.diveBlend > 0.01F)
    {
      const Vec3 thighDirection =
          limbDirection(frame, pose.thigh[index], pose.legSpread[index]);
      const Vec3 shinDirection = limbDirection(
          frame, pose.thigh[index] + pose.knee[index], pose.legSpread[index]);
      const Vec3 fk = legs.hip[index] +
                      thighDirection * (P::THIGH_LENGTH * scale) +
                      shinDirection * (P::SHIN_LENGTH * scale);
      target = RenderMath::lerp(target, fk, slot.diveBlend);
      // Never through the grass.
      target.z = std::max(target.z, ankleHeight);
      legs.planted[index] = legs.planted[index] && slot.diveBlend < 0.5F;
    }
    legs.ankle[index] = target;
  }
  return legs;
}

/** Lead leg out along the grass towards the ball, the other folded. */
Vec3 slideLegs(LegTargets& legs, const AnimationSlot& slot, float eventWeight,
               Vec3 pelvis, Vec3 eventSide, float scale)
{
  using R = Tuning::Rig;
  const float ankleHeight = R::ANKLE_HEIGHT * scale;
  const float outward = slot.eventLeg == 0 ? 1.0F : -1.0F;
  const Vec3 ground{.x = pelvis.x, .y = pelvis.y, .z = 0.0F};
  const Vec3 lead = ground +
                    slot.eventDirection * (R::SLIDE_LEG_REACH * scale) +
                    UP * ankleHeight;
  const std::size_t other = 1 - slot.eventLeg;
  const Vec3 tucked = ground +
                      slot.eventDirection * (R::SLIDE_TUCK_REACH * scale) +
                      eventSide * (outward * -0.18F * scale) + UP * ankleHeight;
  legs.ankle[other] = RenderMath::lerp(legs.ankle[other], tucked, eventWeight);
  legs.planted[other] = false;
  return lead;
}

/** Hands the acting leg to the kick or tackle curve while one plays. */
void applyActionLeg(LegTargets& legs, const AnimationSlot& slot,
                    float eventWeight, Vec3 pelvis, float scale)
{
  using enum PlayerRig::Event;
  const std::size_t leg = slot.eventLeg;
  const float outward = leg == 0 ? 1.0F : -1.0F;
  const float ankleHeight = Tuning::Rig::ANKLE_HEIGHT * scale;
  const Vec3 eventSide{
      .x = -slot.eventDirection.y, .y = slot.eventDirection.x, .z = 0.0F};
  Vec3 target = legs.ankle[leg];
  float weight = eventWeight;
  switch (slot.event)
  {
    case PASS:
    case SHOT:
    case CROSS:
    {
      using Kk = Tuning::Kick;
      // The instep meets the ball: the ankle just behind and above it.
      const Vec3 contact = slot.contact -
                           slot.eventDirection * (Kk::CONTACT_BEHIND * scale) +
                           UP * (Kk::CONTACT_ABOVE * scale);
      target = PlayerRig::kickAnkle(slot.event, slot.eventSeconds, contact,
                                    slot.eventDirection, eventSide * -outward,
                                    kickTiming(), weight);
      break;
    }
    case TACKLE:
      target = Vec3{.x = slot.contact.x, .y = slot.contact.y, .z = ankleHeight};
      break;
    case SLIDE:
      target = slideLegs(legs, slot, eventWeight, pelvis, eventSide, scale);
      break;
    case HEADER:
    case THROW:
    case NONE:
      weight = 0.0F;
      break;
  }
  if (weight > 0.0F)
  {
    legs.ankle[leg] = RenderMath::lerp(legs.ankle[leg], target, weight);
    legs.planted[leg] = false;
  }
}

/**
 * Strikes begin at the moment the ball has gone, often far from where the
 * leg was. Notes that jump when an action begins; true on that frame.
 */
bool actionBegan(AnimationSlot& slot, float now, float frameSeconds)
{
  // Out of the picture for a while: nothing to carry on from.
  constexpr float MAX_GAP_SECONDS = 0.15F;
  const bool seen = slot.shownAt >= 0.0F && now >= slot.shownAt &&
                    now - slot.shownAt < MAX_GAP_SECONDS;
  const bool began = seen && slot.event != PlayerRig::Event::NONE &&
                     (slot.event != slot.shownEvent ||
                      slot.eventSeconds < slot.shownEventSeconds);
  slot.easeSeconds = began ? 0.0F : slot.easeSeconds + frameSeconds;
  if (!seen)
  {
    slot.easeSeconds = Tuning::Life::EASE_SECONDS;
  }
  slot.shownEvent = slot.event;
  slot.shownEventSeconds = slot.eventSeconds;
  slot.shownAt = now;
  return began;
}

/** 1 when an action begins, 0 once the body has caught up with it. */
float easeWeight(const AnimationSlot& slot)
{
  return 1.0F -
         PlayerRig::smoothStep(slot.easeSeconds / Tuning::Life::EASE_SECONDS);
}

/** Lets the feet travel to where a new action wants them. */
void easeLegs(LegTargets& legs, AnimationSlot& slot, bool began, Vec3 pelvis,
              float lowest)
{
  const float weight = easeWeight(slot);
  for (std::size_t index = 0; index < 2; ++index)
  {
    Vec3& ankle = legs.ankle[index];
    if (began)
    {
      slot.easeAnkle[index] = slot.shownAnkle[index] - (ankle - pelvis);
    }
    if (weight > 0.0F)
    {
      ankle = ankle + (slot.easeAnkle[index] * weight);
      ankle.z = std::max(ankle.z, lowest);
    }
    slot.shownAnkle[index] = ankle - pelvis;
  }
}

/** What every part of one figure is drawn with. */
struct FigureBuild
{
  const KitColors& kit;
  const PlayerLook& look;
  ImU32 hands = 0;
  float scale = 1.0F;
  float bulk = 1.0F;
  float objectDepth = 0.0F;
  PlayerLod lod = PlayerLod::NEAR;
  bool keeper = false;
  bool detailed = false;
  /** Seen himself, not only his shadow. */
  bool onScreen = true;
};

struct LegJoints
{
  Vec3 hip;
  Vec3 knee;
  Vec3 ankle;
};

struct TorsoFrame
{
  Vec3 chest;
  Vec3 waist;
  Vec3 up;
  Vec3 forward;
  Vec3 side;
};

/** Which way a boot points when drawn. */
Vec3 drawnFootForward(float footYaw, bool planted, float heel)
{
  Vec3 footForward{.x = std::cos(footYaw), .y = std::sin(footYaw), .z = 0.0F};
  if (!planted)
  {
    // In the air the toes point down along the shin's swing.
    return RenderMath::normalize(footForward -
                                 UP * Tuning::Rig::SWING_TOE_DROP);
  }
  if (heel > 0.0F)
  {
    return RenderMath::normalize(footForward * std::cos(heel) -
                                 UP * std::sin(heel));
  }
  return footForward;
}

/** Height of a boot corner above or below the boot's centre. */
float bootCornerHeight(bool upper, bool toe)
{
  using P = Tuning::Player;
  if (!upper)
  {
    return -P::BOOT_HALF_HEIGHT;
  }
  return toe ? P::BOOT_TOE_HEIGHT : P::BOOT_HALF_HEIGHT;
}

/** Boot from heel to toe, the sole underneath. */
void addPlayerBoot(auto& state, const FigureBuild& build, Vec3 ankle,
                   Vec3 footForward)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  const float scale = build.scale;
  const Vec3 footSide =
      RenderMath::normalize(RenderMath::cross(UP, footForward));
  const Vec3 footUp = RenderMath::cross(footForward, footSide);
  const Vec3 bootCentre = ankle + footForward * (P::BOOT_FORWARD * scale) -
                          footUp * ((R::ANKLE_HEIGHT - P::BOOT_HALF_HEIGHT -
                                     P::SOLE_HALF_HEIGHT * 2.0F) *
                                    scale);
  std::array<Vec3, 8> boot{};
  for (std::size_t corner = 0; corner < 8; ++corner)
  {
    const bool toe = (corner & 1U) != 0U;
    // The toe box narrows and drops a little.
    const float width = (toe ? P::BOOT_TOE_WIDTH : P::BOOT_HALF_WIDTH) * scale;
    const float height = bootCornerHeight((corner & 4U) != 0U, toe) * scale;
    boot[corner] =
        bootCentre +
        footForward * ((toe ? 1.0F : -1.0F) * P::BOOT_HALF_LENGTH * scale) +
        footSide * (((corner & 2U) != 0U ? 1.0F : -1.0F) * width) +
        footUp * height;
  }
  state.addBox(boot, build.look.boots, build.objectDepth);
  if (build.lod == PlayerLod::NEAR)
  {
    std::array<Vec3, 8> sole{};
    for (std::size_t corner = 0; corner < 8; ++corner)
    {
      sole[corner] =
          boot[corner & 3U] -
          footUp *
              ((corner & 4U) != 0U ? 0.0F : P::SOLE_HALF_HEIGHT * 2.0F * scale);
    }
    state.addBox(sole, P::SOLE_COLOR, build.objectDepth);
  }
}

/** Shorts, thigh, sock and boot of one leg. */
void addPlayerLeg(auto& state, const FigureBuild& build,
                  const LegJoints& joints, Vec3 footForward, Vec3 shinHint)
{
  using P = Tuning::Player;
  const KitColors& kit = build.kit;
  const float bulk = build.bulk;
  const float objectDepth = build.objectDepth;
  const PlayerLod lod = build.lod;
  const auto [hip, knee, ankle] = joints;
  // Thigh: the shorts leg over the top, bare above the knee.
  const Vec3 hem = RenderMath::lerp(hip, knee, P::SHORTS_LEG_SHARE);
  if (lod == PlayerLod::FAR)
  {
    state.addSegment(hip, knee, P::THIGH_TOP * bulk, P::THIGH_BOTTOM * bulk,
                     kit.shorts, shinHint, objectDepth, lod);
    state.addSegment(knee, ankle, P::CALF_TOP * bulk,
                     P::ANKLE_HALF_WIDTH * bulk, kit.socks, shinHint,
                     objectDepth, lod);
    return;
  }
  state.addSegment(hip, hem, P::SHORTS_LEG_TOP * bulk, P::SHORTS_LEG_HEM * bulk,
                   kit.shorts, shinHint, objectDepth, lod);
  state.addSegment(hem, knee, P::THIGH_MIDDLE * bulk, P::THIGH_BOTTOM * bulk,
                   build.look.skin, shinHint, objectDepth, lod);
  // Socks pulled up to the knee with a turned-down band.
  const Vec3 band = RenderMath::lerp(knee, ankle, P::SOCK_BAND_SHARE);
  if (lod == PlayerLod::NEAR)
  {
    state.addSegment(knee, band, P::CALF_TOP * bulk * 1.06F,
                     P::CALF_TOP * bulk * 1.08F, kit.trim, shinHint,
                     objectDepth, lod);
    state.addSegment(band, ankle, P::CALF_TOP * bulk,
                     P::ANKLE_HALF_WIDTH * bulk, kit.socks, shinHint,
                     objectDepth, lod);
  }
  else
  {
    state.addSegment(knee, ankle, P::CALF_TOP * bulk,
                     P::ANKLE_HALF_WIDTH * bulk, kit.socks, shinHint,
                     objectDepth, lod);
  }
  addPlayerBoot(state, build, ankle, footForward);
}

/** Solves both knees onto the ankle targets, then draws the two legs. */
void addPlayerLegs(auto& state, const FigureBuild& build,
                   const LegTargets& legs, const AnimationSlot& slot,
                   const BodyFrame& frame)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  const float scale = build.scale;
  const float reach = (P::THIGH_LENGTH + P::SHIN_LENGTH) * scale * 0.995F;
  std::array<LegJoints, 2> joints{};
  std::array<float, 2> heel{};
  const Vec3 kneePole = frame.forward + frame.up * 0.15F;
  for (std::size_t index = 0; index < 2; ++index)
  {
    Vec3 target = legs.ankle[index];
    const float footYaw = slot.feet[index].yaw;
    const Vec3 footForward{
        .x = std::cos(footYaw), .y = std::sin(footYaw), .z = 0.0F};
    if (legs.planted[index])
    {
      heel[index] = PlayerRig::rollOntoToes(target, legs.hip[index],
                                            footForward, R::TOE_LENGTH * scale,
                                            reach, R::MAX_HEEL_ANGLE);
    }
    const PlayerRig::TwoBone leg = PlayerRig::solveTwoBone(
        legs.hip[index], target, P::THIGH_LENGTH * scale,
        P::SHIN_LENGTH * scale, kneePole);
    joints[index] = {
        .hip = legs.hip[index], .knee = leg.middle, .ankle = leg.end};
  }

  const Vec3 shinHint = frame.side;
  for (std::size_t index = 0; index < 2; ++index)
  {
    const Vec3 footForward = drawnFootForward(slot.feet[index].yaw,
                                              legs.planted[index], heel[index]);
    if (state.figure != nullptr)
    {
      state.figure->hip[index] = joints[index].hip;
      state.figure->knee[index] = joints[index].knee;
      state.figure->ankle[index] = joints[index].ankle;
      state.figure->footForward[index] = footForward;
      continue;
    }
    addPlayerLeg(state, build, joints[index], footForward, shinHint);
  }
}

void addPlayerHips(auto& state, const FigureBuild& build, Vec3 hips, Vec3 waist,
                   const BodyFrame& frame)
{
  if (state.figure != nullptr)
  {
    return;
  }
  using P = Tuning::Player;
  const float bulk = build.bulk;
  const float scale = build.scale;
  if (build.lod == PlayerLod::FAR)
  {
    state.addSegment(hips - frame.up * (P::SHORTS_HALF_HEIGHT * scale), waist,
                     P::SHORTS_HALF_WIDTH * bulk, P::SHORTS_HALF_WIDTH * bulk,
                     build.kit.shorts, frame.forward, build.objectDepth,
                     build.lod);
    return;
  }
  state.orientedBox(hips, frame.forward * (P::SHORTS_HALF_DEPTH * bulk),
                    frame.side * (P::SHORTS_HALF_WIDTH * bulk),
                    frame.up * (P::SHORTS_HALF_HEIGHT * scale),
                    build.kit.shorts, build.objectDepth);
}

/** A chamfered section: rounder flanks, a broad flat back for the print. */
void addRoundedTorso(auto& state, const FigureBuild& build,
                     const TorsoFrame& frame)
{
  using P = Tuning::Player;
  constexpr std::array<std::array<float, 2>, P::TORSO_SIDES> SECTION{{
      {0.72F, 1.0F},
      {1.0F, 0.55F},
      {1.0F, -0.55F},
      {0.72F, -1.0F},
      {-0.72F, -1.0F},
      {-1.0F, -0.55F},
      {-1.0F, 0.55F},
      {-0.72F, 1.0F},
  }};
  std::array<Vec3, P::TORSO_SIDES> lower{};
  std::array<Vec3, P::TORSO_SIDES> middle{};
  std::array<Vec3, P::TORSO_SIDES> upper{};
  const Vec3 ribs =
      frame.waist + frame.up * (P::TORSO_LENGTH * P::RIB_SHARE * build.scale);
  for (std::size_t corner = 0; corner < SECTION.size(); ++corner)
  {
    const auto ring = [&](Vec3 centre, float width, float depth)
    {
      return centre + frame.side * (SECTION[corner][0] * width * build.bulk) +
             frame.forward * (SECTION[corner][1] * depth * build.bulk);
    };
    lower[corner] = ring(frame.waist, P::WAIST_HALF_WIDTH, P::WAIST_HALF_DEPTH);
    middle[corner] = ring(ribs, P::RIB_HALF_WIDTH, P::CHEST_HALF_DEPTH);
    upper[corner] =
        ring(frame.chest, P::CHEST_HALF_WIDTH, P::CHEST_HALF_DEPTH * 0.9F);
  }
  state.addPrism(lower, middle, build.kit.shirt, build.objectDepth, false,
                 false);
  state.addPrism(middle, upper, build.kit.shirt, build.objectDepth, false,
                 true);
}

void addBoxTorso(auto& state, const FigureBuild& build, const TorsoFrame& frame)
{
  using P = Tuning::Player;
  std::array<Vec3, 8> torso{};
  for (std::size_t corner = 0; corner < 8; ++corner)
  {
    const bool upper = (corner & 4U) != 0U;
    const float depth =
        (upper ? P::CHEST_HALF_DEPTH : P::WAIST_HALF_DEPTH) * build.bulk;
    const float width =
        (upper ? P::CHEST_HALF_WIDTH : P::WAIST_HALF_WIDTH) * build.bulk;
    torso[corner] = (upper ? frame.chest : frame.waist) +
                    frame.forward * ((corner & 1U) != 0U ? depth : -depth) +
                    frame.side * ((corner & 2U) != 0U ? width : -width);
  }
  state.addBox(torso, build.kit.shirt, build.objectDepth);
}

void addPlayerTorso(auto& state, const FigureBuild& build,
                    const TorsoFrame& frame)
{
  if (state.figure != nullptr)
  {
    return;
  }
  if (build.lod == PlayerLod::NEAR)
  {
    addRoundedTorso(state, build, frame);
  }
  else
  {
    addBoxTorso(state, build, frame);
  }
}

/** Where the hands reach for, and how far the arms give in to it. */
struct ArmReach
{
  std::array<Vec3, 2> hand{};
  float weight = 0.0F;
};

/** What decides where the hands go this frame. */
struct ArmCue
{
  PlayerRig::Action action;
  GoalMood mood;
  bool celebrating = false;
  float eventWeight = 0.0F;
  Vec3 root;
  float scale = 1.0F;
};

/** Both hands over the head; the throw whips them forward. */
ArmReach throwInReach(auto& state, const MatchRenderPlayer& player,
                      const AnimationSlot& slot, const TorsoFrame& torso,
                      const Vec3& headCentre, const ArmCue& cue)
{
  using R = Tuning::Rig;
  const float scale = cue.scale;
  const bool throwing = slot.event == PlayerRig::Event::THROW;
  const float throwShare =
      throwing
          ? std::clamp(slot.eventSeconds / R::THROW_WHIP_SECONDS, 0.0F, 1.0F)
          : 0.0F;
  const Vec3 grip =
      headCentre + torso.up * (R::THROW_GRIP_UP * scale) +
      torso.forward * ((R::THROW_GRIP_BACK +
                        (R::THROW_RELEASE_FORWARD - R::THROW_GRIP_BACK) *
                            PlayerRig::smoothStep(throwShare)) *
                       scale);
  if (state.heldBy == &player)
  {
    state.heldBallWorld = grip + torso.up * (0.02F * scale);
    state.heldBallPlaced = true;
  }
  return {.hand = {grip + torso.side * (R::HAND_GRIP_HALF * scale),
                   grip - torso.side * (R::HAND_GRIP_HALF * scale)},
          .weight = throwing ? cue.eventWeight : 1.0F};
}

/** The ball gathered into the chest. */
ArmReach keeperHoldReach(auto& state, const MatchRenderPlayer& player,
                         const AnimationSlot& slot, const TorsoFrame& torso,
                         float scale)
{
  using R = Tuning::Rig;
  const Vec3 grip = torso.chest - torso.up * (R::KEEPER_GRIP_DOWN * scale) +
                    torso.forward * (R::KEEPER_GRIP_FORWARD * scale);
  if (state.heldBy == &player)
  {
    state.heldBallWorld = grip;
    state.heldBallPlaced = true;
  }
  return {.hand = {grip + torso.side * (R::HAND_GRIP_HALF * scale),
                   grip - torso.side * (R::HAND_GRIP_HALF * scale)},
          .weight = slot.holdBlend};
}

ArmReach armReachFor(auto& state, const MatchRenderPlayer& player,
                     const AnimationSlot& slot, const TorsoFrame& torso,
                     const ArmCue& cue)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  const float scale = cue.scale;
  const bool keeper = player.isGoalkeeper;
  const float heightMetres = playerHeightMetres(player);
  const Vec3 headCentre = torso.chest + torso.up * (P::NECK_LENGTH * scale);
  if (cue.action == PlayerRig::Action::THROW_IN ||
      slot.event == PlayerRig::Event::THROW)
  {
    return throwInReach(state, player, slot, torso, headCentre, cue);
  }
  if (keeper && slot.holdBlend > 0.01F)
  {
    return keeperHoldReach(state, player, slot, torso, scale);
  }
  const Vec3 ballWorld = state.ballWorld;
  if (keeper && state.livePlay && state.heldBy == nullptr &&
      ballWorld.z >
          heightMetres * MatchTuning::Goalkeeper::SHOULDER_HEIGHT_SHARE &&
      PlayerRig::flatDistance(ballWorld, cue.root) <
          heightMetres * MatchTuning::Goalkeeper::HAND_REACH_HEIGHT_SHARE)
  {
    return {.hand = {ballWorld + torso.side * (R::HAND_GRIP_HALF * scale),
                     ballWorld - torso.side * (R::HAND_GRIP_HALF * scale)},
            .weight = 1.0F};
  }
  if (cue.mood == GoalMood::DEJECTED && cue.celebrating && slot.handsOnHead)
  {
    const Vec3 top = headCentre + torso.up * (P::HEAD_RADIUS * 0.8F * scale);
    return {.hand = {top + torso.side * (0.09F * scale),
                     top - torso.side * (0.09F * scale)},
            .weight = state.celebrationWeight};
  }
  return {};
}

void addPlayerArm(auto& state, const FigureBuild& build,
                  const TorsoFrame& torso, const Pose& pose, std::size_t index,
                  const ArmReach& reach)
{
  using P = Tuning::Player;
  const KitColors& kit = build.kit;
  const ImU32 skin = build.look.skin;
  const float bulk = build.bulk;
  const float scale = build.scale;
  const float objectDepth = build.objectDepth;
  const PlayerLod lod = build.lod;
  const bool keeper = build.keeper;
  const BodyFrame armFrame{
      .up = torso.up, .forward = torso.forward, .side = torso.side};
  const float upperArm = P::UPPER_ARM_LENGTH * scale;
  const float forearm = P::FOREARM_LENGTH * scale;
  const float sideSign = index == 0 ? 1.0F : -1.0F;
  const Vec3 shoulder = torso.chest - torso.up * (P::SHOULDER_DROP * scale) +
                        torso.side * (sideSign * P::SHOULDER_SPREAD * bulk);
  Vec3 elbow = shoulder + limbDirection(armFrame, pose.armSwing[index],
                                        pose.armSpread[index]) *
                              upperArm;
  Vec3 wrist =
      elbow + limbDirection(armFrame, pose.armSwing[index] + pose.elbow[index],
                            pose.armSpread[index]) *
                  forearm;
  if (reach.weight > 0.0F)
  {
    const Vec3 target =
        RenderMath::lerp(wrist, reach.hand[index], reach.weight);
    const PlayerRig::TwoBone arm =
        PlayerRig::solveTwoBone(shoulder, target, upperArm, forearm,
                                torso.side * (sideSign * 0.6F) -
                                    torso.forward * 0.4F - torso.up * 0.3F);
    elbow = arm.middle;
    wrist = arm.end;
  }
  if (state.figure != nullptr)
  {
    state.figure->shoulder[index] = shoulder;
    state.figure->elbow[index] = elbow;
    state.figure->wrist[index] = wrist;
    return;
  }
  // Short sleeves (keepers wear long ones).
  const Vec3 cuff = RenderMath::lerp(shoulder, elbow, P::SLEEVE_SHARE);
  const Vec3 armHint = torso.forward;
  if (lod == PlayerLod::FAR)
  {
    state.addSegment(shoulder, elbow, P::UPPER_ARM_TOP * bulk,
                     P::ELBOW_HALF_WIDTH * bulk, kit.shirt, armHint,
                     objectDepth, lod);
    state.addSegment(elbow, wrist, P::ELBOW_HALF_WIDTH * bulk,
                     P::WRIST_HALF_WIDTH * bulk, keeper ? kit.shirt : skin,
                     armHint, objectDepth, lod);
    return;
  }
  if (keeper)
  {
    state.addSegment(shoulder, elbow, P::UPPER_ARM_TOP * bulk,
                     P::ELBOW_HALF_WIDTH * bulk, kit.shirt, armHint,
                     objectDepth, lod);
    state.addSegment(elbow, wrist, P::ELBOW_HALF_WIDTH * bulk,
                     P::WRIST_HALF_WIDTH * bulk, kit.shirt, armHint,
                     objectDepth, lod);
  }
  else
  {
    state.addSegment(shoulder, cuff, P::UPPER_ARM_TOP * bulk * 1.08F,
                     P::SLEEVE_HEM * bulk, kit.shirt, armHint, objectDepth,
                     lod);
    state.addSegment(cuff, elbow, P::UPPER_ARM_MIDDLE * bulk,
                     P::ELBOW_HALF_WIDTH * bulk, skin, armHint, objectDepth,
                     lod);
    state.addSegment(elbow, wrist, P::ELBOW_HALF_WIDTH * bulk,
                     P::WRIST_HALF_WIDTH * bulk, skin, armHint, objectDepth,
                     lod);
  }
  if (build.detailed)
  {
    const Vec3 handDirection = RenderMath::normalize(wrist - elbow);
    const float half =
        (keeper ? P::GLOVE_HALF_SIZE : P::HAND_HALF_SIZE) * scale;
    state.orientedBox(wrist + handDirection * half, torso.forward * half,
                      torso.side * (half * 0.6F), handDirection * half,
                      build.hands, objectDepth);
  }
}

/** The head, and where the player ended up on screen. */
void addPlayerHead(auto& state, const FigureBuild& build,
                   const MatchRenderPlayer& player, Vec3 headCentre,
                   Vec3 torsoForward, Vec3 root)
{
  using P = Tuning::Player;
  const RenderMath::Projection& projection = state.projection;
  if (ScreenPoint head; build.onScreen && projection.project(headCentre, head))
  {
    const float headPx =
        P::HEAD_RADIUS * build.scale * projection.focalPixels / head.depth;
    ScreenPoint feet;
    projection.project(root, feet);
    state.playersOnScreen.push_back({.player = &player,
                                     .headTop = {head.x, head.y - headPx},
                                     .feet = toImVec(feet),
                                     .depth = head.depth,
                                     .feetDepth = feet.depth});
    if (state.figure != nullptr)
    {
      return;
    }
    Primitive primitive;
    primitive.firstPoint = static_cast<std::uint32_t>(state.points.size());
    primitive.pointCount = 2;
    primitive.kind = PrimitiveKind::HEAD;
    primitive.color = build.look.skin;
    primitive.secondaryColor = build.look.hair;
    const float facing = RenderMath::dot(
        torsoForward, RenderMath::normalize(projection.eye - headCentre));
    primitive.reference =
        static_cast<std::uint32_t>(std::to_underlying(build.look.hairStyle)) |
        (build.look.beard ? HEAD_BEARD_BIT : 0U) |
        (static_cast<std::uint32_t>(
             std::clamp((facing * 0.5F) + 0.5F, 0.0F, 1.0F) * 255.0F)
         << HEAD_FACING_SHIFT);
    primitive.size = headPx;
    state.points.push_back(toImVec(head));
    // Second point: where the face looks on screen (shading and hair side).
    ScreenPoint facePoint;
    state.points.push_back(
        projection.project(headCentre + torsoForward * 0.1F, facePoint)
            ? toImVec(facePoint)
            : toImVec(head));
    state.keys.push_back(
        {.objectDepth = build.objectDepth,
         .localDepth = head.depth,
         .primitive = static_cast<std::uint32_t>(state.primitives.size())});
    state.primitives.push_back(primitive);
  }
}
}  // namespace

void MatchRenderer3D::State::addPlayer(const MatchRenderPlayer& player,
                                       AnimationSlot& slot, float alpha)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  // In a jump, his whole body is lifted (his shadow stays on the ground).
  const Vec3 root = worldOf(
      lerpRenderPosition(player.previousPosition, player.currentPosition,
                         alpha),
      player.previousFeetHeightMetres +
          ((player.currentFeetHeightMetres - player.previousFeetHeightMetres) *
           alpha));
  const FigurePlace place = placeFigure(*this, root + UP * P::HIP_HEIGHT);
  if (!place.wanted)
  {
    return;
  }
  const ScreenPoint& anchor = place.anchor;

  // Out of the sun (a stand's shadow by day) only the sky lights him.
  const LightRig sceneLight = light;
  if (day && geometry.inStandShadow(root))
  {
    light.diffuse = 0.0F;
    light.ambient = Tuning::Day::SHADE_AMBIENT;
  }
  const bool keeper = player.isGoalkeeper;
  const std::size_t kitIndex =
      (player.isHomeTeam ? 0U : 2U) + (keeper ? 1U : 0U);
  const KitColors& kit = kitList[kitIndex];
  const PlayerLook& look = slot.looks;
  const ImU32 skin = look.skin;
  const ImU32 hands = keeper ? gloveColors[kitIndex] : skin;
  const float heightMetres = playerHeightMetres(player);
  const float scale = P::SCALE * heightMetres / P::REFERENCE_HEIGHT_METRES;
  const float pixelHeight =
      heightMetres * projection.focalPixels / anchor.depth;
  const PlayerLod lod = figureLod(pixelHeight);
  const bool detailed = pixelHeight >= P::HAND_MIN_PIXELS;
  // Broad-shouldered or slight: widths vary a little from player to player.
  const float bulk = scale * look.bulk;

  const float yaw = rigYaw(player, alpha);
  const Vec3 forward{.x = std::cos(yaw), .y = std::sin(yaw), .z = 0.0F};
  const Vec3 flatSide{.x = -forward.y, .y = forward.x, .z = 0.0F};
  const float stride = slot.stride;
  const GoalMood mood = goalMoodFor(player);
  const bool celebrating = mood != GoalMood::NONE && celebrationWeight > 0.0F;

  // --- action -------------------------------------------------------------
  PlayerRig::ActionInput actionInput;
  actionInput.speed = slot.gaitSpeed;
  actionInput.turnRate = slot.turnRate;
  actionInput.event = slot.event;
  actionInput.goalkeeper = keeper;
  actionInput.diving = slot.diveBlend > 0.5F;
  actionInput.holding = slot.holdBlend > 0.5F;
  actionInput.keeperSet = slot.setBlend > 0.5F;
  actionInput.throwIn = heldBy == &player && !keeper;
  actionInput.mood = actionMood(celebrating, mood);
  const PlayerRig::Action action = PlayerRig::selectAction(actionInput);

  // --- upper-body pose ------------------------------------------------------
  // Walk, jog and sprint blend with the smoothed speed; below a walk the
  // swing fades into the idle stance. Arms swing against the planted legs.
  const Tuning::Gait::Shape gait = gaitShape(slot.gaitSpeed);
  const float motion =
      std::clamp(slot.gaitSpeed / Tuning::Gait::WALK.speed, 0.0F, 1.0F);
  Pose pose = runPose(slot, player, gait, motion, root, forward);
  if (collecting && !reducedMotion)
  {
    pose = livingPose(pose, slot, motion, root, forward, elapsedSeconds);
  }

  // Timed ball actions: weight of the curve that owns the acting leg.
  const float eventTime = slot.eventSeconds;
  const float eventWeight = eventEnvelope(slot.event, eventTime);
  pose = eventPose(pose, slot, eventTime, eventWeight);

  pose = goalkeeperAndFallenPose(pose, player, slot);
  if (celebrating)
  {
    const float hop = reducedMotion
                          ? 0.0F
                          : celebrationHop(elapsedSeconds, stride, look.seed);
    pose = mixPose(pose, reactionPose(pose, mood, hop), celebrationWeight);
  }

  const bool began = actionBegan(slot, elapsedSeconds, frameSeconds);
  if (began)
  {
    slot.easePose = slot.shownPose;
  }
  pose = mixPose(pose, slot.easePose, easeWeight(slot));
  slot.shownPose = pose;

  // --- skeleton -----------------------------------------------------------
  // Running drops the pelvis while a foot is down and floats it in flight;
  // walking vaults over the stance leg.
  // Off his feet he neither bobs nor crouches.
  const float onFeet = 1.0F - slot.diveBlend;
  const float bobSign = slot.duty > 0.5F ? 1.0F : -1.0F;
  const float bob =
      bobSign * motion * gait.bob * onFeet *
      std::cos(2.0F * (slot.phase - std::numbers::pi_v<float> * slot.duty));
  const float crouch = R::RUN_CROUCH * slot.stride * onFeet;
  const float roll = pose.turnRoll + pose.bodyRoll;
  const Vec3 bodyUp = UP * std::cos(roll) + flatSide * std::sin(roll);
  const Vec3 bodySide = flatSide * std::cos(roll) - UP * std::sin(roll);
  float pelvisHeight =
      (P::HIP_HEIGHT - pose.hipDrop - crouch + bob + pose.lift) * scale;
  // Sink just enough that a foot planted out in front stays reachable.
  if (pose.lift <= 0.01F && slot.diveBlend < 0.05F)
  {
    pelvisHeight = reachablePelvisHeight(pelvisHeight, slot, root, forward,
                                         flatSide, scale);
  }
  // Stepping into a strike or a block: the body leans out towards a ball
  // beyond easy reach (drawn only; the player stays where the engine has
  // him).
  const Vec3 lunge = strikeLunge(slot, root, eventWeight, scale);
  // Dives and falls turn about the hips, which stay over the player's place;
  // their height above the turf is all in pose.lift.
  const Vec3 pelvis = root + lunge + UP * pelvisHeight;
  const float objectDepth = anchor.depth;

  // Leg targets: the planted (or swinging) feet, lifted with the body when
  // airborne, bent by the keeper's dive, and handed to the kick or tackle
  // curve while one plays.
  const BodyFrame legFrame{.up = bodyUp, .forward = forward, .side = bodySide};
  LegTargets legs = legTargets(slot, pose, legFrame, pelvis, root, scale);
  if (eventWeight > 0.0F)
  {
    applyActionLeg(legs, slot, eventWeight, pelvis, scale);
  }
  easeLegs(legs, slot, began, pelvis, R::ANKLE_HEIGHT * scale);

  // --- legs ---------------------------------------------------------------
  const FigureBuild build{.kit = kit,
                          .look = look,
                          .hands = hands,
                          .scale = scale,
                          .bulk = bulk,
                          .objectDepth = objectDepth,
                          .lod = lod,
                          .keeper = keeper,
                          .detailed = detailed,
                          .onScreen = place.onScreen};
  if (collecting)
  {
    figure = &scene.figures.emplace_back();
  }
  addPlayerLegs(*this, build, legs, slot,
                {.up = bodyUp, .forward = forward, .side = bodySide});

  // --- pelvis and torso
  // -------------------------------------------------------
  const Vec3 twistedForward =
      forward * std::cos(pose.twist) + bodySide * std::sin(pose.twist);
  const Vec3 twistedSide =
      bodySide * std::cos(pose.twist) - forward * std::sin(pose.twist);
  const Vec3 torsoUp =
      bodyUp * std::cos(pose.lean) + twistedForward * std::sin(pose.lean);
  const Vec3 torsoForward =
      twistedForward * std::cos(pose.lean) - bodyUp * std::sin(pose.lean);
  const Vec3 torsoSide = RenderMath::normalize(twistedSide);
  const Vec3 hips =
      pelvis + bodyUp * ((P::SHORTS_HEIGHT - P::HIP_HEIGHT) * scale);
  const Vec3 waist =
      pelvis + bodyUp * ((P::TORSO_BASE - P::HIP_HEIGHT) * scale);
  const Vec3 chest = waist + torsoUp * (P::TORSO_LENGTH * scale);
  const TorsoFrame torso{.chest = chest,
                         .waist = waist,
                         .up = torsoUp,
                         .forward = torsoForward,
                         .side = torsoSide};
  addPlayerHips(*this, build, hips, waist,
                {.up = bodyUp, .forward = forward, .side = bodySide});
  addPlayerTorso(*this, build, torso);
  if (figure == nullptr)
  {
    if (detailed)
    {
      orientedBox(chest, torsoForward * (P::COLLAR_HALF_SIZE * scale),
                  torsoSide * (P::COLLAR_HALF_SIZE * scale),
                  torsoUp * (P::COLLAR_HALF_HEIGHT * scale), kit.trim,
                  objectDepth);
    }
    if (lod != PlayerLod::FAR)
    {
      addBackPrint(slot, kitIndex, waist, torsoUp, torsoForward, torsoSide,
                   scale, objectDepth);
    }
  }

  // --- arms -----------------------------------------------------------------
  const Vec3 headCentre = chest + torsoUp * (P::NECK_LENGTH * scale);
  const ArmReach armReach = armReachFor(*this, player, slot, torso,
                                        {.action = action,
                                         .mood = mood,
                                         .celebrating = celebrating,
                                         .eventWeight = eventWeight,
                                         .root = root,
                                         .scale = scale});
  for (std::size_t index = 0; index < 2; ++index)
  {
    addPlayerArm(*this, build, torso, pose, index, armReach);
  }

  // --- neck and head ---------------------------------------------------------
  if (figure == nullptr && lod == PlayerLod::NEAR)
  {
    addSegment(chest - torsoUp * (0.02F * scale),
               headCentre - torsoUp * (P::HEAD_RADIUS * 0.6F * scale),
               P::NECK_HALF_WIDTH * scale, P::NECK_HALF_WIDTH * scale * 0.9F,
               shadeColor(skin, 0.9F), torsoForward, objectDepth, lod);
  }
  addPlayerHead(*this, build, player, headCentre, torsoForward, root);
  if (figure != nullptr)
  {
    figure->root = {.x = root.x, .y = root.y, .z = 0.0F};
    figure->pelvis = pelvis;
    figure->up = bodyUp;
    figure->forward = forward;
    figure->side = bodySide;
    figure->waist = waist;
    figure->chest = chest;
    figure->headCentre = headCentre;
    figure->torsoUp = torsoUp;
    figure->torsoForward = torsoForward;
    figure->torsoSide = torsoSide;
    // The head follows the ball; off it, he checks over his shoulder.
    using L = Tuning::Life;
    HeadTurn turn =
        headTurnTo(ballWorld, headCentre, torsoUp, torsoForward, torsoSide);
    const float own = static_cast<float>(look.seed % 991U) * 0.113F;
    const float cycle = (elapsedSeconds / L::SCAN_SECONDS) + own;
    const bool nearBall = PlayerRig::flatDistance(root, ballWorld) < 6.0F;
    figure->lookAt = ballWorld;
    if (!reducedMotion && !nearBall && !keeper && !celebrating &&
        cycle - std::floor(cycle) < L::SCAN_SHARE)
    {
      const bool leftwards = std::sin(std::floor(cycle) * 12.9F + own) > 0.0F;
      turn = {.yaw = leftwards ? L::SCAN_YAW : -L::SCAN_YAW, .pitch = 0.0F};
      figure->lookAt =
          headCentre + (turned(torsoForward, torsoUp, turn.yaw) * 20.0F);
    }
    if (celebrating)
    {
      const bool down = mood == GoalMood::DEJECTED;
      turn.yaw *= 1.0F - (0.7F * celebrationWeight);
      turn.pitch =
          std::lerp(turn.pitch, down ? -0.50F : 0.15F, celebrationWeight);
      figure->joy = (down ? -1.0F : 1.0F) * celebrationWeight;
    }
    const float upright = 1.0F - slot.diveBlend;
    const float follow = RenderMath::dampingFactor(L::HEAD_RATE, frameSeconds);
    slot.headYaw += ((turn.yaw * upright) - slot.headYaw) * follow;
    slot.headPitch += ((turn.pitch * upright) - slot.headPitch) * follow;
    aimHead(*figure, {.yaw = slot.headYaw, .pitch = slot.headPitch});
    const float effort =
        std::clamp(slot.gaitSpeed / L::SPRINT_SPEED, 0.0F, 1.0F);
    slot.breathless = std::clamp(
        slot.breathless +
            (((effort * effort * L::TIRE_RATE) - L::REST_RATE) * frameSeconds),
        0.0F, 1.0F);
    figure->breathless = slot.breathless;
    figure->scale = scale;
    figure->bulk = look.bulk;
    figure->speed = slot.gaitSpeed;
    figure->shirt = kit.shirt;
    figure->trim = kit.trim;
    figure->shorts = kit.shorts;
    figure->socks = kit.socks;
    figure->skin = skin;
    figure->hair = look.hair;
    figure->boots = look.boots;
    figure->hands = hands;
    figure->print = numberColors[kitIndex];
    figure->hairStyle = static_cast<int>(look.hairStyle);
    figure->beard = look.beard;
    figure->goalkeeper = keeper;
    figure->number = slot.number;
    figure->name = slot.backName;
    figure->seed = look.seed;
    figure = nullptr;
  }
  light = sceneLight;
}

namespace
{
/** Where on the shirt's back the print goes. */
struct ShirtBack
{
  Vec3 across;
  Vec3 down;
  std::size_t kitIndex = 0;
  float objectDepth = 0.0F;
};

/** Queues one line of text on the shirt, if it would be readable. */
void printOnShirt(auto& state, const ShirtBack& back, Vec3 middle,
                  float glyphHeight, float minimumPixels, const char* text)
{
  using N = Tuning::Number;
  // Digits and capitals fill ~72% of the font's line height.
  const float lineHeight = glyphHeight / 0.72F;
  ScreenPoint mid;
  ScreenPoint below;
  if (!state.projection.project(middle, mid) ||
      !state.projection.project(middle + back.down * (lineHeight * 0.5F),
                                below))
  {
    return;
  }
  const float linePixels = 2.0F * std::hypot(below.x - mid.x, below.y - mid.y);
  if (linePixels * 0.72F < minimumPixels)
  {
    return;
  }
  const float step = std::round(std::log(linePixels / N::MIN_FONT_SIZE) /
                                std::log(N::FONT_STEP));
  const float fontSize =
      std::clamp(N::MIN_FONT_SIZE * std::pow(N::FONT_STEP, step),
                 N::MIN_FONT_SIZE, N::MAX_FONT_SIZE);
  const ImVec2 size =
      ImGui::GetFont()->CalcTextSizeA(fontSize, FLT_MAX, 0.0F, text);
  if (size.x <= 0.0F || size.y <= 0.0F)
  {
    return;
  }
  const float halfWidth = lineHeight * size.x / size.y * 0.5F;
  ScreenPoint right;
  if (!state.projection.project(middle + back.across * halfWidth, right))
  {
    return;
  }
  Primitive primitive;
  primitive.firstPoint = static_cast<std::uint32_t>(state.points.size());
  primitive.pointCount = 3;
  primitive.kind = PrimitiveKind::TEXT;
  primitive.color = state.numberColors[back.kitIndex];
  primitive.size = fontSize;
  primitive.reference = static_cast<std::uint32_t>(state.texts.size());
  state.texts.push_back(text);
  state.points.push_back(toImVec(mid));
  state.points.push_back(toImVec(right));
  state.points.push_back(toImVec(below));
  // Just in front of the shirt's back face.
  state.keys.push_back(
      {.objectDepth = back.objectDepth,
       .localDepth = mid.depth - 0.05F,
       .primitive = static_cast<std::uint32_t>(state.primitives.size())});
  state.primitives.push_back(primitive);
}
}  // namespace

void MatchRenderer3D::State::addBackPrint(const AnimationSlot& slot,
                                          std::size_t kitIndex, Vec3 waist,
                                          Vec3 torsoUp, Vec3 torsoForward,
                                          Vec3 bodySide, float scale,
                                          float objectDepth)
{
  using N = Tuning::Number;
  using P = Tuning::Player;
  if (slot.number <= 0)
  {
    return;
  }
  const float backDepth =
      ((P::WAIST_HALF_DEPTH + P::CHEST_HALF_DEPTH) * 0.5F * scale) + 0.004F;
  const Vec3 centre =
      waist + torsoUp * (N::CENTRE_UP * scale) - torsoForward * backDepth;
  if (const Vec3 toEye = RenderMath::normalize(projection.eye - centre);
      RenderMath::dot(torsoForward * -1.0F, toEye) < N::MIN_FACING)
  {
    return;
  }
  // Seen from behind, the player's right is the viewer's right.
  const Vec3 across = bodySide * -1.0F;
  const Vec3 down = torsoUp * -1.0F;
  const ShirtBack back{.across = across,
                       .down = down,
                       .kitIndex = kitIndex,
                       .objectDepth = objectDepth};
  const auto number = static_cast<std::size_t>(std::clamp(slot.number, 0, 99));
  printOnShirt(*this, back, centre, N::HEIGHT * scale, N::MIN_PIXELS,
               NUMBER_TEXT[number].data());
  if (!slot.backName.empty())
  {
    printOnShirt(
        *this, back,
        centre + torsoUp *
                     ((N::HEIGHT * 0.5F + N::NAME_GAP + N::NAME_HEIGHT * 0.5F) *
                      scale),
        N::NAME_HEIGHT * scale, N::NAME_MIN_PIXELS, slot.backName.c_str());
  }
}

void MatchRenderer3D::State::drawBackText(const Primitive& primitive)
{
  // Glyphs laid out once, then mapped onto the shirt with the affine frame
  // (centre, half-width and half-height points) projected for this player.
  const ImVec2* frame = points.data() + primitive.firstPoint;
  const char* text = texts[primitive.reference];
  ImFont* font = ImGui::GetFont();
  const ImVec2 size = font->CalcTextSizeA(primitive.size, FLT_MAX, 0.0F, text);
  if (size.x <= 0.0F || size.y <= 0.0F)
  {
    return;
  }
  const ImVec2 canonical{projection.rect.x, projection.rect.y};
  const ImVec4 unclipped{-1e6F, -1e6F, 1e6F, 1e6F};
  const int firstVertex = drawList->VtxBuffer.Size;
  // Two passes a hair apart give the heavy block digits of a real kit.
  const float weight = primitive.size * Tuning::Number::WEIGHT;
  drawList->AddText(font, primitive.size, canonical, primitive.color, text,
                    nullptr, 0.0F, &unclipped);
  drawList->AddText(font, primitive.size, {canonical.x + weight, canonical.y},
                    primitive.color, text, nullptr, 0.0F, &unclipped);
  const float width = size.x + weight;
  const ImVec2 axisX{frame[1].x - frame[0].x, frame[1].y - frame[0].y};
  const ImVec2 axisY{frame[2].x - frame[0].x, frame[2].y - frame[0].y};
  for (int index = firstVertex; index < drawList->VtxBuffer.Size; ++index)
  {
    ImDrawVert& vertex = drawList->VtxBuffer[index];
    const float u = ((vertex.pos.x - canonical.x) / width * 2.0F) - 1.0F;
    const float v = ((vertex.pos.y - canonical.y) / size.y * 2.0F) - 1.0F;
    vertex.pos = {frame[0].x + (axisX.x * u) + (axisY.x * v),
                  frame[0].y + (axisX.y * u) + (axisY.y * v)};
  }
}

namespace
{
/** Goes in for the ball: a slide from further out or at pace, else a block. */
void startChallenge(AnimationSlot& slot, const MatchRenderPlayer& player,
                    Vec3 ballWorld, Vec3 root)
{
  using R = Tuning::Rig;
  const Vec3 toBall = ballWorld - root;
  const bool sliding =
      PlayerRig::flatDistance(ballWorld, root) > R::SLIDE_DISTANCE ||
      player.speedMetresPerSecond > R::SLIDE_SPEED;
  slot.event = sliding ? PlayerRig::Event::SLIDE : PlayerRig::Event::TACKLE;
  slot.eventSeconds = 0.0F;
  slot.contact = {.x = ballWorld.x, .y = ballWorld.y, .z = 0.0F};
  const float reach = std::hypot(toBall.x, toBall.y);
  slot.eventDirection =
      reach > 0.05F
          ? Vec3{.x = toBall.x / reach, .y = toBall.y / reach, .z = 0.0F}
          : slot.moveDirection;
  const Vec3 side{
      .x = -slot.moveDirection.y, .y = slot.moveDirection.x, .z = 0.0F};
  slot.eventLeg = RenderMath::dot(toBall, side) >= 0.0F ? 0U : 1U;
}

/** The kind of strike that sent the ball away. */
PlayerRig::Event strikeEvent(const MatchRenderBall& ball, bool goalkeeper)
{
  using enum PlayerRig::Event;
  using Kk = Tuning::Kick;
  if (ball.fromThrowIn)
  {
    return THROW;
  }
  if (ball.previousHeightMetres >= Kk::HEADER_HEIGHT && !goalkeeper)
  {
    return HEADER;
  }
  if (ball.isShot)
  {
    return SHOT;
  }
  if (ball.isAerialDelivery || ball.currentHeightMetres > Kk::LOFT_HEIGHT)
  {
    return CROSS;
  }
  return PASS;
}

/** The preferred foot, unless the ball sits well over on the other side. */
std::size_t strikingLeg(float leftOffset, bool leftFooted)
{
  if (leftOffset > Tuning::Kick::WRONG_FOOT_METRES)
  {
    return 0U;
  }
  if (leftOffset < -Tuning::Kick::WRONG_FOOT_METRES)
  {
    return 1U;
  }
  return leftFooted ? 0U : 1U;
}
}  // namespace

void MatchRenderer3D::State::detectTouches(const MatchRenderSnapshot& snapshot)
{
  using Kk = Tuning::Kick;
  using R = Tuning::Rig;
  const MatchRenderBall& ball = snapshot.ball;
  const float alpha = snapshot.interpolationAlpha;

  // Tackles: a player's challenge cooldown only jumps up when he goes in.
  for (std::size_t index = 0; index < snapshot.players.size(); ++index)
  {
    const MatchRenderPlayer& player = snapshot.players[index];
    AnimationSlot& slot = slots[index];
    const bool challenged = player.tackleCooldown >
                            slot.lastTackleCooldown + R::TACKLE_COOLDOWN_RISE;
    slot.lastTackleCooldown = player.tackleCooldown;
    if (!challenged || !livePlay || !player.onPitch)
    {
      continue;
    }
    if (slot.event != PlayerRig::Event::NONE &&
        slot.event != PlayerRig::Event::TACKLE)
    {
      continue;
    }
    const Vec3 root = worldOf(lerpRenderPosition(
        player.previousPosition, player.currentPosition, alpha));
    startChallenge(slot, player, ballWorld, root);
  }

  // Kicks: the kicker's lockout is reset on every strike and only counts
  // down otherwise, so a rise marks the step the ball left his foot.
  const bool struck = ball.kickerLockout > lastKickerLockout + 1e-4F;
  lastKickerLockout = ball.kickerLockout;
  if (!struck || (ball.kicker == nullptr))
  {
    return;
  }
  // A miscontrol also locks the player out, for less time: no kick pose.
  if (ball.kickerLockout < MatchTuning::Passing::KICKER_LOCKOUT_SECONDS - 0.01F)
  {
    return;
  }
  for (std::size_t index = 0; index < snapshot.players.size(); ++index)
  {
    const MatchRenderPlayer& player = snapshot.players[index];
    if (player.player != ball.kicker)
    {
      continue;
    }
    AnimationSlot& slot = slots[index];
    const Vec3 from = worldOf(ball.previousPosition, ball.previousHeightMetres);
    const Vec3 to = worldOf(ball.currentPosition, ball.currentHeightMetres);
    const Vec3 flight{.x = to.x - from.x, .y = to.y - from.y, .z = 0.0F};
    const float flightLength = RenderMath::length(flight);
    if (flightLength > Kk::TELEPORT_METRES)
    {
      return;
    }
    slot.event = strikeEvent(ball, player.isGoalkeeper);
    slot.eventSeconds = 0.0F;
    slot.contact = from;
    slot.eventDirection = flightLength > 1e-3F ? flight * (1.0F / flightLength)
                                               : slot.moveDirection;
    const Vec3 root = worldOf(lerpRenderPosition(
        player.previousPosition, player.currentPosition, alpha));
    const float yaw = RenderMath::worldYawFromFacing(RenderMath::lerpAngle(
        player.previousFacingAngle, player.currentFacingAngle, alpha));
    const Vec3 left{.x = -std::sin(yaw), .y = std::cos(yaw), .z = 0.0F};
    const float offset = RenderMath::dot(from - root, left);
    slot.eventLeg = strikingLeg(offset, slot.leftFooted);
    return;
  }
}

namespace
{
/** The latest goal among the last events, or null. */
const MatchEvent* lastGoalEvent(const std::vector<MatchEvent>& events)
{
  using enum MatchEventType;
  const std::size_t oldest = events.size() > 64 ? events.size() - 64 : 0;
  for (std::size_t index = events.size(); index-- > oldest;)
  {
    const MatchEvent& event = events[index];
    if (event.type == GOAL || event.type == OWN_GOAL)
    {
      return &event;
    }
  }
  return nullptr;
}
}  // namespace

void MatchRenderer3D::State::updateGoalMoment(
    const MatchRenderSnapshot& snapshot)
{
  using C = Tuning::Celebration;
  if (const bool scoring = snapshot.state == MatchState::GOAL; !scoring)
  {
    goal.active = false;
    celebrationWeight = 0.0F;
    crowdCelebration = 0.0F;
    return;
  }
  if (!goal.active)
  {
    goal = GoalMomentState{};
    goal.active = true;
    goal.byHome = snapshot.goalScoredByHome;
    // The goal the ball is nearest to took it, whichever way teams play.
    goal.goalIndex = ballWorld.x < LENGTH * 0.5F ? 0U : 1U;
    goal.impact = {
        .x = goal.goalIndex == 0 ? -Tuning::Goal::BASE_DEPTH * 0.7F
                                 : LENGTH + (Tuning::Goal::BASE_DEPTH * 0.7F),
        .y = std::clamp(ballWorld.y, WIDTH * 0.5F - Tuning::Goal::WIDTH * 0.5F,
                        WIDTH * 0.5F + Tuning::Goal::WIDTH * 0.5F),
        .z = std::clamp(ballWorld.z, 0.3F, Tuning::Goal::HEIGHT - 0.3F)};
    if (snapshot.events != nullptr)
    {
      if (const MatchEvent* event = lastGoalEvent(*snapshot.events);
          event != nullptr)
      {
        goal.ownGoal = event->type == MatchEventType::OWN_GOAL;
        goal.scorer = event->primaryPlayerId;
        goal.minute = MatchClock::minuteLabel(event->timeMinute, event->period,
                                              event->addedMinute > 0.0F);
      }
    }
    for (const MatchRenderPlayer& player : snapshot.players)
    {
      if (!goal.ownGoal && (player.player != nullptr) &&
          player.player->getId() == goal.scorer)
      {
        goal.scorerName = player.player->getName();
      }
    }
  }
  goal.shownSeconds += frameSeconds;
  goal.celebrationSeconds =
      std::max(0.0F, snapshot.goalCelebrationDuration -
                         snapshot.goalCelebrationRemaining);
  const auto envelope = [](float seconds, float hold)
  {
    const float in = std::clamp(seconds / 0.6F, 0.0F, 1.0F);
    const float out =
        std::clamp(1.0F - ((seconds - hold) / C::FADE_SECONDS), 0.0F, 1.0F);
    return std::min(in, out);
  };
  celebrationWeight = envelope(goal.celebrationSeconds, C::PLAYER_SECONDS);
  crowdCelebration = envelope(goal.celebrationSeconds, C::CROWD_SECONDS);
}

void MatchRenderer3D::State::drawGoalSting(const MatchRenderSnapshot& snapshot)
{
  // A broadcast lower third in the style of the focus HUD chips: a club
  // colour bar, the goal call and score, then the scorer and minute.
  using S = Tuning::Sting;
  if (!goal.active || goal.shownSeconds > S::SECONDS)
  {
    return;
  }
  const float t = goal.shownSeconds;
  const float fadeIn = std::clamp(t / S::FADE_IN_SECONDS, 0.0F, 1.0F);
  const float fadeOut =
      std::clamp((S::SECONDS - t) / S::FADE_OUT_SECONDS, 0.0F, 1.0F);
  const float opacity = std::min(fadeIn, fadeOut);
  if (opacity <= 0.0F)
  {
    return;
  }
  const float ease = 1.0F - ((1.0F - fadeIn) * (1.0F - fadeIn));
  const float slide = reducedMotion ? 0.0F : (1.0F - ease) * S::SLIDE_EM;

  ImFont* font = ImGui::GetFont();
  const float em = ImGui::GetFontSize();
  const float titleSize = em * S::TITLE_SCALE;
  const float padding = em * S::PADDING_EM;
  const char* call = LOC("MATCH_GOAL_BANNER");
  std::array<char, 16> score{};
  std::format_to_n(score.data(), score.size() - 1, "{} - {}",
                   snapshot.homeScore, snapshot.awayScore);
  // Scorer and minute in a fixed buffer: no allocation per frame.
  std::array<char, 96> detail{};
  std::format_to_n(detail.data(), detail.size() - 1, "{}{}{}",
                   goal.scorerName.c_str(),
                   goal.scorerName.empty() || goal.minute.empty() ? "" : "  ",
                   goal.minute.c_str());
  const bool hasDetail = detail[0] != '\0';
  const ImVec2 callSize = font->CalcTextSizeA(titleSize, FLT_MAX, 0.0F, call);
  const ImVec2 scoreSize =
      font->CalcTextSizeA(titleSize, FLT_MAX, 0.0F, score.data());
  const ImVec2 detailSize =
      font->CalcTextSizeA(em, FLT_MAX, 0.0F, detail.data());
  const float bar = em * S::BAR_EM;
  const float titleWidth = callSize.x + (padding * 2.0F) + scoreSize.x;
  const float width =
      bar + (padding * 2.0F) + std::max(titleWidth, detailSize.x);
  const float height =
      callSize.y + (hasDetail ? detailSize.y : 0.0F) + (padding * 1.5F);
  const float x = projection.rect.x +
                  std::max(padding, (projection.rect.width - width) * 0.5F) -
                  (slide * em);
  const float y = projection.rect.y + projection.rect.height - height -
                  (projection.rect.height * S::BOTTOM_SHARE);
  const auto fade = [opacity](ImU32 color)
  {
    const auto alpha = static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFFU);
    return withAlpha(color, static_cast<std::uint8_t>(alpha * opacity));
  };
  const float rounding = em * S::ROUNDING_EM;
  drawList->AddRectFilled({x, y}, {x + width, y + height}, fade(S::PANEL_COLOR),
                          rounding);
  const KitColors& kit = goal.byHome ? kits.home : kits.away;
  drawList->AddRectFilled({x, y}, {x + bar, y + height}, fade(kit.shirt),
                          rounding, ImDrawFlags_RoundCornersLeft);
  drawList->AddRectFilled({x + (bar * 0.6F), y}, {x + bar, y + height},
                          fade(kit.trim));
  const float textX = x + bar + padding;
  const float textY = y + (padding * 0.75F);
  drawList->AddText(font, titleSize, {textX, textY}, fade(S::CALL_COLOR), call);
  drawList->AddText(font, titleSize,
                    {textX + callSize.x + (padding * 2.0F), textY},
                    fade(S::TEXT_COLOR), score.data());
  if (hasDetail)
  {
    drawList->AddText(font, em, {textX, textY + callSize.y},
                      fade(S::DETAIL_COLOR), detail.data());
  }
}

namespace
{
/** Projects every world point into `screen`; false as soon as one of them is
 * behind the camera. */
bool projectPointSet(const RenderMath::Projection& projection,
                     std::span<const Vec3> world, std::span<ScreenPoint> screen)
{
  for (std::size_t index = 0; index < world.size(); ++index)
  {
    if (!projection.project(world[index], screen[index]))
    {
      return false;
    }
  }
  return true;
}

/** A taut net strand as one point pair, if both ends are in view. */
void addStraightStrand(const RenderMath::Projection& projection,
                       std::vector<ImVec2>& points, Vec3 from, Vec3 to)
{
  ScreenPoint a;
  ScreenPoint b;
  if (!projection.project(from, a) || !projection.project(to, b))
  {
    return;
  }
  points.push_back(toImVec(a));
  points.push_back(toImVec(b));
}

/** A billowing strand as point pairs, cut short where it leaves the view. */
template <typename Displace>
void addRippledStrand(const RenderMath::Projection& projection,
                      std::vector<ImVec2>& points, Vec3 from, Vec3 to,
                      const Displace& displaced)
{
  using R = Tuning::Ripple;
  ScreenPoint a;
  ScreenPoint b;
  if (!projection.project(displaced(from), a))
  {
    return;
  }
  for (int segment = 1; segment <= R::SEGMENTS; ++segment)
  {
    if (const Vec3 point = displaced(RenderMath::lerp(
            from, to,
            static_cast<float>(segment) / static_cast<float>(R::SEGMENTS)));
        !projection.project(point, b))
    {
      return;
    }
    points.push_back(toImVec(a));
    points.push_back(toImVec(b));
    a = b;
  }
}

/** Mesh strands: bilinear lines across the panel in both directions. */
template <typename Strand>
void forEachNetStrand(const Stadium3D::NetPanel& net, const Strand& strand)
{
  const auto bilinear = [&net](float u, float v)
  {
    const Vec3 bottom = RenderMath::lerp(net.corners[0], net.corners[1], u);
    const Vec3 top = RenderMath::lerp(net.corners[3], net.corners[2], u);
    return RenderMath::lerp(bottom, top, v);
  };
  for (int column = 1; column < net.columns; ++column)
  {
    const float u =
        static_cast<float>(column) / static_cast<float>(net.columns);
    strand(bilinear(u, 0.0F), bilinear(u, 1.0F));
  }
  for (int row = 1; row < net.rows; ++row)
  {
    const float v = static_cast<float>(row) / static_cast<float>(net.rows);
    strand(bilinear(0.0F, v), bilinear(1.0F, v));
  }
}

/** The panel's normal, pointing away from the goal mouth. */
Vec3 netOutward(const Stadium3D::NetPanel& net, Vec3 mouth)
{
  Vec3 outward = RenderMath::normalize(RenderMath::cross(
      net.corners[1] - net.corners[0], net.corners[3] - net.corners[0]));
  if (const Vec3 panelCentre = (net.corners[0] + net.corners[2]) * 0.5F;
      RenderMath::dot(outward, panelCentre - mouth) < 0.0F)
  {
    outward = outward * -1.0F;
  }
  return outward;
}
}  // namespace

void MatchRenderer3D::State::addGoals()
{
  using R = Tuning::Ripple;
  for (std::size_t goalIndex = 0; goalIndex < geometry.goals.size();
       ++goalIndex)
  {
    const Stadium3D::Goal& frame = geometry.goals[goalIndex];
    // The net that took the goal billows out from the ball and settles.
    const bool rippling = goal.active && goal.goalIndex == goalIndex &&
                          goal.shownSeconds < R::SECONDS;
    const float age = goal.shownSeconds;
    const Vec3 mouth{.x = goalIndex == 0 ? 0.0F : LENGTH,
                     .y = WIDTH * 0.5F,
                     .z = Tuning::Goal::HEIGHT * 0.5F};
    for (const Stadium3D::NetPanel& net : frame.nets)
    {
      std::array<ScreenPoint, 4> corners{};
      if (!projectPointSet(projection, net.corners, corners))
      {
        continue;
      }
      Primitive primitive;
      primitive.firstPoint = static_cast<std::uint32_t>(points.size());
      primitive.kind = PrimitiveKind::NET;
      primitive.color = Tuning::Goal::NET_FILL_COLOR;
      primitive.secondaryColor = Tuning::Goal::NET_LINE_COLOR;
      for (const ScreenPoint& corner : corners)
      {
        points.push_back(toImVec(corner));
      }
      if (const std::span<ImVec2> quad(points.data() + primitive.firstPoint, 4);
          signedArea(quad) < 0.0F)
      {
        std::ranges::reverse(quad);
      }
      const Vec3 outward = netOutward(net, mouth);
      const auto displaced = [this, age, outward](Vec3 point)
      {
        const float distance = RenderMath::length(point - goal.impact);
        const float push =
            R::AMPLITUDE * std::exp(-R::DECAY * age) *
            std::exp(-distance / R::REACH) *
            std::cos((R::WAVE_NUMBER * distance) - (R::WAVE_SPEED * age));
        return point + outward * push;
      };
      const auto strand = [this, rippling, &displaced](Vec3 from, Vec3 to)
      {
        if (rippling)
        {
          addRippledStrand(projection, points, from, to, displaced);
        }
        else
        {
          addStraightStrand(projection, points, from, to);
        }
      };
      forEachNetStrand(net, strand);
      primitive.pointCount =
          static_cast<std::uint16_t>(points.size() - primitive.firstPoint);
      const float depth = (corners[0].depth + corners[1].depth +
                           corners[2].depth + corners[3].depth) *
                          0.25F;
      keys.push_back(
          {.objectDepth = depth,
           .localDepth = depth,
           .primitive = static_cast<std::uint32_t>(primitives.size())});
      primitives.push_back(primitive);
    }
    for (const auto& support : frame.supports)
    {
      const float depth = projection.depth((support[0] + support[1]) * 0.5F);
      addLine(support[0], support[1], Tuning::Goal::SUPPORT_COLOR,
              Tuning::Goal::POST_SIZE * 0.5F, depth);
    }
    for (const Stadium3D::Box& part : frame.frame)
    {
      const float depth =
          projection.depth((part.corners[0] + part.corners[7]) * 0.5F);
      addBox(part.corners, part.color, depth);
    }
  }
}

void MatchRenderer3D::State::addTrainingGoals(
    const MatchRenderSnapshot& snapshot)
{
  addTrainingGoals(snapshot.pitchGoal);
}

void MatchRenderer3D::State::addTrainingGoals(const PitchGoal& g)
{
  // A training pitch's goals at its own size: posts and bar, and a net
  // (sides, roof and back) behind the line, depth-sorted with the players.
  if (!g.present())
  {
    return;
  }
  using G = Tuning::Goal;
  const float centreY = 0.5F * pitchWidth;
  const float half = g.halfWidth + (0.5F * g.post);
  const float barZ = g.crossbar + (0.5F * g.post);
  const float postHalf = 0.5F * g.post;
  for (const bool right : {false, true})
  {
    const float line = right ? pitchLength : 0.0F;
    const float behind = right ? 1.0F : -1.0F;
    const auto at = [&](float u, float v, float z)
    { return worldOf(PitchPoint{line + (behind * u), centreY + v}, z); };
    // The net: panels from the frame back to the net's depth, its roof
    // dropping a little towards the back.
    const float back = g.netDepth;
    const float backTop =
        std::max(0.3F * g.crossbar, g.crossbar - (0.25F * back));
    const std::array<std::array<Vec3, 4>, 4> panels{
        {{at(0, -half, 0), at(back, -half, 0), at(back, -half, backTop),
          at(0, -half, barZ)},
         {at(0, half, 0), at(back, half, 0), at(back, half, backTop),
          at(0, half, barZ)},
         {at(0, -half, barZ), at(back, -half, backTop), at(back, half, backTop),
          at(0, half, barZ)},
         {at(back, -half, 0), at(back, half, 0), at(back, half, backTop),
          at(back, -half, backTop)}}};
    for (const auto& panel : panels)
    {
      std::array<ScreenPoint, 4> screen{};
      if (!projectPointSet(projection, panel, screen))
      {
        continue;
      }
      const float depth = (screen[0].depth + screen[1].depth + screen[2].depth +
                           screen[3].depth) *
                          0.25F;
      addPolygon(screen, G::NET_FILL_COLOR, depth, depth);
      // A few strands along the panel, so it reads as netting.
      for (int strand = 1; strand < 4; ++strand)
      {
        const float t = static_cast<float>(strand) / 4.0F;
        addLine(RenderMath::lerp(panel[0], panel[1], t),
                RenderMath::lerp(panel[3], panel[2], t), G::NET_LINE_COLOR,
                0.01F, depth);
      }
    }
    // The frame: two posts and the bar, white boxes.
    for (const float side : {-half, half})
    {
      const Vec3 centre = at(0, side, 0.5F * barZ);
      orientedBox(centre, Vec3{.x = postHalf, .y = 0, .z = 0},
                  Vec3{.x = 0, .y = postHalf, .z = 0},
                  Vec3{.x = 0, .y = 0, .z = (0.5F * barZ) + postHalf},
                  G::POST_COLOR, projection.depth(centre));
    }
    const Vec3 bar = at(0, 0, barZ);
    orientedBox(bar, Vec3{.x = postHalf, .y = 0, .z = 0},
                Vec3{.x = 0, .y = half + postHalf, .z = 0},
                Vec3{.x = 0, .y = 0, .z = postHalf}, G::POST_COLOR,
                projection.depth(bar));
  }
}

void MatchRenderer3D::State::drawTrainingGround()
{
  using G = Tuning::Grass;
  constexpr float MARGIN = 5.0F;
  // Plain grass, a shade darker outside the walls, then the pitch.
  const auto quad =
      [this](PitchPoint a, PitchPoint b, float height, ImU32 color)
  {
    const std::array<Vec3, 4> corners{
        worldOf(a, height), worldOf(PitchPoint{b.x, a.y}, height),
        worldOf(b, height), worldOf(PitchPoint{a.x, b.y}, height)};
    const std::array<ImU32, 4> colors{color, color, color, color};
    drawWorldPolygon(corners, colors, false);
  };
  // Lit as the match pitch is (day or floodlit night).
  const float sunlit = day ? Tuning::Day::GRASS_LIGHT : 1.0F;
  const ImU32 outside = shadeColor(G::PITCH_COLOR, sunlit * 0.86F);
  const ImU32 inside = shadeColor(G::PITCH_COLOR, sunlit);
  quad(PitchPoint{-MARGIN, -MARGIN},
       PitchPoint{pitchLength + MARGIN, pitchWidth + MARGIN}, 0.0F, outside);
  quad(PitchPoint{0.0F, 0.0F}, PitchPoint{pitchLength, pitchWidth}, 0.0F,
       inside);
  drawFence();
}

void MatchRenderer3D::State::drawZone(const MatchRenderZone& placed)
{
  // Drawn as a training pitch of its own, its points placed on the ground:
  // a lighter patch of grass, its fence open at its goal mouths, its goals.
  const float groundLength = pitchLength;
  const float groundWidth = pitchWidth;
  const float groundMouth = mouthHalf;
  zone = &placed;
  pitchLength = placed.lengthMetres;
  pitchWidth = placed.widthMetres;
  mouthHalf =
      placed.goal.present() ? placed.goal.halfWidth + placed.goal.post : 0.0F;
  const float sunlit = day ? Tuning::Day::GRASS_LIGHT : 1.0F;
  const ImU32 patch = shadeColor(Tuning::Grass::PITCH_COLOR, sunlit * 1.06F);
  const std::array<Vec3, 4> corners{
      worldOf(PitchPoint{0.0F, 0.0F}), worldOf(PitchPoint{pitchLength, 0.0F}),
      worldOf(PitchPoint{pitchLength, pitchWidth}),
      worldOf(PitchPoint{0.0F, pitchWidth})};
  const std::array<ImU32, 4> colors{patch, patch, patch, patch};
  drawWorldPolygon(corners, colors, false);
  drawFence();
  addTrainingGoals(placed.goal);
  zone = nullptr;
  pitchLength = groundLength;
  pitchWidth = groundWidth;
  mouthHalf = groundMouth;
}

void MatchRenderer3D::State::drawFence()
{
  constexpr float FENCE_HEIGHT = 1.0F;
  // The walls: see-through netting (unlimited height in the engine; drawn
  // as a fence).
  constexpr ImU32 NET = IM_COL32(24, 28, 32, 90);
  constexpr ImU32 RAIL = IM_COL32(24, 28, 32, 220);
  // Along both sides, and along each end either side of its goal mouth.
  const float middle = 0.5F * pitchWidth;
  const std::array<std::array<PitchPoint, 2>, 6> stretches{
      {{PitchPoint{0.0F, 0.0F}, PitchPoint{pitchLength, 0.0F}},
       {PitchPoint{0.0F, pitchWidth}, PitchPoint{pitchLength, pitchWidth}},
       {PitchPoint{0.0F, 0.0F}, PitchPoint{0.0F, middle - mouthHalf}},
       {PitchPoint{0.0F, middle + mouthHalf}, PitchPoint{0.0F, pitchWidth}},
       {PitchPoint{pitchLength, 0.0F},
        PitchPoint{pitchLength, middle - mouthHalf}},
       {PitchPoint{pitchLength, middle + mouthHalf},
        PitchPoint{pitchLength, pitchWidth}}}};
  for (const auto& [a, b] : stretches)
  {
    const std::array<Vec3, 4> panel{worldOf(a), worldOf(b),
                                    worldOf(b, FENCE_HEIGHT),
                                    worldOf(a, FENCE_HEIGHT)};
    const std::array<ImU32, 4> colors{NET, NET, NET, NET};
    drawWorldPolygon(panel, colors, true);
    const std::array<Vec3, 4> rail{
        worldOf(a, FENCE_HEIGHT - 0.04F), worldOf(b, FENCE_HEIGHT - 0.04F),
        worldOf(b, FENCE_HEIGHT), worldOf(a, FENCE_HEIGHT)};
    const std::array<ImU32, 4> railColors{RAIL, RAIL, RAIL, RAIL};
    drawWorldPolygon(rail, railColors, true);
  }
}

void MatchRenderer3D::State::addKit(const MatchRenderSnapshot& snapshot)
{
  const PitchKit::Layout& kit = snapshot.kit;
  // Lines and areas on the grass: thin painted strips.
  constexpr float HALF_LINE = 0.05F;
  const auto strip = [this](PitchPoint from, PitchPoint to, ImU32 color)
  {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float run = std::max(std::hypot(dx, dy), 1e-4F);
    const float nx = -dy / run * HALF_LINE;
    const float ny = dx / run * HALF_LINE;
    constexpr float LIFT = 0.005F;
    const std::array<Vec3, 4> corners{
        worldOf(PitchPoint{from.x + nx, from.y + ny}, LIFT),
        worldOf(PitchPoint{to.x + nx, to.y + ny}, LIFT),
        worldOf(PitchPoint{to.x - nx, to.y - ny}, LIFT),
        worldOf(PitchPoint{from.x - nx, from.y - ny}, LIFT)};
    const std::array<ImU32, 4> colors{color, color, color, color};
    drawWorldPolygon(corners, colors, true);
  };
  for (const PitchKit::Line& line : kit.lines)
  {
    strip(line.from, line.to, line.colour);
  }
  for (const PitchKit::Area& area : kit.areas)
  {
    const PitchPoint a = area.min;
    const PitchPoint b{area.max.x, area.min.y};
    const PitchPoint c = area.max;
    const PitchPoint d{area.min.x, area.max.y};
    strip(a, b, area.colour);
    strip(b, c, area.colour);
    strip(c, d, area.colour);
    strip(d, a, area.colour);
  }
  // Cones as shaded eight-sided solids: a tall cone narrowing to a small
  // tip, or a flat marker disc a little narrower on top.
  constexpr float R = PitchKit::CONE_RADIUS_METRES;
  constexpr std::size_t SIDES = 8;
  for (const PitchKit::Cone& cone : kit.cones)
  {
    const Vec3 base = worldOf(cone.at);
    const bool tall = cone.kind == PitchKit::ConeKind::TALL;
    const float height = tall ? PitchKit::TALL_CONE_HEIGHT_METRES
                              : PitchKit::FLAT_CONE_HEIGHT_METRES;
    const float topRadius = tall ? 0.15F * R : 0.65F * R;
    std::array<Vec3, SIDES> bottom{};
    std::array<Vec3, SIDES> top{};
    for (std::size_t side = 0; side < SIDES; ++side)
    {
      const float angle = TWO_PI * static_cast<float>(side) / SIDES;
      const Vec3 out{.x = std::cos(angle), .y = std::sin(angle), .z = 0.0F};
      bottom[side] = base + out * R;
      top[side] = base + out * topRadius + UP * height;
    }
    addPrism(bottom, top, cone.colour, projection.depth(base + UP * height),
             false, true);
  }
  // Dummies (plan section 21): a pole as a thin post; a mannequin as an
  // eight-sided upright cylinder with a domed top (its solid shape).
  for (const PitchKit::Dummy& dummy : kit.dummies)
  {
    const PitchKit::DummyShape shape = PitchKit::dummyShape(dummy.kind);
    const Vec3 base = worldOf(dummy.at);
    const Vec3 tip = base + UP * shape.height;
    const float depth = projection.depth(base + UP * (0.5F * shape.height));
    if (dummy.kind == PitchKit::DummyKind::POLE)
    {
      addLine(base, tip, dummy.colour, 2.0F * shape.radius, depth);
      continue;
    }
    const auto ring = [&](float radius, float height)
    {
      std::array<Vec3, SIDES> corners{};
      for (std::size_t side = 0; side < SIDES; ++side)
      {
        const float angle = TWO_PI * static_cast<float>(side) / SIDES;
        corners[side] =
            base +
            Vec3{.x = std::cos(angle), .y = std::sin(angle), .z = 0.0F} *
                radius +
            UP * height;
      }
      return corners;
    };
    const float shoulder = shape.height - shape.radius;
    addPrism(ring(shape.radius, 0.0F), ring(shape.radius, shoulder),
             dummy.colour, depth, false, false);
    // The dome: rings at 30 and 60 degrees up the half-sphere, then its top.
    constexpr std::array<float, 4> ANGLES{0.0F, 0.5236F, 1.0472F, 1.5708F};
    for (std::size_t step = 0; step + 1 < ANGLES.size(); ++step)
    {
      const float low = ANGLES[step];
      const float high = ANGLES[step + 1];
      addPrism(ring(shape.radius * std::cos(low),
                    shoulder + (shape.radius * std::sin(low))),
               ring(std::max(shape.radius * std::cos(high), 0.002F),
                    shoulder + (shape.radius * std::sin(high))),
               dummy.colour, depth, false, step + 2 == ANGLES.size());
    }
  }
}

void MatchRenderer3D::State::addCornerFlags()
{
  using C = Tuning::CornerFlag;
  for (const Vec3& base : geometry.cornerFlags)
  {
    const Vec3 top = base + UP * C::POLE_HEIGHT;
    const float depth = projection.depth(top);
    addLine(base, top, C::POLE_COLOR, C::POLE_WIDTH, depth);
    // The flag streams away from the pitch and ripples gently.
    const Vec3 outward =
        RenderMath::normalize(Vec3{.x = base.x < LENGTH * 0.5F ? -1.0F : 1.0F,
                                   .y = base.y < WIDTH * 0.5F ? -1.0F : 1.0F,
                                   .z = 0.0F});
    const float wave =
        std::sin((elapsedSeconds * C::WAVE_SPEED) + base.x + base.y) *
        C::WAVE_AMPLITUDE;
    const std::array<Vec3, 3> flag{
        top, top - UP * C::FLAG_HEIGHT,
        top + outward * C::FLAG_LENGTH - UP * ((C::FLAG_HEIGHT * 0.5F) + wave)};
    std::array<ScreenPoint, 3> screen{};
    if (projectPointSet(projection, flag, screen))
    {
      addPolygon(screen, C::FLAG_COLOR, depth, depth - 0.01F);
    }
  }
}

void MatchRenderer3D::State::addFixtures()
{
  for (const Stadium3D::Box& part : geometry.fixtures)
  {
    const float depth =
        projection.depth((part.corners[0] + part.corners[7]) * 0.5F);
    addBox(part.corners, part.color, depth);
  }
}

namespace
{
/** Staff and managers have no player: a look of their own, the same every
 * frame (by side, role and place in the list). */
std::uint32_t touchlineLookId(const MatchRenderTouchlinePerson& person,
                              std::size_t index)
{
  if (person.player != nullptr)
  {
    return person.player->getId();
  }
  return Tuning::TouchlineFigure::STAFF_LOOK_SEED +
         (static_cast<std::uint32_t>(index) * 7U) +
         (person.isHomeTeam ? 0U : 1U);
}

struct TouchlineClothes
{
  ImU32 top;
  ImU32 legs;
};

TouchlineClothes touchlineClothes(TouchlineRole role, const KitColors& kit,
                                  const MatchKits& kits)
{
  using T = Tuning::TouchlineFigure;
  ImU32 top = T::TRACKSUIT_COLOR;
  ImU32 legs = T::TRACKSUIT_COLOR;
  if (role == TouchlineRole::SUBSTITUTE)
  {
    top = shadeColor(kit.shirt, T::SUB_TOP_SHADE);
  }
  else if (role == TouchlineRole::SENT_OFF)
  {
    top = kit.shirt;
    legs = kit.shorts;
  }
  else if (role == TouchlineRole::MANAGER)
  {
    top = T::SUIT_COLOR;
    legs = T::SUIT_COLOR;
  }
  else if (role == TouchlineRole::SERVER)
  {
    top = T::COACH_TOP_COLOR;
  }
  else if (isOfficial(role))
  {
    top = officialsShirtColor(kits);
    legs = T::OFFICIAL_SHORTS_COLOR;
  }
  return {.top = top, .legs = legs};
}

/** Someone down after a knock, on his side as a fallen player lies. The
 * figure's root, forward (towards the head) and scale are known. */
void layDown(MatchFigure& figure)
{
  using P = Tuning::Player;
  using R = Tuning::Rig;
  const float scale = figure.scale;
  const Pose pose = lyingPose(Pose{});
  const Vec3 along = figure.forward;
  const BodyFrame body{
      .up = along, .forward = RenderMath::cross(along, UP), .side = UP * -1.0F};
  figure.up = body.up;
  figure.forward = body.forward;
  figure.side = body.side;
  figure.torsoUp = body.up;
  figure.torsoForward = body.forward;
  figure.torsoSide = body.side;
  figure.speed = 0.0F;
  figure.seated = false;
  figure.pelvis = figure.root + UP * ((P::HIP_HEIGHT + pose.lift) * scale);
  figure.waist =
      figure.pelvis + along * ((P::TORSO_BASE - P::HIP_HEIGHT) * scale);
  figure.chest = figure.waist + along * (P::TORSO_LENGTH * scale);
  figure.headCentre = figure.chest + along * (P::NECK_LENGTH * scale);
  for (std::size_t index = 0; index < 2; ++index)
  {
    const float sideSign = index == 0 ? 1.0F : -1.0F;
    const Vec3 hip =
        figure.pelvis + body.side * (sideSign * P::HIP_SPREAD * scale);
    Vec3 ankle = hip +
                 limbDirection(body, pose.thigh[index], pose.legSpread[index]) *
                     (P::THIGH_LENGTH * scale) +
                 limbDirection(body, pose.thigh[index] + pose.knee[index],
                               pose.legSpread[index]) *
                     (P::SHIN_LENGTH * scale);
    // Never through the grass.
    ankle.z = std::max(ankle.z, R::ANKLE_HEIGHT * scale);
    const PlayerRig::TwoBone leg =
        PlayerRig::solveTwoBone(hip, ankle, P::THIGH_LENGTH * scale,
                                P::SHIN_LENGTH * scale, body.forward);
    figure.hip[index] = hip;
    figure.knee[index] = leg.middle;
    figure.ankle[index] = leg.end;
    figure.footForward[index] = body.forward;
    const Vec3 shoulder =
        figure.chest - along * (P::SHOULDER_DROP * scale) +
        body.side * (sideSign * P::SHOULDER_SPREAD * scale * figure.bulk);
    figure.shoulder[index] = shoulder;
    figure.elbow[index] = shoulder + limbDirection(body, pose.armSwing[index],
                                                   pose.armSpread[index]) *
                                         (P::UPPER_ARM_LENGTH * scale);
    figure.wrist[index] =
        figure.elbow[index] +
        limbDirection(body, pose.armSwing[index] + pose.elbow[index],
                      pose.armSpread[index]) *
            (P::FOREARM_LENGTH * scale);
  }
  figure.lookAt = figure.headCentre + body.forward;
  aimHead(figure, {});
}
}  // namespace

void MatchRenderer3D::State::addTouchlinePerson(
    const MatchRenderTouchlinePerson& person, std::size_t index, float alpha)
{
  using P = Tuning::Player;
  using T = Tuning::TouchlineFigure;
  if (person.hidden)
  {
    return;
  }
  const Vec3 root = worldOf(lerpRenderPosition(person.previousPosition,
                                               person.currentPosition, alpha));
  const FigurePlace place = placeFigure(*this, root + UP * P::HIP_HEIGHT);
  if (!place.wanted)
  {
    return;
  }
  const ScreenPoint& anchor = place.anchor;
  const float scale = person.heightMetres / P::REFERENCE_HEIGHT_METRES;
  const float pixelHeight =
      person.heightMetres * projection.focalPixels / anchor.depth;
  const PlayerLod lod = figureLod(pixelHeight);
  const float objectDepth = anchor.depth;
  const PlayerLook look =
      lookFor(touchlineLookId(person, index), person.player);
  const KitColors& kit = kitList[person.isHomeTeam ? 0U : 2U];
  const auto [top, legs] = touchlineClothes(person.role, kit, kits);

  const float yaw =
      person.fallen
          ? RenderMath::worldYawFromFacing(person.lyingAngle)
          : RenderMath::worldYawFromFacing(RenderMath::lerpAngle(
                person.previousFacingAngle, person.currentFacingAngle, alpha));
  const Vec3 forward{.x = std::cos(yaw), .y = std::sin(yaw), .z = 0.0F};
  const Vec3 side{.x = -forward.y, .y = forward.x, .z = 0.0F};

  if (collecting)
  {
    // Simply dressed: the painter has no print or strip to add.
    figure = &scene.figures.emplace_back();
    figure->root = root;
    figure->forward = forward;
    figure->side = side;
    figure->torsoForward = forward;
    figure->torsoSide = side;
    figure->scale = scale;
    figure->bulk = look.bulk;
    figure->speed = person.speedMetresPerSecond;
    figure->shirt = top;
    figure->trim = top;
    figure->shorts = legs;
    figure->socks = legs;
    figure->skin = look.skin;
    figure->hair = look.hair;
    figure->boots = T::SHOE_COLOR;
    figure->hands = look.skin;
    figure->hairStyle = static_cast<int>(look.hairStyle);
    figure->beard = look.beard;
    figure->touchline = true;
    figure->seated = person.seated;
    figure->seed = look.seed;
  }
  // Down after a knock: a body lying along the ground, head at one end.
  if (person.fallen && person.getUpShare < 0.5F)
  {
    if (figure != nullptr)
    {
      layDown(*figure);
      figure = nullptr;
      return;
    }
    const float length = person.heightMetres - (2.0F * P::HEAD_RADIUS * scale);
    const Vec3 feet = root - forward * (0.5F * length) + UP * T::LYING_HEIGHT;
    const Vec3 neck = root + forward * (0.5F * length) + UP * T::LYING_HEIGHT;
    addSegment(feet, root + UP * T::LYING_HEIGHT, T::LIMB_HALF * scale,
               T::TORSO_HALF * scale, legs, UP, objectDepth, lod);
    addSegment(root + UP * T::LYING_HEIGHT, neck, T::TORSO_HALF * scale,
               T::TORSO_HALF * scale, top, UP, objectDepth, lod);
    const Vec3 head = neck + forward * (P::HEAD_RADIUS * scale);
    if (ScreenPoint headPoint; projection.project(head, headPoint))
    {
      Primitive primitive;
      primitive.firstPoint = static_cast<std::uint32_t>(points.size());
      primitive.pointCount = 2;
      primitive.kind = PrimitiveKind::HEAD;
      primitive.color = look.skin;
      primitive.secondaryColor = look.hair;
      primitive.reference =
          static_cast<std::uint32_t>(std::to_underlying(look.hairStyle)) |
          (look.beard ? HEAD_BEARD_BIT : 0U) | (128U << HEAD_FACING_SHIFT);
      primitive.size =
          P::HEAD_RADIUS * scale * projection.focalPixels / headPoint.depth;
      points.push_back(toImVec(headPoint));
      points.push_back(toImVec(headPoint));
      keys.push_back(
          {.objectDepth = objectDepth,
           .localDepth = headPoint.depth,
           .primitive = static_cast<std::uint32_t>(primitives.size())});
      primitives.push_back(primitive);
    }
    return;
  }

  // Seated on the bench, or on his feet (a simple stride while he walks).
  const bool seated = person.seated;
  const float hipHeight = (seated ? T::SEAT_HEIGHT : P::HIP_HEIGHT) * scale;
  const Vec3 pelvis = root + UP * hipHeight;
  // Faster legs and a longer stride as he runs.
  const float speed = person.speedMetresPerSecond;
  // The match clock holds the stride pose when playback is paused.
  const float matchSeconds = lastMatchMinutes * 60.0F;
  const float stride =
      seated ? 0.0F
             : std::sin(matchSeconds *
                        (T::STRIDE_RATE + T::STRIDE_RATE_PER_SPEED * speed)) *
                   (std::min(speed / T::FULL_STRIDE_SPEED, 1.0F) *
                        T::STRIDE_REACH +
                    std::min(std::max(speed - T::FULL_STRIDE_SPEED, 0.0F) *
                                 T::RUN_REACH_PER_SPEED,
                             T::RUN_REACH_MOST)) *
                   scale;
  for (const float which : {-1.0F, 1.0F})
  {
    const Vec3 hip = pelvis + side * (which * P::HIP_SPREAD * scale);
    const Vec3 ankle = seated ? hip + forward * (T::KNEE_FORWARD * scale) -
                                    UP * (hipHeight - (T::ANKLE_HEIGHT * scale))
                              : root + side * (which * P::HIP_SPREAD * scale) +
                                    forward * (which * stride) +
                                    UP * (T::ANKLE_HEIGHT * scale);
    if (figure != nullptr)
    {
      const std::size_t leg = which > 0.0F ? 0U : 1U;
      figure->pelvis = pelvis;
      figure->hip[leg] = hip;
      figure->ankle[leg] = ankle;
      figure->footForward[leg] = forward;
      figure->knee[leg] =
          seated ? hip + forward * (T::KNEE_FORWARD * scale)
                 : PlayerRig::solveTwoBone(hip, ankle, P::THIGH_LENGTH * scale,
                                           P::SHIN_LENGTH * scale, forward)
                       .middle;
      continue;
    }
    if (seated)
    {
      const Vec3 knee = hip + forward * (T::KNEE_FORWARD * scale);
      addSegment(hip, knee, T::LIMB_HALF * scale, T::LIMB_HALF * scale * 0.85F,
                 legs, UP, objectDepth, lod);
      addSegment(knee, ankle, T::LIMB_HALF * scale * 0.8F,
                 T::LIMB_HALF * scale * 0.6F, legs, forward, objectDepth, lod);
    }
    else
    {
      addSegment(hip, ankle, T::LIMB_HALF * scale, T::LIMB_HALF * scale * 0.6F,
                 legs, forward, objectDepth, lod);
    }
    addSegment(ankle, ankle + forward * (T::FOOT_LENGTH * scale),
               T::FOOT_HALF * scale, T::FOOT_HALF * scale, T::SHOE_COLOR, UP,
               objectDepth, lod);
  }
  const Vec3 shoulders = pelvis + UP * (T::TORSO_LENGTH * scale);
  if (figure == nullptr)
  {
    orientedBox(pelvis + UP * (0.5F * T::TORSO_LENGTH * scale),
                forward * (T::TORSO_DEPTH * scale),
                side * (T::TORSO_HALF * scale),
                UP * (0.5F * T::TORSO_LENGTH * scale), top, objectDepth);
  }
  for (const float which : {-1.0F, 1.0F})
  {
    const Vec3 shoulder =
        shoulders + side * (which * T::SHOULDER_SPREAD * scale);
    const Vec3 hand = seated ? pelvis +
                                   side * (which * T::SHOULDER_SPREAD * scale) +
                                   forward * (T::KNEE_FORWARD * 0.6F * scale) +
                                   UP * (0.05F * scale)
                             : shoulder - UP * (T::ARM_LENGTH * scale) -
                                   forward * (which * stride * 0.6F);
    if (figure != nullptr)
    {
      const std::size_t arm = which > 0.0F ? 0U : 1U;
      figure->shoulder[arm] = shoulder;
      figure->wrist[arm] = hand;
      figure->elbow[arm] =
          PlayerRig::solveTwoBone(shoulder, hand, P::UPPER_ARM_LENGTH * scale,
                                  P::FOREARM_LENGTH * scale,
                                  side * (which * 0.6F) - forward * 0.4F)
              .middle;
      continue;
    }
    addSegment(shoulder, hand, T::ARM_HALF * scale, T::ARM_HALF * scale * 0.75F,
               top, forward, objectDepth, lod);
  }
  const Vec3 headCentre =
      shoulders + UP * ((T::NECK_LENGTH * scale) + (P::HEAD_RADIUS * scale));
  if (figure != nullptr)
  {
    figure->waist = pelvis + UP * (0.12F * scale);
    figure->chest = shoulders;
    figure->headCentre = headCentre;
    // The benches and the officials watch the ball too.
    figure->lookAt = ballWorld;
    aimHead(*figure, headTurnTo(ballWorld, headCentre, figure->torsoUp,
                                figure->torsoForward, figure->torsoSide));
    figure = nullptr;
    return;
  }
  ScreenPoint head;
  if (!projection.project(headCentre, head))
  {
    return;
  }
  Primitive primitive;
  primitive.firstPoint = static_cast<std::uint32_t>(points.size());
  primitive.pointCount = 2;
  primitive.kind = PrimitiveKind::HEAD;
  primitive.color = look.skin;
  primitive.secondaryColor = look.hair;
  const float facing = RenderMath::dot(
      forward, RenderMath::normalize(projection.eye - headCentre));
  primitive.reference =
      static_cast<std::uint32_t>(std::to_underlying(look.hairStyle)) |
      (look.beard ? HEAD_BEARD_BIT : 0U) |
      (static_cast<std::uint32_t>(
           std::clamp((facing * 0.5F) + 0.5F, 0.0F, 1.0F) * 255.0F)
       << HEAD_FACING_SHIFT);
  primitive.size = P::HEAD_RADIUS * scale * projection.focalPixels / head.depth;
  points.push_back(toImVec(head));
  ScreenPoint facePoint;
  points.push_back(projection.project(headCentre + forward * 0.1F, facePoint)
                       ? toImVec(facePoint)
                       : toImVec(head));
  keys.push_back({.objectDepth = objectDepth,
                  .localDepth = head.depth,
                  .primitive = static_cast<std::uint32_t>(primitives.size())});
  primitives.push_back(primitive);
}

void MatchRenderer3D::State::addBoards()
{
  using B = Tuning::Boards;
  for (std::uint32_t index = 0;
       index < static_cast<std::uint32_t>(geometry.boards.size()); ++index)
  {
    const Stadium3D::AdBoard& board = geometry.boards[index];
    const std::array<Vec3, 4> corners{
        board.origin, board.origin + board.right * board.length,
        board.origin + board.right * board.length + UP * B::HEIGHT,
        board.origin + UP * B::HEIGHT};
    std::array<ScreenPoint, 4> screen{};
    if (!projectPointSet(projection, corners, screen))
    {
      continue;
    }
    const float depth = (screen[0].depth + screen[1].depth + screen[2].depth +
                         screen[3].depth) *
                        0.25F;
    if (const bool front =
            RenderMath::dot(board.normal, projection.eye - board.origin) > 0.0F;
        !front)
    {
      addPolygon(screen, B::BACK_COLOR, depth, depth);
      continue;
    }
    Primitive primitive;
    primitive.firstPoint = static_cast<std::uint32_t>(points.size());
    primitive.pointCount = 4;
    primitive.kind = PrimitiveKind::BOARD;
    primitive.reference = index;
    for (const ScreenPoint& point : screen)
    {
      points.push_back(toImVec(point));
    }
    keys.push_back(
        {.objectDepth = depth,
         .localDepth = depth,
         .primitive = static_cast<std::uint32_t>(primitives.size())});
    primitives.push_back(primitive);
  }
}

void MatchRenderer3D::State::addBall(const MatchRenderSnapshot& snapshot,
                                     float alpha)
{
  using B = Tuning::Ball;
  const PitchPoint ball = lerpRenderPosition(
      snapshot.ball.previousPosition, snapshot.ball.currentPosition, alpha);
  const float height = ballHeightMetres(snapshot.ball, alpha);
  // Held in the hands (keeper, throw-in) it is drawn where the hands are.
  const Vec3 world =
      heldBallPlaced ? heldBallWorld : worldOf(ball, height + B::RADIUS);
  ScreenPoint screen;
  if (!projection.project(world, screen))
  {
    return;
  }
  // True size up close; a gentle boost with distance keeps it readable on
  // wide shots without ever looking oversized.
  const float boost =
      1.0F + ((B::MAX_BOOST - 1.0F) *
              std::clamp((screen.depth - B::BOOST_START_DEPTH) /
                             (B::BOOST_FULL_DEPTH - B::BOOST_START_DEPTH),
                         0.0F, 1.0F));
  Primitive primitive;
  primitive.firstPoint = static_cast<std::uint32_t>(points.size());
  primitive.pointCount = 1;
  primitive.kind = PrimitiveKind::BALL;
  primitive.size = std::max(
      B::MIN_PIXELS, B::RADIUS * boost * projection.focalPixels / screen.depth);
  // The panels roll with the ground the ball covers, in its on-screen
  // direction of travel.
  const Vec3 moved = world - lastBallWorld;
  const float distance = RenderMath::length(moved);
  lastBallWorld = world;
  scene.ballVisible = true;
  scene.ballCentre = world;
  scene.ballRadius = B::RADIUS;
  if (distance > 1e-4F && distance < Tuning::Player::TELEPORT_METRES)
  {
    // It turns about the level axis across its path.
    const Vec3 axis = RenderMath::normalize(RenderMath::cross(UP, moved));
    const float angle = std::min(distance / B::RADIUS, B::SPIN_MAX_PER_FRAME);
    for (Vec3& own : scene.ballAxes)
    {
      own = RenderMath::normalize(turned(own, axis, angle));
    }
  }
  if (ScreenPoint ahead;
      distance > 1e-4F && distance < Tuning::Player::TELEPORT_METRES &&
      projection.project(world + moved * (1.0F / distance), ahead))
  {
    const float dx = ahead.x - screen.x;
    const float dy = ahead.y - screen.y;
    if (const float length = std::hypot(dx, dy); length > 1e-3F)
    {
      ballRoll = {dx / length, dy / length};
    }
    ballSpin = std::fmod(
        ballSpin + std::min(distance / B::RADIUS, B::SPIN_MAX_PER_FRAME),
        TWO_PI);
  }
  points.push_back(toImVec(screen));
  keys.push_back({.objectDepth = screen.depth,
                  .localDepth = screen.depth,
                  .primitive = static_cast<std::uint32_t>(primitives.size())});
  primitives.push_back(primitive);
}

void MatchRenderer3D::State::addExtraBall(const MatchRenderBall& extra,
                                          float alpha)
{
  using B = Tuning::Ball;
  const PitchPoint at =
      lerpRenderPosition(extra.previousPosition, extra.currentPosition, alpha);
  const Vec3 world = worldOf(at, ballHeightMetres(extra, alpha) + B::RADIUS);
  ScreenPoint screen;
  if (!projection.project(world, screen))
  {
    return;
  }
  Primitive primitive;
  primitive.firstPoint = static_cast<std::uint32_t>(points.size());
  primitive.pointCount = 1;
  primitive.kind = PrimitiveKind::BALL;
  primitive.size =
      std::max(B::MIN_PIXELS, B::RADIUS * B::MAX_BOOST *
                                  projection.focalPixels / screen.depth);
  points.push_back(toImVec(screen));
  keys.push_back({.objectDepth = screen.depth,
                  .localDepth = screen.depth,
                  .primitive = static_cast<std::uint32_t>(primitives.size())});
  primitives.push_back(primitive);
}

void MatchRenderer3D::State::drawBoard(const Primitive& primitive)
{
  using B = Tuning::Boards;
  const Stadium3D::AdBoard& board = geometry.boards[primitive.reference];
  const auto rotation =
      static_cast<std::size_t>(elapsedSeconds / B::ROTATE_SECONDS);
  const Stadium3D::SponsorStyle& style =
      Stadium3D::SPONSORS[(board.sponsor + rotation) %
                          Stadium3D::SPONSORS.size()];
  const ImVec2* quad = points.data() + primitive.firstPoint;
  const std::array<ImVec2, 4> corners{quad[0], quad[1], quad[2], quad[3]};
  const std::array<ImU32, 4> colors{
      shadeColor(style.background, 0.8F), shadeColor(style.background, 0.8F),
      shadeColor(style.background, 1.15F), shadeColor(style.background, 1.15F)};
  emitRaw(corners, colors);

  // Fit the lettering box on the board, then decide how it can be shown
  // from its projected height at the board centre.
  ImFont* font = ImGui::GetFont();
  const ImVec2 unitSize =
      font->CalcTextSizeA(B::MIN_FONT_SIZE, FLT_MAX, 0.0F, style.text);
  if (unitSize.x <= 0.0F || unitSize.y <= 0.0F)
  {
    return;
  }
  float textHeight = B::HEIGHT * B::TEXT_HEIGHT_RATIO;
  float textWidth = textHeight * unitSize.x / unitSize.y;
  if (const float maximumWidth = board.length * B::TEXT_WIDTH_RATIO;
      textWidth > maximumWidth)
  {
    textHeight *= maximumWidth / textWidth;
    textWidth = maximumWidth;
  }
  const Vec3 textOrigin = board.origin +
                          board.right * ((board.length - textWidth) * 0.5F) +
                          UP * ((B::HEIGHT - textHeight) * 0.5F);
  const Vec3 textCentre =
      textOrigin + board.right * (textWidth * 0.5F) + UP * (textHeight * 0.5F);
  ScreenPoint centre;
  if (!projection.project(textCentre, centre))
  {
    return;
  }
  const float textPixels = textHeight * projection.focalPixels / centre.depth;
  if (textPixels < B::MIN_TEXT_PIXELS)
  {
    drawBoardLogo(board, style, textOrigin, textWidth, textHeight);
    return;
  }

  // Bake the glyphs close to their on-screen size (quantised so only a few
  // sizes are ever cached) and map each vertex onto the board plane, so the
  // lettering stays crisp and follows the perspective.
  const float step = std::round(std::log(textPixels / B::MIN_FONT_SIZE) /
                                std::log(B::FONT_STEP));
  const float fontSize = std::min(
      B::MIN_FONT_SIZE * std::pow(B::FONT_STEP, step), B::MAX_FONT_SIZE);
  const ImVec2 textSize =
      font->CalcTextSizeA(fontSize, FLT_MAX, 0.0F, style.text);
  if (textSize.x <= 0.0F || textSize.y <= 0.0F)
  {
    return;
  }
  const ImVec2 canonical{projection.rect.x, projection.rect.y};
  const ImVec4 unclipped{-1e6F, -1e6F, 1e6F, 1e6F};
  const int firstVertex = drawList->VtxBuffer.Size;
  drawList->AddText(font, fontSize, canonical, style.foreground, style.text,
                    nullptr, 0.0F, &unclipped);
  for (int index = firstVertex; index < drawList->VtxBuffer.Size; ++index)
  {
    ImDrawVert& vertex = drawList->VtxBuffer[index];
    const float u = (vertex.pos.x - canonical.x) / textSize.x;
    const float v = (vertex.pos.y - canonical.y) / textSize.y;
    const Vec4 clip =
        projection.toClip(textOrigin + board.right * (u * textWidth) +
                          UP * ((1.0F - v) * textHeight));
    const ScreenPoint mapped =
        projection.clipToScreen({.x = clip.x,
                                 .y = clip.y,
                                 .z = clip.z,
                                 .w = std::max(clip.w, projection.nearPlane)});
    vertex.pos = {mapped.x, mapped.y};
  }
}

void MatchRenderer3D::State::drawBoardLogo(const Stadium3D::AdBoard& board,
                                           const Stadium3D::SponsorStyle& style,
                                           Vec3 origin, float width,
                                           float height)
{
  // Too small to read: a clean two-tone word mark in the sponsor's colours.
  using B = Tuning::Boards;
  const float barHeight = height * B::LOGO_BAR_HEIGHT;
  const Vec3 bottom = origin + UP * ((height - barHeight) * 0.5F);
  const float markWidth = width * B::LOGO_MARK_SHARE;
  const auto bar = [&](float from, float to, ImU32 color)
  {
    const std::array<Vec3, 4> corners{
        bottom + board.right * from, bottom + board.right * to,
        bottom + board.right * to + UP * barHeight,
        bottom + board.right * from + UP * barHeight};
    const std::array<ImU32, 4> colors{color, color, color, color};
    drawWorldPolygon(corners, colors, false);
  };
  bar(0.0F, markWidth * 0.8F,
      mixColor(style.foreground, style.background, 0.35F));
  bar(markWidth, width, style.foreground);
}

namespace
{
/** Three dark panels turning over the ball along its roll. */
void drawBallPatches(ImDrawList& drawList, ImVec2 centre, float radius,
                     ImVec2 roll, float spin)
{
  const ImVec2 across{-roll.y, roll.x};
  for (int patch = 0; patch < 3; ++patch)
  {
    const float phase = spin + (TWO_PI * static_cast<float>(patch) / 3.0F);
    const float facing = std::cos(phase);
    if (facing < -0.1F)
    {
      continue;
    }
    const float shift = std::sin(phase) * radius * 0.52F;
    const float side = static_cast<float>(patch - 1) * radius * 0.28F;
    drawList.AddCircleFilled(
        {centre.x + (roll.x * shift) + (across.x * side),
         centre.y + (roll.y * shift) + (across.y * side)},
        radius * 0.26F * (0.5F + 0.5F * std::max(facing, 0.0F)),
        Tuning::Ball::PATCH_COLOR);
  }
}

ImU32 crownHairColor(HairStyle style, ImU32 hair, ImU32 skin)
{
  if (style == HairStyle::BUZZ)
  {
    return mixColor(hair, skin, 0.4F);
  }
  if (style == HairStyle::SHAVED)
  {
    return mixColor(skin, hair, 0.18F);
  }
  return hair;
}

float hairCapRadius(HairStyle style)
{
  if (style == HairStyle::VOLUME)
  {
    return 0.98F;
  }
  return style == HairStyle::LONG ? 0.95F : 0.86F;
}
}  // namespace

void MatchRenderer3D::State::flushSorted()
{
  std::ranges::sort(keys,
                    [](const SortKey& a, const SortKey& b)
                    {
                      if (a.objectDepth != b.objectDepth)
                      {
                        return a.objectDepth > b.objectDepth;
                      }
                      return a.localDepth > b.localDepth;
                    });
  for (const SortKey& key : keys)
  {
    const Primitive& primitive = primitives[key.primitive];
    const ImVec2* first = points.data() + primitive.firstPoint;
    switch (primitive.kind)
    {
      case PrimitiveKind::POLYGON:
        drawList->AddConvexPolyFilled(first, primitive.pointCount,
                                      primitive.color);
        break;
      case PrimitiveKind::LINE:
        drawList->AddLine(first[0], first[1], primitive.color, primitive.size);
        break;
      case PrimitiveKind::HEAD:
        drawHead(primitive);
        break;
      case PrimitiveKind::BALL:
      {
        const float radius = primitive.size;
        drawList->AddCircleFilled(first[0], radius, Tuning::Ball::SHADE_COLOR);
        drawList->AddCircleFilled(
            {first[0].x - (radius * 0.14F), first[0].y - (radius * 0.14F)},
            radius * 0.82F, Tuning::Ball::COLOR);
        if (radius >= 3.0F)
        {
          drawBallPatches(*drawList, first[0], radius, ballRoll, ballSpin);
        }
        drawList->AddCircleFilled(
            {first[0].x - (radius * 0.38F), first[0].y - (radius * 0.4F)},
            radius * 0.22F, IM_COL32_WHITE);
        break;
      }
      case PrimitiveKind::NET:
      {
        drawList->AddConvexPolyFilled(first, 4, primitive.color);
        for (std::uint16_t index = 4; index + 1 < primitive.pointCount;
             index = static_cast<std::uint16_t>(index + 2))
        {
          drawList->AddLine(first[index], first[index + 1],
                            primitive.secondaryColor, 1.0F);
        }
        break;
      }
      case PrimitiveKind::BOARD:
        drawBoard(primitive);
        break;
      case PrimitiveKind::TEXT:
        drawBackText(primitive);
        break;
    }
  }
}

void MatchRenderer3D::State::drawHead(const Primitive& primitive)
{
  // A shaded disc with the hair laid over the crown and the back of the
  // head, and the face turned the way the player looks.
  const ImVec2* first = points.data() + primitive.firstPoint;
  const ImVec2 centre = first[0];
  const float radius = std::max(primitive.size, 1.0F);
  const ImU32 skin = primitive.color;
  const ImU32 hair = primitive.secondaryColor;
  const auto style =
      static_cast<HairStyle>(primitive.reference & HEAD_STYLE_MASK);
  if (radius < 2.2F)
  {
    drawList->AddCircleFilled(
        centre, radius,
        style == HairStyle::SHAVED ? skin : mixColor(skin, hair, 0.35F));
    return;
  }
  const float facing =
      (static_cast<float>((primitive.reference >> HEAD_FACING_SHIFT) & 0xFFU) /
       255.0F * 2.0F) -
      1.0F;
  // Where the face points on screen, about sin(angle) of a radius.
  const ImVec2 face{(first[1].x - centre.x) / radius,
                    (first[1].y - centre.y) / radius};
  const auto at = [&](float x, float y)
  { return ImVec2{centre.x + (x * radius), centre.y + (y * radius)}; };
  drawList->AddCircleFilled(centre, radius, shadeColor(skin, 0.74F));
  drawList->AddCircleFilled(at(-0.16F, -0.12F), radius * 0.76F, skin);
  const ImU32 hairColor = crownHairColor(style, hair, skin);
  if (const bool fromBehind = facing < -0.35F; fromBehind)
  {
    // The back of the head: hair down to the nape.
    drawList->AddCircleFilled(
        at(0.0F, -0.08F), radius * (style == HairStyle::VOLUME ? 1.0F : 0.93F),
        hairColor);
    if (style == HairStyle::LONG)
    {
      drawList->AddCircleFilled(at(0.0F, 0.42F), radius * 0.62F, hairColor);
    }
    return;
  }
  const float crown = style == HairStyle::VOLUME ? 0.4F : 0.3F;
  const float capRadius = hairCapRadius(style);
  drawList->AddCircleFilled(at(-face.x * 0.3F, -crown - (face.y * 0.3F)),
                            radius * capRadius, hairColor);
  if (style == HairStyle::LONG)
  {
    drawList->AddCircleFilled(at(-face.x * 0.55F, 0.25F - (face.y * 0.4F)),
                              radius * 0.6F, hairColor);
  }
  // The face, lit from the same side as the body.
  const ImVec2 faceCentre = at(face.x * 0.3F, 0.14F + (face.y * 0.3F));
  const float faceRadius = radius * 0.66F;
  drawList->AddCircleFilled(faceCentre, faceRadius,
                            shadeColor(skin, 0.9F + (0.1F * facing)));
  if ((primitive.reference & HEAD_BEARD_BIT) != 0U && radius >= 3.0F &&
      facing > -0.1F)
  {
    const float pi = std::numbers::pi_v<float>;
    drawList->PathArcTo(faceCentre, faceRadius, 0.15F * pi, 0.85F * pi);
    drawList->PathFillConvex(mixColor(hair, skin, 0.35F));
  }
}

void MatchRenderer3D::State::drawVignette()
{
  const float x0 = projection.rect.x;
  const float y0 = projection.rect.y;
  const float x1 = x0 + projection.rect.width;
  const float y1 = y0 + projection.rect.height;
  const float edgeX = projection.rect.width * Tuning::Sky::VIGNETTE_EDGE;
  const float edgeY = projection.rect.height * Tuning::Sky::VIGNETTE_EDGE;
  const ImU32 dark =
      day ? Tuning::Day::VIGNETTE_COLOR : Tuning::Sky::VIGNETTE_COLOR;
  const ImU32 clear = withAlpha(dark, 0);
  drawList->AddRectFilledMultiColor({x0, y0}, {x1, y0 + edgeY}, dark, dark,
                                    clear, clear);
  drawList->AddRectFilledMultiColor({x0, y1 - edgeY}, {x1, y1}, clear, clear,
                                    dark, dark);
  drawList->AddRectFilledMultiColor({x0, y0}, {x0 + edgeX, y1}, dark, clear,
                                    clear, dark);
  drawList->AddRectFilledMultiColor({x1 - edgeX, y0}, {x1, y1}, clear, dark,
                                    dark, clear);
}

void MatchRenderer3D::State::drawLabelsAndHover(
    const MatchRenderOptions& options)
{
  const ImVec2 mouse = ImGui::GetMousePos();
  const bool mouseInView =
      mouse.x >= projection.rect.x &&
      mouse.x <= projection.rect.x + projection.rect.width &&
      mouse.y >= projection.rect.y &&
      mouse.y <= projection.rect.y + projection.rect.height;
  // HUD sizes follow the UI scale (HiDPI).
  const float ui = ImGui::GetStyle().FontScaleDpi;
  const float hoverPadding = Tuning::Hud::HOVER_PADDING * ui;
  const PlayerOnScreen* hovered = nullptr;
  for (const PlayerOnScreen& entry : playersOnScreen)
  {
    const float halfWidth =
        std::max((entry.feet.y - entry.headTop.y) * 0.3F, hoverPadding);
    if (mouseInView && mouse.x >= entry.feet.x - halfWidth &&
        mouse.x <= entry.feet.x + halfWidth &&
        mouse.y >= entry.headTop.y - hoverPadding &&
        mouse.y <= entry.feet.y + hoverPadding &&
        ((hovered == nullptr) || entry.depth < hovered->depth))
    {
      hovered = &entry;
    }
  }

  for (const PlayerOnScreen& entry : playersOnScreen)
  {
    const Player* source = entry.player->player;
    if (source == nullptr)
    {
      continue;
    }
    if (!options.showPlayerNames && !entry.player->possessesBall &&
        &entry != hovered)
    {
      continue;
    }
    const std::string& name = source->getLastName();
    const ImVec2 size = ImGui::CalcTextSize(name.c_str());
    const ImVec2 position{
        entry.headTop.x - (size.x * 0.5F),
        entry.headTop.y - (Tuning::Hud::LABEL_OFFSET * ui) - size.y};
    const float padding = Tuning::Hud::LABEL_PADDING * ui;
    drawList->AddRectFilled(
        {position.x - padding, position.y - (padding * 0.5F)},
        {position.x + size.x + padding, position.y + size.y + (padding * 0.5F)},
        Tuning::Hud::LABEL_BACK_COLOR, Tuning::Hud::ROUNDING * ui);
    drawList->AddText(position, Tuning::Hud::TEXT_COLOR, name.c_str());
  }

  if ((hovered != nullptr) && (hovered->player->player != nullptr))
  {
    const MatchRenderPlayer& player = *hovered->player;
    ImGui::BeginTooltip();
    ImGui::TextUnformatted(player.player->getName().c_str());
    ImGui::TextUnformatted(
        fmt::sprintf(LOC("MATCH_PLAYER_TOOLTIP_SHORT"),
                     RoleUtils::shortName(player.player->getRole()),
                     playerIntentLabel(player.intent),
                     static_cast<double>(player.stamina * 100.0F))
            .c_str());
    ImGui::EndTooltip();
  }
}

void MatchRenderer3D::State::drawScoreBug(const MatchRenderSnapshot& snapshot,
                                          const MatchRenderOptions& options)
{
  if ((options.homeLabel == nullptr) || (options.awayLabel == nullptr))
  {
    return;
  }
  using H = Tuning::Hud;
  std::array<char, 16> score{};
  std::format_to_n(score.data(), score.size() - 1, "{} - {}",
                   snapshot.homeScore, snapshot.awayScore);
  const auto minute = static_cast<int>(snapshot.matchTimeMinutes);
  const auto second = static_cast<int>(
      (snapshot.matchTimeMinutes - static_cast<float>(minute)) * 60.0F);
  std::array<char, 16> clock{};
  std::format_to_n(clock.data(), clock.size() - 1, "{:02}:{:02}", minute,
                   second);

  const ImVec2 homeSize = ImGui::CalcTextSize(options.homeLabel);
  const ImVec2 awaySize = ImGui::CalcTextSize(options.awayLabel);
  const ImVec2 scoreSize = ImGui::CalcTextSize(score.data());
  const ImVec2 clockSize = ImGui::CalcTextSize(clock.data());
  const float height = homeSize.y + (H::PADDING * 2.0F);
  float x = projection.rect.x + H::MARGIN;
  const float y = projection.rect.y + H::MARGIN;

  const auto panel = [&](float width, ImU32 color)
  {
    drawList->AddRectFilled({x, y}, {x + width, y + height}, color,
                            H::ROUNDING);
  };
  const auto team = [&](const char* label, ImVec2 size, ImU32 kitColor)
  {
    const float width = H::CHIP_WIDTH + size.x + (H::PADDING * 3.0F);
    panel(width, H::PANEL_COLOR);
    drawList->AddRectFilled(
        {x + H::PADDING, y + H::PADDING},
        {x + H::PADDING + H::CHIP_WIDTH, y + height - H::PADDING}, kitColor);
    drawList->AddText({x + H::CHIP_WIDTH + (H::PADDING * 2.0F), y + H::PADDING},
                      H::TEXT_COLOR, label);
    x += width;
  };
  team(options.homeLabel, homeSize, kits.home.shirt);
  const float scoreWidth = scoreSize.x + (H::PADDING * 2.0F);
  panel(scoreWidth, H::SCORE_PANEL_COLOR);
  drawList->AddText({x + H::PADDING, y + H::PADDING}, H::SCORE_TEXT_COLOR,
                    score.data());
  x += scoreWidth;
  team(options.awayLabel, awaySize, kits.away.shirt);
  x += H::PADDING;
  const float clockWidth = clockSize.x + (H::PADDING * 2.0F);
  panel(clockWidth, H::PANEL_COLOR);
  drawList->AddText({x + H::PADDING, y + H::PADDING}, H::TEXT_COLOR,
                    clock.data());
}

MatchRenderer3D::MatchRenderer3D() : state(std::make_unique<State>()) {}

MatchRenderer3D::~MatchRenderer3D() = default;

bool MatchRenderer3D::projectPitch(PitchPoint pitch, float heightMetres,
                                   float& screenX, float& screenY) const
{
  const State& s = *state;
  if (!s.hasProjection)
  {
    return false;
  }
  ScreenPoint point;
  if (!s.projection.project(s.worldOf(pitch, heightMetres), point))
  {
    return false;
  }
  screenX = point.x;
  screenY = point.y;
  return true;
}

namespace
{
/** The view settings and pitch size of this frame. */
template <typename RendererState>
void applyFrameSettings(RendererState& s, const MatchRenderSnapshot& snapshot,
                        const MatchRenderOptions& options)
{
  // Resolve time of day from explicit override, Daylight flag, or kick-off.
  // Only the painter knows a sunset; the software view has day and night.
  const bool painted =
      s.painter != nullptr && snapshot.pitchSurface != PitchSurface::TRAINING;
  MatchTimeOfDay tod = options.timeOfDay;
  if (tod == MatchTimeOfDay::AUTO)
  {
    if (painted && options.kickoffMinutes >= Tuning::Day::SUNSET_FROM_MINUTES &&
        options.kickoffMinutes < Tuning::Day::SUNSET_UNTIL_MINUTES)
    {
      tod = MatchTimeOfDay::SUNSET;
    }
    else if (options.dayLook ||
             (options.kickoffMinutes >= Tuning::Day::DAY_FROM_MINUTES &&
              options.kickoffMinutes < Tuning::Day::DAY_UNTIL_MINUTES))
    {
      tod = MatchTimeOfDay::AFTERNOON;
    }
    else
    {
      tod = MatchTimeOfDay::NIGHT;
    }
  }
  s.day = tod != MatchTimeOfDay::NIGHT;
  s.scene.timeOfDay = tod;
  s.scene.weather = options.weather;
  s.scene.sunset = tod == MatchTimeOfDay::SUNSET ? 1.0F : 0.0F;
  s.scene.overcast = tod == MatchTimeOfDay::OVERCAST ? 0.90F : 0.0F;
  s.scene.rain =
      options.weather == MatchWeather::RAIN
          ? 0.72F
          : (options.weather == MatchWeather::THUNDERSTORM ? 1.0F : 0.0F);
  s.scene.snow = options.weather == MatchWeather::SNOW ? 0.85F : 0.0F;
  s.scene.wetness = std::max(
      s.scene.rain, options.weather == MatchWeather::SNOW ? 0.25F : 0.0F);
  s.scene.lightning = 0.0F;
  s.light = s.day ? dayLight() : nightLight();
  s.hideFigures = options.hidePlayerFigures;
  s.training = snapshot.pitchSurface == PitchSurface::TRAINING;
  s.pitchLength = snapshot.pitchLengthMetres;
  s.pitchWidth = snapshot.pitchWidthMetres;
  s.zoneOffsetX = s.training ? 0.5F * (LENGTH - s.pitchLength) : 0.0F;
  s.zoneOffsetY = s.training ? 0.5F * (WIDTH - s.pitchWidth) : 0.0F;
  s.mouthHalf = s.training && snapshot.pitchGoal.present()
                    ? snapshot.pitchGoal.halfWidth + snapshot.pitchGoal.post
                    : 0.0F;
}

/** Moves the frame's clock and ball on, and notes a playback jump. */
template <typename RendererState>
void advanceMatchClock(RendererState& s, const MatchRenderSnapshot& snapshot,
                       float alpha)
{
  // Simulated time of this frame from the match clock (0 while paused).
  const float rawSimSeconds =
      s.lastMatchMinutes >= 0.0F
          ? (snapshot.matchTimeMinutes - s.lastMatchMinutes) * 60.0F
          : 0.0F;
  s.simSeconds = std::clamp(rawSimSeconds, 0.0F, Tuning::Pose::MAX_SIM_SECONDS);
  const bool firstFrame = s.lastMatchMinutes < 0.0F;
  s.lastMatchMinutes = snapshot.matchTimeMinutes;
  s.livePlay = snapshot.state == MatchState::PLAYING;
  const Vec3 previousBall = s.ballWorld;
  s.ballWorld =
      s.worldOf(lerpRenderPosition(snapshot.ball.previousPosition,
                                   snapshot.ball.currentPosition, alpha),
                ballHeightMetres(snapshot.ball, alpha));
  // A playback jump (highlights skipping ahead, a new match state) moves
  // the play far in one frame: the cameras cut to it instead of easing.
  s.jumped = !firstFrame &&
             (std::abs(rawSimSeconds) > Tuning::Camera::JUMP_SIM_SECONDS ||
              RenderMath::length(s.ballWorld - previousBall) >
                  Tuning::Camera::JUMP_METRES);
}

/** Play mode: the camera keeps the human's active footballer in view. */
template <typename RendererState>
void focusActivePlayer(const RendererState& s, MatchCameraFocus& focus,
                       const MatchRenderSnapshot& snapshot,
                       const MatchRenderOptions& options, float alpha)
{
  if (options.activePlayer == 0)
  {
    return;
  }
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if ((player.player != nullptr) && player.onPitch &&
        player.player->getId() == options.activePlayer)
    {
      focus.hasActive = true;
      focus.active = s.worldOf(lerpRenderPosition(
          player.previousPosition, player.currentPosition, alpha));
    }
  }
}

template <typename RendererState, typename Polygons>
void drawGroundPolygons(RendererState& s, const Polygons& polygons,
                        bool antiAliased)
{
  for (const Stadium3D::GroundPolygon& polygon : polygons)
  {
    s.drawWorldPolygon(
        std::span<const Vec3>(polygon.points.data(), polygon.count),
        std::span<const ImU32>(polygon.colors.data(), polygon.count),
        antiAliased);
  }
}

/** The flat layers under the figures, back to front. */
template <typename RendererState>
void drawGroundLayers(RendererState& s, const MatchRenderSnapshot& snapshot)
{
  if (s.training)
  {
    s.drawTrainingGround();
  }
  // A training session: each zone's grass, walls and goals on the ground.
  for (const MatchRenderZone& placed : snapshot.zones)
  {
    s.drawZone(placed);
  }
  if (s.training)
  {
    return;
  }
  drawGroundPolygons(s, s.geometry.ground, false);
  s.drawPitch();
  drawGroundPolygons(s, s.geometry.wear, false);
  drawGroundPolygons(s, s.geometry.markings, true);
  // By day the roofs shade part of the pitch, markings included.
  drawGroundPolygons(s, s.geometry.standShadows, false);
}

#ifdef DEBUG
template <typename RendererState>
void drawAiTargets(const RendererState& s, const MatchRenderSnapshot& snapshot,
                   float alpha)
{
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    ScreenPoint from;
    ScreenPoint to;
    if (s.projection.project(
            s.worldOf(lerpRenderPosition(player.previousPosition,
                                         player.currentPosition, alpha)),
            from) &&
        s.projection.project(s.worldOf(player.movementTarget), to))
    {
      s.drawList->AddLine(toImVec(from), toImVec(to),
                          Tuning::Hud::DEBUG_TARGET_COLOR, 1.5f);
    }
  }
}
#endif

template <typename RendererState>
void addPlayerFigures(RendererState& s, const MatchRenderSnapshot& snapshot,
                      float alpha)
{
  if (s.hideFigures)
  {
    return;
  }
  for (std::size_t index = 0; index < snapshot.players.size(); ++index)
  {
    if (!snapshot.players[index].hidden &&
        !(s.training && !snapshot.players[index].onPitch))
    {
      s.addPlayer(snapshot.players[index], s.slots[index], alpha);
    }
  }
}

/** Collects everything that is depth-sorted, then draws it. */
template <typename RendererState>
void drawSortedScene(RendererState& s, const MatchRenderSnapshot& snapshot,
                     float alpha)
{
  s.points.clear();
  s.primitives.clear();
  s.keys.clear();
  s.texts.clear();
  s.playersOnScreen.clear();
  addPlayerFigures(s, snapshot, alpha);
  // The kit on any pitch (a match has none; a drill on the match pitch may
  // lay cones or poles).
  s.addKit(snapshot);
  if (s.training)
  {
    s.addTrainingGoals(snapshot);
  }
  else
  {
    s.addGoals();
    s.addCornerFlags();
    s.addBoards();
    s.addFixtures();
  }
  // The people round the pitch (a training pitch: only its serving coach).
  for (std::size_t index = 0; index < snapshot.touchline.size(); ++index)
  {
    s.addTouchlinePerson(snapshot.touchline[index], index, alpha);
  }
  if (!snapshot.ball.outOfSight)
  {
    s.addBall(snapshot, alpha);
  }
  // A training session: the other zones' balls.
  for (const MatchRenderBall& extra : snapshot.extraBalls)
  {
    if (!extra.outOfSight)
    {
      s.addExtraBall(extra, alpha);
    }
  }
  s.flushSorted();
}

/** Hands the posed match to the painter; false when it is drawn here. */
template <typename RendererState>
bool paintElsewhere(RendererState& s, const MatchRenderSnapshot& snapshot,
                    const MatchViewport& viewport, float alpha)
{
  if (s.painter == nullptr || s.training)
  {
    return false;
  }
  MatchWorld& scene = s.scene;
  scene.projection = s.projection;
  scene.eye = s.camera.eye();
  scene.target = s.camera.target();
  scene.verticalFov = s.camera.verticalFov();
  scene.nearPlane = Tuning::Camera::NEAR_PLANE;
  scene.farPlane = Tuning::Camera::FAR_PLANE;
  scene.seconds = s.elapsedSeconds;
  scene.frameSeconds = s.frameSeconds;
  scene.day = s.day;
  scene.reducedMotion = s.reducedMotion;
  scene.geometry = &s.geometry;
  scene.kits = s.kits;
  scene.crowdTension = s.crowdTension;
  scene.crowdCelebration = s.crowdCelebration;
  scene.celebratingHome = s.goal.byHome;
  scene.goalActive = s.goal.active;
  scene.goalIndex = s.goal.goalIndex;
  scene.goalImpact = s.goal.impact;
  scene.goalSeconds = s.goal.shownSeconds;
  // Posing the figures also finds the labels' places and the held ball.
  s.points.clear();
  s.primitives.clear();
  s.keys.clear();
  s.texts.clear();
  s.playersOnScreen.clear();
  scene.figures.clear();
  scene.ballVisible = false;
  s.collecting = true;
  addPlayerFigures(s, snapshot, alpha);
  for (std::size_t index = 0; index < snapshot.touchline.size(); ++index)
  {
    s.addTouchlinePerson(snapshot.touchline[index], index, alpha);
  }
  if (!snapshot.ball.outOfSight)
  {
    s.addBall(snapshot, alpha);
  }
  s.collecting = false;
  if (s.painter->paint(scene, viewport, *s.drawList))
  {
    return true;
  }
  // It failed once: the software view takes over for good.
  s.painter.reset();
  return false;
}
}  // namespace

void MatchRenderer3D::setPainter(
    std::unique_ptr<IMatchScenePainter> scenePainter)
{
  state->painter = std::move(scenePainter);
}

bool MatchRenderer3D::hasPainter() const { return state->painter != nullptr; }

void MatchRenderer3D::render(const MatchRenderSnapshot& snapshot,
                             const MatchRenderOptions& options,
                             const MatchViewport& viewport)
{
  ImDrawList* drawList = ImGui::GetWindowDrawList();
  if ((drawList == nullptr) || viewport.width < 2.0F || viewport.height < 2.0F)
  {
    return;
  }
  State& s = *state;
  s.drawList = drawList;
  s.whitePixel = ImGui::GetFontTexUvWhitePixel();
  const float deltaSeconds =
      std::clamp(options.frameSeconds, 0.0F, Tuning::Camera::MAX_FRAME_SECONDS);
  s.elapsedSeconds += deltaSeconds;
  s.frameSeconds = deltaSeconds;
  s.reducedMotion = Theme::reducedMotion();
  applyFrameSettings(s, snapshot, options);

  s.prepareMatch(snapshot);
  if (s.slots.size() != snapshot.players.size())
  {
    s.slots.resize(snapshot.players.size());
  }
  const float alpha = snapshot.interpolationAlpha;
  advanceMatchClock(s, snapshot, alpha);
  s.findBallHolder(snapshot, alpha);
  s.heldBallPlaced = false;
  s.homeKeeperState = snapshot.homeGoalkeeperState;
  s.awayKeeperState = snapshot.awayGoalkeeperState;
  s.playerStats = snapshot.playerStats;
  s.updateGoalMoment(snapshot);
  for (std::size_t index = 0; index < snapshot.players.size(); ++index)
  {
    s.updateMotion(snapshot.players[index], s.slots[index], alpha,
                   deltaSeconds);
  }
  s.detectTouches(snapshot);
  {
    // The crowd rises for shots and stays on its feet a moment after.
    using C = Tuning::Crowd;
    const bool chance = s.livePlay && snapshot.ball.isShot;
    const float rate = chance ? C::RISE_RATE : C::SETTLE_RATE;
    s.crowdTension += ((chance ? 1.0F : 0.0F) - s.crowdTension) *
                      RenderMath::dampingFactor(rate, deltaSeconds);
  }
  s.updateCrowdMotion();
  MatchCameraFocus focus = s.computeFocus(snapshot, deltaSeconds);
  focusActivePlayer(s, focus, snapshot, options, alpha);
  // Mouse input maps through the frame the user was looking at.
  if (s.jumped && options.cameraMode != MatchCameraMode::FREE)
  {
    s.camera.snap(focus, options.cameraMode);
  }
  else
  {
    s.camera.update(focus, options.cameraMode,
                    s.cameraControl(options.cameraInput), deltaSeconds);
  }
  s.projection = RenderMath::Projection::make(
      s.camera.eye(), s.camera.target(), s.camera.verticalFov(),
      Tuning::Camera::NEAR_PLANE, Tuning::Camera::FAR_PLANE,
      {.x = viewport.x,
       .y = viewport.y,
       .width = viewport.width,
       .height = viewport.height});
  s.hasProjection = true;

  drawList->PushClipRect(
      {viewport.x, viewport.y},
      {viewport.x + viewport.width, viewport.y + viewport.height}, true);
  if (paintElsewhere(s, snapshot, viewport, alpha))
  {
    // The picture has its own shadows; the marks on the grass go on top.
    s.drawPlayerCues(snapshot, alpha);
#ifdef DEBUG
    if (options.showAiDebug)
    {
      drawAiTargets(s, snapshot, alpha);
    }
#endif
    s.drawLabelsAndHover(options);
    s.drawScoreBug(snapshot, options);
    s.drawGoalSting(snapshot);
    drawList->PopClipRect();
    return;
  }
  s.drawSky();
  drawGroundLayers(s, snapshot);
  s.drawShadows(snapshot, alpha);
#ifdef DEBUG
  if (options.showAiDebug)
  {
    drawAiTargets(s, snapshot, alpha);
  }
#endif
  if (!s.training)
  {
    s.drawStadium();
  }

  drawSortedScene(s, snapshot, alpha);

  s.drawVignette();
  s.drawLabelsAndHover(options);
  s.drawScoreBug(snapshot, options);
  s.drawGoalSting(snapshot);
  drawList->PopClipRect();
}
