#pragma once
#include "render/effects.hpp"
#include <algorithm>
#include <cmath>

namespace d2k::render3d::foundry {
using Atlas = render::Effects;
struct Tint { float r, g, b; };
constexpr Tint ice{.38f,.84f,1.f}, white{1.f,.97f,.86f}, gold{1.f,.65f,.19f},
               fire{1.f,.28f,.07f}, aqua{.19f,1.f,.79f}, steam{.82f,.88f,.94f};
constexpr Tint steel[] = {{.23f,.61f,1.f},{1.f,.19f,.07f},{.27f,1.f,.55f},{1.f,.74f,.29f}};

// Local plant coordinates, before placement rotation. Every emitter is
// stateless, and particle age comes from simulation time, including pauses.
template<class Draw>
void animate(int group, int house, unsigned tick, unsigned seed, float rx, float ry, float roof,
             bool working, bool damaged, bool powered, Draw&& draw) {
    const float time = (float(tick % 360000u) + float(seed % 401u)) * .025f;
    const auto paint = steel[unsigned(house) & 3];
    const float pi = 3.14159265f;
    const auto cycle = [](float x) { return x - std::floor(x); };
    auto breath = [&](float freq, float shift = 0) { return .5f + .5f * std::sin(time * freq + shift); };
    auto lamp = [&](float x, float y, float z, Tint c, float size, float gain) {
        draw(Atlas::kGlow,x,y,z,size,size,0,c,.56f*gain,true);
        draw(Atlas::kGlow,x,y,z,2.7f,2.7f,0,white,.96f*gain,true);
    };
    auto puff = [&](float x,float y,float z,float age, float scale,Tint c,float a) {
        const float sz = (5.f+age*16.f)*scale;
        draw(Atlas::kSmoke,x+(age*age*17.f+2.f*age)*scale,y-3.f*age,
             z+(age*21.f-age*age*5.f)*scale,sz,sz*.9f,age*67.f+float(seed%127),c,a*std::sin(age*pi),false);
    };
    auto sparks = [&](float x,float y,float z,float age,float span,Tint c) {
        for (int i=0;i<5;++i) {
            const float a = float(i)*2.4f+float(seed%17);
            const float t = age*(1.f+.06f*i);
            const float h = z+span*(1.6f*t-2.3f*t*t);
            if (t>=1.f || h<0) continue;
            draw(Atlas::kSpark,x+std::cos(a)*span*t,y+std::sin(a)*span*t,h,
                 4.f,3.f,0,c,.95f*(1.f-t*t),true);
        }
    };
    const float pulse = breath(2.3f);
    // 20. Insulation failure on a severely damaged building.
    if (damaged) {
        const float a = cycle(time*.41f);
        if (a<.24f) {
            draw(Atlas::kArc,-rx*.32f,0,roof*.72f,13,8,63.f+int(a*37)*11.f,ice,.66f,true);
            sparks(-rx*.32f,0,roof*.72f,a/.24f,14,ice);
        }
    }
    if (!powered) return;
    switch (group) {
    case 0: { // 01. Traveling cutting head on the yard's gantry
        const float x = rx*(breath(1.86f)-.5f);
        const float a = cycle(time*.7f);
        if (working || a<.29f) {
            lamp(x,ry*.41f,roof*.84f,ice,18,.72f+pulse*.26f);
            sparks(x,ry*.41f,roof*.84f,cycle(a*3.4f),11,gold);
        }
        break;
    }
    case 3: // 02. Paired cold exhausts behind the wind trap
        for (int i=0;i<4;++i)
            puff((i%2?1:-1)*rx*.37f,-ry*.28f,roof*.95f,cycle(time*.58f+i*.25f),1.f,steam,.39f);
        break;
    case 4: // 03. Sequential gate lamps on the barracks
        for (int i=-1;i<=1;++i)
            lamp(i*rx*.39f,ry*.91f,5,paint,10,.21f+.71f*std::pow(breath(working?6.f:2.5f,-i*1.7f),3.f));
        break;
    case 7: // 04. Amber spice dust carried downwind from the separator
        for (int i=0;i<5;++i) {
            float a=cycle(time*.39f+i*.2f);
            puff(-.23f*rx,0,roof*.86f,a,1.28f,{.94f,.55f,.24f},.38f);
            draw(Atlas::kSpark,-rx*.23f+a*23.f,3.f*std::sin(i*3.f),roof*.8f+14*a-18*a*a,3,3,0,gold,.78f*(1-a),true);
        }
        break;
    case 8: // 05. Turret sight, glint passes across the lens
        if (pulse>.79f) draw(Atlas::kStreak,0,0,roof,13,2,0,fire,(pulse-.79f)*3.7f,true);
        break;
    case 9: case 23: { // 06. Radar sweep tracing the rotating antenna
        for(int i=0;i<6;++i) {
            float angle=time*1.16f-i*.15f;
            draw(Atlas::kGlow,rx*.32f*std::cos(angle),ry*.32f*std::sin(angle),roof*.99f,
                 10-i,10-i,0,ice,.59f-i*.088f,true);
        }
        break;
    }
    case 10: // 07. Twin capacitors on the missile turret
        for (int i : {-1,1}) lamp(i*rx*.39f,0,roof*.75f,gold,9,.2f+.69f*breath(3.f,i*1.57f));
        break;
    case 11: // 08. Atreides launch runway, two converging lanes
        for (int i=0;i<4;++i) for(int k : {-1,1}) {
            float a=cycle(time*.84f-i*.21f);
            draw(Atlas::kGlow,k*rx*.56f,ry*(.69f-.45f*i),4,4,4,0,ice,.2f+.77f*(1-a)*(1-a),true);
        }
        break;
    case 12: // 09. High-tech hangar purge jets
        for (int i=0;i<4;++i) {
            float a=cycle(time*.33f+.065f*i);
            if (a<.45f) puff(rx*(.52f+a),ry*.48f,6,a/.45f,.95f,steam,.45f);
        }
        break;
    case 13: { // 10. Test-bench arc inside the light factory
        float a=cycle(time*.51f);
        if (a<.36f || working) {
            float x=rx*(.5f-std::abs(1.f-2.f*cycle(a*3)));
            draw(Atlas::kFilament,x,ry*.86f,8,15,3,84,aqua,.9f,true);
            lamp(x,ry*.86f,5,aqua,16,.73f);
        }
        break;
    }
    case 14: // 11. Silo relief valve opens in brief bursts
        for(int i=0;i<3;++i) {
            float a=cycle(time*.22f+.033f*i);
            if(a<.26f)puff(0,0,roof,a/.26f,.7f,{.9f,.77f,.49f},.41f);
        }
        break;
    case 15: // 12. Heavy foundry mouth and falling slag
        draw(Atlas::kGlow,0,ry*.76f,8,33,14,0,fire,.52f+pulse*.28f,true);
        sparks(0,ry*.78f,9,cycle(time*(working?2.2f:.91f)),18,gold);
        break;
    case 16: // 13. Starport corner strobes in diagonal pairs
        for(int i=0;i<4;++i) {
            float a=cycle(time*.55f+(i==1||i==2?.5f:0.f));
            lamp((i&1?1:-1)*rx*.81f,(i&2?1:-1)*ry*.81f,6,gold,15,a<.14f?1.f-a*5.f:.19f);
        }
        break;
    case 17: // 14. Repair lift diagnostics traversing the pit
        for(int i=-2;i<=2;++i)
            draw(Atlas::kGlow,rx*.3f*i,ry*(breath(1.94f)-.5f),4,6,5,0,aqua,.46f,true);
        break;
    case 18: // 15. Research centre ion cascade
        for (int i=0;i<5;++i) {
            float a=cycle(time*.52f+.2f*i), r=time*1.52f+i*2.4f;
            draw(Atlas::kSpark,rx*.21f*std::cos(r),ry*.21f*std::sin(r),roof*(.72f+.56f*a),5,5,0,
                 ice,.86f*std::sin(pi*a),true);
        }
        break;
    case 19: // 16. Atreides weather collector, condensing mist
        for (int i=0;i<6;++i) {
            float a=cycle(time*.37f+i/6.f), r=4.f*a+i*2.1f;
            draw(Atlas::kGlow,rx*(1-a)*.52f*std::cos(r),ry*(1-a)*.52f*std::sin(r),roof+6-9*a,
                 12,8,0,ice,.35f*std::sin(pi*a),true);
        }
        break;
    case 20: // 17. Missile silo, drifting cinders
        for(int i=0;i<7;++i) {
            float a=cycle(time*.27f+i/7.f);
            draw(Atlas::kSpark,rx*.3f*std::cos(i*2.2f)+a*a*12,ry*.23f*std::sin(float(i)),
                 roof*.65f+27*a,4,5,0,fire,(1-a)*.97f,true);
        }
        break;
    case 21: // 18. Ordos condensers, low green vapour
        for(int i=0;i<4;++i) {
            float a=cycle(time*.33f+i*.25f);
            draw(Atlas::kGas,rx*(a-.5f),ry*.8f+8*a,6+5*a,15+17*a,11+9*a,10,aqua,.24f*std::sin(pi*a),false);
        }
        break;
    case 22: // 19. Imperial signal tower, alternating gold and ivory rays
        lamp(0,0,roof,gold,21,.41f+.53f*pulse);
        draw(Atlas::kStreak,0,0,roof,8+21*pulse,3,0,white,.7f*pulse,true);
        draw(Atlas::kStreak,0,0,roof,21-10*pulse,3,90,gold,.71f,true);
        break;
    }
}
} // namespace d2k::render3d::foundry
