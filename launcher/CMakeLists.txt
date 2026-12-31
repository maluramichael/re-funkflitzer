# re-funkflitzer-launcher.exe: the launcher of anvil with the settings and switches of this game
# (funkflitzer_launcher.*, a library of its own so that funkflitzer_test can drive it without a window).
add_library(funk_launcher STATIC funkflitzer_launcher.cpp funkflitzer_launcher.h)
target_include_directories(funk_launcher PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(funk_launcher PRIVATE FUNKFLITZER_VERSION="${FUNKFLITZER_VERSION}")
target_link_libraries(funk_launcher PUBLIC anvil::launcher_ui funk_engine)
if(APPLE)
  target_link_libraries(funk_launcher PRIVATE "-framework CoreGraphics" "-framework CoreFoundation")  # screen sizes
elseif(NOT WIN32)
  target_link_libraries(funk_launcher PRIVATE anvil::sdl)  # screen sizes
endif()
anvil_embed(funk_launcher funk_launcher_title art/title.png)
anvil_embed(funk_launcher funk_launcher_lettering art/lettering.png)
anvil_embed(funk_launcher funk_launcher_spine art/spine.png)
anvil_embed(funk_launcher funk_launcher_icon art/icon.png)

add_executable(re-funkflitzer-launcher WIN32 main.cpp launcher.rc launcher.manifest)
# The manifest is in the .rc: with the Visual Studio generator CMake would embed a second one (CVT1100).
if(WIN32)
  set_target_properties(re-funkflitzer-launcher PROPERTIES LINK_FLAGS "/SUBSYSTEM:WINDOWS,5.01 /MANIFEST:NO /LARGEADDRESSAWARE")
endif()
set_source_files_properties(launcher.manifest PROPERTIES HEADER_FILE_ONLY ON)
target_link_libraries(re-funkflitzer-launcher PRIVATE funk_launcher)
# next to funkflitzer, which it starts from its own folder
if(WIN32)
  set_target_properties(re-funkflitzer-launcher PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/app/$<CONFIG>")
else()
  set_target_properties(re-funkflitzer-launcher PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/app")
endif()
