#include "platform/music.hpp"
#include "platform/mission_load.hpp"

#include "formats/aud.hpp"
#include "formats/io.hpp"
#include "platform/audio.hpp"
#include "platform/user_data.hpp"
#include <algorithm>
#include <cstring>

#include <SDL3/SDL.h>

#include <cctype>
#include <exception>
#include <filesystem>
#include <vector>

namespace d2k::platform {

namespace {
std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower((unsigned char)c));
    return s;
}
}  // namespace

MusicPlayer::MusicPlayer(const std::string& dataDir) {
    namespace fs = std::filesystem;
    std::error_code ec;
    formats::forEachDirEntry(formats::dataSubdir(dataDir, "Music"), [&](const fs::directory_entry& e) {  // MusicResourcePath
        if (lower(e.path().extension().string()) == ".aud") files_[lower(e.path().filename().string())] = e.path().string();
    });
    seed_ = static_cast<std::uint32_t>(SDL_GetTicks() ^ 0x9E3779B9u);
}

bool MusicPlayer::trackForHouse(int house, const std::string& file) {
    const std::string f = lower(file);
    if (house == 0 && f == "atregain.aud") return true;
    if (house == 1 && (f == "hark_bat.aud" || f == "risehark.aud")) return true;
    if (house == 2 && f == "entordos.aud") return true;
    static const char* const kCommon[] = {"arakatak.aud", "fightpwr.aud", "fremen.aud",   "landsand.aud",
                                          "robotix.aud",  "spicesct.aud", "undercon.aud", "waitgame.aud",
                                          "soldappr.aud", "plotting.aud", "ambush.aud"};
    for (const char* c : kCommon)
        if (f == c) return true;
    return false;
}

void MusicPlayer::play(const std::string& track, int house) {
    cues_ = {};
    current_ = lower(track);
    house_ = house;
    restart_ = true;
    // "*" = a random track (community patch: mission .ini Music=* / Play Music event, PlayRandomMusic).
    if (current_ == "*") {
        current_.clear();
        current_ = pickRandom();
    }
}

// Load once on entry. Corrupt or missing replacements leave the normal soundtrack available.
static bool readCue(const std::filesystem::path& file, formats::AudClip& clip) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(file, ec);
    if (ec || size > 50000000 || size < 45) return false;
    SDL_AudioSpec spec{};
    Uint8* bytes = nullptr;
    Uint32 n = 0;
    bool decoded = false;
    MissionLoad::background([&] {
        MissionLoad::Reading fileInProgress(file.string());
        decoded = SDL_LoadWAV(file.string().c_str(), &spec, &bytes, &n);
    });
    if (!decoded) {
        SDL_Log("Score: unreadable WAV %s", file.filename().string().c_str());
        return false;
    }
    const bool ok = spec.format == SDL_AUDIO_S16LE && (spec.channels == 1 || spec.channels == 2) &&
                    spec.freq >= 8000 && spec.freq <= 96000 && n > 0 && n <= size && n % (2 * spec.channels) == 0;
    if (ok) {
        clip.sampleRate = spec.freq;
        clip.channels = spec.channels;
        clip.samples.resize(n / 2);
        std::memcpy(clip.samples.data(), bytes, n);
    } else SDL_Log("Score: expected 16-bit PCM WAV %s", file.filename().string().c_str());
    SDL_free(bytes);
    return ok;
}

bool MusicPlayer::beginMenuScore() {
    if (prefPath().empty()) return false;
    auto loaded = std::make_shared<ScoreClips>();
    if (!readCue(std::filesystem::path(prefPath()) / "soundtracks" / "menu.wav", (*loaded)[0])) return false;
    cues_ = std::move(loaded);
    restart_ = true;
    battle_ = false;
    current_ = "menu";
    return true;
}

void MusicPlayer::beginCampaignScore(int house) {
    if (house < 0 || house > 3 || prefPath().empty()) return;
    const char* houses[] = {"atreides", "harkonnen", "ordos", "emperor"};
    const auto dir = std::filesystem::path(prefPath()) / "soundtracks" / houses[house];
    auto loaded = std::make_shared<ScoreClips>();
    if (!readCue(dir / "01-calm.wav", (*loaded)[0])) return;
    const bool both = readCue(dir / "02-combat.wav", (*loaded)[1]);
    cues_ = std::move(loaded);
    restart_ = true;
    battle_ = false;
    lastThreat_ = manualUntil_ = 0;
    current_ = "01-calm";
    SDL_Log("Score house %s cues %d", houses[house], both ? 2 : 1);
}

void MusicPlayer::tension(bool danger) {
    if (!cues_ || (*cues_)[1].samples.empty()) return;
    const Uint64 now = SDL_GetTicks();
    if (danger) lastThreat_ = now;
    if (now < manualUntil_) return;  // Let a manual calm selection survive the next shot.
    battle_ = danger || (lastThreat_ && now - lastThreat_ < 14000);
}

void MusicPlayer::stop() {
    cues_.reset();
    current_.clear();
    restart_ = true;
}

std::string MusicPlayer::next() {
    if (cues_) {
        if ((*cues_)[1].samples.empty()) return {};
        battle_ = !battle_;
        const Uint64 now = SDL_GetTicks();
        lastThreat_ = battle_ ? now : 0;
        manualUntil_ = battle_ ? 0 : now + 14000;
        return battle_ ? "02 Combat" : "01 Calm";
    }
    if (files_.empty()) return {};
    const std::string before = current_;
    const std::string pick = pickRandom();
    if (pick.empty() || pick == before) return {};
    current_ = pick;
    restart_ = true;
    return currentName();
}

std::string MusicPlayer::prettyTrackName(const std::string& stem) {
    std::string s = stem;
    for (auto& c : s)
        if (c == '_') c = ' ';
    bool hasLower = false, hasUpper = false;
    for (const char c : s) {
        hasLower = hasLower || std::islower((unsigned char)c);
        hasUpper = hasUpper || std::isupper((unsigned char)c);
    }
    if (!(hasLower && hasUpper)) {  // ARAKATAK / arakatak -> Arakatak
        for (auto& c : s) c = char(std::tolower((unsigned char)c));
        if (!s.empty()) s[0] = char(std::toupper((unsigned char)s[0]));
    }
    return s;
}

std::string MusicPlayer::currentName() const {
    if (current_.empty()) return {};
    const auto it = files_.find(current_ + ".aud");
    const std::string stem = it == files_.end() ? current_ : std::filesystem::path(it->second).stem().string();
    return prettyTrackName(stem);
}

void MusicPlayer::silenceForMovie(Audio& audio, const char* what) {
    if (!silenced_) SDL_Log("Music: paused for movie %s (was %s)", what, current_.empty() ? "silent" : current_.c_str());
    silenced_ = true;
    stop();
    audio.stopMusic();  // the stream itself: update() is not reached while the movie plays
    restart_ = false;
}

// FUN_00481490: a random file of the house's list whose name does not start with the
// current track's.
std::string MusicPlayer::pickRandom() {
    std::vector<std::string> list;
    for (const auto& [name, path] : files_)
        if (trackForHouse(house_, name)) list.push_back(name);
    if (list.empty()) return current_;
    auto next = [&] {
        seed_ = seed_ * 0x343FD + 0x269EC3;
        return list[((seed_ >> 16) & 0x7fff) % list.size()];
    };
    std::string pick = next();
    for (int guard = 0; list.size() > 1 && pick.rfind(current_, 0) == 0 && guard < 100; ++guard) pick = next();
    return pick.substr(0, pick.size() - 4);
}

void MusicPlayer::update(Audio& audio, float volume) {
    silenced_ = false;
    if (!audio.ok()) return;
    if (cues_) {
        if (restart_ || !audio.musicPlaying()) {
            if (!audio.playScore(cues_, volume)) {
                stop();
                return;
            }
            restart_ = false;
            SDL_Log("Score playing %s", current_.c_str());
        }
        if (!(*cues_)[1].samples.empty()) {
            const char* target = battle_ ? "02-combat" : "01-calm";
            if (current_ != target) {
                current_ = target;
                SDL_Log("Score crossfade %s", target);
            }
            audio.setCombat(battle_);
        }
        audio.setMusicVolume(volume);
        volume_ = volume;
        return;
    }
    if (volume != volume_) {
        audio.setMusicVolume(volume);
        volume_ = volume;
    }
    if (!restart_ && (current_.empty() || audio.musicPlaying())) return;
    if (!restart_ && house_ >= 0) current_ = pickRandom();  // the track ended (campaign)
    restart_ = false;
    audio.stopMusic();
    if (current_.empty() || files_.empty()) return;
    const auto it = files_.find(current_ + ".aud");
    if (it == files_.end()) {
        SDL_Log("Music: %s.aud not found", current_.c_str());
        current_.clear();
        return;
    }
    try {
        formats::AudClip clip;
        MissionLoad::background([&] {
            MissionLoad::Reading fileInProgress(it->second);
            clip = formats::loadAud(it->second);
        });
        audio.playMusic(std::move(clip), volume);
        SDL_Log("Music: %s.aud%s", current_.c_str(), house_ >= 0 ? " (then random house tracks)" : " (looped)");
    } catch (const std::exception& ex) {
        SDL_Log("Music: %s", ex.what());
        current_.clear();
    }
}

}  // namespace d2k::platform
