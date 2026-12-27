// The Split screen page's co-op missions (docs/split-screen.md section 18): the mission list of the network lobby's
// "Co-op mission", the co-op mode, player 2's own base, the briefing. The skirmish half of the page is Menu::pageSkirmish.

#include "platform/campaign_screens.hpp"
#include "platform/menu.hpp"
#include "platform/movies.hpp"
#include "platform/mp_start.hpp"
#include "platform/net_game.hpp"
#include "platform/ui.hpp"
#include "render/ui_text.hpp"

#include <algorithm>

namespace d2k::platform {

using render::tr;
using render::trf;

void Menu::splitKindTabs(const SDL_FRect& r, float gap) {
    const char* const names[2] = {"Skirmish", "Co-op mission"};
    const float w = (r.w - gap) / 2;
    for (int i = 0; i < 2; ++i) {
        const bool on = settings_.splitMission == (i == 1);
        const float need = ui_.textWidth(tr(names[i]), ui_.textScale), room = w - 8 * st_.s;
        if (ui_.button({r.x + float(i) * (w + gap), r.y, w, r.h}, tr(names[i]), on ? ButtonStyle::Primary : ButtonStyle::Normal, true,
                       need > room ? room / need : 1.f))
            settings_.splitMission = i == 1;
    }
}

MenuResult Menu::pageSplitMission() {
    MenuResult res;
    backdrop(multi_, .38f);
    if (splitPending_) {  // the intro movie is over (the App draws no page while one plays)
        res.kind = MenuResult::Start;
        res.start = std::move(*splitPending_);
        splitPending_.reset();
        return res;
    }
    const float d = st_.s, gap = 5 * d, h = 23 * d;
    const SDL_FRect bounds = st_.r(14, 14, 612, 372);
    const float lw = std::round(bounds.w * .376f), rx = bounds.x + lw + 2 * gap, rw = bounds.x + bounds.w - rx;
    const float bar = bounds.y + bounds.h - h, top = bounds.y + h + gap;
    splitKindTabs({bounds.x, bounds.y, lw, h}, gap);
    const char* reason = splitReason();

    const auto& missions = mpMissions();
    if (splitMissionSel_ < 0 || splitMissionSel_ >= int(missions.size())) {
        splitMissionSel_ = 0;
        for (std::size_t i = 0; i < missions.size(); ++i)
            if (SDL_strcasecmp(missions[i].map.c_str(), settings_.splitMissionMap.c_str()) == 0) {
                splitMissionSel_ = int(i);
                splitMissionScroll_ = Ui::kShowSelected;
                break;
            }
    }
    std::vector<MpEntry> entries;
    for (const auto& m : missions) entries.push_back({m.title, "", m.group});
    if (groupedList({bounds.x, top, lw, bar - gap - top}, entries, splitMissionSel_, splitMissionScroll_)) lobbyBriefScroll_ = 0;
    const MpMission* mission = missions.empty() ? nullptr : &missions[std::size_t(splitMissionSel_)];
    net::LobbySettings set;
    const bool playable = mission && mpMissionInto(set, splitMissionSel_);
    if (mission) settings_.splitMissionMap = mission->map;
    if (settings_.splitCoopMode >= 0 && set.coopOffers(static_cast<game::CoopMode>(settings_.splitCoopMode)))
        set.coopMode = static_cast<game::CoopMode>(settings_.splitCoopMode);

    if (mission) {
        const float scale = ui_.fitScale(mission->title, {rx, bounds.y, rw, h}, {ui_.textScale * 1.25f, ui_.textScale, ts_});
        ui_.text(ui_.ellipsize(mission->title, rw, scale), rx, bounds.y + (h - ui_.textHeight(scale)) / 2, theme::kTitle, scale);
    }
    const SDL_FRect panel{rx, top, rw, bar - gap - top};
    ui_.panel(panel);
    const SDL_FRect area{panel.x + gap, panel.y + gap, panel.w - 2 * gap, panel.h - 2 * gap};
    float y = area.y;
    const float half = (area.w - gap) / 2;
    const auto left = [&] { return SDL_FRect{area.x, y, half, h}; };
    const auto right = [&] { return SDL_FRect{area.x + half + gap, y, half, h}; };
    // (long translations: the whole row smaller instead of a cut value)
    const auto choose = [&](const SDL_FRect& r, const std::string& label, int& index, const std::vector<std::string>& options) {
        const float full = ui_.textScale;
        float widest = 0;
        for (const auto& o : options) widest = std::max(widest, ui_.textWidth(o, full));
        ui_.textScale = full * std::clamp(r.w / (ui_.textWidth(label, full) + widest + 78 * full), 0.6f, 1.0f);
        const bool changed = ui_.choice(r, label, index, options);
        ui_.textScale = full;
        return changed;
    };
    const auto fitted = [&](const std::string& text, float want) {
        const float need = ui_.textWidth(text, ui_.textScale);
        return need > want ? want / need : 1.f;
    };

    int layout = settings_.splitLayout == SplitLayout::Stacked ? 1 : 0;
    if (choose(left(), tr("Split screen"), layout, {tr("Left and right"), tr("Top and bottom")}))
        settings_.splitLayout = layout ? SplitLayout::Stacked : SplitLayout::Side;
    if (lobbySeats_.pad[0] && lobbySeats_.pad[1] &&
        ui_.button(right(), tr("Swap gamepads"), ButtonStyle::Normal, true, fitted(tr("Swap gamepads"), half - 8 * d)))
        splitSwapped_ = !splitSwapped_;
    y += h + gap;
    {
        const std::string who = reason ? std::string(tr(reason))
                                       : trf("Player %d", 1) + ": " + splitDevice(0) + ",  " + trf("Player %d", 2) + ": " + splitDevice(1);
        const SDL_FRect r{area.x, y, area.w, h * .6f};
        const float scale = ui_.fitScale(who, r, {ts_ * 1.1f, ts_ * .95f, ts_ * .8f});
        ui_.wrapped(who, r, reason ? theme::kBad : theme::kText, scale);
        y += r.h + gap;
    }
    if (playable) {
        const float w = (area.w - 2 * gap) / 3;
        for (int k = 0; k < game::kCoopModes; ++k) {
            const auto mode = static_cast<game::CoopMode>(k);
            const SDL_FRect r{area.x + float(k) * (w + gap), y, w, h};
            const std::string label = coopModeLabel(set, mode);
            const bool offered = set.coopOffers(mode);
            if (ui_.button(r, label, set.coopMode == mode ? ButtonStyle::Primary : ButtonStyle::Normal, offered, fitted(label, w - 8 * d))) {
                set.coopMode = mode;
                settings_.splitCoopMode = k;
            }
            if (!offered) ui_.describe(r, coopReasonTr(set, mode));
        }
        y += h + gap;
        if (set.ownBase()) {
            static const int kHouses[] = {-1, 0, 1, 2, 3, 6};
            static const char* const kNames[] = {"Mission", "Atreides", "Harkonnen", "Ordos", "Emperor", "Mercenaries"};
            std::vector<std::string> names;
            int at = 0;
            for (int i = 0; i < int(std::size(kHouses)); ++i) {
                names.emplace_back(tr(kNames[i]));
                if (kHouses[i] == settings_.splitPartnerHouse) at = i;
            }
            if (choose(left(), tr("Partner house"), at, names)) settings_.splitPartnerHouse = kHouses[at];
            // Only colours no side of the mission shows.
            static const char* const kColours[8] = {"Blue", "Red", "Green", "Purple", "Grey", "Brown", "Gold", "White"};
            std::vector<int> free;
            std::vector<std::string> colours;
            for (int c = 0; c < 8; ++c)
                if (game::coopPartnerColour(set.usedColours, c) == c) {
                    free.push_back(c);
                    colours.emplace_back(tr(kColours[c]));
                }
            const int now = game::coopPartnerColour(set.usedColours, settings_.splitColour);
            int pick = int(std::find(free.begin(), free.end(), now) - free.begin());
            if (pick < int(free.size()) && choose(right(), tr("Colour"), pick, colours)) settings_.splitColour = free[std::size_t(pick)];
            y += h + gap;
        }
        int level = std::clamp(settings_.skirmishDifficulty, 0, 2), strength = std::clamp(settings_.coopEnemyStrength, 0, 2);
        if (choose(left(), tr("Difficulty"), level, {tr("Easy"), tr("Normal"), tr("Hard")})) settings_.skirmishDifficulty = level;
        if (choose(right(), tr("Enemy strength"), strength, {tr("Normal"), tr("Co-op (scaled)"), tr("Hard co-op")})) settings_.coopEnemyStrength = strength;
        y += h + gap;
    }
    GameStart s;
    if (playable) {
        if (const auto* package = library_.package(mission->map, true)) s = userMapStart(*package);
        else s.map = mission->map;
        s.skirmish = false;
        s.title = mission->title;
        s.split = SplitSecond{set.coopMode == game::CoopMode::Shared ? SplitRole::Shared : SplitRole::Ally, 0, 0, -1, splitSwapped_};
        s.mp = splitMissionStart(set, settings_);
        fillCoopBriefing(s);
    }
    {
        std::string text = playable ? s.briefing : std::string(tr("This mission cannot be played here"));
        if (!s.coopBriefing.empty()) text += (text.empty() ? "" : "\n\n") + std::string(tr("Co-op")) + ": " + s.coopBriefing;
        if (text.empty()) text = tr("(No briefing text.)");
        const SDL_FRect r{area.x + gap, y + gap, area.w - 2 * gap, area.y + area.h - y - gap};
        const float total = ui_.wrapped(text, r, theme::kText, ts_ * 1.1f, 0, false);
        ui_.beginScroll(r, lobbyBriefScroll_, total, 4 * d);
        ui_.wrapped(text, r, theme::kText, ts_ * 1.1f, lobbyBriefScroll_);
        ui_.endScroll();
    }
    const bool back = ui_.button({bounds.x, bar, 100 * d, h}, tr("Back"));
    const bool go = ui_.button({rx + rw - 100 * d, bar, 100 * d, h}, tr("Start"), ButtonStyle::Primary, playable && !reason);
    if (back || ui_.takeBack()) {
        open(MenuPage::Multiplayer);
        return res;
    }
    if (go && playable && !reason) {
        splitFrom_ = MenuPage::SplitScreen;
        wantSave = true;
        int house = 0;
        const std::string movie = missionMovie(mission->map, house);
        if (!movie.empty() && movies_->available(movie, house) && movies_->play(movie, house, true)) {
            splitPending_ = std::move(s);
        } else {
            res.kind = MenuResult::Start;
            res.start = std::move(s);
        }
    }
    return res;
}

}  // namespace d2k::platform
