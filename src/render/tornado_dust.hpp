#pragma once
#include "game/world.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace d2k::render {
// One rotation clock for the rim, rising bands, ground skirt and lean.
inline float stormClock(const game::Tornado& v) { return float(v.age+v.lift) * .025f; }
inline constexpr float kFunnelHeight = 304.f;
inline float stormFade(const game::Tornado& v) {
    return std::clamp(std::min(float(v.age)/7,
        (game::Tornado::lifetime+1-v.age)/9.f),0.f,1.f);
}

// The lean increases with height, leaving the foot on the actual impact cell.
inline SDL_FPoint stormAxis(const game::Tornado& v, float h) {
    const float clock = stormClock(v);
    return {v.x + h*(25 + 14*std::sin(clock*.72f+h)), v.y + h*(-16 + 12*std::cos(clock*.65f+h))};
}

// Wind the same three rising streams through world space in both renderers.
// Analytic motion freezes on pause and resumes immediately on load.
template<class Emit>
void tornadoDust(const game::Tornado& v, Emit emit) {
    if (!v.age) return;
    const float time = stormClock(v);
    const float fade = stormFade(v);
    constexpr float tau = 6.2831853f;
    for (int i=0; i<168; ++i) {
        const bool skirt = i>=120;
        const float phase = float(i)*2.399963f;
        const float k = phase/tau + time*(skirt ? 0.47f : 0.26f);
        const float h = k-std::floor(k);
        const float a = time*(skirt ? 1.1f : .86f) + (i%3)*tau/3 + h*(skirt ? 2.2f : 6.2f) + .17f*std::sin(phase);
        const float radius = (skirt ? 12+84*h : 10+68*h*h+4*std::sin(phase)) * (.55f+.45f*fade);
        const auto axis = stormAxis(v, skirt ? 0 : h*fade);
        const float x = axis.x + radius*std::cos(a);
        const float y = axis.y + radius*std::sin(a);
        const float z = skirt ? 5+8*h : 4+kFunnelHeight*h*fade;
        const float size = (skirt ? 21+25*h : 30+29*h) * (1+.16f*std::cos(phase));
        const float density = fade * std::min({1.f,h*10,(1-h)*7}) * (skirt ? .19f : .38f);
        // Sun-facing ridges catch ochre light. The hollow side stays dark.
        const float sun = .5f+.5f*std::cos(a+.65f);
        const float light = .32f+.39f*sun+.17f*h+.056f*std::cos(phase*2);
        if (!skirt && i%2==0) {
            // A finer, offset spiral visible between the main dust banks.
            const float b = a+.65f+.32f*std::sin(h*tau-time);
            const float r = radius*.79f;
            emit(168+i/2, axis.x+r*std::cos(b), axis.y+r*std::sin(b), z,
                 size*.53f, density*.71f, .38f+.56f*sun, b);
        }
        emit(i,x,y,z,size,density,light,a);
    }
}

// Project an open, flared rim in world space. UVs travel around the axis,
// while the lighting stays in the world. No work when the storm is hidden.
template<class Project>
void drawStormEye(SDL_Renderer* renderer, SDL_Texture* eye, const game::Tornado& v, float night, Project project) {
    const float fade = stormFade(v);
    if (!eye || fade < .03f) return;
    constexpr int segments = 48, bands = 7;
    constexpr float radii[bands] = {5, 18, 37, 57, 78, 98, 119};
    constexpr float heights[bands] = {211, 246, 277, 298, kFunnelHeight, 300, 297};
    constexpr float alpha[bands] = {0, .72f, .92f, .91f, .78f, .47f, 0};
    SDL_Vertex verts[segments * bands];
    int indices[segments * (bands-1) * 6];
    int n = 0;
    const float turn = stormClock(v)*.64f;
    for (int row=0; row<bands; ++row) {
        const auto axis = stormAxis(v, fade*heights[row]/kFunnelHeight);
        const float uv = .49f*radii[row]/radii[bands-1];
        for (int i=0; i<segments; ++i) {
            const float angle = 6.2831853f*i/segments;
            const float radius = radii[row]*(.55f+.45f*fade);
            const int j = row*segments+i;
            auto& q = verts[j];
            if (!project(axis.x+radius*std::cos(angle),axis.y+radius*std::sin(angle),heights[row]*fade,
                         q.position.x,q.position.y)) return;
            q.tex_coord = {.5f+uv*std::cos(angle-turn), .5f+uv*std::sin(angle-turn)};
            const float spiral = std::cos(3*(angle-turn)-row*.9f);
            const float l = .87f+.105f*std::cos(angle+.65f)+.055f*spiral;
            q.color = {l*(1-.67f*night),l*(1-.58f*night),l*(1-.38f*night),fade*alpha[row]};
            if (!row) continue;
            const int k = row*segments + (i+1)%segments;
            indices[n++]=j-segments; indices[n++]=k-segments; indices[n++]=k;
            indices[n++]=j-segments; indices[n++]=k; indices[n++]=j;
        }
    }
    SDL_RenderGeometry(renderer,eye,verts,segments*bands,indices,n);
}

// Soft radial fans for 2D and for 3D without cinematic particle support.
template<class Project>
void drawTornado(SDL_Renderer* renderer, const game::Tornado& storm, Project project) {
    if (!storm.age) return;
    std::vector<SDL_Vertex> vertices;
    vertices.reserve(228*24);
    tornadoDust(storm,[&](int,float x,float y,float z,float size,float opacity,float light,float) {
        float sx,sy,tx,ty;
        if (!project(x,y,z,sx,sy) || !project(x,y,z+size,tx,ty)) return;
        float r = std::max(2.f,std::hypot(tx-sx,ty-sy)*.65f);
        SDL_FColor c{light,.72f*light,.42f*light,opacity*.57f};
        const SDL_Vertex center{{sx,sy},c,{}};
        c.a=0;
        SDL_Vertex prev{{sx+r,sy},c,{}};
        for (int k=1;k<=8;++k) {
            const float angle=.78539816f*k;
            SDL_Vertex p{{sx+r*std::cos(angle),sy+r*std::sin(angle)},c,{}};
            vertices.insert(vertices.end(),{center,prev,p});
            prev=p;
        }
    });
    if (vertices.empty()) return;
    SDL_BlendMode old=SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(renderer,&old);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_RenderGeometry(renderer,nullptr,vertices.data(),int(vertices.size()),nullptr,0);
    SDL_SetRenderDrawBlendMode(renderer,old);
}
} // namespace d2k::render
