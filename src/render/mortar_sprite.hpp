#pragma once
#include "game/mortar.hpp"
#include <SDL3/SDL_render.h>
#include <algorithm>
#include <cmath>

namespace d2k::render {
// Small screen-facing vector sprite. Local +X points down the projected flight
// tangent. Draw the whole silhouette, fins and highlight in one SDL batch.
namespace mortar_art {
using Point = SDL_FPoint;
using Color = SDL_FColor;
struct Sprite {
    Point origin, axis;
    float scale;
    SDL_Vertex v[192];
    int n=0;
    Point point(float x,float y) const {
        return {origin.x + (axis.x*x-axis.y*y)*scale, origin.y + (axis.y*x+axis.x*y)*scale};
    }
    void tri(Point a,Point b,Point c,Color color) {
        v[n++]={a,color,{}};
        v[n++]={b,color,{}};
        v[n++]={c,color,{}};
    }
    void band(float x,float y,float u,float h,float k,Color c) {
        Point a=point(x,y-h), b=point(u,y-k), d=point(x,y+h), e=point(u,y+k);
        tri(a,b,e,c);
        tri(a,e,d,c);
    }
    void draw(SDL_Renderer* r) { SDL_RenderGeometry(r,nullptr,v,n,nullptr,0); }
};
inline Point direction(Point p, Point q) {
    const float x=q.x-p.x, y=q.y-p.y, d=std::hypot(x,y);
    return d>.02f ? Point{x/d,y/d} : Point{1,0};
}
constexpr Color ink{.08f,.056f,.04f,1}, steel{.31f,.39f,.45f,1}, gold{1,.64f,.08f,1}, hot{1,1,.82f,1};
inline void shell(SDL_Renderer* r,Point a,Point b,Point ground,float scale) {
    Sprite s{a,direction(a,b),scale,{}};
    s.origin=ground;
    s.band(-5,0,0,.3f,1.6f,{.09f,.04f,.01f,.42f});
    s.band(0,0,5,1.6f,.3f,{.09f,.04f,.01f,.42f});
    s.origin=a;
    // Amber wake, white-hot tail, steel stabilisers, ochre band and brass cap.
    s.band(-19,0,-5,.05f,2.5f,{1,.38f,.04f,.36f});
    s.band(-14,0,-5,.15f,1.35f,{1,.67f,.16f,.94f});
    s.band(-11,0,-5,.08f,.8f,hot);
    s.band(-6,0,-3.6f,2.75f,1,ink);
    s.band(-5.4f,0,-4,1.9f,.6f,steel);
    s.band(-4,0,-1,1.1f,2.4f,ink);
    s.band(-1,0,2.6f,2.4f,2.25f,ink);
    s.band(2.6f,0,6,2.25f,.2f,ink);
    s.band(-3.1f,0,-.8f,.55f,1.65f,steel);
    s.band(-.8f,0,2,1.65f,1.55f,steel);
    s.band(-1.25f,0,-.1f,1.65f,1.65f,gold);
    s.band(2,0,5.3f,1.6f,.15f,gold);
    s.band(-1.6f,-.93f,3.2f,.3f,.42f,hot);
    s.draw(r);
}
inline void burst(SDL_Renderer* r,Point a,Point b,float scale,unsigned age) {
    Sprite s{a,direction(a,b),scale,{}};
    const float distance=std::hypot(b.x-a.x,b.y-a.y)/scale;
    if (distance<3) return;
    const float advance=float(age%3)*.31f;
    const float from=distance*(.12f+advance), to=std::min(distance,from+distance*.42f);
    const float kick=float(int(age/3)-1)*.6f;
    s.band(from,kick,to,1.25f,1.6f,{1,.37f,.03f,.55f});
    s.band(from,kick,to,.17f,.8f,hot);
    if (age%3!=2) {
        s.band(0,0,3,.2f,2.6f,{1,.42f,.08f,.88f});
        s.band(3,0,9,2.6f,.06f,gold);
        s.band(1,0,7,1.25f,.1f,hot);
        s.band(2,0,3,4,.2f,hot);
    }
    s.draw(r);
}
} // namespace mortar_art

template<class Project,class Hidden>
void drawMortarFire(SDL_Renderer* r,const game::World& w,Project project,Hidden hidden) {
    using namespace mortar_art;
    const auto& t=w.rules().templates->bin;
    if (!game::mortar::shell(t,t.weaponCount-1)) return;
    auto size=[&](float x,float y,float z,Point p) {
        Point q;
        if (!project(x+8,y,z,q.x,q.y)) return 1.f;
        return std::clamp(std::hypot(q.x-p.x,q.y-p.y)*.078f,.92f,2.35f);
    };
    for (const auto& side:w.sides()) for (int i=side.firstBullet;i>=0;i=side.nextObject(i)) {
        const auto& b=side.bullets[i];
        if (!b.alive || b.delay || !game::mortar::shell(t,b.type)) continue;
        const float x=float(b.posX)/65536, y=float(b.posY)/65536;
        if (hidden(x,y)) continue;
        // Reconstruct elapsed steps from the saved vertical speed. Exaggerate
        // only the displayed apex; collision, impact time and damage stay fixed.
        const float elapsed=std::max(0.f,float(b.fallSpeed)/4096+b.moveSteps);
        const float left=float(b.moveSteps);
        const float z=6+.16f*elapsed*left;
        Point a,bearing,ground;
        if (!project(x,y,z,a.x,a.y) || !project(x,y,0,ground.x,ground.y) ||
            !project(x+float(b.speedX)/65536,y+float(b.speedY)/65536,
                     z+.16f*(left-elapsed),bearing.x,bearing.y)) continue;
        shell(r,a,bearing,ground,size(x,y,z,a));
    }
    // One LMG damage event represents a three-pulse burst. The visual pulses
    // do not create extra bullets, sounds, damage or random draws.
    for (const auto& e:w.shotEvents()) {
        const auto age=w.gameTicks()-e.tick;
        if (e.weapon!=0 || age>=9) continue;
        const auto& side=w.sides()[e.side];
        if (e.firer<0 || e.firer>=side.poolSize() || side.links[e.firer].kind!=game::SlotKind::Unit ||
            !game::mortar::armed(t,w.unitTemplate(side.units[e.firer])) ||
            hidden(e.srcX,e.srcY) || hidden(e.dstX,e.dstY)) continue;
        Point a,b;
        if (project(e.srcX,e.srcY,7,a.x,a.y) && project(e.dstX,e.dstY,4,b.x,b.y))
            burst(r,a,b,size(e.srcX,e.srcY,7,a),age);
    }
}
} // namespace d2k::render
