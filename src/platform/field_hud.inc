// R20-R26. Included by session.cpp within d2k::platform. No widget input
// or history collection in a network game, replay or preset preview.
bool Session::fieldHudEnabled() const {
    static const bool enabled = [] {
        const char* e = std::getenv("D2K_FIELD_HUD");
        return e && e[0] == '1' && !e[1];
    }();
    return enabled && world_ && !world_->multiplayer() && !net_ && !replay_ &&
           !cfg_.presetPreview && !classicUi() && !classicPeek() && !phone_;
}

bool Session::handleFieldHud(const SDL_Event& e) {
    auto& h = fieldHud_;
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT && h.pressed) {
        h.pressed = false;
        return true;
    }
    if (!fieldHudEnabled() || paused_ || cheatsOpen_ || myEndState() != game::GameEnd::None) return false;
    if (e.type == SDL_EVENT_MOUSE_WHEEL && h.inside(h.panel, e.wheel.mouse_x, e.wheel.mouse_y)) {
        const float scroll = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y;
        h.offset = std::clamp(h.offset + int(scroll > 0) - int(scroll < 0), 0, std::max(0, int(h.journal.size()) - 1));
        return true;
    }
    if (e.type != SDL_EVENT_MOUSE_BUTTON_DOWN || e.button.button != SDL_BUTTON_LEFT) return false;
    const float x = e.button.x, y = e.button.y;
    if (!h.inside(h.panel, x, y)) return false;
    h.pressed = true;
    if (h.inside(h.title, x, y)) h.collapsed = !h.collapsed;
    else if (h.inside(h.objective, x, y) && hasBriefing()) {
        setPaused(true);
        openBriefing();
        briefingFromHud_ = true;
    } else for (const auto& link : h.links) {
        if (!h.inside(link.box, x, y)) continue;
        glideViewOn(link.x, link.y);
        break;
    }
    return true;
}

void Session::drawFieldHud(Ui& ui, int height) {
    using render::tr;
    using render::Colour;
    auto& h = fieldHud_;
    h.clearButtons();
    if (!fieldHudEnabled() || paused_ || cheatsOpen_) return;
    const auto& w = *world_;
    const bool ended = myEndState() != game::GameEnd::None;
    h.update(w, playerSide_, ended);
    const auto now = w.gameTicks();
    const auto& own = w.sides()[playerSide_];
    const float k = std::clamp(ppp_, 1.f, 2.f);
    SDL_BlendMode oldBlend;
    SDL_GetRenderDrawBlendMode(r_, &oldBlend);
    SDL_SetRenderDrawBlendMode(r_, SDL_BLENDMODE_BLEND);
    auto colour = [&](Colour c) { SDL_SetRenderDrawColor(r_, c.r, c.g, c.b, c.a); };
    auto project = [&](float x, float y, SDL_FPoint& p) {
        if (view3d()) return view3d()->worldToScreen(x, y, 0, p.x, p.y);
        p = {(x - cam_.x) * cam_.zoom, (y - cam_.y) * cam_.zoom};
        return true;
    };
    auto ring = [&](float x, float y, float radius, Colour ink, int segments, bool dashed) {
        colour(ink);
        SDL_FPoint prev{};
        bool on = false;
        for (int i = 0; i <= segments; ++i) {
            float a = 6.2831853f * i / segments;
            SDL_FPoint v;
            const float wx = x + radius * std::cos(a), wy = y + radius * std::sin(a);
            const bool here = wx >= 0 && wy >= 0 && wx < w.width() * 32 && wy < w.height() * 32 && project(wx, wy, v);
            if (here && on && (!dashed || i % 4 != 0)) SDL_RenderLine(r_, prev.x, prev.y, v.x, v.y);
            if (here) prev = v;
            on = here;
        }
    };
    auto arrow = [&](const auto& mark, Colour ink) {
        SDL_FPoint a, b;
        if (!project(mark.x, mark.y, a) || !project(mark.x + mark.dx * 20, mark.y + mark.dy * 20, b)) return;
        const float d = std::hypot(b.x - a.x, b.y - a.y);
        if (d < .01f) return;
        const float x = (b.x - a.x) * k / d, y = (b.y - a.y) * k / d;
        const SDL_FPoint head{a.x + 39 * x, a.y + 39 * y};
        const SDL_FPoint chevron[]{{head.x - 9 * x + 6 * y, head.y - 9 * y - 6 * x}, head,
                                   {head.x - 9 * x - 6 * y, head.y - 9 * y + 6 * x}};
        colour({20, 12, 7, 200});
        SDL_RenderLine(r_, a.x + 16 * x, a.y + 16 * y + 1, head.x, head.y + 1);
        colour(ink);
        SDL_RenderLine(r_, a.x + 16 * x, a.y + 16 * y, head.x, head.y);
        SDL_RenderLines(r_, chevron, 3);
    };
    if (!ended) {
        // Keep presentation separate from simulation. Never expose unobserved salvage.
        if (w.dustStorm()) {
            const SDL_FRect veil{0,0,float(viewW_),float(viewH_)};
            colour({220,141,64,30});
            SDL_RenderFillRect(r_,&veil);
            for (unsigned i=0;i<140;++i) {
                const auto seed=i*2654435761u;
                const float x=float((seed+now*(6+i%7))%unsigned(std::max(1,viewW_)));
                const float y=float(((seed>>11)+now/2)%unsigned(std::max(1,viewH_)));
                colour({255,213,135,Uint8(34+(i%6)*7)});
                SDL_RenderLine(r_,x,y,x+7+(i%25),y+1.5f);
            }
        }
        const auto& scrap=w.salvage();
        for (size_t j=0;j+3<scrap.size();j+=4) {
            int x=scrap[j],y=scrap[j+1];
            if (!w.observed(playerSide_,x,y) || !render::radar::visible(w.shroudOf(playerSide_,x,y))) continue;
            SDL_FPoint p{};
            if (!project(x*32.f+16,y*32.f+16,p)) continue;
            const SDL_FPoint diamond[]={{p.x,p.y-5*k},{p.x+4*k,p.y},{p.x,p.y+5*k},{p.x-4*k,p.y},{p.x,p.y-5*k}};
            colour({242,198,101,192});
            SDL_RenderLines(r_,diamond,5);
        }
        for (int i=own.firstUnit;i>=0;i=own.nextObject(i)) {
            const auto& u=own.units[i];
            if (!u.selected || render::radar::absent(u) || w.unitTemplate(u).isInfantry ||
                (u.flags & game::unit_flags::kFlying) || std::int64_t(u.health)*4>=w.unitTemplate(u).hitPoints) continue;
            ring(u.blockFromX*32.f+16,u.blockFromY*32.f+16,17,{246,101,52,195},24,true);
        }
        const auto& templates = data_->templates.bin;
        int rings = 0;
        auto reach = [&](const auto& t, float x, float y, int bonus) {
            if (t.primaryWeapon < 0 || t.primaryWeapon >= formats::kMaxWeapons || rings >= 12) return;
            auto radius = templates.weapons[t.primaryWeapon].range;
            if (t.secondaryWeapon >= 0 && t.secondaryWeapon < formats::kMaxWeapons)
                radius = std::max(radius, templates.weapons[t.secondaryWeapon].range);
            if (radius == 0) return;
            ring(x, y, float(game::veterancy::reach(radius, bonus)), {113, 228, 224, 166}, 96, true);
            ++rings;
        };
        for (int i = own.firstBuilding; i >= 0; i = own.nextObject(i)) {
            const auto& b = own.buildings[i];
            if (!b.selected || !b.alive || b.health <= 0 || b.state == 17) continue;
            const auto& t = w.buildingTemplate(b);
            reach(t, game::fixToPixel(b.posX) + 16.f, game::fixToPixel(b.posY) - t.artHeight + 16.f, 0);
        }
        for (int i = own.firstUnit; i >= 0 && rings < 12; i = own.nextObject(i)) {
            const auto& u = own.units[i];
            if (u.selected && !render::radar::absent(u))
                reach(w.unitTemplate(u), u.blockFromX * 32.f + 16, u.blockFromY * 32.f + 16, w.veteranBonuses(u).range);
        }
        for (const auto& a : h.attacks)
            arrow(a, {255, 68, 44, Uint8(255 * (38 - (now - a.tick)) / 38)});
        for (const auto& worm : h.worms) {
            const auto phase = now % 40;
            ring(worm.x, worm.y, 26 + phase * 1.4f, {255, 186, 77, Uint8(225 - 5 * phase)}, 42, false);
            arrow(worm, {255, 199, 105, 248});
        }
        for (const auto& [id, last] : h.seen) {
            if (last.tick == now) continue;
            SDL_FPoint p;
            if (!project(last.x, last.y, p)) continue;
            const float d = 7 * k;
            const SDL_FPoint ghost[]{{p.x, p.y - d}, {p.x + d, p.y}, {p.x, p.y + d}, {p.x - d, p.y}, {p.x, p.y - d}};
            colour({255, 139, 85, Uint8(155 * (250 - (now - last.tick)) / 250)});
            SDL_RenderLines(r_, ghost, 5);
        }
    }

    render::setUiLanguage(uiTextLanguage(settings_));
    Ui::ModernScope modern(ui);
    const float scale = std::clamp(Ui::bodyScaleFor(outW_, outH_) * .84f, .85f, 2.1f);
    const float pad = 8 * k, line = ui.textHeight(scale) + 6 * k;
    const float width = std::min(420 * scale, viewW_ - 4 * pad);
    const int available = int((height - command_->topBarH() - 5 * pad) / line);
    if (width < 140 || available < 1) {
        SDL_SetRenderDrawBlendMode(r_, oldBlend);
        return;
    }
    const int events = std::clamp(std::min(int(h.journal.size()) - h.offset, available - 4), 0, 4);
    const int rows = std::min(available, ended ? 8 : h.collapsed ? 1 : 4 + events);
    const SDL_FRect panel{pad * 1.5f, height - rows * line - 3 * pad, width, rows * line + 2 * pad};
    constexpr Colour amber{255, 194, 100, 255}, white{246, 234, 202, 255}, dim{181, 202, 193, 255};
    auto fill = [&](const SDL_FRect& box, Colour ink) { colour(ink); SDL_RenderFillRect(r_, &box); };
    fill(panel, {18, 20, 21, 220});
    fill({panel.x, panel.y, 2 * k, panel.h}, amber);
    auto row = [&](int i, const std::string& text, Colour ink, bool active = false) {
        if (i >= rows) return SDL_FRect{};
        SDL_FRect rc{panel.x + pad, panel.y + pad + line * i, width - 2 * pad, line};
        if (active && h.inside(rc, mouseX_, mouseY_)) fill(rc, {130, 81, 30, 142});
        ui.text(ui.ellipsize(text, rc.w - 6 * k, scale), rc.x + 3 * k, rc.y + 3 * k, ink, scale);
        return rc;
    };
    auto time = [](unsigned ticks) {
        char buf[24];
        std::snprintf(buf, sizeof buf, "%02u:%02u", ticks / 1500, ticks / 25 % 60);
        return std::string(buf);
    };
    h.panel = panel;
    if (ended) {
        row(0, tr("Battle report"), amber);
        row(1, render::trf("Units lost %d / destroyed %d", own.unitsLost, own.unitsKilled), white);
        row(2, render::trf("Buildings lost %d / destroyed %d", own.buildingsLost, own.buildingsKilled), white);
        row(3, own.unitsLost ? render::trf("Spice %d / K:D %.2f", own.spiceHarvested, double(own.unitsKilled) / own.unitsLost)
                              : render::trf("Spice %d / No unit losses", own.spiceHarvested), dim);
        const game::Unit* best = nullptr;
        for (int i = own.firstUnit; i >= 0; i = own.nextObject(i)) {
            const auto& u = own.units[i];
            if (u.alive && u.health > 0 && u.experience && (!best || best->experience < u.experience)) best = &u;
        }
        if (best) row(4, std::string(tr("Most experienced survivor")) + "   " + sidebar_->unitName(w, best->type) +
                        "   " + std::to_string(best->experience), white);
        else row(4, render::trf("Units produced %d", own.unitsBuilt), white);
        if (rows >= 8 && h.history.size() > 1) {
            const auto first = h.history.front().tick;
            const auto span = h.history.back().tick - first;
            int maximum = 1;
            for (const auto& point : h.history)
                for (int n : point.count) maximum = std::max(maximum, n);
            row(5, render::trf("Armed units by house / peak %d", maximum), amber);
            const float y = panel.y + panel.h - pad;
            fill({panel.x + pad, y - line * 1.9f, width - 2 * pad, line * 1.9f}, {7, 11, 13, 202});
            for (int s = 0; s < game::kMaxSides; ++s) {
                const auto c = sideRgb(s);
                colour({c.r, c.g, c.b, 248});
                SDL_FPoint previous{};
                int count = 0;
                for (const auto& point : h.history) {
                    const float x = panel.x + pad + (width - 2 * pad) * float(point.tick - first) / span;
                    SDL_FPoint p{x, y - line * 1.8f * point.count[s] / maximum};
                    if (point.tick != first && (count || point.count[s])) SDL_RenderLine(r_, previous.x, previous.y, p.x, p.y);
                    previous = p;
                    count = point.count[s];
                }
            }
        }
    } else {
        h.title = row(0, std::string(h.collapsed ? "+  " : "-  ") + tr("Mission") + "   " + time(now) +
                      (w.hudTimer() < 0 ? "" : "   /   " + time(unsigned(w.hudTimer()))), amber, true);
        if (!h.collapsed) {
            buildBriefing();
            auto goal = briefingText_;
            for (const char* key : {"Завдання:", "Ціль:", "Objective:", "Objectives:", "Задача:"}) {
                const auto where = goal.find(key);
                if (where != std::string::npos) { goal.erase(0, where + std::strlen(key)); break; }
            }
            if (const auto nl = goal.find('\n'); nl != std::string::npos) goal.resize(nl);
            if (goal.empty()) goal = tr(w.skirmish ? "Destroy enemy bases" : "Mission briefing");
            const auto progress = h.progress(w, data_->mission, playerSide_);
            if (progress.total) goal = std::to_string(progress.done) + "/" + std::to_string(progress.total) + "   " + goal;
            h.objective = row(1, goal, white, !briefingText_.empty());
            int allies = 0, active = 0;
            for (int i = 0; i < game::kMaxSides; ++i) {
                if (i == playerSide_ || w.diplomacy(playerSide_, i) != 0 || !(w.buildingsExist(i) || w.unitsExist(i))) continue;
                ++allies;
                if (w.buildingsExist(i)) ++active;
            }
            row(2, render::trf("Kills %d / spice %d / allies %d (%d bases)", own.unitsKilled, own.spiceHarvested, allies, active), dim);
            row(3, std::string(tr("Combat log")) + "   " + std::to_string(h.journal.size()) +
                (h.offset ? "  +" + std::to_string(h.offset) : ""), amber);
            for (int i = 0; i < events; ++i) {
                const auto& e = h.journal[h.journal.size() - 1 - i - h.offset];
                const auto& p = e.location;
                using E = render::FieldHud::Event;
                const char* kind = e.kind == E::Fire ? "Incoming fire" : e.kind == E::Worm ? "Worm sighted" :
                                   e.kind == E::Loss ? "Unit lost" : "Structure lost";
                const auto target = time(p.tick) + "   " + tr(kind) + "   [" + std::to_string(int(p.x / 32)) +
                                    ", " + std::to_string(int(p.y / 32)) + "]";
                h.links.push_back({row(4 + i, target, e.kind == E::Worm ? amber : white, true), p.x, p.y});
            }
        }
    }
    SDL_SetRenderDrawBlendMode(r_, oldBlend);
}
