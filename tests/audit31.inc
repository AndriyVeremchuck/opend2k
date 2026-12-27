#include "fog49.inc"
#include "rim48.inc"
#include "hand43.inc"
#include "storm40.inc"
#include "near39.inc"
#include "patrol47.inc"
#include "return38.inc"
#include "repair54.inc"
#include "compat54.inc"
#include "sight36.inc"
// Regression scenarios for the local single-player controls. Uses the game's real tick and save routines.
void testLocalOrders() {
    testFog49();
    testRim48();
    testDeathHandRings();
    testTornado();
    testNearbyAttack();
    testPatrol47();
    testReturnPosts();
    testInterruptedRepair();
    testCampaignCompatibility54();
    testLocalSight();
    {
        EcoFixture fx;
        auto& t = fx.templates->bin.buildings[kWind];
        t.tilesOccupiedSolid = t.tilesOccupiedAll = 1;
        t.artWidth = t.artHeight = 32;
        t.sightRadius = 0;
        auto w = fx.world(32,32,kBuildRock);
        w->shroudMap(0);
        w->setDiplomacy(1,0,1);
        int id = w->addBuilding(0,kWind,8,8,false,true);
        w->addBuilding(1,kWind,22,22,false,true);
        FogOfWar fog;
        fog.update(*w,0);
        for (int y = 5; y <= 11; ++y)
            for (int x = 5; x <= 11; ++x) {
                const bool lit = x>=6 && x<=10 && y>=6 && y<=10;
                CHECK(fog.visible(x,y) == lit);
                if (lit) CHECK(w->cell(x,y).shroud == 0);
            }
        CHECK(!fog.visible(22,22));
        auto bytes = saveWorldState(*w);
        auto loaded = fx.world(32,32,kBuildRock);
        loadWorldState(*loaded,bytes);
        fog.update(*loaded,0);
        CHECK(fog.visible(6,6) && fog.visible(10,10));
        loaded->sides()[0].buildings[id].state = 17;
        fog.update(*loaded,0);
        CHECK(!fog.visible(6,6) && fog.fogged(6,6));
        w->addBuilding(0,kWind,0,0,false,true);
        fog.update(*w,0);
        CHECK(fog.visible(2,2) && !fog.visible(31,0));
        std::puts("D2K-45 base 5x5, edge, enemy, reload and destruction checked");
    }
    testBalancedTeams();
    testFieldTeams();
    testAirDefence();
    {
        EcoFixture f;
        constexpr int wall=5;
        auto& bin=f.templates->bin;
        bin.buildingCount=6;
        auto& wt=bin.buildings[wall];
        wt=bin.buildings[kWind];
        wt.buildingGroup=5;
        wt.specialBehavior=building_behaviour::kWall;
        wt.tilesOccupiedAll=wt.tilesOccupiedSolid=1;
        wt.costBuild=20; wt.powerConsumption=0;
        wt.artWidth=wt.artHeight=32;
        wt.flags=0;
        auto w=f.world(32,32,kBuildRock);
        auto& s=w->sides()[0];
        s.cash=5000;
        w->setWallRepair(true);
        w->addBuilding(0,kYard,5,5,false,true);
        CHECK(w->orderBuildBuilding(0,kWind));
        w->tick();
        s.buildingQueue.onHold=true;
        const auto progress=s.buildingQueue.progress;
        const auto balance=s.cash+s.cashDrip;
        const int price=int(w->buildingCost(wall,0,0));
        CHECK(!w->orderPlaceBuilding(0,wall,23,23));
        CHECK(!w->orderPlaceBuilding(0,wall,5,5));
        CHECK(w->orderPlaceBuilding(0,wall,8,5));
        CHECK(w->orderPlaceBuilding(0,wall,8,5));
        CHECK(w->orderPlaceBuilding(0,wall,8,6));
        w->tick();
        CHECK((w->cell(8,5).flags&cell_flags::kWall) && (w->cell(8,6).flags&cell_flags::kWall));
        CHECK(s.buildingQueue.type==kWind && s.buildingQueue.progress==progress && s.buildingQueue.onHold);
        CHECK(s.cash+s.cashDrip==balance-2*price);
        const int index=w->cell(8,5).buildingIndex;
        s.buildings[index].health=50;
        CHECK(w->orderPlaceBuilding(0,wall,8,5));
        w->tick();
        CHECK(w->cell(8,5).buildingIndex==index && s.buildings[index].health==int(wt.hitPoints));
        CHECK(s.cash+s.cashDrip==balance-3*price);
        CHECK(w->orderPlaceBuilding(0,wall,8,7));
        s.cash=s.cashDrip=0;
        w->tick();
        CHECK(!(w->cell(8,7).flags&cell_flags::kWall));
        CHECK(!w->orderPlaceBuilding(0,wall,8,7));
        std::puts("D2K-51 wall segments, yard progress, overlap, duplicate, repair, short funds checked");
    }
    {
        EcoFixture f;
        auto w = f.world(32,32,kBuildRock);
        auto& s = w->sides()[0];
        s.cash = 5000;
        w->addBuilding(0,kYard,5,5,false,true);
        CHECK(w->orderBuildBuilding(0,kWind));
        w->tick();
        s.buildingQueue.onHold = true;
        const auto progress = s.buildingQueue.progress;
        const int balance = s.cash + s.cashDrip;
        const int cost = int(w->buildingCost(kSlab,0,0));
        CHECK(!w->orderPlaceBuilding(0,kSlab,23,23));
        CHECK(w->orderPlaceBuilding(0,kSlab,8,5));
        CHECK(w->orderPlaceBuilding(0,kSlab,8,5)); // duplicate before execution
        w->tick();
        CHECK((w->cell(8,5).flags & cell_flags::kConcrete) && s.buildingQueue.type == kWind);
        CHECK(s.buildingQueue.progress == progress && s.buildingQueue.onHold);
        CHECK(s.cash + s.cashDrip == balance-cost);
        s.cash = s.cashDrip = 0;
        CHECK(!w->orderPlaceBuilding(0,kSlab,8,7));
    }
    {
        CombatFixture f;
        auto w = f.world(40,32);
        w->setDiplomacy(0,1,1);
        w->revealMap();
        int id = w->addUnit(0,kTank,8,15,8,15);
        auto& u = w->sides()[0].units[id];
        u.selected = true;
        CHECK(w->orderAttackAll(0,true)==0);
        for (int i=0;i<9;++i) w->tick();
        CHECK(!w->attackMoves().empty() && w->attackMoves().front().sweeping());
        const int target = w->addUnit(1,kDummy,10,15,10,15);
        for (int i=0;i<9;++i) w->tick();
        CHECK(u.enemyIndex == target);
        CHECK(w->orderGuardSelected(0));
        w->tick();
        CHECK(w->attackMoves().empty() && u.state == UnitState::Guarding);
    }
    for (bool building : {false,true}) {
        CombatFixture f;
        f.templates->bin.buildings[kTurret].primaryWeapon = -1;
        auto w = f.world(40,32);
        w->setModernMovement(true);
        w->setDiplomacy(0,1,1);
        int id = w->addUnit(0,kTank,4,15,4,15);
        auto& u = w->sides()[0].units[id];
        if (building) w->orderAttackBuilding(0,id,1,w->addBuilding(1,kTurret,22,15,true,true));
        else w->orderAttackUnit(0,id,1,w->addUnit(1,kDummy,22,15,22,15));
        u.reloadDelay = 0; // newly spawned tanks start with a full reload timer
        for (int i=0;i<800 && !u.reloadDelay;++i) w->tick();
        std::printf("standoff building=%d gap=%d delay=%d\n",int(building),22-u.blockFromX,int(u.reloadDelay));
        CHECK(u.reloadDelay && 22-u.blockFromX >= 3 && 22-u.blockFromX <= 4);
    }
    {
        CombatFixture f;
        auto w = f.world(48,40);
        w->setModernMovement(true);
        w->setDiplomacy(0,1,1);
        const int target = w->addUnit(1,kTank,25,18,25,18);
        for (int x=12;x<=15;++x) for (int y=16;y<=20;++y)
            w->addUnit(0,kTank,x,y,x,y);
        w->damageTiles(15*32+16,18*32+16,0,0,1,target,false);
        w->tick();
        int left=0,right=0,front=0;
        for (const auto& u : w->sides()[0].units) if (u.alive) {
            if (u.maneuver.until) (u.maneuver.y < 18 ? left : right)++;
            if (u.state==UnitState::AttackingUnit) ++front;
        }
        std::printf("counterfire 20 troops, left %d right %d total %d\n",left,right,front);
        CHECK(left==1 && right==1 && front>=4 && front<=10);
        const auto saved = saveWorldState(*w);
        auto loaded = f.world(48,40);
        loadWorldState(*loaded,saved);
        CHECK(saveWorldState(*loaded)==saved);
        for (int i=0;i<30;++i) { w->tick(); loaded->tick(); }
        CHECK(saveWorldState(*loaded)==saveWorldState(*w));
    }
    {
        CombatFixture f;
        auto w=f.world(40,32);
        w->setModernMovement(true);
        w->setDiplomacy(0,1,1);
        const int enemy=w->addUnit(1,kTank,19,12,19,12);
        const int lost=w->addUnit(0,kTank,12,12,12,12);
        auto& dead=w->sides()[0].units[lost];
        dead.attackerSide=1;
        dead.attackerIndex=enemy;
        w->destroyUnit(dead);
        const int id=w->addUnit(0,kTank,9,12,9,12);
        auto& reserve=w->sides()[0].units[id];
        for (int i=0;i<200;++i) w->tick();
        CHECK(reserve.blockFromX==12 && reserve.blockFromY==12);
    }
    for (int r = 0; r < 4; ++r) {
        EcoFixture fx;
        fx.templates->bin.buildings[kHeavy].tilesOccupiedSolid = 0x177;
        auto w = fx.world(36, 36, kBuildRock);
        const int id = w->addBuilding(0, kHeavy, 12, 12, true, true, false, r);
        CHECK(id >= 0);
        const int x = r >= 2 ? 2 : 0, y = r == 0 || r == 3 ? 2 : 0;
        CHECK(w->cell(12+x,12+y).flags & cell_flags::kExitTile);
        SaveMeta meta;
        meta.map = "TEST.MAP";
        meta.cycleSeconds = 1300.25f;
        meta.hasView = meta.tiltAbsolute = true;
        meta.tilt = 0.75f;
        meta.yaw = -1.1f;
        meta.placingType = kHeavy;
        meta.placingTurns = r;
        const auto bytes = writeSaveFile(meta, *w);
        std::span<const std::uint8_t> section;
        const auto back = readSaveFile(bytes, section);
        CHECK(back.cycleSeconds == meta.cycleSeconds && back.hasView && back.tiltAbsolute &&
              back.tilt == meta.tilt && back.yaw == meta.yaw && back.placingTurns == r && back.placingType == kHeavy);
        auto copy = fx.world(36,36,kBuildRock);
        loadWorldState(*copy, section, back.version);
        CHECK(copy->sides()[0].buildings[id].turns == r && (copy->cell(12+x,12+y).flags & cell_flags::kExitTile));
    }
    for (bool modern : {false,true}) {
        CombatFixture fx;
        auto w = fx.world(32,20);
        w->setModernMovement(modern);
        const int i = w->addUnit(0,kTank,5,10,5,10);
        w->addUnit(1,kDummy,11,10,11,10);
        auto& guard = w->sides()[0].units[i];
        guard.selected = true;
        w->orderGuardSelected(0);
        for (int k=0;k<300;++k) w->tick();
        CHECK(guard.blockFromX==5 && guard.blockFromY==10 && guard.enemyIndex==kNoIndex);
    }
    for (bool automatic : {true, false}) {
        EcoFixture fx;
        const int pad = addPadTemplate(fx);
        auto w = fx.world(40, 40, kBuildRock);
        w->sides()[0].cash = 20000;
        const int a = w->addUnit(0, kTank, 4, 11, 4, 11);
        auto& u = w->sides()[0].units[a];
        u.health = 99;
        CHECK(w->orderRepairs(0, RepairGroup::CriticalVehicles) == 0);
        w->addBuilding(0, pad, 10, 10, true, true);
        u.health = 100;
        CHECK(w->orderRepairs(0, RepairGroup::CriticalVehicles) == 0);
        u.health = 99;
        w->orderMove(0, a, 20, 15);
        CHECK(shiftq::queued(*w, [&] { w->orderMove(0, a, 25, 21); w->orderMove(0, a, 30, 26); }) == 2);
        w->tick();
        CHECK(w->queuedOrderCount(0, a) == 2);
        CHECK(w->orderRepairs(0, automatic ? RepairGroup::CriticalVehicles : RepairGroup::Vehicles) == 1);
        w->tick();
        CHECK(w->queuedOrderCount(0, a) == (automatic ? 3 : 0));
        auto copy = fx.world(40, 40, kBuildRock);
        loadWorldState(*copy, saveWorldState(*w));
        CHECK(copy->queuedOrderCount(0,a) == w->queuedOrderCount(0,a));
        if (!automatic) continue;
        auto& v = copy->sides()[0].units[a];
        bool first = false, second = false;
        for (int i = 0; i < 1600; ++i) {
            copy->tick();
            if (v.health != 400) continue;
            if (v.blockFromX == 20 && v.blockFromY == 15) first = true;
            if (first && v.blockFromX == 25 && v.blockFromY == 21) second = true;
        }
        CHECK(first && second && v.blockFromX == 30 && v.blockFromY == 26 && copy->queuedOrderCount(0,a) == 0);
    }
    for (bool fog : {true, false}) {
        CombatFixture f;
        f.templates->bin.units[kTank].sightRadius = 1;
        auto w = f.world(48, 20);
        w->revealMap();
        w->setDiplomacy(0, 1, 1);
        // Inside the local zone, but outside this gun's own vision.
        const int a = w->addUnit(0, kTank, 13, 5, 13, 5);
        auto& gun = w->sides()[0].units[a];
        gun.selected = true;
        const int scout = w->addUnit(0, kTank, 18, 6, 18, 6);
        const int target = w->addUnit(1, kDummy, 20, 5, 20, 5);
        CHECK(w->orderAttackAll(0, fog) == 1);
        w->tick();
        CHECK(gun.enemyIndex == target && !w->attackMoves().empty());
        w->sides()[0].units[scout].flags |= unit_flags::kCarried;
        w->tick();
        CHECK(!w->attackMoves().empty() && w->attackMoves().front().sweeping());
        CHECK((gun.enemyIndex == kNoIndex) == fog);
    }
    {
        CombatFixture f;
        f.templates->bin.units[kTank].sightRadius = 0;
        auto w = f.world(40, 20);
        w->setDiplomacy(0, 1, 1);
        w->revealMap();
        const int a = w->addUnit(0, kTank, 4, 5, 4, 5);
        const int b = w->addUnit(1, kDummy, 7, 5, 7, 5);
        auto& gun = w->sides()[0].units[a];
        auto& e = w->sides()[1].units[b];
        gun.enemySide = 1;
        gun.enemyIndex = b;
        gun.state = UnitState::AttackingUnit;
        FogOfWar sight;
        auto visible = [&]{ sight.update(*w, 0); return sight.visible(e.tileX(), e.tileY()); };
        CHECK(visible());
        e.posX += (2 << 21);
        CHECK(!w->weaponReaches(gun, e.tileX(), e.tileY()) && visible());
        for (auto flag : {unit_flags::kCloaked, unit_flags::kNotDrawn, unit_flags::kCarried}) {
            e.flags |= flag;
            CHECK(!visible());
            e.flags &= ~flag;
        }
        e.flags |= unit_flags::kStealth;
        e.stealthTimer = 5;
        CHECK(!visible());
    }
    for (bool lines : {false, true}) {
        AutoQueueFixture fx;
        int fi = 0;
        auto w = fx.base(fi);
        w->setFactoryQueues(lines);
        int factory = lines ? fi : kNoIndex;
        const int block = w->addUnit(0, kTrike, 11, 12, 11, 12);
        CHECK(block >= 0 && w->orderAutoInfinite(0, kTank, factory));
        w->tick();
        CHECK(w->orderAutoInfinite(0, kTrike, factory));
        for (int k = 0; k < 80; ++k) w->tick();
        CHECK(w->unitQueueFor(0, kTank, factory).ready);
        const auto credits = w->credits(0);
        for (int k = 0; k < 60; ++k) w->tick();
        CHECK(w->credits(0) == credits && w->unitQueueFor(0, kTank, factory).ready);
        auto restored = fx.base(fi);
        loadWorldState(*restored, saveWorldState(*w));
        restored->orderMove(0, block, 8, 20);
        CHECK(autoBuilt(*restored, 2000, 6) == std::vector<int>({kTank,kTrike,kTank,kTrike,kTank,kTrike}));
    }
    std::printf("D2K-32 local order checks completed\n");
}
