#pragma once
#include "game/world.hpp"
#include <array>


namespace d2k::game {
struct PalaceSalvo {
    struct Hit { int x, y; };
    std::array<Hit, 40> hits;
    int count = 0;
};
PalaceSalvo projectPalaceSalvo(const formats::WeaponTemplate& weapon, Random& rng, int x, int y, int width, int height);
}  // namespace d2k::game
