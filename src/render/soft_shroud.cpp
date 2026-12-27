#include "render/soft_shroud.hpp"
#include "render/building_light.hpp"

#include "game/detection.hpp"
#include "render/fog_view.hpp"
#include "render/map_renderer.hpp"
#include "render/shroud_haze.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace d2k::render {

namespace {

// Reveal dissolve: snap everything during the first game ticks (the initial reveal: a skirmish
// reveals its units over the first 8 ticks) and after a jump of the game clock (a load).
constexpr std::uint32_t kStartTicks = 12, kJumpTicks = 200;

// Debug / comparison overrides: D2K_SHROUD_EDGE=<tiles> (the edge's width), D2K_SHROUD_SMOOTH=<px>,
// D2K_SHROUD_GAIN=<x> (the unit light's strength), D2K_SHROUD_CHAIN=0 (no chained linear fades).
ShroudField::Tuning tuning() {
    ShroudField::Tuning t;
    auto num = [](const char* name, float& v) {
        if (const char* e = std::getenv(name); e && *e) v = float(std::atof(e));
    };
    num("D2K_SHROUD_EDGE", t.edgeTiles);
    num("D2K_SHROUD_SMOOTH", t.smoothPx);
    num("D2K_SHROUD_GAIN", t.unitGain);
    num("D2K_SHROUD_TARGET", t.unitTarget);
    num("D2K_SHROUD_OUTER", t.unitOuter);
    if (const char* e = std::getenv("D2K_SHROUD_CHAIN"); e && e[0] == '0') t.chain = false;
    return t;
}

}  // namespace

SoftShroud::SoftShroud(SDL_Renderer* r) : r_(r) {}

SoftShroud::~SoftShroud() {
    if (glow_) SDL_DestroyTexture(glow_);
    if (tex_) SDL_DestroyTexture(tex_);
}

// The light sources (render/soft_shroud.hpp). Called inside the map draw, so the units stand
// at their drawn positions.
void SoftShroud::collectSources(const game::World& w) {
    sources_.clear();
    if (!lightOn_) return;
    const auto& sides = w.sides();
    const int me = w.viewSide() & 7;
    for (int s = 0; s < int(sides.size()); ++s) {
        if (w.diplomacy(s, me) != 0) continue;
        const auto& sd = sides[std::size_t(s)];
        const std::uint32_t base = std::uint32_t(std::size_t(s) * pool_);
        for (int i = sd.firstUnit; i != -1; i = sd.nextObject(i)) {
            const game::Unit& u = sd.units[std::size_t(i)];
            if (!game::detection::scout(w,u) && ((u.flags & (game::unit_flags::kExcluded | game::unit_flags::kNotDrawn)) || w.unitTemplate(u).sightRadius == 0)) continue;
            const float x = float(double(u.posX) / 65536.0), y = float(double(u.posY) / 65536.0);
            sources_.push_back({base + std::uint32_t(i), x, y, x, y});
        }
        if (s != me) continue;
        for (int i = sd.firstBuilding; i != -1; i = sd.nextObject(i)) {
            const game::Building& b = sd.buildings[std::size_t(i)];
            const auto& t = w.buildingTemplate(b);
            sources_.push_back({base + std::uint32_t(i), float(b.tileX * 32), float(b.tileY * 32), float(b.tileX * 32 + t.artWidth),
                                float(b.tileY * 32 + t.artHeight)});
        }
    }
}

// A maximum, not a sum, keeps adjoining structures and tight formations
// from washing out the terrain. One extra tile fades to the normal light.
void SoftShroud::baseLight(const game::World& w, std::vector<ShroudField::Rect>& dirty, bool for3D) {
    const int k = kTexelsPerCell;
    lightCells_.assign(std::size_t(cw_)*ch_, 0);
    auto add = [&](int x,int y,int strength) {
        for (int j=std::max(0,y-1); j<=std::min(ch_-1,y+1); ++j)
            for (int i=std::max(0,x-1); i<=std::min(cw_-1,x+1); ++i) {
                auto& v=lightCells_[std::size_t(j)*cw_+i];
                const int d=(x-i)*(x-i)+(y-j)*(y-j);
                v=std::max(v,std::uint8_t(d==0 ? strength : d==1 ? strength*3/5 : strength*2/5));
            }
    };
    // Round-edged pools overlap under and between nearby buildings.
    // The innermost tiles share a plateau. No additive hotspots.
    auto pool = [&](int x,int y,int r,int strength) {
        for (int j=std::max(0,y-r);j<=std::min(ch_-1,y+r);++j)
            for (int i=std::max(0,x-r);i<=std::min(cw_-1,x+r);++i) {
                const int d=(x-i)*(x-i)+(y-j)*(y-j);
                if (d>r*r) continue;
                auto& v=lightCells_[std::size_t(j)*cw_+i];
                v=std::max(v,std::uint8_t(strength*std::min(1.f,(r*r+3-d)/float(r*r))));
            }
    };
    const auto& own=w.sides()[w.mySide() & 7];
    const float night = buildingLightFade(lamps_);
    const float home=homeLightFade(lamps_);
    const int brightness=int(100.f * home + .5f);
    // Slabs are cells, not persistent buildings. Check the concrete owner
    // separately from the owner of any passing unit. Max blending avoids
    // bleaching a continuous paved apron or a foundation beneath a building.
    const int pavement=int(70.f * home + .5f);
    if (pavement) {
        using namespace game::cell_flags;
        const auto ours=kConcrete | (unsigned(w.mySide()&7)<<kConcreteOwnerShift);
        for (int y=0;y<ch_;++y) for (int x=0;x<cw_;++x) {
            const auto flags=w.cell(x,y).flags;
            if ((flags & (kConcrete | kConcreteOwnerMask | kBuilding))==ours)
                add(x,y,pavement);
        }
    }
    for (int i=own.firstBuilding; brightness && i>=0; i=own.nextObject(i)) {
        const auto& b=own.buildings[i];
        if (!b.alive || b.health<=0 || b.state==17) continue;
        const auto& t=w.buildingTemplate(b);
        if (t.specialBehavior==game::building_behaviour::kConcrete) continue;
        const auto footprint=t.tilesOccupiedAll ? t.tilesOccupiedAll : t.tilesOccupiedSolid;
        for(int n=0;n<16;++n)
            if (footprint & (1u<<n)) pool(b.tileX+n%4,b.tileY+n/4,4,brightness);
    }
    for(int i=own.firstUnit; night>0 && i>=0; i=own.nextObject(i)) {
        const auto& u=own.units[i];
        if (game::detection::scout(w,u)) {
            if (w.inBounds(u.tileX(),u.tileY())) pool(u.tileX(),u.tileY(),game::detection::scoutRadius,int(76.f*night+.5f));
            continue;
        }
        if (!u.alive || u.health<=0 || u.posZ || u.state==game::UnitState::Dead ||
            (u.flags & (game::unit_flags::kExcluded | game::unit_flags::kNotDrawn))) continue;
        add(u.tileX(),u.tileY(),int(55.f*night+.5f));
    }
    if (lastLight_==lightCells_) return;
    if (!for3D) {
        if (!glow_) {
            glow_=SDL_CreateTexture(r_,SDL_PIXELFORMAT_ABGR8888,SDL_TEXTUREACCESS_STATIC,cw_,ch_);
            if (!glow_) return;
            SDL_SetTextureBlendMode(glow_,SDL_BLENDMODE_ADD);
            SDL_SetTextureScaleMode(glow_,SDL_SCALEMODE_LINEAR);
        }
        lightPixels_.resize(lightCells_.size());
        for (std::size_t i=0;i<lightCells_.size();++i)
            lightPixels_[i]=0xff000000u | ((lightCells_[i]/9)*0x010101u);
        SDL_UpdateTexture(glow_,nullptr,lightPixels_.data(),cw_*4);
    } else if (!lastLight_.empty()) {
        // Batch changes in blocks to bound upload count on large battlefields.
        for(int y=0;y<ch_;y+=16) for(int x=0;x<cw_;x+=16) {
            const int end=std::min(cw_,x+16), bottom=std::min(ch_,y+16);
            for(int j=y;j<bottom;++j) {
                const int start=j*cw_+x;
                if (std::equal(lightCells_.begin()+start,lightCells_.begin()+start+end-x,lastLight_.begin()+start)) continue;
                dirty.push_back({std::max(0,x-1)*k,std::max(0,y-1)*k,std::min(cw_,end+1)*k,std::min(ch_,bottom+1)*k});
                break;
            }
        }
    }
    lastLight_.swap(lightCells_);
}

void SoftShroud::sync(const game::World& w, bool sandstorm, bool for3D) {
    const int cw = w.width(), ch = w.height();
    const auto& sides = w.sides();
    std::size_t pool = 0;
    for (const auto& sd : sides) pool = std::max({pool, sd.units.size(), sd.buildings.size()});
    bool snap = false;
    if (&w != world_ || cw != cw_ || ch != ch_ || pool != pool_ || !tex_) {
        world_ = &w;
        if (glow_) SDL_DestroyTexture(glow_);
        glow_=nullptr;
        lastLight_.clear();
        cw_ = cw;
        ch_ = ch;
        pool_ = pool;
        if (tex_) SDL_DestroyTexture(tex_);
        tex_ = nullptr;
        if (cw <= 0 || ch <= 0) return;
        const char* e = std::getenv("D2K_SHROUD_UNIT_LIGHT");
        lightOn_ = !(e && e[0] == '0');
        field_.reset(cw, ch, pool * sides.size(), tuning());
        tex_ = SDL_CreateTexture(r_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, field_.width(), field_.height());
        if (!tex_) return;
        SDL_SetTextureBlendMode(tex_, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(tex_, SDL_SCALEMODE_LINEAR);
        bytes_.assign(std::size_t(cw) * std::size_t(ch), 0);
        pendingDt_ = 0;
        lastTicks_ = w.gameTicks();
        snap = true;
    }
    for (int y = 0; y < ch; ++y)
        for (int x = 0; x < cw; ++x) bytes_[std::size_t(y) * std::size_t(cw) + std::size_t(x)] = w.cell(x, y).shroud;
    collectSources(w);
    // Snap big or unnatural changes (see kStartTicks / kJumpTicks; ShroudField::kSnapCells).
    const std::uint32_t ticks = w.gameTicks();
    const bool fresh = snap;
    snap = snap || ticks < kStartTicks || ticks < lastTicks_ || ticks - lastTicks_ > kJumpTicks;
    lastTicks_ = ticks;
    const float dt = pendingDt_;
    pendingDt_ = 0;
    field_.update(bytes_.data(), sources_, dt, fade_, snap);
    const int tw = field_.width();
    const std::uint32_t* px = field_.pixels().data();
    // Fog of war: the sight mask over the field (render/fog_view.hpp).
    std::vector<ShroudField::Rect> dirty = field_.dirty();
    const game::FogOfWar* fog = currentFog();
    if (fog && (fog->width() != cw || fog->height() != ch)) fog = nullptr;
    if (fog || fogOn_) {
        if (fog) {
            const bool fogSnap = !fogOn_ || snap || !fade_;
            if (fogShown_.size() != std::size_t(cw) * std::size_t(ch)) fogShown_.assign(std::size_t(cw) * std::size_t(ch), 0.0f);
            const std::vector<std::uint8_t>& cells = fog->fogCells();
            const float step = fogSnap ? 2.0f : dt / kFogFadeSeconds;
            int cx0 = cw, cy0 = ch, cx1 = -1, cy1 = -1;
            for (int y = 0; y < ch; ++y)
                for (int x = 0; x < cw; ++x) {
                    const std::size_t i = std::size_t(y) * std::size_t(cw) + std::size_t(x);
                    const float target = cells[i] ? 1.0f : 0.0f, was = fogShown_[i];
                    const float now = was < target ? std::min(target, was + step) : std::max(target, was - step);
                    if (now == was) continue;
                    fogShown_[i] = now;
                    cx0 = std::min(cx0, x), cy0 = std::min(cy0, y), cx1 = std::max(cx1, x), cy1 = std::max(cy1, y);
                }
            if (!fogOn_ || sandstorm != sandstorm_) {  // First frame or switching between separate and combined masks.
                sandstorm_ = sandstorm;
                fogOn_ = true;
                dirty.assign(1, ShroudField::Rect{0, 0, tw, field_.height()});
            } else if (cx1 >= 0) {  // (a cell's fog reaches a cell into its neighbours: the bilinear blend)
                const int k = kTexelsPerCell;
                dirty.push_back({std::max(0, (cx0 - 1) * k), std::max(0, (cy0 - 1) * k), std::min(tw, (cx1 + 2) * k),
                                 std::min(field_.height(), (cy1 + 2) * k)});
            }
        } else {  // the fog went off: the field alone again, everywhere
            fogOn_ = false;
            fogShown_.clear();
            out_.clear();
            dirty.assign(1, ShroudField::Rect{0, 0, tw, field_.height()});
        }
        if (fogOn_) {
            composeFog(px, dirty);
            px = out_.data();
        }
    }
    if (!w.multiplayer()) baseLight(w,dirty,for3D);
    if (fresh) dirty.assign(1,{0,0,tw,field_.height()});
    for (const ShroudField::Rect& d : dirty) {
        if (d.x1 <= d.x0 || d.y1 <= d.y0) continue;
        const SDL_Rect rect{d.x0, d.y0, d.x1 - d.x0, d.y1 - d.y0};
        if (!for3D || w.multiplayer()) {
            SDL_UpdateTexture(tex_, &rect, px + std::size_t(d.y0)*tw+d.x0, tw*4);
            continue;
        }
        // Green is unused by fog (red) and shroud (alpha). Reuse the
        // same GPU sample for ambient fill, without allocating a lamp per tile.
        lightPixels_.resize(std::size_t(rect.w)*rect.h);
        for(int y=d.y0;y<d.y1;++y) {
            const float v=(y+.5f)/kTexelsPerCell-.5f;
            const int row=int(std::floor(v));
            const int a=std::max(0,row)*cw_, b=std::min(ch_-1,row+1)*cw_;
            const float fy=v-row;
            for(int x=d.x0;x<d.x1;++x) {
                const float u=(x+.5f)/kTexelsPerCell-.5f;
                const int col=int(std::floor(u)), l=std::max(0,col), r=std::min(cw_-1,col+1);
                const float fx=u-col;
                const auto lum=std::uint32_t((lastLight_[a+l]*(1-fx)+lastLight_[a+r]*fx)*(1-fy)+
                                            (lastLight_[b+l]*(1-fx)+lastLight_[b+r]*fx)*fy+.5f);
                lightPixels_[std::size_t(y-d.y0)*rect.w+x-d.x0]=px[std::size_t(y)*tw+x] | (lum<<8);
            }
        }
        SDL_UpdateTexture(tex_, &rect, lightPixels_.data(),rect.w*4);
    }
    // D2K_SHROUD_DUMP=<file.pgm>: the mask (255 = black) as it is now, rewritten every 60 frames.
    if (static const char* dump = std::getenv("D2K_SHROUD_DUMP"); dump && *dump) {
        static int frame = 0;
        if (frame++ % 60 == 59)
            if (std::FILE* f = std::fopen(dump, "wb")) {
                std::fprintf(f, "P5\n%d %d\n255\n", tw, field_.height());
                for (std::size_t i = 0; i < field_.pixels().size(); ++i) std::fputc(int(px[i] >> 24), f);
                std::fclose(f);
            }
    }
}

// Fade bilinearly between sight samples. For black, combine the two darknesses.
// The storm needs a separate channel so a remembered dune never raises a billow.
void SoftShroud::composeFog(const std::uint32_t* field, std::vector<ShroudField::Rect>& dirty) {
    const int tw = field_.width(), th = field_.height(), k = kTexelsPerCell;
    if (out_.size() != std::size_t(tw) * std::size_t(th)) {
        out_.assign(std::size_t(tw) * std::size_t(th), 0);
        dirty.assign(1, ShroudField::Rect{0, 0, tw, th});
    }
    auto grey = [&](int cx, int cy) {
        cx = std::clamp(cx, 0, cw_ - 1);
        cy = std::clamp(cy, 0, ch_ - 1);
        return fogShown_[std::size_t(cy) * std::size_t(cw_) + std::size_t(cx)];
    };
    for (const ShroudField::Rect& d : dirty)
        for (int ty = std::max(0, d.y0); ty < std::min(th, d.y1); ++ty) {
            const float v = (float(ty) + 0.5f) / float(k) - 0.5f;
            const int cy = int(std::floor(v));
            const float fy = v - float(cy);
            for (int tx = std::max(0, d.x0); tx < std::min(tw, d.x1); ++tx) {
                const float u = (float(tx) + 0.5f) / float(k) - 0.5f;
                const int cx = int(std::floor(u));
                const float fx = u - float(cx);
                const float g = (grey(cx, cy) * (1 - fx) + grey(cx + 1, cy) * fx) * (1 - fy) +
                                (grey(cx, cy + 1) * (1 - fx) + grey(cx + 1, cy + 1) * fx) * fy;
                const std::size_t i = std::size_t(ty) * std::size_t(tw) + std::size_t(tx);
                out_[i] = fogTexel(field[i], g, sandstorm_);
            }
        }
}

bool SoftShroud::anyDark(float x0, float y0, float x1, float y1) const {
    const int tw = cw_ * kTexelsPerCell, th = ch_ * kTexelsPerCell;
    const auto& px = fogOn_ ? out_ : field_.pixels();
    if (!tex_ || tw <= 0 || th <= 0 || px.size() != std::size_t(tw) * std::size_t(th)) return true;
    // (one texel more on every side: the mask is stretched with linear filtering)
    const float k = 1.0f / ShroudField::kTexelPx;
    const int i0 = std::max(0, int(std::floor(x0 * k)) - 1), i1 = std::min(tw - 1, int(std::floor(x1 * k)) + 1);
    const int j0 = std::max(0, int(std::floor(y0 * k)) - 1), j1 = std::min(th - 1, int(std::floor(y1 * k)) + 1);
    for (int j = j0; j <= j1; ++j) {
        const std::uint32_t* row = px.data() + std::size_t(j) * std::size_t(tw);
        for (int i = i0; i <= i1; ++i)
            if (row[i]) return true;  // Alpha (unexplored) or red (last seen).
    }
    return false;
}

bool SoftShroud::draw(const game::World& w, const Camera& cam, int viewW, int viewH, ShroudHaze2D* haze, const HazeLook* look) {
    sync(w, haze && look);
    if (!tex_) return false;
    // The same origin snapping as the terrain (MapRenderer::drawTerrain), so the mask cannot
    // drift against the tiles at any zoom or fractional camera position.
    const double z = cam.zoom;
    const double ox = std::round(cam.x * z), oy = std::round(cam.y * z);
    const SDL_FRect dst{float(-ox), float(-oy), float(std::round(cw_ * 32 * z)), float(std::round(ch_ * 32 * z))};
    if (glow_ && !w.multiplayer()) SDL_RenderTexture(r_,glow_,nullptr,&dst);
    if (haze && look) {
        const SDL_FRect view{0, 0, float(viewW), float(viewH)};
        auto frame = *look;
        if (fogOn_) {
            if (haze->shaderPath()) frame.map[3] = 1;
            else if (!haze->drawExplored(out_, field_.width(), field_.height(), dst, view, frame))
                sync(w, false);  // no space for the dust layer, use the combined mask
        }
        if (haze->draw(tex_, dst, view, frame)) return true;
        // A backend without either storm path still needs black shroud.
        if (fogOn_ && sandstorm_) SDL_SetTextureColorMod(tex_, 0, 0, 0);
    }
    SDL_RenderTexture(r_, tex_, nullptr, &dst);
    if (fogOn_ && sandstorm_) SDL_SetTextureColorMod(tex_, 255, 255, 255);
    return false;
}

}  // namespace d2k::render
