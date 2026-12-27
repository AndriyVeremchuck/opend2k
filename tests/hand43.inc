void testDeathHandRings() {
    CombatFixture f;
    auto& t = f.templates->bin;
    t.weapons[0].damage = 200;
    f.armour.warheads[0].radius = 64;
    for (int attacker : {0, 1}) {
        auto w = f.world(40,40);
        // Two identical targets equidistant from the same blast, followed
        // by two separate direct hits. Repeat with the shooter reversed.
        int a = w->addUnit(attacker,kDummy,14,15,14,15);
        int b = w->addUnit(1-attacker,kDummy,15,15,15,15);
        auto& own = *w->unit(attacker,a);
        auto& foe = *w->unit(1-attacker,b);
        w->damageTiles(15*32,15*32+16,0,0,attacker,kNoIndex,false);
        CHECK(own.health == 381 && foe.health == 325);
        w->damageTiles(14*32+16,15*32+16,0,0,attacker,kNoIndex,false);
        CHECK(own.health == 356 && foe.health == 275);
        w->damageTiles(15*32+16,15*32+16,0,0,attacker,kNoIndex,false);
        CHECK(own.health == 343 && foe.health == 175);
        const int tower = w->addBuilding(attacker,kTurret,6,6,false);
        auto& building = w->sides()[attacker].buildings[tower];
        const int initial = building.health;
        w->damageTiles(6*32+16,6*32+16,0,0,attacker,kNoIndex,false);
        CHECK(building.health == initial-25);
    }
    for (bool net : {false, true}) {
        auto w = f.world(40, 40);
        if (net) w->setHumanSides(3);
        int id = w->addUnit(1, kDummy, 15, 15, 15, 15);
        auto& target = *w->unit(1, id);
        const int x = fixToPixel(target.posX), y = fixToPixel(target.posY);
        auto hit = [&](int dx, int dy, World::Blast kind) {
            target.health = 400;
            w->damageTiles(x + dx, y + dy, 0, 0, 0, kNoIndex, false, 0, kind);
            return 400 - target.health;
        };
        constexpr auto dh = World::Blast::DeathHand;
        CHECK(hit(0, 0, dh) == (net ? 100 : 150));
        CHECK(hit(192, 0, dh) == (net ? 0 : 150));
        CHECK(hit(0, -193, dh) == (net ? 0 : 113));
        CHECK(hit(256, 0, dh) == (net ? 0 : 113));
        CHECK(hit(0, 257, dh) == (net ? 0 : 75));
        CHECK(hit(298, 0, dh) == (net ? 0 : 75));
        CHECK(hit(299, 0, dh) == 0);
        CHECK(hit(212, 212, dh) == 0);
        CHECK(hit(-211, 211, dh) == (net ? 0 : 75));
        CHECK(hit(0, 0, World::Blast::Standard) == 100);
        CHECK(hit(64, 0, World::Blast::Standard) == 0);
        int bi = w->addBuilding(1, kTurret, 10, 10, false);
        CHECK(bi >= 0);
        if (bi >= 0) {
            auto& b = w->sides()[1].buildings[bi];
            b.health = 1000;
            w->damageTiles(10*32+16, 10*32+16, 0, 0, 0, kNoIndex, false, 0, dh);
            CHECK(b.health == (net ? 900 : 850));
            std::printf("hand43 net=%d centre=%d edge=%d building=%d\n",net,hit(0,0,dh),hit(298,0,dh),b.health);
        }
    }
}
