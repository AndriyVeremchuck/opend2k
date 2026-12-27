#pragma once
#include "game/world.hpp"
#include <algorithm>
#include <cstring>

namespace d2k::game::mortar {
inline constexpr char name[] = "THUMPER MORTAR";
inline bool shell(const formats::TemplatesBin& t, int weapon) {
    return weapon >= 0 && weapon < t.weaponCount &&
           std::memcmp(t.weaponNames[weapon],name,sizeof name)==0;
}
inline bool armed(const formats::TemplatesBin& t, const formats::UnitTemplate& u) {
    return u.specialBehavior == behaviour::kThumper && shell(t,u.primaryWeapon);
}

// Reuse the grenade's art, explosive warhead and ballistic arc, but never
// edit the grenadier's weapon or renumber an existing projectile in a save.
inline void equip(formats::TemplatesBin& t, formats::UnitTemplate& u) {
    if (armed(t,u) || t.weaponCount >= formats::kMaxWeapons) return;
    for (int i=0; i<t.weaponCount; ++i) {
        if (std::memcmp(t.weaponNames[i],"GRENADE",sizeof "GRENADE") != 0) continue;
        const int id = t.weaponCount++;
        std::memcpy(t.weaponNames[id],name,sizeof name);
        auto& w = t.weapons[id];
        w = t.weapons[i];
        // The simulation indexes frame counts by weapon, the renderer by art.
        t.projectileArtDirections[id] = std::max(1, int(t.projectileArtDirections[i]));
        w.damage = 115;
        // Ground combat units only. MTANK PRI (anti-air capable, also ground)
        // is the stock leader at 192 px. Honour custom mission templates.
        w.range = 0;
        for (int j = 0; j < t.unitCount; ++j) {
            const auto& other = t.units[j];
            const int beh = other.specialBehavior;
            if (beh == behaviour::kThumper || beh == behaviour::kOrnithopter ||
                beh == behaviour::kDeathHand || beh == behaviour::kSandworm ||
                beh == behaviour::kBird || beh == behaviour::kFrigate ||
                beh == behaviour::kCarryall || beh == behaviour::kSardaukarDrop) continue;
            for (int gun : {int(other.primaryWeapon), int(other.secondaryWeapon)})
                if (gun >= 0 && gun < id) w.range = std::max(w.range, t.weapons[gun].range);
        }
        if (!w.range) w.range = t.weapons[i].range;
        w.projectileSpeed = 4 << 16;
        w.antiAircraft = 0;
        u.primaryWeapon = static_cast<std::int8_t>(id);
        u.primaryWeaponLongDelay = 160; // 112 / 0.70
        u.hitPoints = 850;
        u.sightRadius = 4;
        u.speed = 53248;           // between a rifleman and a trooper
        return;
    }
}
} // namespace d2k::game::mortar
