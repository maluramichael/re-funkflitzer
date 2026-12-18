#pragma once
// The picture between two logic steps. The simulation steps every 16 ms, a monitor may show more pictures: a
// picture blends the poses of the step before with those of the current one, and puts the current ones back bit by
// bit. The race itself never sees a blended value.
#include <cmath>
#include <cstddef>
#include <vector>

#include "sim/race_sim.h"

namespace funk::sim {

class Blend {
public:
    // Call before every logic step, with the scroll position of the view.
    void remember(const RaceSim& sim, int scroll_x, int scroll_y) {
        before_.clear();
        each(sim, [this](const Vec3& p, const Matrix3* m) { before_.push_back({p, m ? *m : Matrix3{}}); });
        scroll_x_ = scroll_x;
        scroll_y_ = scroll_y;
    }

    // Moves vehicles, models and the view to `t` (0: the step before, 1: the current one). Pair with restore().
    void apply(RaceSim& sim, float t, int& scroll_x, int& scroll_y) {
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
        saved_x_ = scroll_x;
        saved_y_ = scroll_y;
        scroll_x = scroll_x_ + static_cast<int>(std::lround(static_cast<float>(scroll_x - scroll_x_) * t));
        scroll_y = scroll_y_ + static_cast<int>(std::lround(static_cast<float>(scroll_y - scroll_y_) * t));
    }

    void restore(RaceSim& sim, int& scroll_x, int& scroll_y) const {
        std::size_t i = 0;
        each(sim, [this, &i](Vec3& p, Matrix3* m) {
            p = saved_[i].position;
            if (m) *m = saved_[i].matrix;
            i++;
        });
        scroll_x = saved_x_;
        scroll_y = saved_y_;
    }

private:
    // more than any vehicle or rocket moves in one step, in track units
    static constexpr float kJump = 4.0f;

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
    int scroll_x_ = 0, scroll_y_ = 0;
    int saved_x_ = 0, saved_y_ = 0;
};

}  // namespace funk::sim
