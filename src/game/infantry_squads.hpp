#pragma once
#include "game/tactics.hpp"
#include <algorithm>
#include <vector>

namespace d2k::game {
// A snapshot of nearby rifle and rocket teams. Use simulation tiles and
// slot order so rendering interpolation and save/load cannot change a team.
// Never write the player's numbered control groups or issue movement orders.
class InfantrySquads {
    std::vector<int> leader_;
public:
    static bool eligible(const World& w, const Unit& u) {
        const bool player = u.side == w.mySide();
        if (w.multiplayer() || (!player && !w.modernAi()) || !u.alive || u.health <= 0 ||
            (player && u.groupId >= 1 && u.groupId <= 10) || u.state == UnitState::Dead ||
            u.state == UnitState::LeavingBuilding || u.state == UnitState::Infiltrating ||
            (u.flags & (unit_flags::kExcluded | unit_flags::kNotDrawn))) return false;
        const auto& t = w.unitTemplate(u);
        return t.isInfantry && t.primaryWeapon >= 0;
    }
    explicit InfantrySquads(const World& w, const std::vector<int>& justHit = {}, int owner = -1) {
        if (owner < 0) owner = w.mySide();
        const auto& side = w.sides()[owner];
        std::vector<int> infantry;
        for (int i = side.firstUnit; i >= 0; i = side.nextObject(i))
            if (eligible(w, side.units[i])) infantry.push_back(i);
        // A lethal first hit must reach the same four peers as a glancing
        // one. These slots participate in this alert snapshot only.
        infantry.insert(infantry.end(), justHit.begin(), justHit.end());
        if (infantry.size() < 2) return;
        std::sort(infantry.begin(), infantry.end());
        infantry.erase(std::unique(infantry.begin(), infantry.end()), infantry.end());
        auto byX = infantry;
        auto x = [&](int i) { return int(side.units[i].blockFromX); };
        std::sort(byX.begin(), byX.end(), [&](int a, int b) { return x(a) < x(b); });
        leader_.assign(side.poolSize(), -1);
        std::vector<std::pair<int,int>> near;
        // Give a central soldier a chance to form a full team before a
        // soldier at the edge can claim a partial team from that same pool.
        for (bool full : {true, false}) for (int i : infantry) {
            if (leader_[i] >= 0) continue;
            const auto& centre = side.units[i];
            near.clear();
            auto it = std::lower_bound(byX.begin(), byX.end(), x(i)-3,
                                       [&](int index, int left) { return x(index) < left; });
            for (; it != byX.end() && x(*it) <= x(i)+3; ++it) {
                const int j = *it;
                if (i == j || leader_[j] >= 0) continue;
                const auto& peer = side.units[j];
                // AI group IDs own marching, defence and flanking orders.
                if (owner != w.mySide() && centre.groupId != peer.groupId) continue;
                const int dx = centre.blockFromX - peer.blockFromX, dy = centre.blockFromY - peer.blockFromY;
                const int d = dx * dx + dy * dy;
                if (d <= 9) near.emplace_back(d, j);
            }
            if (near.empty() || (full && near.size() < 4)) continue;
            std::sort(near.begin(), near.end());
            leader_[i] = i;
            auto rocket = [&](int j) { return tactics::role(w,side.units[j]) == tactics::Role::Rocket; };
            int slots[2] = {2, 3};
            --slots[rocket(i)];
            int count = 1;
            // Fill the preferred roles first, then use the nearest available
            // soldiers. Rebuilding the snapshot also fills casualties.
            for (bool flexible : {false, true}) {
                for (const auto& candidate : near) {
                    if (count == 5) break;
                    const int j = candidate.second;
                    if (leader_[j] >= 0) continue;
                    int& left = slots[rocket(j)];
                    if (!flexible && !left) continue;
                    --left;
                    leader_[j] = i;
                    ++count;
                }
            }
        }
    }
    bool together(int i, int j) const {
        return i >= 0 && j >= 0 && i < int(leader_.size()) && j < int(leader_.size()) &&
               leader_[i] >= 0 && leader_[i] == leader_[j];
    }
    static void select(World& w, const Unit& clicked) {
        if (clicked.side != w.mySide() || !eligible(w, clicked)) return;
        const InfantrySquads teams(w);
        auto& side = w.sides()[clicked.side];
        for (int i = side.firstUnit; i >= 0; i = side.nextObject(i))
            if (teams.together(i, clicked.index)) side.units[i].selected = true;
    }
};
} // namespace d2k::game
