#pragma once
#include "formats/map.hpp"
#include "formats/tileatr.hpp"
#include "game/scenario.hpp"
#include "game/world.hpp"
#include "mapgen/compose.hpp"
#include <algorithm>

namespace d2k::game::rim {

// Let the terrain composer see the original shore, but never retile it or
// disturb a cliff, resource, or impassable cell while fitting transitions.
class RimTerrain final : public mapgen::ComposeTarget {
    formats::MapFile& map;
    const formats::TileAtr& atr;
    const int margin;
    std::vector<mapgen::CellPos> parked_;
    static constexpr auto pass = cell_flags::kDriveOn | cell_flags::kWalkOn;
  public:
    RimTerrain(formats::MapFile& m, const formats::TileAtr& a, int b) : map(m), atr(a), margin(b) {}
    // Some missions park an MCV in the exact corner until a later
    // scripted invasion (FEYS01V1). Growing a 3x3 rock pad there lets
    // the AI deploy immediately and cancels its own reinforcements.
    void protectStaging(const Scenario& scenario, const formats::Templates& templates) {
        for (const auto& obj : scenario.objects) {
            if (obj.kind!=ObjectKind::Unit || obj.templateIndex<0 ||
                obj.templateIndex>=formats::kMaxUnitTypes ||
                templates.bin.units[obj.templateIndex].specialBehavior!=behaviour::kMcv) continue;
            if ((obj.x==margin || obj.x==width()-margin-1) &&
                (obj.y==margin || obj.y==height()-margin-1)) parked_.push_back({obj.x,obj.y});
        }
    }
    int width() const override { return map.width; }
    int height() const override { return map.height; }
    std::uint16_t tile(int x, int y) const override {
        return map.at(std::clamp(x,0,width()-1),std::clamp(y,0,height()-1)).tile & 0xfff;
    }
    bool locked(int x, int y) const override {
        return (x >= margin && x < width()-margin && y >= margin && y < height()-margin)
            || map.at(x,y).special || (atr.flagsFor(tile(x,y)) & pass) != pass;
    }
    void setTile(int x, int y, std::uint16_t t) override {
        if (locked(x,y) || (atr.flagsFor(t) & pass) != pass) return;
        // The AI scans six cells around the MCV, plus one for the footprint.
        if (atr.flagsFor(t) & cell_flags::kBuildOn)
            for (auto p : parked_)
                if (std::abs(p.x-x)<=7 && std::abs(p.y-y)<=7) return;
        map.cells[y*width()+x].tile = t;
    }
};

template<class Stamp>
inline void continueTerrain(formats::MapFile& map, const formats::TileAtr& atr, const Scenario& scenario,
                            int b, std::string_view tileset, Stamp piece, std::vector<int>* extraSpice,
                            const formats::Templates* templates) {
    using namespace mapgen;
    Tileset ts = Tileset::Bgbs;
    const bool standard = tileset.empty() || tilesetByName(tileset,ts);
    const auto& desc = TilesetDescription::get(ts);
    RimTerrain target(map,atr,b);
    if (templates) target.protectStaging(scenario,*templates);
    std::vector<CellPos> rock, dunes;
    const int w=map.width, h=map.height;
    std::uint32_t seed = w*65536u+h;
    for (int y=b; y<h-b; ++y) for (int x=b; x<w-b; ++x)
        seed = (seed ^ target.tile(x,y))*16777619u;
    auto vary = [seed](int x,int y) {
        auto v = seed ^ (x*0x85ebca6bu) ^ (y*0x9e3779b9u);
        v = (v ^ (v>>16))*0x7feb352du;
        return int((v ^ (v>>15)) & 0xffff);
    };
    // Mark only genuinely new resources, never a tile that could already
    // have been harvested in a D2K-54 save.
    auto thin = [&](int x,int y,bool added) {
        auto& cell=map.cells[y*w+x];
        if (target.locked(x,y) || !(atr.flagsFor(cell.tile)&cell_flags::kSand)) return false;
        cell.special=1;
        if (added && extraSpice) extraSpice->push_back(y*w+x);
        return true;
    };
    // Custom sheets can put a deck, ice or a wall at the index of a dune.
    // Fold local walkable ground across the seam instead of guessing tile IDs.
    // Leave both sets of blockers alone. Never mirror a special or concrete.
    if (!standard) {
        for (int y=0; y<h; ++y) for (int x=0; x<w; ++x) {
            if (target.locked(x,y)) continue;
            const int u=std::clamp(x,b,w-b-1), v=std::clamp(y,b,h-b-1);
            const auto i=std::size_t(v)*w+u;
            const int d=std::abs(x-u)+std::abs(y-v);
            if (i<scenario.spice.size() && scenario.spice[i] && ((x==u || y==v) || d<=b+1)) {
                thin(x,y,d>2 || (x!=u && y!=v));
                continue;
            }
            const int sx=std::clamp(2*u-x+(x>u)-(x<u),b,w-b-1);
            const int sy=std::clamp(2*v-y+(y>v)-(y<v),b,h-b-1);
            // Carry buildable ground through the full strip, including
            // corners, even when the reflected cell is an obstacle.
            auto cell=map.at(sx,sy);
            const auto seam=map.at(u,v);
            if ((atr.flagsFor(seam.tile)&cell_flags::kBuildOn) &&
                !(atr.flagsFor(cell.tile)&cell_flags::kBuildOn))
                cell=seam;
            if (cell.tile<4096 && (!cell.special || (atr.flagsFor(cell.tile)&cell_flags::kBuildOn)))
                target.setTile(x,y,cell.tile);
        }
        return;
    }
    enum Feature { Plain, Plateau, Dune, Spice, Cliff };
    auto feature = [&](CellPos p) {
        const auto index = std::size_t(p.y)*w+p.x;
        if (index < scenario.spice.size() && scenario.spice[index]) return Spice;
        const auto t=target.tile(p.x,p.y);
        if (!(atr.flagsFor(t) & (cell_flags::kWalkOn|cell_flags::kDriveOn))) return Cliff;
        const auto gr = groundOf(desc,t,nullptr);
        if (gr==Ground::Rock || (atr.flagsFor(t)&cell_flags::kBuildOn)) return Plateau;
        return gr==Ground::Dunes ? Dune : Plain;
    };
    for (bool vertical : {false,true}) for (bool far : {false,true}) {
        const int n=(vertical?h:w)-2*b, depth=(vertical?w:h)-2*b;
        // d=0 is the last authored row, positive distances point outwards.
        auto pos = [&](int i,int d) {
            const int u=b+i, v=far?b+depth-1+d:b-d;
            return vertical ? CellPos{v,u} : CellPos{u,v};
        };
        // Read a shallow band, not just the final row. If the author
        // left one or two rows of sand, carry a broad formation across
        // the new strip without paving over that original lane. Ignore
        // isolated decorative tiles and never project a resource over a gap.
        std::vector<Feature> shore(n);
        for (int k=0; k<n; ++k) {
            shore[k]=feature(pos(k,0));
            if (shore[k]!=Plain) continue;
            for (int d=1; d<=2 && d<depth; ++d) {
                const auto f=feature(pos(k,-d));
                if (f==Plain) continue;
                if (f==Plateau || f==Dune || f==Cliff || f==Spice) {
                    int width=1;
                    for (int step : {-1,1}) {
                        for (int j=k+step; j>=0 && j<n && std::abs(j-k)<=2; j+=step) {
                            if (feature(pos(j,-d))!=f) break;
                            ++width;
                        }
                    }
                    if (width>=3 && f!=Spice) shore[k]=f;
                    // A shoulder may run one or two rows behind the seam.
                    // Only grow it if it joins a live edge cell laterally.
                    if (f==Spice && width>=2 &&
                        ((k && feature(pos(k-1,0))==Spice) ||
                         (k+1<n && feature(pos(k+1,0))==Spice))) shore[k]=Spice;
                }
                break;
            }
        }
        for (int i=0; i<n;) {
            const int start=i;
            // The protective ridges use only the original edge runs so
            // extending a nearby terrace can never move a previous blocker.
            const auto kind=feature(pos(i,0));
            while (i<n && feature(pos(i,0))==kind) ++i;
            const int len=i-start;
            const auto origin=pos(start,0);
            const int noise=vary(origin.x,origin.y);
            if (kind==Cliff) {
                // Widen the existing transverse spur at its foot on long ridges.
                if (len>=4) for (int k=start; k+1<i; k+=2) {
                    auto p=pos(k,far?1:2);
                    piece(p.x,p.y,vertical);
                }
                continue;
            }
            if (kind==Plain) {
                // Echo the position of an opposite ridge in long empty bays.
                // Leave three open rows towards the original map for traffic.
                int ridge=-1;
                if (len>=12) for (int k=start; k<i; ++k) {
                    if (feature(pos(k,1-depth))!=Cliff) continue;
                    ridge=std::clamp(k,start+3,i-7);
                    for (int j=ridge; j<=ridge+2; j+=2) {
                        auto p=pos(j,far?b-1:b);
                        if (!target.locked(p.x,p.y) && !target.locked(p.x+1,p.y) &&
                            !target.locked(p.x,p.y+1) && !target.locked(p.x+1,p.y+1))
                            piece(p.x,p.y,vertical);
                    }
                    break;
                }
                for (int k=start+4+noise%4; k<i-3; k+=12+vary(k,noise)%6) {
                    if (ridge>=0 && k>=ridge-3 && k<=ridge+6) continue;
                    const int r=2+vary(k,noise)%2;
                    for (int dx=-r; dx<=r; ++dx) for (int d=2; d<=b; ++d)
                        if (dx*dx+3*(d-3)*(d-3)<=r*r+1) dunes.push_back(pos(k+dx,d));
                }
                continue;
            }
        }
        // A single boulder embedded in the plateau must not split the
        // silhouette into two narrow fingers. Keep its actual cells locked.
        for (int k=1; k+1<n; ++k)
            if (shore[k]==Cliff && shore[k-1]==Plateau && shore[k+1]==Plateau)
                shore[k]=Plateau;
        for (int i=0; i<n;) {
            const int start=i;
            const auto kind=shore[i];
            while (i<n && shore[i]==kind) ++i;
            if (kind==Plain) continue;
            if (kind==Cliff) {
                // A ridge separated by a narrow lane can have an outer
                // outcrop. Keep three clear rows along the old route.
                if (i-start>=3) {
                    const int mid=(start+i-1)/2;
                    const auto p=pos(mid,far?b-1:b);
                    if (feature(pos(mid,0))==Plain && !target.locked(p.x,p.y) &&
                        !target.locked(p.x+1,p.y) && !target.locked(p.x,p.y+1) &&
                        !target.locked(p.x+1,p.y+1)) piece(p.x,p.y,vertical);
                }
                continue;
            }
            const int len=i-start;
            const auto origin=pos(start,0);
            const int noise=vary(origin.x,origin.y);
            // Preserve the former generator's resource footprint separately.
            // A widened shoulder must not change that migration mask.
            for (int k=start; k<i; ++k) {
                const int shoulder=std::min(k-start,i-1-k);
                const int jitter=vary(k/2,noise)%2;
                // Break up long straight shorelines with shallow coves. Each
                // end slopes towards the sand rather than ending in a square.
                const int phase=(k-start+noise)%11;
                const int cove=len>=10 ? std::max(0,2-std::abs(phase-5)/2) : 0;
                const bool crest=shoulder>=std::min(2,(len-1)/2);
                const int reach=crest ? b : std::min(b,3+shoulder+jitter-(cove==2));
                int prior=0;
                if (kind==Spice && feature(pos(k,0))==Spice) {
                    int a=k,z=k;
                    while (a>0 && feature(pos(a-1,0))==Spice) --a;
                    while (z+1<n && feature(pos(z+1,0))==Spice) ++z;
                    const auto p=pos(a,0);
                    prior=std::min(3,1+std::min(k-a,z-k)+vary(k/2,vary(p.x,p.y))%2);
                }
                for (int d=1; d<=std::max(reach,prior); ++d) {
                    auto p=pos(k,d);
                    if (target.locked(p.x,p.y)) {
                        if (kind==Spice) break;
                        continue;  // resume beyond a protective cliff
                    }
                    if (kind==Spice) {
                        if (!thin(p.x,p.y,d>prior)) break;
                    } else (kind==Plateau?rock:dunes).push_back(p);
                }
            }
        }
    }
    // The two side sweeps do not visit the four b x b corner squares.
    // Join matching shoulders with a rounded cap, leaving some outer sand.
    for (bool right : {false,true}) for (bool bottom : {false,true}) {
        const int x=right?w-b-1:b, y=bottom?h-b-1:b;
        const int dx=right?1:-1, dy=bottom?1:-1;
        const auto f=feature({x,y});
        if (f==Spice) {
            for (int i=1;i<=b;++i) for (int j=1;j<=b;++j)
                if (i*i+j*j<=b*b+1 && (map.at(x+(i-1)*dx,y+j*dy).special==1 ||
                                        map.at(x+i*dx,y+(j-1)*dy).special==1))
                    thin(x+i*dx,y+j*dy,true);
            continue;
        }
        if (f!=Plateau && f!=Dune) continue;
        if (feature({x-dx,y})!=f || feature({x,y-dy})!=f) continue;
        for (int i=1; i<=b; ++i) for (int j=1; j<=b; ++j)
            if (i*i+j*j<=b*b) (f==Plateau?rock:dunes).push_back({x+i*dx,y+j*dy});
    }
    paintClass(target,desc,dunes,Ground::Dunes,seed);
    paintClass(target,desc,rock,Ground::Rock,seed);
    recomposeBorders(target,desc,0,0,w-1,h-1,false,seed);
}
} // namespace d2k::game::rim
