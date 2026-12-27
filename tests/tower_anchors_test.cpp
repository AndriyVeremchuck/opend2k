// A 2D pack can supply a stationary tower footing, a turning head and two muzzle sockets.
// Check projection from both pods without installing an art pack or reading player data.
#include "formats/templates.hpp"
#include "game/world.hpp"
#include "render/art_pack.hpp"
#include "render/weld_fx.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

using namespace d2k;
namespace fs = std::filesystem;

namespace {
int errors = 0;
void check(bool ok, int line) {
    if (!ok) {
        if (errors < 5) std::fprintf(stderr, "tower anchors failed on line %d\n", line);
        ++errors;
    }
}
#define CHECK(q) check((q), __LINE__)

void run(const fs::path& dir) {
    // PackAnchors needs the pack's frame index only. No image is decoded.
    const auto packDir = dir / "test";
    fs::create_directories(packDir / "DATA");
    std::ofstream(packDir / "pack.ini") << "scale = 4\n";
    std::ofstream(packDir / "models.ini") <<
        "[TOWER]\n"
        "anchor.fx_fire_0 = 0 .25 .25 1\n"
        "turret_pivot = 0 0 0\n"
        "anchor.fx_muzzle_0 = 0 0 0 1\n"
        "2d.turret_pivot = .125 .5 .25\n"
        "2d.anchor.fx_muzzle_1 = .375 .75 -.25 1 turret\n"
        "2d.anchor.fx_muzzle_0 = -.125 .75 -.25 1 turret\n";
    std::ofstream(packDir / "DATA/101.png").put(' ');
    render::ArtPack::setExclusiveDir(dir.string());

    auto t = std::make_unique<formats::Templates>();
    t->buildingArtFirstFrame.assign(formats::kMaxBuildingArt, -1);
    t->buildingArtFirstFrame[0] = 100;
    t->buildingArtFirstFrame[1] = 200;
    t->bin.buildingCount = 1;
    auto& bt = t->bin.buildings[0];
    bt.buildingArt = bt.buildingGroup = 0;
    bt.barrelArt = 1;
    bt.tilesOccupiedAll = 1;
    std::snprintf(t->bin.buildingNames[0], sizeof t->bin.buildingNames[0], "TEST TOWER");
    std::snprintf(t->bin.buildingGroupNames[0], sizeof t->bin.buildingGroupNames[0], "TOWER");

    auto w = std::make_unique<game::World>(16, 16, game::Rules{t.get()});
    auto& b = w->sides()[0].buildings.at(0);
    b.alive = true;
    b.type = 0;
    b.tileX = 4;
    b.tileY = 3;
    render::PackAnchors anchors;
    std::vector<render::EffectAnchor> points;
    auto load = [&] {
        auto pack = render::ArtPack::open("test");
        CHECK(bool(pack));
        anchors.load(pack.get(), *t);
    };
    auto query = [&](const char* prefix) { return anchors.buildingAnchors(*w, 0, 0, prefix, points); };
    load();
    CHECK(!query("fx_muzzle") && points.empty());  // Old pack with a head from the base game.
    CHECK(query("fx_fire") && points.size() == 1);

    for (int i = 0; i < 32; ++i) std::ofstream(packDir / "DATA" / (std::to_string(201 + i) + ".png")).put(' ');
    load();
    constexpr float foreshorten = .70710678f;
    const auto near = [](float a, float b) { return std::abs(a - b) < .001f; };
    for (int i = 0; i < 32; ++i) {
        b.facing = i;
        CHECK(query("fx_muzzle") && points.size() == 2);
        if (points.size() != 2) continue;
        // The turning centre is four pixels east and eight south of the tile centre.
        const float a = i * (2 * 3.14159265f / 32);
        for (int j = 0; j < 2; ++j) {
            const auto& p = points[j];
            const float dx = j ? 8.f : -8.f;
            CHECK(near(p.x, 144 + 4 + dx * std::cos(a) + 16 * std::sin(a)));
            CHECK(near(p.y, 112 + foreshorten * (8 + dx * std::sin(a) - 16 * std::cos(a))));
            CHECK(near(p.z, foreshorten * 24));
        }
        CHECK(query("fx_fire") && points.size() == 1);
        if (points.size() == 1) CHECK(near(points[0].x, 144) && near(points[0].y, 112 + foreshorten * 8));
    }
    anchors.load(nullptr, *t);
    CHECK(!query("fx_muzzle") && points.empty());
}
}  // namespace

int main() {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("opend2k-tower-" + std::to_string(stamp));
    if (!fs::create_directory(dir)) return 1;
    run(dir);
    fs::remove_all(dir);
    std::printf("Tower anchor errors: %d\n", errors);
    return errors ? 1 : 0;
}
