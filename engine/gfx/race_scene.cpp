#include "gfx/race_scene.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace funk {

namespace {

bool read_vec(std::istream& in, Vec3& v) {
    return static_cast<bool>(in >> v.x >> v.y >> v.z);
}

bool read_matrix(std::istream& in, Matrix3& m) {
    for (float& f : m) {
        if (!(in >> f)) return false;
    }
    return true;
}

int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// "-" stands for none
std::string or_empty(const std::string& s) {
    return s == "-" ? std::string() : s;
}

bool parse_part(std::istream& in, DrawCall& c) {
    std::string word;
    if (!(in >> c.archive >> c.entry >> c.part >> c.transform.frame >> c.transform.shadow >> c.transform.color) ||
        !read_vec(in, c.transform.position) || !read_matrix(in, c.transform.rotation) || !(in >> word)) {
        return false;
    }
    if (word == "key") {
        c.has_key = true;
        if (!read_vec(in, c.key.offset) || !read_matrix(in, c.key.rotation)) return false;
    } else if (word != "nokey") {
        return false;
    }
    if (!(in >> word)) return false;
    if (word == "tex") {
        if (!(in >> c.texture_archive >> c.texture_entry >> c.texture_frame)) return false;
    } else if (word != "notex") {
        return false;
    }
    int stipple = 0;
    int transparent = 0;
    int keep_depth = 0;
    if (!(in >> stipple >> transparent >> keep_depth)) return false;
    c.stipple = stipple != 0;
    c.transparent = transparent != 0;
    c.keep_depth = keep_depth != 0;
    return true;
}

bool parse_sprite(std::istream& in, DrawCall& c) {
    int number = 0;
    std::string mask_archive;
    std::string mask_entry;
    if (!(in >> number >> c.layer >> c.archive >> c.entry >> mask_archive >> mask_entry >> c.flags >> c.frame >>
          c.size) ||
        !read_vec(in, c.position)) {
        return false;
    }
    c.archive = or_empty(c.archive);
    c.mask_archive = or_empty(mask_archive);
    c.mask_entry = or_empty(mask_entry);
    return true;
}

// Keep, sprite.cpp: a span of `length` at `at` pushed inside 0 to `limit`.
int keep_inside(int at, int length, int limit) {
    if (at < 0) return 0;
    if (at + length > limit) return limit - length;
    return at;
}

class Renderer {
public:
    Renderer(const RaceScene& scene, Assets& assets, Surface& surface, int scroll_x, int scroll_y,
             const std::vector<std::uint8_t>& tint)
        : scene_(scene),
          assets_(assets),
          tint_(tint.size() == 256 ? tint.data() : nullptr),
          surface_(surface),
          target_{surface, scene.camera, scroll_x, scroll_y, scene.shadow_color, false} {}

    void draw(const DrawCall& c) {
        switch (c.kind) {
            case DrawCall::Kind::part:
                draw_part_call(c);
                break;
            case DrawCall::Kind::sprite:
                draw_sprite(c);
                break;
            case DrawCall::Kind::billboard:
                draw_billboard(c);
                break;
            case DrawCall::Kind::particle:
                draw_particle(c);
                break;
            case DrawCall::Kind::trail:
                draw_trail(c);
                break;
            case DrawCall::Kind::line:
                draw_world_line(c.position, c.end, c.color);
                break;
        }
    }

private:
    void draw_part_call(const DrawCall& c) {
        const Model* model = assets_.model(c.archive, c.entry);
        if (!model) return;
        surface_.set_texture(
            c.texture_archive.empty() ? nullptr : assets_.frame(c.texture_archive, c.texture_entry, c.texture_frame));
        surface_.stipple = c.stipple;
        surface_.transparent = c.transparent;
        surface_.keep_depth = c.keep_depth;
        RaceTarget target = target_;
        if (c.centered) {
            target.scroll_x = (scene_.backdrop.width - surface_.width) >> 1;
            target.scroll_y = (scene_.backdrop.height - surface_.height) >> 1;
        }
        draw_part(target, *model, c.part, c.transform, c.has_key ? &c.key : nullptr);
        surface_.set_texture(nullptr);
        surface_.stipple = surface_.transparent = surface_.keep_depth = false;
    }

    // Sprite::Draw, 0x004156c0 (with the ambient sprites switched on)
    void draw_sprite(const DrawCall& c) {
        if (!(c.flags & 2) || c.frame <= 0 || c.frame > assets_.frame_count(c.archive, c.entry)) return;
        const IndexedImage* bitmap = assets_.frame(c.archive, c.entry, c.frame - 1);
        if (!bitmap) return;
        if (c.flags & 1) {
            int set_width = 0;
            int set_height = 0;
            assets_.set_size(c.archive, c.entry, set_width, set_height);
            const int x = bitmap->origin_x - (set_width >> 1);
            const int y = bitmap->origin_y - (set_height >> 1);
            Projection p;
            if (!scene_.camera.project(c.position, c.size, target_.scroll_x, target_.scroll_y, p)) return;
            if (p.size != 0.0f) {
                const double scale = p.size / static_cast<float>(set_width);
                const int w = static_cast<int>(bitmap->width * scale);
                const int h = static_cast<int>(bitmap->height * scale);
                const int dx = static_cast<int>(x * scale);
                const int dy = static_cast<int>(y * scale);
                surface_.stipple = (c.flags & 8) == 8;
                surface_.draw_scaled(*bitmap, p.x + dx, p.y + dy, w, h);
                surface_.stipple = false;
            } else {
                surface_.draw(*bitmap, keep_inside(x + p.x, bitmap->width, surface_.width),
                              keep_inside(y + p.y, bitmap->height, surface_.height));
            }
        } else {
            const int x = bitmap->origin_x - target_.scroll_x;
            const int y = bitmap->origin_y - target_.scroll_y;
            const DepthFrame* mask =
                c.mask_archive.empty() ? nullptr : assets_.mask(c.mask_archive, c.mask_entry, c.frame - 1);
            if (mask) {
                surface_.draw_masked(*bitmap, *mask, x, y);
            } else {
                surface_.draw(*bitmap, x, y);
            }
        }
    }

    // Billboard::Draw, 0x0040fd60
    void draw_billboard(const DrawCall& c) {
        if (c.frame < 0 || c.frame >= assets_.frame_count(c.archive, c.entry)) return;
        const IndexedImage* bitmap = assets_.frame(c.archive, c.entry, c.frame);
        if (!bitmap) return;
        int set_width = 0;
        int set_height = 0;
        assets_.set_size(c.archive, c.entry, set_width, set_height);
        int x = bitmap->origin_x - (set_width >> 1);
        int y = bitmap->origin_y - (set_height >> 1);
        Projection p;
        scene_.camera.project(c.position, c.size, target_.scroll_x, target_.scroll_y, p);
        const float scale = p.size / static_cast<float>(set_width);
        const int h = static_cast<int>(bitmap->height * scale);
        const int w = static_cast<int>(bitmap->width * scale);
        x = static_cast<int>(x * scale);
        y = static_cast<int>(y * scale);
        surface_.stipple = (c.flags & 1) != 0;
        surface_.keep_depth = true;
        surface_.draw_tinted(*bitmap, p.x + x, p.y + y, w, h, p.depth, tint_);
        surface_.stipple = false;
        surface_.keep_depth = false;
    }

    // Particle::Draw, 0x00416160: a streak from the particle half a unit back along its way, depth tested only
    void draw_particle(const DrawCall& c) {
        if (c.age <= 0) return;
        Vec3 tail{-c.velocity.x, -c.velocity.y, -c.velocity.z};
        const float length = static_cast<float>(std::sqrt(tail.x * tail.x + tail.y * tail.y + tail.z * tail.z));
        if (length > 0.5f) {
            const float factor = 0.5f / length;
            tail = {tail.x * factor, tail.y * factor, tail.z * factor};
        }
        draw_world_line(c.position, {tail.x + c.position.x, tail.y + c.position.y, tail.z + c.position.z}, c.color);
    }

    // a line between two places of the world, the depth tested only
    void draw_world_line(const Vec3& a, const Vec3& b, int color) {
        LinePoint from;
        LinePoint to;
        scene_.camera.project_point(a, target_.scroll_x, target_.scroll_y, from);
        scene_.camera.project_point(b, target_.scroll_x, target_.scroll_y, to);
        surface_.keep_depth = true;
        surface_.draw_line(from, to, color);
        surface_.keep_depth = false;
    }

    // Trail::Draw, 0x00410100: the puffs with the boxes and depths Trail::Prepare worked out
    void draw_trail(const DrawCall& c) {
        const int count = assets_.frame_count(c.archive, c.entry);
        for (int i = 1; i < 8 && i <= count; ++i) {
            const unsigned bit = 1u << i;
            if (!(c.flags & bit)) continue;
            const IndexedImage* bitmap = assets_.frame(c.archive, c.entry, i - 1);
            if (!bitmap) continue;
            const auto& box = c.puffs[static_cast<std::size_t>(i)];
            surface_.stipple = (c.stippled & bit) != 0;
            surface_.draw_tinted(*bitmap, box[0], box[1], box[2] - box[0] + 1, box[3] - box[1] + 1, box[4], tint_);
            surface_.stipple = false;
        }
    }

    const RaceScene& scene_;
    Assets& assets_;
    const std::uint8_t* tint_;
    Surface& surface_;
    RaceTarget target_;
};

}  // namespace

bool parse_draw_list(std::istream& in, DrawList& out, std::string& error) {
    out = DrawList{};
    std::string line;
    int number = 0;
    while (std::getline(in, line)) {
        ++number;
        std::istringstream words(line);
        std::string kind;
        if (!(words >> kind)) continue;
        DrawCall c;
        bool ok = true;
        if (kind == "view") {
            ok = static_cast<bool>(words >> out.width >> out.height >> out.scroll_x >> out.scroll_y >>
                                   out.stipple_phase);
            if (ok) continue;
        } else if (kind == "part") {
            ok = parse_part(words, c);
        } else if (kind == "sprite") {
            c.kind = DrawCall::Kind::sprite;
            ok = parse_sprite(words, c);
        } else if (kind == "billboard") {
            c.kind = DrawCall::Kind::billboard;
            int stipple = 0;
            ok = (words >> c.archive >> c.entry >> c.size >> c.frame >> stipple) && read_vec(words, c.position);
            c.flags = stipple != 0 ? 1u : 0u;
        } else if (kind == "tint") {
            std::string hex;
            ok = (words >> hex) && hex.size() == 512;
            out.tint.clear();
            for (std::size_t i = 0; ok && i < 512; i += 2) {
                const int high = hex_digit(hex[i]);
                const int low = hex_digit(hex[i + 1]);
                ok = high >= 0 && low >= 0;
                out.tint.push_back(static_cast<std::uint8_t>(high * 16 + low));
            }
            if (ok) continue;
        } else if (kind == "trail") {
            c.kind = DrawCall::Kind::trail;
            ok = static_cast<bool>(words >> c.archive >> c.entry >> c.flags >> c.stippled);
            for (auto& puff : c.puffs) {
                for (int& v : puff) ok = ok && (words >> v);
            }
        } else if (kind == "particle") {
            c.kind = DrawCall::Kind::particle;
            ok = (words >> c.age >> c.color) && read_vec(words, c.position) && read_vec(words, c.velocity);
        } else {
            ok = false;
        }
        if (!ok) {
            error = "line " + std::to_string(number) + ": cannot read \"" + line.substr(0, 40) + "\"";
            return false;
        }
        out.calls.push_back(std::move(c));
    }
    return true;
}

Blob Assets::find(const std::string& archive, const std::string& entry) {
    auto it = archives_.find(archive);
    if (it == archives_.end()) {
        auto block = std::make_unique<ResBlock>();
        if (!block->load(data_dir_ + "/" + archive)) {
            error_ = archive + ": " + block->error();
            block.reset();
        }
        it = archives_.emplace(archive, std::move(block)).first;
    }
    return it->second ? it->second->find(entry) : Blob{};
}

const Model* Assets::model(const std::string& archive, const std::string& entry) {
    const std::string key = archive + "/" + entry;
    auto it = models_.find(key);
    if (it == models_.end()) {
        auto model = std::make_unique<Model>();
        std::string why;
        if (!read_model(find(archive, entry), *model, why)) {
            error_ = key + ": " + why;
            model.reset();
        }
        it = models_.emplace(key, std::move(model)).first;
    }
    return it->second.get();
}

const IndexedImage* Assets::frame(const std::string& archive, const std::string& entry, int index) {
    const std::string key = archive + "/" + entry + "#" + std::to_string(index);
    auto it = frames_.find(key);
    if (it == frames_.end()) {
        auto image = std::make_unique<IndexedImage>();
        std::string why;
        if (!decode_frame(find(archive, entry), index, *image, why)) {
            error_ = key + ": " + why;
            image.reset();
        }
        it = frames_.emplace(key, std::move(image)).first;
    }
    return it->second.get();
}

const DepthFrame* Assets::mask(const std::string& archive, const std::string& entry, int index) {
    const std::string key = archive + "/" + entry + "#" + std::to_string(index);
    auto it = masks_.find(key);
    if (it == masks_.end()) {
        auto mask = std::make_unique<DepthFrame>();
        std::string why;
        if (!decode_depth_frame(find(archive, entry), index, *mask, why)) {
            error_ = key + ": " + why;
            mask.reset();
        }
        it = masks_.emplace(key, std::move(mask)).first;
    }
    return it->second.get();
}

int Assets::frame_count(const std::string& archive, const std::string& entry) {
    const int count = funk::frame_count(find(archive, entry));
    return count < 0 ? 0 : count;
}

void Assets::set_size(const std::string& archive, const std::string& entry, int& width, int& height) {
    const Blob set = find(archive, entry);
    width = height = 0;
    if (set.size >= 12) {
        width = static_cast<int>(set.data[4] | set.data[5] << 8 | set.data[6] << 16 | set.data[7] << 24);
        height = static_cast<int>(set.data[8] | set.data[9] << 8 | set.data[10] << 16 | set.data[11] << 24);
    }
}

Surface render_race_view(const RaceScene& scene, Assets& assets, const DrawList& list, int width, int height,
                         int scroll_x, int scroll_y, int stipple_phase) {
    Surface surface(width, height);
    surface.stipple_phase = stipple_phase;
    const IndexedImage& backdrop = scene.backdrop;
    const bool has_depth = scene.depth.size() == static_cast<std::size_t>(backdrop.width) * backdrop.height;
    // whole rows: at 1920x1080 a copy pixel by pixel costs more than all draw calls
    const int left = std::clamp(-scroll_x, 0, width);
    const int count = std::clamp(backdrop.width - scroll_x, left, width) - left;
    for (int y = 0; y < height; ++y) {
        const int by = y + scroll_y;
        const std::size_t at = static_cast<std::size_t>(y) * width;
        // outside of the backdrop: colour 0, nothing in front
        std::fill_n(surface.depth.begin() + at, width, std::uint16_t{0xffff});
        if (by < 0 || by >= backdrop.height || count == 0) continue;
        const std::size_t from = static_cast<std::size_t>(by) * backdrop.width + scroll_x + left;
        std::copy_n(backdrop.pixels.begin() + from, count, surface.pixels.begin() + at + left);
        if (has_depth) std::copy_n(scene.depth.begin() + from, count, surface.depth.begin() + at + left);
    }
    draw_race_calls(scene, assets, list, surface, scroll_x, scroll_y);
    return surface;
}

void draw_race_calls(const RaceScene& scene, Assets& assets, const DrawList& list, Surface& surface, int scroll_x,
                     int scroll_y) {
    Renderer renderer(scene, assets, surface, scroll_x, scroll_y, list.tint);
    for (const DrawCall& c : list.calls) renderer.draw(c);
}

}  // namespace funk
