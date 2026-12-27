#pragma once

#include "game/fog.hpp"
#include "game/savegame.hpp"

namespace d2k::game {

// Pause-menu callbacks can run inside Session::renderFrame's FogView.
// Serialize real unit flags and building records, then finish drawing the
// frame with the same viewer's visibility. Autosaves normally run outside it.
inline std::vector<std::uint8_t> writeBattleSave(const SaveMeta& meta, World& world, FogOfWar& fog) {
    if (!fog.applied()) return writeSaveFile(meta,world);
    fog.restore(world);
    auto bytes = writeSaveFile(meta,world);
    fog.apply(world);
    return bytes;
}

// Prior pause-menu saves can contain a permanent copy of the render-only
// fog mask. Real concealment (stealth, cloak, shroud) is handled separately.
// Do not unhide a worm, a missile waiting for launch or a destroyed unit.
inline int repairSavedFog(World& w) {
    if (w.multiplayer()) return 0;
    int fixed = 0;
    for (int s=0;s<8;++s) {
        if (s==w.mySide() || !w.diplomacy(s,w.mySide())) continue;
        auto& side=w.sides()[s];
        for (int i=side.firstUnit;i!=-1;i=side.nextObject(i)) {
            Unit& u=side.units[i];
            if (!u.alive || u.health<=0 || u.state==UnitState::Dead || !(u.flags & unit_flags::kNotDrawn) ||
                (u.flags & (unit_flags::kGone|unit_flags::kDeathHand))) continue;
            const auto behavior=w.unitTemplate(u).specialBehavior;
            if (behavior==behaviour::kSandworm || behavior==behaviour::kDeathHand) continue;
            u.flags &= ~unit_flags::kNotDrawn;
            ++fixed;
        }
    }
    return fixed;
}

} // namespace d2k::game
