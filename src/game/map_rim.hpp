#pragma once
#include "game/rim_terrain.hpp"
#include "formats/map.hpp"
#include "formats/mis.hpp"
#include "formats/tileatr.hpp"
#include "game/map_policy.hpp"
#include "game/world.hpp"
#include "game/scenario.hpp"
#include <algorithm>

namespace d2k::game::rim {
constexpr int border = 5;

// Preserve sentinels and variable references. Absolute tile positions move,
// while radii, block sizes, screen offsets and object ids stay unchanged.
inline void shift(std::uint8_t& v) {
    if (v <= 255-border) v=std::uint8_t(v+border);
}
inline void filter(std::uint8_t* p) {
    const auto flags=p[4];
    if (!(flags & 1)) return;
    const int n=(flags & 12) ? 2 : 4; // circles use maxX for the radius
    for (int i=0;i<n;++i) if (!(flags & (16<<i))) shift(p[i]);
}
inline void mission(formats::MisFile& m) {
    for (auto& ai:m.aiSegments) {
        // AI defence rectangles (game/ai.cpp). The automatic base
        // rectangle is appended later from actual building positions.
        for (int a=0;a<ai[0x1d51] && 0x1d54+20*a+3<int(ai.size());++a)
            for (int i=0;i<4;++i) shift(ai[0x1d54+20*a+i]);
    }
    for (auto& e:m.events) {
        if (e[13]==0 || e[13]==1 || e[13]==14 || e[13]==18) {
            shift(e[0]); shift(e[4]);
        }
    }
    for (auto& c:m.conditions) if (c[25]==7) {
        if (!(c[13]|c[14]|c[15])) shift(c[12]);
        if (!(c[17]|c[18]|c[19])) shift(c[16]);
    }
    for (auto& c:m.extConditions) {
        const int type=c[25];
        if (type>=14 && type<=17) filter(c.data());
        if (type==7 || type==18 || type==19) {
            if (!(c[14]&1)) shift(c[12]);
            if (!(c[14]&2)) shift(c[16]);
        }
    }
    for (auto& e:m.extEvents) {
        const int type=e[13];
        auto point=[&](int n) {
            if (!(e[31] & (1<<(2*n)))) shift(e[n]);
            if (!(e[31] & (2<<(2*n)))) shift(e[n+4]);
        };
        // Event IDs and position filter offsets from mission_ext.cpp.
        switch(type) {
        case 0: case 1: case 5: case 14: case 18: case 22: case 23: case 24:
        case 26: case 27: case 29: case 32: case 34: case 35: case 57:
        case 80: case 86: case 99: case 108: point(0); break;
        case 25: point(0); point(1); break; // projectile source and destination
        case 28: point(0); if (!(e[8]|e[9]|e[10]|e[11])) point(1); break;
        case 31: if (!e[18]) point(0); break; // viewport in tiles
        }
        // Keep in sync with ExtEventRunner::executeEvent. Orders may
        // select the target via a spatial filter, not a coordinate pair.
        // Spice/damage counts also iterate filtered tiles. Object indices
        // and variable references must keep their original values.
        const bool spatial=(type>=50 && type<=79) || (type>=81 && type<=85) ||
            (type>=90 && type<=92) || type==94 || type==95 ||
            (type>=130 && type<=135) || type==137 || type==138 ||
            (type>=246 && type<=251);
        if (!(e[46]&8) && spatial) filter(e.data()+48);
    }
}

inline bool expand(formats::MapFile& map,formats::MisFile& mis,const formats::TileAtr& atr,
                   const MapLimits& limits,int savedW=0,int savedH=0) {
    const int width=map.width+2*border, height=map.height+2*border;
    if ((savedW || savedH) && (savedW!=width || savedH!=height)) return false;
    if (width>kByteMapMax || height>kByteMapMax || mapRefusal(width,height,limits)!=MapRefusal::None) return false;
    // Use the map generator's plain sand vocabulary, filtered through the
    // actual terrain attributes. No duplicate spice, start points or objects.
    constexpr auto pass=cell_flags::kWalkOn|cell_flags::kDriveOn;
    std::vector<std::uint16_t> sand;
    for (int t:{48,49,50,51,52,68,69,70,71,72})
        if ((atr.flags[t] & (pass|cell_flags::kSand))==(pass|cell_flags::kSand)) sand.push_back(t);
    if (sand.empty()) {
        for (auto cell:map.cells)
            if ((atr.flagsFor(cell.tile)&pass)==pass) { sand.push_back(cell.tile&0xfff); break; }
    }
    if (sand.empty()) return false;
    std::vector<formats::MapCell> out(std::size_t(width)*height);
    std::uint32_t hash=unsigned(width*65536+height);
    for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
        auto& dst=out[std::size_t(y)*width+x];
        const int sx=x-border,sy=y-border;
        if (sx>=0 && sx<map.width && sy>=0 && sy<map.height) dst=map.at(sx,sy);
        else {
            hash=1664525u*hash+1013904223u;
            dst={sand[(hash>>8)%sand.size()],0};
        }
    }
    map.cells.swap(out);
    map.width=width; map.height=height;
    mission(mis);
    return true;
}
// Close the backs of edge bases and continue natural barriers across the
// new strip. Only write outside the original grid. Use complete sand-cliff
// pieces (mapgen/tileset_data.inc, groups C and D), never invisible blockers.
inline void closeFlanks(formats::MapFile& map, const formats::TileAtr& atr,
                        const Scenario& scenario, std::string_view tileset={},
                        std::vector<int>* extraSpice=nullptr, const formats::Templates* templates=nullptr) {
    if (extraSpice) extraSpice->clear();
    constexpr int hPieces[]={122,134,136}, vPieces[]={91,93,168};
    const int w=map.width,h=map.height;
    const auto pass=cell_flags::kWalkOn|cell_flags::kDriveOn;
    auto blocked=[&](int t){return !(atr.flagsFor(t)&pass);};
    auto piece=[&](int x,int y,bool vertical){
        const int* tiles=vertical?vPieces:hPieces;
        for (int k=0;k<3;++k) {
            int t=tiles[(x*7+y*13+k)%3];
            if (!(blocked(t)&&blocked(t+1)&&blocked(t+20)&&blocked(t+21))) continue;
            for(int j=0;j<2;++j) for(int i=0;i<2;++i)
                map.cells[(y+j)*w+x+i]={std::uint16_t(t+20*j+i),0};
            return;
        }
    };
    for(bool alongY:{false,true}) for(bool far:{false,true}) {
        const int n=(alongY?h:w)-2*border, depth=(alongY?w:h)-2*border;
        std::vector<bool> back(n);
        for(const auto& o:scenario.objects) {
            if(o.kind!=ObjectKind::Building && o.kind!=ObjectKind::PlayerStart) continue;
            const int pos=(alongY?o.y:o.x)-border, d=(alongY?o.x:o.y)-border;
            // Allow for a four-tile footprint anchored at its top left.
            if((far ? depth-1-d-3 : d)>border) continue;
            for(int i=std::max(0,pos-3);i<=std::min(n-1,pos+6);++i)back[i]=true;
        }
        auto stamp=[&](int i,int offset,bool vertical) {
            int u=border+i, v=far?border+depth+offset:border-2-offset;
            piece(alongY?v:u,alongY?u:v,vertical);
        };
        for(int i=0;i<n;) {
            if(!back[i]) {++i;continue;}
            int first=i;
            while(i<n && back[i]) ++i;
            for(int k=first;k<i;k+=2) stamp(k,0,alongY);
            // One spur per protected stretch interrupts the outer flanking lane.
            for(int d:{1,3})stamp((first+i-1)/2,d,!alongY);
        }
        for(int i=0;i<n;) {
            auto barrier=[&](int k) {
                const int u=border+k,v=border+(far?depth-1:0);
                return blocked(map.at(alongY?v:u,alongY?u:v).tile);
            };
            if(!barrier(i)){++i;continue;}
            int first=i;
            while(i<n && barrier(i))++i;
            const int mid=(first+i-1)/2;
            if(!back[mid]) for(int d:{0,2,3}) stamp(mid,d,!alongY);
        }
    }
    std::vector<int> local;
    auto& added=extraSpice ? *extraSpice : local;
    continueTerrain(map,atr,scenario,border,tileset,piece,&added,templates);
    // A cliff may separate the projected shoulder from the field.
    // Flood from authored spice, retaining only orthogonally joined additions.
    if (added.empty()) return;
    std::vector<bool> joined(map.cells.size());
    std::vector<int> queue;
    auto visit=[&](int j) {
        if (joined[j]) return;
        if (std::size_t(j)<scenario.spice.size() && scenario.spice[j]) {
            joined[j]=true;
            queue.push_back(j);
        }
    };
    for (int x=border;x<w-border;++x) { visit(border*w+x); visit((h-border-1)*w+x); }
    for (int y=border;y<h-border;++y) { visit(y*w+border); visit(y*w+w-border-1); }
    for (std::size_t i=0;i<queue.size();++i) {
        const int j=queue[i];
        for (int k : {j-1,j+1,j-w,j+w}) {
            if (k<0 || k>=w*h || std::abs(k%w-j%w)>1 || joined[k]) continue;
            const int x=k%w,y=k/w;
            if (x>=border && x<w-border && y>=border && y<h-border) continue;
            if (map.cells[k].special!=1) continue;
            joined[k]=true;
            queue.push_back(k);
        }
    }
    std::erase_if(added,[&](int j) {
        if (joined[j]) return false;
        map.cells[j].special=0;
        return true;
    });
}
} // namespace d2k::game::rim
