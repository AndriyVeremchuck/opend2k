#pragma once
// Included in option_clips.cpp after the private JPEG decoder. Two local films only.
// OD2KFIL1, then 240 packets at 24 fps. Each packet has a u32le JPEG length,
// a 1280x544 JPEG and exactly 1000 mono signed 16-bit LE samples at 24 kHz.
#include "platform/movie_player.hpp"
#include <cstring>
#include <memory>

namespace d2k::platform {
namespace {
class OrbitMovie final : public MovieDecoder {
    SDL_IOStream* file_;
    int frame_ = 0;
    std::vector<unsigned char> jpg_;
    std::vector<std::uint32_t> image_;
    std::vector<std::int16_t> sound_;

public:
    explicit OrbitMovie(SDL_IOStream* f) : file_(f) {}
    ~OrbitMovie() override { SDL_CloseIO(file_); }
    int width() const override { return 1280; }
    int height() const override { return 544; }
    int frameCount() const override { return 240; }
    double fps() const override { return 24; }
    int channels() const override { return 1; }
    int sampleRate() const override { return 24000; }
    const std::uint32_t* pixels() const override { return image_.data(); }
    std::vector<std::int16_t> takeAudio() override { return std::move(sound_); }
    bool nextFrame() override {
        if (frame_ >= frameCount()) return false;
        Uint32 bytes = 0;
        if (!SDL_ReadU32LE(file_, &bytes) || bytes < 4 || bytes > 2097152) return false;
        jpg_.resize(bytes);
        if (SDL_ReadIO(file_, jpg_.data(), bytes) != bytes) return false;
        int w = 0, h = 0, n = 0;
        const int size = static_cast<int>(bytes);
        if (!stbi_info_from_memory(jpg_.data(), size, &w, &h, &n) || w != width() || h != height()) return false;
        std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> data(
            stbi_load_from_memory(jpg_.data(), size, &w, &h, &n, 4), stbi_image_free);
        if (!data || w != width() || h != height()) return false;
        image_.resize(w * h);
        if (!SDL_ConvertPixels(w, h, SDL_PIXELFORMAT_RGBA32, data.get(), w*4,
                               SDL_PIXELFORMAT_ARGB8888, image_.data(), w*4)) return false;
        sound_.resize(1000);
        if (SDL_ReadIO(file_, sound_.data(), 2000) != 2000) {
            sound_.clear();
            return false;
        }
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
        for (auto& sample : sound_) sample = static_cast<std::int16_t>(SDL_Swap16(static_cast<Uint16>(sample)));
#endif
        ++frame_;
        return true;
    }
};
}  // namespace

std::unique_ptr<MovieDecoder> openOrbitMovie(const std::string& path) {
    SDL_IOStream* f = SDL_IOFromFile(path.c_str(), "rb");
    if (!f) return nullptr;
    char magic[8];
    if (SDL_ReadIO(f, magic, 8) != 8 || std::memcmp(magic, "OD2KFIL1", 8) != 0) {
        SDL_CloseIO(f);
        return nullptr;
    }
    return std::make_unique<OrbitMovie>(f);
}
}  // namespace d2k::platform
