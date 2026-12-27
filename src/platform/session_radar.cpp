// Input and tool row for the zoomable overview. All coordinates here are
// output pixels. The simulation sees only the final world target of an order.
#include "platform/session.hpp"
#include "render/compact_style.hpp"
#include "render/large_radar.hpp"
#include "render/minimap.hpp"
#include "render/phone_hud.hpp"
#include "render/ui_text.hpp"

#include <algorithm>
#include <cmath>

namespace d2k::platform {
namespace {
enum Tool { Minus, Plus, Fit, Follow, Count };
bool inside(float x, float y, const SDL_FRect& r) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
}  // namespace

bool Session::zoomableRadar() const { return world_ && !classicUi() && minimap_ && minimap_->large() && minimapArea_.w > 0 && minimapLive(); }

SDL_FRect Session::radarToolRect(int button) const {
    const auto& m = minimapArea_;
    const float h = phone_ ? std::max(28.f * ppp_, std::min(m.w / 4, 36.f * ppp_)) : skin_->px(19);
    const float gap = std::max(1.f, std::round(h * .085f));
    const float y = m.y + m.h + (phone_ ? gap : skin_->px(compactSidebar_ ? 2 : 7));
    // Give translations of Follow extra width. On touch screens avoid
    // shrinking the two +/- targets when the HUD is collapsed.
    const float pitch = std::min(m.w * .24f, std::max(m.w * .19f, h + gap));
    const float last = std::round(2 * pitch + (m.w - 2 * pitch) * .405f);
    const float cuts[] = {0, std::round(pitch), std::round(2 * pitch), last, m.w + gap};
    return {m.x + cuts[button], y, cuts[button + 1] - cuts[button] - gap, h};
}

int Session::radarToolAt(float x, float y) const {
    if (!zoomableRadar() || (phone_ && hud_->inDrawer(x, y))) return -1;
    for (int i = 0; i < Count; ++i)
        if (inside(x, y, radarToolRect(i))) return i;
    return -1;
}

void Session::drawRadarTools() {
    if (!zoomableRadar()) return;
    auto& radar = *minimap_->large();
    const auto& view = radar.view;
    using Skin = render::UiSkin;
    using State = Skin::State;
    const int hot = radarToolAt(mouseX_, mouseY_);
    for (int i = 0; i < Count; ++i) {
        const auto rc = radarToolRect(i);
        const bool disabled = (i == Minus && view.zoom() <= 1) || (i == Plus && view.zoom() >= view.maxZoom());
        const bool lit = (i == Fit && view.zoom() <= 1) || (i == Follow && view.following() && view.zoom() > 1);
        const auto state = disabled ? State::Disabled : lit ? State::Lit : hot == i ? State::Hot : State::Normal;
        if (phone_) skin_->fill(rc, {10, 8, 6, 166});
        render::compact::button(*skin_, rc, Skin::Icon::None, state);
        const auto ink = disabled ? render::Colour{153, 138, 116, 255} : lit ? render::compact::kAmber : render::compact::kIvory;
        if (i == Minus || i == Plus) {
            const float length = std::round(std::min(rc.w, rc.h) * .44f);
            const float t = std::max(1.0f, std::round(length * .16f));
            auto bar = [&](float w, float h) {
                skin_->fill({std::round(rc.x + (rc.w - w) * .5f), std::round(rc.y + (rc.h - h) * .5f), w, h}, ink);
            };
            bar(length, t);
            if (i == Plus) bar(t, length);
        } else {
            auto text = rc;
            const float pad = std::round(rc.h * .08f);
            text.x += pad;
            text.w -= 2 * pad;
            render::compact::centre(*skin_, text, render::tr(i == Fit ? "Fit" : "Follow"), ink, std::min(skin_->ts(), rc.h * .057f));
        }
    }
    if (!padPanel_ || !radar.aim.active) return;
    const auto aim = view.project(radar.aim.tile.x, radar.aim.tile.y);
    const auto p = minimap_->orientation().project(aim.x, aim.y);
    const float t = std::max(1.f, skin_->px(1));
    const float x = float(std::round(p.x)), y = float(std::round(p.y));
    for (float a : {2.f, 1.f}) {
        const render::Colour ink = a > 1 ? render::Colour{16, 11, 6, 225} : render::Colour{255, 215, 136, 255};
        const float side = (5 + a) * t;
        skin_->outline({x - side, y - side, side * 2, side * 2}, ink, (2 * a - 1) * t);
        skin_->fill({x - a * t, y - a * t, 2 * a * t, 2 * a * t}, ink);
    }
}

void Session::cancelRadarDrag() {
    minimapDrag_ = false;
    if (minimap_ && minimap_->large()) minimap_->large()->pointer = {};
}

bool Session::handleRadarEvent(const SDL_Event& e) {
    if (!minimap_->large()) {
        if (e.type != SDL_EVENT_MOUSE_WHEEL || !minimapLive() ||
            !inside(e.wheel.mouse_x, e.wheel.mouse_y, minimapArea_) ||
            (phone_ && hud_->inDrawer(e.wheel.mouse_x, e.wheel.mouse_y))) return false;
        const float delta = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y;
        minimap_->zoomAt(std::exp2(std::clamp(delta, -6.f, 6.f) * .5), e.wheel.mouse_x, e.wheel.mouse_y);
        return true;
    }
    auto& radar = *minimap_->large();
    auto& view = radar.view;
    if (!zoomableRadar()) {
        radar.pointer = {};
        return false;
    }
    if (e.type == SDL_EVENT_MOUSE_WHEEL && inside(e.wheel.mouse_x, e.wheel.mouse_y, minimapArea_)) {
        const float delta = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y;
        const auto p = minimap_->orientation().inverse(e.wheel.mouse_x, e.wheel.mouse_y);
        view.zoomAt(std::exp2(std::clamp(delta, -6.f, 6.f) * .5), p.x, p.y);
        return true;
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        const float x = e.button.x, y = e.button.y;
        const int tool = radarToolAt(x, y);
        if (tool >= 0) {
            if (e.button.button == SDL_BUTTON_LEFT) {
                const auto& r = view.destination();
                if (tool == Fit) view.fit();
                else if (tool == Follow) view.setFollowing(view.zoom() <= 1 || !view.following());
                else view.zoomAt(tool == Plus ? 2 : .5, r.x + r.w * .5, r.y + r.h * .5);
                hudActiveNs_ = SDL_GetTicksNS();
            }
            return true;
        }
        if (e.button.button == SDL_BUTTON_LEFT && inside(x, y, minimapArea_) && (SDL_GetModState() & SDL_KMOD_ALT)) {
            // Alt-drag pans the magnified overview. Plain drag moves the camera.
            hudActiveNs_ = SDL_GetTicksNS();
            const auto& turn = minimap_->orientation();
            const auto p = turn.inverse(x, y);
            return radar.pointer.start(view, p.x, p.y, std::max(3.f, ppp_ * 4) / turn.scale) || !view.contains(p.x, p.y);
        }
    }
    if (!radar.pointer.held()) return false;
    if (e.type == SDL_EVENT_MOUSE_MOTION) {
        const auto p = minimap_->orientation().inverse(e.motion.x, e.motion.y);
        radar.pointer.move(view, p.x, p.y);
        return true;
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT) {
        const float x = e.button.x, y = e.button.y;
        const auto p = minimap_->orientation().inverse(x, y);
        if (radar.pointer.finish(view, p.x, p.y) && centreFromMinimap(x, y)) view.setFollowing(true);
        return true;
    }
    return false;
}

void Session::touchRadarPan(float x, float y, float dx, float dy) {
    if (!zoomableRadar()) return;
    hudActiveNs_ = SDL_GetTicksNS();
    auto& view = minimap_->large()->view;
    const auto d = minimap_->orientation().delta(dx, dy);
    if (view.zoom() > 1) view.pan(d.x, d.y);
    else centreFromMinimap(x, y);
}

void Session::touchRadarPinch(float factor, float x, float y, float dx, float dy) {
    if (!zoomableRadar()) return;
    auto& v = minimap_->large()->view;
    const auto r = v.destination();
    if (r.w <= 0 || r.h <= 0) return;
    const auto& turn = minimap_->orientation();
    const auto p = turn.inverse(x - dx, y - dy);
    const auto d = turn.delta(dx, dy);
    v.zoomAt(factor, std::clamp(p.x, r.x, r.x + r.w * .99999), std::clamp(p.y, r.y, r.y + r.h * .99999));
    v.pan(d.x, d.y);
}

void Session::gamepadRadarFocus(bool on) {
    if (!minimap_ || !minimap_->large()) return;
    auto& r = *minimap_->large();
    if (!on || !zoomableRadar()) r.aim = {};
    else {
        const auto p = r.view.project(r.aim.tile.x, r.aim.tile.y);
        if (!r.aim.active || !r.view.contains(p.x, p.y)) r.aim.begin(r.view);
    }
}

void Session::gamepadRadarZoom(bool in) {
    if (!zoomableRadar()) return;
    auto& r = *minimap_->large();
    if (!r.aim.active) r.aim.begin(r.view);
    const auto p = r.view.project(r.aim.tile.x, r.aim.tile.y);
    r.view.zoomAt(in ? 2. : .5, p.x, p.y);
}

void Session::gamepadRadarConfirm() {
    if (!zoomableRadar()) return;
    auto& r = *minimap_->large();
    if (!r.aim.active) r.aim.begin(r.view);
    glideViewOn(float(r.aim.tile.x * 32.), float(r.aim.tile.y * 32.));
    r.view.setFollowing(true);
}
}  // namespace d2k::platform
