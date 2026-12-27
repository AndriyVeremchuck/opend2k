#include "game/specialists.hpp"
#pragma once
#include "game/mortar.hpp"
#include "formats/mission_ini.hpp"

namespace d2k::game {

// Original campaign branches share a mission number, not a menu index.
// E6V1..E9V1 also use this scheme but have no MissionNumber in their INI.
inline bool enableCampaignTech(formats::Templates& templates, const std::string& stem) {
    const bool emperor = stem.size() == 4 && (stem[0] == 'E' || stem[0] == 'e') &&
                         (stem[2] == 'V' || stem[2] == 'v') && stem[3] == '1';
    if ((!emperor && formats::originalCampaignHouse(stem) < 0) || stem[1] < '6' || stem[1] > '9')
        return false;

    // Mission six has tech 5. Change only these two requirements on the
    // per-mission copy. Keep the yard upgrade cost, build time and 3x3 slab prerequisite.
    auto& t = templates.bin;
    constexpr int tech = 5;
    int yard = -1;
    for (int i = 0; i < t.buildingCount; ++i) {
        auto& b = t.buildings[i];
        // Stock campaign data only. Group 18 has no upgrades in Templates.bin.
        if (b.buildingGroup == 18 && templates.buildingName(i).find("RESEARCH CENTRE") != std::string::npos) {
            b.techLevelUpgrade[0] = 6;
            b.costUpgrade[0] = 500;
            b.buildSpeedUpgrade[0] = 32;
            b.techLevelUpgrade[1] = 6;
            b.costUpgrade[1] = 650;
            b.buildSpeedUpgrade[1] = 24;
        }
        if (b.specialBehavior != building_behaviour::kConstructionYard) continue;
        yard = b.buildingGroup;
        if (b.techLevelUpgrade[0] > tech) b.techLevelUpgrade[0] = tech;
    }
    for (int i = 0; i < t.unitCount; ++i) {
        auto& u = t.units[i];
        if (u.specialBehavior != behaviour::kThumper) continue;
        if (yard < 0) continue;
        mortar::equip(t,u);
        u.prereq2BuildingGroup = yard; // keep the barracks as the producer
        u.multiplayerOnly = 0;
        if (u.techLevel > tech) u.techLevel = tech;
        u.prereq1UpgradesNeeded = 0;  // regular barracks, all houses
    }
    // Use the internal names, independent of player house and UI language.
    if (stem[1] >= '7') specialists::install(templates);
    templates.hostileVehicles.assign(t.units, t.units + formats::kMaxUnitTypes);
    for (int i = 0; i < t.unitCount; ++i) {
        auto& unit = templates.hostileVehicles[i];
        const auto name = templates.unitName(i);
        const bool light = name == "TRIKE" || name == "RAIDER" || name == "STEALTH RAIDER" || name == "QUAD";
        const bool heavy = name == "ATREIDES COMBAT TANK" || name == "HARKONNEN COMBAT TANK" ||
                           name == "ORDOS COMBAT TANK" || name == "MISSILE TANK" || name == "DEVIATOR" ||
                           name == "SIEGE TANK" || name == "SONIC TANK" || name == "DEVASTATOR TANK";
        const bool infantry = name == "LIGHT INF" || name == "TROOPER";
        if (light || heavy || infantry) {
            const int percent = infantry ? 115 : light ? 120 : 140;
            unit.hitPoints = (std::uint64_t(unit.hitPoints) * percent + 50) / 100;
        }
    }
    return true;
}
}  // namespace d2k::game
