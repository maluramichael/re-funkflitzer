if(WIN32)
  add_executable(funkflitzer WIN32 main.cpp funkflitzer.rc app_resource.h caption.cpp caption.h flow_record.cpp flow_record.h race_loop.cpp
                             race_loop.h window_race.cpp window_race.h utf8.manifest)
  target_link_libraries(funkflitzer PRIVATE funk_engine)
  set_target_properties(funkflitzer PROPERTIES LINK_FLAGS "/SUBSYSTEM:WINDOWS,5.01 /LARGEADDRESSAWARE /ENTRY:wWinMainCRTStartup")
else()
  add_executable(funkflitzer main_sdl.cpp race_loop.cpp race_loop.h sdl_gamepad.cpp sdl_gamepad.h sdl_input.cpp sdl_input.h sdl_joystick.cpp sdl_joystick.h sdl_race.cpp sdl_race.h)
  target_link_libraries(funkflitzer PRIVATE funk_engine anvil::sdl)
endif()
# start_log.h writes the version into funkflitzer.log
target_compile_definitions(funkflitzer PRIVATE FUNKFLITZER_VERSION="${FUNKFLITZER_VERSION}")
