// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

/**
 * The pitch and the few other values that match_events.h, match_pitch.h,
 * the settings and other widely used headers need. They live outside
 * match_tuning.h so that tuning the match does not rebuild most of the game;
 * MatchTuning offers all of them under its own names.
 */
struct MatchDimensions final
{
  struct Pitch final
  {
    /** The match pitch: the size every match is played on, and each
     * engine's default (MatchPitch holds the engine's own). */
    static constexpr float MATCH_LENGTH_METRES = 105.0F;
    static constexpr float MATCH_WIDTH_METRES = 68.0F;
    static constexpr float CENTRE = 0.5F;
    /** The centre spot of a match pitch in metres: where points and the
     * ball start before the engine places them. */
    static constexpr float MATCH_CENTRE_X_METRES = MATCH_LENGTH_METRES * CENTRE;
    static constexpr float MATCH_CENTRE_Y_METRES = MATCH_WIDTH_METRES * CENTRE;
    // The goal's posts are Shooting::GOAL_HALF_WIDTH_METRES either side of
    // the centre (Law 1: 7.32 m between the posts).
    /** The keeper's line-up spot, out from his goal line (m). */
    static constexpr float LINEUP_GOALKEEPER_METRES = 4.2F;
    /** The same spot as a share of the length, for the formation frame
     * (handshake line-up, substitutions panel). */
    static constexpr float LINEUP_GOALKEEPER_X_SHARE = 0.04F;
    /** A keeper stays within this of his goal's centre, across (m). */
    static constexpr float GOALKEEPER_SIDE_LIMIT_METRES = 8.16F;
    /** He sweeps a loose ball within this of his goal line (m), further for
     * a sweeper keeper. */
    static constexpr float GOALKEEPER_SWEEP_METRES = 18.9F;
    /** Law 1: the penalty mark 11 m from the goal line, and the penalty area
     * 16.5 m deep (m). A goal kick is placed on the goal area's line
     * (DeadBall::GOAL_AREA_DEPTH_METRES, Law 16: anywhere in the goal area). */
    static constexpr float PENALTY_SPOT_METRES = 11.0F;
    static constexpr float PENALTY_AREA_DEPTH_METRES = 16.5F;
    static constexpr float PENALTY_AREA_HALF_WIDTH_METRES = 20.16F;
    static constexpr float GOAL_AREA_HALF_WIDTH_METRES = 9.16F;
    /** A corner is placed this far in from both the goal line and the
     * touchline, inside the corner arc (Law 17: the 1 m quarter circle; the
     * exact spot is our own choice) (m). */
    static constexpr float CORNER_SPOT_METRES = 0.5F;
    /** Free kicks are kept this far from the goal lines and the touchlines
     * (m). A throw-in is taken from where the ball crossed (Law 15). */
    static constexpr float RESTART_END_MARGIN_METRES = 4.2F;
    static constexpr float RESTART_SIDE_MARGIN_METRES = 2.72F;
    /** The kick-off taker stands this far behind the centre spot (m). */
    static constexpr float KICKOFF_TAKER_BEHIND_METRES = 1.05F;
    /** The formation squeezed into its own half for kick-off: shares of the
     * length, on purpose (they scale with the pitch). */
    static constexpr float KICKOFF_FORMATION_INSET = 0.02F;
    static constexpr float KICKOFF_FORMATION_SCALE = 0.56F;
    /** The pitch edge as a player reads it: where he means to be, receive
     * or put the ball (MatchEngineInternal::clampToPitch), in metres in
     * from the goal lines (END) and the touchlines (SIDE). */
    static constexpr float PLAYER_EDGE_END_METRES = 0.525F;
    static constexpr float PLAYER_EDGE_SIDE_METRES = 0.68F;
    /** The same edge as shares of the pitch, for the formation frame
     * (building the shape, the handshake line-up, the substitutions view). */
    static constexpr float PLAYER_MIN_X_SHARE = 0.005F;
    static constexpr float PLAYER_MAX_X_SHARE = 0.995F;
    static constexpr float PLAYER_MIN_Y_SHARE = 0.01F;
    static constexpr float PLAYER_MAX_Y_SHARE = 0.99F;
    /** The ball, or a point it is aimed at, is kept this far inside the goal
     * lines (END) and the touchlines (SIDE) (m). */
    static constexpr float BALL_INSIDE_END_METRES = 0.105F;
    static constexpr float BALL_INSIDE_SIDE_METRES = 0.068F;
    /** A shot off the woodwork comes back this far in front of the goal
     * line (m). */
    static constexpr float OFF_WOODWORK_METRES = 0.42F;
    /** The advertising boards (a hard wall), out from the touchlines and
     * the goal lines; the 3D view draws them here too. */
    static constexpr float BOARDS_SIDE_METRES = 4.0F;
    static constexpr float BOARDS_END_METRES = 5.0F;
    static constexpr float BOARDS_HEIGHT_METRES = 0.9F;
    /** The stand's front wall (out from the touchlines and the goal lines)
     * and the lower tier's seating rising behind it. The 3D view draws
     * them here too. */
    static constexpr float STAND_SIDE_METRES = 7.0F;
    static constexpr float STAND_END_METRES = 9.0F;
    static constexpr float STAND_WALL_HEIGHT_METRES = 1.3F;
    static constexpr float LOWER_TIER_DEPTH_METRES = 20.0F;
    static constexpr float LOWER_TIER_TOP_METRES = 11.0F;
    /** The rows of crowd the match views show: this deep into the stand.
     * A ball that goes further has gone out of sight. */
    static constexpr float VISIBLE_CROWD_METRES = 4.0F;
    /** The touchline furniture, all on the bottom touchline (y = 1): the
     * tunnel in the stand's front wall on the halfway line, a dugout either
     * side of it (home on the left, x < 0.5) set against the stand wall,
     * and each dugout's technical area (Law 3 guidance: 1 m either side of
     * the seats, to 1 m from the touchline). The boards open in front of
     * the tunnel and of each technical area. MatchGround builds the shapes
     * from these; the views draw them from there too. */
    static constexpr float TUNNEL_WIDTH_METRES = 4.0F;
    static constexpr float TUNNEL_DEPTH_METRES = 8.0F;
    static constexpr float TUNNEL_HEIGHT_METRES = 2.4F;
    static constexpr float DUGOUT_FROM_HALFWAY_METRES = 5.0F;
    static constexpr float DUGOUT_LENGTH_METRES = 12.0F;
    static constexpr float DUGOUT_DEPTH_METRES = 2.0F;
    /** The dugout's perspex front wall, and its roof sloping down towards
     * the pitch (a ball on it rolls off the front). */
    static constexpr float DUGOUT_FRONT_HEIGHT_METRES = 1.2F;
    static constexpr float DUGOUT_ROOF_FRONT_METRES = 2.0F;
    static constexpr float DUGOUT_ROOF_BACK_METRES = 2.4F;
    static constexpr float TECHNICAL_AREA_SIDE_METRES = 1.0F;
    static constexpr float TECHNICAL_AREA_FROM_TOUCHLINE_METRES = 1.0F;
    /** The fourth official's place: on the halfway line, this far out. */
    static constexpr float FOURTH_OFFICIAL_OUT_METRES = 1.0F;
    /** The goal frame as a body meets it: posts (square, this thick, the
     * goal's width inside them), side nets and the back net this far
     * behind the line at the ground. The 3D view draws them here too. */
    static constexpr float GOAL_POST_METRES = 0.12F;
    static constexpr float GOAL_NET_DEPTH_METRES = 2.0F;
  };

  /**
   * Unit conventions. Positions and the ball height `MatchBall::z` are
   * metres (MatchPitch); velocities are in m/s.
   */
  struct Units final
  {
    static constexpr float CROSSBAR_HEIGHT_METRES = 2.44F;
    static constexpr float BALL_RADIUS_METRES = 0.11F;
    static constexpr float DEFAULT_PLAYER_HEIGHT_METRES = 1.80F;
  };

  /** Width of a body (Body::DIAMETER_METRES, explained there). */
  static constexpr float BODY_DIAMETER_METRES = 0.5F;

  /** Law 1: 7.32 m between the posts. */
  static constexpr float GOAL_HALF_WIDTH_METRES = 3.66F;

  /** Where a ball is served from, out from the touchline. */
  static constexpr float SERVE_STATION_OUT_METRES = 1.0F;

  /** Rating every player starts a match with. */
  static constexpr float RATING_BASELINE = 6.0F;

  /** Spread of referee strictness. */
  static constexpr float REFEREE_STRICTNESS_SD = 0.13F;

  /** Real minutes a half lasts in play mode. */
  static constexpr int DEFAULT_PLAY_HALF_MINUTES = 5;
  static constexpr float BODY_RADIUS_METRES = 0.5F * BODY_DIAMETER_METRES;
};
