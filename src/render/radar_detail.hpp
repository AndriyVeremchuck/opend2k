#pragma once
// Shared radar visibility, and the optional rendering treatment. No SDL or
// simulation writes here. See Minimap::rebuild for the 1998 radar rules.
#include "game/world.hpp"
#include "game/detection.hpp"
#include <vector>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>

namespace d2k::render::radar {

// Half-open tile bounds. Several scouts can reveal opposite corners of the
// map at once. Keep disjoint areas separate, with a bound on upload calls.
struct Region {
    int x0, y0, x1, y1;
    bool operator==(const Region&) const = default;
};

class Changes {
public:
    Changes(int w, int h) : all_{0, 0, w, h} {}
    std::span<const Region> regions() const { return {areas_.data(), count_}; }
    void full() { areas_[0] = all_; count_ = 1; }
    void add(int x, int y, int border) {
        if (count_ == 1 && areas_[0] == all_) return;
        Region area{std::max(0, x - border), std::max(0, y - border),
                    std::min(all_.x1, x + border + 1), std::min(all_.y1, y + border + 1)};
        for (std::size_t i = 0; i < count_;) {
            const auto& a = areas_[i];
            if (area.x1 < a.x0 || area.x0 > a.x1 || area.y1 < a.y0 || area.y0 > a.y1) {
                ++i;
                continue;
            }
            area = {std::min(area.x0, a.x0), std::min(area.y0, a.y0),
                    std::max(area.x1, a.x1), std::max(area.y1, a.y1)};
            areas_[i] = areas_[--count_];
            i = 0;  // the union can now touch another area
        }
        if (count_ == areas_.size()) full();
        else areas_[count_++] = area;
    }

private:
    Region all_;
    std::array<Region, 8> areas_;
    std::size_t count_ = 0;
};

enum class Mark { None, Infantry, Vehicle, Worm };

// A separate mask keeps permanent exploration and building / allied vision
// from revealing live enemy radar contacts after our scouts leave.
class UnitSight {
public:
    void update(const game::World& w, int side) {
        if (side == viewer_ && tick_ == w.gameTicks() && width_ == w.width() && height_ == w.height()) return;
        viewer_ = side;
        tick_ = w.gameTicks();
        width_ = w.width();
        height_ = w.height();
        seen_.assign(std::size_t(width_) * height_, 0);
        if (side < 0 || side >= game::kMaxSides) return;
        const auto& own = w.sides()[side];
        for (int i = own.firstUnit; i >= 0; i = own.nextObject(i)) {
            const auto& u = own.units[i];
            if (game::detection::scout(w,u)) {
                if (w.inBounds(u.tileX(),u.tileY()))
                    game::detection::stampSight(w,u.tileX(),u.tileY(),0,[&](std::size_t start,int count) {
                        std::fill_n(seen_.begin()+start,count,1);
                    },true);
                continue;
            }
            if (!u.alive || u.health <= 0 || u.state == game::UnitState::Dead ||
                (u.flags & (game::unit_flags::kGone | game::unit_flags::kCarried | game::unit_flags::kNotDrawn)) ||
                !game::detection::boosted(w, u)) continue;
            const int radius = w.unitSightRadius(u);
            const int x = w.coords().off8(u.blockToX), y = w.coords().off8(u.blockToY);
            if (radius <= 0 || !w.inBounds(x, y)) continue;
            game::detection::stampSight(w, x, y, radius, [&](std::size_t start, int count) {
                std::fill_n(seen_.begin() + start, count, 1);
            });
        }
    }
    bool sees(int x, int y) const {
        return x >= 0 && y >= 0 && x < width_ && y < height_ && seen_[std::size_t(y) * width_ + x];
    }
private:
    int viewer_ = -1, width_ = 0, height_ = 0;
    std::uint32_t tick_ = 0;
    std::vector<std::uint8_t> seen_;
};

// Like FogScope, expose this frame's viewer only while drawing the world.
class SightScope {
public:
    explicit SightScope(const UnitSight* sight) : previous_(current_) { current_ = sight; }
    ~SightScope() { current_ = previous_; }
    SightScope(const SightScope&) = delete;
    SightScope& operator=(const SightScope&) = delete;
    static bool sees(int x, int y) { return !current_ || current_->sees(x, y); }
private:
    const UnitSight* previous_;
    inline static thread_local const UnitSight* current_ = nullptr;
};

// Multiplayer retains its usual visibility rules and house colours.
inline constexpr std::uint32_t kEnemyRed = 0xff2010ffu;  // ABGR8888
inline bool enemyContact(const game::World& w, int viewer, int side) {
    return !w.multiplayer() && side != viewer && w.diplomacy(viewer, side) == 1;
}

inline bool visible(int shroud) { return (shroud & 15) != 1; }

inline bool absent(const game::Unit& u) {
    using namespace game::unit_flags;
    // On a transport the carried bit means it has cargo. Hide the cargo only.
    return u.health<=0 || u.state==game::UnitState::Dead || (u.flags & (kGone|kNotDrawn)) ||
           ((u.flags & kCarried) && !(u.flags & kFlying));
}

inline Mark mark(int shroud, std::uint32_t flags, int behaviour, bool infantry, bool mine, bool tracked=false) {
    // A unit needs the entire shroud byte clear, even if its tile is visible.
    if (shroud != 0 || (!mine && (flags & game::unit_flags::kCloaked))) return Mark::None;
    if (behaviour == game::behaviour::kSandworm) return Mark::Worm;
    if ((flags & game::unit_flags::kFlying) && behaviour != game::behaviour::kOrnithopter &&
        !(tracked && (behaviour==game::behaviour::kCarryall || behaviour==game::behaviour::kFrigate))) return Mark::None;
    return infantry ? Mark::Infantry : Mark::Vehicle;
}

inline bool flash(int lastAttacked, std::uint32_t ticks) {
    return lastAttacked < 3 && ticks % 8 < 4;  // lastAttacked advances every eight ticks
}

enum Edge { West = 1, East = 2, North = 4, South = 8, NW = 16, NE = 32, SW = 64, SE = 128 };

// Darken only the *known* side of the shroud. Even the outermost texels in
// that cell go black, so linear filtering never samples hidden ground.
inline std::uint8_t fog(int x, int y, int n, int edges) {
    if (!edges) return 0;
    const int r = n - x - 1, b = n - y - 1;
    int d = n * n;
    if (edges & West)  d = std::min(d, x * x);
    if (edges & East)  d = std::min(d, r * r);
    if (edges & North) d = std::min(d, y * y);
    if (edges & South) d = std::min(d, b * b);
    if (edges & NW) d = std::min(d, x * x + y * y);
    if (edges & NE) d = std::min(d, r * r + y * y);
    if (edges & SW) d = std::min(d, x * x + b * b);
    if (edges & SE) d = std::min(d, r * r + b * b);
    const float t = std::min(1.0f, std::sqrt(float(d)) / (.87f * n));
    return std::uint8_t(std::round(255 * (1 - t * t * (3 - 2 * t))));
}

}  // namespace d2k::render::radar
