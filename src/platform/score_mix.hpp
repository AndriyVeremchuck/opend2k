#pragma once

#include "formats/aud.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>

namespace d2k::platform {

using ScoreClips = std::array<formats::AudClip, 2>;

// One audio clock for both parts. Only the callback advances the cursors.
// Holding the clips here keeps them alive across a menu, movie or session change.
class ScoreMix {
public:
    explicit ScoreMix(std::shared_ptr<const ScoreClips> tracks) : clips_(std::move(tracks)) {
        rate = std::max((*clips_)[0].sampleRate, (*clips_)[1].sampleRate);
    }

    int rate;
    std::atomic<bool> combat{false};

    void render(float* stereo, int frames) {
        const bool target = combat.load() && !(*clips_)[1].samples.empty();
        const int duration = 2 * rate;
        for (int i = 0; i < frames; ++i) {
            fade_ = std::clamp(fade_ + (target ? 1 : -1), 0, duration);
            // Equal power, including a reversal partway through the transition.
            const float angle = 1.570796327f * fade_ / duration;
            if (intro_ < rate / 4) ++intro_;
            const float gain = intro_ / float(rate / 4);
            float* out = stereo + 2 * i;
            out[0] = out[1] = 0;
            if (fade_ < duration) add(out, 0, gain * std::cos(angle));
            if (fade_ > 0) add(out, 1, gain * std::sin(angle));
        }
    }

private:
    void add(float* out, int part, float gain) {
        const auto& c = (*clips_)[part];
        auto& pos = position_[part];
        const auto length = c.samples.size() / c.channels;
        const auto frame = std::size_t(pos);
        const auto next = frame + 1 == length ? 0 : frame + 1;
        const float frac = float(pos - frame);
        for (int ch = 0; ch < 2; ++ch) {
            const int src = c.channels == 1 ? 0 : ch;
            const float a = c.samples[frame * c.channels + src];
            const float b = c.samples[next * c.channels + src];
            out[ch] += (a + frac * (b - a)) * (gain / 32768.f);
        }
        pos += double(c.sampleRate) / rate;
        if (pos >= length) pos -= length;
    }

    std::shared_ptr<const ScoreClips> clips_;
    std::array<double, 2> position_{};
    int fade_ = 0;
    int intro_ = 0;
};

}  // namespace d2k::platform
