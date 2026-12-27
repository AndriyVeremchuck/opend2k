#pragma once

#include "game/world.hpp"
#include <algorithm>

namespace d2k::game {
inline bool rotatable(const formats::BuildingTemplate& t) {
    using namespace building_behaviour;
    return t.specialBehavior != kWall && t.specialBehavior != kConcrete && t.specialBehavior != kTurret &&
           t.artWidth >= 32 && t.artHeight >= 32 && t.artWidth <= 128 && t.artHeight <= 128 &&
           t.artWidth % 32 == 0 && t.artHeight % 32 == 0 && t.tilesOccupiedAll;
}

// Transform local cells within the original art rectangle, including
// irregular shapes, walkable aprons and exits just outside that rectangle.
inline formats::BuildingTemplate rotateBuilding(formats::BuildingTemplate t, int turns) {
    if (!rotatable(t)) return t;
    for (int n = turns & 3; n; --n) {
        const int h = t.artHeight / 32;
        auto rotateMask = [h](std::uint32_t mask) {
            std::uint32_t out = 0;
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < 4; ++x)
                    if (mask & (1u << (4*y+x))) out |= 1u << (4*x+h-1-y);
            return out;
        };
        t.tilesOccupiedAll = rotateMask(t.tilesOccupiedAll);
        t.tilesOccupiedSolid = rotateMask(t.tilesOccupiedSolid);
        auto turnExit = [h](std::int8_t& x, std::int8_t& y) {
            const auto old = x;
            x = static_cast<std::int8_t>(h - 1 - y);
            y = old;
        };
        turnExit(t.exitPoint1X, t.exitPoint1Y);
        if (t.specialBehavior == 17) {
            // Death Hand launch offset is in pixels from the bottom left.
            const int px = t.exitPoint2X;
            t.exitPoint2X = static_cast<std::int8_t>(-t.exitPoint2Y);
            t.exitPoint2Y = static_cast<std::int8_t>(px - t.artWidth);
        } else turnExit(t.exitPoint2X, t.exitPoint2Y);
        std::swap(t.artWidth, t.artHeight);
    }
    // Original skirt tiles are directional. Their unrotated two rows can
    // overwrite unrelated terrain. Leave concrete and the 3D foundation intact.
    if (turns & 3) t.flags &= ~building_flags::kHasSkirt;
    return t;
}
} // namespace d2k::game
