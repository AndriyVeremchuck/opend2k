#pragma once
// A travelling worm displaces a small patch of sand. Both views sample this
// same height field, including the contacts of the blue electrical sparks.

#include <array>
#include <cstdint>
#include <vector>

namespace d2k::game {
class World;
}

namespace d2k::render::wormsign {

// Record crossings by distance. Each bank keeps the direction it was pushed,
// even when the head has already gone round the corner.
struct Track {
    float x = 0, y = 0, heading = 0;
    void advance(float px, float py, float angle, float dt);

private:
    friend struct Sand;
    struct Crossing {
        float x, y, nx, ny, age, phase;
    };
    std::array<Crossing, 24> banks{};
    int count = 0;
    bool valid = false;
    int passed = 0;
    float distance = 0, phase = 0, still = 0;
    Crossing behind(float offset) const;
};

struct Sand {
    // Side projection of a vertical world pixel in the overhead 2D view.
    static constexpr float kLift2D = 0.46f;
    int x0 = 0, y0 = 0, width = 0, rows = 0, step = 2;
    std::vector<float> heights;
    // A strip of the animal's ringed back. z is measured above resting sand.
    // The top-down view uses the same burial depth as the model's depth test.
    struct Vertex {
        float x, y, z, nx, ny, nz;
        float u, v, tone, depth;
    };
    int across = 0;
    std::vector<Vertex> back;
    void build(const game::World& w, bool shroud, const Track& trail, float lift, std::uint32_t seed, int spacing);
    void settle(const game::World& w, bool shroud, float dt);
    float height(float x, float y) const;
    float at(int i, int j) const { return heights[std::size_t(j * width + i)]; }

private:
    float headX = 0, headY = 0, settling = 0;
    void expose(const Track& t, float lift, float phase);
};

}  // namespace d2k::render::wormsign
