// Attack All is local to each selected unit's post, even with a scout
// elsewhere on the map. Its search centre must survive a save and reload.
void testNearbyAttack() {
    for (bool fog : {false,true}) for (bool structure : {false,true}) {
        CombatFixture f;
        f.templates->bin.buildings[kTurret].primaryWeapon = -1;
        auto w = f.world(56,32);
        w->setModernMovement(true);
        w->setDiplomacy(0,1,1);
        w->revealMap();
        int id = w->addUnit(0,kTank,8,15,8,15);
        auto& u = *w->unit(0,id);
        u.selected = true;
        w->addUnit(0,kTank,35,14,35,14);
        if (structure) w->addBuilding(1,kTurret,37,15,true,true);
        else w->addUnit(1,kDummy,37,15,37,15);
        const int sent = w->orderAttackAll(0,fog);
        for (int n=0;n<240;++n) w->tick();
        std::printf("near39 distant fog=%d building=%d sent=%d x=%d\n",fog,structure,sent,u.blockFromX);
        CHECK(sent==0 && u.blockFromX==8 && u.enemyIndex==kNoIndex);
        CHECK(!w->attackMoves().empty() && w->attackMoves().front().sweeping());
        if (structure) w->addBuilding(1,kTurret,11,15,true,true);
        else w->addUnit(1,kDummy,11,15,11,15);
        for (int n=0;n<12;++n) w->tick();
        CHECK(u.enemyIndex!=kNoIndex && u.state==(structure?UnitState::AttackingBuilding:UnitState::AttackingUnit));
    }
    for (bool flee : {false,true}) {
        CombatFixture f;
        auto w = f.world(56,32);
        w->setModernMovement(true);
        w->setDiplomacy(0,1,1);
        w->revealMap();
        const int id=w->addUnit(0,kTank,8,15,8,15);
        auto& gun=*w->unit(0,id);
        gun.selected=true;
        const int first=w->addUnit(1,kDummy,16,15,16,15);
        CHECK(w->orderAttackAll(0,false)==1);
        for(int i=0;i<250 && gun.blockFromX<12;++i) w->tick();
        CHECK(gun.blockFromX==12 && gun.enemyIndex==first);
        auto copy=f.world(56,32);
        loadWorldState(*copy,saveWorldState(*w));
        auto& u=*copy->unit(0,id);
        if(flee) copy->orderMove(1,first,41,15);
        else copy->destroyUnit(*copy->unit(1,first));
        const int distant=copy->addUnit(1,kDummy,20,15,20,15);
        int farthest=0;
        for(int i=0;i<450;++i) {
            copy->tick();
            farthest=std::max(farthest,int(u.blockFromX));
        }
        std::printf("near39 reload flee=%d maxX=%d post=%d\n",flee,farthest,u.blockFromX);
        CHECK(farthest<=13 && u.enemyIndex==kNoIndex);
        CHECK(copy->unit(1,distant) && copy->unit(1,distant)->health==400);
        copy->orderAttackUnit(0,id,1,distant);
        for(int i=0;i<300 && u.blockFromX<15;++i) copy->tick();
        CHECK(u.blockFromX>=15 && copy->attackMoves().empty());
    }
}
