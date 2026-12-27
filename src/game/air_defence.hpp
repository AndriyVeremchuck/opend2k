#pragma once
#include "game/tactics.hpp"

namespace d2k::game::tactics {
inline bool airDefender(const World& w, const Unit& u) {
    return !w.multiplayer() && w.unitTemplate(u).primaryWeapon >= 0 && role(w, u) == Role::Rocket;
}
// Scripted reinforcement and starport flights use the protected-delivery
// flags even while in range. Do not lift immunity on other mission units.
inline bool transport(const World& w, const Unit& e) {
    const auto kind = w.unitTemplate(e).specialBehavior;
    return (e.flags & unit_flags::kFlying) &&
           (kind == behaviour::kCarryall || (kind == behaviour::kFrigate && (e.flags & 0x800)));
}
inline bool deliveryFlight(const World& w, const Unit& e) {
    return !w.multiplayer() && (e.flags & 0x800) && transport(w,e);
}
inline bool hostileAircraft(const World& w, int viewer, const Unit& e) {
    if (!(e.flags & unit_flags::kFlying) || !e.alive || e.state == UnitState::Dead || e.health <= 0 ||
        (e.flags & (unit_flags::kGone | unit_flags::kNotDrawn | unit_flags::kCloaked)) ||
        ((e.flags & unit_flags::kInvulnerable) && !deliveryFlight(w,e)) ||
        w.diplomacy(viewer, e.side) != 1 || !w.inBounds(e.tileX(), e.tileY()) ||
        (viewer == w.mySide() && (w.shroudOf(viewer, e.tileX(), e.tileY()) & 15) == 1) ||
        w.unitIsHiddenStealth(e)) return false;
    return w.unitTemplate(e).specialBehavior == behaviour::kOrnithopter || transport(w,e);
}
// Infantry rockets need time to turn before a fast overflight. Only
// extend the envelope against aircraft, never the ground weapon or sight.
inline bool airReach(const World& w, const Unit& u, const Unit& e) {
    if (w.weaponReaches(u, e.tileX(), e.tileY())) return true;
    if (!w.modernMovement() || !w.unitTemplate(u).isInfantry || !airDefender(w,u)) return false;
    const int dx = e.tileX() - u.blockFromX, dy = e.tileY() - u.blockFromY;
    return 4 * (dx*dx + dy*dy) <= 11*11; // 5.5 tiles
}
inline bool inEngagementRange(const World& w, const Unit& u, const Unit& e) {
    return (e.flags & unit_flags::kFlying) ? airReach(w,u,e)
                                          : w.weaponReaches(u,e.blockFromX,e.blockFromY);
}
// Reserve targets using missiles already in flight. Do not count a gun
// that merely turned towards an aircraft, or reassign a missile mid-flight.
inline int inbound(const World& w, int side, const Unit& target) {
    const auto& own = w.sides()[side];
    int n = 0;
    for (int i = own.firstBullet; i >= 0; i = own.nextObject(i)) {
        const auto& shot = own.bullets[i];
        if ((shot.flags & weapon_flags::kHoming) && shot.homingSide == target.side &&
            shot.homingIndex == target.index) ++n;
    }
    return n;
}
inline const Unit* intercept(const World& w, const Unit& u) {
    if (!airDefender(w, u)) return nullptr;
    const Unit* best = nullptr;
    int score = 0;
    for (int s = 0; s < kMaxSides; ++s) {
        if (w.diplomacy(u.side, s) != 1) continue;
        const auto& side = w.sides()[s];
        for (int i = side.firstUnit; i >= 0; i = side.nextObject(i)) {
            const auto& e = side.units[i];
            if (!hostileAircraft(w, u.side, e) || !airReach(w,u,e)) continue;
            const int dx = e.tileX() - u.blockFromX, dy = e.tileY() - u.blockFromY;
            // Prefer bombers over transports, then split a salvo among
            // comparable threats. A loaded transport comes before an empty one.
            const int priority = !transport(w,e) ? 0 : (e.flags & unit_flags::kCarried) ? 1 : 2;
            const int rank = priority * 10000 + dx*dx + dy*dy + 40 * std::min(100, inbound(w,u.side,e));
            if (!best || rank < score) { best = &e; score = rank; }
        }
    }
    return best;
}
} // namespace d2k::game::tactics
