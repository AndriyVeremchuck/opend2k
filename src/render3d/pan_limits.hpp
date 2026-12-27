#pragma once
#include "render/pan_slide.hpp"
#include "render3d/camera3d.hpp"

namespace d2k::render3d {

// The invariant is the ground under the centre of the unobstructed battlefield.
// The eye orbits freely. Never intersect its orbit or the frustum with the map.
inline render::PanRange centreRange(float extent, float margin) {
    return {-margin, extent + margin};
}

inline float softPan(float delta, float centre, render::PanRange range) {
    const float room = std::max(0.f, delta < 0 ? centre - range.lo : range.hi - centre);
    // Integrate v = requested speed * min(1, distance / band). This also
    // handles long frames crossing into the band without an abrupt stop.
    constexpr float band = 64.f;
    const float straight = std::max(0.f, room - band);
    if (std::abs(delta) <= straight) return delta;
    const float eased = std::min(room, band) * -std::expm1(-(std::abs(delta) - straight) / band);
    return std::copysign(straight + eased, delta);
}

inline CameraPose battlefieldPose(float x, float y, float zoom, float yaw, float tilt, float panel) {
    // At the centre scanline the projection is linear along the camera's
    // right vector. Offset only the lens target, never saved pan coordinates.
    CameraPose pose{x,y,zoom,yaw,tilt,panel};
    pose.shiftLens(1);
    return pose;
}

} // namespace d2k::render3d
