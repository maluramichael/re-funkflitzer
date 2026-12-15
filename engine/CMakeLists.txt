# Engine library. Dependencies only downwards: platform -> gfx -> data, world -> data, everything -> core.
# data, world and gfx need no window and run headless in the tests.
add_library(funk_engine STATIC
  core/background.h core/settings.cpp core/settings.h
  data/blob.h
  data/lzo.cpp data/lzo.h
  data/resblock.cpp data/resblock.h
  data/bitmap.cpp data/bitmap.h
  data/depth.cpp data/depth.h
  data/font.cpp data/font.h
  data/grid.cpp data/grid.h
  data/inifile.cpp data/inifile.h
  data/model.cpp data/model.h
  data/playerfile.cpp data/playerfile.h
  data/script.cpp data/script.h
  data/tbfile.cpp data/tbfile.h
  data/volume.cpp data/volume.h
  data/wave.cpp data/wave.h
  gfx/camera.cpp gfx/camera.h
  gfx/image.cpp gfx/image.h
  gfx/model_draw.cpp gfx/model_draw.h
  gfx/race_scene.cpp gfx/race_scene.h
  gfx/surface.cpp gfx/surface.h
  world/track.cpp world/track.h
  gfx/view.cpp gfx/view.h
  platform/presenter.h platform/presenter_d3d9.cpp platform/presenter_gdi.cpp
  platform/window.cpp platform/window.h
)
target_include_directories(funk_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(funk_engine PUBLIC anvil::core)
