#include "game/legacy_house.hpp"

void testCampaignCompatibility54() {
    formats::MisFile mission;
    mission.houseId = {0, 1, 32, 34, 35, 65, 70, 7};
    CHECK(normalizeCampaignHouses(mission)==5);
    const decltype(mission.houseId) expected={0,1,0,2,3,1,6,7};
    CHECK(mission.houseId==expected);
    CHECK(normalizeCampaignHouses(mission)==0);
    for(int i=0;i<256;++i) CHECK(campaignHouse(i)>=0 && campaignHouse(i)<8);
    CHECK(campaignRgb(32) && campaignRgb(32)==campaignRgb(65) && !campaignRgb(1));
    CHECK(!useCommunityEvents(mission));
    formats::MisFile ports;
    ports.houseId = {9,9,2,3,4,210,6,7};
    ports.conditions.resize(2);
    for(int i=0;i<2;++i){
        ports.conditions[i][24]=i;
        ports.conditions[i][26]=46+i;
    }
    CHECK(normalizeCampaignHouses(ports)==3);
    CHECK(ports.houseId[0]==0 && ports.houseId[1]==1 && ports.houseId[5]==0);
    // The mission fits in the original 64/48 slots. A paused victory
    // timer must not fire until the event activating it runs.
    mission.events.resize(2);
    mission.conditions.resize(2);
    auto& win=mission.events[0];
    win[13]=10; win[12]=1; win[19]=0;
    auto& activate=mission.events[1];
    activate[13]=36; activate[12]=1; activate[19]=1;
    activate[46]=1; // auto block after firing
    auto& timer=mission.conditions[0];
    timer[25]=3; timer[0]=4; timer[26]=1;
    auto& start=mission.conditions[1];
    start[25]=3; start[0]=20; start[27]=2;
    CHECK(useCommunityEvents(mission));
    CHECK(!useCommunityEvents(mission));
    CHECK(mission.extEvents==mission.events && mission.extConditions==mission.conditions);
    CHECK(mission.extendedEvents==2 && mission.extendedConditions==2);
#ifdef D2K_GAME_DATA_DIR
    ModernAiFixture fx;
    if (!fx.ok) {
        std::puts("(game data not found: skipping D2K-54 community mission timer)");
        return;
    }
    mission.aiSegments=fx.mis.aiSegments;
    auto w=std::make_unique<World>(fx.map,mission,fx.tileAtr,fx.tileData,Rules{fx.templates.get(),&fx.speed,&fx.armour},0);
    CHECK(w->extendedEvents());
    for(int i=0;i<21;i++)w->tick();
    CHECK(w->gameEndState()==GameEnd::None);
    for(int i=0;i<10;i++)w->tick();
    CHECK(w->gameEndState()==GameEnd::Won);
    std::printf("D2K-54 original-size community mission timer and house aliases checked\n");
#else
    std::puts("(game data not configured: skipping D2K-54 community mission timer)");
#endif
}
