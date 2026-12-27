void testLocalSight() {
    CombatFixture fx;
    fx.templates->bin.units[kTank].sightRadius = 0;
    for (int detector : {kTank, kInfantry}) {
        auto w = fx.world(32,32);
        w->setDiplomacy(0,1,1);
        w->setDiplomacy(1,0,1);
        w->revealMap();
        int gun = w->addUnit(0,detector,31,12,31,12);
        int id = w->addUnit(1,kDummy,29,12,29,12);
        w->addUnit(1,kDummy,5,5,5,5);
        auto& target = *w->unit(1,id);
        target.flags |= unit_flags::kStealth | unit_flags::kCloaked;
        target.stealthTimer = 12;
        auto& shooter = *w->unit(0,gun);
        shooter.selected = true;
        shooter.reloadDelay = 0;
        w->tick();
        CHECK(!w->unitIsHiddenStealth(target));
        CHECK(w->smartOrder(0,29*32+16,12*32+16,false,false,true)==SmartOrder::AttackUnit);
        for (int i=0;i<75 && target.health==400;++i) w->tick();
        CHECK(target.health<400);
    }
    auto w = fx.world(32,32);
    w->setDiplomacy(0,1,1);
    w->setDiplomacy(1,0,1);
    w->revealMap();
    const int me=w->addUnit(0,kTank,4,4,4,4);
    const int id=w->addUnit(1,kTank,8,4,8,4);
    const int other=w->addUnit(1,kDummy,9,4,9,4);
    auto& e=*w->unit(1,id);
    FogOfWar fog;
    auto visible=[&] { fog.update(*w,0); return !fog.hidesUnit(*w,e); };
    CHECK(!visible());
    w->unit(0,me)->selected=true;
    CHECK(w->smartOrder(0,8*32+16,4*32+16,false,false,true)==SmartOrder::Move);
    e.enemySide=0; e.enemyIndex=me; e.lastFired=0;
    CHECK(visible());
    CHECK(w->smartOrder(0,8*32+16,4*32+16,false,false,true)==SmartOrder::AttackUnit);
    CHECK(fog.hidesUnit(*w,*w->unit(1,other)));
    const auto saved=saveWorldState(*w);
    auto loaded=fx.world(32,32);
    loadWorldState(*loaded,saved);
    fog.update(*loaded,0);
    CHECK(fog.visible(8,4));
    e.lastFired=30;
    e.reloadDelay=0;
    CHECK(!visible());
    e.lastFired=0; e.enemySide=2;
    CHECK(!visible());
    e.enemySide=0; e.flags|=unit_flags::kStealth | unit_flags::kCloaked;
    CHECK(!visible());
    std::puts("D2K-36 recent hostile fire, fog, edge detection, attack and save checked");
    for (int side=1;side<8;++side) {
        CombatFixture longGun;
        longGun.templates->bin.units[kTank].primaryWeaponLongDelay=84;
        longGun.templates->bin.weapons[0].damage=2;
        auto duel=longGun.world(32,32);
        duel->setDiplomacy(0,side,1);
        duel->setDiplomacy(side,0,1);
        duel->revealMap();
        int d=duel->addUnit(0,kDummy,9,10,9,10);
        int a=duel->addUnit(side,kTank,12,10,12,10);
        auto& gun=*duel->unit(side,a);
        if(side%2) gun.flags|=unit_flags::kStealth|unit_flags::kCloaked;
        gun.reloadDelay=0;
        duel->orderAttackUnit(side,a,0,d);
        int fired=0;
        for(int t=0;t<320 && fired<3;++t) {
            duel->tick();
            if(gun.reloadDelay==84) ++fired;
            if(!fired) continue;
            fog.update(*duel,0);
            CHECK(!fog.hidesUnit(*duel,gun) && !gun.stealthTimer && !(gun.flags&unit_flags::kCloaked));
        }
        CHECK(fired==3);
    }
    std::puts("D2K-57 seven enemy sides firing through long reloads");
}
