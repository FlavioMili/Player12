# -----------------------------
# Path Configuration
# -----------------------------
configure_file(
  "${PROJECT_SOURCE_DIR}/src/global/paths.h.in"
  "${PROJECT_BINARY_DIR}/src/global/paths.h"
)
# Only the version: the commit and toolchain go to build_info.cpp alone.
configure_file(
  "${PROJECT_SOURCE_DIR}/src/global/version.h.in"
  "${PROJECT_BINARY_DIR}/src/global/version.h"
)

# -----------------------------
# Headless domain and persistence library
# -----------------------------
set(FM_CORE_SOURCES
    controller/game_controller.h
    controller/game_controller.cpp
    controller/game_controller_guidance.cpp
    controller/game_controller_offers.cpp
    controller/game_controller_squad.cpp
    controller/game_controller_career.cpp
    controller/game_controller_season.cpp
    controller/game_controller_board.cpp
    controller/game_controller_contracts.cpp
    controller/game_controller_staff.cpp
    controller/game_controller_habits.cpp
    controller/game_controller_registration.cpp

    database/database_connection.h
    database/database_connection.cpp
    database/runtime_editor.h
    database/runtime_editor.cpp
    controller/game_controller_editor.cpp
    model/runtime_editor_validation.h
    model/runtime_editor_validation.cpp
    database/repositories/player_repository.h
    database/repositories/player_repository.cpp
    database/repositories/team_repository.h
    database/repositories/team_repository.cpp
    database/repositories/league_repository.h
    database/repositories/league_repository.cpp
    database/repositories/fixture_repository.h
    database/repositories/fixture_repository.cpp
    database/repositories/competition_repository.h
    database/repositories/competition_repository.cpp
    database/repositories/game_state_repository.h
    database/repositories/game_state_repository.cpp
    database/repositories/finance_repository.h
    database/repositories/finance_repository.cpp
    database/repositories/inbox_repository.h
    database/repositories/inbox_repository.cpp
    database/repositories/scouting_repository.h
    database/repositories/scouting_repository.cpp
    database/repositories/world_state_repository.h
    database/repositories/world_state_repository.cpp
    database/repositories/staff_repository.h
    database/repositories/staff_repository.cpp
    database/repositories/training_repository.h
    database/repositories/training_repository.cpp
    database/repositories/transfer_repository.h
    database/repositories/transfer_repository.cpp
    database/repositories/text_encoding.h
    database/datagenerator.h
    database/datagenerator.cpp
    database/world/world_document.h
    database/world/world_document.cpp
    database/world/world_schema.h
    database/world/world_schema.cpp
    database/world/world_validate.h
    database/world/world_validate.cpp
    database/world/world_io.h
    database/world/world_io.cpp
    database/world/world_geography.h
    database/world/world_geography.cpp
    database/world/world_runtime.h
    database/world/world_runtime.cpp
    database/world/world_library.h
    database/world/world_library.cpp
    database/world/world_edit.h
    database/world/world_edit.cpp
    database/world/world_export.h
    database/world/world_export.cpp
    database/world/world_combine.h
    database/world/world_combine.cpp
    database/SQLLoader.h
    database/SQLLoader.cpp
    database/gamedata.h
    database/gamedata.cpp
    database/migrations/migrations.h
    database/migrations/migration_runner.cpp
    database/migrations/registry.cpp
    database/save_manager.h
    database/save_manager.cpp
    database/save_writer.h
    database/saved_rows.h
    database/save_writer.cpp
    database/sqlite_rows.h

    global/background_task.h
    global/build_info.h
    global/build_info.cpp
    global/crash_report.h
    global/crash_report.cpp
    global/global.h
    global/languages.h
    global/language_manager.h
    global/language_manager.cpp
    global/nationality.h
    global/nationality.cpp
    global/logger.h
    global/logger.cpp
    global/number_format.h
    global/number_format.cpp
    global/runtime_paths.h
    global/runtime_paths.cpp
    global/queries.h
    global/roles.h
    global/stats_config.h
    global/thread_pool.h
    global/thread_pool.cpp
    global/types.h

    model/awards.h
    model/awards.cpp
    model/board.h
    model/board.cpp
    model/board_requests.h
    model/board_requests.cpp
    model/manager_contracts.h
    model/manager_contracts.cpp
    model/staff_careers.h
    model/staff_careers.cpp
    model/player_habits.h
    model/player_habits.cpp
    model/squad_registration.h
    model/squad_registration.cpp
    model/calendar.h
    model/calendar.cpp
    model/club_economy.h
    model/club_economy.cpp
    model/club_stature.cpp
    model/competition.h
    model/competition.cpp
    model/competition_manager.h
    model/competition_manager.cpp
    model/continental.h
    model/continental.cpp
    model/draw_ceremony.h
    model/draw_ceremony.cpp
    model/news_feed.h
    model/news_feed.cpp
    model/career_timeline.h
    model/career_timeline.cpp
    model/national_teams.h
    model/national_teams.cpp
    model/national_job.h
    model/national_job.cpp
    model/discipline.h
    model/discipline.cpp
    model/finances.h
    model/facility_projects.h
    model/facility_projects.cpp
    model/finances.cpp
    model/game.h
    model/game.cpp
    model/game_season.cpp
    model/gamedate.h
    model/holiday.h
    model/holiday.cpp
    model/gamedate.cpp
    model/inbox.h
    model/inbox.cpp
    model/club_article.h
    model/club_article.cpp
    model/data_hub.h
    model/data_hub.cpp
    model/delegation.h
    model/delegation.cpp
    model/guidance.h
    model/guidance.cpp
    model/match_analysis.h
    model/match_analysis.cpp
    model/next_action.h
    model/next_action.cpp
    model/onboarding.h
    model/onboarding.cpp
    model/opposition_report.h
    model/opposition_report.cpp
    model/injury.h
    model/injury.cpp
    model/interactions.h
    model/interactions.cpp
    model/league.h
    model/league.cpp
    model/lineup.h
    model/lineup.cpp
    model/manager_career.h
    model/manager_career.cpp
    model/match.h
    model/mentoring.h
    model/mentoring.cpp
    model/match.cpp
    model/match_report.h
    model/match_report.cpp
    model/match_commentary.h
    model/match_commentary.cpp
    model/match_ball_physics.h
    model/match_ball_physics_dispatch.cpp
    model/match_ball_physics_binturong.cpp
    model/match_ball_physics_binturong_members.h
    model/match_ball_physics_aardvark.cpp
    model/match_ball_physics_aardvark_members.h
    model/match_body.h
    model/match_body_dispatch.cpp
    model/match_body_binturong.cpp
    model/match_body_binturong_members.h
    model/match_body_aardvark.cpp
    model/match_body_aardvark_members.h
    model/match_brain.h
    model/match_brain_dispatch.cpp
    model/match_brain_binturong.cpp
    model/match_brain_binturong_members.h
    model/match_brain_capybara.cpp
    model/match_brain_capybara_members.h
    model/match_decision_frame.h
    model/match_brain_flow.h
    model/match_brain_aardvark.cpp
    model/match_brain_aardvark_members.h
    model/match_derived_stats.h
    model/match_game_xg.h
    model/match_game_xg.cpp
    model/match_first_touch_knobs.h
    model/match_handshake.h
    model/match_handshake_dispatch.cpp
    model/match_handshake_binturong.cpp
    model/match_handshake_binturong_members.h
    model/match_handshake_aardvark.cpp
    model/match_handshake_aardvark_members.h
    model/match_manager.h
    model/match_manager_dispatch.cpp
    model/match_manager_binturong.cpp
    model/match_manager_binturong_members.h
    model/match_manager_aardvark.cpp
    model/match_manager_aardvark_members.h
    model/match_out_of_play.h
    model/match_out_of_play_dispatch.cpp
    model/match_out_of_play_binturong.cpp
    model/match_out_of_play_binturong_members.h
    model/match_out_of_play_aardvark.cpp
    model/match_out_of_play_aardvark_members.h
    model/match_contact_binturong.h
    model/match_body_shape_binturong.h
    model/match_ground.h
    model/match_engine.h
    model/match_engine_internal.h
    model/match_engine.cpp
    model/match_possession.h
    model/match_possession_control.h
    model/match_possession_claim.h
    model/match_possession_coordination.h
    model/match_restart_approach.h
    model/match_possession.cpp
    model/match_possession_dispatch.cpp
    model/match_possession_aardvark.cpp
    model/match_possession_binturong.cpp
    model/match_engine_tracking.cpp
    model/match_engine_drills.cpp
    model/match_collisions.cpp
    model/match_touchline_people.cpp
    model/match_walk_out.cpp
    model/match_engine_jitter.cpp
    model/match_engine_play.cpp
    model/match_events.h
    model/match_recorder.h
    model/match_referee.h
    model/match_referee_dispatch.cpp
    model/match_referee_binturong.cpp
    model/match_referee_binturong_members.h
    model/match_referee_aardvark.cpp
    model/match_referee_aardvark_members.h
    model/match_insights.h
    model/match_insights.cpp
    model/match_tracking.h
    model/match_tracking.cpp
    model/match_rules.h
    model/match_stamina.h
    model/match_rules.cpp
    model/match_scenario.h
    model/match_state.h
    model/match_fast.h
    model/match_fast.cpp
    model/match_scheduler.h
    model/match_scheduler.cpp
    model/match_dimensions.h
    model/match_tuning.h
    model/medical_centre.h
    model/medical_centre.cpp
    model/player.h
    model/preseason.h
    model/preseason.cpp
    model/records.h
    model/records.cpp
    model/player.cpp
    model/player_face.cpp
    model/role_utils.h
    model/role_utils.cpp
    model/season_agenda.h
    model/season_agenda.cpp
    model/season_history.h
    model/season_history.cpp
    model/season_review.h
    model/season_review.cpp
    model/squad_planner.h
    model/squad_planner.cpp
    model/squad_numbers.h
    model/squad_numbers.cpp
    model/squad_status.h
    model/squad_status.cpp
    model/staff.h
    model/staff.cpp
    model/stories.h
    model/stories.cpp
    model/supporters.h
    model/supporters.cpp
    model/standings.h
    model/standings.cpp
    model/standings_race.h
    model/standings_race.cpp
    model/strategy.h
    model/strategy.cpp
    model/tactics.h
    model/tactics.cpp
    model/team.h
    model/team.cpp
    model/training.h
    model/training.cpp
    model/transfer_listing.h
    model/transfer_listing.cpp
    model/transfer_market.h
    model/transfer_market.cpp
    model/transfer_negotiation.h
    model/transfer_negotiation.cpp
    model/transfer_windows.h
    model/transfer_windows.cpp
    model/buyer_negotiation.h
    model/buyer_negotiation.cpp
    model/loan_negotiation.h
    model/loan_negotiation.cpp
    model/player_agent.h
    model/player_agent.cpp
    model/world_generation.h
    model/world_generation.cpp
    model/league_profiles.cpp
    model/world_rng.h
    model/world_rng.cpp
    model/world_simulation.h
    model/world_simulation.cpp
    model/youth_academy.h
    model/youth_academy.cpp
    model/scouting.h
    model/scouting.cpp
    model/scout_expertise.h
    model/scout_expertise.cpp
    model/world_tuning.h
    model/transfer_tuning.h
)

# The match engine advances the players with straight-line code; without
# errno and trapping semantics for floating point (the engine reads neither)
# GCC and Clang vectorise it. Results are unchanged.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND
   NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
  set_source_files_properties(model/match_engine.cpp PROPERTIES
    COMPILE_OPTIONS "-fno-math-errno;-fno-trapping-math")
endif()

find_package(Threads REQUIRED)

# About 5% less work in a simulated season (GCC 16). Meant for release
# packages: every program linking these libraries takes longer to link.
if(FM_ENABLE_LTO)
  include(CheckIPOSupported)
  check_ipo_supported(LANGUAGES CXX)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
endif()

add_library(fm_core STATIC ${FM_CORE_SOURCES})

target_include_directories(fm_core PUBLIC
  ${PROJECT_BINARY_DIR}/src
  ${PROJECT_SOURCE_DIR}/src
  ${PROJECT_SOURCE_DIR}/src/model
  ${PROJECT_SOURCE_DIR}/src/controller
  ${PROJECT_SOURCE_DIR}/src/database
)

target_link_libraries(fm_core PUBLIC
  fmt::fmt
  spdlog::spdlog
  nlohmann_json::nlohmann_json
  SQLite3::SQLite3
  SDL3::SDL3
  Threads::Threads
)
if(DEFINED sdl3_SOURCE_DIR)
  target_include_directories(fm_core SYSTEM PUBLIC ${sdl3_SOURCE_DIR}/include)
endif()

# Build provenance for the main menu, the log and crash reports.
set(FM_BUILD_COMPILER_NAME "${CMAKE_CXX_COMPILER_ID}")
if(FM_BUILD_COMPILER_NAME STREQUAL "GNU")
  set(FM_BUILD_COMPILER_NAME "GCC")
endif()
string(TOLOWER "${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}" FM_BUILD_PLATFORM)
set_property(SOURCE global/build_info.cpp APPEND PROPERTY COMPILE_DEFINITIONS
  "FM_BUILD_COMMIT=\"${FM_BUILD_COMMIT}\""
  "FM_BUILD_CONFIG=\"$<CONFIG>\""
  "FM_BUILD_COMPILER=\"${FM_BUILD_COMPILER_NAME} ${CMAKE_CXX_COMPILER_VERSION}\""
  "FM_BUILD_PLATFORM=\"${FM_BUILD_PLATFORM}\"")

# -----------------------------
# Presentation library
# -----------------------------
set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)
set_source_files_properties(${IMGUI_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")

set(FM_UI_SOURCES
    ${IMGUI_SOURCES}
    audio/audio_device.h
    audio/audio_device.cpp
    audio/audio_mixer.h
    audio/audio_mixer.cpp
    audio/match_audio.h
    audio/match_audio.cpp
    audio/synth.h
    audio/synth.cpp
    model/settings_manager.h
    model/settings_manager.cpp
    gui/button_manager.h
    gui/button_manager.cpp
    gui/dropdown.h
    gui/dropdown.cpp
    gui/gui_constants.h
    gui/gui_scene.h
    gui/gui_scene.cpp
    gui/gui_view.h
    gui/gui_view.cpp
    gui/nav_history.h
    gui/nav_history.cpp
    gui/input_actions.h
    gui/input_actions.cpp
    gui/frame_pacing.h
    gui/frame_pacing.cpp
    gui/swipe_gesture.h
    gui/swipe_gesture.cpp
    gui/render_scale.h
    gui/player_ui.h
    gui/render/imatch_renderer.h
    gui/render/match_render_snapshot.h
    gui/render/match_render_snapshot.cpp
    gui/render/match_renderer_2d.h
    gui/render/match_renderer_2d.cpp
    gui/render/match_render_2d_tuning.h
    gui/render/match_shirt_numbers.h
    gui/render/match_camera_3d.h
    gui/render/match_camera_3d.cpp
    gui/render/match_kit_colors.h
    gui/render/match_kit_colors.cpp
    gui/render/match_render_3d_tuning.h
    gui/render/match_render_math.h
    gui/render/match_renderer_3d.h
    gui/render/match_renderer_3d.cpp
    gui/render/match_scene_painter.h
    gui/render/gpu/gpu_context.h
    gui/render/gpu/gpu_context.cpp
    gui/render/gpu/gpu_passes.h
    gui/render/gpu/frame_pace.h
    gui/render/gpu/match_gpu_painter.h
    gui/render/gpu/match_gpu_painter.cpp
    gui/render/gpu/pitch_pass.cpp
    gui/render/gpu/figure_pass.cpp
    gui/render/gpu/head_model.h
    gui/render/gpu/head_model.cpp
    gui/render/gpu/stadium_pass.cpp
    gui/render/gpu/crowd_pass.cpp
    gui/render/gpu/sky_pass.cpp
    gui/render/gpu/post_process.cpp
    gui/render/match_stadium_3d.h
    gui/render/match_stadium_3d.cpp
    gui/render/match_play_overlay.h
    gui/render/match_play_overlay.cpp
    gui/scenes/lineup_scene.h
    gui/scenes/lineup_scene.cpp
    gui/scenes/match_scene.h
    gui/scenes/match_scene.cpp
    gui/scenes/match_scene_sandbox.cpp
    gui/scenes/match_scene_play.cpp
    gui/scenes/match_play_controller.h
    gui/scenes/match_play_controller.cpp
    gui/scenes/match_play_prediction.h
    gui/scenes/match_play_prediction.cpp
    gui/scenes/match_scene_tuning.h
    gui/scenes/main_game_scene.h
    gui/scenes/main_game_scene.cpp
    gui/scenes/main_menu_scene.h
    gui/scenes/main_menu_scene.cpp
    gui/scenes/world_choice_dialog.h
    gui/scenes/world_choice_dialog.cpp
    gui/scenes/roster_scene.h
    gui/scenes/roster_scene.cpp
    gui/scenes/settings_scene.h
    gui/scenes/settings_scene.cpp
    gui/scenes/help_scene.h
    gui/scenes/help_scene.cpp
    gui/scenes/welcome_tour.h
    gui/scenes/welcome_tour.cpp
    gui/scenes/strategy_scene.h
    gui/scenes/strategy_scene.cpp
    gui/scenes/team_selection_scene.h
    gui/scenes/team_selection_scene.cpp
    gui/scenes/transfer_market_scene.h
    gui/scenes/transfer_market_scene.cpp
    gui/scenes/transfer_market_scene_tuning.h
    gui/scenes/management_scene.h
    gui/scenes/management_scene.cpp
    gui/scenes/runtime_editor_dialog.h
    gui/scenes/runtime_editor_dialog.cpp
    gui/scenes/manager_scene.h
    gui/scenes/manager_scene.cpp
    gui/scenes/player_profile_scene.h
    gui/scenes/player_profile_scene.cpp
    gui/scenes/player_talk_dialog.h
    gui/scenes/player_talk_dialog.cpp
    gui/scenes/contract_talks_dialog.h
    gui/scenes/contract_talks_dialog.cpp
    gui/scenes/offer_negotiation_dialog.h
    gui/scenes/offer_negotiation_dialog.cpp
    gui/scenes/transfer_terms_editor.h
    gui/scenes/transfer_terms_editor.cpp
    gui/scenes/team_talk_dialog.h
    gui/scenes/team_talk_dialog.cpp
    gui/scenes/fixtures_scene.h
    gui/scenes/fixtures_scene.cpp
    gui/scenes/standings_scene.h
    gui/scenes/standings_scene.cpp
    gui/scenes/international_scene.h
    gui/scenes/international_scene.cpp
    gui/scenes/inbox_scene.h
    gui/scenes/inbox_dilemma_card.h
    gui/scenes/inbox_dilemma_card.cpp
    gui/scenes/inbox_scene.cpp
    gui/scenes/data_hub_scene.h
    gui/scenes/data_hub_scene.cpp
    gui/scenes/delegation_scene.h
    gui/scenes/delegation_scene.cpp
    gui/scenes/match_analysis_panel.h
    gui/scenes/match_analysis_panel.cpp
    gui/scenes/match_touchline.h
    gui/scenes/match_touchline.cpp
    gui/scenes/match_subs_panel.h
    gui/scenes/match_subs_panel.cpp
    gui/scenes/match_tactics_panel.h
    gui/scenes/match_tactics_panel.cpp
    gui/scenes/match_shouts_bar.h
    gui/scenes/match_shouts_bar.cpp
    gui/scenes/onboarding_overlay.h
    gui/scenes/onboarding_overlay.cpp
    gui/scenes/opposition_scene.h
    gui/scenes/opposition_scene.cpp
    gui/scenes/club_scene.h
    gui/scenes/club_scene.cpp
    gui/scenes/about_scene.h
    gui/scenes/about_scene.cpp
    gui/scenes/world_editor_scene.h
    gui/scenes/world_editor_state.h
    gui/scenes/world_editor_scene.cpp
    gui/scenes/world_editor_lists.cpp
    gui/scenes/world_editor_form.cpp
    gui/scenes/world_editor_confederation.cpp
    gui/scenes/world_editor_problems.cpp
    gui/scenes/world_editor_conflicts.cpp
    gui/scenes/awards_scene.h
    gui/scenes/awards_scene.cpp
    gui/scenes/records_scene.h
    gui/scenes/records_scene.cpp
    gui/scenes/preseason_scene.h
    gui/scenes/preseason_scene.cpp
    gui/scenes/holiday_dialog.h
    gui/scenes/holiday_dialog.cpp
    gui/scenes/season_review_dialog.h
    gui/scenes/season_review_dialog.cpp
    gui/scenes/mentoring_dialog.h
    gui/scenes/mentoring_dialog.cpp
    gui/scenes/skill_training_dialog.h
    gui/scenes/skill_training_dialog.cpp
    gui/scenes/draw_ceremony_dialog.h
    gui/scenes/draw_ceremony_dialog.cpp
    gui/scenes/news_scene.h
    gui/scenes/news_scene.cpp
    gui/scenes/timeline_scene.h
    gui/scenes/timeline_scene.cpp
    gui/scenes/match_insights_view.h
    gui/scenes/match_insights_view.cpp
    gui/scenes/match_report_scene.h
    gui/scenes/match_report_scene.cpp
    gui/scenes/scouting_scene.h
    gui/scenes/scouting_scene.cpp
    gui/scenes/scouting_scene_internal.h
    gui/scenes/scouting_scouts_page.cpp
    gui/scenes/training_scene.h
    gui/scenes/training_scene.cpp
    gui/scenes/staff_scene.h
    gui/scenes/staff_scene.cpp
    gui/scenes/board_requests_scene.h
    gui/scenes/board_requests_scene.cpp
    gui/scenes/licence_course_card.h
    gui/scenes/licence_course_card.cpp
    gui/scenes/registration_scene.h
    gui/scenes/registration_scene.cpp
    gui/scenes/youth_scene.h
    gui/scenes/youth_scene.cpp
    gui/scenes/reserves_scene.h
    gui/scenes/reserves_scene.cpp
    gui/scenes/callup_scene.h
    gui/scenes/callup_scene.cpp
    gui/scenes/medical_scene.h
    gui/scenes/medical_scene.cpp
    gui/scenes/calendar_scene.h
    gui/scenes/calendar_scene.cpp
    gui/scenes/squad_planner_scene.h
    gui/scenes/squad_planner_scene.cpp
    gui/scenes/player_compare_scene.h
    gui/scenes/player_compare_scene.cpp
    gui/scenes/set_pieces_dialog.h
    gui/scenes/set_pieces_dialog.cpp
    gui/view_models/competition_view.h
    gui/view_models/competition_view.cpp
    gui/view_models/formation.h
    gui/view_models/formation.cpp
    gui/view_models/match_changes.h
    gui/view_models/match_changes.cpp
    gui/view_models/match_clock.h
    gui/view_models/match_clock.cpp
    gui/view_models/player_view.h
    gui/view_models/editor_context.h
    gui/view_models/editor_fields.h
    gui/view_models/editor_fields.cpp
    gui/view_models/player_view.cpp
    gui/widgets/editor_form.h
    gui/widgets/editor_form.cpp
    gui/widgets/file_dialog.h
    gui/widgets/file_dialog.cpp
    gui/widgets/format.h
    gui/widgets/format.cpp
    gui/widgets/icons.h
    gui/widgets/icons.cpp
    gui/widgets/text.h
    gui/widgets/text.cpp
    gui/widgets/theme.h
    gui/widgets/face.cpp
    gui/widgets/theme.cpp
    gui/widgets/widgets.h
    gui/widgets/widgets.cpp
)

add_library(fm_ui STATIC ${FM_UI_SOURCES})
add_library(core_lib ALIAS fm_ui)

# Shaders of the GPU match view (Vulkan). Without glslc the game still builds
# and draws the match in software. cmake/Packaging.cmake installs them next to
# the assets; this build-tree path is the fallback for development.
set(FM_GPU_SHADER_DIR ${CMAKE_BINARY_DIR}/shaders)
target_compile_definitions(fm_ui PRIVATE
  FM_GPU_SHADER_DIR="${FM_GPU_SHADER_DIR}")
find_program(GLSLC_EXECUTABLE glslc)
if(GLSLC_EXECUTABLE)
  file(GLOB FM_GPU_SHADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/gui/render/gpu/shaders/*.vert
    ${CMAKE_CURRENT_SOURCE_DIR}/gui/render/gpu/shaders/*.frag)
  file(MAKE_DIRECTORY ${FM_GPU_SHADER_DIR})
  foreach(shader ${FM_GPU_SHADERS})
    get_filename_component(name ${shader} NAME)
    set(compiled ${FM_GPU_SHADER_DIR}/${name}.spv)
    add_custom_command(OUTPUT ${compiled}
      COMMAND ${GLSLC_EXECUTABLE} -O --target-env=vulkan1.0 -MD
        -MF ${compiled}.d -MT ${compiled} ${shader} -o ${compiled}
      DEPENDS ${shader} DEPFILE ${compiled}.d VERBATIM)
    list(APPEND FM_GPU_COMPILED ${compiled})
  endforeach()
  add_custom_target(gpu_shaders DEPENDS ${FM_GPU_COMPILED})
  add_dependencies(fm_ui gpu_shaders)
endif()

if(BUILD_UI_AUTOMATION)
  set(IMGUI_TEST_ENGINE_SOURCES
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_capture_tool.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_context.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_coroutine.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_engine.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_exporters.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_perftool.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_ui.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_utils.cpp
  )
  add_library(imgui_test_engine_lib STATIC ${IMGUI_TEST_ENGINE_SOURCES})
  target_include_directories(imgui_test_engine_lib SYSTEM PUBLIC
    ${imgui_test_engine_SOURCE_DIR}
    ${imgui_SOURCE_DIR}
  )
  target_compile_definitions(imgui_test_engine_lib PUBLIC
    IMGUI_ENABLE_TEST_ENGINE
    IMGUI_TEST_ENGINE_ENABLE_CAPTURE=1
  )
  target_link_libraries(fm_ui PUBLIC imgui_test_engine_lib)
  target_compile_definitions(fm_ui PUBLIC IMGUI_ENABLE_TEST_ENGINE)
endif()

target_include_directories(fm_ui PUBLIC
  ${PROJECT_SOURCE_DIR}/src/gui
  ${PROJECT_SOURCE_DIR}/src/gui/scenes
)
target_include_directories(fm_ui SYSTEM PUBLIC
  ${imgui_SOURCE_DIR}
  ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(fm_ui PUBLIC fm_core SDL3_ttf::SDL3_ttf)
if(DEFINED sdl3_ttf_SOURCE_DIR)
  target_include_directories(fm_ui SYSTEM PUBLIC ${sdl3_ttf_SOURCE_DIR}/include)
endif()

# -----------------------------
# Project diagnostics and build-mode flags
# -----------------------------
foreach(target fm_core fm_ui)
  target_compile_options(${target} PRIVATE ${FM_WARNING_FLAGS})
  if(FM_ENABLE_CLANG_TIDY)
    set_property(TARGET ${target} PROPERTY CXX_CLANG_TIDY
      "${CLANG_TIDY_EXECUTABLE};--header-filter=^${PROJECT_SOURCE_DIR}/src/;-p=${CMAKE_BINARY_DIR}")
  endif()
endforeach()

if(FM_ENABLE_SANITIZERS)
  foreach(target fm_core fm_ui)
    # -O1 is the level AddressSanitizer is meant for: unoptimised Debug code
    # ran the simulation tests about 50 times slower than Release.
    target_compile_options(${target} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer
      $<$<CONFIG:Debug>:-O1>)
    target_link_options(${target} PUBLIC -fsanitize=address,undefined)
  endforeach()
endif()

# Seeded simulation results must not depend on the platform: no fused
# multiply-add contraction (Clang contracts by default, e.g. on Apple
# silicon). MSVC's default /fp:precise does not contract.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND
   NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
  target_compile_options(fm_core PRIVATE -ffp-contract=off)
endif()

if(FM_ENABLE_NATIVE_OPTIMIZATIONS)
  foreach(target fm_core fm_ui)
    target_compile_options(${target} PRIVATE -march=native)
  endforeach()
endif()

# -----------------------------
# Executable
# -----------------------------
add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE fm_ui)
target_compile_options(${PROJECT_NAME} PRIVATE ${FM_WARNING_FLAGS})

if(FM_ENABLE_CLANG_TIDY)
  set_property(TARGET ${PROJECT_NAME} PROPERTY CXX_CLANG_TIDY
    "${CLANG_TIDY_EXECUTABLE};--header-filter=^${PROJECT_SOURCE_DIR}/src/;-p=${CMAKE_BINARY_DIR}")
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  target_compile_definitions(fm_core PRIVATE DEBUG)
  target_compile_definitions(fm_ui PRIVATE DEBUG)
  target_compile_definitions(${PROJECT_NAME} PRIVATE DEBUG)
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
  target_compile_definitions(fm_core PRIVATE NDEBUG)
  target_compile_definitions(fm_ui PRIVATE NDEBUG)
  target_compile_definitions(${PROJECT_NAME} PRIVATE NDEBUG)
endif()

# -----------------------------
# Balance lab: headless batch simulation and calibration reports (fm_lab).
# Links fm_core; the drill mode also links the drills (and through them the
# UI library), but runs headless.
# -----------------------------
add_library(fm_lab_lib STATIC
    tools/lab_stats.h
    tools/lab_stats.cpp
    tools/lab_report.h
    tools/lab_report.cpp
    tools/lab_fixtures.h
    tools/lab_fixtures.cpp
    tools/lab_runner.h
    tools/lab_runner.cpp
    tools/lab_season.h
    tools/lab_season.cpp
    tools/lab_traits.h
    tools/lab_traits.cpp
    tools/lab_trace.h
    tools/lab_trace.cpp
)
target_link_libraries(fm_lab_lib PUBLIC fm_core)
target_compile_options(fm_lab_lib PRIVATE ${FM_WARNING_FLAGS})

# -----------------------------
# Drills: the match sandbox's minigames and Measure mode, shared by the
# sandbox and the lab (fm_lab drill). Their settings and overlays use ImGui,
# so they link the UI library; the lab only ever runs them headless.
# -----------------------------
add_library(fm_drills STATIC
    tools/match_sandbox_drill.h
    tools/match_sandbox_drill.cpp
    tools/match_sandbox_drills.cpp
    tools/match_sandbox_training.h
    tools/match_sandbox_training.cpp
    tools/match_sandbox_session.h
    tools/match_sandbox_session.cpp
    tools/match_sandbox_measure.h
    tools/match_sandbox_measure.cpp
    tools/match_sandbox_game_xg.h
    tools/match_sandbox_game_xg.cpp
    tools/match_sandbox_tuning.h
    tools/match_sandbox_tuning.cpp
    tools/match_sandbox_bench.h
    tools/match_sandbox_bench.cpp
    tools/match_sandbox_setup.h
    tools/match_sandbox_setup.cpp
    tools/match_sandbox_recorder.h
    tools/match_sandbox_recorder.cpp
    tools/lab_touch_sensitivity.h
    tools/lab_touch_sensitivity.cpp
)
target_link_libraries(fm_drills PUBLIC fm_ui fm_lab_lib)
target_compile_options(fm_drills PRIVATE ${FM_WARNING_FLAGS})

add_executable(fm_lab tools/lab_main.cpp)
target_link_libraries(fm_lab PRIVATE fm_lab_lib fm_drills)
target_compile_options(fm_lab PRIVATE ${FM_WARNING_FLAGS})

# -----------------------------
# Match sandbox: two clubs, both sides' tactics and a live match, without a
# career (match_sandbox). A developer tool: not installed or packaged.
# -----------------------------
add_executable(match_sandbox
    tools/match_sandbox_main.cpp
    tools/match_sandbox_splash.h
    tools/match_sandbox_splash.cpp
    tools/match_sandbox_scene.h
    tools/match_sandbox_scene.cpp
    tools/match_sandbox_setup_ui.cpp
    tools/match_sandbox_setup_ui.h
    tools/match_sandbox_typography.h
    tools/match_sandbox_page_ui.h
    tools/match_sandbox_debugger.h
    tools/match_sandbox_debugger.cpp
    tools/match_sandbox_checks.h
    tools/match_sandbox_checks.cpp
    tools/match_sandbox_possession_trace.h
    tools/match_sandbox_possession_trace.cpp
    tools/match_sandbox_rewind.h
    tools/match_sandbox_rewind.cpp
    tools/match_sandbox_review.h
    tools/match_sandbox_review.cpp
    tools/match_sandbox_names.h
    tools/match_sandbox_inspector.h
    tools/match_sandbox_inspector.cpp
    tools/match_sandbox_inspector_detail.cpp
    tools/match_sandbox_detail.h
    tools/match_sandbox_detail.cpp
    tools/match_sandbox_recording.h
    tools/match_sandbox_recording.cpp
    tools/match_sandbox_zone_recording.h
    tools/match_sandbox_zone_recording.cpp
    tools/match_sandbox_zone_replay_scene.h
    tools/match_sandbox_zone_replay_scene.cpp
    tools/match_sandbox_compare.h
    tools/match_sandbox_compare.cpp
    tools/match_sandbox_scenario.h
    tools/match_sandbox_scenario.cpp
    tools/match_sandbox_drill_scene.h
    tools/match_sandbox_drill_scene.cpp
    tools/match_sandbox_training_scene.h
    tools/match_sandbox_training_scene.cpp
    tools/match_sandbox_session_scene.h
    tools/match_sandbox_session_scene.cpp
    tools/match_sandbox_measure_scene.h
    tools/match_sandbox_measure_scene.cpp
    tools/match_sandbox_shot_map.h
    tools/match_sandbox_shot_map.cpp
    tools/match_sandbox_contact_view.h
    tools/match_sandbox_contact_view.cpp
    tools/match_sandbox_xg_map.h
    tools/match_sandbox_xg_map.cpp
    tools/match_sandbox_leg_scan.h
    tools/match_sandbox_leg_scan.cpp
    tools/match_sandbox_brain_flow.h
    tools/match_sandbox_brain_flow.cpp
    tools/match_sandbox_bench_scene.h
    tools/match_sandbox_bench_scene.cpp
    tools/match_sandbox_true_view.h
    tools/match_sandbox_true_view.cpp
    tools/match_sandbox_true_view_shapes.h
    tools/match_sandbox_true_view_shapes.cpp
    tools/match_sandbox_true_view_match.h
    tools/match_sandbox_true_view_match.cpp
    tools/match_sandbox_pickers.h
    tools/match_sandbox_pickers.cpp
    tools/match_sandbox_test_teams.h
    tools/match_sandbox_test_teams.cpp
)
target_link_libraries(match_sandbox PRIVATE fm_drills)
target_compile_options(match_sandbox PRIVATE ${FM_WARNING_FLAGS})

# Headless integration check for shared Sandbox engine settings.
add_executable(sandbox_settings_check EXCLUDE_FROM_ALL
    ../test/sandbox_settings_check.cpp
    tools/match_sandbox_test_teams.cpp)
target_link_libraries(sandbox_settings_check PRIVATE fm_drills)
target_compile_options(sandbox_settings_check PRIVATE ${FM_WARNING_FLAGS})

# Small, dependency-free possession contract checks for offline builds where
# GoogleTest is unavailable. Explicit target; not part of the default build.
add_executable(possession_contract_check EXCLUDE_FROM_ALL
    ../test/possession_contract_check.cpp)
target_include_directories(possession_contract_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(possession_contract_check PRIVATE ${FM_WARNING_FLAGS})

add_executable(possession_control_check EXCLUDE_FROM_ALL
    ../test/possession_control_check.cpp)
target_include_directories(possession_control_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(possession_control_check PRIVATE ${FM_WARNING_FLAGS})

add_executable(possession_claim_check EXCLUDE_FROM_ALL ../test/possession_claim_check.cpp)
target_include_directories(possession_claim_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(possession_claim_check PRIVATE ${FM_WARNING_FLAGS})

add_executable(possession_coordination_check EXCLUDE_FROM_ALL ../test/possession_coordination_check.cpp)
target_include_directories(possession_coordination_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(possession_coordination_check PRIVATE ${FM_WARNING_FLAGS})

add_executable(possession_friendly_check EXCLUDE_FROM_ALL ../test/possession_friendly_check.cpp)
target_link_libraries(possession_friendly_check PRIVATE fm_drills)
target_compile_options(possession_friendly_check PRIVATE ${FM_WARNING_FLAGS})

add_executable(possession_seam_check EXCLUDE_FROM_ALL
    ../test/possession_seam_check.cpp
    tools/match_sandbox_recording.cpp
    tools/match_sandbox_detail.cpp
    tools/match_sandbox_rewind.cpp)
target_link_libraries(possession_seam_check PRIVATE fm_drills)
target_compile_options(possession_seam_check PRIVATE ${FM_WARNING_FLAGS})

add_executable(recording_boundary_check EXCLUDE_FROM_ALL
    ../test/recording_boundary_check.cpp
    tools/match_sandbox_recording.cpp
    tools/match_sandbox_detail.cpp
    tools/match_sandbox_rewind.cpp
    tools/match_sandbox_zone_recording.cpp)
target_link_libraries(recording_boundary_check PRIVATE fm_drills)
target_compile_options(recording_boundary_check PRIVATE ${FM_WARNING_FLAGS})

# Renders single frames of a match to pictures, without a window.
add_executable(match_shot EXCLUDE_FROM_ALL tools/match_shot.cpp)
target_link_libraries(match_shot PRIVATE fm_ui)
target_compile_options(match_shot PRIVATE ${FM_WARNING_FLAGS})
