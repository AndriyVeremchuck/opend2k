#include "render3d/pan_limits.hpp"
#include <cstdio>

using namespace d2k::render3d;
int main() {
    int cases = 0, frames = 0;
    float worst = 0, jump = 0;
    for (int edge = 0; edge < 8; ++edge)
    for (int angle = 0; angle < 8; ++angle)
    for (float tilt : {0.f, .61f, Camera3D::kMaxTilt})
    for (float zoom : {.3f, .75f, 1.5f, 3.f, 8.4f}) {
        constexpr float w = 38*32, h = 34*32;
        const float xs[] = {16,w/2,w-16,w-16,w-16,w/2,16,16};
        const float ys[] = {16,16,16,h/2,h-16,h-16,h-16,h/2};
        const float x = xs[edge], y = ys[edge];
        ++cases;
        for (int axis = 0; axis < 5; ++axis) {
            Camera3D cam;
            float lastX = 0, lastY = 0;
            for (int i = 0; i <= 120; ++i) {
                const float u = i / 120.f;
                const float z = (axis == 0 ? .3f * std::pow(28.f,u) : zoom) / (1.69f*1.2f*.9f*1.3f);
                const float yaw = (angle + (axis == 1 ? u : 0)) * kPi / 4;
                const int width = axis == 3 ? 640 + 4*i : 800, height = axis == 3 ? 480 + 2*i : 600;
                const int panel = axis == 4 ? i*2 : 160;
                auto rx = centreRange(w,160), ry = centreRange(h,160);
                const auto pose = battlefieldPose(std::clamp(x,rx.lo,rx.hi), std::clamp(y,ry.lo,ry.hi),
                    z, yaw, axis == 2 ? u*Camera3D::kMaxTilt : tilt, panel);
                cam.setViewport(width,height);
                cam.update(pose,0,1.f/60,i == 0);
                float sx,sy;
                if (!cam.project({x,0,y},sx,sy)) return 1;
                sx -= (width-panel)*.5f;
                sy -= height*.5f;
                if (!std::isfinite(sx+sy)) return 2;
                worst = std::max(worst,std::hypot(sx,sy));
                if (i) jump = std::max(jump,std::hypot(lastX-sx,lastY-sy));
                lastX = sx; lastY = sy;
                ++frames;
            }
        }
    }
    std::printf("%d cases, %d projections, max error %.5f px, max step %.5f px\n", cases,frames,worst,jump);
    for (float sign : {-1.f,1.f}) {
        const auto r = centreRange(1200,160);
        float x = 600, prev = 10;
        for (int i=0;i<200;++i) {
            float step = sign * softPan(10*sign,x,r);
            if (step < 0 || step > prev+.001f) return 3;
            prev = step;
            x += sign * step;
        }
        if (std::abs(x-(sign<0?r.lo:r.hi))>.01f) return 4;
    }
    return cases != 960 || worst > .05f || jump > .05f;
}
