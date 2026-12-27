#pragma once
#include "render/pan_slide.hpp"
#include "render3d/camera3d.hpp"

namespace d2k::render3d {

// The clamp and slidePan use the logical centre of the unobstructed view.
// Keep the old edge allowance, but let the centre approach the map boundary
// farther when rotation or perspective would clip a corner.
inline void panLimits(float mapW, float mapH, float viewW, float viewH, float drawW,
                      float zoom, float projectionZoom, float yaw, float tilt, float margin,
                      render::PanRange& rx, render::PanRange& ry) {
    const float c = std::cos(yaw), s = std::sin(yaw);
    const float hw = viewW / (2 * projectionZoom), hh = viewH / (2 * projectionZoom);
    float x = std::min(mapW * 0.5f, hw * c * c + hh * s * s - margin);
    float y = std::min(mapH * 0.5f, hh * c * c + hw * s * s - margin);
    // Through a translucent panel the optical centre is right of the visible
    // centre. Match Session::centreViewOn, including the logical zoom offset.
    const float panel = (drawW - viewW) * 0.5f;
    const float shift = panel / projectionZoom;
    const float biasX = shift * c - panel / zoom, biasY = shift * s;
    if (hw > 0 && hh > 0) {
        const float k = std::sin(tilt) * std::tan(Camera3D::kFovY * 0.5f) / hh;
        const float ct = std::cos(tilt);
        // Leave room for terrain relief and units at the edge.
        const float safe = margin > 0 ? 0.82f : 0.98f;
        float scale = 1.0f;
        for (int i = 0; i < 4; ++i) {
            const float dx = (i & 1 ? x : -x), dy = (i & 2 ? y : -y);
            const float across = c * dx + s * dy, down = c * dy - s * dx;
            // Perspective divides both screen offsets by (1 - k * down).
            // Solve for a common scale before division, even behind the eye.
            const float depth = k * down;
            const float nx = std::abs(across - shift * depth) / hw;
            const float ny = std::abs(down) * ct / hh;
            scale = std::max(scale, depth + std::max(nx, ny) / safe);
        }
        x /= scale;
        y /= scale;
    }
    rx = {x + biasX, mapW - x + biasX};
    ry = {y + biasY, mapH - y + biasY};
}

} // namespace d2k::render3d
