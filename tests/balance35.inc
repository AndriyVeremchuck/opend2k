#include "game/air_support.hpp"

void testBalancedTeams() {
    CombatFixture f;
    auto w = f.world(44,44);
    w->setModernAi(true);
    w->setDiplomacy(0,1,1);
    w->setDiplomacy(1,0,1);
    w->revealMap();
    int source = w->addUnit(0,kTank,10,10,10,10);
    int peers[6];
    auto& them = w->sides()[1];
    for (int k=0;k<6;++k) {
        int x = 11+k%2, y = 9+k/2;
        peers[k] = w->addUnit(1,kInfantry,x,y,x,y);
        them.units[peers[k]].groupId = k==5 ? 4 : 2;
    }
    Unit& hit = them.units[peers[0]];
    hit.lastAttacked=0;
    hit.attackerSide=0;
    hit.attackerIndex=source;
    CHECK(tactics::supportInfantry(*w,1)==5);
    for (int i=0;i<5;++i) {
        CHECK(them.units[peers[i]].enemyIndex==source);
        CHECK(them.units[peers[i]].groupId==2);
    }
    CHECK(them.units[peers[5]].enemyIndex==kNoIndex);

    auto& t=f.templates->bin;
    std::strcpy(t.unitNames[kTrike],"MISSILE TANK");
    auto z=f.world(40,40);
    z->setModernAi(true);
    z->setDiplomacy(0,1,1);
    z->setDiplomacy(1,0,1);
    z->revealMap();
    const int objective=z->addBuilding(0,kTurret,8,10,true,true);
    const int aa=z->addUnit(0,kTrike,11,10,11,10);
    const int gun=z->addUnit(1,kTank,14,10,14,10);
    const int far=z->addUnit(1,kTank,30,10,30,10);
    CHECK(tactics::raidObjective(*z,1,0)==z->building(0,objective));
    CHECK(tactics::coverRaid(*z,1,0)==1);
    CHECK(z->unit(1,gun)->enemyIndex==aa && z->unit(1,far)->enemyIndex==kNoIndex);
    z->setModernAi(false);
    CHECK(tactics::coverRaid(*z,1,0)==0);
    z->setModernAi(true);
    z->unit(0,aa)->flags |= unit_flags::kNotDrawn;
    CHECK(tactics::coverRaid(*z,1,0)==0);

    t.units[kDummy].specialBehavior=behaviour::kOrnithopter;
    t.projectileArtDirections[2]=32;
    t.weapons[2].flags=weapon_flags::kHoming;
    for(int owner:{0,1}) {
        auto v=f.world(44,44);
        v->setDiplomacy(0,1,1);
        v->setDiplomacy(1,0,1);
        v->revealMap();
        const int first=v->addUnit(owner,kTrike,10,10,10,10);
        const int next=v->addUnit(owner,kTrike,10,11,10,11);
        for (int k=0;k<2;++k) v->addUnit(1-owner,kDummy,13,10+k,13,10+k);
        Unit& gunner=*v->unit(owner,next);
        const Unit* chosen=tactics::intercept(*v,gunner);
        CHECK(chosen!=nullptr);
        if(!chosen) continue;
        int b=v->addBullet(owner,2,0,first,336,336,432,336,chosen->index,1-owner);
        CHECK(b>=0);
        const Unit* split=tactics::intercept(*v,gunner);
        CHECK(split && split->index!=chosen->index);
    }
    // A reinforcement Carryall has both the carried bit and mission
    // protection. Preserve the lock between guard scans while turning.
    t.units[kDummy].specialBehavior=behaviour::kCarryall;
    for (int owner:{0,1}) {
        auto v=f.world(44,44);
        v->setDiplomacy(0,1,1);
        v->setDiplomacy(1,0,1);
        v->revealMap();
        const int gun=v->addUnit(owner,kTrike,10,10,10,10);
        const int ship=v->addUnit(1-owner,kDummy,12,10,12,10);
        Unit& u=*v->unit(owner,gun);
        Unit& carrier=*v->unit(1-owner,ship);
        // Carryalls spawn outside the map and fly in to the requested tile.
        carrier.blockFromX=carrier.blockToX=12;
        carrier.blockFromY=carrier.blockToY=10;
        carrier.posX=(12*32+16)*65536;
        carrier.posY=(10*32+16)*65536;
        carrier.state=UnitState::Idle;
        carrier.flags|=unit_flags::kCarried | unit_flags::kInvulnerable;
        CHECK(!tactics::intercept(*v,u));
        carrier.flags|=0x800;
        CHECK(tactics::intercept(*v,u)==&carrier);
        u.enemySide=1-owner;
        u.enemyIndex=ship;
        u.state=UnitState::Guarding;
        u.rememberX=10;
        u.rememberY=10;
        u.reloadDelay=8;
        v->tick();
        CHECK(u.enemyIndex==ship && u.enemySide==1-owner);
    }
    std::puts("D2K-35 AI infantry support, pre-strike fire, air assignment checked");
}
