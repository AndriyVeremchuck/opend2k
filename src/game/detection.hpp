#pragma once
#include "game/world.hpp"

#include <algorithm>
#include <array>

namespace d2k::game::detection {

inline bool boosted(const World& w, const Unit& u) {
    if (w.multiplayer() || u.side != w.mySide()) return false;
    switch (w.unitTemplate(u).specialBehavior) {
    case behaviour::kDeathHand: case behaviour::kSandworm: case behaviour::kBird: return false;
    default: return true;
    }
}

// Use the aircraft's actual position. Its reserved block can be a distant
// drop point. A carried ground unit never grants a second sight circle.
inline constexpr int scoutRadius = 5;
inline bool scout(const World& w, const Unit& u) {
    using namespace unit_flags;
    if (w.multiplayer() || u.side != w.mySide() || !u.alive || u.health <= 0 ||
        u.state == UnitState::Dead || (u.flags & (kGone | kNotDrawn)) ||
        ((u.flags & kCarried) && !(u.flags & kFlying))) return false;
    const int b = w.unitTemplate(u).specialBehavior;
    return b == behaviour::kHarvester || b == behaviour::kCarryall ||
           b == behaviour::kFrigate || b == behaviour::kOrnithopter ||
           ((u.flags & kFlying) && boosted(w,u));
}

// CIRCLES.BIN stops at 7. Use half-tile precision and the same row spans
// for both permanent exploration and live fog. Test tile centres only.
inline constexpr int maxDiameter = 21;
inline constexpr auto spans = [] {
    std::array<std::array<int, maxDiameter / 2 + 1>, maxDiameter + 1> rows{};
    for (int d = 1; d <= maxDiameter; ++d)
        for (int y = 0; y <= d / 2; ++y)
            for (int x = 0; 4 * (x*x + y*y) <= d*d; ++x) rows[d][y] = x;
    return rows;
}();

template<class Stamp>
inline int stampSight(const World& w, int x, int y, int base, Stamp stamp, bool scouting = false) {
    const int diameter = scouting ? 2 * scoutRadius : 3 * std::clamp(base, 0, 7);
    const int radius = diameter / 2;
    for (int dy = -radius; dy <= radius; ++dy) {
        if (y + dy < 0 || y + dy >= w.height()) continue;
        const int half = spans[diameter][dy < 0 ? -dy : dy];
        const int lo = std::max(0, x - half), hi = std::min(w.width(), x + half + 1);
        if (lo < hi) stamp(std::size_t(y + dy) * w.width() + lo, hi - lo);
    }
    return radius;
}

// Keep a 5x5 square around each occupied tile. The template already
// includes rotation. All active columns overlap within a 4x4 footprint.
template<class Stamp>
inline void stampBase(const World& w, const Building& b, Stamp stamp) {
    if (w.multiplayer() || b.side != w.mySide() || !b.alive || b.health <= 0 || b.state == 17) return;
    const auto& t = w.buildingTemplate(b);
    if (t.specialBehavior == building_behaviour::kConcrete) return;
    unsigned mask = t.tilesOccupiedAll ? t.tilesOccupiedAll : (t.tilesOccupiedSolid ? t.tilesOccupiedSolid : 1);
    for (int dy = -2; dy <= 5; ++dy) {
        const int y = int(b.tileY) + dy;
        if (y < 0 || y >= w.height()) continue;
        unsigned cols = 0;
        for (int r = std::max(0, dy - 2); r <= std::min(3, dy + 2); ++r)
            cols |= (mask >> (4 * r)) & 15;
        if (!cols) continue;
        int left = 0, right = 3;
        while (!(cols & (1u << left))) ++left;
        while (!(cols & (1u << right))) --right;
        const int lo = std::max(0, int(b.tileX) + left - 2);
        const int hi = std::min(w.width(), int(b.tileX) + right + 3);
        if (lo < hi) stamp(y, lo, hi);
    }
}

inline void exploreBase(World& w, const Building& b) {
    stampBase(w, b, [&](int y, int lo, int hi) {
        for (int x = lo; x < hi; ++x)
            if (w.cell(x, y).shroud) w.revealCircle(x, y, 0); // refresh neighbouring edge sprites too
    });
}

inline std::uint32_t searchRange(const World& w, const Unit& u, std::uint32_t pixels) {
    // The search spiral uses an 8-bit leg counter. Preserve unusually
    // large custom ranges rather than pushing them past that limit.
    if (!boosted(w, u) || pixels >= 4032) return pixels;
    return std::min(4032u, pixels + (pixels + 1) / 2);
}

inline constexpr int maxGuardTiles = 9;
inline int guardTiles(const World& w, const Unit& u) {
    return boosted(w, u) ? maxGuardTiles : 6;
}

} // namespace d2k::game::detection
