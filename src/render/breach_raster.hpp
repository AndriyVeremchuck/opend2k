#pragma once
// The same moving skin as the 3D view, projected from the south like an Enhanced
// sprite. Depth stays available for the victim, falling sand and lightning.
// No GPU device or 3D art pack is needed in this view.
#include "render3d/sandworm_fx.hpp"
#include "render3d/sandworm_mesh.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace d2k::render {

class BreachRaster {
    using Vec3 = render3d::Vec3;
public:
    // Right, down and towards the eye in world pixels relative to the strike.
    static Vec3 project(Vec3 p) {
        constexpr float k = 0.70710678f;
        return {p.x, (p.z - p.y) * k, (p.z + p.y) * k};
    }
    static void warm();
    bool paint(const render3d::sandworm::Mesh& mesh, float scale, Vec3 sun,
               std::span<const render3d::sandworm::Light> lights);
    float depthAt(float x, float y) const;
    // In projected coordinates, how far does a headlamp shine before
    // the beam meets a surface closer to the camera?
    float beamLength(Vec3 lamp, Vec3 dir, float distance) const;
    std::span<const float> depth() const { return {z_.data(), pixels_.size()}; }
    const auto& pixels() const { return pixels_; }
    int w() const { return w_; }
    int h() const { return h_; }
    int left() const { return left_; }
    int top() const { return top_; }
    float scale() const { return scale_; }

private:
    struct Vertex {
        Vec3 screen, rgb;
        float u, v;
    };
    float scale_ = 1;
    int w_ = 0, h_ = 0, left_ = 0, top_ = 0;
    std::vector<Vertex> vv_;
    std::vector<float> z_;
    std::vector<std::uint32_t> pixels_;
};

}  // namespace d2k::render
