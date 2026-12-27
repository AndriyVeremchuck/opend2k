#pragma once

#include "formats/templates.hpp"
#include "game/world.hpp"
#include <string_view>

namespace d2k::render3d {

// IDs shared with infantryCloth in shaders.hlsl. Use the rules and internal
// template names so translations and house-specific model choices don't matter.
inline int infantryRole(const formats::TemplatesBin& bin, int type) {
    if (type < 0 || type >= formats::kMaxUnitTypes || !bin.units[type].isInfantry) return 0;
    const auto behaviour = bin.units[type].specialBehavior;
    const std::string_view name(bin.unitNames[type]);
    const auto has = [&](std::string_view s) { return name.find(s) != std::string_view::npos; };
    if (behaviour == game::behaviour::kEngineer || has("ENGINEER")) return 1;
    // The visible campaign variant has no Fremen behaviour flag.
    if (behaviour == game::behaviour::kFremen || name == "FR NON STEALTH" || has("FREMEN")) return 5;
    if (behaviour == game::behaviour::kSardaukar || has("SARDAUKAR")) return 6;
    if (behaviour == game::behaviour::kSaboteur || has("SABOTEUR")) return 7;
    if (behaviour == game::behaviour::kThumper || has("THUMPER")) return 8;
    if (has("TROOPER")) return 3;
    if (has("GRENADIER")) return 4;
    return 2; // Light infantry
}

} // namespace d2k::render3d
