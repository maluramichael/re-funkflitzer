# funkflitzer_test.exe [game dir] [filter]: all test cases. Cases with game data (RE_TEST_DATA) run only when the game
# dir holds Data/frogpond.rbx, otherwise they count as skipped.
add_executable(funkflitzer_test test_data.cpp test_depth.cpp test_camera.cpp test_driver.cpp test_font.cpp
    test_grid.cpp test_hud.cpp test_ini.cpp test_install.cpp test_model.cpp test_playerfile.cpp test_script.cpp test_sheets.cpp
    test_sim.cpp test_surface.cpp test_tbfile.cpp test_track.cpp test_volume.cpp test_wave.cpp test_audio.cpp
    test_avi.cpp test_sim_sound.cpp test_flow.cpp test_script_draw.cpp test_menu.cpp
    test_broken_files.cpp test_cd_import.cpp test_pad.cpp test_film_sound.cpp test_internal_menu.cpp
    test_split_screen.cpp test_vehicle_picture.cpp test_field.cpp test_demo.cpp test_cheats.cpp
    test_performance.cpp test_race_loop.cpp test_reports.cpp ${CMAKE_SOURCE_DIR}/app/race_loop.cpp)
target_link_libraries(funkflitzer_test PRIVATE funk_engine anvil::core)
re_test_main(funkflitzer_test FUNKFLITZER Data/frogpond.rbx)
# test_hud.cpp draws the race picture of the videos (app/video_race_picture.h), test_race_loop.cpp runs app/race_loop.
target_include_directories(funkflitzer_test PRIVATE ${CMAKE_SOURCE_DIR}/app)
# test_launcher.cpp and test_film_sound.cpp read the source of the Windows program.
target_compile_definitions(funkflitzer_test PRIVATE FUNK_CONTROLS_CPP="${CMAKE_SOURCE_DIR}/engine/data/controls.cpp")
target_compile_definitions(funkflitzer_test PRIVATE FUNK_SETTINGS_CPP="${CMAKE_SOURCE_DIR}/engine/core/settings.cpp")
target_compile_definitions(funkflitzer_test PRIVATE FUNK_MAIN_CPP="${CMAKE_SOURCE_DIR}/app/main.cpp")
# test_reports.cpp looks through the code folders
target_compile_definitions(funkflitzer_test PRIVATE FUNK_REPO_ROOT="${CMAKE_SOURCE_DIR}")
if(NOT WIN32)
  # the SDL program (Mac, Linux): keys, text and clicks come through anvil::sdl and app/sdl_input.cpp, the
  # game pad through app/sdl_gamepad.cpp, the joysticks through app/sdl_joystick.cpp
  target_sources(funkflitzer_test PRIVATE test_keys_sdl.cpp test_input_sdl.cpp test_gamepad_sdl.cpp
    ${CMAKE_SOURCE_DIR}/app/sdl_input.cpp ${CMAKE_SOURCE_DIR}/app/sdl_gamepad.cpp ${CMAKE_SOURCE_DIR}/app/sdl_joystick.cpp
    ${CMAKE_SOURCE_DIR}/app/sdl_race.cpp)
  target_include_directories(funkflitzer_test PRIVATE ${CMAKE_SOURCE_DIR}/app)
  target_link_libraries(funkflitzer_test PRIVATE anvil::sdl)
endif()
target_sources(funkflitzer_test PRIVATE test_launcher.cpp)
target_link_libraries(funkflitzer_test PRIVATE funk_launcher)
target_compile_definitions(funkflitzer_test PRIVATE FUNK_LAUNCHER="$<TARGET_FILE:re-funkflitzer-launcher>"
  FUNK_SDL_MAIN_CPP="${CMAKE_SOURCE_DIR}/app/main_sdl.cpp")
add_dependencies(funkflitzer_test funkflitzer re-funkflitzer-launcher)
# test_film_sound.cpp starts the program itself
target_compile_definitions(funkflitzer_test PRIVATE FUNK_PROGRAM="$<TARGET_FILE:funkflitzer>")
if(WIN32)
  # the window and the setup exist on Windows only, and only the Win32 build has a 32-bit size_t
  target_sources(funkflitzer_test PRIVATE test_display.cpp test_setup.cpp test_sound_system.cpp
    test_vehicle_display.cpp test_large_files.cpp ${CMAKE_SOURCE_DIR}/app/utf8.manifest)
  target_link_libraries(funkflitzer_test PRIVATE funk_setup_check)
  # test_setup.cpp installs with the built setup
  target_compile_definitions(funkflitzer_test PRIVATE FUNK_SETUP="$<TARGET_FILE:re-funkflitzer-setup>")
  add_dependencies(funkflitzer_test re-funkflitzer-setup)
  set_target_properties(funkflitzer_test PROPERTIES LINK_FLAGS "/SUBSYSTEM:CONSOLE,5.01 /LARGEADDRESSAWARE")
endif()
