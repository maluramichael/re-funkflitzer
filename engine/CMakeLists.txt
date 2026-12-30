# Engine library. What each folder includes, dependencies only downwards (docs/architecture.md, "Layers"):
# ui -> flow, platform, gfx, audio, data, core; sim -> world, gfx, audio (commands only), data;
# platform -> gfx, audio, data, core; audio -> data, core; world, flow, gfx -> data.
# Meant exceptions: sim/race_runner.h -> flow/race_setup.h, sim/driver_input.h -> platform/pad.h, data/avi.h -> gfx/image.h,
# sim/race_sim.h -> flow/cheats.h.
# data, world and gfx need no window and run headless in the tests.
add_library(funk_engine STATIC
  audio/cd_import.cpp audio/cd_import.h audio/effects.cpp audio/effects.h audio/mixer.cpp audio/mixer.h audio/music.cpp audio/music.h audio/sound_bank.cpp audio/sound_bank.h audio/sound_command.h audio/sound_system.cpp audio/sound_system.h
  core/background.h core/elapsed.h core/folders.cpp core/folders.h core/settings.cpp core/settings.h
  flow/cheats.cpp flow/cheats.h flow/cup.cpp flow/cup.h flow/field.cpp flow/field.h flow/opponents.h flow/sort_entries.h flow/players.cpp flow/players.h flow/race_setup.cpp flow/prefs.cpp flow/prefs.h flow/race_setup.h flow/session.h flow/tracks.cpp flow/tracks.h
  data/tbanim.cpp data/tbanim.h data/tbfont.cpp data/tbfont.h data/tbpage.cpp data/tbpage.h
  data/avi.cpp data/avi.h
  data/blob.h
  data/lzo.cpp data/lzo.h
  data/resblock.cpp data/resblock.h
  data/bitmap.cpp data/bitmap.h
  data/depth.cpp data/depth.h
  data/font.cpp data/font.h
  data/grid.cpp data/grid.h
  data/controls.cpp data/controls.h
  data/inifile.cpp data/inifile.h
  data/model.cpp data/model.h
  data/playerfile.cpp data/playerfile.h
  data/script.cpp data/script.h
  data/tbfile.cpp data/tbfile.h
  data/volume.cpp data/volume.h
  data/wave.cpp data/wave.h
  gfx/camera.cpp gfx/camera.h
  gfx/hud.cpp gfx/hud.h
  gfx/image.cpp gfx/image.h
  gfx/model_draw.cpp gfx/model_draw.h
  gfx/race_scene.cpp gfx/race_scene.h
  gfx/surface.cpp gfx/surface.h
  world/track.cpp world/track.h
  gfx/letterbox.cpp gfx/letterbox.h
  gfx/vehicle_display.cpp gfx/vehicle_display.h
  gfx/view.cpp gfx/view.h
  sim/car_type.cpp sim/car_type.h
  sim/driver_input.cpp sim/driver_input.h
  sim/engine_sound.cpp
  sim/pickups.cpp sim/pickups.h
  sim/grid.cpp sim/grid.h
  sim/race_hud.cpp sim/race_hud.h
  sim/race_intro.cpp sim/race_intro.h
  sim/race_picture.cpp sim/race_picture.h
  sim/race_runner.cpp sim/race_runner.h
  sim/race_sim.cpp sim/race_sim.h
  sim/resync.cpp sim/resync.h
  sim/sim_dump.cpp sim/sim_dump.h
  sim/random.h
  sim/route.cpp sim/route.h
  sim/script_draw.cpp sim/script_draw.h sim/script_functions.cpp sim/script_functions.h sim/script_objects.cpp
  sim/script_objects.h sim/script_vm.cpp sim/script_vm.h
  sim/track_parts.cpp sim/track_parts.h
  sim/vecmath.h
  sim/vehicle.cpp sim/vehicle.h
  sim/vehicle_collision.cpp sim/vehicle_draw.cpp sim/vehicle_draw.h sim/vehicle_physics.cpp
  sim/vehicle_picture.cpp sim/vehicle_script.cpp
  sim/weapons.cpp sim/weapons.h
  sim/x87.cpp sim/x87.h
)
# The menus, portable: they draw into an Image and take a WindowInput (platform/input.h). With them the layout
# of a game pad (platform/pad.h), the same for XInput and SDL.
target_sources(funk_engine PRIVATE
    ui/canvas.cpp ui/cup_screens.cpp ui/cup_screens.h ui/enter_name.cpp ui/enter_name.h ui/canvas.h ui/intro.cpp
    ui/intro.h ui/internal_menu.cpp ui/internal_menu.h ui/key_fields.cpp ui/key_fields.h ui/main_menu.cpp ui/main_menu.h
    ui/options.cpp ui/options.h ui/menu.cpp ui/menu.h ui/menu_flow.cpp ui/menu_flow.h ui/menu_screen.cpp
    ui/menu_screen.h ui/page.cpp ui/page.h ui/performance.h ui/race_keys.cpp ui/race_keys.h ui/race_results.cpp ui/race_results.h
    ui/resources.cpp ui/resources.h ui/screens.cpp ui/screens.h ui/scroll_bar.cpp ui/scroll_bar.h ui/shot.cpp
    ui/shot.h ui/text.cpp ui/text.h ui/track_select.cpp ui/track_select.h ui/vehicle_select.cpp ui/vehicle_select.h
    ui/widgets.cpp ui/widgets.h platform/input.h platform/pad.cpp platform/pad.h)
# The Win32 window, the Direct3D 9 / GDI presenters, sound device and game pad; on the Mac anvil::sdl has the window
# (app/main_sdl.cpp).
if(WIN32)
  target_sources(funk_engine PRIVATE
    platform/presenter.h platform/presenter_d3d9.cpp platform/presenter_gdi.cpp platform/view_ps.h platform/window.cpp
    platform/window.h
    platform/audio_device.cpp platform/audio_device.h platform/gamepad.cpp platform/gamepad.h platform/joystick.cpp
    platform/joystick.h
    platform/cd_drive.cpp platform/cd_drive.h)
else()
  target_sources(funk_engine PRIVATE platform/cd_drive_none.cpp platform/cd_drive.h)
endif()
target_include_directories(funk_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(funk_engine PUBLIC anvil::core stb_vorbis)
if(WIN32)
  target_link_libraries(funk_engine PUBLIC winmm)
endif()
