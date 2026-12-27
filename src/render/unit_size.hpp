#pragma once
#include "game/world.hpp"
#include <algorithm>
#include <cmath>

namespace d2k::render {
inline constexpr float unitSize = 0.70f;
inline constexpr float buildingSize = 0.80f;
inline constexpr float buildingSizeFor(int behavior) {
    return behavior==game::building_behaviour::kWall || behavior==game::building_behaviour::kConcrete ? 1.f : buildingSize;
}
inline float unitSizeFor(int behavior) {
    return behavior == game::behaviour::kDeathHand || behavior == game::behaviour::kSandworm ||
           behavior == game::behaviour::kBird ? 1.f : unitSize;
}

// Simulation keeps ownership of the source tile until touchdown. Fly the
// visual along the same arc in every view and converge on its planned drop.
inline float stormPosition(const game::World& w, const game::Unit& u, float& x, float& y) {
    const auto& storm = w.tornado();
    if (!storm.lift || u.posZ <= 0 || (u.flags & game::unit_flags::kExcluded)) return 0;
    using T = game::Tornado;
    const float t = float(storm.lift) / T::duration;
    const float angle = 6.2831853f*t*t*(3-2*t);
    const float c = std::cos(angle), s = std::sin(angle);
    const float dx = x - storm.x, dy = y - storm.y;
    const float r = 1.f - .68f*t*(1.f-t);
    x = storm.x + (dx*c - dy*s)*r;
    y = storm.y + (dx*s + dy*c)*r;
    for (std::size_t i=0; i<storm.landing.size(); ++i) {
        const auto& a = storm.caught[i];
        const auto& p = storm.landing[i];
        if (a[0]!=u.side || a[1]!=u.index || a[2]!=u.type || p[0]<0) continue;
        const float f = float(storm.lift-T::descent)/(T::duration-T::descent);
        const float blend = f*f*(3.f-2.f*f);
        x += (p[0]*32+16-x)*blend;
        y += (p[1]*32+(w.unitTemplate(u).isInfantry?21:16)-y)*blend;
        break;
    }
    return angle;
}
} // namespace d2k::render
