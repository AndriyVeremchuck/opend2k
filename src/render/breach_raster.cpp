#include "render/breach_raster.hpp"

#include <algorithm>
#include <cmath>

namespace d2k::render {
namespace {
namespace sw = render3d::sandworm;
using render3d::Vec3;
constexpr float kEmpty = -1.e6f;
constexpr int kSide = sw::kSkin / 2;
float sat(float v) { return std::clamp(v, 0.f, 1.f); }

// Keep a small filtered version of the relief in the mesh's UVs. The same
// fold then catches light in the same place as the head rolls over.
const std::vector<float>& hide() {
    static const std::vector<float> tex = [] {
        const auto src = sw::makeHide();
        std::vector<float> out(kSide * kSide);
        for (int j = 0; j < kSide; ++j)
            for (int i = 0; i < kSide; ++i) {
                const auto* p = &src[(2 * j * sw::kSkin + 2 * i) * 4 + 1];
                out[j * kSide + i] = (p[0] + p[4] + p[4 * sw::kSkin] + p[4 * sw::kSkin + 4]) / 800.f;
            }
        return out;
    }();
    return tex;
}

Vec3 light(const sw::Vertex& v, Vec3 sun, Vec3 half, std::span<const sw::Light> lamps) {
    const auto n = v.n;
    const float nl = dot(n, sun);
    const float edge = 1 - sat((n.y + n.z) * 0.707107f);
    const float lit = 0.405f + 0.095f * n.y + 0.071f * n.z + 0.565f * std::max(0.f, nl)
                    + 0.179f * edge * edge * edge * sat(0.55f + n.y * 0.45f);
    const float cosine = sat(dot(n, half));
    const float t = cosine * cosine * cosine * cosine;
    const float gloss = v.gloss * t * t * t * sat(nl * 3);
    const float sunlit = lit * (0.66f + 0.34f * sat(v.p.y * 0.075f));
    auto rgb = v.rgb * (v.textured ? sunlit : lit + 0.12f) + Vec3{1, 0.92f, 0.79f} * gloss;
    rgb.y *= 0.948f;
    rgb.z *= 0.90f;
    for (const auto& lamp : lamps) {
        const Vec3 d = lamp.p - v.p;
        const float q = dot(d, d);
        const float power = 1 - q / (lamp.reach * lamp.reach);
        if (power > 0) rgb += lamp.colour * (power * power * (0.18f + 0.62f * sat(dot(n, d) / std::sqrt(1 + q))));
    }
    // Compress very bright sunlit plates together. Clipping just red
    // turned them green under the cool nighttime grade.
    const float peak = std::max({rgb.x, rgb.y, rgb.z});
    if (peak > .86f) rgb = rgb * ((1.f - .0196f / (peak - .72f)) / peak);
    return rgb * 255;
}

std::uint32_t pack(Vec3 c) {
    auto u = [](float x) { return std::uint32_t(std::clamp(x, 0.f, 255.f)); };
    return u(c.x) | (u(c.y) << 8) | (u(c.z) << 16) | 0xff000000u;
}
}  // namespace

void BreachRaster::warm() { (void)hide(); }

float BreachRaster::depthAt(float x, float y) const {
    int i = int(std::floor(x * scale_)) - left_, j = int(std::floor(y * scale_)) - top_;
    return i < 0 || j < 0 || i >= w_ || j >= h_ ? kEmpty : z_[j * w_ + i];
}

float BreachRaster::beamLength(Vec3 lamp, Vec3 dir, float distance) const {
    // At most two lamps per vehicle. Even the shortest sweep should
    // notice a near tooth instead of shining through to the far jaw.
    for (float d = 0; d < distance; d += 1.f) {
        const auto p = lamp + dir * d;
        const float gap = depthAt(p.x, p.y) - p.z;
        if (gap > 0) return std::max(0.f, d - std::min(gap, 0.5f));
    }
    return distance;
}

bool BreachRaster::paint(const sw::Mesh& mesh, float scale, Vec3 sun, std::span<const sw::Light> lamps) {
    w_ = h_ = 0;
    pixels_.clear();
    Vec3 lo{1.e6f, 1.e6f, 0}, hi{-1.e6f, -1.e6f, 0};
    vv_.resize(mesh.v.size());
    for (std::size_t i = 0; i < mesh.v.size(); ++i) {
        auto& dst = vv_[i];
        const auto& src = mesh.v[i];
        dst.screen = project(src.p);
        if (src.p.y < 0) continue;
        lo.x = std::min(lo.x, dst.screen.x);
        lo.y = std::min(lo.y, dst.screen.y);
        hi.x = std::max(hi.x, dst.screen.x);
        hi.y = std::max(hi.y, dst.screen.y);
    }
    if (hi.x < lo.x || mesh.idx.empty()) return false;
    // Allow room for the clipped intersections, not the length of the buried tail.
    scale_ = std::min(std::clamp(scale, 1.f, 4.5f), 1018.f / (24 + std::max(hi.x - lo.x, hi.y - lo.y)));
    left_ = int(std::floor((lo.x - 12) * scale_)) - 1;
    top_ = int(std::floor((lo.y - 12) * scale_)) - 1;
    w_ = int(std::ceil((hi.x + 12) * scale_)) - left_ + 1;
    h_ = int(std::ceil((hi.y + 12) * scale_)) - top_ + 1;
    sun = normalize(sun);
    const auto half = normalize(sun + Vec3{0, 0.707107f, 0.707107f});
    for (std::size_t i = 0; i < mesh.v.size(); ++i) {
        auto& dst = vv_[i];
        const auto& src = mesh.v[i];
        dst.screen.x = dst.screen.x * scale_ - left_ - 0.5f;
        dst.screen.y = dst.screen.y * scale_ - top_ - 0.5f;
        dst.rgb = light(src, sun, half, lamps);
        dst.u = (src.u + 16) * kSide;
        dst.v = (src.v + 16) * kSide;
    }
    const auto& skin = hide();
    z_.assign(std::size_t(w_) * h_, kEmpty);
    pixels_.resize(z_.size(), 0);
    for (std::size_t k = 0; k + 2 < mesh.idx.size(); k += 3) {
        const auto ia = mesh.idx[k], ib = mesh.idx[k + 1], ic = mesh.idx[k + 2];
        const float ha = mesh.v[ia].p.y, hb = mesh.v[ib].p.y, hc = mesh.v[ic].p.y;
        if (ha < 0 && hb < 0 && hc < 0) continue;
        const auto& va = vv_[ia];
        const auto& vb = vv_[ib];
        const auto& vc = vv_[ic];
        const auto a = va.screen, b = vb.screen, c = vc.screen;
        const float det = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
        if (std::abs(det) < 1.e-6f) continue;
        const int x0 = std::max(0, int(std::ceil(std::min({a.x, b.x, c.x}))));
        const int x1 = std::min(w_ - 1, int(std::floor(std::max({a.x, b.x, c.x}))));
        const int y0 = std::max(0, int(std::ceil(std::min({a.y, b.y, c.y}))));
        const int y1 = std::min(h_ - 1, int(std::floor(std::max({a.y, b.y, c.y}))));
        if (x1 < x0 || y1 < y0) continue;
        const bool relief = mesh.v[ia].textured;
        const float inv = 1.f / det, dx = (b.y - c.y) * inv, ex = (c.y - a.y) * inv;
        for (int y = y0; y <= y1; ++y) {
            float u = ((b.x - x0) * (c.y - y) - (b.y - y) * (c.x - x0)) * inv;
            float v = ((c.x - x0) * (a.y - y) - (c.y - y) * (a.x - x0)) * inv;
            int p = y * w_ + x0;
            for (int x = x0; x <= x1; ++x, ++p, u += dx, v += ex) {
                const float w = 1 - u - v;
                if (u < -0.00005f || v < -0.00005f || w < -0.00005f) continue;
                const float d = a.z * u + b.z * v + c.z * w;
                if (d <= z_[p] || ha * u + hb * v + hc * w < 0) continue;
                z_[p] = d;
                auto rgb = va.rgb * u + vb.rgb * v + vc.rgb * w;
                if (relief) {
                    const int s = int(va.u * u + vb.u * v + vc.u * w) & (kSide - 1);
                    const int t = int(va.v * u + vb.v * v + vc.v * w) & (kSide - 1);
                    rgb = rgb * skin[t * kSide + s];
                }
                pixels_[p] = pack(rgb);
            }
        }
    }
    return true;
}

}  // namespace d2k::render
