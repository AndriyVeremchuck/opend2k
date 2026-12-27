#pragma once
#include "game/world.hpp"
#include "formats/map.hpp"
#include "formats/tileatr.hpp"

namespace d2k::game::rim {
// A pre-landscaping save restores its entire grid over the current map.
// Refresh only vacant, unmodified filler sand on a confirmed local rim.
// Never replant harvested spice, remove a foundation or change passability.
inline int refreshSand(World& w, const formats::MapFile& map, const formats::TileAtr& atr, int margin) {
    using namespace cell_flags;
    if (w.multiplayer() || w.width()!=map.width || w.height()!=map.height) return 0;
    constexpr auto pass=kDriveOn|kWalkOn;
    constexpr auto ground=pass|kBuildOn|kSand|(7u<<kTerrainShift);
    int changed=0;
    for (int y=0; y<map.height; ++y) for (int x=0; x<map.width; ++x) {
        if (x>=margin && x<map.width-margin && y>=margin && y<map.height-margin) continue;
        auto& c=w.cell(x,y);
        if (!((c.tile>=48 && c.tile<=52) || (c.tile>=68 && c.tile<=72))) continue;
        if (c.damage || c.buildingIndex!=-1 || c.buildingSide!=-1 || c.flags!=(pass|kSand)) continue;
        const auto& next=map.at(x,y);
        const auto flags=atr.flagsFor(next.tile);
        if (next.special || (flags&pass)!=pass || (flags&~ground) || flags==c.flags) continue;
        c.tile=next.tile;
        c.flags=flags;
        ++changed;
    }
    return changed;
}

// Exclude the previous generator’s harvestable cells by default. RIM1 in
// the next save prevents reseeding after the player mines this extension.
inline int restoreExtension(World& w, const formats::MapFile& map, const std::vector<int>& indices, int margin) {
    using namespace cell_flags;
    if (w.multiplayer() || w.width()!=map.width || w.height()!=map.height) return 0;
    int count = 0;
    constexpr auto sand = kDriveOn | kWalkOn | kSand;
    auto place = [&](int index) {
        auto& c = w.cell(index%map.width,index/map.width);
        if (c.damage || c.buildingIndex!=-1 || c.buildingSide!=-1 || c.flags!=sand) return;
        c.flags |= 2u << kSpiceShift; // same thin layer as spawnMapObjects
        ++count;
    };
    // The earliest +5 saves had no rim spice at all. The filler RNG can
    // produce tiles 52 and 72, while a depleted spice cell never does
    // (economy.cpp kSandTiles). Require positive evidence of an old
    // unseeded rim AND absence of previous fields before filling gaps.
    std::vector<bool> added(map.cells.size());
    for (int index : indices)
        if (index >= 0 && std::size_t(index)<map.cells.size()) added[index]=true;
    std::vector<int> prior;
    bool filler=false, seeded=false;
    for (int y=0;y<map.height;++y) for (int x=0;x<map.width;++x) {
        if (x>=margin && y>=margin && x<map.width-margin && y<map.height-margin) continue;
        const int j=y*map.width+x;
        if (map.cells[j].special!=1) continue;
        if (added[j]) { place(j); continue; }
        const auto& c=w.cell(x,y);
        seeded |= c.spice()!=0;
        filler |= (c.tile==52 || c.tile==72) && c.flags==sand;
        prior.push_back(j);
    }
    if (filler && !seeded) for (int j : prior) place(j);
    if (count) w.updateSpiceInRegion(0,0,map.width,map.height);
    return count;
}
} // namespace d2k::game::rim
