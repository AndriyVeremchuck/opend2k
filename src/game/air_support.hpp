#pragma once
#include "game/air_defence.hpp"
#include "game/infantry_squads.hpp"
#include <optional>

namespace d2k::game::tactics {
inline bool availableGun(const World& w, const Unit& u) {
    return u.alive && u.health > 0 && !u.posSteps && !(u.flags & (unit_flags::kExcluded | unit_flags::kNotDrawn)) &&
        (u.state == UnitState::Guarding || u.state == UnitState::Idle) && w.unitTemplate(u).primaryWeapon >= 0 &&
        !w.unitIsHiddenStealth(u);
}
inline bool groundTarget(const World& w, const Unit& u) {
    return u.alive && u.health > 0 && u.state != UnitState::Dead && !w.unitIsHiddenStealth(u) &&
        !(u.flags & (unit_flags::kExcluded | unit_flags::kNotDrawn | unit_flags::kCloaked | unit_flags::kInvulnerable));
}
// Assist from the current post without claiming CAI groups, rally points
// or the move orders of a marching wave.
inline int supportInfantry(World& w, int side) {
    if (!w.modernAi() || w.multiplayer() || w.isHuman(side)) return 0;
    auto& own = w.sides()[side];
    std::optional<InfantrySquads> teams;
    int responding = 0;
    for (int i = own.firstUnit; i >= 0; i = own.nextObject(i)) {
        const auto& hit = own.units[i];
        if (hit.lastAttacked > 1 || hit.attackerIndex == kNoIndex || hit.attackerSide >= kMaxSides ||
            w.diplomacy(side,hit.attackerSide) != 1 || !InfantrySquads::eligible(w, hit)) continue;
        const Unit* attacker = w.unit(hit.attackerSide, hit.attackerIndex);
        const Building* turret = w.building(hit.attackerSide, hit.attackerIndex);
        if (attacker ? !groundTarget(w,*attacker) :
            (!turret || turret->state == 17 || w.buildingTemplate(*turret).specialBehavior != building_behaviour::kTurret)) continue;
        if (!teams) teams.emplace(w, std::vector<int>{}, side);
        if (!teams->together(i,i)) continue;
        const int x = attacker ? attacker->tileX() : turret->tileX, y = attacker ? attacker->tileY() : turret->tileY;
        for (int j = own.firstUnit; j >= 0; j = own.nextObject(j)) {
            Unit& peer = own.units[j];
            if (!teams->together(i,j) || !availableGun(w,peer) || peer.enemyIndex != kNoIndex ||
                !w.weaponReaches(peer,x,y)) continue;
            peer.enemySide = hit.attackerSide;
            peer.enemyIndex = hit.attackerIndex;
            ++responding;
        }
    }
    return responding;
}

// Keep the same base across the preparation and launch checks. Prefer a
// production or power target close to the current army objective.
inline const Building* raidObjective(const World& w, int side, int enemy) {
    if (w.multiplayer() || !w.modernAi() || enemy < 0 || enemy >= kMaxSides ||
        w.diplomacy(side, enemy) != 1) return nullptr;
    const auto& base = w.sides()[enemy];
    const auto& army = w.modernArmy(side);
    const Building* best = nullptr;
    int score = 0;
    for (int i = base.firstBuilding; i >= 0; i = base.nextObject(i)) {
        const auto& b = base.buildings[i];
        const auto& t = w.buildingTemplate(b);
        if (!b.alive || b.health <= 0 || b.state == 17 || (b.flags & building_flags::kSold) ||
            t.specialBehavior == building_behaviour::kConcrete || t.specialBehavior == building_behaviour::kWall) continue;
        const int d = army.targetSide == enemy ? std::abs(b.tileX-army.targetX) + std::abs(b.tileY-army.targetY) : 0;
        const int rank = int(t.costBuild) - 35*d;
        if (!best || rank > score) { best = &b; score = rank; }
    }
    return best;
}

inline int coverRaid(World& w, int side, int enemy) {
    const Building* objective = raidObjective(w,side,enemy);
    if (!objective) return 0;
    const auto& other = w.sides()[enemy];
    auto& own = w.sides()[side];
    const int cx = (objective->tileX + objective->maxX)/2, cy = (objective->tileY + objective->maxY)/2;
    int sent = 0;
    int allocated[4]{};
    auto cover = [&](int index, int x, int y) {
        if ((x-cx)*(x-cx) + (y-cy)*(y-cy) > 64) return;
        for (int j = own.firstUnit; j >= 0 && sent < 4; j = own.nextObject(j)) {
            auto& gun = own.units[j];
            if (!availableGun(w, gun) || !w.weaponReaches(gun,x,y) ||
                std::find(allocated, allocated + sent, j) != allocated + sent) continue;
            const Unit* current = w.unit(gun.enemySide,gun.enemyIndex);
            if (current && (current->flags & unit_flags::kFlying)) continue;
            allocated[sent] = j;
            gun.enemySide = enemy;
            gun.enemyIndex = index;
            ++sent;
        }
    };
    for (int i = other.firstBuilding; i >= 0 && sent < 4; i = other.nextObject(i)) {
        const auto& b = other.buildings[i];
        const auto& t = w.buildingTemplate(b);
        const auto aa = [&](int k) { return k >= 0 && w.rules().templates->bin.weapons[k].antiAircraft; };
        if (b.alive && b.health > 0 && b.state != 17 && !(b.flags & building_flags::kSold) &&
            t.specialBehavior == building_behaviour::kTurret && (aa(t.primaryWeapon) || aa(t.secondaryWeapon)))
            cover(i,b.tileX,b.tileY);
    }
    for (int i = other.firstUnit; i >= 0 && sent < 4; i = other.nextObject(i)) {
        const auto& e = other.units[i];
        if (groundTarget(w,e) && !e.posSteps && airDefender(w,e)) cover(i,e.tileX(),e.tileY());
    }
    return sent;
}
} // namespace d2k::game::tactics
