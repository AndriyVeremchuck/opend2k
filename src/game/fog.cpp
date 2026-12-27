#include "game/fog.hpp"
#include "game/detection.hpp"
#include "game/air_defence.hpp"
#include "game/stealth_sight.hpp"

#include <algorithm>

namespace d2k::game {

void FogOfWar::reset() {
    w_ = h_ = 0;
    viewer_ = 0;
    seen_.clear();
    fog_.clear();
    changes_.clear();
    ++frame_;
    memory_.clear();
    ghosts_.clear();
    unitEdits_.clear();
    buildingEdits_.clear();
    hid_.clear();
    applied_ = false;
}

bool FogOfWar::enemy(const World& w, int side) const { return w.diplomacy(side & 7, viewer_ & 7) != 0; }

// The circle of `radius` (0..7) around (cx, cy), as RevealCircle 0x44e3b0 draws it on the shroud.
void FogOfWar::stamp(const World& w, int cx, int cy, int radius) {
    const int r = std::clamp(radius, 0, 7), n = 2 * r + 1;
    for (int row = 0; row < n; ++row) {
        const int y = cy - r + row;
        if (y < 0 || y >= h_) continue;
        for (int col = 0; col < n; ++col) {
            const int x = cx - r + col;
            if (x < 0 || x >= w_ || w.sightCircle(r, row, col) != 0) continue;
            seen_[std::size_t(y) * std::size_t(w_) + std::size_t(x)] = 1;
        }
    }
}

bool FogOfWar::footprintSeen(const World& w, const Building& b) const {
    const auto& t = w.buildingTemplate(b);
    const int fw = std::max(1, int(t.artWidth) / 32), fh = std::max(1, int(t.artHeight) / 32);
    for (int y = 0; y < fh; ++y)
        for (int x = 0; x < fw; ++x)
            if (visible(b.tileX + x, b.tileY + y)) return true;
    return false;
}

const FogOfWar::Memory* FogOfWar::memoryOf(int side, int index) const {
    for (const Memory& m : memory_)
        if (m.b.side == side && m.b.index == index && m.live) return &m;
    return nullptr;
}

void FogOfWar::updateSight(const World& w, int viewer) {
    const int cw = w.width(), ch = w.height();
    if (cw != w_ || ch != h_ || (viewer & 7) != viewer_) {
        reset();
        w_ = cw;
        h_ = ch;
        viewer_ = viewer & 7;
    }
    const std::size_t n = std::size_t(std::max(w_, 0)) * std::size_t(std::max(h_, 0));
    seen_.assign(n, 0);
    if (n == 0) return;
    // A gun may reach farther than its normal sight. Keep its actual
    // target visible while engaged, without exposing a whole scout radius.
    auto contact = [&](int side, int index, auto reaches, const Unit* shooter = nullptr) {
        if (w.multiplayer() || viewer_ != w.mySide() || side < 0 || side >= kMaxSides ||
            index < 0 || index == kNoIndex || !enemy(w, side)) return;
        const auto& targets = w.sides()[side];
        if (index >= targets.poolSize()) return;
        if (targets.links[index].kind == SlotKind::Unit) {
            const auto& e = targets.units[index];
            // Explicit fire checks BlockFrom, auto fire and turrets can use
            // the actual position. These differ part way through a step.
            const int x = e.tileX(), y = e.tileY();
            if (e.alive && e.health > 0 && e.state != UnitState::Dead && !w.unitIsHiddenStealth(e) && w.inBounds(x, y) &&
                !(e.flags & (unit_flags::kCloaked | unit_flags::kNotDrawn | unit_flags::kGone)) &&
                (!(e.flags & unit_flags::kCarried) || (e.flags & unit_flags::kFlying)) &&
                ((shooter && (e.flags & unit_flags::kFlying) && tactics::airDefender(w,*shooter))
                    ? tactics::hostileAircraft(w, shooter->side, e) && tactics::airReach(w,*shooter,e)
                    : reaches(x, y) || ((x != e.blockFromX || y != e.blockFromY) && reaches(e.blockFromX, e.blockFromY))))
                seen_[std::size_t(y) * w_ + x] = 1;
        } else if (targets.links[index].kind == SlotKind::Building) {
            const auto& b = targets.buildings[index];
            if (!b.alive || b.state == 17) return;
            const auto mask = w.buildingTemplate(b).tilesOccupiedSolid;
            for (int i = 0; i < 16; ++i) {
                const int x = b.tileX + i % 4, y = b.tileY + i / 4;
                if ((mask & (1u << i)) && w.inBounds(x, y) && reaches(x, y))
                    seen_[std::size_t(y) * w_ + x] = 1;
            }
        }
    };
    // Sight: the viewer's side and its allies (as the shroud: revealUnitsSliceOf, revealBuildingType).
    const auto& sides = w.sides();
    for (int s = 0; s < int(sides.size()); ++s) {
        const Side& sd = sides[std::size_t(s)];
        if (enemy(w, s)) {
            // The shroud opens on firing, but the live fog used to hide
            // the attacker again on the same frame. Use saved combat state
            // and reveal just its cell while it engages a live local target.
            if (w.multiplayer() || viewer_ != w.mySide() || w.diplomacy(viewer_, s) != 1) continue;
            auto firingAtViewer = [&](const auto& gun) {
                if (gun.enemySide != viewer_ || gun.enemyIndex == kNoIndex) return false;
                const Side& own = sides[viewer_];
                const int id = gun.enemyIndex;
                if (id < 0 || id >= own.poolSize()) return false;
                if (own.links[id].kind == SlotKind::Unit) {
                    const Unit& u = own.units[id];
                    return u.alive && u.health > 0 && u.state != UnitState::Dead && !(u.flags & unit_flags::kGone);
                }
                const Building& b = own.buildings[id];
                return own.links[id].kind == SlotKind::Building && b.alive && b.health > 0 && b.state != 17;
            };
            for (int i = sd.firstUnit; i != -1; i = sd.nextObject(i)) {
                const Unit& gun = sd.units[i];
                if ((detection::firingWindow(w, gun) && firingAtViewer(gun)) ||
                    ((gun.flags & unit_flags::kStealth) && !(gun.flags & unit_flags::kCloaked) &&
                     detection::nearDetector(w, gun.blockFromX, gun.blockFromY, s, viewer_)))
                    contact(s, i, [](int, int) { return true; });
            }
            for (int i = sd.firstBuilding; i != -1; i = sd.nextObject(i)) {
                const Building& gun = sd.buildings[i];
                if (gun.reloadDelay && w.buildingTemplate(gun).primaryWeapon >= 0 && firingAtViewer(gun))
                    contact(s, i, [](int, int) { return true; });
            }
            continue;
        }
        for (int i = sd.firstUnit; i != -1; i = sd.nextObject(i)) {
            const Unit& u = sd.units[std::size_t(i)];
            if (s == viewer_ && u.alive && u.health > 0 && !(u.flags & unit_flags::kCarried) && u.enemyIndex != kNoIndex)
                contact(u.enemySide, u.enemyIndex, [&](int x, int y) { return w.weaponReaches(u, x, y); }, &u);
            if (detection::scout(w,u)) {
                if (w.inBounds(u.tileX(),u.tileY()))
                    detection::stampSight(w,u.tileX(),u.tileY(),0,[&](std::size_t start,int count) {
                        std::fill_n(seen_.begin()+start,count,1);
                    },true);
                continue;
            }
            const int sight = w.unitSightRadius(u);
            if (!u.alive || sight == 0 || (u.flags & unit_flags::kCarried)) continue;
            if (detection::boosted(w, u)) {
                detection::stampSight(w, w.coords().off8(u.blockToX), w.coords().off8(u.blockToY), sight,
                    [&](std::size_t start, int count) { std::fill_n(seen_.begin() + start, count, 1); });
            } else stamp(w, w.coords().t8(u.blockToX), w.coords().t8(u.blockToY), sight);
        }
        for (int i = sd.firstBuilding; i != -1; i = sd.nextObject(i)) {
            const Building& b = sd.buildings[std::size_t(i)];
            if (!b.alive) continue;
            if (s == viewer_ && !w.multiplayer() && s == w.mySide()) {
                if (b.health <= 0 || b.state == 17) continue;
                detection::stampBase(w, b, [&](int y, int lo, int hi) {
                    std::fill_n(seen_.begin() + std::size_t(y) * w_ + lo, hi - lo, 1);
                });
            }
            if (s == viewer_ && b.state != 17 && b.enemyIndex != kNoIndex)
                contact(b.enemySide, b.enemyIndex, [&](int x, int y) { return w.buildingCanAttackTile(b, x, y); });
            const auto& t = w.buildingTemplate(b);
            stamp(w, (t.artWidth >> 6) + w.coords().t8(b.tileX), (t.artHeight >> 6) + w.coords().t8(b.tileY), t.sightRadius);
        }
    }
}

void FogOfWar::update(const World& w, int viewer) {
    updateSight(w, viewer);
    const auto& sides = w.sides();
    const auto n = seen_.size();
    fog_.resize(n, 0);
    changes_.clear();
    ++frame_;
    if (n == 0) return;
    for (int y = 0; y < h_; ++y) {
        int begin = -1;
        for (int x = 0; x < w_; ++x) {
            const std::size_t i = std::size_t(y) * std::size_t(w_) + std::size_t(x);
            const auto value = std::uint8_t(!seen_[i] && (w.shroudOf(viewer_, x, y) & 0xF) != 1);
            if (value != fog_[i]) {
                fog_[i] = value;
                if (begin < 0) begin = x;
            } else if (begin >= 0) {
                changes_.push_back({begin, x, y});
                begin = -1;
            }
        }
        if (begin >= 0) changes_.push_back({begin, w_, y});
    }
    // Memory: what is seen now replaces what was remembered of that slot; a remembered building whose slot no longer
    // holds it is forgotten once a cell of it is seen (it is gone), otherwise it stays as a ghost.
    for (Memory& m : memory_) {
        const Side& sd = sides[std::size_t(m.b.side & 7)];
        const bool inPool = m.b.index >= 0 && std::size_t(m.b.index) < sd.buildings.size();
        m.live = inPool && same(m.b, sd.buildings[std::size_t(m.b.index)]);
    }
    for (int s = 0; s < int(sides.size()); ++s) {
        if (!enemy(w, s)) continue;
        const Side& sd = sides[std::size_t(s)];
        for (int i = sd.firstBuilding; i != -1; i = sd.nextObject(i)) {
            const Building& b = sd.buildings[std::size_t(i)];
            if (!b.alive || !footprintSeen(w, b)) continue;
            auto it = std::find_if(memory_.begin(), memory_.end(),
                                   [&](const Memory& m) { return m.live && m.b.side == b.side && m.b.index == b.index; });
            if (it != memory_.end()) it->b = b;
            else memory_.push_back({b, true});
        }
    }
    // Forget: gone and seen gone, or gone while it was dying (state 17: the viewer saw it destroyed).
    memory_.erase(std::remove_if(memory_.begin(), memory_.end(),
                                 [&](const Memory& m) { return !m.live && (footprintSeen(w, m.b) || m.b.state == 17); }),
                  memory_.end());
    ghosts_.clear();
    for (const Memory& m : memory_)
        if (!m.live) ghosts_.push_back(m.b);
}

bool FogOfWar::hidesUnit(const World& w, const Unit& u) const {
    if (!ready() || !enemy(w, u.side)) return false;
    return !visible(u.tileX(), u.tileY());
}

bool FogOfWar::hidesBuilding(const World& w, const Building& b) const {
    if (!ready() || !b.alive || !enemy(w, b.side) || footprintSeen(w, b)) return false;
    const Memory* m = memoryOf(b.side, b.index);
    return !(m && same(m->b, b));
}

const Building* FogOfWar::remembered(const World& w, const Building& b) const {
    if (!ready() || !b.alive || !enemy(w, b.side) || footprintSeen(w, b)) return nullptr;
    const Memory* m = memoryOf(b.side, b.index);
    return m && same(m->b, b) ? &m->b : nullptr;
}

int FogOfWar::rememberedSideAt(int x, int y) const {
    // (The cells it occupied: MinX..MaxX, MinY..MaxY.)
    for (const Memory& m : memory_)
        if (x >= m.b.tileX && y >= m.b.tileY && x <= std::max(m.b.maxX, m.b.tileX) && y <= std::max(m.b.maxY, m.b.tileY))
            return m.b.side;
    return -1;
}

void FogOfWar::apply(World& w) {
    if (applied_ || !ready()) return;
    applied_ = true;
    unitEdits_.clear();
    buildingEdits_.clear();
    hid_.assign(8 * kHidStride, 0);  // (32 KB once per frame)
    auto& sides = w.sides();
    for (int s = 0; s < int(sides.size()); ++s) {
        if (!enemy(w, s)) continue;
        Side& sd = sides[std::size_t(s)];
        for (int i = sd.firstUnit; i != -1; i = sd.nextObject(i)) {
            Unit& u = sd.units[std::size_t(i)];
            if (!u.alive || (u.flags & unit_flags::kNotDrawn) || !hidesUnit(w, u)) continue;
            unitEdits_.push_back({s, i, u.flags});
            u.flags |= unit_flags::kNotDrawn;
            if (std::size_t(i) < kHidStride) hid_[std::size_t(s & 7) * kHidStride + std::size_t(i)] = 1;
        }
        for (int i = sd.firstBuilding; i != -1; i = sd.nextObject(i)) {
            Building& b = sd.buildings[std::size_t(i)];
            const Building* m = remembered(w, b);
            if (!m) continue;
            buildingEdits_.push_back({s, i, b});
            const bool selected = b.selected;
            b = *m;
            b.selected = selected;  // (the selection is the viewer's own)
        }
    }
}

void FogOfWar::restore(World& w) {
    if (!applied_) return;
    applied_ = false;
    auto& sides = w.sides();
    for (auto it = buildingEdits_.rbegin(); it != buildingEdits_.rend(); ++it)
        sides[std::size_t(it->side)].buildings[std::size_t(it->index)] = it->live;
    for (auto it = unitEdits_.rbegin(); it != unitEdits_.rend(); ++it)
        sides[std::size_t(it->side)].units[std::size_t(it->index)].flags = it->flags;
    unitEdits_.clear();
    buildingEdits_.clear();
}

}  // namespace d2k::game
