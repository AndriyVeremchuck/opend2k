#include "platform/music.hpp"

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
    score_ = false;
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

// Optional local PCM masters. Read at mission entry, never in the combat loop.
void MusicPlayer::beginCampaignScore(int house) {
    if (house<0 || house>3 || prefPath().empty()) return;
    const char* houses[]={"atreides","harkonnen","ordos","emperor"};
    const auto dir=std::filesystem::path(prefPath())/"soundtracks"/houses[house];
    std::array<formats::AudClip,2> loaded;
    for (int i=0;i<2;++i) {
        const auto file=dir/(i?"02-combat.wav":"01-calm.wav");
        std::error_code ec;
        const auto size=std::filesystem::file_size(file,ec);
        if(ec || size>48*1024*1024 || size<45) {
            if (!i) return;
            break;
        }
        SDL_AudioSpec spec{};
        Uint8* bytes=nullptr;
        Uint32 n=0;
        if(!SDL_LoadWAV(file.string().c_str(),&spec,&bytes,&n)) {
            SDL_Log("Score: unreadable WAV slot %d", i+1);
            if (!i) return;
            break;
        }
        const bool ok=spec.format==SDL_AUDIO_S16LE && (spec.channels==1 || spec.channels==2) &&
            spec.freq>=8000 && spec.freq<=96000 && n>0 && n<=48*1024*1024 && n%(2*spec.channels)==0;
        if(ok) {
            auto& clip=loaded[i]; clip.sampleRate=spec.freq;clip.channels=spec.channels;
            clip.samples.resize(n/2);std::memcpy(clip.samples.data(),bytes,n);
        }
        SDL_free(bytes);
        if(!ok) {
            SDL_Log("Score: expected 16-bit PCM WAV slot %d", i+1);
            if(!i) return;
        }
    }
    cues_=std::move(loaded);
    score_=restart_=true; battle_=wanted_=false;
    lastThreat_=changeAt_=fadeInAt_=0;
    current_="01-calm";
    SDL_Log("Score house %s cues %d",houses[house],cues_[1].samples.empty()?1:2);
}

void MusicPlayer::tension(bool danger) {
    if(!score_ || cues_[1].samples.empty()) return;
    const Uint64 now=SDL_GetTicks();
    if(danger) lastThreat_=now;
    const bool target=danger || (lastThreat_ && now-lastThreat_<14000);
    if(target!=wanted_) {
        wanted_=target;
        changeAt_=target==battle_?0:now;
    }
}

void MusicPlayer::stop() {
    score_=false;
    cues_={};
    current_.clear();
    restart_ = true;
}

std::string MusicPlayer::next() {
    if(score_) {
        if(cues_[1].samples.empty()) return {};
        wanted_=!battle_;
        lastThreat_=wanted_?SDL_GetTicks():0;
        changeAt_=SDL_GetTicks();
        return wanted_?"02 Combat":"01 Calm";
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
    if(score_) {
        const auto now=SDL_GetTicks();
        if(changeAt_ && now-changeAt_>=650) {
            battle_=wanted_;changeAt_=0;restart_=true;
        }
        if(restart_ || !audio.musicPlaying()) {
            current_=battle_?"02-combat":"01-calm";
            audio.playMusic(cues_[battle_?1:0],0);
            fadeInAt_=now;restart_=false;
            SDL_Log("Score playing %s", current_.c_str());
        }
        const float gain=std::min(1.f,float(now-fadeInAt_)/700.f) *
            (changeAt_?std::max(0.f,1.f-float(now-changeAt_)/650.f):1.f);
        audio.setMusicVolume(volume*gain);
        volume_=-1;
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
        audio.playMusic(formats::loadAud(it->second), volume);
        SDL_Log("Music: %s.aud%s", current_.c_str(), house_ >= 0 ? " (then random house tracks)" : " (looped)");
    } catch (const std::exception& ex) {
        SDL_Log("Music: %s", ex.what());
        current_.clear();
    }
}

}  // namespace d2k::platform
