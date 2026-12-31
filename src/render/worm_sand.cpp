#include "render/worm_sand.hpp"
#include "game/world.hpp"

#include <algorithm>
#include <cmath>

namespace d2k::render::wormsign {
namespace {
constexpr float kSpacing = 4;
// The effects clock runs at 20 simulation ticks per second. A worm
// advances roughly twelve world pixels in that time on open sand.
constexpr float kSettle = 7.65f;
float sq(float x) { return x * x; }
float lobe(float r2) { return sq(std::max(0.0f, 1 - r2)); }
// A cubic B-spline along the animal. The weights on a straight run add
// up to one, so even at close zoom the sampling interval leaves no ripples.
float weight(float along) {
    const float d = std::abs(along) / kSpacing;
    if (d >= 2) return 0;
    if (d < 1) return 2.f / 3 - d * d * (1 - 0.5f * d);
    return (2 - d) * sq(2 - d) / 6;
}
float smooth(float x) {
    x = std::clamp(x, 0.f, 1.f);
    return x * x * (3 - 2 * x);
}
// Sand slips down a steep face. Two passes propagate the limit from
// either side without raising a single vertex (especially a masked one).
// This also keeps the overhead projection from folding over itself.
void limitSlopes(Sand& sand) {
    auto& h = sand.heights;
    const float rise = 1.65f * sand.step;
    const int w = sand.width;
    for (int j = 1; j + 1 < sand.rows; ++j) {
        for (int i = 1, n = j * w + 1; i + 1 < w; ++i, ++n)
            h[n] = std::min(h[n], std::min(h[n - 1], h[n - w]) + rise);
    }
    for (int j = sand.rows - 2; j > 0; --j) {
        for (int i = w - 2, n = j * w + i; i > 0; --i, --n)
            h[n] = std::min(h[n], std::min(h[n + 1], h[n + w]) + rise);
    }
}

bool loose(const game::World& w, bool shroud, int x, int y) {
    using namespace game::cell_flags;
    if (!w.inBounds(x, y)) return false;
    const auto& cell = w.cell(x, y);
    return (cell.flags & (kSand | kConcrete | kBuilding | kWall)) == kSand && (!shroud || (cell.shroud & 15) != 1);
}
}  // namespace

void Track::advance(float px, float py, float angle, float dt) {
    if (valid && dt <= 0) return;
    const float dx = px - x, dy = py - y, d = std::hypot(dx, dy);
    if (!valid || d > 20) {
        count = 0;
        passed = 0;
        distance = phase = still = 0;
        valid = true;
    } else {
        // A stopped worm slips under the sand faster than a moving one.
        // Leave the short holds between simulation ticks alone.
        still = d > 0.001f ? 0.f : still + dt;
        const float age = dt + 0.5f * std::clamp(still - 0.32f, 0.f, dt);
        for (int i = 0; i < count; ++i) banks[i].age += age;
        while (count && banks[count - 1].age >= kSettle) --count;
        if (d > 0) {
            // Count crossings and retain the remainder from the same
            // rounded sum, including a step that just reaches a bank.
            const float length = distance + d;
            const int crossings = int(length / kSpacing);
            for (int i = 1; i <= crossings; ++i) {
                const float f = std::min(1.0f, (i * kSpacing - distance) / d);
                const float yaw = heading + std::remainder(angle - heading, 6.2831853f) * f;
                if (count < int(banks.size())) ++count;
                std::move_backward(banks.begin(), banks.begin() + count - 1, banks.begin() + count);
                passed = (passed + 1) % 40;
                phase = std::fmod(phase + 0.63f, 6.2831853f);
                banks[0] = {x + f * dx, y + f * dy, -std::sin(yaw), std::cos(yaw), dt * (1 - f), phase};
            }
            distance = length - crossings * kSpacing;
        }
    }
    x = px;
    y = py;
    heading = angle;
}

// Walk the measured course, starting with the most recent partial step.
// Use the tangent of the course for the hide, even when a worm turns in place.
Track::Crossing Track::behind(float offset) const {
    Crossing tip{x, y, -std::sin(heading), std::cos(heading), 0, phase};
    if (!count) return tip;
    const float i = (offset - distance) / kSpacing;
    const int a = std::clamp(int(std::floor(i)), -1, count - 1);
    const auto& from = a < 0 ? tip : banks[a];
    if (a + 1 == count) return from;
    const auto& to = banks[a + 1];
    const float f = a < 0 ? std::clamp(offset / std::max(distance, 0.001f), 0.f, 1.f) : i - a;
    return {std::lerp(from.x, to.x, f), std::lerp(from.y, to.y, f), std::lerp(from.nx, to.nx, f),
            std::lerp(from.ny, to.ny, f), std::lerp(from.age, to.age, f), from.phase};
}

void Sand::build(const game::World& w, bool shroud, const Track& t, float lift, std::uint32_t seed, int spacing) {
    back.clear();
    headX = t.x;
    headY = t.y;
    settling = 0;
    step = std::clamp(spacing, 1, 4);
    // Register the grid to the map. A travelling or paused crest must not
    // cause the fine relief or the edge of a rock shelf to swim.
    float left = t.x, right = t.x, top = t.y, bottom = t.y;
    for (int i = 0; i < t.count; ++i) {
        left = std::min(left, t.banks[i].x);
        right = std::max(right, t.banks[i].x);
        top = std::min(top, t.banks[i].y);
        bottom = std::max(bottom, t.banks[i].y);
    }
    constexpr float border = 40;
    x0 = int(std::floor((left - border) / step)) * step;
    y0 = int(std::floor((top - border) / step)) * step;
    width = 1 + int(std::ceil((right + border - x0) / step));
    rows = 1 + int(std::ceil((bottom + border - y0) / step));
    heights.assign(std::size_t(width * rows), 0);
    if (lift <= 0 || !t.valid) return;
    const auto patch = [&](float cx, float cy, int r, auto stamp) {
        const int ax = int(cx - x0) / step, ay = int(cy - y0) / step;
        const int n = (r + step - 1) / step;
        for (int j = std::max(1, ay - n); j <= std::min(rows - 2, ay + n + 1); ++j)
            for (int i = std::max(1, ax - n); i <= std::min(width - 2, ax + n + 1); ++i)
                stamp(heights[std::size_t(j * width + i)], x0 + i * step - cx, y0 + j * step - cy);
    };
    // The bow leads a single long ridge. A point on the moving body passes
    // through the sand under the track, so the swells propagate by distance
    // rather than oscillating in place when the animal stops or slows down.
    const float travelled = t.passed * kSpacing + t.distance;
    const float pass = (travelled + float(seed % 19) - 80) * (6.2831853f / 160);
    for (int i = 0; i < t.count; ++i) {
        const auto& b = t.banks[i];
        const float k = b.age / kSettle, d = i * kSpacing + t.distance;
        const float remain = 1 - smooth((k - 0.36f) / 0.64f);
        const float tail = remain * (1 - smooth((d - 47) / 43));
        const float roll = std::cos(0.165f * (d - 25) - pass);
        const float swell = (10.4f + 1.35f * roll) * tail * smooth((d - 2) / 13);
        const float width = 18.8f + 1.4f * roll - 5.6f * k;
        patch(b.x, b.y, 24, [&](float& h, float x, float y) {
            const float across = x * b.nx + y * b.ny;
            const float along = x * b.ny - y * b.nx;
            h += swell * weight(along) * lobe(sq(across / width));
        });
        // Sand sloughs off to both sides, leaving two much lower banks.
        const float wake = smooth(d / 14) * (1 - smooth((k - 0.18f) / 0.82f)) * (1 - smooth((d - 66) / 24));
        for (int s : {-1, 1}) {
            const float ripple = std::sin(b.phase + 1.27f * s + 0.06f * (seed & 63));
            const float off = (14 + 5 * k + 1.16f * ripple) * s;
            const float depth = (0.82f + 0.31f * ripple) * wake;
            patch(b.x + b.nx * off, b.y + b.ny * off, 15, [&](float& h, float x, float y) {
                const float along = x * b.ny - y * b.nx;
                const float across = (x * b.nx + y * b.ny) / (7.5f + 3.3f * k);
                h += depth * lobe(sq(along / 10) + sq(across));
            });
        }
    }
    const float c = std::cos(t.heading), s = std::sin(t.heading);
    patch(t.x, t.y, 32, [&](float& h, float x, float y) {
        const float u = c * x + s * y, v = c * y - s * x;
        const float crest = u + 0.017f * v * v - 3 + 0.52f * std::sin(0.27f * v + pass);
        const float mound = lobe(sq(crest / 20) + sq(v / 23));
        const float lip = lobe(sq((crest - 5) / 6) + sq(v / 22));
        const float front = lobe(sq((crest - 13) / 6.2f) + sq(v / 23));
        const float sides = lobe(sq((std::abs(v) - 13 + 0.24f * u) / 10) + sq((u + 2) / 19));
        h += 10.4f * mound + 2.26f * lip + 1.94f * sides + 1.20f * front;
    });

    const auto sand = [&](int x, int y) { return loose(w, shroud, x, y); };
    for (int j = 1; j < rows - 1; ++j) {
        for (int i = 1; i < width - 1; ++i) {
            auto& h = heights[std::size_t(j * width + i)];
            if (!h) continue;
            const int x = x0 + step * i, y = y0 + step * j, tx = x >> 5, ty = y >> 5;
            if (!sand(tx, ty)) {
                h = 0;
                continue;
            }
            // Taper into rock and foundations.
            const int a = x & 31, b = y & 31;
            const int dx = std::min(a, 32 - a), dy = std::min(b, 32 - b);
            const int nx = tx + (a < 16 ? -1 : 1), ny = ty + (b < 16 ? -1 : 1);
            float edge = 12;
            if (dx < 12 && !sand(nx, ty)) edge = float(dx);
            if (dy < edge && !sand(tx, ny)) edge = float(dy);
            // The nearest solid cell may touch just the corner. Use distance
            // to that corner for a smooth transition across both tile edges.
            if (dx * dx + dy * dy < edge * edge && !sand(nx, ny))
                edge = std::sqrt(float(dx * dx + dy * dy));
            // Several banks can meet at a hairpin turn. Let the slope
            // approach its height limit gradually to avoid a flat plateau.
            if (h > 10) h = 10 + 3.8f * (1 - std::exp((10 - h) / 3.8f));
            h *= smooth(edge / 12) * lift;
        }
    }
    // Keep feet and wheels clear of the sand. A hollow must not disclose
    // a cloaked enemy. Run the cursor hit test once per occupied tile.
    const int lastX = (x0 + (width - 1) * step) >> 5, lastY = (y0 + (rows - 1) * step) >> 5;
    for (int ty = std::max(0, y0 >> 5); ty <= lastY; ++ty) {
        for (int tx = std::max(0, x0 >> 5); tx <= lastX; ++tx) {
            if (!sand(tx, ty)) continue;
            const auto flags = w.cell(tx, ty).flags;
            if (!(flags & game::cell_flags::kAnyUnit)) continue;
            const int x = tx * 32 + 16, y = ty * 32 + 16;
            int side, index;
            const bool hideCloaked = int(flags & game::cell_flags::kOwnerMask) != w.viewSide();
            const auto* u = w.unitAt(x, y, side, index, hideCloaked);
            if (!u || (u->flags & game::unit_flags::kNotDrawn)) continue;
            patch(x, y, 16, [](float& h, float dx, float dy) {
                h *= 0.085f + 0.915f * smooth((std::max(std::abs(dx), std::abs(dy)) - 8) / 8);
            });
        }
    }
    limitSlopes(*this);
    expose(t, lift, pass);
}

// Only the crown of the back parts the sand. The rows are anchored to the
// animal, with a raised scale rim, a recessed flexible fold and a worn centre.
// Sand slides up the sides and buries them again as the animal dives.
void Sand::expose(const Track& t, float lift, float phase) {
    const float travel = t.distance + (t.count - 1) * kSpacing;
    const float surface = std::cos(phase);
    if (travel < 21 || lift < 0.6f) return;
    const float crest = 31 + 8 * std::sin(phase);
    const float rise = 8.95f * surface - 5.f;
    if (rise < -0.5f) return;
    const int half = step == 1 ? 18 : step == 2 ? 11 : 7;
    across = 2 * half + 1;
    constexpr float stops[] = {0, 0.06f, 0.13f, 0.21f, 0.32f, 0.43f, 0.55f, 0.71f, 0.82f, 0.93f};
    constexpr float relief[] = {0.49f, -0.12f, -1.56f, -0.67f, -0.03f, -0.21f, -0.09f, 0.f, -0.18f, 0.47f};
    constexpr float tones[] = {1.19f, 0.66f, 0.21f, 0.61f, 0.86f, 0.63f, 0.80f, 0.94f, 0.70f, 1.12f};
    constexpr float edges[] = {2, 10.2f, 19.8f, 28.1f, 35, 44.2f, 52.3f, 62, 71};
    bool visible = false;
    for (int ring = 0; ring < 8; ++ring) {
        for (int k = 0; k < 10; ++k) {
            if (step > 1 && (k == 1 || k == 5 || k == 7)) continue;
            const float d = std::lerp(edges[ring], edges[ring + 1], stops[k]);
            const auto a = t.behind(d - 8), b = t.behind(d + 8), m = t.behind(d);
            const float len = std::hypot(a.x - b.x, a.y - b.y);
            // Sink before the inside of a tight turn can fold back on itself.
            const float dx = len > 0.01f ? (a.x - b.x) / len : m.ny;
            const float dy = len > 0.01f ? (a.y - b.y) / len : -m.nx;
            const float bend = 1 - smooth((len - 11.6f) / 4.4f);
            const float arc = rise - 4.65f * sq((d - crest) / 28) - 6 * (1 - smooth((len - 8.5f) / 4.1f));
            const float cx = (a.x + m.x + b.x) / 3, cy = (a.y + m.y + b.y) / 3;
            const float bow = 0.36f * std::sin(0.39f * d);
            for (int j = -half; j <= half; ++j) {
                const float f = float(j) / half, side = (12 - 5 * bend) * f;
                const float flute = std::sin(0.82f * side + 0.09f * d) + 0.4f * std::sin(1.7f * side - 0.32f * d);
                const float offset = 3.3f * f * f + 0.34f * flute + bow;
                const float x = cx - dx * offset - dy * side, y = cy - dy * offset + dx * side;
                const float h = height(x, y);
                const float shelter = smooth((h - 1.55f) / 3.75f);
                const float grit = 0.28f * std::sin(0.94f * x - y * 1.45f) + 0.19f * std::sin(1.71f * x + 0.3f * y);
                const float cover = 9 * (1 - shelter) + grit * (0.5f + std::abs(f));
                const float depth = std::max(-2.f, arc - 6.8f * f * f + relief[k] + 0.27f * flute - cover);
                visible |= depth > 0;
                const float tone = tones[k] * (1 - 0.15f * f * f + 0.10f * flute + 0.065f * std::sin(ring * 4.f));
                back.push_back({x, y, h + depth, 0, 0, 1, side / 56, d / 64, tone, depth});
            }
            if (d >= travel + 2) break;
        }
        if (edges[ring + 1] > travel + 2) break;
    }
    if (!visible) {
        back.clear();
        return;
    }
    const int n = int(back.size());
    for (int i = 0; i < n; ++i) {
        auto& v = back[i];
        const auto& a = i >= across ? back[i - across] : v;
        const auto& b = i + across < n ? back[i + across] : v;
        const auto& c = i % across ? back[i - 1] : v;
        const auto& d = (i + 1) % across ? back[i + 1] : v;
        // The game plane is x,y and height is z. The 3D view swaps y and z.
        const float x = (d.y - c.y) * (b.z - a.z) - (d.z - c.z) * (b.y - a.y);
        const float y = (d.z - c.z) * (b.x - a.x) - (d.x - c.x) * (b.z - a.z);
        const float z = (d.x - c.x) * (b.y - a.y) - (d.y - c.y) * (b.x - a.x);
        const float len = std::sqrt(x * x + y * y + z * z);
        if (len > 0.001f && z > 0) {
            v.nx = x / len;
            v.ny = y / len;
            v.nz = z / len;
        }
    }
}

// The last visible surface stays where it was deposited. Do not rebuild it
// over a disappearing vehicle, or follow a hidden worm to its next target.
void Sand::settle(const game::World& w, bool shroud, float dt) {
    if (heights.empty()) return;
    const float before = settling;
    settling += dt;
    if (settling >= 0.4f) back.clear();
    if (settling >= 2.25f) {
        heights.clear();
        return;
    }
    for (int j = 1; j < rows - 1; ++j) {
        for (int i = 1; i < width - 1; ++i) {
            float& h = heights[std::size_t(j * width + i)];
            if (!h) continue;
            const int x = x0 + step * i, y = y0 + step * j;
            const float fall = std::min(2.25f, 0.58f + 0.0012f * (sq(x - headX) + sq(y - headY)));
            if (settling >= fall || !loose(w, shroud, x >> 5, y >> 5)) {
                h = 0;
            } else if (dt > 0) {
                h *= smooth(1 - settling / fall) / smooth(1 - before / fall);
            }
        }
    }
    limitSlopes(*this);
    for (auto& v : back) {
        const float h = height(v.x, v.y);
        v.depth = h > 1.55f ? v.depth - 15 * dt : -2.f;
        v.z = h + v.depth;
    }
}

float Sand::height(float x, float y) const {
    if (heights.empty()) return 0;
    const float u = (x - x0) / step, v = (y - y0) / step;
    if (u < 0 || v < 0 || u >= width - 1 || v >= rows - 1) return 0;
    const int i = int(u), j = int(v);
    const float f = u - i, g = v - j;
    return (at(i, j) * (1 - f) + at(i + 1, j) * f) * (1 - g) +
           (at(i, j + 1) * (1 - f) + at(i + 1, j + 1) * f) * g;
}

}  // namespace d2k::render::wormsign
