#pragma once
#include "game/world.hpp"
#include <algorithm>

namespace d2k::game {
// Local ground works bypass the yard. A prepaid segment or slab from
// an older save still follows the normal queue path.
inline bool directPlacement(const World& w, int side, int type) {
    if (w.multiplayer() || side < 0 || side >= kMaxSides || side != w.mySide() ||
        type < 0 || type >= formats::kMaxBuildingTypes) return false;
    const auto behaviour = w.rules().templates->bin.buildings[type].specialBehavior;
    if (behaviour != building_behaviour::kConcrete && behaviour != building_behaviour::kWall) return false;
    const auto& s = w.sides()[side];
    return s.buildingQueue.type != type &&
           std::find(s.buildingIcons.begin(), s.buildingIcons.end(), type) != s.buildingIcons.end();
}
inline bool canAffordPlacement(const World& w, int side, int type) {
    const auto& s = w.sides()[side];
    return std::int64_t(s.cash) + s.cashDrip + s.spice + s.spiceDrip - w.reservedCredits(side) >= w.buildingCost(type, 0, side);
}
} // namespace d2k::game
