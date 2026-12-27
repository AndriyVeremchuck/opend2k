#pragma once
#include "platform/bundled_asset.hpp"
#include <condition_variable>
#include <mutex>
#include <algorithm>
#include <array>
#if defined(__linux__) && __has_include(<turbojpeg.h>)
#include <turbojpeg.h>
#endif
#include <thread>
#include <memory>
#include <vector>

namespace d2k::platform {
// Implemented in option_clips.cpp, sharing its private JPEG decoder.
bool decodeSiegeFrame(const std::vector<unsigned char>& jpeg, std::vector<unsigned char>& rgba, int width, int height);

class SiegeReel final {
    // BG03 keeps the BG02 image table and appends 6000 bytes per frame.
    // Little endian signed PCM, 24 kHz. 1000 stereo FX samples then 1000 mono score.
    static constexpr int samples = 1000;
    static constexpr int block = samples * 6;
    SDL_IOStream* pcm_ = nullptr;
    SDL_AudioStream* stream_ = nullptr;
    Uint64 queuedUntil_ = 0;
    unsigned device_ = 0;
    int corrections_ = 0;
    bool soundError() {
        if (stream_) SDL_DestroyAudioStream(stream_);
        if (pcm_) SDL_CloseIO(pcm_);
        stream_ = nullptr;
        pcm_ = nullptr;
        if (audit_) SDL_Log("Siege sound fallback");
        return false;
    }
#if defined(__linux__) && __has_include(<turbojpeg.h>)
    // Optional native fast path. Keep the bundled decoder on other installations.
    SDL_SharedObject* turbo_ = SDL_LoadObject("libturbojpeg.so.0");
    template<class F> F symbol(const char* name) {
        return turbo_ ? reinterpret_cast<F>(SDL_LoadFunction(turbo_,name)) : nullptr;
    }
    decltype(&tjDecompressHeader3) header_ = symbol<decltype(header_)>("tjDecompressHeader3");
    decltype(&tjDecompress2) unpack_ = symbol<decltype(unpack_)>("tjDecompress2");
    decltype(&tjDestroy) destroy_ = symbol<decltype(destroy_)>("tjDestroy");
    tjhandle decoder_ = nullptr;
#endif
    int width_ = 1280, height_ = 720;
    SDL_IOStream* file_ = nullptr;
    SDL_Texture* texture_ = nullptr;
    std::vector<Sint64> offset_;
    std::vector<unsigned char> jpeg_, decoded_, upload_;
    std::array<std::vector<unsigned char>, 2> ready_;
    std::thread worker_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool stop_ = false, failed_ = false;
    // Monotonic frame numbers across loops. Only [front_, next_) is ready.
    Uint64 front_ = 1, next_ = 1, dropped_ = 0, late_ = 0;
    Uint64 start_ = 0, cycles_ = 0, uploads_ = 0;
    const bool audit_ = SDL_getenv("D2K_REEL_AUDIT") != nullptr;

    bool readFrame(int i) {
        jpeg_.resize(size_t(offset_[i+1] - offset_[i]));
        if (SDL_SeekIO(file_, offset_[i], SDL_IO_SEEK_SET) != offset_[i] ||
            SDL_ReadIO(file_, jpeg_.data(), jpeg_.size()) != jpeg_.size()) return false;
#if defined(__linux__) && __has_include(<turbojpeg.h>)
        if (decoder_) {
            int w,h,sub,space;
            if (header_(decoder_,jpeg_.data(),jpeg_.size(),&w,&h,&sub,&space) ||
                w != width_ || h != height_) return false;
            decoded_.resize(width_ * height_ * 4);
            return !unpack_(decoder_,jpeg_.data(),jpeg_.size(),decoded_.data(),
                           w,0,h,TJPF_RGBA,TJFLAG_FASTDCT);
        }
#endif
        return decodeSiegeFrame(jpeg_, decoded_, width_, height_);
    }
    void pump() {
        std::unique_lock lock(mutex_);
        for (;;) {
            wake_.wait(lock, [&]{ return stop_ || next_ - front_ < ready_.size(); });
            if (stop_) return;
            const Uint64 frame = next_;
            lock.unlock();
            const bool ok = readFrame(int(frame % (offset_.size()-1)));
            lock.lock();
            if (!ok) { failed_ = true; return; }
            if (frame != next_) continue; // sought while decoding
            ready_[frame % ready_.size()].swap(decoded_);
            ++next_;
        }
    }
    bool open(SDL_Renderer* r) {
        auto path = findBundledAsset("menu-art/siege.reel");
        if (path.empty()) path = findBundledAsset("assets/menu-art/siege.reel");
        if (path.empty() || !(file_ = SDL_IOFromFile(path.c_str(), "rb"))) return false;
        char magic[8];
        Uint32 count, len;
        const Sint64 bytes = SDL_GetIOSize(file_);
        if (bytes < 16 || SDL_ReadIO(file_,magic,8) != 8 ||
            SDL_memcmp(magic,"OD2KBG0",7) || magic[7] < '1' || magic[7] > '3') return false;
        const bool soundtrack = magic[7] == '3';
        if (bytes > (soundtrack ? 512 : 384)*1024*1024 ||
            !SDL_ReadU32LE(file_, &count) || !count || count > (soundtrack ? 2760u : 1200u)) return false;
        if (magic[7]!='1') { width_=1920; height_=1080; }
#if defined(__linux__) && __has_include(<turbojpeg.h>)
        auto init = symbol<decltype(&tjInitDecompress)>("tjInitDecompress");
        if (init && header_ && unpack_ && destroy_) decoder_ = init();
        if (audit_) SDL_Log("Siege decoder %s", decoder_ ? "turbo" : "stb");
#endif
        offset_.push_back(12 + 4 * count);
        for (Uint32 i = 0; i < count; ++i) {
            if (!SDL_ReadU32LE(file_, &len) || len < 32 || len > 2*1024*1024) return false;
            offset_.push_back(offset_.back() + len);
        }
        if (offset_.back() + (soundtrack ? count*block : 0) != bytes || !readFrame(0)) return false;
        texture_ = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, width_, height_);
        if (!texture_ || !SDL_UpdateTexture(texture_, nullptr, decoded_.data(), width_*4)) return false;
        SDL_SetTextureScaleMode(texture_, SDL_SCALEMODE_LINEAR);
        if (soundtrack) pcm_ = SDL_IOFromFile(path.c_str(), "rb");
        start_ = SDL_GetTicks();
        uploads_ = 1;
        worker_ = std::thread(&SiegeReel::pump, this);
        if (audit_) SDL_Log("Siege start %u frames 24fps %dx%d", count, width_, height_);
        return true;
    }
public:
    explicit SiegeReel(SDL_Renderer* r) {
        if (!open(r)) {
            failed_ = true;
            if (audit_) SDL_Log("Siege fallback");
        }
    }
    ~SiegeReel() {
        { std::lock_guard lock(mutex_); stop_ = true; }
        wake_.notify_one();
        if (worker_.joinable()) worker_.join();
        if (stream_) SDL_DestroyAudioStream(stream_);
        if (pcm_) SDL_CloseIO(pcm_);
#if defined(__linux__) && __has_include(<turbojpeg.h>)
        if (decoder_) destroy_(decoder_);
        if (turbo_) SDL_UnloadObject(turbo_);
#endif
        if (audit_ && uploads_) SDL_Log("Siege skipped %llu late polls %llu",
            (unsigned long long)dropped_, (unsigned long long)late_);
        if (audit_ && queuedUntil_) SDL_Log("Siege sound corrections %d", corrections_);
        if (texture_) SDL_DestroyTexture(texture_);
        if (file_) SDL_CloseIO(file_);
        if (audit_) SDL_Log("Siege closed uploads %llu cycles %llu", (unsigned long long)uploads_, (unsigned long long)cycles_);
    }
    bool sound(unsigned device, float fx, float score) {
        if (!pcm_ || !device) return false;
        {
            std::lock_guard lock(mutex_);
            if (failed_) return soundError();
        }
        const Uint64 now = (SDL_GetTicks()-start_) * 24;
        if (!stream_ || device_ != device) {
            if (stream_) SDL_DestroyAudioStream(stream_);
            const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, 24000};
            stream_ = SDL_CreateAudioStream(&spec, nullptr);
            if (!stream_ || !SDL_BindAudioStream(device, stream_)) return soundError();
            device_ = device;
            queuedUntil_ = now;
            if (audit_) SDL_Log("Siege sound 24000 Hz fx %.3f music %.3f", fx, score);
        }
        // Bound latency and seek to the visual clock on wakeup, underrun or device drift.
        const int bytes = SDL_GetAudioStreamQueued(stream_);
        if (bytes < 0) return soundError();
        const Uint64 end = now + bytes / 4;
        if (queuedUntil_ < now || queuedUntil_ + 1440 < end || end + 1440 < queuedUntil_) {
            SDL_ClearAudioStream(stream_);
            queuedUntil_ = now;
            ++corrections_;
        }
        const Uint64 count = offset_.size()-1;
        while (queuedUntil_ < now + 3000) {
            const int skip = int(queuedUntil_ % samples);
            const Sint64 pos = offset_.back() + Sint64((queuedUntil_/samples)%count)*block;
            std::array<Sint16,3*samples> data;
            if (SDL_SeekIO(pcm_,pos,SDL_IO_SEEK_SET) != pos ||
                SDL_ReadIO(pcm_,data.data(),block) != block) return soundError();
            for (int i=2*skip; i<2*samples; ++i) {
                float mixed = Sint16(SDL_Swap16LE(data[i]))*fx +
                              Sint16(SDL_Swap16LE(data[2*samples+i/2]))*score;
                data[i] = Sint16(std::clamp(mixed,-32768.f,32767.f));
            }
            if (!SDL_PutAudioStreamData(stream_,data.data()+skip*2,(samples-skip)*4)) return soundError();
            queuedUntil_ += samples-skip;
        }
        return true;
    }
    SDL_Texture* frame() {
        bool upload = false;
        {
            std::lock_guard lock(mutex_);
            if (failed_) return nullptr;
            const Uint64 step = (SDL_GetTicks() - start_) * 24 / 1000;
            if (step < front_) return texture_;
            // Absorb one late menu tick without losing a frame. After a long stall
            // discard obsolete work and seek the producer to the current clock.
            if (step - front_ >= ready_.size()) {
                dropped_ += step - front_;
                front_ = next_ = step;
            } else if (front_ < next_) {
                const auto cycle = front_ / (offset_.size()-1);
                if (cycle != cycles_ && audit_) SDL_Log("Siege loop after %llu uploads", (unsigned long long)uploads_);
                cycles_ = cycle;
                upload_.swap(ready_[front_ % ready_.size()]);
                ++front_;
                upload = true;
            } else {
                ++late_;
            }
        }
        wake_.notify_one();
        if (upload) {
            if (!SDL_UpdateTexture(texture_, nullptr, upload_.data(), width_*4)) {
                std::lock_guard lock(mutex_);
                failed_ = true;
                return nullptr;
            }
            ++uploads_;
        }
        return texture_;
    }
};
} // namespace d2k::platform
