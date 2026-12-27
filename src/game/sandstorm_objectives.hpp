#pragma once
#include "formats/mis.hpp"

namespace d2k::game {
// WoA Sandstorm H6/O6 ship with base checks and announcements, but no
// terminal events. Preserve the authored messages and reinforcement schedule.
inline bool restoreSandstormObjectives(formats::MisFile& mission, int player) {
    auto& c = mission.conditions;
    auto& e = mission.events;
    if (mission.extended || (player != 1 && player != 2) ||
        c.size() != (player == 1 ? 19u : 17u) || e.size() != (player == 1 ? 17u : 14u))
        return false;
    for (const auto& event : e)
        if (event[13] == 10 || event[13] == 11) return false;
    // Imperial capital, Imperial outpost, Guild capital, Guild outpost.
    constexpr int bases[] = {1, 4, 6, 9};
    constexpr int owners[] = {3, 5, 0, 4};
    for (int i = 0; i < 4; ++i)
        if (c[bases[i]][25] != 5 || c[bases[i]][24] != owners[i]) return false;
    const auto ready = static_cast<std::uint8_t>(c.size());
    auto& timer = c.emplace_back();
    timer[25] = 3;
    timer[0] = 32; // tick > 32, after two full sweeps of the side-presence cache
    for (int type : {5, 6}) {
        auto& gone = c.emplace_back();
        gone[24] = static_cast<std::uint8_t>(player);
        gone[25] = static_cast<std::uint8_t>(type);
    }
    auto& loss = e.emplace_back();
    loss[13] = 11;
    loss[12] = 3;
    for (int i = 0; i < 3; ++i) loss[19 + i] = static_cast<std::uint8_t>(ready + i);
    auto& victory = e.emplace_back();
    victory[13] = 10;
    victory[12] = 5;
    victory[19] = ready;
    for (int i = 0; i < 4; ++i) victory[20 + i] = static_cast<std::uint8_t>(bases[i]);
    return true;
}
} // namespace d2k::game
