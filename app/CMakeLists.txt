add_executable(funkflitzer WIN32 main.cpp)
target_link_libraries(funkflitzer PRIVATE funk_engine)
set_target_properties(funkflitzer PROPERTIES LINK_FLAGS "/SUBSYSTEM:WINDOWS,5.01 /LARGEADDRESSAWARE /ENTRY:wWinMainCRTStartup")
