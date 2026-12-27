// Attack-move (NOT ORIGINAL; the 1998 game has none - re/notes/combat.md §1 "Moving units").
// The player holds A and clicks the ground: the selected armed ground units walk there and fight
// whatever they meet on the way. In the original a unit in state 7 (Moving) only looks for targets
// while it waits for a blocked route cell (MoveUnit 0x494260 -> UnitAutoTarget) and never chases;
// an attack-move adds, on the unit's own check tick ((index & 7) == (ticks & 7), like Idle /
// Guarding), the original searches with the unit's weapon range:
//   1. FindNearestEnemy 0x4a4900 (ground units, start tile skipped, cloaked skipped),
//   2. when it was hit within the last 8..16 ticks (LastAttacked <= 1): the recorded attacker (Unit+0x32) if
//      it still exists and can reach the unit, else the nearest enemy whose weapon reaches it, no further than
//      the leash - so a longer-ranged shooter is answered (attackMoveFindShooter),
//   3. FindNearestEnemyBuilding 0x4a4fd0, turrets first, then any other (never walls),
// and puts the unit into the original attack states 4 / 5 (AttackUnit 0x496b00 chases and
// fires, AttackBuilding 0x496d10). When the target is gone the attack state ends in state 7 at
// the unit's own tile; the unit then resumes the walk. A chase that takes it more than
// kAttackMoveLeash tiles from where the engagement began is dropped. At the destination (state 2
// Idle) the unit is put on guard (ProcessOrder case 5: guard post = BlockTo).
//
// Everything is order-driven (World::orderAttackMove, executed at the start of the next tick)
// and the records are saved (World::attackMoves_), so it is deterministic: no float, no RNG
// beyond the original's own calls (FireAt's inaccuracy through AttackUnit). Nothing here runs
// while no unit is attack-moving, so games without it are unchanged.

#include "game/world.hpp"
#include "game/geometry.hpp"
#include "game/detection.hpp"
#include "game/air_defence.hpp"
#include "game/infantry_squads.hpp"
#include "game/fog.hpp"
#include <optional>
#include <cmath>

#include <algorithm>

namespace d2k::game {

using namespace cell_flags;
using namespace unit_flags;

namespace {

bool isAircraft(int beh) {
    return beh == behaviour::kCarryall || beh == behaviour::kFrigate || beh == behaviour::kOrnithopter ||
           beh == behaviour::kDeathHand;
}

}  // namespace

void World::orderAttackMove(int side, int unitIndex, int tileX, int tileY) {
    if (!inBounds(tileX, tileY)) return;
    orders_.push_back({Order::AttackMove, side, unitIndex, tileX, tileY});
}

int World::orderGroupAttackMove(int side, int tileX, int tileY) {
    if (!inBounds(tileX, tileY)) return 0;
    const std::vector<int> group = orderGroup(side);  // max orderUnitLimit() (64 = the original)
    for (int i : group) orderAttackMove(side, i, tileX, tileY);
    return static_cast<int>(group.size());
}

// A field order is an ordinary local attack-move with a tagged destination.
// Its phase, two points and subject identity already survive saves and orders.
int World::fieldPhase(const Unit& u) const {
    if (!multiplayer() && u.side == mySide())
        for (const auto& a : attackMoves_)
            if (a.unit == u.index && a.side == u.side && a.fieldOrder()) return a.phase;
    return 0;
}

bool World::canGuardHarvester(int side, const Unit& h) const {
    if (multiplayer() || side != mySide() || h.side != side || !h.alive || h.health <= 0 ||
        h.state == UnitState::Dead || h.flags & (kCarried | kExcluded | kNotDrawn) ||
        unitTemplate(h).specialBehavior != behaviour::kHarvester) return false;
    const auto& team = sides_[side];
    for (int i=team.firstUnit; i>=0; i=team.nextObject(i))
        if (team.units[i].selected && perimeterMember(team.units[i])) return true;
    return false;
}

bool World::perimeterMember(const Unit& u) const {
    const auto& t=unitTemplate(u);
    return t.primaryWeapon >= 0 && !isAircraft(t.specialBehavior) &&
           t.specialBehavior != behaviour::kHarvester && !(u.flags & (kNotDrawn | kExcluded | kFlying)) &&
           unitCanTakeOrders(&u,false) && u.state != UnitState::MovingToRepairPad &&
           u.state != UnitState::Repairing && u.state != UnitState::LeavingRepairPad;
}

// The harvest site, not the vehicle's slot, is the anchor. Each vehicle or
// pair of infantry gets one angular sector. Keep a gap through the centre.
int World::orderPerimeter(int side, int x, int y) {
    if (multiplayer() || side != mySide() || !inBounds(x,y)) return 0;
    auto group=orderGroup(side,[&](const Unit& u){ return perimeterMember(u); });
    if (group.empty()) return 0;
    const auto& team=sides_[side];
    auto infantry=[&](int i){ return unitTemplate(team.units[i]).isInfantry != 0; };
    const int vehicles=int(std::stable_partition(group.begin(),group.end(),[&](int i){ return !infantry(i); })-group.begin());
    const int posts=vehicles+(int(group.size())-vehicles+1)/2;
    const int radius=std::clamp(4 + posts/10,4,10);
    const int span=radius+3, width=2*span+1;
    std::vector<bool> used(width*width);
    int issued=0;
    for (int j=0; j<int(group.size()); ++j) {
        const int id=group[j];
        const auto& u=team.units[id];
        const int slot=j<vehicles ? j : vehicles+(j-vehicles)/2;
        const bool pair=j>=vehicles && ((j-vehicles)%2 || j+1<int(group.size()));
        const double angle=6.283185307179586*slot/posts;
        const double offset=pair ? ((j-vehicles)%2 ? 0.7 : -0.7) : 0;
        const int ax=int(std::lround(16*(radius*std::cos(angle)-offset*std::sin(angle))));
        const int ay=int(std::lround(16*(radius*std::sin(angle)+offset*std::cos(angle))));
        int best=10000000, bx=0, by=0, key=-1;
        for(int dy=-span;dy<=span;++dy) for(int dx=-span;dx<=span;++dx) {
            const int k=(dy+span)*width+dx+span;
            if (used[k] || dx*dx+dy*dy<9 || dx*dx+dy*dy>span*span || !inBounds(x+dx,y+dy)) continue;
            const int score=(16*dx-ax)*(16*dx-ax)+(16*dy-ay)*(16*dy-ay);
            if (score>=best) continue;
            const int tx=x+dx,ty=y+dy;
            if ((tx!=u.blockFromX || ty!=u.blockFromY) &&
                ((cell(tx,ty).flags & (kBuilding|kWall|kAnyUnit)) || !canUnitUseSquare(tx,ty,u,side,0))) continue;
            best=score; bx=tx; by=ty; key=k;
        }
        if (key<0) continue;
        used[key]=true;
        orders_.push_back({Order::AttackMove,side,id,bx,by,AttackMove::Perimeter,y*width_+x});
        ++issued;
    }
    return issued;
}

int World::orderTactic(int side, Tactic mode, int x, int y, int x2, int y2) {
    if (multiplayer() || side != mySide() || !inBounds(x,y)) return 0;
    auto group = orderGroup(side, [&](const Unit& u) {
        const auto& t = unitTemplate(u);
        return unitCanTakeOrders(&u,false) && t.primaryWeapon >= 0 && !(u.flags & kNotDrawn) &&
               u.state != UnitState::MovingToRepairPad && u.state != UnitState::Repairing &&
               u.state != UnitState::LeavingRepairPad &&
               (mode != Tactic::Reverse || (t.primaryWeaponUseBarrel && !t.isInfantry && !(u.flags & kFixedBarrel)));
    });
    if (group.empty()) return 0;
    auto& team = sides_[side];
    int cx = 0, cy = 0;
    for (int i : group) { cx += team.units[i].blockFromX; cy += team.units[i].blockFromY; }
    cx /= int(group.size());
    cy /= int(group.size());
    if (mode >= Tactic::Escort) {
        int phase = AttackMove::Ambush, argument = kNoIndex;
        if (mode == Tactic::Escort) {
            int owner = -1;
            const auto* h = getUnitOnTile(x*32+16,y*32+16,owner,argument,false);
            if (!h || owner != side || unitTemplate(*h).specialBehavior != behaviour::kHarvester) return 0;
            phase = AttackMove::Escort;
        } else if (mode == Tactic::Sector) {
            if (!inBounds(x2,y2)) return 0;
            phase = AttackMove::Sector;
            if (x2 < x) std::swap(x2,x);
            if (y2 < y) std::swap(y2,y);
            argument = y2 * width_ + x2;
        } else if (mode == Tactic::Reverse) phase = AttackMove::Reverse;
        else { x = cx; y = cy; }
        for (int i : group) orders_.push_back({Order::AttackMove,side,i,x,y,phase,argument});
        return int(group.size());
    }
    // Place ranks perpendicular to the dominant direction of travel.
    auto rank = [&](int id) {
        const auto role = tactics::role(*this,team.units[id]);
        return role == tactics::Role::Armour ? 0 : role == tactics::Role::Artillery ? 2 : 1;
    };
    std::stable_sort(group.begin(),group.end(),[&](int a,int b) { return rank(a) < rank(b); });
    const bool horizontal = std::abs(x-cx) > std::abs(y-cy);
    const int fx = horizontal ? (x < cx ? -1 : 1) : 0;
    const int fy = horizontal ? 0 : (y <= cy ? -1 : 1);
    int cols = 1;
    while (cols*cols < int(group.size())) ++cols;
    std::vector<int> taken;
    int n = 0;
    for (int i : group) {
        const auto& u = team.units[i];
        const int row = n / 9, col = n % 9;
        int lateral = ((col+1)/2) * (col%2 ? 1 : -1);
        int back = row + rank(i) - rank(group.front());
        if (mode == Tactic::Column) { lateral = 0; back = n; }
        if (mode == Tactic::Wedge) back += 5*row + std::abs(lateral);
        if (mode == Tactic::Disperse) {
            lateral = 3 * (n % cols - cols/2);
            back = 3 * (n / cols) + rank(i);
        }
        ++n;
        const int px = x - fx*back - fy*lateral, py = y - fy*back + fx*lateral;
        // A blocked slot slides to the first usable free neighbour. Reserve
        // each tile once, including infantry (one shell should not wipe a rank).
        bool sent = false;
        for (int r = 0; r <= 3 && !sent; ++r)
            for (int dy = -r; dy <= r && !sent; ++dy)
                for (int dx = -r; dx <= r; ++dx) {
                    int a = px+dx, b = py+dy;
                    if (std::max(std::abs(dx),std::abs(dy)) != r || !inBounds(a,b) ||
                        !canUnitUseSquare(a,b,u,side,0) || (cell(a,b).flags & kAnyUnit)) continue;
                    if (std::find(taken.begin(),taken.end(),b*width_+a) != taken.end()) continue;
                    taken.push_back(b*width_+a);
                    orderMove(side,i,a,b);
                    sent = true;
                    break;
                }
    }
    return int(taken.size());
}

bool World::isAttackMoving(int side, int unitIndex) const {
    return std::any_of(attackMoves_.begin(), attackMoves_.end(),
                       [&](const AttackMove& r) { return r.side == side && r.unit == unitIndex; });
}

void World::cancelAttackMove(int side, int unitIndex) {
    std::erase_if(attackMoves_, [&](const AttackMove& r) { return r.side == side && r.unit == unitIndex; });
}

void World::processAttackMoveOrder(const Order& o) {
    Unit* u = unit(o.side, o.unitIndex);
    if (!u || !inBounds(o.x, o.y)) return;
    u->maneuver = {};
    cancelAttackMove(o.side, o.unitIndex);
    if (!orderQueue_.empty() && !dispatchingQueue_) cancelQueuedOrders(o.side, o.unitIndex);  // (order_queue.cpp)
    const auto& t = unitTemplate(*u);
    // Unarmed units (harvesters, MCVs, engineers ...) and aircraft: an ordinary move order.
    if (t.primaryWeapon == -1 || isAircraft(t.specialBehavior) || (u->flags & kFlying)) {
        processOrder({Order::Move, o.side, o.unitIndex, o.x, o.y});
        return;
    }
    if (!multiplayer() && o.side == mySide() && o.targetSide >= AttackMove::Escort && o.targetSide <= AttackMove::Perimeter) {
        if (!unitCanTakeOrders(u,false)) return;
        const bool reverse = o.targetSide == AttackMove::Reverse;
        if (reverse && (!t.primaryWeaponUseBarrel || t.isInfantry || (u->flags & kFixedBarrel))) return;
        if ((o.targetSide == AttackMove::Sector || o.targetSide == AttackMove::Perimeter) && (o.targetIndex < 0 || o.targetIndex >= width_*height_)) return;
        u->oldState = UnitState::None;
        if (!unitAdjustState(*u, reverse || u->posSteps ? UnitState::Moving : UnitState::Idle)) return;
        u->targetX = reverse ? o.x : u->blockToX;
        u->targetY = reverse ? o.y : u->blockToY;
        if (!reverse) u->enemyIndex = kNoIndex;
        const bool area = o.targetSide == AttackMove::Sector || o.targetSide == AttackMove::Perimeter;
        attackMoves_.push_back({o.side,o.unitIndex,u->type,o.x,o.y,o.targetSide,
                                 area ? o.targetIndex%width_ : o.targetIndex, area ? o.targetIndex/width_ : 0});
        return;
    }
    // ProcessOrder case 0x13 for an armed unit.
    if (!unitCanTakeOrders(u, true) || !unitAdjustState(*u, UnitState::Moving)) return;
    u->oldState = UnitState::None;
    u->targetX = o.x;
    u->targetY = o.y;
    u->enemyIndex = kNoIndex;
    AttackMove r;
    r.side = o.side;
    r.unit = o.unitIndex;
    r.type = u->type;
    r.destX = o.x;
    r.destY = o.y;
    attackMoves_.push_back(r);
}

// The target searches of the check tick (see the top of the file). True = engaged.
bool World::attackMoveAcquire(Unit& u, AttackMove& r) {
    const auto& t = unitTemplate(u);
    const auto& W = rules_.templates->bin.weapons;
    std::uint32_t range = W[t.primaryWeapon].range;
    if (t.secondaryWeapon != -1 && range < W[t.secondaryWeapon].range) range = W[t.secondaryWeapon].range;
    const int rangeBonus = veteranBonuses(u).range;
    range = veterancy::reach(range, rangeBonus);
    const int cx = u.blockFromX * 32 + 16, cy = u.blockFromY * 32 + 16;
    auto engage = [&](UnitState st, int es, int ei) {
        if (st == UnitState::AttackingUnit && tactics::local(*this, u)) {
            const Unit* e = unit(es, ei);
            if (!e || ((e->posSteps || e->state == UnitState::Moving) &&
                       !tactics::inEngagementRange(*this, u, *e))) return false;
        }
        if (!unitAdjustState(u, st)) return false;
        u.oldState = UnitState::None;
        u.enemySide = es;
        u.enemyIndex = ei;
        r.phase = 1;
        r.leashX = u.blockFromX;
        r.leashY = u.blockFromY;
        return true;
    };
    if (const auto* air = tactics::intercept(*this, u))
        return engage(UnitState::AttackingUnit, air->side, air->index);
    // 1. Acquire ground targets sooner. AttackUnit still closes to weapon range.
    range = detection::searchRange(*this, u, range);
    int x = 0, y = 0, es = 0, ei = kNoIndex;
    if (findNearestEnemy(cx, cy, u.side, range, x, y, es, ei, t.primaryWeapon, t.secondaryWeapon, false, false, false)) {
        const Unit* e = unit(es, ei);
        if (e && !(e->flags & kExcluded) && unitTemplate(*e).specialBehavior != behaviour::kSandworm &&
            !modernAiSkipsHarvester(u, *e))  // "AI: Modern" waves may walk past harvesters (ai_modern.cpp)
            return engage(UnitState::AttackingUnit, es, ei);
    }
    // 2. Recently hit (LastAttacked counts ticks/8 since the last hit: 0 or 1 = within the last 8..16 ticks): answer
    // the shooter, within the leash - so a longer-ranged shooter is answered. Unit+0x32 (attacker) is only a hint:
    // DamageTiles records just the FIRST attacker and nothing clears it for a player's unit (Slon, Discord), so it is
    // used only while that object still exists and its weapon can reach the unit; otherwise the nearest enemy
    // within the leash whose weapon reaches the unit is taken.
    if (u.lastAttacked <= 1) {
        int as = 0, ai = kNoIndex;
        bool isBuilding = false;
        if (attackMoveFindShooter(u, as, ai, isBuilding))
            return engage(isBuilding ? UnitState::AttackingBuilding : UnitState::AttackingUnit, as, ai);
    }
    // 3. Enemy buildings in weapon range: turrets first, then any (FindNearestEnemyBuilding never
    // returns walls).
    for (bool turretsOnly : {true, false})
        if (findNearestEnemyBuilding(cx, cy, u.side, x, y, es, ei, t.primaryWeapon, t.secondaryWeapon, turretsOnly, rangeBonus))
            return engage(UnitState::AttackingBuilding, es, ei);
    return false;
}

// Who most likely just hit an attack-moving unit: the recorded attacker (Unit+0x32) when it is a live enemy within
// the leash whose weapon reaches the unit, else the nearest such enemy unit or building (ties: lower side, then the
// list order). Ground units only (no flyers, cloaked units, sandworms); never walls. Read-only, no RNG.
bool World::attackMoveFindShooter(const Unit& u, int& oSide, int& oIndex, bool& isBuilding) {
    const auto& W = rules_.templates->bin.weapons;
    const int lim = kAttackMoveLeash * kAttackMoveLeash;
    auto reach = [&](int p, int s) -> int {  // weapon reach in tiles (rounded up), -1 = unarmed
        if (p < 0) return -1;
        std::uint32_t r = W[p].range;
        if (s != -1 && r < W[s].range) r = W[s].range;
        return static_cast<int>((r + 31) / 32);
    };
    // dist2 when (side, index) is a candidate, else -1.
    auto unitCandidate = [&](int es, int ei) -> int {
        const Unit* e = unit(es, ei);
        if (!e || !e->alive || e->state == UnitState::Dead || (e->flags & (kExcluded | kCloaked))) return -1;
        const auto& et = unitTemplate(*e);
        if (et.specialBehavior == behaviour::kSandworm) return -1;
        const int r = reach(et.primaryWeapon, et.secondaryWeapon);
        const int dx = e->blockFromX - u.blockFromX, dy = e->blockFromY - u.blockFromY, d2 = dx * dx + dy * dy;
        if (r < 0 || d2 > lim || d2 > (r + 1) * (r + 1)) return -1;
        return d2;
    };
    auto buildingCandidate = [&](int es, int ei) -> int {
        const Building* b = building(es, ei);
        if (!b || !b->alive || b->state == 17) return -1;
        const auto& bt = buildingTemplate(*b);
        if (bt.specialBehavior == building_behaviour::kWall) return -1;
        const int r = reach(bt.primaryWeapon, bt.secondaryWeapon);
        int cx = 0, cy = 0;
        closestBuildingTile(u.blockFromX, u.blockFromY, *b, cx, cy);
        const int dx = cx - u.blockFromX, dy = cy - u.blockFromY, d2 = dx * dx + dy * dy;
        if (r < 0 || d2 > lim || d2 > (r + 1) * (r + 1)) return -1;
        return d2;
    };
    if (u.attackerIndex != kNoIndex && u.attackerSide < kMaxSides && diplomacy(u.side, u.attackerSide) == 1) {
        const int as = u.attackerSide, ai = u.attackerIndex;
        if (unit(as, ai) ? unitCandidate(as, ai) >= 0 : buildingCandidate(as, ai) >= 0) {
            oSide = as;
            oIndex = ai;
            isBuilding = unit(as, ai) == nullptr;
            return true;
        }
    }
    int best = -1;
    for (int s = 0; s < kMaxSides; ++s) {
        if (diplomacy(u.side, s) != 1) continue;
        const Side& S = sides_[s];
        for (int i = S.firstUnit; i != -1; i = S.nextObject(i)) {
            const int d2 = unitCandidate(s, i);
            if (d2 >= 0 && (best < 0 || d2 < best)) {
                best = d2;
                oSide = s;
                oIndex = i;
                isBuilding = false;
            }
        }
        for (int i = S.firstBuilding; i != -1; i = S.nextObject(i)) {
            const int d2 = buildingCandidate(s, i);
            if (d2 >= 0 && (best < 0 || d2 < best)) {
                best = d2;
                oSide = s;
                oIndex = i;
                isBuilding = true;
            }
        }
    }
    return best >= 0;
}

// Direct fire and blast damage both arrive here. A tick may contain several
// rounds from a burst. Never change a unit while another side is updating.
void World::alertUnderFire(int side, int victim, int shooterSide, int shooter) {
    if (multiplayer() || side < 0 || side >= kMaxSides || shooterSide == side || shooterSide < 0 ||
        shooterSide >= kMaxSides || shooter == kNoIndex || diplomacy(mySide(), shooterSide) != 1 ||
        (side != mySide() && diplomacy(mySide(), side) != 0)) return;
    const Unit* v = unit(side, victim);
    if (!v || !v->alive || v->state == UnitState::Dead || (v->flags & kExcluded)) return;
    // Allied contacts may call for local support, never a same-numbered squad.
    if (side != mySide()) {
        fireAlerts_.push_back({-1, 0, fixToPixel(v->posX), fixToPixel(v->posY), shooterSide, shooter, 0});
        return;
    }
    for (const auto& a : fireAlerts_)
        if (a.victim == victim && a.shooterSide == shooterSide && a.shooter == shooter) return;
    fireAlerts_.push_back({victim, v->groupId, fixToPixel(v->posX), fixToPixel(v->posY), shooterSide, shooter, v->bornTick});
}

namespace {
constexpr int helpRadius = detection::maxGuardTiles;
std::int64_t distanceSquared(int x, int y, int tx, int ty) {
    const std::int64_t dx = x - tx, dy = y - ty;
    return dx * dx + dy * dy;
}
} // namespace

namespace {
struct Contact {
    int side, index, x, y;
    bool building, armed, infantry, heavy, dangerous, critical;
    int assigned = 0;
    int health = 0, percent = 100;
    mutable int neighbours = -1;
};

// A list per decision batch. Keep slot lookups separate by side; units and
// buildings share a slot pool. The iteration order breaks equal scores.
class Contacts {
    std::array<std::vector<int>, kMaxSides> slots_;
    std::vector<Contact> list_;
    const World& world_;
    const bool local_;
    int priority(tactics::Role role, const Contact& c) const {
        using tactics::Role;
        int bonus = (c.dangerous ? 32 : 0) + (c.critical ? 28 : 0);
        if (role == Role::Infantry && c.infantry) bonus += 34;
        if (role == Role::Armour && !c.infantry && !c.building) bonus += local_ && c.heavy ? 112 : 32;
        if (role == Role::Rocket && (c.heavy || (c.building && c.armed))) bonus += 40;
        if (role == Role::Artillery && (c.building || c.infantry)) bonus += 24;
        if (local_ && role == Role::Artillery && c.infantry) {
            // The contact list is stable for a batch. Count a cluster only once.
            if (c.neighbours < 0) {
                c.neighbours = 0;
                for (const auto& other : list_)
                    if (&other != &c && other.infantry && distanceSquared(c.x,c.y,other.x,other.y) <= 2 &&
                        ++c.neighbours == 4) break;
            }
            bonus += c.neighbours * 40;
        }
        return bonus;
    }

public:
    Contacts(const World& w, int side, bool fog) : world_(w), local_(!w.multiplayer() && side == w.mySide()) {
        FogOfWar sight;
        if (fog) sight.updateSight(w, side);
        auto known = [&](int x, int y) {
            return w.inBounds(x, y) && (w.shroudOf(side, x, y) & 15) != 1 && (!fog || sight.visible(x, y));
        };
        for (int s = 0; s < kMaxSides; ++s) {
            if (s == side || w.diplomacy(side, s) != 1) continue;
            const Side& other = w.sides()[s];
            slots_[s].resize(other.poolSize(), -1);
            for (int i = other.firstUnit; i >= 0; i = other.nextObject(i)) {
                const Unit& e = other.units[i];
                if (!e.alive || e.health <= 0 || e.state == UnitState::Dead ||
                    (e.flags & (kExcluded | kCloaked | kNotDrawn)) || (!w.multiplayer() && w.unitIsHiddenStealth(e)) || !known(e.tileX(), e.tileY())) continue;
                const auto& t = w.unitTemplate(e);
                if (t.specialBehavior == behaviour::kSandworm || t.specialBehavior == behaviour::kBird) continue;
                slots_[s][i] = int(list_.size());
                const auto role = tactics::role(w, e);
                list_.push_back({s, i, e.tileX(), e.tileY(), false, t.primaryWeapon >= 0, t.isInfantry != 0,
                                 !t.isInfantry && (role == tactics::Role::Armour || tactics::ranged(role)),
                                 !t.isInfantry && tactics::ranged(role), std::int64_t(e.health) * 4 <= t.hitPoints, 0, e.health,
                                 int(100LL*e.health/std::max(1,int(t.hitPoints)))});
            }
            for (int i = other.firstBuilding; i >= 0; i = other.nextObject(i)) {
                const Building& b = other.buildings[i];
                if (!b.alive || b.health <= 0 || b.state == 17 || (b.flags & building_flags::kSold)) continue;
                const auto& t = w.buildingTemplate(b);
                if (t.specialBehavior == building_behaviour::kWall || t.specialBehavior == building_behaviour::kConcrete) continue;
                bool seen = false;
                for (int y = b.tileY; !seen && y <= b.maxY; ++y)
                    for (int x = b.tileX; x <= b.maxX; ++x)
                        if (known(x, y)) { seen = true; break; }
                if (!seen) continue;
                slots_[s][i] = int(list_.size());
                list_.push_back({s, i, (b.tileX + b.maxX) / 2, (b.tileY + b.maxY) / 2, true, t.primaryWeapon >= 0,
                                 false, false, t.specialBehavior == building_behaviour::kTurret,
                                 std::int64_t(b.health) * 4 <= t.hitPoints, 0, b.health,
                                 int(100LL*b.health/std::max(1,int(t.hitPoints)))});
            }
        }
    }
    Contact* find(int side, int i) {
        if (side < 0 || side >= kMaxSides || i < 0 || i >= int(slots_[side].size())) return nullptr;
        const int n = slots_[side][i];
        return n >= 0 ? &list_[n] : nullptr;
    }
    template<class Eligible>
    Contact* best(const Unit& u, int x, int y, Eligible eligible, const Contact* current = nullptr) {
        const auto role = tactics::role(world_, u);
        Contact* choice = nullptr;
        std::int64_t bestScore = 0;
        for (Contact& c : list_) {
            if (!eligible(c)) continue;
            // Prefer nearby threats. One gun already committed costs about
            // eight tiles, so a group shares a local fight without scattering
            // to the opposite end of the map just to find an untouched target.
            // Exclude our own gun, and require a clear improvement to change aim.
            const int load = c.assigned - int(&c == current);
            const auto score = distanceSquared(x, y, c.x, c.y) + load * 84 + (c.armed ? 0 : 20)
                             - priority(role, c) - (&c == current ? 16 : 0);
            if (!choice || score < bestScore) {
                bestScore = score;
                choice = &c;
            }
        }
        return choice;
    }
    // The button covers a fixed neighbourhood, not a sequence of
    // neighbourhoods centred on each new kill. destX/Y already persist
    // the point where this unit received the order.
    bool nearby(const Unit& u, const Contact& c, int postX, int postY) const {
        constexpr int limit = World::kAttackMoveLeash * World::kAttackMoveLeash;
        auto inside = [&](int x, int y) {
            return distanceSquared(x, y, postX, postY) <= limit &&
                   distanceSquared(x, y, u.blockFromX, u.blockFromY) <= limit;
        };
        if (c.building) {
            const auto& b = world_.sides()[c.side].buildings[c.index];
            const auto mask = world_.buildingTemplate(b).tilesOccupiedSolid;
            for (int n = 0; n < 16; ++n)
                if ((mask & (1u << n)) && inside(b.tileX + n % 4, b.tileY + n / 4)) return true;
            return false;
        }
        if (!inside(c.x, c.y)) return false;
        const auto& e = world_.sides()[c.side].units[c.index];
        // Shoot a passing unit in range, but never follow its destination.
        return (!e.posSteps && e.state != UnitState::Moving) ||
               world_.weaponReaches(u, e.blockFromX, e.blockFromY);
    }
    // The clicked object fixes the fight centre. A button-only order uses
    // the unit's local leash. Never grow the area from the latest kill.
    bool covers(const Unit& u,const Contact& c,int x,int y,bool focus) const {
        if (!focus) return nearby(u,c,x,y);
        if (distanceSquared(x,y,c.x,c.y)>25) return false;
        if (c.building) return true;
        const auto& e=world_.sides()[c.side].units[c.index];
        return (!e.posSteps && e.state!=UnitState::Moving) || world_.weaponReaches(u,e.blockFromX,e.blockFromY);
    }
    Contact* nearbyTarget(const Unit& u,int x,int y,bool focus=false,Contact* current=nullptr) {
        const auto role=tactics::role(world_,u);
        Contact* pick=nullptr;
        std::int64_t bestScore=0;
        for (auto& c:list_) {
            if (!covers(u,c,x,y,focus)) continue;
            const int guns=std::max(0,c.assigned-int(&c==current));
            // A healthy target can take a pair. A near-dead one usually needs
            // just one gun. Recount live guns to fill gaps after casualties.
            const int load=28*guns + (c.critical ? 208*guns : 124*(guns/2));
            const auto distance=distanceSquared(u.blockFromX,u.blockFromY,c.x,c.y);
            const auto score=load + c.percent + std::min(60,c.health/8)
                + std::min<std::int64_t>(64,distance) - priority(role,c)
                + (c.armed ? 0 : 24) - (&c==current ? 44 : 0);
            if (!pick || score<bestScore) {pick=&c; bestScore=score;}
        }
        return pick;
    }
};
} // namespace

int World::orderAttackAll(int side, bool fog) {
    const auto group = orderGroup(side, [&](const Unit& u) {
        const auto& t = unitTemplate(u);
        if (!unitCanTakeOrders(&u, false) || t.primaryWeapon < 0 || isAircraft(t.specialBehavior) ||
            t.specialBehavior == behaviour::kHarvester || t.specialBehavior == behaviour::kEngineer ||
            t.specialBehavior == behaviour::kSaboteur || (u.flags & kNotDrawn)) return false;
        switch (u.state) {
        case UnitState::MovingToRepairPad: case UnitState::Repairing: case UnitState::LeavingRepairPad:
        case UnitState::Deploying: case UnitState::Infiltrating: case UnitState::Selfdestruct: return false;
        default: return true;
        }
    });
    if (group.empty()) return -1;
    Contacts contacts(*this, side, fog);
    int sent = 0;
    for (int i : group) {
        const auto& member = sides_[side].units[i];
        if (const Unit* air = tactics::intercept(*this, member)) {
            orders_.push_back({Order::AttackAll, side, i, int(fog), 0, air->side, air->index});
            ++sent;
            continue;
        }
        // Also accept the reverse order: select an object, then press Attack.
        const auto* anchor = !multiplayer() && (member.state==UnitState::AttackingUnit ||
            member.state==UnitState::AttackingBuilding) ? contacts.find(member.enemySide,member.enemyIndex) : nullptr;
        if (anchor) {
            if (auto* c=contacts.nearbyTarget(member,anchor->x,anchor->y,true)) {
                ++c->assigned;
                orders_.push_back({Order::AttackAll,side,i,2*anchor->x+int(fog),anchor->y+1,c->side,c->index});
                ++sent;
                continue;
            }
        }
        Contact* pick = contacts.nearbyTarget(member, member.blockFromX, member.blockFromY);
        if (!pick) {
            // Arm the stance even without a contact. Keep any existing march.
            if (!multiplayer()) orders_.push_back({Order::AttackAll, side, i, int(fog), 0, side, kNoIndex});
            continue;
        }
        ++pick->assigned;
        // Multiplayer only transmits the existing, explicit attack orders.
        if (!multiplayer())
            orders_.push_back({Order::AttackAll, side, i, int(fog), 0, pick->side, pick->index});
        else if (pick->building) orderAttackBuilding(side, i, pick->side, pick->index);
        else orderAttackUnit(side, i, pick->side, pick->index);
        ++sent;
    }
    return sent;
}

void World::startSweep(const Order& o) {
    const bool waiting = o.targetIndex == kNoIndex;
    if (multiplayer() || o.side != mySide() || (!waiting && diplomacy(o.side, o.targetSide) != 1)) return;
    Unit* u = unit(o.side, o.unitIndex);
    if (!unitCanTakeOrders(u, false) || unitTemplate(*u).primaryWeapon < 0 ||
        u->state == UnitState::MovingToRepairPad || u->state == UnitState::Repairing || u->state == UnitState::LeavingRepairPad) return;
    const bool vsUnit = !waiting && unit(o.targetSide, o.targetIndex) != nullptr;
    if (!waiting && !vsUnit && !building(o.targetSide, o.targetIndex)) return;
    const bool focus=o.y>0 && o.x>=0 && inBounds(o.x/2,o.y-1);
    const bool fog=o.x&1;
    int dx=u->targetX,dy=u->targetY;
    bool march=u->state==UnitState::Moving && inBounds(dx,dy);
    for (const auto& a:attackMoves_) {
        if (a.side!=o.side || a.unit!=o.unitIndex) continue;
        if (a.marching() || a.phase==0 || a.phase==1) {
            dx=a.destX; dy=a.destY; march=true;
        } else if (a.sweeping()) march=false;
        break;
    }
    if (focus) march=false;
    if (!waiting && !unitAdjustState(*u,vsUnit ? UnitState::AttackingUnit : UnitState::AttackingBuilding)) return;
    if (waiting && !march) {
        if (!unitAdjustState(*u,u->posSteps ? UnitState::Moving : UnitState::Idle)) return;
        u->targetX=u->blockToX; u->targetY=u->blockToY;
    }
    if (!waiting || !march) u->maneuver={};
    cancelAttackMove(o.side,o.unitIndex);
    if (focus) cancelQueuedOrders(o.side,o.unitIndex);
    u->oldState=UnitState::None;
    u->enemySide=o.targetSide;
    u->enemyIndex=o.targetIndex;
    const int phase=focus ? (fog ? AttackMove::FocusFog : AttackMove::FocusSweep)
                   : march ? (fog ? AttackMove::MarchFog : AttackMove::MarchSweep)
                           : (fog ? AttackMove::SweepFog : AttackMove::Sweep);
    attackMoves_.push_back({o.side,o.unitIndex,u->type,
        focus ? o.x/2 : march ? dx : int(u->blockFromX),
        focus ? o.y-1 : march ? dy : int(u->blockFromY),phase,int(u->blockFromX),int(u->blockFromY)});
}

// Balance only automatic fire. Explicit targets (including Ctrl-focus) are
// counted but never changed. Prefer open targets, with hysteresis for a gun already aimed.
void World::spreadAutomaticFire() {
    const int side = mySide();
    Side& own = sides_[side];
    int active = 0;
    for (int i = own.firstUnit; i >= 0; i = own.nextObject(i))
        if (own.units[i].enemyIndex != kNoIndex && ++active == 2) break;
    if (!active) return;
    Contacts contacts(*this, side, false);
    for (int i = own.firstUnit; i >= 0; i = own.nextObject(i)) {
        const Unit& u = own.units[i];
        if (u.alive && u.state != UnitState::Dead)
            if (auto* c = contacts.find(u.enemySide, u.enemyIndex)) ++c->assigned;
    }
    auto share = [&](Unit& u, const AttackMove* march) {
        Contact* current = contacts.find(u.enemySide, u.enemyIndex);
        if (!current || unitTemplate(u).primaryWeapon < 0 || u.maneuver.until) return;
        if (current->assigned == 1 && u.reloadDelay > 0) return;
        if (u.lastAttacked <= 1 && u.attackerIndex == current->index && u.attackerSide == current->side) return;
        auto* next = contacts.best(u, u.blockFromX, u.blockFromY, [&](const Contact& c) {
            if (&c == current) return true;
            if (c.assigned >= current->assigned || distanceSquared(current->x, current->y, c.x, c.y) > 25) return false;
            if (!c.armed && current->armed) return false;
            if (!march) {
                if (c.building && !c.armed) return false;
                return canUnitAttackTile(u, c.x, c.y, false);
            }
            if (march->responding()) {
                if (u.maneuver.firingX >= 0) return false;  // finish closing on the stationary gun
                // Counter-fire can switch aim, never extend a pursuit.
                return c.armed && canUnitAttackTile(u, c.x, c.y, false);
            } else if (distanceSquared(c.x, c.y, march->leashX, march->leashY) > kAttackMoveLeash * kAttackMoveLeash)
                return false;
            return distanceSquared(c.x, c.y, u.blockFromX, u.blockFromY) <= helpRadius * helpRadius;
        }, current);
        if (!next || next == current) return;
        if (march && !unitAdjustState(u, next->building ? UnitState::AttackingBuilding : UnitState::AttackingUnit)) return;
        --current->assigned;
        ++next->assigned;
        u.enemySide = next->side;
        u.enemyIndex = next->index;
    };
    for (int i = own.firstUnit; i >= 0; i = own.nextObject(i)) {
        Unit& u = own.units[i];
        if (u.state == UnitState::Idle || u.state == UnitState::Guarding) share(u, nullptr);
    }
    for (const AttackMove& m : attackMoves_) {
        if (m.side != side || m.sweeping() || m.fieldOrder() || m.phase == AttackMove::Rejoin) continue;
        Unit* u = unit(side, m.unit);
        if (u && (u->state == UnitState::AttackingUnit || u->state == UnitState::AttackingBuilding)) share(*u, &m);
    }
}

// Steer to a short, clear offset without losing the combat order or the
// destination of a moving column. Stagger directions for troops on one cell.
bool World::stepAway(Unit& u, int px, int py, int steps, bool shell) {
    auto& m = u.maneuver;
    const int x = u.blockFromX, y = u.blockFromY;
    constexpr int dx[] = {1,1,0,-1,-1,-1,0,1}, dy[] = {0,1,1,1,0,-1,-1,-1};
    auto best = distanceSquared(x * 32 + 16, y * 32 + 16, px, py);
    bool found = false;
    for (int k = 0; k < 8; ++k) {
        const int d = (k + u.index * 3) & 7;
        for (int n = 1; n <= steps; ++n) {
            const int tx = x + n * dx[d], ty = y + n * dy[d];
            if (!inBounds(tx, ty) || (cell(tx, ty).flags & (kBuilding | kAnyUnit)) ||
                !canUnitUseSquare(tx, ty, u, u.side, 0)) break;
            if (dx[d] && dy[d] && (!canUnitUseSquare(tx - dx[d], ty, u, u.side, 0) ||
                                    !canUnitUseSquare(tx, ty - dy[d], u, u.side, 0))) break;
            const auto score = distanceSquared(tx * 32 + 16, ty * 32 + 16, px, py);
            if (score <= best) continue;
            if (shell) {
                const auto& team = sides_[u.side];
                bool occupied = false;
                for (int i = team.firstUnit; i >= 0; i = team.nextObject(i)) {
                    const auto& other = team.units[i].maneuver;
                    if (other.until > gameTicks_ && other.x == tx && other.y == ty) { occupied = true; break; }
                }
                if (occupied) continue;
            }
            best = score;
            m.x = tx;
            m.y = ty;
            found = true;
        }
    }
    if (!found) return false;
    m.until = gameTicks_ + (steps > 1 ? 48 : 32);
    m.next = gameTicks_ + 65;
    if (shell) m.evadeAfter = gameTicks_ + (modernMovement_ ? 160 : 55);
    u.routeSteps = u.routeRetryDelay = 0;
    u.mm.repath = 0;
    return true;
}

void World::avoidShell(const Bullet& b) {
    if (multiplayer() || b.side == mySide() || diplomacy(mySide(), b.side) != 1 || b.firerIndex == kNoIndex ||
        b.moveSteps < 3 || !inBounds(b.targetX >> 5, b.targetY >> 5)) return;
    // Lobbed shells and heavy non-homing rockets. Running sideways cannot
    // defeat a homing shot; leave its intended target on its combat order.
    const auto& w = weapon(b.type);
    if (!(b.flags & weapon_flags::kArc) && !((b.flags & weapon_flags::kTrail) && w.range >= 160)) return;
    if (b.flags & (weapon_flags::kFalling | weapon_flags::kDeviator)) return;
    const int radius = std::clamp(int(warheadRadius(b.type)) + 12, 36, 90);
    Side& side = sides_[mySide()];
    for (int i = side.firstUnit; i >= 0; i = side.nextObject(i)) {
        Unit& u = side.units[i];
        // A stationary battery may scatter from a lobbed shell. Leave
        // ambushes, reverse movement and active counter-fire orders intact.
        if (u.maneuver.until || fieldPhase(u) == AttackMove::Ambush || fieldPhase(u) == AttackMove::Reverse) continue;
        if (modernMovement_ && !(b.flags & weapon_flags::kArc)) {
            if (u.state != UnitState::Moving || isAttackMoving(u.side, i)) continue;
        } else if (u.state != UnitState::Idle && u.state != UnitState::Guarding && u.state != UnitState::Moving &&
                   u.state != UnitState::AttackingUnit && u.state != UnitState::AttackingBuilding) continue;
        if (!u.alive || !unitCanTakeOrders(&u, false) || unitTemplate(u).primaryWeapon < 0 ||
            (u.flags & kNotDrawn) || gameTicks_ < u.maneuver.evadeAfter ||
            ((b.flags & weapon_flags::kHoming) && b.homingSide == mySide() && b.homingIndex == i)) continue;
        if (distanceSquared(fixToPixel(u.posX), fixToPixel(u.posY), b.targetX, b.targetY) < radius * radius)
            stepAway(u, b.targetX, b.targetY, radius > 48 ? 2 : 1, true);
    }
}

bool World::tacticalStep(Unit& u) {
    auto& m = u.maneuver;
    const bool battle = u.state == UnitState::AttackingUnit || u.state == UnitState::AttackingBuilding ||
                        u.state == UnitState::Guarding || u.state == UnitState::Idle;
    if ((!battle && u.state != UnitState::Moving) || (u.flags & (kExcluded | kNotDrawn))) {
        m.until = 0;
        return false;
    }
    // A save may have captured an idle soldier midway through a dodge.
    // The transient offset is gone, but the occupied step must complete.
    if (!m.until && u.state == UnitState::Idle && u.posSteps && !(u.flags & kFlying) &&
        unitTemplate(u).primaryWeapon >= 0) {
        unitAdjustState(u, UnitState::Moving);
        u.targetX = u.blockToX;
        u.targetY = u.blockToY;
        return false;
    }
    if ((!modernMovement_ || !tactics::local(*this, u)) && !m.until && battle && u.enemyIndex != kNoIndex && gameTicks_ >= m.next &&
        ((gameTicks_ + u.index) & 3) == 0 && tactics::ranged(tactics::role(*this, u))) {
        const Unit* e = unit(u.enemySide, u.enemyIndex);
        const auto& t = unitTemplate(u);
        if (e && e->alive && !(e->flags & (kExcluded | kCloaked)) && diplomacy(u.side, e->side) == 1 &&
            t.primaryWeapon >= 0 && u.reloadDelay > 0) {
            const int range = int(weapon(t.primaryWeapon).range);
            const int spacing = range * 3 / 5;
            const int px = fixToPixel(e->posX), py = fixToPixel(e->posY);
            if (distanceSquared(fixToPixel(u.posX), fixToPixel(u.posY), px, py) < spacing * spacing)
                stepAway(u, px, py, 1, false);
        }
    }
    if (!m.until) return false;
    if (gameTicks_ >= m.until || !inBounds(m.x, m.y)) {
        m.until = 0;
        u.routeSteps = 0;
        u.mm.repath = 0;
        // Idle has no movement update to finish a half-completed step.
        if (u.state == UnitState::Idle && u.posSteps) {
            unitAdjustState(u, UnitState::Moving);
            u.targetX = u.blockToX;
            u.targetY = u.blockToY;
        }
        return false;
    }
    const int tx = u.targetX, ty = u.targetY;
    u.targetX = m.x;
    u.targetY = m.y;
    if (canFireOnTheMove(u)) aimOnTheMove(u);
    const bool moving = moveUnit(u);
    u.targetX = tx;
    u.targetY = ty;
    if (!moving) {
        m.until = 0;
        u.routeSteps = 0;
        u.mm.repath = 0;
    }
    return true;
}

// Aimed fire (even a miss) and blast damage to a friendly structure are
// separate from a near miss. Never treat the building slot as a squad.
void World::alertBuildingUnderFire(int side, int structure, int px, int py, int shooterSide, int shooter) {
    if (multiplayer() || side != mySide() || shooterSide < 0 || shooterSide >= kMaxSides ||
        shooterSide == side || shooter == kNoIndex || diplomacy(side, shooterSide) != 1) return;
    const Building* b = building(side, structure);
    if (!b || !b->alive || b->state == 17 || (b->flags & building_flags::kSold)) return;
    for (const auto& a : fireAlerts_)
        if (a.structure == structure && a.shooterSide == shooterSide && a.shooter == shooter) return;
    fireAlerts_.push_back({-1, 0, px, py, shooterSide, shooter, 0, 0, structure});
}

// A near miss or a hit on a structure still alerts a watch post. Only
// guards in the impact area react here; troop assistance uses direct alerts.
void World::alertImpact(int px, int py, int radius, int side, int shooter) {
    if (multiplayer() || side < 0 || side >= kMaxSides || side == mySide() || diplomacy(mySide(), side) != 1) return;
    const int reach = std::clamp(radius + 32, 96, 192);
    const Side& own = sides_[mySide()];
    for (int i = own.firstUnit; i >= 0; i = own.nextObject(i)) {
        const Unit& u = own.units[i];
        if (u.state == UnitState::Guarding && distanceSquared(fixToPixel(u.posX), fixToPixel(u.posY), px, py) <= reach * reach) {
            fireAlerts_.push_back({-1, 0, px, py, side, shooter, 0, reach});
            return;
        }
    }
}

void World::respondToFire() {
    const int side = mySide();
    Side& ours = sides_[side];
    std::vector<std::pair<int, int>> nearby;
    auto ready = [&](const Unit& u) {
        if (!u.alive || u.health <= 0 || !unitCanTakeOrders(&u, false) || (u.flags & kNotDrawn)) return false;
        if (u.state != UnitState::Idle && u.state != UnitState::Guarding && u.state != UnitState::Moving) return false;
        const auto& t = unitTemplate(u);
        return t.primaryWeapon >= 0 && !isAircraft(t.specialBehavior) && t.specialBehavior != behaviour::kHarvester &&
               t.specialBehavior != behaviour::kSandworm && t.specialBehavior != behaviour::kEngineer &&
               t.specialBehavior != behaviour::kSaboteur;
    };

    std::optional<Contacts> search;
    std::optional<InfantrySquads> teams;
    std::vector<int> losses;
    for (const auto& a : fireAlerts_) {
        const Unit* hit = unit(side, a.victim);
        if (!hit || hit->bornTick != a.born || hit->state != UnitState::Dead ||
            (a.group >= 1 && a.group <= 10)) continue;
        const auto& t = unitTemplate(*hit);
        if (t.isInfantry && t.primaryWeapon >= 0) losses.push_back(a.victim);
    }
    for (FireAlert a : fireAlerts_) {
        if (diplomacy(side, a.shooterSide) != 1) continue;
        // Shells can outlive their firer. Search nearby known firing positions
        // instead of following a dead slot or selecting a hidden target.
        const Unit* source = unit(a.shooterSide, a.shooter);
        const Building* gun = building(a.shooterSide, a.shooter);
        if (a.impactRadius && !(source && source->alive && source->health > 0 && !(source->flags & kExcluded) &&
                                !unitIsHiddenStealth(*source)) && !(gun && gun->alive && gun->health > 0 && gun->state != 17)) {
            const Unit* guard = nullptr;
            for (int i = ours.firstUnit; i >= 0; i = ours.nextObject(i)) {
                const Unit& u = ours.units[i];
                if (u.state == UnitState::Guarding && ready(u) &&
                    distanceSquared(fixToPixel(u.posX), fixToPixel(u.posY), a.x, a.y) <= a.impactRadius * a.impactRadius) {
                    guard = &u;
                    break;
                }
            }
            if (!guard) continue;
            if (!search) search.emplace(*this, side, false);
            auto* c = search->best(*guard, a.x >> 5, a.y >> 5, [&](const Contact& e) {
                return e.side == a.shooterSide && e.armed &&
                       distanceSquared(e.x, e.y, a.x >> 5, a.y >> 5) <= helpRadius * helpRadius;
            });
            if (!c) continue;
            a.shooter = c->index;
        }
        const Unit* enemy = unit(a.shooterSide, a.shooter);
        gun = enemy ? nullptr : building(a.shooterSide, a.shooter);
        if (enemy) {
            if (!enemy->alive || enemy->state == UnitState::Dead || (enemy->flags & kExcluded) ||
                unitIsHiddenStealth(*enemy) || unitTemplate(*enemy).specialBehavior == behaviour::kSandworm) continue;
        } else {
            if (!gun || !gun->alive || gun->state == 17 || buildingTemplate(*gun).primaryWeapon < 0) continue;
        }
        // One budget for the engagement, not a fresh wave for each projectile.
        // Only the uncommitted rear ranks can be assigned a wing or fill a gap.
        const int ex = enemy ? enemy->blockFromX : gun->tileX;
        const int ey = enemy ? enemy->blockFromY : gun->tileY;
        const int hx = a.x >> 5, hy = a.y >> 5;
        struct Reserve { int gap, lateral, index; };
        std::vector<Reserve> reserve;
        int committed = 0;
        int holding = 0;
        for (int i = ours.firstUnit; i >= 0; i = ours.nextObject(i)) {
            const Unit& u = ours.units[i];
            if (u.alive && (u.state == UnitState::AttackingUnit || u.state == UnitState::AttackingBuilding) &&
                u.enemySide == a.shooterSide && u.enemyIndex == a.shooter &&
                distanceSquared(u.blockToX, u.blockToY, hx, hy) <= helpRadius * helpRadius) ++committed;
        }
        auto engage = [&](Unit& u, bool helper, int wing = 0) {
            auto it = std::find_if(attackMoves_.begin(), attackMoves_.end(), [&](const AttackMove& m) {
                return m.side == side && m.unit == u.index;
            });
            if (it != attackMoves_.end() && (it->responding() || it->sweeping() || it->fieldOrder() || it->phase == AttackMove::Rejoin)) return;
            AttackMove r{side, u.index, u.type, u.targetX, u.targetY, AttackMove::ReturnMove, a.x >> 5, a.y >> 5};
            if (it != attackMoves_.end()) {
                r.destX = it->destX;
                r.destY = it->destY;
                // A reserve taking fire on the temporary post still has
                // the same home position, even if the attacker changes.
                if (it->covering())
                    r.phase = it->phase == AttackMove::CoverGuard ? AttackMove::ReturnGuard : AttackMove::ReturnIdle;
                else
                    r.phase = helper ? AttackMove::AssistAttackMove : AttackMove::ReturnAttackMove;
            } else if (helper) {
                r.phase = AttackMove::AssistMove;
            } else if (u.state == UnitState::Guarding) {
                r.phase = AttackMove::ReturnGuard;
                r.destX = u.rememberX;
                r.destY = u.rememberY;
            } else if (u.state == UnitState::Idle) {
                r.phase = AttackMove::ReturnIdle;
                r.destX = u.blockToX;
                r.destY = u.blockToY;
            }
            // A shot from outside our range can trigger a short approach
            // to a stationary battery. Do not set off after a moving shooter,
            // even if a delayed projectile lands after its departure.
            int aimX = ex, aimY = ey;
            if (!enemy) closestBuildingTile(u.blockFromX, u.blockFromY, *gun, aimX, aimY);
            const bool close = (enemy || modernMovement_) && !canUnitAttackTile(u, aimX, aimY, false);
            if (close && ((enemy && (enemy->posSteps || enemy->state == UnitState::Moving)) ||
                          (modernMovement_ && gameTicks_ < u.maneuver.next) || distanceSquared(aimX, aimY, hx, hy) > 16 * 16)) return;
            if (!unitAdjustState(u, enemy ? UnitState::AttackingUnit : UnitState::AttackingBuilding)) return;
            if (modernMovement_) u.maneuver.until = 0;
            u.maneuver.firingX = close && enemy ? ex : -1;
            u.maneuver.firingY = close && enemy ? ey : -1;
            if (wing && close) {
                // Use a fixed lateral waypoint. Never recompute ranks mid-turn.
                const int dx = aimX - hx, dy = aimY - hy;
                const int span = std::max({1, std::abs(dx), std::abs(dy)});
                const int offset = wing * std::clamp(span / 2 + 2, 3, 6);
                const int x = hx + dx / 2 - dy * offset / span;
                const int y = hy + dy / 2 + dx * offset / span;
                for (int n = 0; n <= 2; ++n) {
                    const int tx = x - n * dx / span, ty = y - n * dy / span;
                    if (!inBounds(tx, ty) || (cell(tx, ty).flags & (kBuilding | kAnyUnit)) ||
                        !canUnitUseSquare(tx, ty, u, side, 0)) continue;
                    bool taken = false;
                    for (int j = ours.firstUnit; j >= 0; j = ours.nextObject(j)) {
                        const auto& p = ours.units[j].maneuver;
                        if (p.until && p.x == tx && p.y == ty) { taken = true; break; }
                    }
                    if (taken) continue;
                    auto& m = u.maneuver;
                    m.x = tx;
                    m.y = ty;
                    m.until = gameTicks_ + 160;
                    u.mm.repath = 0;
                    break;
                }
            }
            u.oldState = UnitState::None;
            u.enemySide = a.shooterSide;
            u.enemyIndex = a.shooter;
            if (it == attackMoves_.end()) attackMoves_.push_back(r);
            else *it = r;
        };

        // Share one proximity snapshot across all alerts this tick.
        const Unit* hit = a.victim >= 0 ? unit(side, a.victim) : nullptr;
        const bool squadHit = hit && hit->bornTick == a.born && unitTemplate(*hit).isInfantry &&
                              !(a.group >= 1 && a.group <= 10);
        if (squadHit && !teams) teams.emplace(*this, losses);
        const bool defending = a.structure != kNoIndex;
        const Building* base = defending ? building(side, a.structure) : nullptr;
        const int support = (defending ? helpRadius : 5) * 32;
        nearby.clear();
        for (int i = ours.firstUnit; i >= 0; i = ours.nextObject(i)) {
            Unit& u = ours.units[i];
            if (!ready(u)) continue;
            int px = a.x, py = a.y;
            if (base) {
                // Measure from the nearest solid tile, including rotated
                // footprints, not from the far corner that took the hit.
                int cx, cy;
                closestBuildingTile(u.tileX(), u.tileY(), *base, cx, cy);
                px = cx * 32 + 16;
                py = cy * 32 + 16;
            }
            const auto d2 = distanceSquared(fixToPixel(u.posX), fixToPixel(u.posY), px, py);
            if (a.victim == -2) {
                if ((u.state == UnitState::Guarding || u.state == UnitState::Idle) && !u.posSteps &&
                    u.enemyIndex == kNoIndex && !isAttackMoving(side, i) && !queuedOrderCount(side, i) &&
                    d2 <= 6 * 32 * 6 * 32 && (!a.group || !u.groupId || u.groupId == a.group))
                    reserve.push_back({int(distanceSquared(u.blockToX, u.blockToY, ex, ey)), 0, i});
                continue;
            }
            if (a.impactRadius && (u.state != UnitState::Guarding || d2 > a.impactRadius * a.impactRadius)) continue;
            const bool squadMate = squadHit && teams->together(a.victim, i);
            if (squadMate || (i == a.victim && u.bornTick == a.born) || (a.group >= 1 && a.group <= 10 && u.groupId == a.group) ||
                ((u.state == UnitState::Idle || u.state == UnitState::Guarding) && d2 <= support * support)) {
                // Troops already in range fire immediately. A moving squad keeps
                // its existing destination. Rank stationary reserves by depth.
                if (!modernMovement_ || squadMate || i == a.victim || u.state == UnitState::Moving || canUnitAttackTile(u, ex, ey, false)) {
                    if (u.state != UnitState::Moving) ++holding;
                    engage(u, false);
                } else if (gameTicks_ >= u.maneuver.next && !isAttackMoving(side, i) &&
                           distanceSquared(u.blockToX, u.blockToY, hx, hy) <= helpRadius * helpRadius) {
                    reserve.push_back({int(distanceSquared(u.blockToX, u.blockToY, ex, ey)),
                        (u.blockToY - hy) * (ex - hx) - (u.blockToX - hx) * (ey - hy), i});
                }
            } else if (u.state == UnitState::Moving) {
                // Infantry can share a cell. Rank by actual distance to the victim.
                constexpr int radiusPx = helpRadius * 32;
                if (d2 <= radiusPx * radiusPx) nearby.emplace_back(int(d2), i);
            }
        }
        if (!reserve.empty()) {
            std::sort(reserve.begin(), reserve.end(), [](const Reserve& a, const Reserve& b) {
                return a.gap != b.gap ? a.gap < b.gap : a.index < b.index;
            });
            const int n = int(reserve.size()) + committed + holding;
            // Fill a casualty's actual tile only if it is clear. No new order
            // for a soldier already firing, in transit, or assigned to repairs.
            if (a.victim == -2) {
                if (!inBounds(hx, hy) || (cell(hx, hy).flags & (kBuilding | kAnyUnit))) continue;
                auto best = reserve.end();
                auto dist = std::int64_t(37);
                for (auto it = reserve.begin(); it != reserve.end(); ++it) {
                    Unit& v = ours.units[it->index];
                    const auto d = distanceSquared(v.blockToX, v.blockToY, hx, hy);
                    if (d < dist && it->gap > distanceSquared(hx, hy, ex, ey) && canUnitUseSquare(hx, hy, v, side, 0))
                        best = it, dist = d;
                }
                if (best != reserve.end()) {
                    Unit& v = ours.units[best->index];
                    const bool guard = v.state == UnitState::Guarding;
                    const int homeX = guard ? v.rememberX : v.blockToX;
                    const int homeY = guard ? v.rememberY : v.blockToY;
                    if (!unitAdjustState(v, UnitState::Guarding)) continue;
                    attackMoves_.push_back({side, v.index, v.type, homeX, homeY,
                                            guard ? AttackMove::CoverGuard : AttackMove::CoverIdle,
                                            a.shooterSide, a.shooter});
                    v.oldState = UnitState::None;
                    v.targetX = v.rememberX = hx;
                    v.targetY = v.rememberY = hy;
                    v.mm.repath = 0;
                }
                continue;
            }
            // Keep a reserve. A small watch post still sends at least one gun.
            int budget = std::max(0, (n + 2) / 3 - committed);
            if (!committed && n >= 10 && (!enemy || (!enemy->posSteps && enemy->state != UnitState::Moving))) {
                for (int k = 0; k < (n + 5) / 15 && budget; ++k) {
                    for (int wing : {-1, 1}) {
                        if (!budget || reserve.empty()) break;
                        auto best = reserve.end();
                        int score = -1000000;
                        for (auto it = reserve.begin() + reserve.size() / 2; it != reserve.end(); ++it) {
                            const Unit& v = ours.units[it->index];
                            if (tactics::ranged(tactics::role(*this, v)) ||
                                std::int64_t(v.health) * 4 < unitTemplate(v).hitPoints) continue;
                            const int value = it->gap + 3 * wing * it->lateral;
                            if (value > score) best = it, score = value;
                        }
                        if (best == reserve.end()) continue;
                        engage(ours.units[best->index], false, wing);
                        reserve.erase(best);
                        --budget;
                    }
                }
            }
            for (const auto& slot : reserve) {
                if (budget-- <= 0) break;
                engage(ours.units[slot.index], false);
            }
        }
        if (nearby.empty()) continue;

        // Count the responders already sent to this fight, even after they
        // move away from the column. A volley must not recruit 10% per hit.
        int sent = 0;
        for (const auto& m : attackMoves_) {
            if (m.side != side || !m.assisting()) continue;
            const Unit* u = unit(side, m.unit);
            if (u && u->alive && u->state != UnitState::Dead &&
                ((u->enemySide == a.shooterSide && u->enemyIndex == a.shooter) ||
                 distanceSquared(m.leashX, m.leashY, a.x >> 5, a.y >> 5) <= helpRadius * helpRadius)) ++sent;
        }
        const int quota = std::max(1, (int(nearby.size()) + sent + 5) / 10);
        const int take = quota - sent;
        if (take <= 0) continue;
        // Stable tie break by unit index. Only sort the small prefix needed.
        std::partial_sort(nearby.begin(), nearby.begin() + take, nearby.end());
        for (int k = 0; k < take; ++k) engage(ours.units[nearby[k].second], true);
    }
    fireAlerts_.clear();
}

// Return true while a record is still needed. A new player command, including
// repair, cancels it through processOrder just like a regular attack-move.
bool World::updateResponse(Unit& u, AttackMove& r) {
    if (u.state == UnitState::MovingAway || u.state == UnitState::AttackingTileOnRoute) return true;
    const bool vsUnit = u.state == UnitState::AttackingUnit;
    if (r.covering()) {
        // Hold the gap only during this engagement. Guarding keeps the
        // replacement on the gap rather than following a retreating enemy.
        if (u.state != UnitState::Guarding) return false;
        const int side = r.leashX, index = r.leashY;
        if (side >= 0 && side < kMaxSides && diplomacy(u.side, side) == 1) {
            if (const Unit* e = unit(side, index)) {
                if (e->alive && e->health > 0 && e->state != UnitState::Dead &&
                    !(e->flags & kExcluded) && !unitIsHiddenStealth(*e) &&
                    distanceSquared(e->blockFromX, e->blockFromY, u.rememberX, u.rememberY) <= helpRadius * helpRadius)
                    return true;
            } else if (const Building* b = building(side, index)) {
                if (b->alive && b->health > 0 && b->state != 17 && buildingTemplate(*b).primaryWeapon >= 0 &&
                    buildingCanAttackTile(*b, u.rememberX, u.rememberY)) return true;
            }
        }
        r.phase = r.phase == AttackMove::CoverGuard ? AttackMove::ReturnGuard : AttackMove::ReturnIdle;
    } else if (vsUnit || u.state == UnitState::AttackingBuilding) {
        if (u.enemySide >= 0 && u.enemySide < kMaxSides && diplomacy(u.side, u.enemySide) == 1) {
            if (vsUnit) {
                const Unit* e = unit(u.enemySide, u.enemyIndex);
                if (e && e->alive && e->health > 0 && e->state != UnitState::Dead &&
                    !(e->flags & kExcluded) && !unitIsHiddenStealth(*e)) {
                    if (canUnitAttackTile(u, e->blockFromX, e->blockFromY, false)) {
                        u.maneuver.firingX = u.maneuver.firingY = -1;
                        if (modernMovement_) u.maneuver.until = 0;
                        return true;
                    }
                    if (!e->posSteps && e->state != UnitState::Moving &&
                        e->blockFromX == u.maneuver.firingX && e->blockFromY == u.maneuver.firingY) return true;
                }
            } else {
                const Building* b = building(u.enemySide, u.enemyIndex);
                if (b && b->alive && b->state != 17) {
                    if (modernMovement_ && u.maneuver.until) {
                        int x, y;
                        closestBuildingTile(u.blockFromX, u.blockFromY, *b, x, y);
                        if (canUnitAttackTile(u, x, y, false)) u.maneuver.until = 0;
                    }
                    return true;
                }
            }
        }
    } else if (u.state != UnitState::Moving && u.state != UnitState::Idle) {
        return false; // Picked up, sent for repairs or otherwise reassigned.
    }

    u.maneuver.firingX = u.maneuver.firingY = -1;
    if (modernMovement_) u.maneuver.until = 0;
    // Modern movement can return even after a one-tile advance and
    // finds a neighbouring stop if the post is occupied. Preserve the
    // original movement mode's adjacent-tile tolerance.
    if (modernMovement_ && (r.phase == AttackMove::ReturnGuard || r.phase == AttackMove::ReturnIdle))
        u.maneuver.next = gameTicks_ + 90;
    // A previously idle unit must finish the occupied step before idling.
    const bool stop = r.phase == AttackMove::ReturnIdle &&
                      distanceSquared(u.blockToX, u.blockToY, r.destX, r.destY) <= (modernMovement_ ? 0 : 2);
    const UnitState next = r.phase == AttackMove::ReturnGuard ? UnitState::Guarding :
                           stop && u.posSteps == 0 ? UnitState::Idle : UnitState::Moving;
    u.oldState = UnitState::None;
    if (!unitAdjustState(u, next)) return false;
    u.enemyIndex = kNoIndex;
    u.enemySide = 0xff;
    u.targetX = stop ? u.blockToX : r.destX;
    u.targetY = stop ? u.blockToY : r.destY;
    if (next == UnitState::Guarding) {
        u.rememberX = r.destX;
        u.rememberY = r.destY;
    }
    if (r.phase == AttackMove::AssistAttackMove || r.phase == AttackMove::ReturnAttackMove) {
        r.phase = 0;
        return true;
    }
    return false; // Plain movement must not start acquiring unrelated targets.
}

// Track a real member near the centre of the squad. An empty centroid can
// lie across a cliff, and the original destination may be obsolete by now.
const Unit* World::squadCentre(const Unit& u) const {
    if (!tactics::local(*this, u) || u.groupId < 1 || u.groupId > 10 || unitTemplate(u).primaryWeapon < 0) return nullptr;
    const auto& side = sides_[u.side];
    auto teammate = [&](const Unit& v) {
        return &v != &u && v.alive && v.groupId == u.groupId && v.health > 0 && unitCanTakeOrders(&v, false) &&
               v.state != UnitState::MovingToRepairPad && v.state != UnitState::Repairing &&
               v.state != UnitState::LeavingRepairPad && unitTemplate(v).primaryWeapon >= 0;
    };
    int x = 0, y = 0, n = 0;
    for (int i = side.firstUnit; i >= 0; i = side.nextObject(i)) {
        const auto& v = side.units[i];
        if (!teammate(v)) continue;
        x += v.blockToX;
        y += v.blockToY;
        ++n;
    }
    if (!n) return nullptr;
    const Unit* anchor = nullptr;
    std::int64_t best = 0;
    for (int i = side.firstUnit; i >= 0; i = side.nextObject(i)) {
        const auto& v = side.units[i];
        if (!teammate(v)) continue;
        const auto d = distanceSquared(x / n, y / n, v.blockToX, v.blockToY);
        if (!anchor || d < best) { best = d; anchor = &v; }
    }
    return anchor;
}

bool World::rejoinSquad(Unit& u, AttackMove& r) {
    if (u.state == UnitState::LeavingRepairPad || u.state == UnitState::LeavingBuilding) return true;
    if (u.state != UnitState::Moving && u.state != UnitState::Idle) return false;
    if (u.state == UnitState::Moving && ((gameTicks_ + u.index) & 15)) return true;
    const auto* peer = squadCentre(u);
    if (!peer || u.groupId != r.leashX || r.leashY >= 12) {
        u.targetX = u.blockToX;
        u.targetY = u.blockToY;
        return false;
    }
    const int x = peer->blockToX, y = peer->blockToY;
    if (distanceSquared(x, y, u.blockToX, u.blockToY) <= 9) {
        if (peer->state == UnitState::Moving && inBounds(peer->targetX, peer->targetY)) {
            if (!unitAdjustState(u, UnitState::Moving)) return false;
            u.oldState = UnitState::None;
            u.enemyIndex = kNoIndex;
            u.targetX = r.destX = peer->targetX;
            u.targetY = r.destY = peer->targetY;
            r.phase = 0;
            return std::any_of(attackMoves_.begin(), attackMoves_.end(), [&](const AttackMove& other) {
                return other.side == u.side && other.unit == peer->index && other.phase == 0;
            });
        }
        u.oldState = UnitState::None;
        unitAdjustState(u, UnitState::Guarding);
        u.targetX = u.rememberX = u.blockToX;
        u.targetY = u.rememberY = u.blockToY;
        return false;
    }
    // A squad still on the march may have left the pad's original rally flag far behind.
    if (u.state == UnitState::Idle) ++r.leashY;
    if (u.state == UnitState::Moving && distanceSquared(x, y, r.destX, r.destY) <= 2) return true;
    int bx = x, by = y;
    if (!findFreeAdjacentSquare(x, y, u, u.side, bx, by, 0)) { bx = x; by = y; }
    if (!unitAdjustState(u, UnitState::Moving)) return false;
    u.oldState = UnitState::None;
    u.enemyIndex = kNoIndex;
    u.targetX = r.destX = bx;
    u.targetY = r.destY = by;
    return true;
}

void World::updateAttackMoves() {
    // Build at most one contact list per active sweep mode.
    std::optional<Contacts> sweep[2];
    auto continueSweep = [&](Unit& u, AttackMove& r) {
        if (multiplayer() || u.side != mySide()) return false;
        if (u.state == UnitState::MovingAway || u.state == UnitState::AttackingTileOnRoute) return true;
        if (u.state != UnitState::Idle && u.state != UnitState::Moving &&
            u.state != UnitState::AttackingUnit && u.state != UnitState::AttackingBuilding) return false;
        const bool fog = r.phase==AttackMove::SweepFog || r.phase==AttackMove::MarchFog || r.phase==AttackMove::FocusFog;
        if (r.marching() && u.state==UnitState::Moving && u.enemyIndex==kNoIndex) {
            r.leashX=u.blockFromX; r.leashY=u.blockFromY;
        }
        if (tactics::airDefender(*this, u)) {
            const auto* current = unit(u.enemySide, u.enemyIndex);
            const bool tracking = current && (current->flags & kFlying) && u.state == UnitState::AttackingUnit &&
                tactics::hostileAircraft(*this, u.side, *current) && tactics::airReach(*this, u, *current);
            if (tracking && (u.reloadDelay || !tactics::inbound(*this, u.side, *current))) return true;
            if (tracking || (gameTicks_ & 7) == (unsigned(u.index) & 7)) {
                if (const auto* air = tactics::intercept(*this, u)) {
                    if (tracking && current == air) return true;
                    if (!unitAdjustState(u, UnitState::AttackingUnit)) return false;
                    u.enemySide = air->side;
                    u.enemyIndex = air->index;
                    return true;
                }
            }
        }
        // Do not scan all contacts for every travelling unit on every tick.
        if (r.marching() && u.state==UnitState::Moving && u.enemyIndex==kNoIndex &&
            u.targetX==r.destX && u.targetY==r.destY && (gameTicks_ & 3)) return true;
        // Batch scans for idle groups. A queued follow-up takes precedence.
        if (!r.marching() && u.state == UnitState::Idle && u.enemyIndex == kNoIndex && (gameTicks_ & 7))
            return !queuedOrderCount(u.side, u.index);
        auto& contacts = sweep[fog];
        if (!contacts) {
            contacts.emplace(*this, u.side, fog);
            const Side& own = sides_[u.side];
            for (int i = own.firstUnit; i >= 0; i = own.nextObject(i)) {
                const auto& a = own.units[i];
                if (a.alive && a.health>0 && a.state!=UnitState::Dead)
                    if (Contact* c = contacts->find(a.enemySide, a.enemyIndex)) ++c->assigned;
            }
        }
        // One shared current-sight snapshot per mode and tick. A lost target must
        // pass the same checks as a new one, including slot kind and visibility.
        const int x=r.marching()?r.leashX:r.destX, y=r.marching()?r.leashY:r.destY;
        auto* current=contacts->find(u.enemySide,u.enemyIndex);
        const bool valid=current && u.state==(current->building ? UnitState::AttackingBuilding : UnitState::AttackingUnit)
            && contacts->covers(u,*current,x,y,r.focused());
        // Stagger reassignment and preserve a step already in progress.
        if (valid && ((gameTicks_ & 15)!=(unsigned(u.index)&15) || u.posSteps)) return true;
        Contact* c=contacts->nearbyTarget(u,x,y,r.focused(),valid?current:nullptr);
        if (valid && c==current) return true;
        if (current && current->assigned>0) --current->assigned;
        if (c) {
            if (!unitAdjustState(u, c->building ? UnitState::AttackingBuilding : UnitState::AttackingUnit)) return false;
            u.targetX = u.blockToX;
            u.targetY = u.blockToY;
            u.enemySide = c->side;
            u.enemyIndex = c->index;
            ++c->assigned;
            return true;
        }
        u.enemyIndex = kNoIndex;
        if (r.marching()) {
            const bool arrived=u.state==UnitState::Idle && u.targetX==r.destX && u.targetY==r.destY;
            if (!arrived && (u.blockFromX!=r.destX || u.blockFromY!=r.destY)) {
                if (u.state==UnitState::Moving && u.targetX==r.destX && u.targetY==r.destY) return true;
                if (!unitAdjustState(u,UnitState::Moving)) return false;
                u.targetX=r.destX; u.targetY=r.destY; u.oldState=UnitState::None;
                return true;
            }
            r.phase=fog ? AttackMove::SweepFog : AttackMove::Sweep;
            r.destX=u.blockToX; r.destY=u.blockToY;
        }
        u.targetX = u.blockToX;
        u.targetY = u.blockToY;
        if (u.state != UnitState::Idle) unitAdjustState(u, u.posSteps ? UnitState::Moving : UnitState::Idle);
        return !queuedOrderCount(u.side, u.index);
    };
    auto field = [&](Unit& u, AttackMove& a) {
        if (multiplayer() || u.side != mySide() || !inBounds(a.destX,a.destY) ||
            !unitCanTakeOrders(&u,false) || queuedOrderCount(u.side,u.index)) return false;
        if (a.phase == AttackMove::Reverse) return u.state == UnitState::Moving;
        if (a.phase == AttackMove::Perimeter) {
            if (!inBounds(a.leashX,a.leashY) || !perimeterMember(u)) return false;
            // Idle units engage in weapon range. Recall a displaced defender
            // to its own post instead of chasing a raider back to its base.
            if ((gameTicks_ & 7) != (unsigned(u.index) & 7)) return true;
            const int d=distanceSquared(u.blockFromX,u.blockFromY,a.destX,a.destY);
            if (d==0 && !u.posSteps) return true;
            if (u.state==UnitState::Moving && u.targetX==a.destX && u.targetY==a.destY) return true;
            if (d<=2 && !canUnitUseSquare(a.destX,a.destY,u,u.side,0)) return true;
            if (unitAdjustState(u,UnitState::Moving)) {
                u.enemyIndex=kNoIndex;
                u.targetX=a.destX; u.targetY=a.destY;
            }
            return true;
        }
        if (a.phase == AttackMove::Escort) {
            const Unit* h = unit(u.side,a.leashX);
            if (!h || !h->alive || h->health <= 0 || h->state == UnitState::Dead ||
                unitTemplate(*h).specialBehavior != behaviour::kHarvester) return false;
            if ((gameTicks_ & 7) != (unsigned(u.index) & 7) || (h->flags & kCarried)) return true;
            const int x = h->blockToX, y = h->blockToY;
            if (!inBounds(x,y) || distanceSquared(x,y,u.blockFromX,u.blockFromY) <= 5) return true;
            int tx = x, ty = y;
            if (findFreeAdjacentSquare(x,y,u,u.side,tx,ty,0) &&
                (u.state != UnitState::Moving || tx != u.targetX || ty != u.targetY) &&
                unitAdjustState(u,UnitState::Moving)) {
                u.enemyIndex = kNoIndex;
                u.targetX = tx; u.targetY = ty;
            }
            return true;
        }
        if (a.phase == AttackMove::Sector && !inBounds(a.leashX,a.leashY)) return false;
        if (a.phase == AttackMove::Sector && (gameTicks_ & 7) && u.enemyIndex == kNoIndex) return true;
        if (!sweep[1]) sweep[1].emplace(*this,u.side,true);
        auto& contacts = *sweep[1];
        if (a.phase == AttackMove::Ambush) {
            if (u.posSteps) return true;
            auto* c = contacts.best(u,u.blockFromX,u.blockFromY,[&](const Contact& t) {
                return !t.building && canUnitAttackTile(u,t.x,t.y,false);
            });
            if (!c) return true;
            const auto& gun = unitTemplate(u);
            const int facing = getFacing(fixToPixel(u.posX),fixToPixel(u.posY),c->x*32+16,c->y*32+16);
            if (gun.primaryWeaponUseBarrel) rotateTurret(u,facing);
            else rotateBody(u,facing);
            const auto reach = std::int64_t(weapon(gun.primaryWeapon).range) * 3 / 4;
            if (distanceSquared(u.blockFromX,u.blockFromY,c->x,c->y)*1024 > reach*reach) return true;
            // One trigger on a shared anchor releases the whole squad on
            // this simulation tick. Normal turn/reload limits still apply.
            for (auto& other : attackMoves_) {
                if (other.phase != AttackMove::Ambush || other.side != a.side ||
                    other.destX != a.destX || other.destY != a.destY) continue;
                auto* member = unit(other.side,other.unit);
                if (!member || member->state == UnitState::Dead) continue;
                other.phase = AttackMove::SweepFog;
                if (canUnitAttackTile(*member,c->x,c->y,false) && unitAdjustState(*member,UnitState::AttackingUnit)) {
                    member->enemySide = c->side;
                    member->enemyIndex = c->index;
                }
            }
            return true;
        }
        auto inside = [&](int x,int y) { return x >= a.destX && x <= a.leashX && y >= a.destY && y <= a.leashY; };
        auto* c = contacts.best(u,u.blockFromX,u.blockFromY,[&](const Contact& t) {
            return !t.building && inside(t.x,t.y);
        },contacts.find(u.enemySide,u.enemyIndex));
        if (c) {
            if (u.state != UnitState::AttackingUnit || u.enemyIndex != c->index || u.enemySide != c->side) {
                if (!unitAdjustState(u,UnitState::AttackingUnit)) return false;
                u.enemySide = c->side; u.enemyIndex = c->index;
            }
            return true;
        }
        u.enemyIndex = kNoIndex;
        if (u.state == UnitState::AttackingUnit || (!inside(u.blockFromX,u.blockFromY) && u.state != UnitState::Moving)) {
            if (!unitAdjustState(u,UnitState::Moving)) return false;
            u.targetX = (a.destX+a.leashX)/2;
            u.targetY = (a.destY+a.leashY)/2;
        }
        return true;
    };
    for (std::size_t i = 0; i < attackMoves_.size();) {
        AttackMove& r = attackMoves_[i];
        Unit* u = unit(r.side, r.unit);
        bool keep = u && u->alive && u->state != UnitState::Dead && u->type == r.type;
        if (keep && r.fieldOrder()) {
            keep = field(*u,r);
        } else if (keep && r.phase == AttackMove::Rejoin) {
            keep = rejoinSquad(*u, r);
        } else if (keep && r.sweeping()) {
            keep = continueSweep(*u, r);
        } else if (keep && (r.responding() || r.covering())) {
            keep = updateResponse(*u, r);
        } else if (keep) {
            auto resume = [&] {
                if (!unitAdjustState(*u, UnitState::Moving)) {
                    keep = false;
                    return;
                }
                u->oldState = UnitState::None;
                u->targetX = r.destX;
                u->targetY = r.destY;
                u->enemyIndex = kNoIndex;
                r.phase = 0;
            };
            const bool onSlot = static_cast<std::uint32_t>(u->index & 7) == (gameTicks_ & 7);
            switch (u->state) {
            case UnitState::Moving:
                if (r.phase == 1) resume();  // the target is gone (attack state ended at its tile)
                else if (onSlot && !unitIsHiddenStealth(*u)) attackMoveAcquire(*u, r);
                break;
            case UnitState::AttackingTileOnRoute:  // the original's own detours (state 10 / 9)
            case UnitState::MovingAway:
                break;
            case UnitState::AttackingUnit:
            case UnitState::AttackingBuilding: {
                if (r.phase == 0) {
                    r.phase = 1;
                    r.leashX = u->blockFromX;
                    r.leashY = u->blockFromY;
                }
                // Continue to the ordered ground point instead of following
                // an automatically acquired target out of weapon range.
                if (u->state == UnitState::AttackingUnit && tactics::local(*this, *u)) {
                    const Unit* e = unit(u->enemySide, u->enemyIndex);
                    if (e && (e->posSteps || e->state == UnitState::Moving) &&
                        !tactics::inEngagementRange(*this, *u, *e)) {
                        resume();
                        break;
                    }
                }
                const int dx = u->blockFromX - r.leashX, dy = u->blockFromY - r.leashY;
                if (dx * dx + dy * dy > kAttackMoveLeash * kAttackMoveLeash) resume();  // chased too far
                break;
            }
            case UnitState::Idle:  // arrived (or the route gave up): guard there, ProcessOrder case 5
                if (unitAdjustState(*u, UnitState::Guarding)) {
                    u->oldState = UnitState::None;
                    u->rememberX = u->blockToX;
                    u->rememberY = u->blockToY;
                    u->enemyIndex = kNoIndex;
                }
                keep = false;
                break;
            default:  // guarding already, carried, repairing ...: no longer attack-moving
                keep = false;
                break;
            }
        }
        if (keep) ++i;
        else attackMoves_.erase(attackMoves_.begin() + static_cast<std::ptrdiff_t>(i));
    }
}

}  // namespace d2k::game
