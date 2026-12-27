#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace d2k::render {
// Pure presentation. The funnel uses warm dust, the defensive field a colder, higher cloud.
template<class Project>
void stormFront(SDL_Renderer* renderer, float x, float y, int step, float fade, bool field, Project project) {
    if (fade < .02f) return;
    const float time = step*.05f;
    const float altitude = field ? 164.f : 271.f;
    auto screen = [&](float a,float b,float h,SDL_FPoint& p) { return project(x+a,y+b,h,p.x,p.y); };
    SDL_FPoint c{}, foot{}, side{}, other{};
    if (!screen(0,0,altitude,c) || !screen(0,0,0,foot) || !screen(24,0,0,side) || !screen(0,24,0,other)) return;
    const float zoom=std::clamp(std::max(std::hypot(side.x-foot.x,side.y-foot.y),
                                         std::hypot(other.x-foot.x,other.y-foot.y))/24.f,.35f,9.f);
    int sw=0, sh=0; SDL_GetCurrentRenderOutputSize(renderer,&sw,&sh);
    const float margin=255*zoom;
    if (c.x < -margin || c.x > sw+margin || std::max(c.y,foot.y)<-margin || std::min(c.y,foot.y)>sh+margin) return;
    // Reuse a bounded scratch buffer, and submit all of the soft lights and forks in one batch.
    static thread_local std::vector<SDL_Vertex> mesh;
    mesh.clear(); if (mesh.capacity()<12288) mesh.reserve(12288);
    auto vertex=[&](SDL_FPoint p,SDL_FColor colour){mesh.push_back({p,colour,{0,0}});};
    auto puff=[&](SDL_FPoint p,float rx,float ry,SDL_FColor tint) {
        SDL_FColor edge=tint; edge.a=0;
        SDL_FPoint prev{p.x+rx*zoom,p.y};
        for (int j=1;j<=18;++j) {
            const float a=j*.34906585f;
            const SDL_FPoint now{p.x+rx*zoom*std::cos(a),p.y+ry*zoom*std::sin(a)};
            vertex(p,tint); vertex(prev,edge); vertex(now,edge); prev=now;
        }
    };
    auto ray=[&](SDL_FPoint p, SDL_FPoint q, float width, SDL_FColor colour) {
        const float dx=q.x-p.x,dy=q.y-p.y;
        const float k=width*zoom/std::max(.2f,std::hypot(dx,dy));
        const SDL_FPoint a{p.x-dy*k,p.y+dx*k},b{p.x+dy*k,p.y-dx*k},d{q.x+dy*k,q.y-dx*k},e{q.x-dy*k,q.y+dx*k};
        vertex(a,colour);vertex(b,colour);vertex(d,colour);vertex(d,colour);vertex(e,colour);vertex(a,colour);
    };
    auto noise=[](unsigned v){v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;return float(v&65535)/32768.f-1.f;};
    const int cycle=step/26;
    const int age=step%26;
    const float flash=std::max(0.f,1.f-std::abs(age-6)/7.f);
    for (int j=0;j<40;++j) {
        const float a=j*2.39996f+time*(.19f+noise(j)*.07f);
        const float r=(field?52.f:97.f)+noise(23+j)*39.f;
        SDL_FPoint p;
        if(!screen(r*std::cos(a),r*std::sin(a),altitude+noise(j+72)*31,p))continue;
        const float l=.13f+.044f*noise(j+79)+flash*.09f;
        const float size=68+noise(20+j)*24;
        puff(p,size, size*.57f, {l,l+.035f,l+.095f,.63f*fade});
        p.y-=size*.23f*zoom;
        puff(p,size*.76f,size*.35f,{l+.17f,l+.22f,l+.28f,.33f*fade});
    }
    for(int j=0;j<5;++j) {
        const int t=age-(j%3);
        if (t<1 || t>12) continue;
        const float k=fade*std::min(1.f,t*.65f)*std::exp(-.27f*std::max(0,t-4));
        const unsigned seed=unsigned(cycle)*9173u+unsigned(j)*239u+42u;
        const float a=j*1.256637f+cycle*.81f+noise(seed)*.28f;
        const float dx=std::cos(a),dy=std::sin(a),r=(field?82:110)+noise(seed+1)*31;
        SDL_FPoint p;
        if(!screen(dx*54,dy*54,altitude,p))continue;
        puff(p,54,32,{.38f,.62f,1,.68f*k});
        for(int h=1;h<=16;++h) {
            const float u=h/16.f, spread=std::sin(u*3.14159f);
            const float radius=54+(r-54)*u;
            SDL_FPoint q;
            if(!screen(dx*radius+spread*noise(seed+h)*18,dy*radius+spread*noise(seed+40+h)*18,altitude*(1-u),q))break;
            ray(p,q,4.8f,{.23f,.50f,1,.15f*k});
            ray(p,q,1.9f,{.33f,.7f,1,.44f*k});
            ray(p,q,.64f,{.89f,.99f,1,k});
            if(h==5||h==9) {
                auto fork=p;
                for(int b=0;b<5;++b) {
                    SDL_FPoint tip{fork.x+(dx*5+noise(seed+h*11+b)*9)*zoom,fork.y+(4+noise(seed+b)*5)*zoom};
                    ray(fork,tip,.42f,{.63f,.86f,1,.75f*k}); fork=tip;
                }
            }
            p=q;
        }
        puff(p,36,19,{.27f,.66f,1,.71f*k});
        puff(p,12,8,{1,1,1,k});
    }
    SDL_BlendMode old;SDL_GetRenderDrawBlendMode(renderer,&old);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    if (!mesh.empty()) SDL_RenderGeometry(renderer,nullptr,mesh.data(),int(mesh.size()),nullptr,0);
    SDL_SetRenderDrawBlendMode(renderer,old);
}
} // namespace d2k::render
