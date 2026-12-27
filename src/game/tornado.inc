// World tick only. Use a private weather stream so a missed storm doesn't
// consume the mission's combat or AI random numbers.
void World::updateTornado() {
    auto& v = tornado_;
    Random weather(rng_.seed() ^ (gameTicks_ * 2654435761u));
    auto desert = [&](int px, int py) {
        if (px < 0 || py < 0 || !inBounds(px/32, py/32)) return false;
        const int x = px/32, y = py/32;
        const auto flags = cell(x,y).flags;
        return (flags & kSand) && !(flags & (kBuilding | kWall | kConcrete));
    };
    if (!v.age) {
        if (width_ < 1 || height_ < 1) return;
        // Randomize the sectors, postponing the previous one until all others
        // have proved unsuitable. Never move a failed spawn onto a base.
        int sectors[] = {0,1,2,3};
        for (int i=3; i>0; --i) std::swap(sectors[i],sectors[weather.next()%(i+1)]);
        for (int i=0; i<3; ++i)
            if (sectors[i]==lastStormSector_) std::swap(sectors[i],sectors[3]);
        auto safeStart = [&](int x, int y) {
            if (!desert(x*32+16,y*32+16)) return false;
            for (int j=std::max(0,y-6); j<=std::min(height_-1,y+6); ++j)
                for (int i=std::max(0,x-6); i<=std::min(width_-1,x+6); ++i)
                    if (cell(i,j).flags & (kBuilding | kWall | kConcrete)) return false;
            return desert(x*32+52,y*32+16) || desert(x*32-20,y*32+16) ||
                   desert(x*32+16,y*32+52) || desert(x*32+16,y*32-20);
        };
        // First sighting on the outskirts of the opening base. Keep the
        // six-tile exclusion for structures and avoid spawning on a column.
        if (lastStormSector_ < 0 && rulesExt().openingMission && !skirmish && mySide_ >= 0 && mySide_ < kMaxSides) {
            const auto& player = sides_[mySide_];
            const int b = player.firstBuilding, u = player.firstUnit;
            if (b >= 0 || u >= 0) {
                const int cx = b >= 0 ? player.buildings[b].tileX : player.units[u].blockFromX;
                const int cy = b >= 0 ? player.buildings[b].tileY : player.units[u].blockFromY;
                int best = 999999;
                for (int y=std::max(1,cy-15); y<=std::min(height_-2,cy+15); ++y)
                    for (int x=std::max(1,cx-15); x<=std::min(width_-2,cx+15); ++x) {
                        const int d=(x-cx)*(x-cx)+(y-cy)*(y-cy);
                        if (d<49 || !safeStart(x,y)) continue;
                        bool clear=true;
                        for (int j=std::max(0,y-4); j<=std::min(height_-1,y+4) && clear; ++j)
                            for (int i=std::max(0,x-4); i<=std::min(width_-1,x+4); ++i)
                                if (cell(i,j).flags & kAnyUnit) { clear=false; break; }
                        if (!clear) continue;
                        const int score=d+int(weather.next()%32);
                        if (score>=best) continue;
                        best=score;
                        v.x=32*x+16; v.y=32*y+16; v.age=1;
                    }
                if (v.age) {
                    lastStormSector_=int(v.x/32>=width_/2)+2*int(v.y/32>=height_/2);
                    return;
                }
            }
        }
        for (int sector : sectors) {
            const int x0=(sector&1) ? width_/2 : 0, y0=(sector&2) ? height_/2 : 0;
            const int nx=(sector&1) ? width_-x0 : width_/2, ny=(sector&2) ? height_-y0 : height_/2;
            if (!nx || !ny) continue;
            const int start=weather.next()%nx + nx*(weather.next()%ny);
            for (int n=0; n<nx*ny; ++n) {
                const int k=(start+n)%(nx*ny), x=x0+k%nx, y=y0+k/nx;
                if (!safeStart(x,y)) continue;
                v.x=32*x+16; v.y=32*y+16; v.age=1;
                lastStormSector_=sector;
                break;
            }
            if (v.age) break;
        }
        return;
    }
    // A save made during descent by the five-second build can finish
    // its existing landing early. Never advance beyond the saved lift range.
    const bool expired = ++v.age > Tornado::lifetime || v.lift >= Tornado::duration-1;
    if (expired && !v.lift) { v={}; return; }
    if (!expired) {
        // Slow to a tight turn during a pickup instead of anchoring the vortex.
        if (v.lift) {
            const int d = (v.lift/10)%4;
            v.dx = (d==0)-(d==2);
            v.dy = (d==1)-(d==3);
        }
        if ((!v.dx && !v.dy) || !desert(v.x+v.dx,v.y+v.dy)) {
            constexpr int dirs[8][2]={{3,0},{2,2},{0,3},{-2,2},{-3,0},{-2,-2},{0,-3},{2,-2}};
            const int start=weather.next()%8;
            bool safe=false;
            for (int n=0; n<8; ++n) {
                const auto& d=dirs[(start+n)%8];
                if (!desert(v.x+12*d[0],v.y+12*d[1]) || !desert(v.x+d[0],v.y+d[1])) continue;
                v.dx=d[0]; v.dy=d[1]; safe=true;
                break;
            }
            if (!safe) {
                // Narrow sand strip. Turn within the tile instead of vanishing.
                v.dx = v.x%32 < 16 ? 1 : -1;
                v.dy = v.y%32 < 16 ? 1 : -1;
            }
        }
        v.x+=v.dx;
        v.y+=v.dy;
    }
    if (!v.lift) {
        if (v.age<6 || v.age>Tornado::lifetime-20 || (v.age&1)) return;
        // The funnel stays on open sand. Its skirt can reach a perimeter
        // structure. Apply one hit per footprint, then continue without a second hit.
        bool touched=false;
        for (auto& side : sides_) {
            for (int id=side.firstBuilding; id>=0; id=side.nextObject(id)) {
                auto& b=side.buildings[id];
                if (!b.alive || b.state==17 || b.health<=0 || b.deadTimer ||
                    (b.flags & (building_flags::kBuildup | building_flags::kSelling))) continue;
                const auto& bt=buildingTemplate(b);
                if (bt.specialBehavior==building_behaviour::kWall || bt.specialBehavior==building_behaviour::kConcrete) continue;
                if (v.x/32 < b.tileX-3 || v.x/32 > b.maxX+3 || v.y/32 < b.tileY-3 || v.y/32 > b.maxY+3) continue;
                int x=0, y=0;
                closestBuildingTileManhattan(b,v.x/32,v.y/32,x,y);
                const int dx=x*32+16-v.x, dy=y*32+16-v.y;
                if (dx*dx+dy*dy > Tornado::radius*Tornado::radius) continue;
                touched=true;
                const int damage=std::max(1,int(bt.hitPoints)/5);
                if (damage>=b.health) {
                    ++side.buildingsLost;
                    destroyBuilding(b,false);
                } else {
                    b.health-=damage;
                    if (b.health<int(bt.hitPoints/2)) {
                        b.smokeTimer=80;
                        b.smokeBits|=std::uint32_t(weather.next());
                    }
                }
            }
        }
        for (const auto& side : sides_) {
            for (int id=side.firstUnit; id>=0; id=side.nextObject(id)) {
                const auto& u=side.units[id];
                if (!u.alive || u.health<=0 || u.posZ || u.state==UnitState::Dead ||
                    (u.flags & (kExcluded | kInvulnerable | kNotDrawn))) continue;
                const auto& t=unitTemplate(u);
                if (t.specialBehavior==behaviour::kSandworm) continue;
                if (!inBounds(u.tileX(),u.tileY()) || !(cell(u.tileX(),u.tileY()).flags & kSand)) continue;
                const int dx=fixToPixel(u.posX)-v.x, dy=fixToPixel(u.posY)-v.y;
                if (std::abs(dx)>Tornado::radius || std::abs(dy)>Tornado::radius) continue;
                const int d=dx*dx+dy*dy;
                if (d>Tornado::radius*Tornado::radius) continue;
                touched |= d<=48*48;
                v.caught.push_back({u.side,id,u.type});
            }
        }
        if (!touched) { v.caught.clear(); return; }
        // Keep one shuffled casualty order for the entire mixed group across saves.
        for (int i=int(v.caught.size()); i>1; --i) std::swap(v.caught[i-1],v.caught[weather.next()%i]);
    }
    // Keep the rise and landing speeds. Spend any extra time at the apex.
    // The saved phase and the landing table retain their existing encoding.
    // Start at phase one so even late pickups mark their passengers airborne.
    const int remaining = Tornado::lifetime+1-v.age;
    const int previous = v.lift;
    if (expired) v.lift=Tornado::duration;
    else if (!v.lift) v.lift=1;
    else if (v.lift != Tornado::rise || remaining < Tornado::duration-v.lift)
        v.lift+=std::max(1,(Tornado::duration-v.lift)/(remaining+1));
    const bool land=expired;
    // The old parabola reached its peak at 30 ticks. Stretch that rise to
    // 43 ticks (70% speed), hang in the updraft, then descend for 31 ticks.
    const int span = v.lift < Tornado::descent ? Tornado::rise : Tornado::duration-Tornado::descent;
    const int elapsed = v.lift < Tornado::descent ? std::min(v.lift,span) : Tornado::duration-v.lift;
    const int arc = elapsed*(2*span-elapsed);
    if (v.lift >= Tornado::descent && v.landing.empty())
        v.landing.assign(v.caught.size(), {-1,-1});
    // Plan the throw while the unit is still aloft. Do not block a road
    // for a future landing. Recheck the ground when it actually arrives.
    auto choose = [&](const Unit& u, std::size_t index) {
        const int cx = u.blockFromX, cy = u.blockFromY;
        const auto pass = unitTemplate(u).isInfantry ? kWalkOn : kDriveOn;
        auto free = [&](int x, int y) {
            if (!inBounds(x,y)) return false;
            const auto flags = cell(x,y).flags;
            return (flags & pass) && !(flags & (kOccupied | kWall | kCrate | kConcrete));
        };
        auto& p = v.landing[index];
        if (p[0] >= 0 && free(p[0],p[1])) return;
        const int start = weather.next()%121;
        int best = 1000000;
        std::array<int,2> dest{-1,-1};
        for (int j=0; j<121; ++j) {
            const int k=(start+j*37)%121, dx=k%11-5, dy=k/11-5;
            const int d=dx*dx+dy*dy;
            if (d<4 || d>25) continue;
            const int x=cx+dx, y=cy+dy;
            if (!free(x,y)) continue;
            const std::array<int,2> q{x,y};
            if (std::find(v.landing.begin(),v.landing.end(),q)!=v.landing.end()) continue;
            const int score = p[0]<0 ? 0 : (x-p[0])*(x-p[0])+(y-p[1])*(y-p[1]);
            if (score < best) { best=score; dest=q; }
            if (!score) break;
        }
        p=dest;
    };
    auto scatter = [&](Unit& u, int x, int y) {
        if (x<0) return; // completely boxed in
        const bool inf=unitTemplate(u).isInfantry;
        auto release = [&](int ox, int oy, int spot) {
            if (!inBounds(ox,oy)) return;
            auto& f=cell(ox,oy).flags;
            if (inf) f &= ~(0x20u << (spot & 31));
            else {
                f &= ~kVehicle;
                if (f & kInfantryMask) f=(f & ~kOwnerMask) | ((f >> kInfantryOwnerShift)&7);
                if (vehicleAt_.size()==cells_.size()) vehicleAt_[std::size_t(oy)*width_+ox]=0;
            }
        };
        release(u.blockFromX,u.blockFromY,u.cellspotFrom);
        if (u.flags & kBlockToMarked) release(u.blockToX,u.blockToY,u.cellspotTo);
        u.flags &= ~kBlockToMarked;
        auto& f=cell(x,y).flags;
        f=(f & ~kOwnerMask) | unsigned(u.side) | (inf ? 0x20u : kVehicle);
        if (inf) f=(f & ~kInfantryOwnerMask) | (unsigned(u.side)<<kInfantryOwnerShift);
        else if (vehicleAt_.size()==cells_.size())
            vehicleAt_[std::size_t(y)*width_+x]=((u.side<<16)|u.index)+1;
        u.blockFromX=u.blockToX=x;
        u.blockFromY=u.blockToY=y;
        u.cellspotFrom=u.cellspotTo=0;
        u.stepTargetX=u.posX=(x*32+16)*65536;
        u.stepTargetY=u.posY=(y*32+(inf?21:16))*65536;
        u.posSteps=u.posStepsMax=0;
        u.speed=0;
        u.mm={};
        unitAdjustState(u,u.state); // discard the old route, retain explicit orders
        if (u.state==UnitState::Idle || u.state==UnitState::Guarding) {
            u.targetX=u.rememberX=x;
            u.targetY=u.rememberY=y;
        }
    };
    int passengers=0;
    for (std::size_t i=0; i<v.caught.size(); ++i) {
        const auto [side,id,type]=v.caught[i];
        Unit* u=unit(side,id);
        if (!u || !u->alive || u->type!=type || u->state==UnitState::Dead || u->health<=0 ||
            (u->flags & kExcluded) || (v.lift>1 && !u->posZ)) continue;
        const int peak=(unitTemplate(*u).isInfantry ? 84 : 48)+int(i%5)*7;
        u->posZ=int(std::int64_t(peak)*65536*arc/(span*span));
        if ((previous<Tornado::descent && v.lift>=Tornado::descent) || land) choose(*u,i);
        if (!land || (u->flags & kInvulnerable)) continue;
        const bool lost = ++passengers%5==0;
        if (lost) {
            // As with a worm, no credit to another faction and no chain explosions.
            u->health=0;
            unitAdjustState(*u,UnitState::Dead);
            ++sides_[side].unitsLost;
            ++sides_[side].unitsLostPerType[type];
        } else scatter(*u,v.landing[i][0],v.landing[i][1]);
    }
    if (land) v={};
}
