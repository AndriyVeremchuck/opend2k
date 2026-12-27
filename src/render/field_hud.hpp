#pragma once
// R20-R26. Pure local presentation state. Do not serialize, issue orders,
// or expose the post-battle army history while a battle is running.
#include "game/world.hpp"
#include "render/fog_view.hpp"
#include "render/radar_detail.hpp"
#include <SDL3/SDL_rect.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace d2k::render {
struct FieldHud {
    struct Bearing {
        float x, y, dx, dy;
        std::uint32_t tick;
    };
    struct Contact {
        float x, y;
        std::uint32_t tick;
    };
    struct Event {
        enum Kind { Fire, Worm, Loss, BaseLoss };
        Kind kind;
        Contact location;
    };
    struct Sample {
        std::uint32_t tick;
        std::array<int, game::kMaxSides> count{};
    };
    struct Link {
        SDL_FRect box;
        float x, y;
    };

    std::vector<Bearing> attacks, worms;
    std::unordered_map<int, Contact> seen;
    std::vector<Event> journal;
    std::vector<Sample> history;
    std::uint32_t last = UINT32_MAX, sampleStep = 125;
    int offset = 0;
    bool collapsed = false, pressed = false;
    SDL_FRect panel{}, title{}, objective{};
    std::vector<Link> links;
    static bool inside(const SDL_FRect& r, float x, float y) {
        return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
    }
    void clearButtons() {
        links.clear();
        panel = title = objective = {};
    }
    void note(Event::Kind kind, float x, float y, std::uint32_t tick) {
        // Coalesce a volley or a moving worm into one location.
        for (const auto& e : journal)
            if (e.kind == kind && tick - e.location.tick < 125 &&
                std::hypot(x - e.location.x, y - e.location.y) < 192.f) return;
        if (journal.size() == 32) journal.erase(journal.begin());
        journal.push_back({kind, {x, y, tick}});
        if (offset) offset = std::min(int(journal.size()) - 1, offset + 1);
    }
    // Enemy direction is inferred from projectile trajectories aimed at
    // local assets. Retain a unit vector, never a hidden launch position.
    void incoming(float x, float y, float dx, float dy, std::uint32_t tick) {
        const float len = std::hypot(dx, dy);
        if (len < 1) return;
        note(Event::Fire, x, y, tick);
        Bearing mark{x, y, dx / len, dy / len, tick};
        for (auto& a : attacks) {
            if (std::hypot(a.x - x, a.y - y) < 56 && a.dx * mark.dx + a.dy * mark.dy > .85f) {
                a = mark;
                return;
            }
        }
        if (attacks.size() == 16) attacks.erase(attacks.begin());
        attacks.push_back(mark);
    }
    // Count only direct, unambiguous vanilla win requirements. Extended
    // scripts and branching wins keep their own briefing and live totals.
    struct Progress { int done = 0, total = 0; };
    static Progress progress(const game::World& w, const formats::MisFile& mission, int me) {
        if (mission.extended || w.skirmish || w.playAs() || w.multiplayer()) return {};
        Progress p;
        for (const auto& e : mission.events) {
            if (e[13] != 10) continue;
            if (p.total || !e[12] || e[12] > 12) return {};
            for (int i = 0; i < e[12]; ++i) {
                const auto ci = e[19 + i];
                if (ci >= mission.conditions.size() || e[33 + i]) return {};
                const auto& c = mission.conditions[ci];
                const int side = c[24];
                if (side >= game::kMaxSides) return {};
                if (c[25] == 5) p.done += !w.buildingsExist(side);
                else if (c[25] == 6) p.done += !w.unitsExist(side);
                else if (c[25] == 8 && e[12] == 1) {
                    const auto& own = w.sides()[me];
                    const auto& rules = w.rulesExt();
                    const auto target = unsigned(c[8]) | (unsigned(c[9]) << 8) | (unsigned(c[10]) << 16) | (unsigned(c[11]) << 24);
                    if (target == 0 || target > 2147483647U) return {};
                    auto credit = std::int64_t(own.cash) + own.spice;
                    if (rules.grantedStart && rules.grantedStart == own.startingCredits)
                        credit = std::min(credit, std::int64_t(rules.grantedStart) - game::RulesExt::campaignBonus + own.spiceHarvested);
                    p = {int(std::clamp<std::int64_t>(credit, 0, target)), int(target)};
                    continue;
                } else return {};
                ++p.total;
            }
        }
        return p;
    }
    void sample(const game::World& w, bool ended) {
        const auto now = w.gameTicks();
        if (!history.empty() && (now == history.back().tick || (!ended && now - history.back().tick < sampleStep))) return;
        if (history.size() == 256) {
            for (std::size_t i = 1; i < 128; ++i) history[i] = history[2 * i];
            history.resize(128);
            sampleStep *= 2;
        }
        Sample row{now};
        for (int s = 0; s < game::kMaxSides; ++s) {
            const auto& side = w.sides()[s];
            for (int i = side.firstUnit; i >= 0; i = side.nextObject(i)) {
                const auto& u = side.units[i];
                if (!u.alive || u.health <= 0 || u.state == game::UnitState::Dead) continue;
                const auto& t = w.unitTemplate(u);
                if (t.specialBehavior != game::behaviour::kSandworm && (t.primaryWeapon >= 0 || t.secondaryWeapon >= 0))
                    ++row.count[s];
            }
        }
        history.push_back(row);
    }
    void update(const game::World& w, int me, bool ended) {
        if (w.multiplayer()) return;
        const auto now = w.gameTicks();
        if (last != UINT32_MAX && now < last) *this = {};
        sample(w, ended);
        if (last == now || ended) return;
        std::erase_if(attacks, [now](const auto& a) { return now - a.tick >= 38; });
        for (const auto& shot : w.shotEvents()) {
            const auto fired = shot.tick + std::uint32_t(std::max(shot.delay, 0));
            if (fired > now || (last != UINT32_MAX && fired <= last) || shot.side < 0 || shot.side >= game::kMaxSides ||
                !radar::enemyContact(w, me, shot.side) || shot.dstX < 0 || shot.dstY < 0 ||
                !w.inBounds(shot.dstX / 32, shot.dstY / 32)) continue;
            int owner = -1, id = -1;
            if ((w.unitAt(shot.dstX, shot.dstY, owner, id, false) && owner == me) ||
                (w.buildingAt(shot.dstX / 32, shot.dstY / 32, owner, id) && owner == me))
                incoming(float(shot.dstX), float(shot.dstY), float(shot.srcX - shot.dstX), float(shot.srcY - shot.dstY), fired);
        }
        const auto* fog = currentFog();
        auto visible = [&](int x, int y) {
            return w.inBounds(x, y) && radar::visible(w.shroudOf(me, x, y)) &&
                   (fog ? fog->visible(x, y) : radar::SightScope::sees(x, y));
        };
        worms.clear();
        for (int s = 0; s < game::kMaxSides; ++s) {
            const auto& side = w.sides()[s];
            if (me == s) {
                for (int i = side.firstBuilding; i >= 0; i = side.nextObject(i)) {
                    const auto& b = side.buildings[i];
                    if (b.alive && b.state == 17) note(Event::BaseLoss, b.tileX * 32.f + 16, b.tileY * 32.f + 16, now);
                }
            }
            for (int i = side.firstUnit; i >= 0; i = side.nextObject(i)) {
                const auto& u = side.units[i];
                if (!u.alive) continue;
                const float x = float(game::fixToPixel(u.posX)), y = float(game::fixToPixel(u.posY));
                if (s == me) {
                    if (u.state == game::UnitState::Dead) note(Event::Loss, x, y, now);
                    continue;
                }
                if (radar::absent(u) || (u.flags & game::unit_flags::kCloaked) || !visible(u.tileX(), u.tileY())) continue;
                if (w.unitTemplate(u).specialBehavior == game::behaviour::kSandworm) {
                    const float a = (u.facing & 31) * .19634954f;
                    worms.push_back({x, y, std::sin(a), -std::cos(a), now});
                    note(Event::Worm, x, y, now);
                } else if (radar::enemyContact(w, me, s)) {
                    seen[s * game::kMaxObjectsUnlimited + i] = {x, y, now};
                }
            }
        }
        std::erase_if(seen, [&](const auto& entry) {
            const auto& p = entry.second;
            return now - p.tick >= 250 || (p.tick != now && visible(int(p.x / 32), int(p.y / 32)));
        });
        last = now;
    }
};
}  // namespace d2k::render
