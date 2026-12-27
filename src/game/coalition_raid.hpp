#pragma once

#include "formats/mis.hpp"
#include <algorithm>

namespace d2k::game {

// Coalition of Nobles, New Enemies 13. Append ordinary one-shot events so
// saves retain consumed caches and the original cutscene indices stay stable.
// Use the mission's own (already relocated) repair pads and extraction flag.
inline bool prepareCoalitionRaid(formats::MisFile& m) {
    auto& events = m.extEvents;
    const auto& conditions = m.extConditions;
    if (!m.extended || events.size() != 95 || conditions.size() != 38 ||
        events[35][13] != 19 || events[35][15] != 33 || events[35][12] != 4 ||
        conditions[33][25] != 9 || events[68][13] != 10 || events[92][13] != 11 ||
        conditions[34][25] != 1 || conditions[34][24] != 2 || conditions[34][27] != 14)
        return false;
    constexpr int targets[] = {58, 44, 57, 49};
    for (int i = 0; i < 4; ++i) {
        const auto& c = conditions[29 + i];
        if (c[25] != 0 || c[24] != 3 + i || c[26] != targets[i] ||
            events[35][19 + i] != 29 + i || !events[35][33 + i]) return false;
    }
    for (int i = 0; i < 3; ++i) {
        const auto& c = conditions[26 + i];
        const auto& heal = events[69 + 3 * i];
        if (c[25] != 14 || c[24] != 2 || c[4] != 1 || c[0] != c[2] || c[1] != c[3] ||
            heal[13] != 51 || heal[19] != 26 + i) return false;
    }
    auto append = [&](int type, int side, int condition) -> auto& {
        auto& e = events.emplace_back();
        e[12] = 1; // one condition
        e[13] = static_cast<std::uint8_t>(type);
        e[15] = static_cast<std::uint8_t>(side);
        e[19] = static_cast<std::uint8_t>(condition);
        e[46] = 1; // EF_AUTO_BLOCK
        return e;
    };
    for (int pad : {26, 27, 28}) {
        auto& e = append(18, 2, pad); // ET_UNIT_SPAWN
        e[0] = conditions[pad][0];
        e[4] = conditions[pad][1];
        e[14] = 6;
        std::fill_n(e.begin() + 47, e[14], 14); // Deviators
    }
    // Only the four defeated garrisons stand down. The experimental
    // weapon and its test subjects belong to separate sides (0 and 1).
    for (int side = 3; side <= 6; ++side) {
        auto& e = append(2, side, 33); // ET_ALLEGIANCE
        e[16] = 2; // Lassoki
        e[17] = 2; // neutral
        e[18] = 1; // mutual
    }
    m.extendedEvents = static_cast<int>(events.size());
    return true;
}
} // namespace d2k::game
