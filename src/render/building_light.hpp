#pragma once
#include <algorithm>

namespace d2k::render {
// sceneLight: day = 0.12, dawn = 0.30, dusk = 0.60, night = 1.
// Fade only artificial building lights, independently of sight and vehicle lights.
constexpr float buildingLightFade(float lamps) {
    const float t = std::clamp((lamps - 0.60f) / (1.f - 0.60f), 0.f, 1.f);
    return t*t*(3.f-2.f*t);
}
static_assert(buildingLightFade(0.12f) == 0.f && buildingLightFade(0.6f) == 0.f &&
              buildingLightFade(0.8f) > 0.49f && buildingLightFade(0.8f) < 0.51f &&
              buildingLightFade(1.f) == 1.f);
// Local base lights come up at sunset, before the general night lighting.
// The maximum stays unchanged and daylight, dawn and foreign bases are unaffected.
constexpr float homeLightFade(float lamps) {
    const float t=std::clamp((lamps-.30f)/.51f,0.f,1.f);
    return t*t*(3.f-2.f*t);
}
static_assert(homeLightFade(.12f)==0 && homeLightFade(.30f)==0 &&
              homeLightFade(.6f)>.62f && homeLightFade(.6f)<.65f &&
              homeLightFade(1.f)==1.f);
} // namespace d2k::render
