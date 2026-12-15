# funkflitzer_test.exe [game dir] [filter]: all test cases. Cases with game data (RE_TEST_DATA) run only when the game
# dir holds Data/frogpond.rbx, otherwise they count as skipped.
add_executable(funkflitzer_test test_data.cpp test_depth.cpp test_camera.cpp test_driver.cpp test_font.cpp
    test_grid.cpp test_hud.cpp test_ini.cpp test_install.cpp test_model.cpp test_playerfile.cpp test_script.cpp test_sheets.cpp
    test_sim.cpp test_surface.cpp test_tbfile.cpp test_track.cpp test_volume.cpp test_wave.cpp test_audio.cpp
    test_avi.cpp test_sim_sound.cpp)
target_link_libraries(funkflitzer_test PRIVATE funk_engine anvil::core)
re_test_main(funkflitzer_test FUNKFLITZER Data/frogpond.rbx)
if(APPLE)
  # the keys of the race come through anvil::sdl
  target_sources(funkflitzer_test PRIVATE test_keys_sdl.cpp)
  target_link_libraries(funkflitzer_test PRIVATE anvil::sdl)
endif()
if(WIN32)
  # the window, the menus, the launcher and the setup exist on Windows only
  target_sources(funkflitzer_test PRIVATE test_display.cpp test_flow.cpp test_launcher.cpp test_menu.cpp
    test_setup.cpp test_sound_system.cpp test_vehicle_display.cpp)
  target_link_libraries(funkflitzer_test PRIVATE funk_launcher_options funk_setup_check)
  # test_launcher.cpp checks the switches of the launcher against the ones app/main.cpp reads.
  target_compile_definitions(funkflitzer_test PRIVATE FUNK_MAIN_CPP="${CMAKE_SOURCE_DIR}/app/main.cpp")
  set_target_properties(funkflitzer_test PROPERTIES LINK_FLAGS "/SUBSYSTEM:CONSOLE,5.01 /LARGEADDRESSAWARE")
endif()
