    // The HUD and the browser share one camera-relative plot. All coordinates
    // are in the XZ plane with (0,0) at the player and -Z at the top.
    static M guardPose(const Guard& g) {
        Q q = Q::axis(up, g.yaw * rad) * Q::axis(right, g.role == Runner && g.alert ? -.16f : 0.f);
        return M::pose(g.feet, q, {1, g.transport >= 0 ? .88f : 1.f, 1});
    }
    static constexpr auto guardCry="침입자다! 모두 잡아!";
    V guardCall(const World& w,float aspect)const{
        if(inScene()||bagOpen||bigMap||quests.open||palette||w.paused)return {};
        for(const auto& g:guards)if(g.hp>0&&g.shout){
            auto cam=w.camera();
            V d=guardPose(g)*(up*(3.41f+.08f*fabsf(sinf(g.phase))))-cam.eye;
            float depth=dot(d,cam.forward);
            if(depth<=.05f)continue;
            float f=.5f/(tanf(cam.fov*rad*.5f)*depth);
            float x=.5f+dot(d,cam.horizontal)*f/aspect,y=.5f-dot(d,cam.vertical)*f;
            if(x>=0&&x<=1&&y>=0&&y<=1)return {x,std::max(.09f,y),1};
        }
        return {};
    }
    struct RaidPin {
        float x, y, labelX;
        int meters;
    };
    // The tip follows the helmet in screen space. Skip occlusion tests so an
    // enemy behind masonry still has a marker, even while using a scope.
    vector<RaidPin> raidPins(const World& w, float aspect, float height = 810.f) const {
        vector<RaidPin> pins;
        if (!raidWave || nextWave || palette || w.paused || raidReserve > 2) return pins;
        int alive = raidReserve;
        for (const auto& g : guards)
            if (g.hp > 0 && ++alive > 2) return pins;
        if (!alive) return pins;
        auto cam = w.camera();
        float width = aspect * height;
        if (width < 154) return pins;
        float focal = height * .5f / tanf(cam.fov * rad * .5f);
        for (const auto& g : guards) {
            if (g.hp <= 0) continue;
            float top = (g.rifle ? 2.94f : 3.17f) + fabsf(sinf(g.phase)) * .08f;
            V d = guardPose(g) * (up * top) - cam.eye;
            float depth = dot(d, cam.forward);
            if (depth <= .05f) continue;
            float x = width * .5f + dot(d, cam.horizontal) * focal / depth;
            float y = height * .5f - dot(d, cam.vertical) * focal / depth;
            if (x < 0 || x > width || y < 0 || y > height) continue;
            pins.push_back({x, std::max(58.f, y - 7), std::clamp(x, 37.f, width - 37.f),
                            int(roundf((g.feet - w.player.feet).len()))});
        }
        if (pins.size() == 2 && fabsf(pins[0].labelX - pins[1].labelX) < 76 &&
            fabsf(pins[0].y - pins[1].y) < 53) {
            if (pins[0].x > pins[1].x) std::swap(pins[0], pins[1]);
            float mid = std::clamp((pins[0].x + pins[1].x) * .5f, 76.f, width - 76.f);
            pins[0].labelX = mid - 39;
            pins[1].labelX = mid + 39;
        }
        return pins;
    }
    float mapZoom()const{return bigMap?(voyage.orbital?.69f:.42f):2.f;}
    enum MapType { Infantry, Truck, Helicopter };
    struct MapContact {
        MapType type;
        V point, bearing;
        float meters;
        bool distant;
        int crew;
    };
    vector<MapContact> raidContacts(const World& w) const {
        vector<MapContact> out;
        if (!raidWave) return out;
        out.reserve(guards.size());
        Q heading = Q::axis(up, -w.yaw * rad);
        auto plot = [&](MapType type, V at, int crew) {
            V d = at - w.player.feet;
            V p = heading * flat(d) * mapZoom();
            // Keep the bearing intact when a contact goes past the map edge.
            float factor = std::max(fabsf(p.x) / 115.f, fabsf(p.z) / 90.f);
            out.push_back({type, p / std::max(factor, 1.f), p.unit(), d.len(), factor > 1, crew});
        };
        vector<int> crew(carriers.size());
        for (const auto& g : guards) {
            if (g.hp <= 0) continue;
            if (g.transport >= 0 && g.transport < int(carriers.size()) && carriers[g.transport].hp > 0)
                ++crew[g.transport];
            else
                plot(Infantry, g.feet, 1);
        }
        for (int i = 0; i < int(carriers.size()); ++i)
            if (crew[i]) plot(carriers[i].airborne ? Helicopter : Truck, carriers[i].at, crew[i]);
        return out;
    }

    // Drawing callbacks let GDI and Canvas render the same symbols and terrain.
    // The caller clips the chart to 274 x 260, including the compass strip.
    template <class PolygonFn, class CircleFn, class TextFn>
    void drawRaidMap(const World& w, PolygonFn polygon, CircleFn circle, TextFn caption) const {
        if (inScene()||palette||bagOpen||w.paused)return;
        constexpr int ink = 0x0c192b, sea = 0x165777, land = 0x1c3845, roadColor = 0x385365, stone = 0x73899b,
                      mint = 0x54ffdb, light = 0xf3fbff, enemy = 0xff3747, amber = 0xffc34a;
        Q heading = Q::axis(up, -w.yaw * rad);
        auto rect = [&](int color, V center, V dx, V dz) {
            polygon(color, {center - dx - dz, center + dx - dz, center + dx + dz, center - dx + dz});
        };
        auto box = [&](int color, V center, float halfW, float halfH) {
            rect(color, center, right * halfW, front * halfH);
        };
        auto terrain = [&](int color, V center, V half) {
            V d = flat(center - w.player.feet);
            if (fabsf(d.x) > half.x + (bigMap?460:90) || fabsf(d.z) > half.z + (bigMap?460:90)) return;
            rect(color, heading * d * mapZoom(), heading * right * (half.x * mapZoom()),
                 heading * front * (half.z * mapZoom()));
        };
        box(ink, {}, 137, 112);
        terrain(land, {}, V{extent, 0, extent});
        if(voyage.orbital){
            V p=Voyage::concourse();
            V mid=heading*flat(p-w.player.feet)*mapZoom();
            box(ink,{},137,112);
            terrain(0x546497,{99,0,1},{13,0,21});
            terrain(0x8f6447,{98,0,1},{8,0,14});
            terrain(0x5ac9c4,{84,0,1},{8,0,3});
            circle(0x437391,mid,80*mapZoom(),false);
            circle(ink,mid,62*mapZoom(),false);
            circle(0x38617e,mid,30*mapZoom(),false);
            for(int i=0;i<4;++i){
                Q q=heading*Q::axis(up,i*tau/8);
                rect(0x4a7f9f,mid,q*right*(7*mapZoom()),q*front*(79*mapZoom()));
            }
            for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){
                terrain(0x5fb59c,p+V{x*24,0,z*24},{8,0,8});
                terrain(0x739abd,p+V{x*48,0,z*24},{9,0,9});
                terrain(0x739abd,p+V{x*24,0,z*48},{9,0,9});
            }
        }else if(voyage.active){
            float spacing=bigMap?32.f:10.f;
            for(int i=-9;i<=9;++i)for(int j=-8;j<=8;++j){
                V p=w.player.feet+heading.inverse()*V{i*spacing,0,j*spacing};
                int x=Voyage::cell(p.x),z=Voyage::cell(p.z),h=Voyage::altitude(x,z);
                box(h<=-20?0x091a42:h<=-10?0x0d385d:h<0?sea:h<=1?0xb19b66:h>16?0xbed3e1:h>9?0x658573:0x356b52,
                    V{i*spacing,0,j*spacing}*mapZoom(),spacing*mapZoom()*.53f,spacing*mapZoom()*.53f);
            }
            if(!bigMap&&w.player.feet.y<-5&&!swimming&&!w.state.yes("submarine")&&!w.state.yes("inHabitat")){
                // Sample a horizontal cut through the chest rather than painting
                // the surface over the underground passages.
                V at=w.player.feet+up*1.33f;
                for(int x=-12;x<=12;++x)for(int z=-10;z<=10;++z){
                    V q=at+heading.inverse()*V{x*5.f,0,z*5.f};
                    auto cell=Voyage::gridAt(q);
                    int type=voyage.block(cell);
                    int shade=type==Voyage::Oil?0xab5d95:type?0x182235:
                        voyage.seaAt(q)?0x165278:!voyage.block({cell.x,cell.y-2,cell.z})?0x3f2f48:0x557677;
                    box(shade,{x*10.f,0,z*10.f},5.2f,5.2f);
                }
            }
            terrain(amber,castle,{43,0,40});
            if(!bigMap&&voyage.skyAxis&&w.player.feet.y>=66){
                auto plaza=voyage.highPlaza();
                terrain(0x38617e,plaza,{57,0,57});
                terrain(ink,plaza,{52,0,52});
                terrain(0x38617e,plaza,{46,0,46});
                terrain(0x5487a1,plaza,{5,0,46});
                terrain(0x5487a1,plaza,{46,0,5});
                for(float dx:{-36.f,-16.f,16.f,36.f})for(float dz:{-36.f,-16.f,16.f,36.f}){
                    bool inner=fabsf(dx)+fabsf(dz)<35;
                    terrain(inner?(dz>0?0x479567:0xc7853b):0x94c2dc,plaza+V{dx,0,dz},{7,0,7});
                }
            }
        }else{
        terrain(0x244350, {0, 0, -15}, {44, 0, 32});
        terrain(roadColor, castle + V{0, 0, 78}, {6, 0, 113});
        for (float lane : {-132.f, -96.f, -60.f})
            terrain(0x2b4857, {lane, 0, 0}, {11, 0, 144});
        if (hill.y > 0) terrain(0x435b56, hill, {14, 0, 50});
        if (waterHalf.x > 0) terrain(sea, water, waterHalf);
        for (const auto& m : fort) {
            if (m.hp <= 0 || m.kind == Gate) continue;
            terrain(m.kind == RaidSwitch ? amber : m.kind == Wall ? 0x596e81 : stone, m.center, m.half);
        }
        }
        for(auto& b:parts)if(b.alive&&(vehicleBase(b.type)||b.type==Control||ramp(b.type)||wallKind(b.type)))
            terrain(b.type==Control?amber:0x6697b0,b.p,b.half());
        for(const auto& b:parts)if(b.alive&&railway(b.type)){
            V center=heading*flat(b.p-w.player.feet)*mapZoom();
            if(fabsf(center.x)>150||fabsf(center.z)>125)continue;
            int steps=b.type==BendRail?6:1;
            float stride=railLength(b.type)/steps;
            for(int lane=0;lane<railLanes(b.type);++lane)for(int n=0;n<steps;++n){
                auto sample=localRail(b.type,lane,(n+.5f)*stride);
                auto q=heading*Q::axis(up,(b.yaw+sample.yaw)*rad);
                V at=center+heading*(b.q()*sample.p)*mapZoom();
                V axis=q*front*(stride*.5f*mapZoom()+.35f),side=q*right;
                rect(ink,at,side*2.1f,axis);
                rect(0xbcd0e0,at,side*1.1f,axis);
                if(steps==1)rect(ink,at,side*1.5f,q*front*.7f);
            }
            if(b.type==CrossRail)box(amber,center,1.7f,1.7f);
        }
        for(const auto& b:parts)if(b.alive&&b.type==Locomotive){
            V center=heading*flat(b.p-w.player.feet)*mapZoom();
            if(fabsf(center.x)>147||fabsf(center.z)>120)continue;
            V axis=heading*(b.q()*front),side=heading*(b.q()*right);
            rect(ink,center,side*4.f,axis*6.f);
            rect(amber,center,side*3.f,axis*5.f);
            rect(ink,center+axis*2.f,side*2.f,axis*1.2f);
        }
        // A heading cone, 25 m and 50 m range rings and short axis ticks.
        polygon(0x325d69, {{}, {-22, 0, -39}, {0, 0, -45}, {22, 0, -39}});
        for (float radius : {50.f, 100.f}) {
            circle(0x507480, {}, radius, true);
            for (float sign : {-1.f, 1.f}) {
                box(0x98bac1, right * (sign * radius), 1, 3);
                box(0x98bac1, front * (sign * radius), 3, 1);
            }
        }
        // Keep one waypoint per colour, even beyond the edge of the chart.
        struct Banner {V pin;float distance=-1;};
        Banner flags[5];
        for(int i=0;i<size();i++){
            auto& b=parts[i];
            if(b.type!=WayFlag||!b.alive||b.motif>=5||carrying(i))continue;
            V delta=b.p-w.player.feet;
            auto& mark=flags[b.motif];
            if(mark.distance>=0&&delta.sq()>=mark.distance)continue;
            mark.distance=delta.sq();
            mark.pin=heading*flat(delta)*mapZoom();
        }
        auto flagLabel=[&](int i){
            return string(flagNames[i])+" "+std::to_string(int(roundf(sqrtf(flags[i].distance))))+" m";
        };
        for(int i=0;i<5;i++)if(flags[i].distance>=0){
            V& p=flags[i].pin;
            p=p/std::max({1.f,fabsf(p.x)/114,fabsf(p.z)/89});
            if(p.sq()<18*18)p=p.sq()<.001f?front*18:p.unit()*18;
            V origin=p;
            for(int k=0;k<12;++k){
                bool overlaps=p.sq()<15*15;
                for(int j=0;j<i;j++)if(flags[j].distance>=0&&(flags[j].pin-p).sq()<17*17)overlaps=true;
                if(!overlaps)break;
                p=clamp(origin+Q::axis(up,k*tau/12)*right*float(k<6?20:38),{-114,0,-89},{114,0,89});
            }
            circle(ink,p,10,false);
            box(light,p+V{-4,0,0},1,7);
            polygon(flagTints[i],{p+V{-3,0,-7},p+V{7,0,-3},p+V{-3,0,1}});
            if(!voyage.active&&bigMap){
                V label{std::clamp(p.x,-85.f,85.f),0,p.z+(p.z>75?-17.f:17.f)};
                box(ink,label,43,8);
                caption(flagTints[i],label,11,flagLabel(i));
            }
        }
        if(voyage.active){
            auto pin=[&](V where,int tint){
                V p=heading*flat(where-w.player.feet)*mapZoom();
                float scale=std::max({1.f,fabsf(p.x)/117,fabsf(p.z)/93});p=p/scale;
                circle(ink,p,10,false);
                polygon(tint,{p+V{0,0,-8},p+V{8,0,5},p+V{0,0,2},p+V{-8,0,5}});
                box(0xff913f,p+V{0,0,5},2,2);
            };
            if(!voyage.zone())pin({5,0,-8},0xffffff);
            auto project=[&](V q){
                V p=heading*flat(q-w.player.feet)*mapZoom();
                float scale=std::max({1.f,fabsf(p.x)/114,fabsf(p.z)/89});
                return p/scale;
            };
            struct QuestPin{V point;int color;int who;};
            vector<QuestPin> requests;
            struct ChartLabel{
                V anchor,at;
                string name;
                int shade,px;
                float half;
            };
            vector<ChartLabel> names;
            vector<V> occupied{{}};
            auto callout=[&](V anchor,string name,int shade,int px=10){
                float width=0;
                for(unsigned char c:name)
                    if(c<128)width+=c==' '?.34f:.62f;
                    else if(c>=192)width+=1;
                names.push_back({anchor,{},std::move(name),shade,px,ceilf(width*px*.5f)+5});
            };
            auto rememberIcon=[&](V p){if(bigMap)occupied.push_back(p);};
            if(bigMap)for(int i=0;i<5;i++)if(flags[i].distance>=0){
                rememberIcon(flags[i].pin);
                callout(flags[i].pin,flagLabel(i),flagTints[i],11);
            }
            rememberIcon(project(voyage.zone()?transferPad(w):V{5,0,-8}));
            if(bigMap&&voyage.orbital){
                rememberIcon(project(Voyage::freightPad()));
                callout(project(transferPad(w)),"도킹장",mint,11);
            }
            if(!voyage.zone()&&voyage.maskAt({11,2,27})==207&&
               (bigMap||flat(w.player.feet-V{23,0,55}).sq()<72*72)){
                V p=project({23,0,55});
                if(p.sq()>14*14){
                    circle(ink,p,10,false);
                    polygon(0xffc573,{p+V{-8,0,5},p+V{0,0,-8},p+V{8,0,5}});
                    box(ink,p+V{0,0,3},2.6f,3.5f);
                    if(bigMap)callout(p,"동굴 입구",0xffc573);
                    rememberIcon(p);
                }
            }
            if(!bigMap&&night()&&w.player.feet.y>=0)for(const auto& f:wildlife){
                if(!f.hp||!f.nocturnal()||(!f.hunting&&!f.windup&&!f.burst)||(f.p-w.player.feet).sq()>32*32)continue;
                V p=project(f.p);
                if(p.sq()<15*15)p=p.sq()<.001f?front*15:p.unit()*15;
                bool wolf=f.species==CinderHound;
                int tint=f.windup||f.burst?0xff4a48:wolf?0xffb240:0x76e8fe;
                circle(ink,p,7,false);
                if(wolf)polygon(tint,{p+V{-5,0,-4},p+V{0,0,-2},p+V{5,0,-4},p+V{0,0,5}});
                else{
                    circle(tint,p,5,false);circle(ink,p,2,false);
                    if(f.burst)circle(0x71eeff,project(f.orb),2.6f,false);
                }
            }
            if(!bigMap&&w.player.feet.y<-15)for(const auto& f:wildlife){
                if(!f.hp||!f.cavern()||!f.hunting||fabsf(f.p.y-w.player.feet.y)>5||(f.p-w.player.feet).sq()>23*23)continue;
                V p=project(f.p);
                if(p.sq()<14*14)p=p.sq()<.001f?front*14:p.unit()*14;
                circle(ink,p,6,false);circle(f.windup||f.burst?0xff5940:0xffbc4a,p,4,false);
            }
            if(swimming||w.state.yes("submarine"))for(auto& f:wildlife){
                if(!f.marine()||!f.hp||!f.info().damage||(f.p-w.player.feet).sq()>32*32)continue;
                V p=project(f.p);
                if(p.sq()<15*15)p=p.sq()<.001f?front*15:p.unit()*15;
                int shade=f.hunting?0xff5446:0x67c6ec;
                circle(ink,p,6,false);
                polygon(shade,{p+V{-4,0,3},p+V{1,0,-4},p+V{4,0,3}});
                rememberIcon(p);
            }
            if(!flagship.empty()){
                int echo=closestEcho(w.player.feet);
                if(echo>=0){
                    V position=sounding(echo);
                    if(bigMap||flat(position-w.player.feet).sq()<180*180){
                        V p=project(position);
                        if(p.sq()<17*17)p=p.sq()<.02f?front*17:p.unit()*17;
                        int color=echo==2?0xffcf52:0x68fafc;
                        circle(ink,p,9,false);
                        if(echo==2){
                            box(color,p,6,4);box(ink,p,6,.75f);box(ink,p,2,2);box(color,p,1,1);
                        }else{
                            polygon(color,{p+V{0,0,-7},p+V{5,0,0},p+V{0,0,7},p+V{-5,0,0}});
                            circle(ink,p,2,false);
                        }
                        rememberIcon(p);
                        if(bigMap){
                            string title=echo==2?"검은돛 보물":string("심해 신호 ")+(salvage.mask?"1/2":"0/2");
                            if(position.y<0)title+=" · "+std::to_string(int(-position.y+.5f))+"m";
                            callout(p,title,color);
                        }
                    }
                }
                int helm=index(flagship);
                V location=live(helm)?parts[helm].p:pirateBay();
                int crew=0;
                for(const auto& [id,v]:townsfolk)if(v.job==Pirate&&v.hp>0){
                    if(!live(helm))location=v.feet;
                    ++crew;
                }
                if(crew&&flat(location-w.player.feet).sq()<(bigMap?460*460:164*164)){
                    V p=project(location);
                    if(p.sq()<18*18)p=p.sq()<.02f?front*18:p.unit()*18;
                    circle(ink,p,10,false);
                    box(0xff6352,p+V{0,0,-1},6,5);box(0xff6352,p+V{0,0,5},4,2);
                    for(float side:{-1.f,1.f})box(ink,p+V{side*3,0,-1},1.6f,1.55f);
                    box(ink,p+V{0,0,6},1,1.5f);rememberIcon(p);
                    if(bigMap)callout(p,"해적선 "+std::to_string(crew)+"명",0xff8272);
                }
            }
            for(const auto& [id,v]:townsfolk){
                if(w.player.feet.y<-15&&v.feet.y>-3&&!v.alert)continue;
                if(traffic(v)&&fabsf(v.end.y-w.player.feet.y)>46&&!v.alert)continue;
                if(traffic(v)&&v.hp>0&&(v.feet-w.player.feet).sq()<126*126){
                    V p=project(v.feet);
                    int shade=v.job==CivilCar?0x5fd8ab:v.alert?0xff465b:0x47bcff;
                    circle(ink,p,8,false);
                    if(v.job==PoliceHeli){
                        box(shade,p,6.8f,1);box(shade,p,1,6.8f);
                        circle(light,p,2.8f,false);
                    }else{
                        box(shade,p,5.7f,3.6f);box(ink,p,3,2.3f);
                        box(light,p,2.7f,.78f);
                    }
                    rememberIcon(p);continue;
                }
                if(v.job==Hunter&&v.hp>0&&v.alert&&(v.feet-w.player.feet).sq()<130*130){
                    V p=project(v.feet);
                    int shade=v.foe==w.local?0xff9a3e:0xdf88ff;
                    circle(ink,p,7,false);
                    polygon(shade,{p+V{0,0,-5},p+V{5,0,0},p+V{0,0,5},p+V{-5,0,0}});
                    box(ink,p,1.7f,1.7f);rememberIcon(p);
                    continue;
                }
                if(officer(v)&&v.hp>0&&fabsf(v.feet.y-w.player.feet.y)<30&&
                   (v.alert||(v.feet-w.player.feet).sq()<82*82)){
                    V p=project(v.feet);
                    int shade=v.alert?0xff4051:0x51b2ff;
                    circle(ink,p,6,false);
                    polygon(shade,{p+V{-4,0,-4},p+V{4,0,-4},p+V{4,0,1},p+V{0,0,5},p+V{-4,0,1}});
                    box(light,p,2,.8f);rememberIcon(p);
                    continue;
                }
                if(v.alert&&v.hp>0&&(v.feet-w.player.feet).sq()<78*78){
                    V marker=project(v.feet);
                    circle(ink,marker,5,false);circle(0xff5544,marker,3.4f,false);
                }
                if(v.job!=Shopkeeper||!v.available())continue;
                if(fabsf(v.feet.y-w.player.feet.y)>19||(!voyage.orbital&&(v.feet-w.player.feet).sq()>114*114))continue;
                V p=project(v.feet);
                int tint=v.style==Shipyard?0x83eaff:v.style==StarDiner?0xff91b3:v.style>=TerraTrader?0xffbb55:v.style==Hangar?0xffad56:v.style==CloudStore?mint:amber;
                bool delivery=wantsShipment(v);
                if(delivery)tint=0x77ff9e;
                if(delivery&&p.sq()<17*17)p=p.sq()<.01f?front*17:p.unit()*17;
                if(delivery){
                    circle(ink,p,9,false);box(tint,p,6,5);box(ink,p,1,5);box(ink,p,6,.9f);rememberIcon(p);
                }else if(p.sq()>=11*11){
                    circle(ink,p,7,false);circle(tint,p,5,false);
                    box(ink,p,1.5f,3);rememberIcon(p);
                }
                // A shop a few steps away used to lose both its pin and its
                // label on the world map. The collision pass can place text
                // away from the player while retaining the original anchor.
                if(bigMap)callout(p,delivery?"상선 납품":shopSign(v.style),tint,9);
            }
            if(voyage.skyAxis&&(bigMap||w.player.feet.y>=0)){
                bool above=w.player.feet.y>=66;
                V city=voyage.highPlaza(),pad=voyage.skyPort(above);
                int sky=0x83eaff;
                if(bigMap&&flat(city-w.player.feet).sq()<460*460){
                    for(int i=1;i<9;++i){
                        V p=project(mix(voyage.skyPort(false),city,i/9.f));
                        if(p.sq()>14*14)circle(sky,p,1.3f,false);
                    }
                }
                if(flat(pad-w.player.feet).sq()<(bigMap?460*460:104*104)){
                    V p=project(pad);
                    if(bigMap)p+=heading*right*14;
                    if(p.sq()<16*16)p=p.sq()<.01f?right*16:p.unit()*16;
                    circle(ink,p,8,false);
                    for(float dx:{-3.f,3.f})box(sky,p+right*dx,1.1f,4.6f);
                    box(sky,p,3,1);rememberIcon(p);
                    if(bigMap)callout(p,above?"지상행 헬기장":"공중행 헬기장",sky,9);
                }
            }
            auto markCity=[&](Voyage::Key k,V plaza,bool harbor,bool mine=false){
                bool sky=plaza.y==Voyage::skyDeck*2;
                bool port=voyage.orbital;
                if(!bigMap&&sky!=(w.player.feet.y>=66&&voyage.overSkyDeck(w.player.feet,33)))return;
                if(mine&&!bigMap&&w.player.feet.y>-12)return;
                const CityLog* found=nullptr;int index=-1;
                for(int n=0;n<int(tale.cities.size());++n)
                    if(tale.cities[n].sky()==sky&&tale.cities[n].underground==mine&&tale.cities[n].zone()==voyage.zone()&&tale.cities[n].center==k){found=&tale.cities[n];index=n;break;}
                if(flat(plaza-w.player.feet).len()>(bigMap?460:185)&&(!found||found->done()))return;
                V p=project(plaza);
                if(p.sq()<22*22)p=p.sq()<.01f?front*22:p.unit()*22;
                rememberIcon(p);
                int shade=found&&found->done()?0x878e9b:found?mint:amber;
                circle(ink,p,10,false);
                if(port){
                    if(!found||!found->done())shade=0xacb3ff;
                    circle(shade,p,7,true);circle(shade,p,3,false);
                    box(shade,p,9,1);
                }else if(sky){
                    if(!found||!found->done())shade=0x83eaff;
                    polygon(shade,{p+V{-9,0,-3},p+V{0,0,1},p+V{9,0,-3},p+V{0,0,6}});
                    box(shade,p+V{0,0,-4},2,3.6f);
                }else if(mine){
                    if(!found||!found->done())shade=0xffbe55;
                    polygon(shade,{p+V{-8,0,6},p+V{-4,0,-6},p+V{4,0,-6},p+V{8,0,6}});
                    box(ink,p+V{0,0,3},3.4f,4.5f);
                    box(shade,p+V{0,0,0},1.5f,1.5f);
                }else if(harbor){
                    if(!found||!found->done())shade=0x65edf4;
                    circle(shade,p+V{0,0,-5},3,false);circle(ink,p+V{0,0,-5},1.3f,false);
                    box(shade,p+V{0,0,1},1,5);box(shade,p+V{0,0,-1},4,1);
                    box(shade,p+V{0,0,6},4,1);for(float side:{-1.f,1.f})box(shade,p+V{side*5,0,4},1.4f,2);
                }else{
                polygon(shade,{p+V{-8,0,0},p+V{0,0,-8},p+V{8,0,0}});
                box(shade,p+V{0,0,3},5.4f,3.7f);
                box(ink,p+V{0,0,5},1.5f,2.3f);
                }
                if(bigMap){
                    string label=found?found->name():port?portName(voyage.planet):sky?voyage.skyName():mine?"지하 도시":harbor?"해저 마을":"마을";
                    if(sky)label+=" 78m";
                    if(harbor||mine)label+=" "+std::to_string(int(-plaza.y))+"m";
                    callout(p,label,shade);
                }
                if(!found||found->done())return;
                for(int i=0;i<citizens;++i){
                    auto& job=found->jobs[i];if(job.state==2||tale.locked(index,i))continue;
                    auto* local=residentAt(found->resident(i),found->underground);
                    if(local&&!local->available())continue;
                    V icon=project(local?local->feet:found->resident(i));
                    if(job.state==1){
                        int tone=jobReady(job)?mint:amber;
                        if(icon.sq()<16*16)icon=icon.sq()<.01f?front*16:icon.unit()*16;
                        rememberIcon(icon);
                        requests.push_back({icon,tone,i});
                        if(!jobReady(job)&&((sky&&offers[job.id].type==SkyRun&&w.player.feet.y>=66)||
                            (port&&offers[job.id].type==BeaconRun))){
                            V next=project(found->checkpoint(job.progress));
                            rememberIcon(next);circle(ink,next,8,false);
                            if(bigMap)callout(next,string(port?"등대 ":"점검 ")+std::to_string(job.progress+1)+"/4",mint,9);
                            else caption(mint,next,13,std::to_string(job.progress+1));
                        }
                        if(offers[job.id].type==Survey&&!jobReady(job))caption(mint,project(plaza+right*98),16,"◆");
                    }else if(!i||!bigMap){
                        circle(ink,icon,5,false);caption(amber,icon,10,"!");rememberIcon(icon);
                    }
                }
            };
            if(voyage.orbital)markCity({0,0},Voyage::concourse(),false);
            if(voyage.skyAxis)markCity(voyage.skyKey(),voyage.highPlaza(),false);
            for(auto [k,exists]:voyage.districts)if(exists)markCity(k,Voyage::plaza(k),false);
            for(auto k:voyage.mineTowns)markCity(k,Voyage::minePoint(k),false,true);
            for(auto [k,deck]:voyage.harbors)markCity(k,Voyage::harborPoint(k,deck),true);
            if(bigMap){
                // Lay out place names and active contracts together. Long Korean
                // names need more room than a shop, especially near the landing.
                for(auto& r:requests)callout(r.point,locals[r.who],r.color,11);
                if(!homeBed.empty())rememberIcon(project(homePoint));
                if(w.state.yes("trailActive")&&tale.tracking())rememberIcon(project(destination().at));
                if(tale.deathPlanet==voyage.zone()){
                    V death=project(tale.lastDeath);
                    if(death.sq()<22*22)death=death.sq()<.001f?front*22:death.unit()*22;
                    rememberIcon(death);
                    V text=clamp(death+V{0,0,death.z>66||(death.z<0&&death.z>-66)?-22.f:22.f},{-81,0,-91},{81,0,91});
                    for(int offset=-50;offset<=50;offset+=10)rememberIcon(text+right*float(offset));
                }
                std::stable_sort(names.begin(),names.end(),[](const ChartLabel& a,const ChartLabel& b){
                    if(a.px!=b.px)return a.px>b.px;
                    return a.anchor.sq()<b.anchor.sq();
                });
                size_t placed=0;
                for(auto& label:names){
                    float best=1.e10f;
                    V here=label.anchor;
                    auto test=[&](V q){
                        V d=q-here;
                        float cost=d.sq()+.32f*d.x*d.x;
                        if(cost>=best)return;
                        for(size_t i=0;i<placed;i++){
                            const auto& other=names[i];
                            if(fabsf(q.z-other.at.z)<19&&fabsf(q.x-other.at.x)<other.half+label.half+3)return;
                        }
                        for(V icon:occupied){
                            if(fabsf(q.z-icon.z)<18&&fabsf(q.x-icon.x)<label.half+10){cost+=10000;break;}
                        }
                        if(cost<best){best=cost;label.at=q;}
                    };
                    float edge=134-label.half;
                    for(int j=0;j<=10;++j){
                        float z=(j%2?1:-1)*((j+1)/2)*20.f;
                        test({std::clamp(here.x,-edge,edge),0,z});
                        for(float x=edge;x>=0;x-=10){test({x,0,z});test({-x,0,z});}
                    }
                    // Very crowded maps retain every pin even if no caption fits.
                    if(best>=1.e10f)continue;
                    V span=label.at-here;
                    float length=span.len();
                    if(length>10){
                        V dir=span/length;
                        V line=span-dir*8;
                        rect(label.shade,label.at-line*.5f,line*.5f,cross(up,dir)*.55f);
                    }
                    if(&label!=&names[placed])names[placed]=std::move(label);
                    if(++placed>=30)break;
                }
                for(size_t i=0;i<placed;++i){
                    auto& t=names[i];
                    box(ink,t.at,t.half,8);
                    caption(t.shade==0x878e9b?0xc6cdd5:t.shade,t.at,t.px,t.name);
                }
            }
            for(auto& req:requests){
                box(ink,req.point,9,5);
                for(int j=-1;j<=1;++j)circle(req.color,req.point+right*(4.8f*j),1.85f,false);
            }
            if(w.state.yes("trailActive")&&tale.tracking()){
                V end=project(destination().at);
                float len=end.len();
                if(len>14.f){
                    V dir=end/len;
                    for(float r=12;r<len-10;r+=7)circle(0xffed94,dir*r,1.21f,false);
                    circle(ink,end,11.f,true);
                    circle(0xffef91,end,10.f,true);
                    circle(0xffef91,end,9.f,true);
                }
            }
            if(voyage.zone())pin(transferPad(w),0x75cdff);
            if(!homeBed.empty())pin(homePoint,0x69ffab);
        }
        auto arrow = [&](V p, V dir, float size, int color) {
            V side = cross(dir, up);
            polygon(color, {p + dir * size, p - dir * (size * .68f) + side * (size * .83f),
                            p - dir * (size * .35f), p - dir * (size * .68f) - side * (size * .83f)});
        };
        auto targets = raidContacts(w);
        int alive = raidReserve;
        float nearest = 1e6f;
        for (const auto& m : targets) {
            alive += m.crew;
            nearest = std::min(nearest, m.meters);
        }
        bool sweep = alive <= 2;
        float pulse = 2.2f * (1 + sinf(w.frame * .12f));
        // Spread the last contacts if they line up along the same bearing.
        // Keep the true bearing for the arrow, even when the icon moves.
        vector<V> positions, arrows;
        positions.reserve(targets.size());
        for (const auto& m : targets) {
            bool foot = m.type == Infantry;
            V p = m.point;
            if (foot && p.sq() < 14 * 14) p = (p.sq() > .0001f ? m.bearing : front) * 14;
            if (!foot || sweep) {
                auto clear = [&](V pos) {
                    if (fabsf(pos.x) > 118 || fabsf(pos.z) > 92 || pos.sq() < (foot ? 14 * 14 : 27 * 27))
                        return false;
                    for (int i = 0; i < int(positions.size()); ++i) {
                        float gap = foot ? 23.f : targets[i].type == Infantry ? 25.f : 35.f;
                        if ((positions[i] - pos).sq() < gap * gap) return false;
                    }
                    return true;
                };
                if (!clear(p)) {
                    for (int k = 0; k < 32; ++k) {
                        float a = (k % 8) * tau / 8;
                        V candidate = p + V{cosf(a), 0, sinf(a)} * ((foot ? 24.f : 36.f) + 18 * (k / 8));
                        if (!clear(candidate)) continue;
                        V span = (candidate - p) * .5f;
                        rect(foot ? enemy : amber, p + span, span, cross(span.unit(), up) * 1.1f);
                        p = candidate;
                        break;
                    }
                }
            }
            positions.push_back(p);
            if (m.distant) {
                V tip = m.point + m.bearing * 14;
                bool shared = foot && std::any_of(arrows.begin(), arrows.end(),
                                                  [&](V a) { return (a - tip).sq() < 18 * 18; });
                if (!shared) {
                    arrow(tip, m.bearing, 6, foot ? enemy : amber);
                    arrows.push_back(tip);
                }
            }
        }
        for (size_t i = 0; i < targets.size(); ++i) {
            const auto& m = targets[i];
            V p = positions[i];
            bool foot = m.type == Infantry;
            if (sweep) circle(amber, p, (foot ? 8.f : 17.f) + pulse, true);
            if (foot) {
                circle(ink, p, 6.3f, false);
                circle(enemy, p, 4.8f, false);
            } else {
                circle(ink, p, 16.5f, false);
                auto icon = [&](int color, float x, float y, float a, float b) {
                    box(color, p + V{x, 0, y}, a, b);
                };
                if (m.type == Truck) {
                    polygon(amber, {p + V{-12, 0, 6}, p + V{-12, 0, -2}, p + V{-8, 0, -9}, p + V{8, 0, -9},
                                    p + V{12, 0, -2}, p + V{12, 0, 6}});
                    polygon(ink, {p + V{-8, 0, -2}, p + V{-6, 0, -6}, p + V{6, 0, -6}, p + V{8, 0, -2}});
                    for (float sign : {-1.f, 1.f}) {
                        icon(amber, 8 * sign, 7, 2.5f, 2);
                        icon(light, 8 * sign, 2, 2, 1.5f);
                    }
                    icon(ink, 0, 2, 3, 1);
                } else {
                    // Side view with a mast, rotor, tail fin, glazed nose and skids.
                    icon(amber, 2, -9, 11, 1.3f);
                    icon(amber, 2, -6, 1.4f, 3);
                    icon(amber, -8, -1, 6, 1.6f);
                    icon(amber, -12, -3, 1.5f, 3);
                    polygon(amber, {p + V{-5, 0, -5}, p + V{6, 0, -5}, p + V{12, 0, 1}, p + V{12, 0, 5},
                                    p + V{-5, 0, 5}});
                    polygon(ink, {p + V{3, 0, -3}, p + V{5, 0, -3}, p + V{9, 0, 1}, p + V{3, 0, 1}});
                    icon(amber, 2, 7, 1.4f, 2);
                    icon(amber, 2, 9, 8, 1.2f);
                }
            }
        }
        // Place labels only after all symbols are known. Try all four sides
        // before moving a range tag farther away from its target.
        if (sweep) {
            vector<V> labels;
            for (size_t i = 0; i < targets.size(); ++i) {
                V p = positions[i];
                float gap = targets[i].type == Infantry ? 25.f : 34.f;
                auto freeTag = [&](V tag) {
                    if (fabsf(tag.x) < 44 && fabsf(tag.z) < 25) return false;
                    for (V other : labels)
                        if (fabsf(tag.x - other.x) < 64 && fabsf(tag.z - other.z) < 26) return false;
                    for (size_t j = 0; j < targets.size(); ++j) {
                        V d = absv(tag - positions[j]);
                        float r = targets[j].type == Infantry ? 13.f : 22.f;
                        if (d.x < 30 + r && d.z < 11 + r) return false;
                        if (targets[j].distant) {
                            V diff = absv(tag - targets[j].point - targets[j].bearing * 14);
                            if (diff.x < 36 && diff.z < 17) return false;
                        }
                    }
                    return true;
                };
                V tag{};
                for (float extra : {0.f, 28.f, 56.f}) {
                    float h = gap + extra, side = h + 20;
                    for (V offset : {front * h, -front * h, right * side, -right * side, V{32, 0, -h},
                                     V{-32, 0, -h}, V{32, 0, h}, V{-32, 0, h}}) {
                        tag = clamp(p + offset, {-104, 0, -96}, {104, 0, 96});
                        if (freeTag(tag)) break;
                    }
                    if (freeTag(tag)) break;
                }
                labels.push_back(tag);
                box(ink, tag, 30, 11);
                caption(light, tag, 16, std::to_string(int(roundf(targets[i].meters))) + " m");
            }
        }
        if(voyage.active&&tale.deathPlanet==voyage.zone()){
            V delta=tale.lastDeath-w.player.feet;
            V marker=heading*flat(delta)*mapZoom();
            float bound=std::max({1.f,fabsf(marker.x)/118,fabsf(marker.z)/93});
            marker=marker/bound;
            if(marker.sq()<22*22)marker=marker.sq()<.001f?front*22:marker.unit()*22;
            constexpr int coral=0xff695a;
            circle(ink,marker,12,false);
            circle(coral,marker,10,true);
            box(light,marker,5.8f,4.3f);
            box(light,marker+V{0,0,4},3.2f,2);
            for(float eye:{-2.65f,2.65f})box(ink,marker+right*eye,1.4f,1.7f);
            if(bigMap){
                V label=clamp(marker+V{0,0,marker.z>66||(marker.z<0&&marker.z>-66)?-22.f:22.f},{-81,0,-91},{81,0,91});
                box(ink,label,54,11);
                caption(coral,label+V{0,0,-4},11,"사망 "+std::to_string(int(roundf(delta.len())))+" m");
                caption(light,label+V{0,0,7},7,"Y "+std::to_string(int(roundf(tale.lastDeath.y))));
            }
        }
        arrow({}, front, 13, ink);
        arrow({}, front, 10, mint);
        // Compass, scale and nearest enemy range stay readable outside the play area.
        box(0x102134, {0, 0, 130}, 137, 18);
        arrow({-119, 0, 130}, heading * front, 9, mint);
        caption(mint, {-102, 0, 130}, 16, "N");
        box(0xb3cbd7, {-58, 0, 137}, 25, 1);
        for (float k : {-83.f, -33.f})
            box(0xb3cbd7, {k, 0, 135}, 1, 3);
        caption(light, {-58, 0, 125}, 14, bigMap?(voyage.orbital?"72 m":"119 m"):"25 m");
        if(!raidWave){
            caption(light,{53,0,130},16,std::to_string(int(w.player.feet.x))+" / "+std::to_string(int(w.player.feet.z)));
            return;
        }
        caption(0xc0d5de, {17, 0, 130}, 15, "가까운 적");
        caption(light, {89, 0, 130}, 18, targets.empty() ? "—" : std::to_string(int(roundf(nearest))) + " m");
    }
