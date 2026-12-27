#pragma once
#include "game/world.hpp"
#include "game/mortar.hpp"
#include <string_view>

namespace d2k::game::tactics {

// Local template names are independent of the language and the model pack.
enum class Role { Infantry, Rocket, Armour, Artillery, Other };
inline Role role(const World& w, const Unit& u) {
    const auto& t = w.unitTemplate(u);
    const std::string_view name(w.rules().templates->bin.unitNames[u.type]);
    if (name.find("TROOPER") != name.npos || name.find("MISSILE TANK") != name.npos) return Role::Rocket;
    if (name.find("SIEGE TANK") != name.npos || name == "DEVIATOR" || name == "SONIC TANK") return Role::Artillery;
    if (mortar::armed(w.rules().templates->bin,t)) return Role::Artillery;
    if (t.isInfantry) return Role::Infantry;
    return name.find("TANK") != name.npos ? Role::Armour : Role::Other;
}
inline bool ranged(Role role) { return role == Role::Rocket || role == Role::Artillery; }
inline bool local(const World& w, const Unit& u) { return !w.multiplayer() && u.side == w.mySide(); }

} // namespace d2k::game::tactics
