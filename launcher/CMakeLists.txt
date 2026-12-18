# funkflitzer-launcher.exe: the start window, ticks instead of switches. Pure logic in launcher_options.* (also built
# into funkflitzer_test).
add_library(funk_launcher_options STATIC launcher_options.cpp launcher_options.h)
target_include_directories(funk_launcher_options PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(funkflitzer-launcher WIN32 launcher.cpp launcher_resource.h launcher.rc launcher.manifest)
# The manifest is in the .rc: with the Visual Studio generator CMake would embed a second one (CVT1100).
set_target_properties(funkflitzer-launcher PROPERTIES LINK_FLAGS
                      "/SUBSYSTEM:WINDOWS,5.01 /MANIFEST:NO /LARGEADDRESSAWARE /ENTRY:wWinMainCRTStartup")
set_source_files_properties(launcher.manifest PROPERTIES HEADER_FILE_ONLY ON)
target_link_libraries(funkflitzer-launcher PRIVATE funk_launcher_options funk_engine comctl32 comdlg32 shell32 ole32 user32
                      gdi32)
# next to funkflitzer.exe, which it starts from its own folder
set_target_properties(funkflitzer-launcher PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/app/$<CONFIG>")
