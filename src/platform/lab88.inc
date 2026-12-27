// Local campaign research uses the existing upgrade slot, prices, refunds and save format.
bool Session::handleLab(const SDL_Event& e) {
    auto& h = lab_;
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && h.pressed == e.button.button) {
        h.pressed = 0;
        return true;
    }
    if (!world_ || net_ || replay_ || paused_ || cheatsOpen_ || phone_ || classicPeek() ||
        myEndState()!=game::GameEnd::None) return false;
    if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE && h.building>=0) {
        deselectAll();
        h.building=-1;
        return true;
    }
    if (e.type != SDL_EVENT_MOUSE_BUTTON_DOWN) return false;
    auto hit=[&](const SDL_FRect& rect){return fieldHud_.inside(rect,e.button.x,e.button.y);};
    auto& s=world_->sides()[playerSide_];
    if (hit(h.alert) && h.stalled>=0 && h.stalled<int(s.units.size())) {
        auto& u=s.units[h.stalled];
        if (u.alive && u.bornTick==h.birth) {
            deselectAll();
            u.selected=true;
            glideViewOn(u.blockFromX*32+16,u.blockFromY*32+16);
        }
    } else if (hit(h.panel) && h.building>=0 && h.building<int(s.buildings.size()) &&
               s.buildings[h.building].alive && s.buildings[h.building].selected && world_->labCampaign(playerSide_)) {
        const auto& b=s.buildings[h.building];
        if (hit(h.research) && world_->buildingTemplate(b).buildingGroup==18) {
            const auto& q=s.upgradeQueue;
            if (q.type>=0 && data_->templates.bin.buildings[q.type].buildingGroup==18) {
                if (e.button.button==SDL_BUTTON_RIGHT) {
                    if (h.confirm && q.onHold) {world_->orderCancelUpgrade(playerSide_,q.type); h.confirm=false;}
                    else {if (!q.onHold) world_->orderCancelUpgrade(playerSide_,q.type); h.confirm=true;}
                } else if (e.button.button==SDL_BUTTON_LEFT) {
                    if (q.onHold) world_->orderUpgrade(playerSide_,18);
                    else world_->orderCancelUpgrade(playerSide_,q.type);
                    h.confirm=false;
                }
            } else if (q.type<0 && e.button.button==SDL_BUTTON_LEFT) {
                world_->orderUpgrade(playerSide_,18);
                h.confirm=false;
            }
        } else if (e.button.button==SDL_BUTTON_LEFT && hit(h.route)) world_->nextApproach(playerSide_);
        else if (e.button.button==SDL_BUTTON_LEFT && hit(h.shield)) world_->ionScreen(playerSide_,b.tileX,b.tileY,true,ruleTicksPerSecond());
    } else return false;
    h.pressed=e.button.button;
    return true;
}

void Session::drawLab(Ui& ui, int height) {
    auto& h=lab_;
    h.alert=h.panel=h.research=h.shield=h.route={};
    int prior=h.building;
    h.building=h.stalled=-1;
    if (!world_ || net_ || replay_ || paused_ || cheatsOpen_ || phone_ || cfg_.presetPreview ||
        world_->multiplayer() || myEndState()!=game::GameEnd::None) return;
    auto& w=*world_;
    const auto& s=w.sides()[playerSide_];
    const auto tick=w.gameTicks();
    if (h.watch.size()!=s.units.size()) h.watch.resize(s.units.size());
    for(int i=s.firstUnit;i>=0;i=s.nextObject(i)){
        auto& u=s.units[i];
        auto& a=h.watch[i];
        if (w.unitTemplate(u).specialBehavior!=game::behaviour::kHarvester ||
            (u.flags & game::unit_flags::kExcluded) ||
            (u.state!=game::UnitState::MovingToHarvest && u.state!=game::UnitState::MovingToRefinery)) {
            a={};continue;
        }
        if(!a.active || u.bornTick!=a.born || a.x!=u.blockFromX || a.y!=u.blockFromY ||
           a.load!=u.byte29 || a.state!=int(u.state) || tick<a.since) {
            a={true,u.bornTick,tick,u.blockFromX,u.blockFromY,u.byte29,int(u.state)};
        } else if(tick-a.since>=20u*ruleTicksPerSecond() && h.stalled<0) {h.stalled=i; h.birth=u.bornTick;}
    }
    const bool eligible=w.labCampaign(playerSide_);
    if (eligible) for(int i=s.firstBuilding;i>=0;i=s.nextObject(i)){
        const auto& b=s.buildings[i];
        if (!b.selected || b.flags&(game::building_flags::kBuildup|game::building_flags::kSelling)) continue;
        if (w.buildingTemplate(b).buildingGroup==18 || (s.house==0 && s.upgrades[18]>=2)) {h.building=i;break;}
    }
    const auto& q=s.upgradeQueue;
    const bool busy=eligible && q.type>=0 && data_->templates.bin.buildings[q.type].buildingGroup==18;
    if (prior!=h.building || !busy) h.confirm=false;
    const int reserveType=s.house==0?27:s.house==1?29:s.house==2?28:-1;
    bool full=false;
    if (eligible && reserveType>=0 && s.unitsExistPerType[reserveType]>=(reserveType==29?4:2)) {
        for (const auto& slot:s.unitQueue) full |= slot.type==reserveType;
        for (const auto& line:w.factoryLines(playerSide_)) full |= line.head.type==reserveType;
    }
    if (!busy && !full && h.building<0 && h.stalled<0 && !w.screenTicks()) return;
    const bool uk=uiTextLanguage(settings_)=="uk";
    const float k=std::clamp(Ui::bodyScaleFor(outW_,outH_)*.97f,.96f,1.75f);
    const float line=ui.textHeight(k)+12*k, width=std::min(365*k,float(viewW_)-20*k);
    if (width<160 || height<line*6) return;
    const float left=viewW_-width-10*k;
    float y=command_->topBarH()+52*k;
    using render::Colour;
    SDL_BlendMode old;
    SDL_GetRenderDrawBlendMode(r_,&old);
    SDL_SetRenderDrawBlendMode(r_,SDL_BLENDMODE_BLEND);
    auto fill=[&](SDL_FRect r,Colour c){
        SDL_SetRenderDrawColor(r_,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r_,&r);
    };
    const Colour sand{255,207,131,255}, pale{225,233,234,255}, cyan{133,231,244,255};
    auto row=[&](std::string text,Colour colour,bool action=false){
        SDL_FRect r{left,y,width,line};
        bool hover=action && fieldHud_.inside(r,mouseX_,mouseY_);
        fill(r,hover?Colour{52,84,96,253}:action?Colour{34,56,67,252}:Colour{16,24,31,242});
        fill({left,y,k*2,line},colour);
        ui.text(ui.ellipsize(text,width-20*k,k),left+10*k,y+6*k,colour,k);
        y+=line;
        return r;
    };
    if (w.screenTicks()) {
        render::stormFront(r_,float(w.screenX()*32+16),float(w.screenY()*32+16),
            int((std::uint64_t(w.gameTicks())*20/std::max(1,ruleTicksPerSecond()))%260000),
            std::min(1.f,w.screenTicks()*3.f/std::max(1,ruleTicksPerSecond())),true,
            [&](float x,float y,float z,float& sx,float& sy) {
                sx=(x-cam_.x)*cam_.zoom;sy=(y-z-cam_.y)*cam_.zoom;
                return !view3d() || view3d()->worldToScreen(x,y,z,sx,sy);
            });
        SDL_SetRenderDrawColor(r_,104,217,255,201);
        SDL_FPoint prev{};
        bool ok=false;
        for(int i=0;i<=64;i++){
            float phase=i*6.2831853f/64;
            float x=w.screenX()*32+16+96*std::cos(phase), yy=w.screenY()*32+16+96*std::sin(phase);
            SDL_FPoint p{(x-cam_.x)*cam_.zoom,(yy-cam_.y)*cam_.zoom};
            bool valid=!view3d() || view3d()->worldToScreen(x,yy,0,p.x,p.y);
            if(valid && ok)SDL_RenderLine(r_,prev.x,prev.y,p.x,p.y);
            prev=p;ok=valid;
        }
        row((uk?"Іоносфера  -25%   ·   ":"Ion screen  -25%   ·   ")+std::to_string((w.screenTicks()+ruleTicksPerSecond()-1)/ruleTicksPerSecond())+(uk?" с":" s"),cyan);
    }
    if (full) row(uk?"Резерв повний   ·   Черга чекає":"Reserve at capacity   ·   Queue waiting",sand);
    if (h.stalled>=0) h.alert=row(uk?"Харвестер стоїть   ·   Показати >":"Harvester stalled   ·   Locate >",sand,true);
    const int house=std::clamp(int(s.house),0,3), level=s.upgrades[18];
    const char* names[]={"Атріди","Харконнени","Ордоси","Імператор","Atreides","Harkonnen","Ordos","Emperor"};
    const char* one[]={"Звуковий танк","Спустошувач","Девіатор","Ракетний танк","Sonic tank","Devastator","Deviator","Missile tank"};
    const char* two[]={"Гренадер ×2 · Іоносфера","Сардаукар ×4","Прихований рейдер ×2","Гвардія II","Grenadier ×2 · Ion screen","Sardaukar ×4","Stealth raider ×2","Guard II"};
    int n=house+(uk?0:4);
    auto progress=[&](){return std::string(q.onHold?(uk?"Пауза":"Paused"):(uk?"Дослідження":"Research"))+"   "+std::to_string(q.progress*100/game::kBuildDone)+"%";};
    if (h.building<0) {
        if (busy) row(progress()+"  ·  "+(level?two[n]:one[n]),sand);
    } else {
        const auto& b=s.buildings[h.building];
        float start=y;
        if (w.buildingTemplate(b).buildingGroup==18) {
            row(std::string(uk?"ДОСЛІДЖЕННЯ   /   ":"RESEARCH   /   ")+names[n],sand);
            row(std::string(uk?"Живлення  ":"Power  ")+std::to_string(s.powerPercent)+"%    ·    "+std::to_string(w.economy(playerSide_).credits)+(uk?" кр.":" cr."),pale);
            row(std::string(level>0?"I  +  ":"I    ")+one[n]+(uk?"   ·   Важкий завод":"   ·   Heavy factory"),level?cyan:pale);
            row(std::string(level>1?"II +  ":"II   ")+two[n],level>1?cyan:pale);
            if(game::specialists::role(w.rules().templates->bin,30+house)==house) {
                const auto& d=game::specialists::designs[house];
                row(std::string(level>1?"II +  ":"II   ")+(uk?d.uk:d.en)+
                    ((house&1)?(uk?"   ·   Важкий завод":"   ·   Heavy factory"):(uk?"   ·   Легкий завод":"   ·   Light factory")),level>1?cyan:pale);
            }
            row(house==2?(uk?"Легкий завод II + авіазавод":"Light factory II + high tech"):house==3?(uk?"Казарма + палац":"Barracks + palace"):(uk?"Казарма II + авіазавод":"Barracks II + high tech"),pale);
            if (busy) {
                auto msg=progress()+(q.onHold?(uk?"   ·   Продовжити":"   ·   Resume"):(uk?"   ·   Пауза":"   ·   Pause"));
                if (h.confirm) msg=std::string(uk?"ПКМ знову   ·   Повернути ":"RMB again   ·   Refund ")+std::to_string(q.progress*w.upgradeQueue(playerSide_).cost/game::kBuildDone);
                h.research=row(msg,sand,true);
                fill({left,y-3*k,width*q.progress/game::kBuildDone,3*k},cyan);
                if (!h.confirm) row(uk?"ПКМ   ·   Скасувати":"Right click   ·   Cancel",pale);
            } else if (level<2) {
                bool found=false;
                for (auto o:w.upgradableBuildings(playerSide_)) if (o.group==18) {
                    found=true;
                    if (q.type>=0) row(uk?"Черга поліпшень зайнята":"Upgrade queue busy",sand);
                    else h.research=row(std::string(uk?"Дослідити   ·   ":"Research   ·   ")+std::to_string(o.cost)+(uk?" кр.":" cr.")+"   ~"+std::to_string((level?960:720)/ruleTicksPerSecond())+(uk?" с":" s"),cyan,true);
                }
                if (!found) row(uk?"Потрібен рівень технологій 6":"Requires technology level 6",sand);
            }
            if (house==0 && level>=2) {
                const char* edges[]={"База","Північ","Схід","Південь","Захід","Base","North","East","South","West"};
                h.route=row(std::string(uk?"Напрям нальоту   ·   ":"Air approach   ·   ")+edges[w.airApproach()+(uk?0:5)]+"  >",cyan,true);
            }
        }
        if (house==0 && level>=2 && !w.screenTicks()) {
            if(w.ionScreen(playerSide_,b.tileX,b.tileY,false))
                h.shield=row(uk?"Іоносфера -25%   ·   Замість нальоту":"Ion screen -25%   ·   Spend air strike",cyan,true);
            else row(uk?"Потрібні центр, струм і заряд нальоту":"Needs lab, power and charged air strike",sand);
        }
        h.panel={left,start,width,y-start};
    }
    SDL_SetRenderDrawBlendMode(r_,old);
}
