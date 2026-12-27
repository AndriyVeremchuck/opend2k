#pragma once
#include "game/world.hpp"

namespace d2k::game {
inline bool localTraining(const World& w, int side) {
    return !w.multiplayer() && !w.skirmish && side >= 0 && side < kMaxSides && side == w.mySide() &&
           w.rules().templates->bin.unitCount >= 30 && w.rules().templates->bin.buildingCount > 16;
}

// A captured foreign barracks in the local campaign runs its own training
// line. Shared home factories, AI and network rules retain their layout.
inline bool trophyBarracks(const World& w, int side, int id) {
    if (!localTraining(w, side) || !w.productionBuilding(side, id)) return false;
    const auto& s = w.sides()[side];
    const auto& b = s.buildings[id];
    if (!(b.flags & 0x02000000u) || b.health <= 0) return false;
    const auto& t = w.rules().templates->bin;
    const auto& bt = t.buildings[b.type];
    return !(bt.ownerHouse & (1u << (s.house & 7))) &&
           (bt.buildingGroup == t.groupIds[group_ids::kBarracksQueue] ||
            bt.buildingGroup == t.groupIds[group_ids::kWorQueue]);
}

inline bool privateLine(const World& w, int side, int id) {
    return w.factoryQueues() || trophyBarracks(w, side, id);
}

// Stock infantry only. Palace powers, mod templates and the house's own
// research stay on their normal unlock paths.
inline bool trophyRecruit(const World& w, int side, int type, int id) {
    if ((type != 27 && type != 29) || !trophyBarracks(w, side, id) || w.noMpOnlyUnits()) return false;
    const auto& t = *w.rules().templates;
    const int b = w.sides()[side].buildings[id].type;
    return type == 29 ? b == 14 && t.unitName(type) == "MP SARDAUKAR" && t.buildingName(b) == "HARKONNEN BARRACKS"
                      : b == 13 && t.unitName(type) == "GRENADIER" && t.buildingName(b) == "ATREIDES BARRACKS";
}

inline int trophyTrainer(const World& w, int side, int type) {
    if ((type != 27 && type != 29) || !localTraining(w, side)) return kNoIndex;
    const auto& s = w.sides()[side];
    if (w.rules().templates->bin.units[type].ownerHouse & (1u << (s.house & 7))) return kNoIndex;
    for (int i = s.firstBuilding; i != -1; i = s.nextObject(i))
        if (trophyRecruit(w, side, type, i)) return i;
    return kNoIndex;
}
}  // namespace d2k::game
