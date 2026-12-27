void testTornado() {
    CombatFixture f;
    {
        RulesExt ext;
        for(int i=1;i<=4;i++) {
            ext.openingMission=i;
            CHECK(ext.openingReload(100,1)==(i==4?100:96-4*i));
            CHECK(ext.openingReload(100,0)==100 && ext.openingReload(100,2)==100);
        }
        auto rules=f.rules();
        rules.ext=&ext;
        auto w=std::make_unique<World>(48,48,rules,0);
        for(int y=0;y<48;++y) for(int x=0;x<48;++x) w->cell(x,y).flags=kDunes;
        for(int i=1;i<3600;++i) w->tick(60);
        CHECK(!w->tornado().age);
        loadWorldState(*w,saveWorldState(*w));
        w->tick(60);
        CHECK(w->tornado().age==1);
        for(int i=0;i<480;++i) w->tick(60);
        CHECK(!w->tornado().age);
        for(int i=4080;i<10800;++i) w->tick(60);
        CHECK(w->tornado().age==1);
    }
    {
        CombatFixture b;
        auto& t=b.templates->bin;
        t.groupIds[18]=kTrike;
        t.units[kTrike].specialBehavior=behaviour::kOrnithopter;
        t.units[kTrike].primaryWeapon=1;
        t.weapons[1].flags=weapon_flags::kFalling;
        b.armour.warheads[0].radius=64;
        for(int mode:{0,1,2,3}) {
            auto sim=b.world(32,32);
            if(mode==2)sim->setHumanSides(3);
            sim->sides()[0].house=mode==1?1:0;
            const int id=sim->addUnit(1,kDummy,10,10,10,10);
            auto& victim=*sim->unit(1,id);
            const int x=fixToPixel(victim.posX), y=fixToPixel(victim.posY);
            sim->damageTiles(x,y,0,mode==3?0:1,0,kNoIndex,false);
            const int direct=400-victim.health;
            sim->damageTiles(x+72,y,0,mode==3?0:1,0,kNoIndex,false);
            std::printf("storm40 bomb mode=%d direct=%d outer=%d\n",mode,direct,400-victim.health-direct);
            CHECK(direct==(mode==0?65:50));
            CHECK((victim.health<400-direct)==(mode==0));
        }
    }
    auto world = [&]() {
        auto w=f.world(48,48);
        w->setModernMovement(true);
        for(int y=0;y<48;++y) for(int x=0;x<48;++x) w->cell(x,y).flags=kDunes;
        return w;
    };
    {
        auto base=world();
        base->setDiplomacy(0,1,1);
        base->setDiplomacy(0,2,0);
        int id=base->addBuilding(0,kTurret,3,3,false,true);
        base->sides()[0].buildings[id].health=500;
        auto current=world();
        loadWorldState(*current,saveWorldState(*base));
        current->enableTowerBonus();
        auto& own=current->sides()[0].buildings[id];
        CHECK(own.health==845 && current->buildingTemplate(own).hitPoints==1690);
        for (int side:{0,1,2}) {
            const int n=current->addBuilding(side,kTurret,6+side*3,5,false,true);
            CHECK(current->sides()[side].buildings[n].health==(side==0?1690:side==1?1560:1300));
        }
        auto loaded=world();
        loadWorldState(*loaded,saveWorldState(*current));
        loaded->enableTowerBonus();
        CHECK(loaded->sides()[0].buildings[id].health==845);
        CHECK(saveWorldState(*current)==saveWorldState(*loaded));
        // Decode a pre-HP30 save with just the old turret bonus.
        own.health=650;
        auto legacy=saveWorldState(*current);
        const std::uint8_t magic[]={0x48,0x50,0x33,0x30};
        auto it=std::search(legacy.begin(),legacy.end(),magic,magic+4);
        CHECK(it!=legacy.end());
        if(it!=legacy.end()) {
            legacy.erase(it,it+4);
            loadWorldState(*loaded,legacy);
            CHECK(loaded->sides()[0].buildings[id].health==845);
            loadWorldState(*loaded,saveWorldState(*loaded));
            CHECK(loaded->sides()[0].buildings[id].health==845);
        }
        auto mp=world();
        mp->setHumanSides(3);
        mp->enableTowerBonus();
        int gun=mp->addBuilding(0,kTurret,3,3,false,true);
        CHECK(mp->sides()[0].buildings[gun].health==1000);
        std::puts("D2K-46 tower scaling, allied side, old and new save, multiplayer");
    }
    {
        CombatFixture b;
        auto& t=b.templates->bin.buildings[kTurret];
        t.primaryWeapon=t.secondaryWeapon=-1;
        t.specialBehavior=0;
        t.actLikeTurret=0;
        auto w=b.world(48,48);
        w->enableTowerBonus();
        for(int side=0;side<kMaxSides;++side) {
            const int n=w->addBuilding(side,kTurret,3+side*4,5,true,true);
            CHECK(n>=0);
            if(n>=0) CHECK(w->sides()[side].buildings[n].health==1300);
        }
        std::puts("D2K-90 HP30 all sides and legacy save");
    }
    constexpr int interval=600*20;
    auto w=world();
    for(int n=1;n<interval;++n) w->tick();
    CHECK(!w->tornado().age);
    auto before=saveWorldState(*w);
    auto blocked=world();
    loadWorldState(*blocked,before);
    for(int y=0;y<48;y+=6) for(int x=0;x<48;x+=6) blocked->cell(x,y).flags|=cell_flags::kBuilding;
    blocked->tick();
    CHECK(!blocked->tornado().age);
    w->tick();
    auto sector=[](const Tornado& v){return int(v.x>=24*32)+2*int(v.y>=24*32);};
    int last=-1;
    for(int event=0;event<4;++event) {
        if(event)for(int i=0;i<interval;++i) w->tick();
        const auto& v=w->tornado();
        std::printf("wind42 tick=%u sector=%d centre=%d,%d\n",w->gameTicks(),sector(v),v.x,v.y);
        CHECK(v.age>0 && sector(v)!=last);
        last=sector(v);
        auto saved=saveWorldState(*w);
        w=world();
        loadWorldState(*w,saved);
    }
    for(int rate:{8,10,12,15,20,25,60}) {
        auto sim=world();
        sim->setModernMovement(false);
        for(int n=1;n<600*rate;++n) sim->tick(rate);
        CHECK(!sim->tornado().age);
        sim->tick(rate);
        CHECK(sim->tornado().age>0);
        std::printf("wind42 hz=%d first=%u\n",rate,sim->gameTicks());
        int moves=0;
        for(int i=1; i<8*rate; ++i) {
            const auto x=sim->tornado().x, y=sim->tornado().y;
            sim->tick(rate);
            CHECK(sim->tornado().age>0);
            if (x!=sim->tornado().x || y!=sim->tornado().y) ++moves;
            if (i==rate) CHECK(sim->tornado().age==21);
            if (i==2*rate || i==6*rate) {
                auto copy=world();
                loadWorldState(*copy,saveWorldState(*sim));
                sim=std::move(copy);
            }
        }
        CHECK(moves>=7*std::min(rate,20));
        sim->tick(rate);
        CHECK(!sim->tornado().age);
        std::printf("D2K-60 storm %d Hz duration=%d ticks moves=%d\n",rate,8*rate,moves);
    }
    auto fast=world();
    for(int i=0;i<18000;++i)fast->tick(60);
    auto resume=world();
    loadWorldState(*resume,saveWorldState(*fast));
    for(int i=0;i<5999;++i)resume->tick(20);
    CHECK(!resume->tornado().age);
    resume->tick(20);
    CHECK(resume->tornado().age>0);
    auto online=world();
    online->setHumanSides(3);
    for(int i=0;i<=interval;++i)online->tick(20);
    CHECK(!online->tornado().age);
    auto place=[](World& a){
        auto& v=const_cast<Tornado&>(a.tornado());
        v.x=20*32+16;v.y=20*32+16;v.age=19;v.dx=3;
    };
    auto structure=world();
    structure->cell(23,20).flags=kRock;
    structure->cell(27,20).flags=kRock;
    const int nearId=structure->addBuilding(0,kTurret,23,20,false,true);
    const int farId=structure->addBuilding(0,kTurret,27,20,false,true);
    CHECK(nearId>=0 && farId>=0);
    place(*structure);
    structure->tick();
    CHECK(structure->tornado().lift==1);
    auto reloaded=world();
    loadWorldState(*reloaded,saveWorldState(*structure));
    for(int i=0;i<70;++i) reloaded->tick();
    const auto& buildings=reloaded->sides()[0].buildings;
    std::printf("wind42 building=%d far=%d\n",buildings[nearId].health,buildings[farId].health);
    CHECK(buildings[nearId].health==800 && buildings[farId].health==1000);
    for(int count:{1,4,5,9,10,20,21})for(int kind:{kTank,kInfantry,-1}) {
        auto a=world();
        place(*a);
        const int cx=20,cy=20;
        std::vector<int> ids;
        for(int d=0;d<3 && int(ids.size())<count;++d)
          for(int y=cy-d;y<=cy+d && int(ids.size())<count;++y)
           for(int x=cx-d;x<=cx+d && int(ids.size())<count;++x) {
            if (std::max(std::abs(x-cx),std::abs(y-cy))!=d || (x-cx)*(x-cx)+(y-cy)*(y-cy)>5) continue;
            int id=a->addUnit(0,kind<0?(ids.size()%2?kTank:kInfantry):kind,x,y,x,y);
            if(id>=0) ids.push_back(id);
           }
        std::vector<std::array<int,2>> initial;
        for(int id:ids) initial.push_back({a->unit(0,id)->blockFromX,a->unit(0,id)->blockFromY});
        for(int i=0;i<30;++i) a->tick();
        int raised=0;for(int id:ids) if(a->unit(0,id)->posZ>0) ++raised;
        CHECK(raised==count);
        auto b=world();
        loadWorldState(*b,saveWorldState(*a));
        const int height=a->unit(0,ids[0])->posZ;
        for(int tick=30;tick<140;++tick) {
            a->tick(); b->tick();
            if(tick==42 || tick==65) CHECK(a->unit(0,ids[0])->posZ>height);
        }
        CHECK(a->tornado().age==159);
        CHECK(a->tornado().landing.size()==ids.size());
        CHECK(saveWorldState(*a)==saveWorldState(*b));
        b=world();
        loadWorldState(*b,saveWorldState(*a));
        for(int tick=140;tick<160;++tick){a->tick();b->tick();}
        for(std::size_t i=0;i<ids.size();++i) {
            const auto* u=a->unit(0,ids[i]);
            if(!u || u->health<=0)continue;
            const int dx=u->blockFromX-initial[i][0],dy=u->blockFromY-initial[i][1];
            CHECK(dx*dx+dy*dy>=4 && dx*dx+dy*dy<=25);
            CHECK(a->cell(u->blockFromX,u->blockFromY).flags & cell_flags::kAnyUnit);
            CHECK(u->tileX()==u->blockFromX && u->tileY()==u->blockFromY);
        }
        for(int tick=0;tick<30;++tick){a->tick();b->tick();}
        CHECK(saveWorldState(*a)==saveWorldState(*b));
        int landed=0;
        for(int id:ids) if(auto* u=a->unit(0,id); u && u->health>0 && u->posZ==0)++landed;
        const int vehicles=kind==kTank ? count : kind==kInfantry ? 0 : count/2;
        const int lost=count/5;
        std::printf("wind42 vehicles=%d infantry=%d lost=%d\n",vehicles,count-vehicles,int(a->sides()[0].unitsLost));
        CHECK(!a->tornado().age && landed==count-lost && int(a->sides()[0].unitsLost)==lost);
    }
}
