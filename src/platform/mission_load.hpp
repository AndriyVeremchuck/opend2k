#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <functional>
#include <future>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace d2k::platform {

// One start, including restore and the first draw. Only the main thread calls
// paint. Workers publish measurements and are joined before this object dies.
struct MissionLoad {
    enum Kind { Map, Model, Texture, Audio, Effect, World, Count };
    enum Task { Data, Sound, Atlas, Simulation, Decode, Geometry, Transfer, Frame, TaskCount };
    struct Snapshot {
        std::array<Uint64,Count> times{};
        std::string file;
        Kind kind = Map;
        int percent = 0;
    };
    inline static thread_local MissionLoad* active = nullptr;
    struct Bind {
        MissionLoad* previous = active;
        explicit Bind(MissionLoad* p) { active = p; }
        ~Bind() { active = previous; }
    };
    std::function<void()> paint;
    std::vector<std::pair<std::string,bool>> peers;
    SDL_Texture* art = nullptr;
    std::string map;
    Uint64 started = SDL_GetTicksNS(), lastFrame = 0;
    int local = -1;
    unsigned frames = 0;
    bool ready = false;
    ~MissionLoad() { if (art) SDL_DestroyTexture(art); }

    static void phase(Kind kind, const std::string& path = {}) {
        if (!active) return;
        std::lock_guard lock(active->mutex);
        active->account();
        active->state.kind = kind;
        active->state.file = basenameOf(path);
    }
    static void done(Task task, double fraction = 1) {
        if (!active) return;
        std::lock_guard lock(active->mutex);
        auto& d = active->completed[task];
        d = std::max(d, std::clamp(fraction,0.,1.));
    }
    // Several GLBs may be decoded simultaneously. Show a file still in flight.
    struct Reading {
        MissionLoad* load;
        explicit Reading(const std::string& path) : load(active) {
            if (!load) return;
            std::lock_guard lock(load->mutex);
            load->files[std::this_thread::get_id()] = basenameOf(path);
        }
        ~Reading() {
            if (!load) return;
            std::lock_guard lock(load->mutex);
            load->files.erase(std::this_thread::get_id());
        }
    };
    Snapshot snapshot() {
        std::lock_guard lock(mutex);
        account();
        Snapshot s = state;
        if (!files.empty()) s.file = files.begin()->second;
        double total = 0;
        for (auto f : completed) total += f;
        s.percent = ready ? 100 : std::min(99,int(100*total/int(TaskCount)));
        return s;
    }
    template<class T> static void wait(std::future<T>& job) {
        if (!active) { job.wait(); return; }
        while (job.wait_for(std::chrono::milliseconds(4)) == std::future_status::timeout)
            active->paint();
    }
    template<class F> static void background(F work) {
        if (!active) { work(); return; }
        auto job = std::async(std::launch::async, [p=active, &work] {
            Bind bind(p);
            work();
        });
        wait(job);
        job.get();
    }
private:
    std::mutex mutex;
    Snapshot state;
    std::array<double,TaskCount> completed{};
    std::map<std::thread::id,std::string> files;
    Uint64 last = started;
    void account() {
        const auto now = SDL_GetTicksNS();
        state.times[state.kind] += now-last;
        last = now;
    }
    static std::string basenameOf(const std::string& path) {
        return path.substr(path.find_last_of("/\\")+1);
    }
};

} // namespace d2k::platform
