// Live orders, movement and save round trip during a defensive sortie.
void testReturnPosts() {
    {
        EcoFixture f;
        const int pad=addPadTemplate(f);
        auto w=f.world(40,40,kBuildRock);
        w->setModernMovement(true);
        w->sides()[0].cash=20000;
        w->addBuilding(0,pad,10,10,true,true);
        const int id=w->addUnit(0,kTank,4,11,4,11);
        auto& u=*w->unit(0,id);
        u.selected=true;
        CHECK(w->orderGuardSelected(0));
        w->tick();
        u.health=99;
        CHECK(w->orderRepairs(0,RepairGroup::CriticalVehicles)==1);
        w->tick();
        CHECK(w->queuedOrderCount(0,id)==2);
        auto saved=f.world(40,40,kBuildRock);
        loadWorldState(*saved,saveWorldState(*w));
        for(int i=0;i<1600;++i) saved->tick();
        const auto& v=*saved->unit(0,id);
        std::printf("post after repair hp=%d tile=%d,%d state=%d\n",v.health,v.blockFromX,v.blockFromY,int(v.state));
        CHECK(v.health==400 && v.state==UnitState::Guarding && v.blockFromX==4 && v.blockFromY==11);
        CHECK(v.rememberX==4 && v.rememberY==11 && !saved->queuedOrderCount(0,id));
    }
    for (int type : {kTank, kInfantry}) for (bool guard : {false,true}) for (int mode=0;mode<5;++mode) {
        CombatFixture f;
        f.templates->bin.units[kInfantry].hitPoints=400;
        auto w=f.world(48,32);
        w->setModernMovement(true);
        w->setDiplomacy(0,1,1);
        int id=w->addUnit(0,type,8,15,8,15);
        int enemy=w->addUnit(1,kDummy,19,15,19,15);
        w->addUnit(1,kDummy,40,24,40,24);
        auto& u=*w->unit(0,id);
        u.selected=true;
        if(guard) CHECK(w->orderGuardSelected(0));
        w->tick();
        if(mode==4) {
            const int lost=w->addUnit(0,kTank,12,15,12,15);
            auto& v=*w->unit(0,lost);
            v.attackerSide=1;
            v.attackerIndex=enemy;
            w->destroyUnit(v);
        } else {
            w->damageTiles(fixToPixel(u.posX),fixToPixel(u.posY),0,0,1,enemy,false);
        }
        for(int i=0;i<450 && u.blockFromX<(mode==4?12:mode==3?9:11);++i) w->tick();
        const int advanced=u.blockFromX;
        CHECK(advanced>8);
        auto restored=f.world(48,32);
        const auto saved=saveWorldState(*w);
        loadWorldState(*restored,saved);
        CHECK(saveWorldState(*restored)==saved);
        for(auto* sim:{w.get(),restored.get()}) {
            if(mode==1) sim->orderMove(1,enemy,34,15);
            else sim->destroyUnit(*sim->unit(1,enemy));
            if(mode==2) sim->orderMove(0,id,6,22);
            for(int i=0;i<550;++i) sim->tick();
        }
        CHECK(saveWorldState(*restored)==saveWorldState(*w));
        std::printf("post type=%d guard=%d mode=%d advanced=%d final=%d,%d state=%d\n",type,guard,mode,advanced,u.blockFromX,u.blockFromY,int(u.state));
        CHECK(u.blockFromX==(mode==2?6:8) && u.blockFromY==(mode==2?22:15));
        CHECK(u.state==(guard&&mode!=2?UnitState::Guarding:UnitState::Idle));
        CHECK(!w->isAttackMoving(0,id));
    }
}
