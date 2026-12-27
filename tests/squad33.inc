#include "game/infantry_squads.hpp"
#include "game/air_defence.hpp"

void checkFieldTeams(bool lethal) {
    CombatFixture f;
    if (!lethal) f.templates->bin.weapons[0].damage=20;
    auto w = f.world(40,40);
    w->setModernMovement(true);
    w->setDiplomacy(0,1,1);
    w->revealMap();
    auto& me = w->sides()[0];
    int ids[11];
    for (int i=0; i<11; ++i) ids[i]=w->addUnit(0,kInfantry,8+i%4,8+i/4,8+i%4,8+i/4);
    const int remote=w->addUnit(0,kInfantry,28,28,28,28);
    me.units[ids[2]].groupId=1;
    const auto teams=InfantrySquads(*w);
    for(int i:ids) {
        int count=0;
        for(int j:ids) count+=teams.together(i,j);
        CHECK(count==(i==ids[2]?0:5));
        CHECK(!teams.together(i,remote));
    }
    InfantrySquads::select(*w, me.units[ids[0]]);
    CHECK(w->orderGroup(0).size()==5 && me.units[ids[2]].groupId==1);
    auto loaded=f.world(40,40);
    loadWorldState(*loaded,saveWorldState(*w));
    auto saved=InfantrySquads(*loaded);
    for(int i:ids) for(int j:ids) CHECK(teams.together(i,j)==saved.together(i,j));
    const int enemy=w->addUnit(1,kTank,18,8,18,8);
    w->damageTiles(fixToPixel(me.units[ids[0]].posX),fixToPixel(me.units[ids[0]].posY),0,0,1,enemy,false);
    w->tick();
    int responding=0;
    for(int i:ids) if (teams.together(i,ids[0]) && me.units[i].enemyIndex==enemy && me.units[i].enemySide==1) ++responding;
    std::printf("automatic teams: 2 x 5, responses %d, manual and distant excluded\n",responding);
    CHECK((me.units[ids[0]].health==0)==lethal);
    CHECK(responding==(lethal?4:5));
    auto few=f.world(36,36);
    int small[4];
    for(int n=0;n<4;++n) small[n]=few->addUnit(0,kInfantry,4+n,7,4+n,7);
    const int vehicle=few->addUnit(0,kTank,5,6,5,6);
    const int extra=few->addUnit(0,kInfantry,5,8,5,8);
    few->sides()[0].units[extra].flags |= unit_flags::kCarried;
    for(int i:small) CHECK(InfantrySquads(*few).together(i,small[0]));
    CHECK(!InfantrySquads(*few).together(extra,small[0]));
    CHECK(!InfantrySquads::eligible(*few,few->sides()[0].units[vehicle]));
}

void testFieldTeams() {
    checkFieldTeams(false);
    checkFieldTeams(true);
    CombatFixture f;
    auto& bin=f.templates->bin;
    bin.units[kTrike]=bin.units[kInfantry];
    std::strcpy(bin.unitNames[kTrike],"TROOPER");
    bin.units[kDummy].specialBehavior=behaviour::kHarvester;
    auto w=f.world(32,32);
    auto& me=w->sides()[0];
    int ids[10];
    for(int n=0;n<10;++n){
        int x=10+n%3,y=10+n/3;
        ids[n]=w->addUnit(0,n<6?kTrike:kInfantry,x,y,x,y);
        CHECK(ids[n]>=0);
    }
    InfantrySquads squads(*w);
    for(int i:ids){
        int size=0,rockets=0;
        for(int j:ids) if(squads.together(i,j)){
            ++size;
            rockets+=me.units[j].type==kTrike;
        }
        CHECK(size==5 && rockets==3);
    }
    me.units[ids[9]].health=0;
    auto regroup=InfantrySquads(*w);
    int members=0;
    for(int j:ids) members+=regroup.together(ids[8],j);
    CHECK(members==5 && !regroup.together(ids[8],ids[9]));
    int h=w->addUnit(0,kDummy,18,18,18,18);
    int h2=w->addUnit(0,kDummy,19,18,19,18);
    me.units[h].selected=true;
    render::filterBoxHarvesters(*w,0);
    CHECK(me.units[h].selected);
    me.units[h2].selected=true;
    render::filterBoxHarvesters(*w,0);
    CHECK(me.units[h].selected && me.units[h2].selected);
    me.units[ids[0]].selected=true;
    render::filterBoxHarvesters(*w,0);
    CHECK(!me.units[h].selected && !me.units[h2].selected && me.units[ids[0]].selected);
    std::puts("D2K-57 mixed squads, replacements and harvester-only selection");
}

void testAirDefence() {
    for (int mode=0;mode<4;++mode) for(bool infantry:{false,true}) {
        CombatFixture f;
        auto& t=f.templates->bin;
        const int type=infantry?kInfantry:kTank, weapon=infantry?1:0;
        std::strcpy(t.unitNames[type],infantry?"TROOPER":"MISSILE TANK");
        t.weapons[weapon].range=infantry?96:192;
        t.weapons[weapon].antiAircraft=!infantry;
        t.weapons[weapon].flags=infantry?0:weapon_flags::kHoming;
        t.weapons[weapon].projectileSpeed=614400;
        t.projectileArtDirections[weapon]=32;
        t.units[kDummy].specialBehavior=behaviour::kOrnithopter;
        auto w=f.world(48,40);
        w->setModernMovement(true);
        w->setDiplomacy(0,1,1);
        w->revealMap();
        auto& me=w->sides()[0];
        int id=w->addUnit(0,type,10,10,10,10);
        auto& u=me.units[id];
        u.selected=true;
        u.reloadDelay=0;
        int x=infantry?12:15;
        const int enemy=w->addUnit(1,kDummy,x,10,x,10);
        auto& e=w->sides()[1].units[enemy];
        e.state=UnitState::Idle;
        CHECK(tactics::intercept(*w,u)==&e);
        t.units[kDummy].specialBehavior=behaviour::kFrigate;
        CHECK(!tactics::intercept(*w,u));
        t.units[kDummy].specialBehavior=behaviour::kOrnithopter;
        const int ordinary=w->addUnit(0,kTrike,10,11,10,11);
        CHECK(!tactics::intercept(*w,me.units[ordinary]));
        e.flags|=unit_flags::kNotDrawn;
        CHECK(!tactics::intercept(*w,u));
        e.flags&=~unit_flags::kNotDrawn;
        w->setDiplomacy(0,1,0);
        CHECK(!tactics::intercept(*w,u));
        w->setDiplomacy(0,1,1);
        if(mode==1) CHECK(w->orderGuardSelected(0));
        if(mode==2) CHECK(w->orderAttackAll(0,true)==1);
        if(mode==3) w->orderAttackMove(0,id,20,10);
        bool rising=false;
        for(int n=0;n<160 && e.health==400;++n) {
            w->tick();
            for(int i=me.firstBullet;i>=0;i=me.nextObject(i)) {
                const auto& b=me.bullets[i];
                if (b.homingIndex==enemy && (b.flags & weapon_flags::kHoming) && b.posZ>0x60000) rising=true;
            }
        }
        std::printf("%s mode %d altitude %d damage %d\n",t.unitNames[type],mode,int(rising),400-e.health);
        CHECK(rising && e.health<400);
        if(mode!=3) CHECK(u.blockFromX==10 && u.blockFromY==10);
        e.posX=(30*32+16)*65536;
        e.blockToX=e.blockFromX=30;
        CHECK(!tactics::intercept(*w,u));
        for(int n=0;n<48;++n) w->tick();
        if(mode!=3) CHECK(u.blockFromX==10 && u.blockFromY==10);
    }
}
