// A critical vehicle must not lose its explicit attack when the last pad disappears.
void testInterruptedRepair() {
 for (int target : {0,1,2}) for (int sale : {-1,0,1,2,3,4}) {
    EcoFixture f;
    const int pad=addPadTemplate(f);
    auto w=f.world(40,40,kBuildRock);
    w->setModernMovement(true);
    w->sides()[0].cash=20000;
    int p=w->addBuilding(0,pad,10,10,true,true);
    int id=w->addUnit(0,kTank,4,11,4,11);
    auto& u=*w->unit(0,id);
    w->setDiplomacy(0,1,1);
    if(target==2) {
       int e=w->addBuilding(1,kWind,20,11,true,true);
       w->orderAttackBuilding(0,id,1,e);
    } else if(target) {
       int e=w->addUnit(1,kTank,20,11,20,11);
       w->orderAttackUnit(0,id,1,e);
    } else w->orderAttackTile(0,id,14,11);
    w->tick();
    u.health=99;
    int before=int(u.state);
    if(sale==-1){w->orderSellBuilding(0,p);w->tick();}
    if(sale==0) w->orderSellBuilding(0,p);
    int sent=sale==2 ? 0 : w->orderRepairs(0,RepairGroup::CriticalVehicles);
    if(sale==3) w->destroyBuilding(*w->building(0,p),true);
    if(sale==2) w->orderSellBuilding(0,p);
    w->tick();
    if(sale==1) w->orderSellBuilding(0,p);
    if(sale==4) w->destroyBuilding(*w->building(0,p),true);
    CHECK(before == int(target==0 ? UnitState::AttackingTile : target==1 ? UnitState::AttackingUnit : UnitState::AttackingBuilding));
    CHECK(sent == int(sale!=-1 && sale!=2));
    auto restored=f.world(40,40,kBuildRock);
    loadWorldState(*restored,saveWorldState(*w));
    for(int j=0;j<18;j++){w->tick();restored->tick();}
    CHECK(saveWorldState(*w)==saveWorldState(*restored));
    CHECK(int(u.state)==before);
    if(target) CHECK(u.enemySide==1 && u.enemyIndex!=kNoIndex);
    else CHECK(u.targetX==14 && u.targetY==11);
 }
 // A replacement order, a dead target or a second pad changes the outcome.
 for(int mode=0;mode<4;mode++){
    EcoFixture f;
    int pad=addPadTemplate(f);
    auto w=f.world(40,40,kBuildRock);
    w->setModernMovement(true);
    w->sides()[0].cash=20000;
    w->setDiplomacy(0,1,1);
    int p=w->addBuilding(0,pad,10,10,true,true);
    int second=mode==2?w->addBuilding(0,pad,16,10,true,true):-1;
    int id=w->addUnit(0,kTank,4,11,4,11);
    int enemy=w->addUnit(1,kTank,31,11,31,11);
    auto& u=*w->unit(0,id);
    w->orderAttackUnit(0,id,1,enemy);
    w->tick();
    u.health=99;
    CHECK(w->orderRepairs(0,RepairGroup::CriticalVehicles)==1);
    w->tick();
    if(mode==0)w->orderMove(0,id,4,25);
    if(mode==1)w->destroyUnit(*w->unit(1,enemy));
    if(mode!=3)w->destroyBuilding(*w->building(0,p),true);
    for(int j=0;j<20;j++)w->tick();
    if(mode==0)CHECK(u.state==UnitState::Moving && u.targetY==25 && !w->queuedOrderCount(0,id));
    if(mode==1)CHECK(u.state!=UnitState::AttackingUnit && !w->queuedOrderCount(0,id));
    if(mode==2)CHECK(u.state==UnitState::MovingToRepairPad && u.repairPadIndex==second);
    if(mode==3){
       for(int j=0;j<1600 && u.state!=UnitState::AttackingUnit;j++)w->tick();
       CHECK(u.health==400 && u.state==UnitState::AttackingUnit && u.enemyIndex==enemy);
    }
 }
 std::printf("D2K-54 checked 18 interrupted attacks with reload, replacement, death, fallback pad and resume\n");
}
