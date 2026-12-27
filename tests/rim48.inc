void testRim48() {
    d2k::formats::MapFile map;
    map.width=126; map.height=94;
    map.cells.resize(126*94);
    map.cells.back()={37,888};
    d2k::formats::MisFile mis;
    mis.events.resize(1); mis.conditions.resize(1);
    mis.events[0][0]=125; mis.events[0][4]=93;
    mis.conditions[0][25]=7;
    mis.extEvents.resize(1); mis.extEvents[0][13]=57;
    mis.extEvents[0][52]=5; mis.extEvents[0][50]=8;
    d2k::formats::TileAtr atr{};
    atr.flags[48]=cell_flags::kWalkOn|cell_flags::kDriveOn|cell_flags::kSand;
    CHECK(!rim::expand(map,mis,atr,{},126,94));
    CHECK(!rim::expand(map,mis,atr,{128}));
    CHECK(rim::expand(map,mis,atr,{},136,104));
    CHECK(map.width==136 && map.height==104 && map.at(130,98).special==888);
    CHECK(map.at(0,0).special==0 && map.at(135,103).tile==48);
    CHECK(mis.events[0][0]==130 && mis.events[0][4]==98);
    CHECK(mis.conditions[0][12]==5 && mis.conditions[0][16]==5);
    CHECK(mis.extEvents[0][0]==5 && mis.extEvents[0][48]==5 && mis.extEvents[0][50]==8);
    {
        d2k::formats::MisFile orders;
        for(int type : {81,82,83,84,85,90,91,92,94,95,137,138,246,247,248,249,250,251}) {
            auto& e=orders.extEvents.emplace_back();
            e[13]=type; e[0]=23;
            e[48]=11; e[49]=20; e[50]=25; e[51]=31; e[52]=1;
        }
        auto variable=orders.extEvents.front();
        variable[52]=1|4|16; // centre x is a variable, radius is not a coordinate
        orders.extEvents.push_back(variable);
        auto object=variable;object[46]=8;
        orders.extEvents.push_back(object);
        rim::mission(orders);
        for(std::size_t i=0;i+2<orders.extEvents.size();++i){
            auto& e=orders.extEvents[i];
            CHECK(e[0]==23 && e[48]==16 && e[49]==25 && e[50]==30 && e[51]==36);
        }
        variable[49]+=5;
        CHECK(orders.extEvents[orders.extEvents.size()-2]==variable);
        CHECK(orders.extEvents.back()==object);
    }
    Scenario scenario;
    scenario.objects.push_back({ObjectKind::Building,21,6});
    rim::closeFlanks(map,atr,scenario);
    CHECK(map.at(21,4).tile!=48);
    CHECK(map.at(130,98).special==888);
    CHECK(map.at(21,5).tile==0);
    d2k::formats::MapFile coast;
    coast.width=coast.height=40;
    coast.cells.resize(40*40,{48,0});
    d2k::formats::TileAtr terrain{};
    for (auto& f : terrain.flags) f=cell_flags::kWalkOn|cell_flags::kDriveOn;
    terrain.flags[48]|=cell_flags::kSand;
    for (int x=14;x<=21;++x) coast.cells[5*40+x]={552,0};
    coast.cells[5*40+9]={48,2};
    Scenario shore;
    shore.spice.resize(40*40);
    shore.spice[5*40+9]=2;
    auto custom=coast;
    rim::closeFlanks(coast,terrain,shore,"BLOXBAT");
    CHECK(coast.at(9,0).special==1);
    CHECK(coast.at(9,4).special==1 && coast.at(9,5).special==2);
    CHECK(coast.at(17,5).tile==552 && coast.at(17,4).tile!=48);
    CHECK(coast.at(17,0).tile!=48 && coast.at(17,1).tile!=48);
    auto nearEdge=custom;
    for (int y=16;y<=22;++y) nearEdge.cells[y*40+7]={552,0};
    rim::closeFlanks(nearEdge,terrain,shore,"BLOXBAT");
    CHECK(nearEdge.at(0,19).tile!=48 && nearEdge.at(4,19).tile!=48);
    CHECK(nearEdge.at(5,19).tile==48 && nearEdge.at(6,19).tile==48);
    {
        EcoFixture f;
        const auto sand=cell_flags::kWalkOn|cell_flags::kDriveOn|cell_flags::kSand;
        auto w=f.world(40,40,sand);
        auto draft=custom;
        terrain.flags[552]=cell_flags::kBuildOn|cell_flags::kWalkOn|cell_flags::kDriveOn;
        for(int x=0;x<9;++x) {
            draft.cells[x]={552,0};
            auto& c=w->cell(x,0);
            c.tile=48; c.flags=sand;
        }
        w->cell(0,0).shroud=0;
        w->cell(1,0).flags|=cell_flags::kConcrete;
        w->cell(2,0).flags|=cell_flags::kVehicle;
        w->cell(3,0).flags|=cell_flags::kSpiceMask;
        w->cell(4,0).flags|=cell_flags::kBuilding;
        w->cell(5,0).damage=1;
        draft.cells[6].special=1;
        terrain.flags[122]=0;
        draft.cells[7].tile=122;
        w->cell(17,5).tile=48;
        CHECK(rim::refreshSand(*w,draft,terrain,5)==2);
        CHECK(w->cell(0,0).tile==552 && w->cell(0,0).shroud==0);
        CHECK(w->cell(8,0).tile==552 && w->cell(17,5).tile==48);
        for(int x=1;x<8;++x) CHECK(w->cell(x,0).tile==48);
        CHECK(rim::refreshSand(*w,draft,terrain,5)==0);
        std::puts("D2K-52 complete margin, near edge, old save, occupied cells and idempotence checked");
    }
    {
        auto field=custom;
        auto authored=shore;
        for(int i=12;i<=20;++i) for(int j:{i*40+5,i*40+34,34*40+i}) {
            field.cells[j].special=1;
            authored.spice[j]=1;
        }
        std::vector<int> added;
        rim::closeFlanks(field,terrain,authored,"BLOXBAT",&added);
        CHECK(!added.empty() && field.at(0,16).special==1 &&
              field.at(39,16).special==1 && field.at(16,39).special==1);
        EcoFixture f;
        auto w=f.world(40,40,cell_flags::kWalkOn|cell_flags::kDriveOn|cell_flags::kSand);
        w->cell(0,16).flags|=cell_flags::kVehicle;
        w->cell(39,16).damage=1;
        CHECK(rim::restoreExtension(*w,field,added,5)>0);
        CHECK(!w->cell(0,16).spice() && !w->cell(39,16).spice() && w->cell(16,39).spice()==2);
        CHECK(!w->cell(16,35).spice()); // old extension could have been mined
        CHECK(!rim::restoreExtension(*w,field,added,5));
        std::puts("D2K-55 four margins, vacancy and legacy resource exclusion");
    }
    {
        auto draft=custom;
        auto units=std::make_unique<formats::Templates>();
        units->bin.units[37].specialBehavior=behaviour::kMcv;
        Scenario staging;
        staging.objects.push_back({ObjectKind::Unit,34,34,3,3,37});
        rim::RimTerrain protectedEdge(draft,terrain,5);
        protectedEdge.protectStaging(staging,*units);
        draft.cells[36*40+36]={48,0};
        draft.cells[36*40+20]={48,0};
        protectedEdge.setTile(36,36,552);
        protectedEdge.setTile(20,36,552);
        CHECK(draft.at(36,36).tile==48 && draft.at(20,36).tile==552);
        std::puts("D2K-55 parked corner MCV, remote rock intact");
    }
    custom.cells[5*40+11]={48,890};
    rim::closeFlanks(custom,terrain,shore,"CUSTOM");
    CHECK(custom.at(11,4).special==0 && custom.at(11,5).special==890);
    CHECK(custom.at(17,4).tile==552 && custom.at(9,4).special==1);
    std::printf("D2K-50 rock and spice seams, custom tiles, special layer protected\n");
    std::printf("D2K-48 136x104, protected edge, saved size, trigger offsets, camera bounds\n");
}
