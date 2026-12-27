#pragma once
#include "formats/mis.hpp"

namespace d2k::game {
// Some community .MIS files use extra palette indices as house IDs.
// Never use those bytes as indices into the eight technology columns.
// Known aliases: https://forum.dune2k.com/topic/28572-dune-2000-inspirational-review-video-2020-learning-how-to-mapmod-d2k/page/3/
// For undocumented indices use the low three bits, with a standard
// Atreides fallback for out-of-range non-house palette entries.
constexpr int campaignHouse(int code) {
    if (code >= 0 && code < formats::kMaxSides) return code;
    switch (code) {
    case 9: case 132: case 154: case 196: case 210: return 0;
    case 71: return 1;
    default: return (code & 7) == 7 ? 0 : (code & 7);
    }
}
// Approximate the common custom colours with the renderer's normal ramps.
// Unsupported colours keep the preset of the resolved faction.
constexpr std::uint32_t campaignRgb(int code) {
    switch (code) {
    case 32: case 33: case 34: case 35: case 38: case 65: case 70: return 0x94603c;
    case 9: case 132: return 0x408bee;
    case 154: return 0x3cb3c4;
    case 98: case 101: return 0xcd3831;
    case 130: case 131: return 0x65bf58;
    case 166: case 193: case 194: case 196: return 0x494957;
    default: return 0;
    }
}
// Some missions reuse colour 9 for multiple technologies. Use a
// side-specific starport objective when it disambiguates the alias.
// In these classic scenarios the existence test names type 46 or 47,
// not the shared production group. Never rewrite the objective itself.
inline int campaignSideHouse(const formats::MisFile& mission, std::size_t side) {
    const auto code = mission.houseId[side];
    if (code == 9 && !mission.extended) {
        bool atreides = false, harkonnen = false;
        for (const auto& c : mission.conditions) {
            if (c[25] != 0 || c[24] != side) continue;
            atreides |= c[26] == 46;
            harkonnen |= c[26] == 47;
        }
        if (harkonnen && !atreides) return 1;
    }
    return campaignHouse(code);
}
inline int normalizeCampaignHouses(formats::MisFile& mission) {
    int count = 0;
    for (std::size_t side = 0; side < mission.houseId.size(); ++side) {
        auto& h = mission.houseId[side];
        if (h < formats::kMaxSides) continue;
        h = static_cast<std::uint8_t>(campaignSideHouse(mission, side));
        ++count;
    }
    return count;
}
// An extended *record count* is optional. Several community campaigns fit
// in 64/48 slots but still use extended filters and initially disabled timers.
// Promote before rim expansion so coordinates are shifted exactly once.
inline bool useCommunityEvents(formats::MisFile& m) {
    if (m.extended) return false;
    bool needed = false;
    // Leave (3) opens scripted gates in compact missions such as Coalition of Nobles.
    // Vanilla ignores it, leaving the walls intact after their control turret falls.
    for (const auto& e : m.events) needed |= e[13] == 3 || e[13] > 20;
    for (auto& c : m.conditions) needed |= c[25] > 9;
    if (!needed) return false;
    m.extEvents = m.events;
    m.extConditions = m.conditions;
    m.extendedEvents = static_cast<int>(m.events.size());
    m.extendedConditions = static_cast<int>(m.conditions.size());
    m.extended = true;
    return true;
}
} // namespace d2k::game
