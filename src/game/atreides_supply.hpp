#pragma once
#include "game/world.hpp"
#include <initializer_list>
#include <string_view>

namespace d2k::game {
// Stock A8 starts with ten heavy vehicles, two scouts and a single MCV.
// Mirror the combat column, replacing the two extra scouts with front-line
// tanks (+20% heavy vehicles in the new column). Only called on world creation.
// Loading a save replaces the whole world, including credits and unit lists.
inline int reinforceAtreidesEight(World& w, std::string_view map) {
    if ((map != "A8V1.MAP" && map != "a8v1.map") || w.multiplayer() || w.skirmish ||
        w.mySide() != 0 || w.sides()[0].house != 0 || w.gameEndState() != GameEnd::None)
        return -1;
    auto& side = w.sides()[0];
    const auto& templates = *w.rules().templates;
    int column[12], count = 0, tank = -1, mcv = -1;
    for (int i = side.firstUnit; i >= 0; i = side.nextObject(i)) {
        const auto name = templates.unitName(side.units[i].type);
        if (name == "MCV") mcv = i;
        if (name == "ATREIDES COMBAT TANK") tank = i;
        if (name != "ATREIDES COMBAT TANK" && name != "MISSILE TANK" && name != "SIEGE TANK" &&
            name != "SONIC TANK" && name != "TRIKE" && name != "QUAD") continue;
        if (count == 12) return -1; // already reinforced or a different scenario
        column[count++] = i;
    }
    if (count != 12 || tank < 0 || mcv < 0) return -1;

    const int mx = side.units[mcv].blockToX, my = side.units[mcv].blockToY;
    int added = 0;
    for (int i : column) {
        const auto& anchor = side.units[i];
        const auto name = templates.unitName(anchor.type);
        const auto& model = side.units[name == "TRIKE" || name == "QUAD" ? tank : i];
        // Keep deployment space around the MCV. Prefer the exposed west/south
        // edges of the column and leave a gap between neighbouring vehicles.
        bool placed = false;
        for (int r = 2; r <= 6 && !placed; ++r)
            for (int dx = -r; dx <= r && !placed; ++dx)
                for (int dy = r; dy >= -r; --dy) {
                    if (dx != -r && dx != r && dy != -r && dy != r) continue;
                    const int x = anchor.blockToX + dx, y = anchor.blockToY + dy;
                    if (x >= mx-2 && x <= mx+2 && y >= my-2 && y <= my+2) continue;
                    if (!w.inBounds(x,y) || (w.cell(x,y).flags & cell_flags::kOccupied) ||
                        !w.canUnitUseSquare(x,y,model,0,0)) continue;
                    if (w.addUnit(0,model.type,x,y,x,y) < 0) return added;
                    ++added;
                    placed = true;
                    break;
                }
    }
    // A8 already has a rifleman and a trooper. Add two line squads and
    // two support teams on empty walkable tiles outside the MCV footprint.
    const auto& bin = templates.bin;
    auto infantry = [&](std::string_view name) {
        for (int i = 0; i < bin.unitCount; ++i)
            if (bin.units[i].isInfantry && name == bin.unitNames[i]) return i;
        return -1;
    };
    const int rifle = infantry("LIGHT INF"), rocket = infantry("TROOPER");
    const int mortar = infantry("THUMPER"), engineer = infantry("ENGINEER");
    if (rifle < 0 || rocket < 0 || mortar < 0 || engineer < 0) return added;
    auto team = [&](int dx, int dy, std::initializer_list<int> types) {
        // addUnit assigns distinct infantry slots on the same tile (max five).
        for (int r = 0; r <= 3; ++r)
            for (int x = mx+dx-r; x <= mx+dx+r; ++x)
                for (int y = my+dy-r; y <= my+dy+r; ++y) {
                    if (!w.inBounds(x,y) || (x >= mx-2 && x <= mx+2 && y >= my-2 && y <= my+2)) continue;
                    const auto flags = w.cell(x,y).flags;
                    if (!(flags & cell_flags::kWalkOn) || (flags & cell_flags::kOccupied)) continue;
                    for (int type : types)
                        if (w.addUnit(0,type,x,y,x,y) < 0) return;
                    return;
                }
    };
    team(-6, 1, {rifle, rifle, rocket, rocket, rocket});
    team(-3, 4, {rifle, rifle, rocket, rocket, rocket});
    team(-4, 0, {mortar, mortar, mortar, mortar});
    team( 3, 1, {engineer, engineer, rifle, rocket});
    return added;
}

// Restore the supply timer on old saves without changing balances.
inline bool supplyAtreidesSeven(World& w, std::string_view map) {
    // Keep A7S1 as the saved wave type for the whole late campaign. This
    // switch never pays credits or resets the clock of an existing save.
    if (map.size() != 8) return false;
    char upper[8];
    for (int i = 0; i < 8; ++i)
        upper[i] = map[i] >= 'a' && map[i] <= 'z' ? char(map[i] - 'a' + 'A') : map[i];
    const std::string_view name(upper, 8);
    const bool late = name == "A6V1.MAP" || name == "A6V2.MAP" || name == "A7V1.MAP" ||
                      name == "A8V1.MAP" || name == "A9V1.MAP" || name == "A9V2.MAP";
    return late && w.mySide() == 0 && w.sides()[0].house == 0 &&
           w.gameEndState() == GameEnd::None && w.enableAtreidesSupply(true);
}

// One extra refinery beside the original A5 plant. The cumulative build
// count survives saves, selling and destruction. Never replace a lost base.
inline int supplyAtreidesFive(World& w, std::string_view map) {
    if ((map != "A5V1.MAP" && map != "a5v1.map") || w.multiplayer() || w.skirmish ||
        w.mySide() != 0 || w.sides()[0].house != 0 || w.gameEndState() != GameEnd::None) return -1;
    const auto& s = w.sides()[0];
    const int pad = w.width() == 74 && w.height() == 74 ? 5 : 0;
    if (w.width() != 64 + pad * 2 || w.height() != w.width()) return -1;
    if (s.firstBuilding < 0 || !w.enableAtreidesSupply()) return -1;
    int refinery = -1;
    for (int i=s.firstBuilding; i>=0; i=s.nextObject(i)) {
        const auto& b=s.buildings[i];
        if (b.tileX!=52+pad || b.tileY!=55+pad || b.health<=0 || b.state==17 ||
            (b.flags & (building_flags::kSelling | building_flags::kSold)) ||
            w.buildingTemplate(b).specialBehavior!=building_behaviour::kRefinery ||
            s.buildingsBuiltPerType[b.type]!=1) continue;
        // Keep an access lane. canPlaceBuilding can allow infantry to move
        // during normal construction, but a grant must never displace them.
        for (int dx : {5,6,4,7,8,9}) {
            const int x=b.tileX+dx, y=b.tileY;
            if (!w.canPlaceBuilding(0,b.type,x,y)) continue;
            bool free=true;
            for (int k=0;k<16;++k)
                if ((w.buildingTemplate(b).tilesOccupiedAll & (1u<<k)) &&
                    (w.cell(x+k%4,y+k/4).flags & cell_flags::kOccupied)) free=false;
            if (free && (refinery=w.addBuilding(0,b.type,x,y,true))>=0) break;
        }
        break;
    }
    const auto& bin = w.rules().templates->bin;
    auto place = [&](std::string_view name, int cx, int cy) {
        int type = 0;
        while (type < bin.buildingCount && name != bin.buildingNames[type]) ++type;
        if (type == bin.buildingCount) return;
        for (int r=0; r<=8; ++r) for (int dy=-r; dy<=r; ++dy) for (int dx=-r; dx<=r; ++dx) {
            if (dx>-r && dx<r && dy>-r && dy<r) continue;
            int x=cx+pad+dx, y=cy+pad+dy;
            if (x<46+pad || y<48+pad || x>61+pad || y>59+pad || !w.canPlaceBuilding(0,type,x,y)) continue;
            bool free=true;
            for (int k=0; k<16; ++k)
                if ((bin.buildings[type].tilesOccupiedAll & (1u<<k)) &&
                    (w.cell(x+k%4,y+k/4).flags & cell_flags::kOccupied)) free=false;
            if (free && w.addBuilding(0,type,x,y,true)>=0) return;
        }
    };
    place("ATREIDES OUTPOST",54,49);
    place("ATREIDES WIND TRAP",60,55);
    place("ATREIDES WIND TRAP",60,58);
    return refinery;
}
}
