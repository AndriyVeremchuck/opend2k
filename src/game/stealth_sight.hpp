#pragma once
#include "game/detection.hpp"

namespace d2k::game::detection {

// lastFired advances every eight ticks. Keep contact through a long reload
// and two acquisition checks, including the tick when the gun can fire again.
// New units also spawn with a reload, but have never fired (0xff).
inline bool firingWindow(const World& w, const Unit& u) {
    if (u.lastFired == 0xff) return false;
    return u.lastFired < 6 || u.reloadDelay ||
           u.lastFired <= (w.unitTemplate(u).primaryWeaponLongDelay >> 3) + 2;
}

// Local battles only. The live fog must use the same footprint as combat,
// but only share detections made by the viewer or its allies.
inline bool nearDetector(const World& w, int x, int y, int side, int viewer = -1) {
    using namespace cell_flags;
    constexpr int r = 2;
    for (int dy = -r; dy <= r; ++dy)
        for (int dx = -r; dx <= r; ++dx) {
            const int cx = x + dx, cy = y + dy;
            if (dx*dx + dy*dy > r*r || !w.inBounds(cx, cy)) continue;
            const auto f = w.cell(cx, cy).flags;
            const int owner = f & kOwnerMask;
            if (owner == side || w.diplomacy(owner, side) != 1) continue;
            if (viewer >= 0 && owner != viewer && w.diplomacy(owner, viewer) != 0) continue;
            if (f & (kInfantryMask | kVehicle)) return true;
            if (f & (kBuilding | kWall)) {
                int bs = 0, bi = 0;
                const Building* b = w.buildingAt(cx, cy, bs, bi);
                if (b && b->alive && b->health > 0 && b->state != 17 && w.buildingTemplate(*b).primaryWeapon >= 0)
                    return true;
            }
        }
    const int me=w.mySide();
    if (!w.multiplayer() && (viewer<0 || viewer==me) && w.diplomacy(me,side)==1) {
        const auto& own=w.sides()[me];
        for (int i=own.firstUnit;i>=0;i=own.nextObject(i)) {
            const auto& u=own.units[i];
            if (!scout(w,u) || !w.inBounds(u.tileX(),u.tileY())) continue;
            const int dx=x-u.tileX(), dy=y-u.tileY();
            if (dx*dx+dy*dy <= scoutRadius*scoutRadius) return true;
        }
    }
    return false;
}

} // namespace d2k::game::detection
