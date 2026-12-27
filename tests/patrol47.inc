void testPatrol47() {
    {
        Fixture f;
        auto w=f.world(40,40);
        w->setModernMovement(true);
        for(int y=0;y<40;++y) w->cell(21,y).flags=0;
        std::vector<int> tanks;
        for(int i=0;i<8;++i) {
            int x=11+i*3,y=5;
            if(x>=21) x-=12;
            y+=i>=4?3:0;
            const int id=w->addUnit(0,kTank,x,y,x,y);
            tanks.push_back(id);
            w->orderMove(0,id,20,22);
        }
        w->tick();
        for (int id:tanks) CHECK(w->unit(0,id)->targetX<=20);
        for(int k=0;k<1800;++k) w->tick();
        int arrived=0;
        for(int id:tanks) {
            const auto& u=*w->unit(0,id);
            if(u.state==UnitState::Idle && u.tileX()<=20 && chebyshev(u.tileX(),u.tileY(),20,22)<=5) ++arrived;
        }
        std::printf("D2K-91 ridge: %d/8 vehicles parked on the requested side\n",arrived);
        CHECK(arrived==8);
    }
    {
        CombatFixture f;
        f.templates->bin.units[kDummy].specialBehavior=behaviour::kHarvester;
        f.templates->bin.units[kInfantry].primaryWeapon=0;
        f.templates->bin.units[kInfantry].isInfantry=1;
        auto w=f.world(40,40);
        w->setModernMovement(true);
        w->revealMap();
        const int h=w->addUnit(0,kDummy,20,20,20,20);
        for(int j=0;j<6;++j) {
            int id=w->addUnit(0,j<2?kTank:kInfantry,10+j,10,10+j,10);
            w->unit(0,id)->selected=true;
        }
        CHECK(w->smartOrder(0,656,656,false,false,false)==SmartOrder::Perimeter);
        w->tick();
        CHECK(w->attackMoves().size()==6);
        bool taken[40][40]={};
        int sectors[4]={};
        for(const auto& a:w->attackMoves()) {
            CHECK(a.phase==AttackMove::Perimeter && a.leashX==20 && a.leashY==20);
            CHECK(!taken[a.destX][a.destY]);
            taken[a.destX][a.destY]=true;
            const int dx=a.destX-20,dy=a.destY-20;
            const int dir=std::abs(dx)>std::abs(dy)?(dx>0?0:2):(dy>0?1:3);
            sectors[dir]+=a.type==kTank?2:1;
        }
        for(int weight:sectors) CHECK(weight==2);
        loadWorldState(*w,saveWorldState(*w));
        w->orderMove(0,h,34,34);
        for(int k=0;k<1000;++k) w->tick();
        CHECK(w->attackMoves().size()==6);
        CHECK(w->unit(0,h)->tileX()>27);
        for(const auto& a:w->attackMoves()) {
            const Unit& u=*w->unit(0,a.unit);
            CHECK(a.leashX==20 && a.leashY==20);
            CHECK(std::abs(u.tileX()-a.destX)<=1 && std::abs(u.tileY()-a.destY)<=1);
        }
        if (!w->attackMoves().empty()) {
            w->orderMove(0,w->attackMoves()[0].unit,5,5);
            w->tick();
            CHECK(w->attackMoves().size()==5);
        }
        w->setHumanSides(3);
        CHECK(!w->canGuardHarvester(0,*w->unit(0,h)));
    }
    for (int type : {kCarry,kHarv}) {
        EcoFixture f;
        f.templates->bin.units[type].sightRadius=0;
        auto w=f.world(32,32);
        w->setDiplomacy(0,1,1); w->setDiplomacy(1,0,1);
        int id=w->addUnit(0,type,10,10,10,10);
        auto& u=*w->unit(0,id);
        if (type==kCarry) {
            // A transport starts four cells outside the map. Take the sample mid-flight.
            CHECK(!w->inBounds(u.tileX(),u.tileY()));
            u.posX=u.posY=(10*32+16)*65536;
            u.targetX=10; u.targetY=20;
        }
        const int x=u.tileX(), y=u.tileY();
        if (type==kCarry) { u.flags|=unit_flags::kCarried; u.blockToX=24; }
        const int e=w->addUnit(1,kInfantry,x+3,y+4,x+3,y+4);
        w->shroudMap(0);
        w->tick();
        FogOfWar fog;
        fog.update(*w,0);
        d2k::render::radar::UnitSight radar;
        radar.update(*w,0);
        CHECK(!fog.hidesUnit(*w,*w->unit(1,e)));
        for (int j=-6;j<=6;++j) for (int i=-6;i<=6;++i) {
            const bool visible=i*i+j*j<=25;
            CHECK(fog.visible(x+i,y+j)==visible);
            CHECK(radar.sees(x+i,y+j)==visible);
            if (visible) CHECK(w->cell(x+i,y+j).shroud==0);
        }
        u.posX+=12*32*65536;
        fog.update(*w,0);
        CHECK(fog.hidesUnit(*w,*w->unit(1,e)) && fog.visible(x+12,y));
        std::printf("D2K-47 scout type %d at %d,%d, 81 visible cell centres, moving fog and radar\n",type,x,y);
    }
    {
        EcoFixture f;
        for (int type : {kYard,kWind,kHeavy}) {
            auto& t=f.templates->bin.buildings[type];
            for(int j=0;j<3;++j) {
                t.techLevelUpgrade[j]=j==2 ? -1 : 1;
                t.costUpgrade[j]=50;
                t.buildSpeedUpgrade[j]=2304;
            }
        }
        auto w=f.world(32,32,kBuildRock);
        auto& s=w->sides()[0];
        s.cash=5000; s.techLevel=5;
        w->addBuilding(0,kYard,5,5,true,true);
        w->addBuilding(0,kWind,12,5,true,true);
        w->addBuilding(0,kHeavy,19,5,true,true);
        for (int g : {kGrpWind,kGrpHeavy,kGrpYard,kGrpHeavy,kGrpHeavy}) CHECK(w->orderUpgrade(0,g));
        w->tick();
        int pos=0;
        CHECK(w->upgradeQueue(0).type==kWind);
        CHECK(w->upgradeWaiting(0,kGrpHeavy,&pos)==2 && pos==1);
        CHECK(w->upgradeWaiting(0,kGrpYard,&pos)==1 && pos==2);
        w->orderCancelUpgrade(0,kYard);
        w->orderCancelUpgrade(0,kWind);
        w->tick();
        CHECK(!w->upgradeWaiting(0,kGrpYard) && w->upgradeQueue(0).onHold);
        auto b=f.world(32,32,kBuildRock);
        loadWorldState(*b,saveWorldState(*w));
        CHECK(b->upgradeWaiting(0,kGrpHeavy)==2);
        b->orderUpgrade(0,kGrpWind);
        for (int j=0;j<120;++j) b->tick();
        auto& done=b->sides()[0];
        CHECK(done.upgrades[kGrpWind]==1 && done.upgrades[kGrpHeavy]==2 && done.upgrades[kGrpYard]==0);
        CHECK(!b->upgradeQueue(0).active && !b->upgradeWaiting(0,kGrpHeavy));
        std::printf("D2K-47 upgrade queue wind=%d heavy=%d yard=%d\n",int(done.upgrades[kGrpWind]),int(done.upgrades[kGrpHeavy]),int(done.upgrades[kGrpYard]));
    }
    for (bool fog : {false,true}) {
        CombatFixture f;
        f.templates->bin.units[kTank].sightRadius=4;
        auto w=f.world(48,32);
        w->setModernMovement(true);
        w->setDiplomacy(0,1,1); w->revealMap();
        int id=w->addUnit(0,kTank,4,14,4,14);
        auto& gun=*w->unit(0,id);
        gun.selected=true;
        w->orderMove(0,id,29,14);
        for (int i=0;i<6;++i) w->tick();
        CHECK(w->orderAttackAll(0,fog)==0);
        for (int i=0;i<200 && gun.blockFromX<11;++i) w->tick();
        CHECK(gun.blockFromX>=11 && gun.targetX==29);
        const int enemy=w->addUnit(1,kDummy,13,16,13,16);
        for(int i=0;i<16 && gun.enemyIndex!=enemy;++i) w->tick();
        CHECK(gun.enemyIndex==enemy);
        auto b=f.world(48,32);
        loadWorldState(*b,saveWorldState(*w));
        b->destroyUnit(*b->unit(1,enemy));
        for(int i=0;i<450;++i) b->tick();
        const auto& end=*b->unit(0,id);
        std::printf("D2K-47 moving attack fog=%d post=%d,%d\n",fog,end.blockFromX,end.blockFromY);
        CHECK(end.blockFromX==29 && end.blockFromY==14);
    }
    // Automatic nearby fire may distribute targets. Explicit clicks replace it.
    for (bool fog : {false, true}) for (bool building : {false, true})
    for (bool sweep : {false, true}) for (bool ctrl : {false, true}) {
        CombatFixture f;
        // revealMap clears shroud. A visible target also needs live sight in fog.
        f.templates->bin.units[kTank].sightRadius = 8;
        f.templates->bin.buildings[kTurret].primaryWeapon = -1;
        auto w = f.world(52,32);
        w->setModernMovement(true);
        w->setDiplomacy(0,1,1);
        w->revealMap();
        std::vector<int> ids;
        for (int j=0; j<5; ++j) {
            ids.push_back(w->addUnit(0,kTank,5,10+j,5,10+j));
            w->unit(0,ids.back())->selected=true;
        }
        if (sweep) {
            CHECK(w->orderAttackAll(0,fog)==0);
            w->tick();
        }
        const int target = building ? w->addBuilding(1,kTurret,10,12,true,true)
                                    : w->addUnit(1,kDummy,10,12,10,12);
        const int wounded = w->addUnit(1,kDummy,9,10,9,10);
        w->unit(1,wounded)->health=12;
        const int other = w->addUnit(1,kDummy,9,14,9,14);
        CHECK(w->smartOrder(0,10*32+16,12*32+16,ctrl,false,fog)==
              (building ? SmartOrder::AttackBuilding : SmartOrder::AttackUnit));
        w->tick();
        auto check = [&]() {
            CHECK(w->attackMoves().empty());
            for (int id : ids) {
                const auto& u = *w->unit(0,id);
                CHECK(u.enemySide==1 && u.enemyIndex==target);
                CHECK(u.state==(building ? UnitState::AttackingBuilding : UnitState::AttackingUnit));
            }
        };
        check();
        loadWorldState(*w,saveWorldState(*w));
        for (int i=0; i<8; ++i) { w->tick(); check(); }
        for (int id : ids) w->unit(0,id)->selected=true;
        CHECK(w->smartOrder(0,9*32+16,14*32+16,false,false,fog)==SmartOrder::AttackUnit);
        w->tick();
        for (int id : ids) CHECK(w->unit(0,id)->enemyIndex==other && w->unit(0,id)->enemySide==1);
        std::printf("D2K-89 focus fog=%d building=%d sweep=%d ctrl=%d group=5\n",fog,building,sweep,ctrl);
    }
}
