// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/render/match_renderer_2d.h"

#include <fmt/printf.h>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <format>
#include <numbers>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "global/language_manager.h"
#include "global/paths.h"
#include "gui/render/match_kit_colors.h"
#include "gui/render/match_render_2d_tuning.h"
#include "gui/render/match_render_math.h"
#include "gui/render/match_shirt_numbers.h"
#include "gui/render/match_stadium_3d.h"
#include "gui/widgets/theme.h"
#include "model/match_ground.h"
#include "model/match_tuning.h"
#include "model/player.h"
#include "model/role_utils.h"

namespace
{
using Tuning = MatchRender2DTuning;

constexpr float LENGTH = MatchTuning::Pitch::MATCH_LENGTH_METRES;
constexpr float WIDTH = MatchTuning::Pitch::MATCH_WIDTH_METRES;
// Engine points on the match pitch (choice 8: views draw a match-sized pitch).
const MatchPitch& PITCH = MatchPitch::matchSize();
constexpr float PI = std::numbers::pi_v<float>;
constexpr float TWO_PI = 2.0F * PI;
constexpr int BATCH_CHUNK_VERTICES = 2048;

/** Real pitch geometry in metres (Law 1). */
namespace PitchMetres
{
constexpr float CENTRE_CIRCLE = 9.15F;
constexpr float PENALTY_AREA_DEPTH = 16.5F;
constexpr float PENALTY_AREA_WIDTH = 40.32F;
constexpr float GOAL_AREA_DEPTH = 5.5F;
constexpr float GOAL_AREA_WIDTH = 18.32F;
constexpr float PENALTY_SPOT = 11.0F;
constexpr float SPOT_RADIUS = 0.2F;
constexpr float CORNER_ARC = 1.0F;
constexpr float GOAL_WIDTH = 7.32F;
constexpr float GOAL_DEPTH = 2.0F;
}  // namespace PitchMetres

/** Player names are drawn at this share of the UI font size. */
constexpr float NAME_FONT_SCALE = 0.82F;

/** Spectators' clothes on the 2D stands. */
constexpr std::array<ImU32, 8> CLOTHES{
    IM_COL32(46, 50, 60, 255),    IM_COL32(68, 72, 82, 255),
    IM_COL32(96, 98, 106, 255),   IM_COL32(150, 152, 158, 255),
    IM_COL32(200, 200, 204, 255), IM_COL32(120, 64, 54, 255),
    IM_COL32(42, 54, 92, 255),    IM_COL32(206, 178, 148, 255)};

/** "0" to "99" for the tokens. */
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

float unitHash(std::uint32_t a, std::uint32_t b, std::uint32_t salt)
{
  return static_cast<float>(
             cosmeticHash((a * 73856093U) ^ (b * 19349663U) ^ salt) & 0xFFFFU) /
         65535.0F;
}

/// Smooth value noise on a unit lattice (static pitch mottling).
float valueNoise(float x, float y, std::uint32_t salt)
{
  const float fx = std::floor(x);
  const float fy = std::floor(y);
  const auto ix = static_cast<std::uint32_t>(static_cast<std::int32_t>(fx));
  const auto iy = static_cast<std::uint32_t>(static_cast<std::int32_t>(fy));
  const float tx = x - fx;
  const float ty = y - fy;
  const float sx = tx * tx * (3.0F - 2.0F * tx);
  const float sy = ty * ty * (3.0F - 2.0F * ty);
  const float a = unitHash(ix, iy, salt);
  const float b = unitHash(ix + 1U, iy, salt);
  const float c = unitHash(ix, iy + 1U, salt);
  const float d = unitHash(ix + 1U, iy + 1U, salt);
  return std::lerp(std::lerp(a, b, sx), std::lerp(c, d, sx), sy);
}

#ifdef DEBUG
ImU32 intentDebugColor(PlayerIntent intent)
{
  using enum PlayerIntent;
  if (intent == RUN_IN_BEHIND || intent == ATTACK_BOX || intent == OVERLAP)
    return MatchSceneTuning::Marker::DEBUG_RUN_COLOR;
  if (intent == PRESS_BALL || intent == CLAIM_LOOSE_BALL ||
      intent == COVER_PRESS || intent == BLOCK_PASSING_LANE)
  {
    return MatchSceneTuning::Marker::DEBUG_PRESS_COLOR;
  }
  if (intent == OFFER_SUPPORT || intent == RECEIVE_PASS || intent == CARRY_BALL)
  {
    return MatchSceneTuning::Marker::DEBUG_SUPPORT_COLOR;
  }
  return MatchSceneTuning::Marker::DEBUG_TARGET_COLOR;
}
#endif

/** One vertex of a grass cell: light falloff and mottling. */
ImU32 grassVertexColor(int stripe, int band, int row, int column,
                       float cellShade)
{
  using G = Tuning::Grass;
  constexpr int SPLIT = G::CELL_SPLIT;
  const float x =
      LENGTH *
      (static_cast<float>(stripe) + static_cast<float>(column) / SPLIT) /
      static_cast<float>(G::STRIPES);
  const float y = WIDTH *
                  (static_cast<float>(band) + static_cast<float>(row) / SPLIT) /
                  static_cast<float>(G::BANDS);
  const float dx = (x / LENGTH * 2.0F) - 1.0F;
  const float dy = (y / WIDTH * 2.0F) - 1.0F;
  const float reach = std::min(1.0F, (0.55F * dx * dx) + (0.45F * dy * dy));
  const float light = std::lerp(G::LIGHT_CENTRE, G::LIGHT_EDGE, reach);
  const float mottle =
      ((valueNoise(x / G::NOISE_METRES, y / G::NOISE_METRES, 31U) - 0.5F) *
       G::NOISE_STRENGTH) +
      ((valueNoise(x / G::FINE_NOISE_METRES, y / G::FINE_NOISE_METRES, 37U) -
        0.5F) *
       G::FINE_NOISE_STRENGTH);
  return shadeColor(G::PITCH_COLOR, light * cellShade * (1.0F + mottle));
}

/** The grass vertices of one band of one stripe, row by row. */
void fillGrassBand(std::vector<ImU32>& colors, std::size_t& index, int stripe,
                   int band)
{
  using G = Tuning::Grass;
  constexpr int SPLIT = G::CELL_SPLIT;
  constexpr int SIDE = SPLIT + 1;
  // Mown stripes and faint cross bands give the classic checker.
  const float cellShade =
      (stripe % 2 == 0 ? 1.0F + G::STRIPE_CONTRAST
                       : 1.0F - G::STRIPE_CONTRAST) *
      (band % 2 == 0 ? 1.0F + G::BAND_CONTRAST : 1.0F - G::BAND_CONTRAST);
  for (int row = 0; row < SIDE; ++row)
  {
    for (int column = 0; column < SIDE; ++column)
    {
      colors[index++] = grassVertexColor(stripe, band, row, column, cellShade);
    }
  }
}

/** A point of the ball's path, in pitch metres (y from the top touchline). */
struct PathSample
{
  float x = 0.0F;
  float y = 0.0F;
  float height = 0.0F;
  float age = 0.0F;
};

/** One struck ball: its path so far and how long ago it arrived. */
struct Flight
{
  std::array<PathSample, Tuning::Flight::SAMPLES> samples{};
  int count = 0;
  float sampleTimer = 0.0F;
  /** Real seconds since the ball arrived; negative while still travelling. */
  float endedSeconds = -1.0F;
  bool shot = false;
  bool used = false;
};

/** Where a player is drawn this frame. */
struct TokenOnScreen
{
  const MatchRenderPlayer* player = nullptr;
  ImVec2 position;
  ImVec2 direction;
  int number = 0;
};

/** The token nearest to the point within `reach`, or nullptr. */
const TokenOnScreen* tokenUnder(const std::vector<TokenOnScreen>& tokens,
                                ImVec2 point, float reach)
{
  const TokenOnScreen* found = nullptr;
  float nearest = reach * reach;
  for (const TokenOnScreen& token : tokens)
  {
    const float dx = point.x - token.position.x;
    const float dy = point.y - token.position.y;
    const float distance = (dx * dx) + (dy * dy);
    if (distance < nearest)
    {
      nearest = distance;
      found = &token;
    }
  }
  return found;
}
}  // namespace

struct MatchRenderer2D::State
{
  MatchKits kits;
  TeamID homeTeam = 0;
  TeamID awayTeam = 0;
  bool kitsChosen = false;
  /** Token rings and overlay colours derived from the kits. */
  ImU32 homeOverlay = 0;
  ImU32 awayOverlay = 0;
  MatchShirtNumbers numbers;

  ImDrawList* drawList = nullptr;
  ImFont* shirtNumberFont = nullptr;
  ImVec2 whitePixel;
  MatchViewport viewport;
  float ppm = 1.0F;
  /** The pitch drawn (metres) and whether it is a training pitch (the
   * snapshot's; a match's is 105 x 68). */
  float pitchLength = LENGTH;
  float pitchWidth = WIDTH;
  bool training = false;
  /** The goal drawn: the view's own match goal, or a training pitch's. */
  float goalWidth = PitchMetres::GOAL_WIDTH;
  float goalDepth = PitchMetres::GOAL_DEPTH;
  float goalPost = Tuning::Goal::POST_METRES;
  bool goalPresent = true;
  float uiScale = 1.0F;
  float elapsedSeconds = 0.0F;
  float frameSeconds = 0.0F;
  bool reducedMotion = false;
  int batchVertices = 0;
  int batchIndices = 0;

  // --- ball ------------------------------------------------------------------
  PathSample ball;
  float ballSpeed = 0.0F;
  ImVec2 ballDirection{1.0F, 0.0F};
  float ballSpin = 0.0F;
  std::array<PathSample, Tuning::Ball::TRAIL_SAMPLES> trail{};
  int trailNext = 0;
  float trailTimer = 0.0F;

  // --- kicks, flights and offside --------------------------------------------
  const Player* lastPossessor = nullptr;
  PitchPoint lastBallPosition{-1.0F, -1.0F};
  float lastBallStepSpeed = 0.0F;
  std::array<Flight, 2> flights{};
  std::size_t currentFlight = 0;
  /** Defending line (metres) when the last ball was struck, and by whom. */
  float lineAtKick = -1.0F;
  bool kickByHome = false;
  std::size_t seenEvents = 0;
  bool eventsSeen = false;
  float offsideSeconds = -1.0F;
  float offsideX = 0.0F;

  // --- referee signals -------------------------------------------------------
  /** What the referee's chip shows, one signal (beat) after another. */
  enum class RefIcon : std::uint8_t
  {
    STOP,
    YELLOW,
    SECOND_YELLOW,
    RED,
    PLAY_ON,
    ARROW,
    GO
  };
  struct RefBeat
  {
    RefIcon icon = RefIcon::STOP;
    /** The side a play-on or arrow is for. */
    bool home = false;
  };
  std::array<RefBeat, 6> refBeats{};
  std::size_t refBeatCount = 0;
  float refBeatSeconds = 0.0F;
  /** The arrow's restart is a free kick or penalty: it ends with the green
   * whistle (an out-of-play restart's simply ends when it is taken). */
  bool refFoulRestart = false;
  /** Shown while the chip shrinks back after the last beat. */
  RefBeat refShown{};
  float refGrowth = 0.0F;
  /** The free-kick spot (or the foul's, fainter, while advantage is played). */
  bool markerOn = false;
  bool markerFaint = false;
  bool markerHome = false;
  PitchPoint markerSpot;
  float markerAlpha = 0.0F;

  // --- pitch control ---------------------------------------------------------
  std::array<float,
             (Tuning::Pressure::COLUMNS + 1) * (Tuning::Pressure::ROWS + 1)>
      pressure{};
  bool pressureValid = false;

  // --- cached static layers --------------------------------------------------
  /** Grass cell colours (fixed grid, built once). */
  std::vector<ImU32> grassColors;
  /** Stand crowd and boards as quads relative to the viewport origin. */
  std::vector<ImDrawVert> standQuads;
  float standWidth = 0.0F;
  float standHeight = 0.0F;

  std::vector<TokenOnScreen> tokens;

  State()
  {
    tokens.reserve(32);
    standQuads.reserve(24000);
    buildGrassColors();
  }

  // --- helpers ---------------------------------------------------------------
  [[nodiscard]] ImVec2 atMetres(float x, float y) const
  {
    return {viewport.x + (x * ppm), viewport.y + (y * ppm)};
  }
  [[nodiscard]] float px(float logicalPixels) const
  {
    return logicalPixels * uiScale;
  }

  void reserveBatch(int vertices, int indices);
  void releaseBatch();
  void batchQuad(ImVec2 a, ImVec2 b, ImVec2 c, ImVec2 d, ImU32 ca, ImU32 cb,
                 ImU32 cc, ImU32 cd);
  void batchFan(ImVec2 centre, float radiusX, float radiusY, int segments,
                ImU32 inner, ImU32 outer, std::uint32_t salt);

  void prepareMatch(const MatchRenderSnapshot& snapshot);
  void buildGrassColors();
  void buildStands();
  void addStandQuad(float x0, float y0, float x1, float y1, ImU32 color);
  void addBoards(float from, float to, float fixed, bool alongX,
                 std::uint32_t side);
  void addCrowd(float x0, float y0, float x1, float y1, std::uint32_t side,
                float fanShare, const KitColors* fans);
  void updateBall(const MatchRenderSnapshot& snapshot, float alpha);
  void updateEvents(const MatchRenderSnapshot& snapshot);
  void onRefereeEvent(const MatchEvent& event);
  void pushRefBeat(RefIcon icon, bool home);
  void popRefBeat();
  /** Clears the beats, returning a card still to be shown (or nullopt). */
  std::optional<RefBeat> clearRefBeats();
  void updateRefereeSignal(const MatchRenderSnapshot& snapshot);
  /** Whether the beat is over; an arrow may turn into the green whistle. */
  bool advanceRefBeat(RefBeat& beat, const MatchRenderSnapshot& snapshot);
  void detectKick(const MatchRenderSnapshot& snapshot);
  [[nodiscard]] const MatchRenderPlayer* findKicker(
      const MatchRenderSnapshot& snapshot, const Player* possessor,
      float speedJump, float fromX, float fromY) const;
  void updateFlights(const MatchRenderSnapshot& snapshot);
  void updatePressure(const MatchRenderSnapshot& snapshot, float alpha);
  [[nodiscard]] float defendingLine(const MatchRenderSnapshot& snapshot,
                                    bool attackersHome, float ballX) const;

  /** The ground under the players: the stadium or the training pitch. */
  void drawScene(const MatchViewport& ground,
                 const MatchRenderSnapshot& snapshot, bool pressureOverlay);
  void drawStadium();
  void drawGrass();
  void drawGrassCell(ImVec2 topLeft, ImVec2 size, std::size_t& colorIndex);
  /** A training pitch (training ground plan section 18): plain grass over
   * `ground` (the pitch and its margin), the walls, and the kit. */
  void drawTrainingGround(const MatchViewport& ground);
  void drawWalls();
  /** A training session's zone on the ground (plan section 23): a lighter
   * patch of grass, its walls open at its goal mouths, and its goals, all
   * placed and turned as the zone is. */
  void drawZone(const MatchRenderZone& zone);
  void drawKit(const MatchRenderSnapshot& snapshot);
  void drawWear();
  void drawPressure();
  void drawMarkings();
  void drawGoal(bool left);
  void drawOffside();
  void drawFreeKickMarker();
  void drawRefereeSignal(const MatchRenderSnapshot& snapshot, float alpha);
  void drawOfficialSignal(const MatchRenderTouchlinePerson& person,
                          RefBeat beat, float growth, float alpha);
  void drawTouchline(const MatchRenderSnapshot& snapshot, float alpha);
  void drawCoachWedge(const MatchRenderTouchlinePerson& person, ImVec2 centre,
                      float radius, float alpha);
  void drawFlights();
  void drawTrail();
  void drawTokens(const MatchRenderSnapshot& snapshot,
                  const MatchRenderOptions& options, float alpha);
  void drawToken(const TokenOnScreen& token, float radius, bool hovered);
  /** The shirt numbers' font, added to the atlas on first use. */
  ImFont* loadShirtFont();
  void drawShirtNumber(const TokenOnScreen& token, float fontSize, ImU32 color);
  void drawBall();
};

void MatchRenderer2D::State::reserveBatch(int vertices, int indices)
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

void MatchRenderer2D::State::releaseBatch()
{
  if (batchVertices > 0 || batchIndices > 0)
  {
    drawList->PrimUnreserve(batchIndices, batchVertices);
  }
  batchVertices = 0;
  batchIndices = 0;
}

void MatchRenderer2D::State::batchQuad(ImVec2 a, ImVec2 b, ImVec2 c, ImVec2 d,
                                       ImU32 ca, ImU32 cb, ImU32 cc, ImU32 cd)
{
  reserveBatch(4, 6);
  const auto first = static_cast<ImDrawIdx>(drawList->_VtxCurrentIdx);
  drawList->PrimWriteVtx(a, whitePixel, ca);
  drawList->PrimWriteVtx(b, whitePixel, cb);
  drawList->PrimWriteVtx(c, whitePixel, cc);
  drawList->PrimWriteVtx(d, whitePixel, cd);
  drawList->PrimWriteIdx(first);
  drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + 1));
  drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + 2));
  drawList->PrimWriteIdx(first);
  drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + 2));
  drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + 3));
  batchVertices -= 4;
  batchIndices -= 6;
}

void MatchRenderer2D::State::batchFan(ImVec2 centre, float radiusX,
                                      float radiusY, int segments, ImU32 inner,
                                      ImU32 outer, std::uint32_t salt)
{
  // A soft blob: full colour at the centre, clear at an irregular rim.
  reserveBatch(segments + 1, segments * 3);
  const auto first = static_cast<ImDrawIdx>(drawList->_VtxCurrentIdx);
  drawList->PrimWriteVtx(centre, whitePixel, inner);
  for (int index = 0; index < segments; ++index)
  {
    const float angle =
        TWO_PI * static_cast<float>(index) / static_cast<float>(segments);
    const float wobble =
        1.0F +
        ((unitHash(salt, static_cast<std::uint32_t>(index), 41U) - 0.5F) *
         0.35F);
    drawList->PrimWriteVtx({centre.x + (std::cos(angle) * radiusX * wobble),
                            centre.y + (std::sin(angle) * radiusY * wobble)},
                           whitePixel, outer);
  }
  for (int index = 0; index < segments; ++index)
  {
    drawList->PrimWriteIdx(first);
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + 1 + index));
    drawList->PrimWriteIdx(
        static_cast<ImDrawIdx>(first + 1 + ((index + 1) % segments)));
  }
  batchVertices -= segments + 1;
  batchIndices -= segments * 3;
}

void MatchRenderer2D::State::prepareMatch(const MatchRenderSnapshot& snapshot)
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
  if (kitsChosen && home == homeTeam && away == awayTeam)
  {
    return;
  }
  // The same strips as the 3D view, chosen once per fixture.
  kits = chooseMatchKits(home, away);
  homeTeam = home;
  awayTeam = away;
  kitsChosen = true;
  numbers.reset(snapshot);
  flights = {};
  trail = {};
  lastPossessor = nullptr;
  eventsSeen = false;
  offsideSeconds = -1.0F;
  refBeatCount = 0;
  refGrowth = 0.0F;
  markerOn = false;
  markerAlpha = 0.0F;
  pressureValid = false;
  standWidth = 0.0F;

  // Overlay colours must stand out on the grass and from each other.
  const auto onGrass = [](const KitColors& kit)
  {
    return kitColorDistance(kit.shirt, Tuning::Grass::PITCH_COLOR) <
                   KIT_CLASH_DISTANCE
               ? kit.trim
               : kit.shirt;
  };
  homeOverlay = onGrass(kits.home);
  awayOverlay = onGrass(kits.away);
  if (kitColorDistance(homeOverlay, awayOverlay) < KIT_CLASH_DISTANCE)
  {
    awayOverlay = kits.away.trim;
    if (kitColorDistance(homeOverlay, awayOverlay) < KIT_CLASH_DISTANCE)
    {
      awayOverlay =
          kitColorDistance(homeOverlay, IM_COL32_WHITE) > KIT_CLASH_DISTANCE
              ? IM_COL32(240, 242, 245, 255)
              : IM_COL32(20, 22, 28, 255);
    }
  }
}

void MatchRenderer2D::State::buildGrassColors()
{
  using G = Tuning::Grass;
  constexpr int SPLIT = G::CELL_SPLIT;
  constexpr int SIDE = SPLIT + 1;
  grassColors.resize(
      static_cast<std::size_t>(G::STRIPES * G::BANDS * SIDE * SIDE));
  std::size_t index = 0;
  for (int stripe = 0; stripe < G::STRIPES; ++stripe)
  {
    for (int band = 0; band < G::BANDS; ++band)
    {
      fillGrassBand(grassColors, index, stripe, band);
    }
  }
}

void MatchRenderer2D::State::buildStands()
{
  // Rebuilt only when the view size, UI scale or fixture changes: the crowd
  // and boards are stored relative to the viewport origin. Distances are
  // the engine's (MatchTuning::Pitch), in metres.
  using S = Tuning::Stadium;
  using P = MatchTuning::Pitch;
  standQuads.clear();
  standWidth = viewport.width;
  standHeight = viewport.height;
  const float width = viewport.width;
  const float height = viewport.height;
  const ImVec2 apron = stadiumApron2D(viewport);
  const float sideBoard = P::BOARDS_SIDE_METRES * ppm;
  const float endBoard = P::BOARDS_END_METRES * ppm;
  const float board = std::max(1.0F, S::BOARD_DEPTH_METRES * ppm);
  const float sideWall = P::STAND_SIDE_METRES * ppm;
  const float endWall = P::STAND_END_METRES * ppm;
  // Advertising boards, their pitch side on the engine's boards line.
  addBoards(-endBoard, width + endBoard, -sideBoard - board, true, 0U);
  // Along the bottom, open at the technical areas and the tunnel.
  for (const MatchGround::Match::Span& span : MatchGround::Match::BOTTOM_BOARDS)
  {
    addBoards(span.from * ppm, span.to * ppm, height + sideBoard, true, 1U);
  }
  addBoards(-sideBoard, height + sideBoard, -endBoard - board, false, 2U);
  addBoards(-sideBoard, height + sideBoard, width + endBoard, false, 3U);

  // Spectators: club colours behind the goals.
  addCrowd(-apron.x, -apron.y, width + apron.x, -sideWall, 0U,
           S::SIDE_FAN_SHARE, &kits.home);
  addCrowd(-apron.x, height + sideWall, width + apron.x, height + apron.y, 1U,
           S::SIDE_FAN_SHARE, &kits.home);
  // The home end sits behind the left goal, the away fans behind the right.
  addCrowd(-apron.x, -sideWall, -endWall, height + sideWall, 2U,
           S::END_FAN_SHARE, &kits.home);
  addCrowd(width + endWall, -sideWall, width + apron.x, height + sideWall, 3U,
           S::END_FAN_SHARE, &kits.away);
}

void MatchRenderer2D::State::addStandQuad(float x0, float y0, float x1,
                                          float y1, ImU32 color)
{
  for (const ImVec2 corner :
       {ImVec2{x0, y0}, ImVec2{x1, y0}, ImVec2{x1, y1}, ImVec2{x0, y1}})
  {
    ImDrawVert& vertex = standQuads.emplace_back();
    vertex.pos = corner;
    vertex.uv = {0.0F, 0.0F};
    vertex.col = color;
  }
}

void MatchRenderer2D::State::addBoards(float from, float to, float fixed,
                                       bool alongX, std::uint32_t side)
{
  using S = Tuning::Stadium;
  const float board = std::max(1.0F, S::BOARD_DEPTH_METRES * ppm);
  const float boardPixels = S::BOARD_LENGTH_METRES * ppm;
  for (std::size_t boardIndex = 0;; ++boardIndex)
  {
    const float start = from + (static_cast<float>(boardIndex) * boardPixels);
    if (!(start < to))
    {
      break;
    }
    const float end = std::min(to, start + boardPixels - px(1.0F));
    const ImU32 color = shadeColor(
        Stadium3D::SPONSORS[(static_cast<std::size_t>(side) * 3U + boardIndex) %
                            Stadium3D::SPONSORS.size()]
            .background,
        0.85F);
    if (alongX)
    {
      addStandQuad(start, fixed, end, fixed + board, color);
    }
    else
    {
      addStandQuad(fixed, start, fixed + board, end, color);
    }
  }
}

void MatchRenderer2D::State::addCrowd(float x0, float y0, float x1, float y1,
                                      std::uint32_t side, float fanShare,
                                      const KitColors* fans)
{
  // A jittered seat grid (a dot a row).
  using S = Tuning::Stadium;
  const float step = std::max(2.0F, S::ROW_METRES * ppm);
  const float dot = step * S::CROWD_SIZE_SHARE;
  if (x1 - x0 < step || y1 - y0 < step)
  {
    return;
  }
  const auto columns = static_cast<int>((x1 - x0) / step);
  const auto rows = static_cast<int>((y1 - y0) / step);
  const float originX =
      x0 + (((x1 - x0) - static_cast<float>(columns) * step) * 0.5F);
  const float originY =
      y0 + (((y1 - y0) - static_cast<float>(rows) * step) * 0.5F);
  for (int row = 0; row < rows; ++row)
  {
    for (int column = 0; column < columns; ++column)
    {
      const auto cx = static_cast<std::uint32_t>(column);
      const auto cy = static_cast<std::uint32_t>(row) + (side * 4096U);
      if (unitHash(cx, cy, S::SEED) < S::EMPTY_SEAT_SHARE)
      {
        continue;
      }
      const float jitterX =
          (unitHash(cx, cy, S::SEED + 1U) - 0.5F) * step * 0.3F;
      const float jitterY =
          (unitHash(cx, cy, S::SEED + 2U) - 0.5F) * step * 0.3F;
      const float size = dot * (0.85F + 0.3F * unitHash(cx, cy, S::SEED + 3U));
      const float pick = unitHash(cx, cy, S::SEED + 4U);
      ImU32 color = CLOTHES[static_cast<std::size_t>(
          unitHash(cx, cy, S::SEED + 5U) * 7.99F)];
      if (fans && pick < fanShare)
      {
        color = pick < fanShare * 0.6F ? fans->shirt : fans->trim;
      }
      color =
          shadeColor(color, 0.72F + (0.2F * unitHash(cx, cy, S::SEED + 6U)));
      const float x = originX + ((static_cast<float>(column) + 0.5F) * step) +
                      jitterX - (size * 0.5F);
      const float y = originY + ((static_cast<float>(row) + 0.5F) * step) +
                      jitterY - (size * 0.5F);
      addStandQuad(x, y, x + size, y + size, color);
    }
  }
}

void MatchRenderer2D::State::updateBall(const MatchRenderSnapshot& snapshot,
                                        float alpha)
{
  const MatchRenderBall& source = snapshot.ball;
  const PitchPoint position = lerpRenderPosition(source.previousPosition,
                                                 source.currentPosition, alpha);
  const float previousX = ball.x;
  const float previousY = ball.y;
  ball.x = position.x;
  ball.y = position.y;
  ball.height = std::max(
      0.0F,
      source.previousHeightMetres +
          ((source.currentHeightMetres - source.previousHeightMetres) * alpha));
  const float stepX = source.currentPosition.x - source.previousPosition.x;
  const float stepY = source.currentPosition.y - source.previousPosition.y;
  ballSpeed =
      std::hypot(stepX, stepY) / MatchTuning::Timing::FIXED_STEP_SECONDS;
  if (std::hypot(stepX, stepY) > 1e-4F)
  {
    const float length = std::hypot(stepX, stepY);
    ballDirection = {stepX / length, stepY / length};
  }
  // The patches roll with the distance the drawn ball covers.
  const float moved = std::hypot(ball.x - previousX, ball.y - previousY);
  if (moved < Tuning::Ball::JUMP_METRES)
  {
    ballSpin = std::fmod(
        ballSpin + std::min(moved / Tuning::Ball::RADIUS_METRES * 0.3F, 0.9F),
        TWO_PI);
  }

  // A short trail of where the drawn ball has just been (real time).
  using B = Tuning::Ball;
  const bool teleported = moved >= Tuning::Ball::JUMP_METRES;
  if (teleported)
  {
    // A restart or playback jump: nothing from before carries over.
    trail = {};
    flights = {};
  }
  for (PathSample& sample : trail)
  {
    sample.age += frameSeconds;
  }
  trailTimer += frameSeconds;
  if (trailTimer >= B::TRAIL_SECONDS / static_cast<float>(B::TRAIL_SAMPLES) ||
      teleported)
  {
    trailTimer = 0.0F;
    trail[static_cast<std::size_t>(trailNext)] = {
        .x = ball.x, .y = ball.y, .height = ball.height, .age = 0.0F};
    trailNext = (trailNext + 1) % B::TRAIL_SAMPLES;
  }
}

float MatchRenderer2D::State::defendingLine(const MatchRenderSnapshot& snapshot,
                                            bool attackersHome,
                                            float ballX) const
{
  // The second-last defender (or the ball, or halfway, whichever is nearer
  // the goal line) of the side defending against the attackers.
  float keeperX = attackersHome ? pitchLength : 0.0F;
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if (player.isHomeTeam == attackersHome || !player.onPitch)
    {
      continue;
    }
    if (player.isGoalkeeper)
    {
      keeperX = player.currentPosition.x;
    }
  }
  // The defenders' own goal is the one their keeper guards.
  const bool towardsHigh = keeperX > pitchLength * 0.5F;
  float first = FLT_MAX;
  float second = FLT_MAX;
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if (player.isHomeTeam == attackersHome || !player.onPitch)
    {
      continue;
    }
    const float x = player.currentPosition.x;
    const float fromGoal = towardsHigh ? pitchLength - x : x;
    if (fromGoal < first)
    {
      second = first;
      first = fromGoal;
    }
    else if (fromGoal < second)
    {
      second = fromGoal;
    }
  }
  if (second == FLT_MAX)
  {
    return -1.0F;
  }
  const float ballFromGoal = towardsHigh ? pitchLength - ballX : ballX;
  const float line = std::min({second, ballFromGoal, pitchLength * 0.5F});
  return towardsHigh ? pitchLength - line : line;
}

void MatchRenderer2D::State::updateEvents(const MatchRenderSnapshot& snapshot)
{
  if (offsideSeconds >= 0.0F)
  {
    offsideSeconds += frameSeconds;
  }
  if (offsideSeconds > Tuning::Offside::SECONDS)
  {
    offsideSeconds = -1.0F;
  }
  if (snapshot.events == nullptr)
  {
    return;
  }
  const std::vector<MatchEvent>& events = *snapshot.events;
  if (!eventsSeen || events.size() < seenEvents)
  {
    // Nothing flashes for what happened before the view opened.
    seenEvents = events.size();
    eventsSeen = true;
    return;
  }
  for (std::size_t index = seenEvents; index < events.size(); ++index)
  {
    const MatchEvent& event = events[index];
    onRefereeEvent(event);
    if (event.type != MatchEventType::OFFSIDE)
    {
      continue;
    }
    // The line is where the defence stood when the pass was played.
    const bool fromKick =
        lineAtKick >= 0.0F && event.hasTeam && event.isHomeTeam == kickByHome;
    offsideX = fromKick ? lineAtKick : event.position.x;
    offsideSeconds = 0.0F;
  }
  seenEvents = events.size();
}

void MatchRenderer2D::State::pushRefBeat(RefIcon icon, bool home)
{
  if (refBeatCount == 0)
  {
    refBeatSeconds = 0.0F;
  }
  if (refBeatCount < refBeats.size())
  {
    refBeats[refBeatCount++] = {.icon = icon, .home = home};
  }
}

void MatchRenderer2D::State::popRefBeat()
{
  if (refBeatCount == 0)
  {
    return;
  }
  for (std::size_t index = 1; index < refBeatCount; ++index)
  {
    refBeats[index - 1] = refBeats[index];
  }
  --refBeatCount;
  refBeatSeconds = 0.0F;
}

std::optional<MatchRenderer2D::State::RefBeat>
MatchRenderer2D::State::clearRefBeats()
{
  using enum RefIcon;
  std::optional<RefBeat> card;
  for (std::size_t index = 0; index < refBeatCount; ++index)
  {
    const RefIcon icon = refBeats[index].icon;
    if (icon == YELLOW || icon == SECOND_YELLOW || icon == RED)
    {
      card = refBeats[index];
    }
  }
  refBeatCount = 0;
  refBeatSeconds = 0.0F;
  return card;
}

void MatchRenderer2D::State::onRefereeEvent(const MatchEvent& event)
{
  // The engine logs one decision in a single step: FOUL (or OFFSIDE), then
  // any card, then ADVANTAGE or the FREE_KICK / PENALTY; an advantage called
  // back comes later as a FREE_KICK on its own.
  switch (event.type)
  {
    case MatchEventType::FOUL:
    case MatchEventType::OFFSIDE:
      clearRefBeats();
      markerOn = false;
      pushRefBeat(RefIcon::STOP, false);
      return;
    case MatchEventType::YELLOW_CARD:
      pushRefBeat(RefIcon::YELLOW, event.isHomeTeam);
      return;
    case MatchEventType::SECOND_YELLOW:
      pushRefBeat(RefIcon::SECOND_YELLOW, event.isHomeTeam);
      return;
    case MatchEventType::RED_CARD:
      pushRefBeat(RefIcon::RED, event.isHomeTeam);
      return;
    case MatchEventType::ADVANTAGE:
    {
      // Play goes on: no whistle; a card for the foul once it is over.
      const std::optional<RefBeat> card = clearRefBeats();
      pushRefBeat(RefIcon::PLAY_ON, event.isHomeTeam);
      if (card)
      {
        pushRefBeat(card->icon, card->home);
      }
      markerOn = true;
      markerFaint = true;
      markerHome = event.isHomeTeam;
      markerSpot = event.position;
      return;
    }
    case MatchEventType::FREE_KICK:
    case MatchEventType::PENALTY:
    {
      // Stopped (again, for an advantage called back), any card, then the
      // way the free kick goes until it is ready to be taken.
      const std::optional<RefBeat> card = clearRefBeats();
      pushRefBeat(RefIcon::STOP, false);
      if (card)
      {
        pushRefBeat(card->icon, card->home);
      }
      pushRefBeat(RefIcon::ARROW, event.isHomeTeam);
      refFoulRestart = true;
      markerOn = true;
      markerFaint = false;
      markerHome = event.isHomeTeam;
      markerSpot = event.position;
      return;
    }
    case MatchEventType::THROW_IN:
    case MatchEventType::CORNER:
    case MatchEventType::GOAL_KICK:
    {
      // Out of play: no whistle, just the way the restart goes (after a
      // card still owed from an advantage).
      if (const std::optional<RefBeat> card = clearRefBeats(); card)
      {
        pushRefBeat(card->icon, card->home);
      }
      pushRefBeat(RefIcon::ARROW, event.isHomeTeam);
      refFoulRestart = false;
      markerOn = false;
      return;
    }
    case MatchEventType::GOAL:
    case MatchEventType::OWN_GOAL:
    case MatchEventType::KICK_OFF:
    case MatchEventType::HALF_TIME:
    case MatchEventType::SECOND_HALF:
    case MatchEventType::FULL_TIME:
    case MatchEventType::PENALTY_SHOOTOUT:
      clearRefBeats();
      markerOn = false;
      return;
    default:
      return;
  }
}

bool MatchRenderer2D::State::advanceRefBeat(RefBeat& beat,
                                            const MatchRenderSnapshot& snapshot)
{
  using enum RefIcon;
  using R = Tuning::RefereeSignal;
  switch (beat.icon)
  {
    case STOP:
      return refBeatSeconds >= R::STOP_SECONDS;
    case YELLOW:
    case SECOND_YELLOW:
    case RED:
      return refBeatSeconds >= R::CARD_SECONDS;
    case PLAY_ON:
    {
      const bool done = refBeatSeconds >= R::PLAY_ON_MIN_SECONDS &&
                        !snapshot.advantagePending;
      if (done)
      {
        markerOn = false;
      }
      return done;
    }
    case ARROW:
      if (refBeatSeconds < R::ARROW_MIN_SECONDS)
      {
        break;
      }
      if (!refFoulRestart)
      {
        return snapshot.state == MatchState::PLAYING;
      }
      // Everyone set (or already taken): the spot goes, the whistle blows.
      if (snapshot.restartReady || snapshot.state == MatchState::PLAYING)
      {
        beat.icon = GO;
        refBeatSeconds = 0.0F;
        markerOn = false;
      }
      break;
    case GO:
      return refBeatSeconds >= R::GO_SECONDS;
  }
  return false;
}

void MatchRenderer2D::State::updateRefereeSignal(
    const MatchRenderSnapshot& snapshot)
{
  using R = Tuning::RefereeSignal;
  refBeatSeconds += frameSeconds;
  while (refBeatCount > 0)
  {
    RefBeat& beat = refBeats[0];
    const bool done = advanceRefBeat(beat, snapshot);
    if (!done)
    {
      break;
    }
    popRefBeat();
  }

  if (refBeatCount > 0)
  {
    refShown = refBeats[0];
  }
  const float growTarget = refBeatCount > 0 ? 1.0F : 0.0F;
  if (reducedMotion)
  {
    refGrowth = growTarget;
  }
  else
  {
    const float step = frameSeconds / R::GROW_SECONDS;
    refGrowth = growTarget > refGrowth ? std::min(refGrowth + step, growTarget)
                                       : std::max(refGrowth - step, growTarget);
  }
  float markerTarget = 0.0F;
  if (markerOn)
  {
    markerTarget = markerFaint ? R::ADVANTAGE_MARKER_SHARE : 1.0F;
  }
  const float fade = frameSeconds / R::MARKER_FADE_SECONDS;
  markerAlpha = markerTarget > markerAlpha
                    ? std::min(markerAlpha + fade, markerTarget)
                    : std::max(markerAlpha - fade, markerTarget);
}

const MatchRenderPlayer* MatchRenderer2D::State::findKicker(
    const MatchRenderSnapshot& snapshot, const Player* possessor,
    float speedJump, float fromX, float fromY) const
{
  constexpr float SPEED_JUMP = 5.0F;
  constexpr float REACH_METRES = 2.2F;
  const MatchRenderPlayer* kicker = nullptr;
  if ((lastPossessor != nullptr) && possessor != lastPossessor)
  {
    for (const MatchRenderPlayer& player : snapshot.players)
    {
      if (player.player == lastPossessor)
      {
        kicker = &player;
      }
    }
  }
  else if ((possessor == nullptr) && speedJump >= SPEED_JUMP)
  {
    float best = REACH_METRES;
    for (const MatchRenderPlayer& player : snapshot.players)
    {
      if (!player.onPitch)
      {
        continue;
      }
      const float distance = std::hypot(player.previousPosition.x - fromX,
                                        player.previousPosition.y - fromY);
      if (distance < best)
      {
        best = distance;
        kicker = &player;
      }
    }
  }
  return kicker;
}

void MatchRenderer2D::State::detectKick(const MatchRenderSnapshot& snapshot)
{
  // The same touch heuristics as the 3D view: possession leaving a player
  // at speed, or a sudden jump in ball speed next to someone.
  const MatchRenderBall& source = snapshot.ball;
  const Player* possessor = source.possessedBy;
  if (const bool newStep = source.currentPosition.x != lastBallPosition.x ||
                           source.currentPosition.y != lastBallPosition.y;
      !newStep)
  {
    if (possessor != nullptr)
    {
      lastPossessor = possessor;
    }
    return;
  }
  lastBallPosition = source.currentPosition;
  const float fromX = source.previousPosition.x;
  const float fromY = source.previousPosition.y;
  const float stepMetres = std::hypot(source.currentPosition.x - fromX,
                                      source.currentPosition.y - fromY);
  const float speed = stepMetres / MatchTuning::Timing::FIXED_STEP_SECONDS;
  const float previousSpeed = lastBallStepSpeed;
  lastBallStepSpeed = speed;
  const bool livePlay = snapshot.state == MatchState::PLAYING;
  const MatchRenderPlayer* kicker = nullptr;
  constexpr float MIN_KICK_SPEED = 6.5F;
  if (constexpr float TELEPORT_METRES = 6.0F;
      livePlay && stepMetres < TELEPORT_METRES && speed >= MIN_KICK_SPEED)
  {
    kicker =
        findKicker(snapshot, possessor, speed - previousSpeed, fromX, fromY);
  }
  lastPossessor = possessor;
  if (kicker == nullptr)
  {
    return;
  }

  kickByHome = kicker->isHomeTeam;
  lineAtKick = defendingLine(snapshot, kickByHome, fromX);
  if (Flight& previous = flights[currentFlight];
      previous.used && previous.endedSeconds < 0.0F)
  {
    previous.endedSeconds = 0.0F;
  }
  currentFlight = (currentFlight + 1) % flights.size();
  Flight& flight = flights[currentFlight];
  flight = Flight{};
  flight.used = true;
  flight.shot = source.isShot;
  flight.samples[0] = {.x = fromX,
                       .y = fromY,
                       .height = source.previousHeightMetres,
                       .age = 0.0F};
  flight.count = 1;
}

void MatchRenderer2D::State::updateFlights(const MatchRenderSnapshot& snapshot)
{
  using F = Tuning::Flight;
  const bool travelling = snapshot.state == MatchState::PLAYING &&
                          (snapshot.ball.possessedBy == nullptr) &&
                          ballSpeed >= F::STOP_SPEED;
  for (std::size_t index = 0; index < flights.size(); ++index)
  {
    Flight& flight = flights[index];
    if (!flight.used)
    {
      continue;
    }
    if (flight.endedSeconds >= 0.0F)
    {
      flight.endedSeconds += frameSeconds;
      if (flight.endedSeconds > F::FADE_SECONDS)
      {
        flight.used = false;
      }
      continue;
    }
    if (snapshot.ball.isShot)
    {
      flight.shot = true;
    }
    flight.sampleTimer += frameSeconds;
    const bool full = flight.count >= F::SAMPLES;
    if (!full && flight.sampleTimer >= F::SAMPLE_SECONDS)
    {
      flight.sampleTimer = 0.0F;
      flight.samples[static_cast<std::size_t>(flight.count++)] = ball;
    }
    // The first frames after the strike may still show the kicker in
    // possession; only a later touch or a stop ends the flight.
    if (index == currentFlight && (travelling || flight.count < 3) && !full)
    {
      continue;
    }
    if (flight.count < F::SAMPLES)
    {
      flight.samples[static_cast<std::size_t>(flight.count++)] = ball;
    }
    flight.endedSeconds = 0.0F;
  }
}

void MatchRenderer2D::State::updatePressure(const MatchRenderSnapshot& snapshot,
                                            float alpha)
{
  using P = Tuning::Pressure;
  const float blend =
      pressureValid ? RenderMath::dampingFactor(P::RESPONSE_RATE, frameSeconds)
                    : 1.0F;
  // Players are projected a little along their run: who gets there first.
  std::array<std::array<float, 3>, 32> sources{};
  std::size_t count = 0;
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if (!player.onPitch || count >= sources.size())
    {
      continue;
    }
    const PitchPoint at = lerpRenderPosition(player.previousPosition,
                                             player.currentPosition, alpha);
    const float vx = (player.currentPosition.x - player.previousPosition.x) /
                     MatchTuning::Timing::FIXED_STEP_SECONDS;
    const float vy = (player.currentPosition.y - player.previousPosition.y) /
                     MatchTuning::Timing::FIXED_STEP_SECONDS;
    sources[count++] = {at.x + (vx * P::LOOKAHEAD_SECONDS),
                        at.y + (vy * P::LOOKAHEAD_SECONDS),
                        player.isHomeTeam ? 1.0F : -1.0F};
  }
  const float inverseReach = 1.0F / (P::REACH_METRES * P::REACH_METRES);
  std::size_t index = 0;
  for (int row = 0; row <= P::ROWS; ++row)
  {
    const float y =
        pitchWidth * static_cast<float>(row) / static_cast<float>(P::ROWS);
    for (int column = 0; column <= P::COLUMNS; ++column)
    {
      const float x = pitchLength * static_cast<float>(column) /
                      static_cast<float>(P::COLUMNS);
      float home = 0.0F;
      float away = 0.0F;
      for (std::size_t source = 0; source < count; ++source)
      {
        const float dx = sources[source][0] - x;
        const float dy = sources[source][1] - y;
        const float weight = 1.0F / (1.0F + (dx * dx + dy * dy) * inverseReach);
        (sources[source][2] > 0.0F ? home : away) += weight;
      }
      const float control = (home - away) / (home + away + 1e-3F);
      pressure[index] += (control - pressure[index]) * blend;
      ++index;
    }
  }
  pressureValid = true;
}

void MatchRenderer2D::State::drawStadium()
{
  using S = Tuning::Stadium;
  using P = MatchTuning::Pitch;
  const ImVec2 apron = stadiumApron2D(viewport);
  const float x0 = viewport.x - apron.x;
  const float y0 = viewport.y - apron.y;
  const float x1 = viewport.x + viewport.width + apron.x;
  const float y1 = viewport.y + viewport.height + apron.y;
  const float sideBoard = P::BOARDS_SIDE_METRES * ppm;
  const float endBoard = P::BOARDS_END_METRES * ppm;
  const float sideWall = P::STAND_SIDE_METRES * ppm;
  const float endWall = P::STAND_END_METRES * ppm;
  // Stands from their front wall: lit at the front, fading into the back.
  const ImU32 front = S::STAND_FRONT_COLOR;
  const ImU32 back = S::STAND_BACK_COLOR;
  drawList->AddRectFilledMultiColor({x0, y0}, {x1, viewport.y - sideWall}, back,
                                    back, front, front);
  drawList->AddRectFilledMultiColor(
      {x0, viewport.y + viewport.height + sideWall}, {x1, y1}, front, front,
      back, back);
  drawList->AddRectFilledMultiColor(
      {x0, viewport.y - sideWall},
      {viewport.x - endWall, viewport.y + viewport.height + sideWall}, back,
      front, front, back);
  drawList->AddRectFilledMultiColor(
      {viewport.x + viewport.width + endWall, viewport.y - sideWall},
      {x1, viewport.y + viewport.height + sideWall}, front, back, back, front);
  // The track behind the boards, up to the stand's front wall.
  drawList->AddRectFilled({viewport.x - endWall, viewport.y - sideWall},
                          {viewport.x + viewport.width + endWall,
                           viewport.y + viewport.height + sideWall},
                          S::GAP_COLOR);
  // Run-off grass up to the boards, and on through the technical areas to
  // the dugouts.
  drawList->AddRectFilled({viewport.x - endBoard, viewport.y - sideBoard},
                          {viewport.x + viewport.width + endBoard,
                           viewport.y + viewport.height + sideBoard},
                          Tuning::Grass::RUN_OFF_COLOR);
  const auto screen = [this](float xMetres, float yMetres)
  {
    return ImVec2{viewport.x + (xMetres * ppm), viewport.y + (yMetres * ppm)};
  };
  for (const MatchGround::Match::Rect& area :
       MatchGround::Match::TECHNICAL_AREAS)
  {
    drawList->AddRectFilled(screen(area.x0, MatchGround::Match::BOARDS_Y),
                            screen(area.x1, area.y1),
                            Tuning::Grass::RUN_OFF_COLOR);
  }

  if (standWidth != viewport.width || standHeight != viewport.height)
  {
    buildStands();
  }
  const auto total = static_cast<int>(standQuads.size());
  for (int first = 0; first < total; first += 4)
  {
    reserveBatch(4, 6);
    const auto base = static_cast<ImDrawIdx>(drawList->_VtxCurrentIdx);
    for (int corner = 0; corner < 4; ++corner)
    {
      const ImDrawVert& vertex =
          standQuads[static_cast<std::size_t>(first + corner)];
      drawList->PrimWriteVtx(
          {vertex.pos.x + viewport.x, vertex.pos.y + viewport.y}, whitePixel,
          vertex.col);
    }
    drawList->PrimWriteIdx(base);
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(base + 1));
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(base + 2));
    drawList->PrimWriteIdx(base);
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(base + 2));
    drawList->PrimWriteIdx(static_cast<ImDrawIdx>(base + 3));
    batchVertices -= 4;
    batchIndices -= 6;
  }
  releaseBatch();

  // The tunnel under the stand, the dugouts' roofs, and the technical
  // areas' dashed lines (1 m from the touchline, and out to the dugouts).
  const MatchGround::Match::Rect& tunnel = MatchGround::Match::TUNNEL;
  drawList->AddRectFilled(screen(tunnel.x0, tunnel.y0),
                          screen(tunnel.x1, tunnel.y1), S::TUNNEL_COLOR);
  const float edge = std::max(1.0F, px(1.0F));
  for (const MatchGround::Match::Rect& dugout : MatchGround::Match::DUGOUTS)
  {
    drawList->AddRectFilled(screen(dugout.x0, dugout.y0),
                            screen(dugout.x1, dugout.y1), S::DUGOUT_ROOF_COLOR);
    drawList->AddLine(screen(dugout.x0, dugout.y0),
                      screen(dugout.x1, dugout.y0), S::DUGOUT_EDGE_COLOR,
                      edge * 2.0F);
    drawList->AddRect(screen(dugout.x0, dugout.y0),
                      screen(dugout.x1, dugout.y1), S::DUGOUT_EDGE_COLOR, 0.0F,
                      0, edge);
  }
  const float line = std::max(1.0F, S::TECHNICAL_LINE_METRES * ppm);
  const auto dashed = [&](float fromX, float fromY, float toX, float toY)
  {
    const float metres = std::hypot(toX - fromX, toY - fromY);
    const int dashes = std::max(
        1, static_cast<int>(metres / (2.0F * S::TECHNICAL_DASH_METRES)));
    for (int dash = 0; dash < dashes; ++dash)
    {
      const float a =
          static_cast<float>(2 * dash) / static_cast<float>((2 * dashes) - 1);
      const float b = static_cast<float>((2 * dash) + 1) /
                      static_cast<float>((2 * dashes) - 1);
      drawList->AddLine(
          screen(fromX + ((toX - fromX) * a), fromY + ((toY - fromY) * a)),
          screen(fromX + ((toX - fromX) * b), fromY + ((toY - fromY) * b)),
          S::TECHNICAL_LINE_COLOR, line);
    }
  };
  for (const MatchGround::Match::Rect& area :
       MatchGround::Match::TECHNICAL_AREAS)
  {
    dashed(area.x0, area.y0, area.x1, area.y0);
    dashed(area.x0, area.y0, area.x0, area.y1);
    dashed(area.x1, area.y0, area.x1, area.y1);
  }
}

void MatchRenderer2D::State::drawGrassCell(ImVec2 topLeft, ImVec2 size,
                                           std::size_t& colorIndex)
{
  using G = Tuning::Grass;
  constexpr int SPLIT = G::CELL_SPLIT;
  constexpr int SIDE = SPLIT + 1;
  reserveBatch(SIDE * SIDE, SPLIT * SPLIT * 6);
  const auto base = static_cast<ImDrawIdx>(drawList->_VtxCurrentIdx);
  for (int row = 0; row < SIDE; ++row)
  {
    for (int column = 0; column < SIDE; ++column)
    {
      drawList->PrimWriteVtx(
          {topLeft.x + (size.x * static_cast<float>(column) / SPLIT),
           topLeft.y + (size.y * static_cast<float>(row) / SPLIT)},
          whitePixel, grassColors[colorIndex++]);
    }
  }
  for (int row = 0; row < SPLIT; ++row)
  {
    for (int column = 0; column < SPLIT; ++column)
    {
      const auto corner = static_cast<ImDrawIdx>(base + (row * SIDE) + column);
      drawList->PrimWriteIdx(corner);
      drawList->PrimWriteIdx(static_cast<ImDrawIdx>(corner + 1));
      drawList->PrimWriteIdx(static_cast<ImDrawIdx>(corner + SIDE + 1));
      drawList->PrimWriteIdx(corner);
      drawList->PrimWriteIdx(static_cast<ImDrawIdx>(corner + SIDE + 1));
      drawList->PrimWriteIdx(static_cast<ImDrawIdx>(corner + SIDE));
    }
  }
  batchVertices -= SIDE * SIDE;
  batchIndices -= SPLIT * SPLIT * 6;
}

void MatchRenderer2D::State::drawGrass()
{
  using G = Tuning::Grass;
  const float cellWidth = viewport.width / static_cast<float>(G::STRIPES);
  const float cellHeight = viewport.height / static_cast<float>(G::BANDS);
  std::size_t colorIndex = 0;
  for (int stripe = 0; stripe < G::STRIPES; ++stripe)
  {
    const float left = viewport.x + (cellWidth * static_cast<float>(stripe));
    for (int band = 0; band < G::BANDS; ++band)
    {
      const float top = viewport.y + (cellHeight * static_cast<float>(band));
      drawGrassCell({left, top}, {cellWidth, cellHeight}, colorIndex);
    }
  }
  releaseBatch();
}

void MatchRenderer2D::State::drawTrainingGround(const MatchViewport& ground)
{
  using G = Tuning::Grass;
  // Plain grass: no stripes or lines; a shade darker outside the walls.
  drawList->AddRectFilled({ground.x, ground.y},
                          {ground.x + ground.width, ground.y + ground.height},
                          shadeColor(G::PITCH_COLOR, 0.86F));
  drawList->AddRectFilled(
      {viewport.x, viewport.y},
      {viewport.x + viewport.width, viewport.y + viewport.height},
      G::PITCH_COLOR);
}

void MatchRenderer2D::State::drawWalls()
{
  // The walls (netting, unlimited height in the engine), drawn as a line
  // round the pitch, open at the goal mouths.
  constexpr ImU32 WALL_COLOR = IM_COL32(30, 36, 40, 230);
  const float thickness = std::max(px(2.0F), 0.08F * ppm);
  const float left = viewport.x;
  const float right = viewport.x + viewport.width;
  const float top = viewport.y;
  const float bottom = viewport.y + viewport.height;
  drawList->AddLine({left, top}, {right, top}, WALL_COLOR, thickness);
  drawList->AddLine({left, bottom}, {right, bottom}, WALL_COLOR, thickness);
  const float middle = viewport.y + (0.5F * viewport.height);
  const float gap = goalPresent ? (0.5F * goalWidth + goalPost) * ppm : 0.0F;
  for (const float x : {left, right})
  {
    drawList->AddLine({x, top}, {x, middle - gap}, WALL_COLOR, thickness);
    drawList->AddLine({x, middle + gap}, {x, bottom}, WALL_COLOR, thickness);
  }
}

void MatchRenderer2D::State::drawZone(const MatchRenderZone& zone)
{
  using G = Tuning::Goal;
  constexpr ImU32 WALL_COLOR = IM_COL32(30, 36, 40, 230);
  const float length = zone.lengthMetres;
  const float width = zone.widthMetres;
  const auto at = [&](float x, float y)
  {
    const PitchPoint ground = zone.toGround(PitchPoint{x, y});
    return atMetres(ground.x, ground.y);
  };
  // The zone's grass, a shade lighter than the ground round it.
  drawList->AddQuadFilled(at(0.0F, 0.0F), at(length, 0.0F), at(length, width),
                          at(0.0F, width), IM_COL32(255, 255, 255, 18));
  // Its walls: the sides whole, each end open at its goal mouth.
  const float thickness = std::max(px(2.0F), 0.08F * ppm);
  const float middle = 0.5F * width;
  const bool goals = zone.goal.present();
  const float gap = goals ? zone.goal.halfWidth + zone.goal.post : 0.0F;
  drawList->AddLine(at(0.0F, 0.0F), at(length, 0.0F), WALL_COLOR, thickness);
  drawList->AddLine(at(0.0F, width), at(length, width), WALL_COLOR, thickness);
  for (const float x : {0.0F, length})
  {
    drawList->AddLine(at(x, 0.0F), at(x, middle - gap), WALL_COLOR, thickness);
    drawList->AddLine(at(x, middle + gap), at(x, width), WALL_COLOR, thickness);
  }
  if (!goals)
  {
    return;
  }
  // Its goals: the net behind the line, a few strands, the frame.
  const float half = zone.goal.halfWidth;
  const float depth = zone.goal.netDepth;
  const float strand = std::max(1.0F, px(0.75F));
  const float post = std::max(px(G::MIN_POST_PIXELS), zone.goal.post * ppm);
  for (const bool right : {false, true})
  {
    const float line = right ? length : 0.0F;
    const float back = right ? length + depth : -depth;
    drawList->AddQuadFilled(at(line, middle - half), at(back, middle - half),
                            at(back, middle + half), at(line, middle + half),
                            G::NET_FILL_COLOR);
    for (int column = 1; column <= G::NET_COLUMNS; ++column)
    {
      const float x = line + ((back - line) * static_cast<float>(column) /
                              static_cast<float>(G::NET_COLUMNS));
      drawList->AddLine(at(x, middle - half), at(x, middle + half),
                        G::NET_LINE_COLOR, strand);
    }
    drawList->AddLine(at(line, middle - half), at(back, middle - half),
                      G::NET_LINE_COLOR, strand * 1.6F);
    drawList->AddLine(at(line, middle + half), at(back, middle + half),
                      G::NET_LINE_COLOR, strand * 1.6F);
    drawList->AddLine(at(line, middle - half), at(line, middle + half),
                      G::POST_COLOR, post);
    drawList->AddCircleFilled(at(line, middle - half), post * 0.9F,
                              G::POST_COLOR);
    drawList->AddCircleFilled(at(line, middle + half), post * 0.9F,
                              G::POST_COLOR);
  }
}

void MatchRenderer2D::State::drawKit(const MatchRenderSnapshot& snapshot)
{
  const PitchKit::Layout& kit = snapshot.kit;
  if (kit.empty())
  {
    return;
  }
  const float lineThickness = std::max(px(1.5F), 0.08F * ppm);
  for (const PitchKit::Area& area : kit.areas)
  {
    drawList->AddRect(atMetres(area.min.x, area.min.y),
                      atMetres(area.max.x, area.max.y), area.colour, 0.0F, 0,
                      lineThickness);
  }
  for (const PitchKit::Line& line : kit.lines)
  {
    drawList->AddLine(atMetres(line.from.x, line.from.y),
                      atMetres(line.to.x, line.to.y), line.colour,
                      lineThickness);
  }
  // Cones to scale, never smaller than a few pixels; a tall cone gets a
  // dark rim so it reads apart from a flat disc.
  const float radius = std::max(px(3.0F), PitchKit::CONE_RADIUS_METRES * ppm);
  for (const PitchKit::Cone& cone : kit.cones)
  {
    const ImVec2 at = atMetres(cone.at.x, cone.at.y);
    drawList->AddCircleFilled(at, radius, cone.colour);
    if (cone.kind == PitchKit::ConeKind::TALL)
    {
      drawList->AddCircle(at, radius, IM_COL32(20, 20, 20, 200), 0,
                          std::max(px(1.0F), radius * 0.25F));
    }
  }
  // Dummies (plan section 21) from above: a disc of their solid radius
  // (a pole never under a few pixels), with a dark rim.
  for (const PitchKit::Dummy& dummy : kit.dummies)
  {
    const ImVec2 at = atMetres(dummy.at.x, dummy.at.y);
    const float size =
        std::max(px(2.5F), PitchKit::dummyShape(dummy.kind).radius * ppm);
    drawList->AddCircleFilled(at, size, dummy.colour);
    drawList->AddCircle(at, size, IM_COL32(20, 20, 20, 220), 0,
                        std::max(px(1.0F), size * 0.2F));
  }
}

void MatchRenderer2D::State::drawWear()
{
  using G = Tuning::Grass;
  const ImU32 inner = withAlpha(G::WEAR_COLOR, G::WEAR_ALPHA);
  const ImU32 outer = withAlpha(G::WEAR_COLOR, 0);
  batchFan(atMetres(pitchLength * 0.5F, pitchWidth * 0.5F), 1.6F * ppm,
           1.3F * ppm, G::WEAR_SEGMENTS, inner, outer, 1U);
  for (const bool left : {true, false})
  {
    const float line = left ? 0.0F : pitchLength;
    const float inward = left ? 1.0F : -1.0F;
    // The keeper's patch in the goalmouth is the most worn ground there is.
    batchFan(atMetres(line + (inward * 2.2F), pitchWidth * 0.5F), 2.2F * ppm,
             3.4F * ppm, G::WEAR_SEGMENTS, inner, outer, left ? 2U : 3U);
    batchFan(atMetres(line + (inward * PitchMetres::PENALTY_SPOT),
                      pitchWidth * 0.5F),
             1.2F * ppm, 1.0F * ppm, G::WEAR_SEGMENTS, inner, outer,
             left ? 4U : 5U);
  }
  releaseBatch();
}

void MatchRenderer2D::State::drawPressure()
{
  using P = Tuning::Pressure;
  constexpr int SIDE = P::COLUMNS + 1;
  const auto color = [this](float control)
  {
    const float strength = std::min(1.0F, std::abs(control));
    const auto alpha =
        static_cast<std::uint8_t>(P::MAX_ALPHA * strength * strength);
    return withAlpha(control >= 0.0F ? homeOverlay : awayOverlay, alpha);
  };
  for (int row = 0; row < P::ROWS; ++row)
  {
    for (int column = 0; column < P::COLUMNS; ++column)
    {
      const auto at = [&](int c, int r)
      {
        return ImVec2{viewport.x + (viewport.width * static_cast<float>(c) /
                                    static_cast<float>(P::COLUMNS)),
                      viewport.y + (viewport.height * static_cast<float>(r) /
                                    static_cast<float>(P::ROWS))};
      };
      const auto value = [&](int c, int r)
      { return pressure[static_cast<std::size_t>((r * SIDE) + c)]; };
      batchQuad(at(column, row), at(column + 1, row), at(column + 1, row + 1),
                at(column, row + 1), color(value(column, row)),
                color(value(column + 1, row)),
                color(value(column + 1, row + 1)),
                color(value(column, row + 1)));
    }
  }
  releaseBatch();
}

void MatchRenderer2D::State::drawMarkings()
{
  namespace M = PitchMetres;
  using L = Tuning::Lines;
  const ImU32 color = L::COLOR;
  const float line = std::max(px(L::MIN_PIXELS), L::WIDTH_METRES * ppm);
  const float half = line * 0.5F;
  const ImVec2 topLeft{viewport.x, viewport.y};
  const ImVec2 bottomRight{viewport.x + viewport.width,
                           viewport.y + viewport.height};
  // Lines are painted inside the field of play (the touchline belongs to it).
  drawList->AddRect({topLeft.x + half, topLeft.y + half},
                    {bottomRight.x - half, bottomRight.y - half}, color, 0.0F,
                    ImDrawFlags_None, line);
  const ImVec2 centre = atMetres(pitchLength * 0.5F, pitchWidth * 0.5F);
  drawList->AddLine({centre.x, topLeft.y}, {centre.x, bottomRight.y}, color,
                    line);
  drawList->AddCircle(centre, M::CENTRE_CIRCLE * ppm, color, 0, line);
  const float spot = std::max(line, M::SPOT_RADIUS * ppm);
  drawList->AddCircleFilled(centre, spot, color);

  const float arcHalf =
      std::acos((M::PENALTY_AREA_DEPTH - M::PENALTY_SPOT) / M::CENTRE_CIRCLE);
  for (const bool left : {true, false})
  {
    const float goalLine = left ? 0.0F : pitchLength;
    const float inward = left ? 1.0F : -1.0F;
    const auto box = [&](float depth, float width)
    {
      // Painted inside the area it bounds, as the touchlines are: its side
      // on the goal line lies on the goal line as drawn.
      const ImVec2 a = atMetres(goalLine, (pitchWidth - width) * 0.5F);
      const ImVec2 b =
          atMetres(goalLine + (inward * depth), (pitchWidth + width) * 0.5F);
      drawList->AddRect({std::min(a.x, b.x) + half, a.y + half},
                        {std::max(a.x, b.x) - half, b.y - half}, color, 0.0F,
                        ImDrawFlags_None, line);
    };
    box(M::PENALTY_AREA_DEPTH, M::PENALTY_AREA_WIDTH);
    box(M::GOAL_AREA_DEPTH, M::GOAL_AREA_WIDTH);
    const ImVec2 penaltySpot =
        atMetres(goalLine + (inward * M::PENALTY_SPOT), pitchWidth * 0.5F);
    drawList->AddCircleFilled(penaltySpot, spot, color);
    const float facing = left ? 0.0F : PI;
    drawList->PathArcTo(penaltySpot, M::CENTRE_CIRCLE * ppm, facing - arcHalf,
                        facing + arcHalf);
    drawList->PathStroke(color, ImDrawFlags_None, line);
  }
  // Corner arcs round the corner of the lines as drawn (inset by half a
  // line), meeting the goal line and touchline there.
  const float corner = std::max((M::CORNER_ARC * ppm) - half, half);
  const ImVec2 innerTopLeft{topLeft.x + half, topLeft.y + half};
  const ImVec2 innerBottomRight{bottomRight.x - half, bottomRight.y - half};
  drawList->PathArcTo(innerTopLeft, corner, 0.0F, PI * 0.5F);
  drawList->PathStroke(color, ImDrawFlags_None, line);
  drawList->PathArcTo({innerBottomRight.x, innerTopLeft.y}, corner, PI * 0.5F,
                      PI);
  drawList->PathStroke(color, ImDrawFlags_None, line);
  drawList->PathArcTo({innerTopLeft.x, innerBottomRight.y}, corner, -PI * 0.5F,
                      0.0F);
  drawList->PathStroke(color, ImDrawFlags_None, line);
  drawList->PathArcTo(innerBottomRight, corner, PI, PI * 1.5F);
  drawList->PathStroke(color, ImDrawFlags_None, line);
}

void MatchRenderer2D::State::drawGoal(bool left)
{
  namespace M = PitchMetres;
  using G = Tuning::Goal;
  const float line = left ? 0.0F : pitchLength;
  const float outward = left ? -1.0F : 1.0F;
  const ImVec2 postA = atMetres(line, (pitchWidth - goalWidth) * 0.5F);
  const ImVec2 postB = atMetres(line, (pitchWidth + goalWidth) * 0.5F);
  const float backX = postA.x + (outward * goalDepth * ppm);
  const float minX = std::min(postA.x, backX);
  const float maxX = std::max(postA.x, backX);
  // Shadow of the frame and net cast towards the bottom right.
  const float shadow = std::max(px(1.5F), 0.35F * ppm);
  drawList->AddRectFilled({minX + shadow, postA.y + shadow},
                          {maxX + shadow, postB.y + shadow}, G::SHADOW_COLOR);
  drawList->AddRectFilled({minX, postA.y}, {maxX, postB.y}, G::NET_FILL_COLOR);
  const float strand = std::max(1.0F, px(0.75F));
  for (int column = 1; column <= G::NET_COLUMNS; ++column)
  {
    const float x =
        postA.x + (outward * goalDepth * ppm * static_cast<float>(column) /
                   static_cast<float>(G::NET_COLUMNS));
    drawList->AddLine({x, postA.y}, {x, postB.y}, G::NET_LINE_COLOR,
                      column == G::NET_COLUMNS ? strand * 1.6F : strand);
  }
  for (int row = 1; row < G::NET_ROWS; ++row)
  {
    const float y = postA.y + ((postB.y - postA.y) * static_cast<float>(row) /
                               static_cast<float>(G::NET_ROWS));
    drawList->AddLine({minX, y}, {maxX, y}, G::NET_LINE_COLOR, strand);
  }
  // Side netting edges, then the crossbar over the goal line and the posts.
  drawList->AddLine(postA, {backX, postA.y}, G::NET_LINE_COLOR, strand * 1.6F);
  drawList->AddLine(postB, {backX, postB.y}, G::NET_LINE_COLOR, strand * 1.6F);
  const float post = std::max(px(G::MIN_POST_PIXELS), goalPost * ppm);
  drawList->AddLine(postA, postB, G::POST_COLOR, post);
  drawList->AddCircleFilled(postA, post * 0.9F, G::POST_COLOR);
  drawList->AddCircleFilled(postB, post * 0.9F, G::POST_COLOR);
}

void MatchRenderer2D::State::drawCoachWedge(
    const MatchRenderTouchlinePerson& person, ImVec2 centre, float radius,
    float alpha)
{
  using K = Tuning::Token;
  using T = Tuning::Touchline;
  const float facing = RenderMath::lerpAngle(person.previousFacingAngle,
                                             person.currentFacingAngle, alpha);
  const ImVec2 dir{std::cos(facing), std::sin(facing)};
  const auto rotate = [&](float angle, float reach)
  {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return ImVec2{centre.x + ((dir.x * c - dir.y * s) * reach),
                  centre.y + ((dir.x * s + dir.y * c) * reach)};
  };
  const float outlineWidth = std::max(1.0F, px(1.0F));
  const ImVec2 tip{centre.x + (dir.x * radius * K::WEDGE_REACH),
                   centre.y + (dir.y * radius * K::WEDGE_REACH)};
  const ImVec2 tipOutline{
      centre.x + (dir.x * (radius * K::WEDGE_REACH + outlineWidth)),
      centre.y + (dir.y * (radius * K::WEDGE_REACH + outlineWidth))};
  drawList->AddTriangleFilled(
      tipOutline, rotate(K::WEDGE_HALF_ANGLE + 0.08F, radius),
      rotate(-K::WEDGE_HALF_ANGLE - 0.08F, radius), T::OUTLINE_COLOR);
  drawList->AddTriangleFilled(tip, rotate(K::WEDGE_HALF_ANGLE, radius * 0.9F),
                              rotate(-K::WEDGE_HALF_ANGLE, radius * 0.9F),
                              K::WEDGE_COLOR);
}

void MatchRenderer2D::State::drawTouchline(const MatchRenderSnapshot& snapshot,
                                           float alpha)
{
  using T = Tuning::Touchline;
  const ImU32 officials = officialsShirtColor(kits);
  for (const MatchRenderTouchlinePerson& person : snapshot.touchline)
  {
    if (person.hidden)
    {
      continue;
    }
    const PitchPoint at = lerpRenderPosition(person.previousPosition,
                                             person.currentPosition, alpha);
    const ImVec2 centre = atMetres(at.x, at.y);
    // His body only: he can't play the ball.
    const float radius =
        std::max(px(T::MIN_RADIUS_PIXELS), T::RADIUS_METRES * ppm);
    if (isOfficial(person.role))
    {
      // In the officials' colours.
      drawList->AddCircleFilled(centre, radius + std::max(1.0F, px(1.0F)),
                                T::OUTLINE_COLOR);
      drawList->AddCircleFilled(centre, radius, officials);
      continue;
    }
    if (person.role == TouchlineRole::SERVER)
    {
      // A training pitch's coach, in a bright training top, with the
      // players' facing wedge so his turn shows (none while he is down).
      if (!person.fallen)
      {
        drawCoachWedge(person, centre, radius, alpha);
      }
      drawList->AddCircleFilled(centre, radius + std::max(1.0F, px(1.0F)),
                                T::OUTLINE_COLOR);
      drawList->AddCircleFilled(centre, radius, T::COACH_COLOR);
      continue;
    }
    const bool manager = person.role == TouchlineRole::MANAGER;
    const KitColors& kit = person.isHomeTeam ? kits.home : kits.away;
    // Subs in training tops of their colours, a player sent off in his kit.
    const bool inColours = person.role == TouchlineRole::SUBSTITUTE ||
                           person.role == TouchlineRole::SENT_OFF;
    ImU32 body = T::STAFF_COLOR;
    if (person.role == TouchlineRole::SUBSTITUTE)
    {
      body = shadeColor(kit.shirt, T::SUB_SHADE);
    }
    else if (person.role == TouchlineRole::SENT_OFF)
    {
      body = kit.shirt;
    }
    else if (manager)
    {
      body = T::SUIT_COLOR;
    }
    drawList->AddCircleFilled(centre, radius + std::max(1.0F, px(1.0F)),
                              T::OUTLINE_COLOR);
    if (!inColours)
    {
      drawList->AddCircleFilled(centre, radius, kit.shirt);
    }
    drawList->AddCircleFilled(centre, inColours ? radius : radius * 0.7F, body);
  }
}

void MatchRenderer2D::State::drawOffside()
{
  using O = Tuning::Offside;
  if (offsideSeconds < 0.0F)
  {
    return;
  }
  const float fadeIn = std::clamp(offsideSeconds / 0.15F, 0.0F, 1.0F);
  const float fadeOut =
      std::clamp((O::SECONDS - offsideSeconds) / 0.6F, 0.0F, 1.0F);
  const float pulse =
      reducedMotion ? 1.0F
                    : 0.7F + (0.3F * std::cos(offsideSeconds * O::PULSE_SPEED));
  const float opacity = std::min(fadeIn, fadeOut) * pulse;
  const auto alpha = static_cast<std::uint8_t>(
      static_cast<float>((O::COLOR >> IM_COL32_A_SHIFT) & 0xFFU) * opacity);
  const ImU32 color = withAlpha(O::COLOR, alpha);
  const float x = viewport.x + (std::clamp(offsideX, 0.0F, pitchLength) * ppm);
  const float thickness = std::max(px(2.0F), 0.2F * ppm);
  // A dashed line across the pitch with a soft glow either side.
  drawList->AddRectFilled(
      {x - (thickness * 2.5F), viewport.y},
      {x + (thickness * 2.5F), viewport.y + viewport.height},
      withAlpha(O::COLOR,
                static_cast<std::uint8_t>(static_cast<float>(alpha) * 0.22F)));
  const float dash = O::DASH_METRES * ppm;
  const float bottom = viewport.y + viewport.height;
  for (std::size_t dashIndex = 0;; ++dashIndex)
  {
    const float y =
        viewport.y + (static_cast<float>(dashIndex) * (dash * 2.0F));
    if (!(y < bottom))
    {
      break;
    }
    drawList->AddLine({x, y}, {x, std::min(y + dash, bottom)}, color,
                      thickness);
  }
}

namespace
{
/** The colour with its own alpha scaled by `opacity` (0..1). */
ImU32 fadedColor(ImU32 color, float opacity)
{
  const auto own = static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFFU);
  return withAlpha(
      color, static_cast<std::uint8_t>(own * std::clamp(opacity, 0.0F, 1.0F)));
}
}  // namespace

void MatchRenderer2D::State::drawFreeKickMarker()
{
  using R = Tuning::RefereeSignal;
  if (markerAlpha <= 0.0F)
  {
    return;
  }
  const ImVec2 centre = atMetres(markerSpot.x, markerSpot.y);
  const float radius = std::max(px(5.0F), R::MARKER_RADIUS_METRES * ppm);
  const float thickness = std::max(px(2.0F), 0.2F * ppm);
  const ImU32 team = markerHome ? kits.home.shirt : kits.away.shirt;
  // A ring in the awarded side's colour, edged dark to read on any grass,
  // round a white spot.
  drawList->AddCircle(centre, radius,
                      fadedColor(IM_COL32(10, 12, 16, 200), markerAlpha), 0,
                      thickness + std::max(1.0F, px(1.5F)));
  drawList->AddCircle(centre, radius, fadedColor(team, markerAlpha), 0,
                      thickness);
  drawList->AddCircleFilled(
      centre, thickness * 0.8F,
      fadedColor(IM_COL32(245, 245, 245, 235), markerAlpha));
}

void MatchRenderer2D::State::drawRefereeSignal(
    const MatchRenderSnapshot& snapshot, float alpha)
{
  using Whistle = MatchRenderTouchlinePerson::Whistle;
  for (const MatchRenderTouchlinePerson& person : snapshot.touchline)
  {
    if (person.hidden)
    {
      continue;
    }
    if (person.role == TouchlineRole::REFEREE && refGrowth > 0.0F)
    {
      drawOfficialSignal(person, refShown, refGrowth, alpha);
    }
    if (person.whistle != Whistle::None)
    {
      drawOfficialSignal(
          person, {person.whistle == Whistle::Go ? RefIcon::GO : RefIcon::STOP},
          1.0F, alpha);
    }
  }
}

void MatchRenderer2D::State::drawOfficialSignal(
    const MatchRenderTouchlinePerson& person, RefBeat beat, float growth,
    float alpha)
{
  using R = Tuning::RefereeSignal;
  const PitchPoint at = lerpRenderPosition(person.previousPosition,
                                           person.currentPosition, alpha);
  const ImVec2 c = atMetres(at.x, at.y);

  // From his body to a player's size, eased.
  const float body = std::max(px(Tuning::Touchline::MIN_RADIUS_PIXELS),
                              Tuning::Touchline::RADIUS_METRES * ppm);
  const float grown =
      std::max(px(R::MIN_GROWN_PIXELS), Tuning::Token::RADIUS_METRES * ppm);
  const float eased = growth * growth * (3.0F - 2.0F * growth);
  const float r = body + ((grown - body) * eased);
  const float outline = std::max(1.0F, px(1.2F));
  drawList->AddCircleFilled(c, r + (outline * 1.5F), officialsShirtColor(kits));
  drawList->AddCircleFilled(c, r, R::CHIP_COLOR);

  // The sign shows once the chip is half grown.
  const float shown = std::clamp((eased - 0.5F) * 2.0F, 0.0F, 1.0F);
  if (shown <= 0.0F)
  {
    return;
  }
  const float s = r * 0.62F;
  const ImU32 edge = fadedColor(IM_COL32(245, 245, 245, 230), shown);
  const float dir = beat.home ? 1.0F : -1.0F;
  const ImU32 team =
      fadedColor(beat.home ? kits.home.shirt : kits.away.shirt, shown);

  const auto whistle = [&](ImU32 color)
  {
    // Side-on pea whistle: a round chamber, the mouthpiece out to the right.
    const ImU32 fill = fadedColor(color, shown);
    drawList->AddRectFilled({c.x - (0.25F * s), c.y - (0.42F * s)},
                            {c.x + (0.80F * s), c.y + (0.02F * s)}, fill,
                            0.08F * s);
    drawList->AddCircleFilled({c.x - (0.25F * s), c.y + (0.12F * s)}, 0.52F * s,
                              fill);
    drawList->AddCircleFilled({c.x - (0.25F * s), c.y + (0.12F * s)}, 0.16F * s,
                              R::CHIP_COLOR);
  };
  const auto card = [&](ImU32 color, float offsetX, float tilt)
  {
    const float w = 0.36F * s;
    const float h = 0.52F * s;
    const ImVec2 o{c.x + (offsetX * s), c.y};
    const float cs = std::cos(tilt);
    const float sn = std::sin(tilt);
    const auto corner = [&](float x, float y)
    { return ImVec2{o.x + (x * cs) - (y * sn), o.y + (x * sn) + (y * cs)}; };
    const std::array<ImVec2, 4> corners{corner(-w, -h), corner(w, -h),
                                        corner(w, h), corner(-w, h)};
    drawList->AddConvexPolyFilled(corners.data(), 4, fadedColor(color, shown));
    drawList->AddPolyline(corners.data(), 4, edge, ImDrawFlags_Closed,
                          std::max(1.0F, px(0.8F)));
  };

  switch (beat.icon)
  {
    case RefIcon::STOP:
      whistle(R::STOP_COLOR);
      break;
    case RefIcon::GO:
      whistle(R::GO_COLOR);
      break;
    case RefIcon::YELLOW:
      card(R::YELLOW_CARD_COLOR, 0.0F, 0.12F);
      break;
    case RefIcon::RED:
      card(R::RED_CARD_COLOR, 0.0F, 0.12F);
      break;
    case RefIcon::SECOND_YELLOW:
      card(R::YELLOW_CARD_COLOR, -0.22F, -0.15F);
      card(R::RED_CARD_COLOR, 0.22F, 0.15F);
      break;
    case RefIcon::ARROW:
    {
      // The way the awarded side attacks, in its colour, edged white.
      const auto p = [&](float x, float y)
      { return ImVec2{c.x + (dir * x * s), c.y + (y * s)}; };
      const std::array<ImVec2, 7> outlinePoints{
          p(-0.75F, -0.17F), p(0.10F, -0.17F), p(0.10F, -0.52F), p(0.80F, 0.0F),
          p(0.10F, 0.52F),   p(0.10F, 0.17F),  p(-0.75F, 0.17F)};
      drawList->AddRectFilled(dir > 0.0F ? p(-0.75F, -0.17F) : p(0.12F, -0.17F),
                              dir > 0.0F ? p(0.12F, 0.17F) : p(-0.75F, 0.17F),
                              team);
      // Clockwise on screen whichever way it points (ImGui's fringe).
      std::array<ImVec2, 3> head{p(0.10F, -0.52F), p(0.80F, 0.0F),
                                 p(0.10F, 0.52F)};
      if (dir < 0.0F)
      {
        std::swap(head[0], head[2]);
      }
      drawList->AddConvexPolyFilled(head.data(), 3, team);
      drawList->AddPolyline(outlinePoints.data(), 7, edge, ImDrawFlags_Closed,
                            std::max(1.0F, px(0.9F)));
      break;
    }
    case RefIcon::PLAY_ON:
    {
      // Play on: two chevrons the way the fouled side attacks.
      const float thick = std::max(px(1.5F), 0.2F * s);
      for (const float offset : {-0.28F, 0.22F})
      {
        const std::array<ImVec2, 3> chevron{
            ImVec2{c.x + (dir * (offset - 0.22F) * s), c.y - (0.48F * s)},
            ImVec2{c.x + (dir * (offset + 0.24F) * s), c.y},
            ImVec2{c.x + (dir * (offset - 0.22F) * s), c.y + (0.48F * s)}};
        drawList->AddPolyline(chevron.data(), 3, edge, ImDrawFlags_None,
                              thick + std::max(1.0F, px(1.6F)));
        drawList->AddPolyline(chevron.data(), 3, team, ImDrawFlags_None, thick);
      }
      break;
    }
  }
}

void MatchRenderer2D::State::drawFlights()
{
  using F = Tuning::Flight;
  const float thickness = std::max(px(1.5F), F::WIDTH_METRES * ppm);
  const auto screen = [this](const PathSample& sample)
  {
    return atMetres(sample.x,
                    sample.y - (sample.height * Tuning::Ball::LIFT_SHARE));
  };
  for (const Flight& flight : flights)
  {
    if (!flight.used || flight.count < 1)
    {
      continue;
    }
    const bool travelling = flight.endedSeconds < 0.0F;
    const int count = flight.count + (travelling ? 1 : 0);
    const auto sampleAt = [&](int index)
    {
      return index < flight.count
                 ? flight.samples[static_cast<std::size_t>(index)]
                 : ball;
    };
    // Very short touches are not worth a path.
    const PathSample& first = flight.samples[0];
    if (const PathSample last = sampleAt(count - 1);
        std::hypot(last.x - first.x, last.y - first.y) < 3.0F)
    {
      continue;
    }
    const float fade =
        travelling ? 1.0F
                   : std::clamp(1.0F - (flight.endedSeconds / F::FADE_SECONDS),
                                0.0F, 1.0F);
    const ImU32 base = flight.shot ? F::SHOT_COLOR : F::PASS_COLOR;
    const float baseAlpha =
        static_cast<float>((base >> IM_COL32_A_SHIFT) & 0xFFU) * fade;
    ImVec2 previous = screen(first);
    for (int index = 1; index < count; ++index)
    {
      const ImVec2 next = screen(sampleAt(index));
      // Older parts of the path are fainter.
      const float along =
          static_cast<float>(index) / static_cast<float>(count - 1);
      const auto alpha =
          static_cast<std::uint8_t>(baseAlpha * (0.3F + 0.7F * along));
      drawList->AddLine(previous, next, withAlpha(base, alpha), thickness);
      previous = next;
    }
    const ImVec2 origin = screen(first);
    drawList->AddCircle(origin, thickness * 2.2F,
                        withAlpha(base, static_cast<std::uint8_t>(baseAlpha)),
                        0, std::max(1.0F, thickness * 0.7F));
    if (!travelling && count >= 2)
    {
      // An arrow head where the ball arrived.
      const ImVec2 tip = screen(sampleAt(count - 1));
      const ImVec2 from = screen(sampleAt(std::max(0, count - 3)));
      float dx = tip.x - from.x;
      float dy = tip.y - from.y;
      const float length = std::hypot(dx, dy);
      if (length > 1e-3F)
      {
        dx /= length;
        dy /= length;
        const float size = thickness * 4.0F;
        drawList->AddTriangleFilled(
            tip,
            {tip.x - (dx * size) - (dy * size * 0.6F),
             tip.y - (dy * size) + (dx * size * 0.6F)},
            {tip.x - (dx * size) + (dy * size * 0.6F),
             tip.y - (dy * size) - (dx * size * 0.6F)},
            withAlpha(base, static_cast<std::uint8_t>(baseAlpha)));
      }
    }
  }
}

void MatchRenderer2D::State::drawTrail()
{
  using B = Tuning::Ball;
  if (reducedMotion || ballSpeed < B::TRAIL_MIN_SPEED)
  {
    return;
  }
  const float radius =
      std::max(px(B::MIN_RADIUS_PIXELS), B::RADIUS_METRES * ppm);
  // Oldest to newest, widening and brightening towards the ball.
  ImVec2 previous{};
  bool hasPrevious = false;
  for (int step = 0; step <= B::TRAIL_SAMPLES; ++step)
  {
    const PathSample* sample = nullptr;
    if (step < B::TRAIL_SAMPLES)
    {
      sample = &trail[static_cast<std::size_t>((trailNext + step) %
                                               B::TRAIL_SAMPLES)];
      if (sample->age > B::TRAIL_SECONDS ||
          (sample->x == 0.0F && sample->y == 0.0F))
      {
        continue;
      }
    }
    else
    {
      sample = &ball;
    }
    const ImVec2 point =
        atMetres(sample->x, sample->y - (sample->height * B::LIFT_SHARE));
    if (hasPrevious)
    {
      const float freshness =
          std::clamp(1.0F - (sample->age / B::TRAIL_SECONDS), 0.0F, 1.0F);
      const auto alpha = static_cast<std::uint8_t>(
          static_cast<float>((B::TRAIL_COLOR >> IM_COL32_A_SHIFT) & 0xFFU) *
          freshness);
      drawList->AddLine(previous, point, withAlpha(B::TRAIL_COLOR, alpha),
                        std::max(1.0F, radius * 1.6F * freshness));
    }
    previous = point;
    hasPrevious = true;
  }
}

ImFont* MatchRenderer2D::State::loadShirtFont()
{
  if (shirtNumberFont != nullptr)
  {
    return shirtNumberFont;
  }
  ImFontAtlas* atlas = ImGui::GetIO().Fonts;
  ImFontConfig config;
  constexpr char FONT_NAME[] = "2D shirt numbers";
  std::ranges::copy(FONT_NAME, config.Name);
  for (ImFont* existing : atlas->Fonts)
  {
    if (std::string_view(existing->GetDebugName()) == FONT_NAME)
    {
      shirtNumberFont = existing;
      break;
    }
  }
  if (shirtNumberFont == nullptr)
  {
    const auto path = AssetPaths::file("assets/fonts/Manrope-Bold.ttf");
    config.Flags |= ImFontFlags_NoLoadError;
    shirtNumberFont = atlas->AddFontFromFileTTF(path.c_str(), 0.0F, &config);
  }
  if (shirtNumberFont == nullptr)
  {
    shirtNumberFont = ImGui::GetFont();
  }
  return shirtNumberFont;
}

void MatchRenderer2D::State::drawShirtNumber(const TokenOnScreen& token,
                                             float fontSize, ImU32 color)
{
  const MatchRenderPlayer& player = *token.player;
  const ImVec2 at = token.position;
  const char* text =
      NUMBER_TEXT[static_cast<std::size_t>(std::clamp(token.number, 0, 99))]
          .data();
  ImFont* font = loadShirtFont();
  auto* baked = font->GetFontBaked(fontSize);
  const float scale = fontSize / baked->Size;
  // Centre the digit shapes, excluding side bearings and line spacing.
  ImVec2 min{FLT_MAX, FLT_MAX};
  ImVec2 max{-FLT_MAX, -FLT_MAX};
  float advance = 0.0F;
  for (const char* digit = text; *digit != '\0'; ++digit)
  {
    const auto* glyph = baked->FindGlyph(static_cast<unsigned char>(*digit));
    min.x = std::min(min.x, advance + glyph->X0);
    min.y = std::min(min.y, glyph->Y0);
    max.x = std::max(max.x, advance + glyph->X1);
    max.y = std::max(max.y, glyph->Y1);
    advance += glyph->AdvanceX;
  }
  ImVec2 origin{at.x - ((min.x + max.x) * scale * 0.5F),
                at.y - ((min.y + max.y) * scale * 0.5F)};
  if ((drawList->Flags & ImDrawListFlags_TextNoPixelSnap) == 0)
  {
    origin = {std::round(origin.x), std::round(origin.y)};
  }
  const int firstVertex = drawList->VtxBuffer.Size;
  drawList->AddText(font, fontSize, origin, color, text);
  if (!player.fallen)
  {
    return;
  }
  // Down: the number turns a quarter, clockwise on his front, the other way
  // on his back (and over again as he rolls); getting up, it turns back
  // upright over the time it takes.
  const float turn = (player.onFront ? 1.0F : -1.0F) * 0.5F *
                     std::numbers::pi_v<float> * (1.0F - player.getUpShare);
  const float c = std::cos(turn);
  const float s = std::sin(turn);
  for (int index = firstVertex; index < drawList->VtxBuffer.Size; ++index)
  {
    ImVec2& point = drawList->VtxBuffer[index].pos;
    const float dx = point.x - at.x;
    const float dy = point.y - at.y;
    point = {at.x + (dx * c) - (dy * s), at.y + (dx * s) + (dy * c)};
  }
}

void MatchRenderer2D::State::drawToken(const TokenOnScreen& token, float radius,
                                       bool hovered)
{
  using T = Tuning::Token;
  const MatchRenderPlayer& player = *token.player;
  const KitColors& teamKit = player.isHomeTeam ? kits.home : kits.away;
  const KitColors& goalkeeperKit =
      player.isHomeTeam ? kits.homeGoalkeeper : kits.awayGoalkeeper;
  const KitColors& kit = player.isGoalkeeper ? goalkeeperKit : teamKit;
  const float fade = player.onPitch ? 1.0F : T::OFF_PITCH_ALPHA;
  const auto faded = [fade](ImU32 color)
  {
    const auto alpha = static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFFU);
    return withAlpha(color, static_cast<std::uint8_t>(alpha * fade));
  };
  // The shorts show as a ring round the shirt; a ring too close to the
  // shirt falls back to the trim, then to a darker shirt.
  ImU32 ring = kit.shorts;
  if (kitColorDistance(ring, kit.shirt) < 70.0F)
  {
    ring = kit.trim;
  }
  if (kitColorDistance(ring, kit.shirt) < 70.0F)
  {
    ring = shadeColor(kit.shirt, 0.6F);
  }
  const bool grassy =
      kitColorDistance(kit.shirt, Tuning::Grass::PITCH_COLOR) <
          KIT_CLASH_DISTANCE &&
      kitColorDistance(ring, Tuning::Grass::PITCH_COLOR) < KIT_CLASH_DISTANCE;
  const ImU32 outline = grassy ? T::LIGHT_OUTLINE_COLOR : T::OUTLINE_COLOR;
  const ImVec2 at = token.position;
  const float outlineWidth = std::max(1.0F, radius * T::OUTLINE_SHARE);

  // Facing wedge first, so only its tip shows past the token (none while
  // he is down after a collision).
  const ImVec2 dir = token.direction;
  const auto rotate = [&](float angle, float reach)
  {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return ImVec2{at.x + ((dir.x * c - dir.y * s) * reach),
                  at.y + ((dir.x * s + dir.y * c) * reach)};
  };
  const ImVec2 tip{at.x + (dir.x * radius * T::WEDGE_REACH),
                   at.y + (dir.y * radius * T::WEDGE_REACH)};
  const ImVec2 tipOutline{
      at.x + (dir.x * (radius * T::WEDGE_REACH + outlineWidth)),
      at.y + (dir.y * (radius * T::WEDGE_REACH + outlineWidth))};
  if (!player.fallen)
  {
    drawList->AddTriangleFilled(
        tipOutline, rotate(T::WEDGE_HALF_ANGLE + 0.08F, radius),
        rotate(-T::WEDGE_HALF_ANGLE - 0.08F, radius), faded(outline));
    drawList->AddTriangleFilled(tip, rotate(T::WEDGE_HALF_ANGLE, radius * 0.9F),
                                rotate(-T::WEDGE_HALF_ANGLE, radius * 0.9F),
                                faded(T::WEDGE_COLOR));
  }

  const float outlineRadius = player.onPitch ? radius : radius + outlineWidth;
  const float shortsRadius = player.onPitch ? radius * T::SHORTS_SHARE : radius;
  drawList->AddCircleFilled(at, outlineRadius, faded(outline));
  drawList->AddCircleFilled(at, shortsRadius, faded(ring));
  drawList->AddCircleFilled(at, radius * T::SHIRT_SHARE, faded(kit.shirt));
  // A soft gloss from the top-left light.
  drawList->AddCircleFilled({at.x - (radius * 0.2F), at.y - (radius * 0.22F)},
                            radius * 0.4F, faded(IM_COL32(255, 255, 255, 30)));

  if (const float fontSize = radius * T::NUMBER_SHARE;
      token.number > 0 && fontSize >= px(T::MIN_NUMBER_PIXELS))
  {
    drawShirtNumber(token, fontSize, faded(kitNumberColor(kit)));
  }
  if (player.yellowCards > 0)
  {
    const ImVec2 card{at.x + (radius * 0.55F), at.y - (radius * 1.1F)};
    drawList->AddRectFilled(
        {card.x - 1.0F, card.y - 1.0F},
        {card.x + (radius * 0.36F) + 1.0F, card.y + (radius * 0.5F) + 1.0F},
        faded(T::OUTLINE_COLOR), radius * 0.06F);
    drawList->AddRectFilled(
        card, {card.x + (radius * 0.36F), card.y + (radius * 0.5F)},
        faded(T::CARD_COLOR), radius * 0.05F);
  }
  if (player.possessesBall)
  {
    const float pulse =
        reducedMotion
            ? 1.0F
            : 0.72F + (0.28F * std::sin(elapsedSeconds * T::PULSE_SPEED));
    drawList->AddCircle(
        at, radius * T::CARRIER_RING_SHARE,
        withAlpha(T::CARRIER_COLOR, static_cast<std::uint8_t>(255.0F * pulse)),
        0, std::max(px(1.5F), radius * 0.17F));
  }
  if (hovered)
  {
    drawList->AddCircle(at, radius * T::HOVER_RING_SHARE, T::HOVER_COLOR, 0,
                        std::max(px(1.0F), radius * 0.1F));
  }
}

void MatchRenderer2D::State::drawTokens(const MatchRenderSnapshot& snapshot,
                                        const MatchRenderOptions& options,
                                        float alpha)
{
  using T = Tuning::Token;
  const float fontSize = ImGui::GetFontSize();
  // His reach to scale, however small the pitch is drawn: the shirt number
  // scales with it (and is left out once too small to read).
  const float radius = T::RADIUS_METRES * ppm;
  tokens.clear();
  for (const MatchRenderPlayer& player : snapshot.players)
  {
    if (player.hidden)
    {
      continue;
    }
    // A training pitch draws only the players in it (a drill's parked
    // players stand off it).
    if (training && !player.onPitch)
    {
      continue;
    }
    const PitchPoint interpolated = lerpRenderPosition(
        player.previousPosition, player.currentPosition, alpha);
    // Facing is a true angle on the ground.
    const float facing = RenderMath::lerpAngle(
        player.previousFacingAngle, player.currentFacingAngle, alpha);
    float dx = std::cos(facing);
    float dy = std::sin(facing);
    const float length = std::max(std::hypot(dx, dy), 1e-4F);
    dx /= length;
    dy /= length;
    tokens.push_back(
        {.player = &player,
         .position = atMetres(interpolated.x, interpolated.y),
         .direction = {dx, dy},
         .number = numbers.numberFor(player, snapshot.playerStats)});
  }

  // Hover picks the nearest token under the mouse.
  const ImVec2 mouse = ImGui::GetMousePos();
  const TokenOnScreen* hovered = tokenUnder(tokens, mouse, radius * 1.3F);

  // Shadows first so no token's shadow falls on a neighbour.
  // On the pitch, his reach; off it (sent off, forced off), his body only,
  // as for the people round the touchline.
  const float offPitchRadius =
      std::max(px(Tuning::Touchline::MIN_RADIUS_PIXELS),
               Tuning::Touchline::RADIUS_METRES * ppm);
  const auto sizeOf = [&](const TokenOnScreen& token)
  { return token.player->onPitch ? radius : offPitchRadius; };
  for (const TokenOnScreen& token : tokens)
  {
    const float size = sizeOf(token);
    const float offset = size * T::SHADOW_OFFSET_SHARE;
    drawList->AddCircleFilled({token.position.x + (offset * 1.6F),
                               token.position.y + (offset * 2.0F)},
                              size * 1.18F, withAlpha(T::SHADOW_COLOR, 30));
    drawList->AddCircleFilled(
        {token.position.x + offset, token.position.y + (offset * 1.3F)},
        size * 1.05F, T::SHADOW_COLOR);
  }
  const TokenOnScreen* carrier = nullptr;
  for (const TokenOnScreen& token : tokens)
  {
    if (token.player->possessesBall)
    {
      carrier = &token;
      continue;
    }
    if (&token == hovered)
    {
      continue;
    }
    drawToken(token, sizeOf(token), false);
  }
  if ((carrier != nullptr) && carrier != hovered)
  {
    drawToken(*carrier, sizeOf(*carrier), false);
  }
  if (hovered != nullptr)
  {
    drawToken(*hovered, sizeOf(*hovered), true);
  }

  // Names sit under the token: by default only the ball carrier and a
  // hovered player are labelled so formations stay readable.
  const float nameSize = fontSize * NAME_FONT_SCALE;
  for (const TokenOnScreen& token : tokens)
  {
    const Player* source = token.player->player;
    if ((source == nullptr) ||
        !(options.showPlayerNames || token.player->possessesBall ||
          &token == hovered))
    {
      continue;
    }
    const std::string& name = source->getLastName();
    const ImVec2 size =
        ImGui::GetFont()->CalcTextSizeA(nameSize, FLT_MAX, 0.0F, name.c_str());
    const ImVec2 origin{token.position.x - (size.x * 0.5F),
                        token.position.y + (radius * 1.35F) + px(2.0F)};
    const float padding = px(3.0F);
    drawList->AddRectFilled(
        {origin.x - padding, origin.y - (padding * 0.4F)},
        {origin.x + size.x + padding, origin.y + size.y + (padding * 0.4F)},
        T::LABEL_BACK_COLOR, px(3.0F));
    drawList->AddText(ImGui::GetFont(), nameSize, origin, T::LABEL_TEXT_COLOR,
                      name.c_str());
  }

  if ((hovered != nullptr) && (hovered->player->player != nullptr))
  {
    const MatchRenderPlayer& player = *hovered->player;
    ImGui::BeginTooltip();
    ImGui::TextUnformatted(player.player->getName().c_str());
    ImGui::TextUnformatted(
        fmt::sprintf(
            LOC("MATCH_PLAYER_TOOLTIP"),
            RoleUtils::shortName(player.player->getRole()),
            playerIntentLabel(player.intent),
            static_cast<double>(player.stamina *
                                MatchSceneTuning::Scoreboard::PERCENT_SCALE),
            static_cast<double>(player.speedMetresPerSecond))
            .c_str());
    ImGui::EndTooltip();
  }
}

void MatchRenderer2D::State::drawBall()
{
  using B = Tuning::Ball;
  const float height = ball.height;
  // Ground shadow, sliding away from the sun and softening with height.
  const float shadowRadius =
      std::max(px(B::MIN_RADIUS_PIXELS), B::RADIUS_METRES * ppm) *
      (1.0F + height * B::SHADOW_GROWTH);
  const auto shadowAlpha = static_cast<std::uint8_t>(
      static_cast<float>(B::SHADOW_ALPHA) / (1.0F + height * B::SHADOW_FADE));
  const ImVec2 shadow = atMetres(ball.x + (height * B::SHADOW_SLIDE),
                                 ball.y + (height * B::SHADOW_SLIDE * 0.6F));
  drawList->AddCircleFilled(shadow, shadowRadius * 1.35F,
                            IM_COL32(0, 0, 0, shadowAlpha / 3));
  drawList->AddCircleFilled(shadow, shadowRadius,
                            IM_COL32(0, 0, 0, shadowAlpha));

  const ImVec2 at = atMetres(ball.x, ball.y - (height * B::LIFT_SHARE));
  const float radius =
      std::max(px(B::MIN_RADIUS_PIXELS), B::RADIUS_METRES * ppm) *
      (1.0F + height * B::GROWTH_PER_METRE);
  drawList->AddCircleFilled(at, radius + std::max(1.0F, radius * 0.16F),
                            B::OUTLINE_COLOR);
  drawList->AddCircleFilled(at, radius, B::COLOR);
  if (radius >= px(3.0F))
  {
    // Panels rolling across the ball along its path.
    const ImVec2 along = ballDirection;
    const ImVec2 across{-along.y, along.x};
    for (int patch = 0; patch < 3; ++patch)
    {
      const float phase =
          ballSpin + (TWO_PI * static_cast<float>(patch) / 3.0F);
      const float facing = std::cos(phase);
      if (facing < -0.15F)
      {
        continue;
      }
      const float shift = std::sin(phase) * radius * 0.55F;
      const float side = static_cast<float>(patch - 1) * radius * 0.3F;
      drawList->AddCircleFilled(
          {at.x + (along.x * shift) + (across.x * side),
           at.y + (along.y * shift) + (across.y * side)},
          radius * 0.26F * (0.55F + 0.45F * std::max(facing, 0.0F)),
          B::PATCH_COLOR);
    }
  }
  drawList->AddCircleFilled({at.x - (radius * 0.35F), at.y - (radius * 0.38F)},
                            radius * 0.24F, IM_COL32(255, 255, 255, 200));
}

const char* playerIntentLabel(PlayerIntent intent)
{
  using enum PlayerIntent;
  switch (intent)
  {
    case HOLD_SHAPE:
      return LOC("MATCH_INTENT_HOLD_SHAPE");
    case CARRY_BALL:
      return LOC("MATCH_INTENT_CARRY_BALL");
    case OFFER_SUPPORT:
      return LOC("MATCH_INTENT_OFFER_SUPPORT");
    case RECEIVE_PASS:
      return LOC("MATCH_INTENT_RECEIVE_PASS");
    case RUN_IN_BEHIND:
      return LOC("MATCH_INTENT_RUN_IN_BEHIND");
    case ATTACK_BOX:
      return LOC("MATCH_INTENT_ATTACK_BOX");
    case OVERLAP:
      return LOC("MATCH_INTENT_OVERLAP");
    case PRESS_BALL:
      return LOC("MATCH_INTENT_PRESS_BALL");
    case COVER_PRESS:
      return LOC("MATCH_INTENT_COVER_PRESS");
    case BLOCK_PASSING_LANE:
      return LOC("MATCH_INTENT_BLOCK_PASSING_LANE");
    case MARK_OPPONENT:
      return LOC("MATCH_INTENT_MARK_OPPONENT");
    case CLAIM_LOOSE_BALL:
      return LOC("MATCH_INTENT_CLAIM_LOOSE_BALL");
    case RECOVER_SHAPE:
      return LOC("MATCH_INTENT_RECOVER_SHAPE");
    case GOALKEEP:
      return LOC("MATCH_INTENT_GOALKEEP");
  }
  return "";
}

MatchViewport computeMatchViewport(float topLeftX, float topLeftY,
                                   float availableWidth, float availableHeight)
{
  // The pitch keeps its real 105 x 68 proportions at any size: fit the
  // available area and letterbox the rest (the caller centres it).
  constexpr float MIN_PIXELS_PER_METRE = 2.0F;
  const float pixelsPerMetreFit =
      std::max(MIN_PIXELS_PER_METRE,
               std::min(availableWidth / LENGTH, availableHeight / WIDTH));
  MatchViewport viewport;
  viewport.x = topLeftX;
  viewport.y = topLeftY;
  viewport.width = LENGTH * pixelsPerMetreFit;
  viewport.height = WIDTH * pixelsPerMetreFit;
  return viewport;
}

namespace
{
/** The stadium shown round the pitch, past the goal lines and touchlines:
 * up to the stand's front wall and the rows of crowd shown. */
constexpr float STADIUM_END_METRES = MatchTuning::Pitch::STAND_END_METRES +
                                     MatchTuning::Pitch::VISIBLE_CROWD_METRES;
constexpr float STADIUM_SIDE_METRES = MatchTuning::Pitch::STAND_SIDE_METRES +
                                      MatchTuning::Pitch::VISIBLE_CROWD_METRES;
}  // namespace

float stadiumAspectRatio2D()
{
  return (LENGTH + 2.0F * STADIUM_END_METRES) /
         (WIDTH + 2.0F * STADIUM_SIDE_METRES);
}

ImVec2 stadiumApron2D(const MatchViewport& viewport)
{
  const float ppm = viewport.width / LENGTH;
  return {STADIUM_END_METRES * ppm, STADIUM_SIDE_METRES * ppm};
}

MatchViewport computeMatchViewportWithStadium(float topLeftX, float topLeftY,
                                              float availableWidth,
                                              float availableHeight)
{
  constexpr float MIN_PIXELS_PER_METRE = 2.0F;
  const float ppm = std::max(
      MIN_PIXELS_PER_METRE,
      std::min(availableWidth / (LENGTH + 2.0F * STADIUM_END_METRES),
               availableHeight / (WIDTH + 2.0F * STADIUM_SIDE_METRES)));
  MatchViewport viewport;
  viewport.width = LENGTH * ppm;
  viewport.height = WIDTH * ppm;
  viewport.x = topLeftX + (availableWidth - viewport.width) * 0.5F;
  viewport.y = topLeftY + (availableHeight - viewport.height) * 0.5F;
  return viewport;
}
void drawGoalCelebration(ImDrawList& drawList, const MatchViewport& viewport,
                         int homeScore, int awayScore,
                         float celebrationRemaining, float celebrationDuration)
{
  const float total = celebrationDuration;
  const float progress =
      total > 0.0F
          ? std::clamp(1.0F - (celebrationRemaining / total), 0.0F, 1.0F)
          : 0.0F;
  // A fading golden flash behind the banner makes the goal unmistakable.
  const float pulse =
      0.5F +
      (0.5F *
       std::sin(progress * MatchSceneTuning::Celebration::PULSE_PERIOD_SECONDS *
                MatchSceneTuning::CELEBRATION_RADIANS_PER_PERIOD));
  const float flashAlpha = MatchSceneTuning::Celebration::FLASH_MIN_ALPHA +
                           ((MatchSceneTuning::Celebration::FLASH_MAX_ALPHA -
                             MatchSceneTuning::Celebration::FLASH_MIN_ALPHA) *
                            (1.0F - progress) * pulse);
  const ImU32 flashColor =
      IM_COL32(255, 255, 150, static_cast<unsigned int>(flashAlpha) & 0xFF);
  drawList.AddRectFilled(
      {viewport.x, viewport.y},
      {viewport.x + viewport.width, viewport.y + viewport.height}, flashColor,
      0.0F, ImDrawFlags_None);

  const float centerX =
      viewport.x + (viewport.width * MatchSceneTuning::Pitch::CENTRE_RATIO);
  const float centerY =
      viewport.y + (viewport.height * MatchSceneTuning::Pitch::CENTRE_RATIO);
  const float baseFontSize = ImGui::GetStyle().FontSizeBase;
  const std::string banner = LOC("MATCH_GOAL_BANNER");
  const std::string score = std::format("{} - {}", homeScore, awayScore);

  ImGui::PushFont(nullptr,
                  baseFontSize * MatchSceneTuning::Celebration::BANNER_SCALE);
  const ImVec2 bannerSize = ImGui::CalcTextSize(banner.c_str());
  drawList.AddText({centerX - (bannerSize.x * 0.5F), centerY - bannerSize.y},
                   MatchSceneTuning::Celebration::BANNER_TEXT_COLOR,
                   banner.c_str());
  ImGui::PopFont();

  ImGui::PushFont(nullptr,
                  baseFontSize * MatchSceneTuning::Celebration::SCORE_SCALE);
  const ImVec2 scoreSize = ImGui::CalcTextSize(score.c_str());
  drawList.AddText(
      {centerX - (scoreSize.x * 0.5F),
       centerY +
           (bannerSize.y * MatchSceneTuning::Celebration::SCORE_OFFSET_RATIO)},
      MatchSceneTuning::Celebration::SCORE_TEXT_COLOR, score.c_str());
  ImGui::PopFont();
}

MatchRenderer2D::MatchRenderer2D() : state(std::make_unique<State>()) {}

MatchRenderer2D::~MatchRenderer2D() = default;

bool MatchRenderer2D::projectPitch(PitchPoint pitch, float /*heightMetres*/,
                                   float& screenX, float& screenY) const
{
  // Top-down: height does not move a point on the plan.
  const State& s = *state;
  if (s.ppm <= 0.0F || s.drawList == nullptr)
  {
    return false;
  }
  const ImVec2 point = s.atMetres(pitch.x, pitch.y);
  screenX = point.x;
  screenY = point.y;
  return true;
}

void MatchRenderer2D::State::drawScene(const MatchViewport& ground,
                                       const MatchRenderSnapshot& snapshot,
                                       bool pressureOverlay)
{
  if (training)
  {
    drawTrainingGround(ground);
    if (pressureOverlay)
    {
      drawPressure();
    }
    drawWalls();
    if (goalPresent)
    {
      drawGoal(true);
      drawGoal(false);
    }
    // A training session: each zone on the ground.
    for (const MatchRenderZone& zone : snapshot.zones)
    {
      drawZone(zone);
    }
    return;
  }
  drawStadium();
  drawGrass();
  drawWear();
  if (pressureOverlay)
  {
    drawPressure();
  }
  drawMarkings();
  drawGoal(true);
  drawGoal(false);
}

void MatchRenderer2D::render(const MatchRenderSnapshot& snapshot,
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
  s.viewport = viewport;
  s.ppm = viewport.width / LENGTH;
  s.pitchLength = snapshot.pitchLengthMetres;
  s.pitchWidth = snapshot.pitchWidthMetres;
  s.training = snapshot.pitchSurface == PitchSurface::TRAINING;
  // A match keeps the view's own goal; a training pitch draws its own.
  s.goalWidth = s.training ? 2.0F * snapshot.pitchGoal.halfWidth
                           : PitchMetres::GOAL_WIDTH;
  s.goalDepth =
      s.training ? snapshot.pitchGoal.netDepth : PitchMetres::GOAL_DEPTH;
  s.goalPost = s.training ? snapshot.pitchGoal.post : Tuning::Goal::POST_METRES;
  s.goalPresent = !s.training || snapshot.pitchGoal.present();
  // A training pitch fills the area laid out for the match pitch (some
  // callers show nothing round it), with a margin of grass round its walls,
  // at its own scale.
  MatchViewport ground = viewport;
  if (s.training)
  {
    constexpr float MARGIN_METRES = 5.0F;
    const float areaX = viewport.x;
    const float areaY = viewport.y;
    const float areaWidth = viewport.width;
    const float areaHeight = viewport.height;
    s.ppm = std::min(areaWidth / (s.pitchLength + 2.0F * MARGIN_METRES),
                     areaHeight / (s.pitchWidth + 2.0F * MARGIN_METRES));
    s.viewport.width = s.pitchLength * s.ppm;
    s.viewport.height = s.pitchWidth * s.ppm;
    s.viewport.x = areaX + (areaWidth - s.viewport.width) * 0.5F;
    s.viewport.y = areaY + (areaHeight - s.viewport.height) * 0.5F;
    ground = {.x = areaX, .y = areaY, .width = areaWidth, .height = areaHeight};
  }
  s.uiScale = std::max(Theme::scale(), 0.5F);
  s.frameSeconds = std::clamp(options.frameSeconds, 0.0F, 0.1F);
  s.elapsedSeconds += s.frameSeconds;
  s.reducedMotion = Theme::reducedMotion();
  const float alpha = snapshot.interpolationAlpha;

  s.prepareMatch(snapshot);
  s.updateBall(snapshot, alpha);
  s.detectKick(snapshot);
  s.updateFlights(snapshot);
  s.updateEvents(snapshot);
  s.updateRefereeSignal(snapshot);
  if (options.pressureOverlay)
  {
    s.updatePressure(snapshot, alpha);
  }
  else
  {
    s.pressureValid = false;
  }

  s.drawScene(ground, snapshot, options.pressureOverlay);
  s.drawKit(snapshot);

#ifdef DEBUG
  if (options.showAiDebug)
  {
    for (const MatchRenderPlayer& player : snapshot.players)
    {
      const Vector2F interpolated = lerpRenderPosition(
          player.previousPosition, player.currentPosition, alpha);
      const ImVec2 position = s.atMetres(interpolated.x, interpolated.y);
      const ImVec2 target =
          s.atMetres(player.movementTarget.x, player.movementTarget.y);
      const ImU32 debugColor = intentDebugColor(player.intent);
      drawList->AddLine(position, target, debugColor,
                        MatchSceneTuning::Marker::DEBUG_LINE_THICKNESS);
      drawList->AddCircle(target, MatchSceneTuning::Marker::DEBUG_TARGET_RADIUS,
                          debugColor);
    }
  }
#endif

  // The people round the pitch (a training pitch: only its serving coach).
  s.drawTouchline(snapshot, alpha);
  if (!s.training)
  {
    s.drawOffside();
    s.drawFreeKickMarker();
  }
  s.drawFlights();
  s.drawTokens(snapshot, options, alpha);
  s.drawTrail();
  if (!snapshot.ball.outOfSight)
  {
    s.drawBall();
  }
  // A training session: the other zones' balls, each drawn as the ball is.
  if (!snapshot.extraBalls.empty())
  {
    const PathSample main = s.ball;
    for (const MatchRenderBall& extra : snapshot.extraBalls)
    {
      if (extra.outOfSight)
      {
        continue;
      }
      const PitchPoint at = lerpRenderPosition(extra.previousPosition,
                                               extra.currentPosition, alpha);
      s.ball.x = at.x;
      s.ball.y = at.y;
      s.ball.height = std::max(
          0.0F, extra.previousHeightMetres +
                    ((extra.currentHeightMetres - extra.previousHeightMetres) *
                     alpha));
      s.drawBall();
    }
    s.ball = main;
  }
  s.drawRefereeSignal(snapshot, alpha);

  if (snapshot.state == MatchState::GOAL)
  {
    drawGoalCelebration(*drawList, viewport, snapshot.homeScore,
                        snapshot.awayScore, snapshot.goalCelebrationRemaining,
                        snapshot.goalCelebrationDuration);
  }
}
