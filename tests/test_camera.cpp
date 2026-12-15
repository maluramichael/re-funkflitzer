// The track camera against the track's own data: ground points of track.grd, projected, must land on backdrop
// pixels whose depth in track.zbx is the same distance. A transposed matrix, a wrong axis or a wrong zoom moves the
// points off and the depths apart.
#include <algorithm>
#include <cstdlib>

#include "data/grid.h"
#include "data/resblock.h"
#include "gfx/camera.h"
#include "re/test.h"
#include "world/track.h"

using re::test::check;

RE_TEST_DATA(camera_puts_the_ground_on_its_depth) {
    for (const char* name :
         {"BackYard", "Extreme", "frogpond", "haunted", "hillbilly", "minigolf", "ultimate", "undercon"}) {
        funk::ResBlock block;
        check(block.load(game_dir + "/Data/" + name + ".rbx"), std::string(name) + ": " + block.error());
        funk::Track track;
        std::string error;
        check(funk::load_track(game_dir + "/Data", name, track, error), std::string(name) + ": " + error);
        funk::TrackGrid grid;
        check(funk::read_grid(block.find("track.grd"), grid, error), std::string(name) + " grid: " + error);
        funk::Camera camera;
        camera.set_model(track.model, track.backdrop.width, track.backdrop.height);

        funk::LinePoint centre;
        check(camera.project_point(camera.target, 0, 0, centre) && centre.x == track.backdrop.width / 2 &&
                  centre.y == track.backdrop.height / 2,
              std::string(name) + ": the camera target lands in the middle of the backdrop");

        int inside = 0;
        int close = 0;
        for (int gy = 0; gy + 1 < grid.height; gy += 4) {
            for (int gx = 0; gx + 1 < grid.width; gx += 4) {
                const funk::Vec3 ground{grid.origin_x + gx / grid.scale, grid.origin_y + gy / grid.scale,
                                        grid.height_at(grid.index(gx, gy))};
                funk::LinePoint p;
                if (!camera.project_point(ground, 0, 0, p) || p.x < 0 || p.y < 0 || p.x >= track.backdrop.width ||
                    p.y >= track.backdrop.height) {
                    continue;
                }
                ++inside;
                const int depth = track.depth[static_cast<std::size_t>(p.y) * track.backdrop.width + p.x];
                // 2 % and a few units: the grid is coarser than the rendered ground; walls, props and grid cells off
                // the
                // rendered area miss, on some tracks a third of the points
                if (std::abs(depth - p.z) <= p.z / 50 + 48) ++close;
            }
        }
        check(inside > 100, std::string(name) + ": ground points on the backdrop, got " + std::to_string(inside));
        check(close * 10 >= inside * 6, std::string(name) + ": ground depth matches track.zbx at " +
                                            std::to_string(close) + " of " + std::to_string(inside) + " points");
    }
}
