#pragma once
#include "game/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace d2k::game::specialists {
// Only the stock campaign copy has the free slots below. Keep the base sprite,
// sound and weapon data, including the original R16 frame offsets.
struct Design {
    int chassis, hp, cost, rate, delay;
    const char *key, *uk, *en, *hint, *fallback;
};
inline constexpr Design designs[] = {
    {7,1050,650,29,47,"D2K_TIDE","Роса","Dew","На стоянці ремонтує одну машину до 75%","Park to repair one vehicle up to 75%"},
    {10,2850,940,20,57,"D2K_EMBER","Жар","Ember","Нижче 50% міцності перезарядка на 25% коротша","Below half hull, reload time drops 25%"},
    {6,1050,540,36,19,"D2K_MIRAGE","Марево","Mirage","У русі отримує на 25% менше бойової шкоди","Moving reduces incoming combat damage by 25%"},
    {15,1900,960,20,90,"D2K_WARD","Бастіон","Bastion","Приймає 20% шкоди піхоти поруч до половини броні","Absorbs 20% of nearby infantry damage down to half hull"}
};
inline constexpr int first=30;
inline int role(const formats::TemplatesBin& t, int id) {
    if (id < first || id >= first+4 || t.unitCount != first+4) return -1;
    return std::strncmp(t.unitNames[id], designs[id-first].key, sizeof(t.unitNames[id]))==0 ? id-first : -1;
}
inline int art(const formats::TemplatesBin& t, int id) {
    const int r=role(t,id);
    return r<0 ? id : designs[r].chassis;
}
inline void install(formats::Templates& data) {
    auto& t=data.bin;
    if (t.unitCount!=first || t.unitGroupCount>formats::kMaxUnitTypes-4 || t.buildingCount!=62 ||
        data.unitName(7)!="QUAD" || data.unitName(6)!="RAIDER" || data.unitName(10)!="HARKONNEN COMBAT TANK" ||
        data.unitName(15)!="SIEGE TANK" || data.unitName(29)!="MP SARDAUKAR") return;
    for (int r=0;r<4;++r) {
        const auto& d=designs[r];
        const int i=t.unitCount++, group=t.unitGroupCount++;
        auto& u=t.units[i];
        u=t.units[d.chassis];
        u.unitGroup=static_cast<std::uint8_t>(group);
        u.ownerHouse=u.prereq1OwnerHouse=static_cast<std::uint8_t>(1u<<r);
        u.prereq1UpgradesNeeded=0;
        u.prereq2BuildingGroup=18;
        u.techLevel=6;
        u.hitPoints=d.hp;
        u.cost=d.cost;
        u.buildSpeed=d.rate;
        u.primaryWeaponLongDelay=static_cast<std::uint8_t>(d.delay);
        u.availableInStarport=u.multiplayerOnly=0;
        std::snprintf(t.unitNames[i],sizeof(t.unitNames[i]),"%s",d.key);
        std::snprintf(t.unitGroupNames[group],sizeof(t.unitGroupNames[group]),"%s",d.key);
        for (auto& slot:data.unitHouseVersion[group]) slot=i;
    }
}

inline bool grounded(const Unit& u) {
    return u.alive && u.health>0 && !(u.flags&(unit_flags::kCarried|unit_flags::kFlying|unit_flags::kInvulnerable)) &&
        u.state!=UnitState::Dead && u.state!=UnitState::LeavingBuilding;
}
inline bool moving(const World& w,const Unit& u) {
    return w.modernMovement() ? u.mm.speed!=0 : u.posSteps!=0;
}
inline bool nearby(const Unit& a,const Unit& b) {
    int dx=a.blockFromX-b.blockFromX, dy=a.blockFromY-b.blockFromY;
    return dx*dx+dy*dy<=9;
}
// One recipient per parked tender and at most one pulse per recipient.
// The game clock and stable side list fully determine the next pulse on reload.
inline void service(World& w) {
    if (w.gameTicks()%40 || !w.labCampaign(w.mySide())) return;
    auto& s=w.sides()[w.mySide()];
    const auto& t=w.rules().templates->bin;
    if (!s.unitsExistPerType[first] || role(t,first)!=0) return;
    std::vector<int> served;
    for(int j=s.firstUnit;j>=0;j=s.nextObject(j)){
        auto& tender=s.units[j];
        if(tender.type!=first || !grounded(tender) || moving(w,tender) || tender.state!=UnitState::Idle) continue;
        int pick=-1, worst=751;
        for(int i=s.firstUnit;i>=0;i=s.nextObject(i)){
            auto& v=s.units[i];
            if(v.type==first || !grounded(v) || !nearby(v,tender)) continue;
            const auto& spec=w.unitTemplate(v);
            if(spec.isInfantry || spec.specialBehavior==behaviour::kSandworm || !spec.hitPoints) continue;
            const int fraction=int(1000LL*v.health/spec.hitPoints);
            if(fraction>=worst || int(spec.hitPoints*3/4)<=v.health ||
               std::find(served.begin(),served.end(),i)!=served.end()) continue;
            pick=i;worst=fraction;
        }
        if(pick>=0) {
            auto& target=s.units[pick];
            target.health=std::min(int(w.unitTemplate(target).hitPoints*3/4),target.health+36);
            served.push_back(pick);
        }
    }
}
inline void reload(const World& w,Unit& u) {
    if (u.type!=31 || role(w.rules().templates->bin,u.type)!=1) return;
    if (u.health>0 && 2LL*u.health<w.unitTemplate(u).hitPoints && u.reloadDelay)
        u.reloadDelay=static_cast<std::uint8_t>(std::max(1,(int(u.reloadDelay)*3+2)/4));
}
inline std::uint32_t cover(World& w,Unit& v,std::uint32_t amount) {
    const auto& t=w.rules().templates->bin;
    if (amount==0 || v.side!=w.mySide() || t.unitCount!=34) return amount;
    if (role(t,v.type)==2 && moving(w,v)) return amount-amount/4;
    auto& s=w.sides()[v.side];
    if (amount<5 || !s.unitsExistPerType[33] || !w.unitTemplate(v).isInfantry || role(t,33)!=3) return amount;
    int best=0;
    Unit* guard=nullptr;
    for (int i=s.firstUnit;i>=0;i=s.nextObject(i)) {
        auto& u=s.units[i];
        if(u.type!=33 || !grounded(u) || !nearby(u,v)) continue;
        const int room=u.health-int(w.unitTemplate(u).hitPoints/2);
        if(room>best) {guard=&u;best=room;}
    }
    if(guard){
        const int share=std::min(best,int(amount/5));
        guard->health-=share;
        amount-=share;
    }
    return amount;
}
} // namespace d2k::game::specialists
