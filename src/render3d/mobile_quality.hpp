#pragma once

#include <algorithm>
#include <cstdint>

namespace d2k::render3d {

// All photo layers have a validated power-of-two size and a mip chain down to at least 4x4.
// The uncompressed fallback already omits the largest level. Android Low needs at most 512x512.
inline std::uint32_t photoMipStart(std::uint32_t width, std::uint32_t levels, bool bc, bool androidLow) {
    if (bc || levels < 2) return 0;
    std::uint32_t skip = 1;
    while (androidLow && skip + 1 < levels && (width >> skip) > 512) ++skip;
    return skip;
}

// Estimate the work of alpha blending each billboard. Clip its projected square to the viewport.
// Overlapping puffs count separately. Nothing is culled from the picture by this estimate.
inline float visiblePuffPixels(float x, float y, float depth, float size, float scale, float w, float h) {
    if (depth <= 0 || size <= 0) return 0;
    const float s = scale / std::max(1.0f, depth), radius = size * s * 0.5f;
    const auto span = [s, radius](float pos, float extent) {
        const float centre = extent * 0.5f + pos * s;
        return std::max(0.0f, std::min(extent, centre + radius) - std::max(0.0f, centre - radius));
    };
    return span(x, w) * span(y, h);
}

// A small amount of smoke costs less in the main pass than a new depth pass and composite.
// Switch back at half the threshold to avoid alternating as smoke moves across the edge.
inline bool useHalfParticles(float pixels, float viewPixels, bool alreadyHalf) {
    return viewPixels <= 0 || pixels >= viewPixels * (alreadyHalf ? 0.06f : 0.12f);
}

}  // namespace d2k::render3d
