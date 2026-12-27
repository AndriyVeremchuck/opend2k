// An installed pack must be usable on the first frame after a download or a change of folder.
// Use synthetic directory entries only. No player data or artwork is required.
#include "platform/settings.hpp"
#include "render/art_pack.hpp"

#include <SDL3/SDL.h>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace {
namespace fs = std::filesystem;
using d2k::platform::Settings;
using d2k::render::ArtPack;
int errors = 0;

void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "3D pack discovery: %s\n", message);
        ++errors;
    }
}

void writePack(const fs::path& path) {
    fs::create_directories(path / "DATA");
    fs::create_directories(path / "models");
    if (!(std::ofstream(path / "pack.ini") << "kind = rendered\n")) throw std::runtime_error("cannot write pack");
}

void test(const fs::path& root) {
    const auto first = root / "first";
    const auto second = root / "second";
    fs::create_directories(first);
    writePack(first / ".downloading");
    writePack(second / "other");

    ArtPack::setExclusiveDir(first.string());
    check(!Settings::modelPackInstalled(), "a hidden download was offered before it was ready");
    // Make the last lookup older than the current clock tick, but well within the polling interval.
    SDL_Delay(5);
    fs::rename(first / ".downloading", first / "complete");
    ArtPack::invalidate();  // the notification from the download worker
    check(Settings::modelPackInstalled(), "the welcome page still thinks the download is missing");
    check(ArtPack::threeDPack() == "complete", "the new model pack is unavailable");
    check(ArtPack::isRedesign("complete"), "the installed pack is not recognised");

    writePack(first / "another");
    ArtPack::invalidate();
    check(ArtPack::threeDPack() == "another", "fallback order changed");
    check(ArtPack::threeDPack("complete") == "complete", "the preferred pack lost priority");
    ArtPack::setExclusiveDir(second.string());
    check(ArtPack::threeDPack() == "other", "the previous folder is still cached");
    check(!ArtPack::isRedesign("complete"), "the old pack kind leaked into a different folder");

    // A settings lookup can happen before the command line selects its art directory.
    ArtPack::setExclusiveDir("");
    ArtPack::setUserDirOverride(first.string());
    check(ArtPack::threeDPack("complete") == "complete", "the first custom pack folder was ignored");
    check(ArtPack::isRedesign("complete"), "the first pack kind was lost");
    SDL_Delay(5);
    ArtPack::setUserDirOverride(second.string());
    check(ArtPack::threeDPack("other") == "other", "the custom folder change was ignored");
    check(!ArtPack::isRedesign("complete"), "the redesign flag survived a folder change");
}
}  // namespace

int main() {
    const auto dir = fs::temp_directory_path() /
                     ("opend2k-pack-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(dir)) return 1;
    try {
        test(dir);
    } catch (const std::exception& e) {
        check(false, e.what());
    }
    std::error_code ec;
    fs::remove_all(dir, ec);
    return errors == 0 ? 0 : 1;
}
