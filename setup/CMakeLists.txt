# re-funkflitzer-setup.exe: installer for players without a build environment (docs/installer.md), anvil::setup with
# what belongs to this game (setup.cpp). Carries funkflitzer.exe, re-funkflitzer-launcher.exe, LICENSE and NOTICE as
# RCDATA, no game files. Built like the engine (v141_xp, static runtime, subsystem 5.01).
# The check of the game folder, also built into funkflitzer_test (tests/test_setup.cpp).
add_library(funk_setup_check STATIC game_check.cpp game_check.h)
target_include_directories(funk_setup_check PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

anvil_add_setup(re-funkflitzer-setup NAME re-funkflitzer VERSION "${FUNKFLITZER_VERSION}"
  ENGINE funkflitzer ENGINE_NAME funkflitzer.exe
  LAUNCHER re-funkflitzer-launcher LAUNCHER_NAME re-funkflitzer-launcher.exe
  FILES "${PROJECT_SOURCE_DIR}/LICENSE=LICENSE.txt" "${PROJECT_SOURCE_DIR}/NOTICE=NOTICE.txt"
  ICON "${PROJECT_SOURCE_DIR}/app/windows/funkflitzer.ico" SOURCES setup.cpp)
target_link_libraries(re-funkflitzer-setup PRIVATE funk_setup_check)
