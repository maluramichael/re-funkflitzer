#pragma once
// The picture between two logic steps. The simulation steps every 16 ms, a monitor may show more pictures: a
// picture blends the poses of the step before with those of the current one, and puts the current ones back bit by
// bit. The race itself never sees a blended value.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <vector>

#include "gfx/surface.h"
#include "sim/race_sim.h"

namespace funk::sim {

class Blend {
public:
    // the original runs a logic step every 16 ms
    static constexpr std::chrono::milliseconds kStep{16};

    // Pictures between the steps: not with `original`, which shows the steps only, nor after the race.
    static bool shows_between(const RaceSim& sim, bool original) { return !original && !sim.is_over(); }

    // Calls `draw` for a picture `owed` after the last step: on the blended poses if shows_between().
    template <class Draw>
    void draw_between(RaceSim& sim, std::vector<Point>& scroll, std::chrono::duration<float> owed, bool original,
                      Draw draw) {
        const bool between = shows_between(sim, original);
        if (between) apply(sim, owed / std::chrono::duration<float>(kStep), scroll);
        draw();
        if (between) restore(sim, scroll);
    }

    // Call before every logic step, with the scroll positions of the views.
    void remember(const RaceSim& sim, const std::vector<Point>& scroll) {
        before_.clear();
        each(sim, [this](const Vec3& p, const Matrix3* m) { before_.push_back({p, m ? *m : Matrix3{}}); });
        scroll_ = scroll;
    }

    // Moves vehicles, models and the views to `t` (0: the step before, 1: the current one). Pair with restore().
    void apply(RaceSim& sim, float t, std::vector<Point>& scroll) {
        saved_.clear();
        std::size_t i = 0;
        each(sim, [this, t, &i](Vec3& p, Matrix3* m) {
            saved_.push_back({p, m ? *m : Matrix3{}});
            if (i >= before_.size()) return;
            const Pose& from = before_[i++];
            const float dx = p.x - from.position.x, dy = p.y - from.position.y, dz = p.z - from.position.z;
            // a jump (put back on the track, a model slot taken anew) is shown as a jump
            if (dx * dx + dy * dy + dz * dz > kJump * kJump) return;
            p = Vec3{from.position.x + dx * t, from.position.y + dy * t, from.position.z + dz * t};
            if (!m) return;
            for (std::size_t k = 0; k < 9; k++) (*m)[k] = from.matrix[k] + ((*m)[k] - from.matrix[k]) * t;
        });
        saved_scroll_ = scroll;
        for (std::size_t v = 0; v < scroll.size() && v < scroll_.size(); v++) {
            const Point from = scroll_[v];
            // a demo cuts to its next car
            if (std::max(std::abs(scroll[v].x - from.x), std::abs(scroll[v].y - from.y)) > kScrollJump) continue;
            scroll[v].x = from.x + static_cast<int>(std::lround(static_cast<float>(scroll[v].x - from.x) * t));
            scroll[v].y = from.y + static_cast<int>(std::lround(static_cast<float>(scroll[v].y - from.y) * t));
        }
    }

    void restore(RaceSim& sim, std::vector<Point>& scroll) const {
        std::size_t i = 0;
        each(sim, [this, &i](Vec3& p, Matrix3* m) {
            p = saved_[i].position;
            if (m) *m = saved_[i].matrix;
            i++;
        });
        scroll = saved_scroll_;
    }

private:
    // more than any vehicle or rocket moves in one step, in track units
    static constexpr float kJump = 4.0f;
    static constexpr int kScrollJump = 100;  // the same for a view, in pixels

    struct Pose {
        Vec3 position;
        Matrix3 matrix;
    };

    template <class Sim, class F>
    static void each(Sim& sim, F f) {
        for (auto& v : sim.vehicles) f(v.position, &v.matrix);
        for (auto& m : sim.models) f(m.position, nullptr);
    }

    std::vector<Pose> before_;
    std::vector<Pose> saved_;
    std::vector<Point> scroll_;
    std::vector<Point> saved_scroll_;
};

}  // namespace funk::sim
