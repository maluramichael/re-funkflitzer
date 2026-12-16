# re-re-funkflitzer-setup.exe: installer for players without a build environment (docs/installer.md). Carries
# funkflitzer.exe, funkflitzer-launcher.exe, LICENSE and NOTICE as RCDATA, no game files. Built like the engine
# (v141_xp, static runtime, subsystem 5.01).
set(FUNKFLITZER_VERSION "dev" CACHE STRING "Version shown by the setup and in the Apps entry")

# The check of the game folder, also built into funkflitzer_test (tests/test_setup.cpp).
add_library(funk_setup_check STATIC game_check.cpp game_check.h)
target_include_directories(funk_setup_check PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# LICENSE and NOTICE with CRLF, so Notepad on XP shows lines (the sources may be LF or CRLF after a checkout).
configure_file(${PROJECT_SOURCE_DIR}/LICENSE ${CMAKE_CURRENT_BINARY_DIR}/LICENSE.txt @ONLY NEWLINE_STYLE CRLF)
configure_file(${PROJECT_SOURCE_DIR}/NOTICE ${CMAKE_CURRENT_BINARY_DIR}/NOTICE.txt @ONLY NEWLINE_STYLE CRLF)

# 2000 engine, 2001 launcher, 2002 LICENSE, 2003 NOTICE (resource.h)
set(payload "2000 RCDATA \"$<TARGET_FILE:funkflitzer>\"\n2001 RCDATA \"$<TARGET_FILE:funkflitzer-launcher>\"\n")
string(APPEND payload "2002 RCDATA \"${CMAKE_CURRENT_BINARY_DIR}/LICENSE.txt\"\n")
string(APPEND payload "2003 RCDATA \"${CMAKE_CURRENT_BINARY_DIR}/NOTICE.txt\"\n")
set(payload_rc "${CMAKE_CURRENT_BINARY_DIR}/payload-$<CONFIG>.rc")
file(GENERATE OUTPUT "${payload_rc}" CONTENT "${payload}")
# The manifest is in the .rc already; as a source Ninja (tools/check.ps1) would embed it a second time (CVT1100).
set_source_files_properties(setup.manifest PROPERTIES HEADER_FILE_ONLY ON)
add_executable(re-funkflitzer-setup WIN32 setup.cpp setup.rc resource.h setup.manifest "${payload_rc}")
add_dependencies(re-funkflitzer-setup funkflitzer funkflitzer-launcher)
set_target_properties(re-funkflitzer-setup PROPERTIES LINK_FLAGS
                      "/SUBSYSTEM:WINDOWS,5.01 /MANIFEST:NO /ENTRY:wWinMainCRTStartup")
target_compile_definitions(re-funkflitzer-setup PRIVATE FUNKFLITZER_VERSION="${FUNKFLITZER_VERSION}")
target_link_libraries(re-funkflitzer-setup PRIVATE funk_setup_check funk_launcher_options anvil::core shell32 ole32
                                                    user32 gdi32)
