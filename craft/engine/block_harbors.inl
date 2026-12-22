// Deterministic seabed settlements occupy gaps between surface districts.
// The heights are in terrain cells. The survey cache is never a save dependency.
std::map<Key,int> harbors;
static V harborPoint(Key k,int deck){return {k.first*2.f+1,deck*2.f,k.second*2.f+1};}
static Cell pump(Key k,int deck){return {k.first,deck-1,k.second};}
bool pressurized(Cell core)const{
    // Use the sparse edit even when the pump itself is outside a player's
    // stream window. All loaded sections then agree about a breach.
    auto changes=edits.find(key(core.x,core.z));
    if(changes==edits.end())return true;
    auto it=changes->second.find(addr(core.x,core.y,core.z));
    return it==changes->second.end()||it->second==Lamp;
}
static bool airColumn(const Chunk& c,Cell p){
    int level=c.airDeck[(p.z&15)*16+(p.x&15)];
    return level<0&&p.y>=level&&p.y<level+4;
}
bool dryCell(Cell p)const{
    if(p.y>=0)return false;
    auto it=chunks.find(key(p.x,p.z));
    return it!=chunks.end()&&airColumn(it->second,p)&&pressurized(it->second.oxygen);
}
void surveyHarbors(int x,int z){
    if(!planet)harbors[{-34,19}]=-16;
    int a=int(floorf(x/160.f)),b=int(floorf(z/160.f));
    for(int i=a-1;i<=a+1;++i)for(int j=b-1;j<=b+1;++j){
        unsigned seed=hash(i+planet*473+197,j+361);
        if(int(seed%100)>=cityRate)continue;
        // Both coordinates stay clear of even the most offset land district.
        int cx=i*160+68+int((seed>>7)%25),cz=j*160+68+int((seed>>14)%25);
        Key k{cx,cz};
        if(abs(cx-x)>120||abs(cz-z)>120||harbors.contains(k)||(abs(cx)<=101&&abs(cz-14)<=69))continue;
        int h=altitude(cx,cz);
        if(h>-14)continue;
        bool open=true;
        for(int dx:{-7,0,7})for(int dz:{-10,0,7})
            if(altitude(cx+dx,cz+dz)>-6||castleLand(cx+dx,cz+dz))open=false;
        if(open)harbors[k]=std::clamp(h+4,-21,-10);
    }
}
void buildHarbor(Key tile,Chunk& c){
    int x0=tile.first*16,z0=tile.second*16;
    for(auto it=harbors.lower_bound({x0-7,-1000000});it!=harbors.end()&&it->first.first<=x0+22;++it){
        auto [k,deck]=*it;
        if(k.second<z0-7||k.second>z0+26)continue;
        // Every wall, lamp and foundation goes through the ordinary voxel
        // pipeline so mining, damage, flooding and reload use the same data.
        for(int x=x0;x<x0+16;++x)for(int z=z0;z<z0+16;++z){
            int dx=x-k.first,dz=z-k.second,a=abs(dx),b=abs(dz);
            bool dock=dz<-7&&dz>=-11&&a<=4;
            if(!dock&&(a>7||b>7||a+b>12))continue;
            int column=(z&15)*16+(x&15);
            auto set=[&](int l,int kind){
                int j=addr(x,deck+l,z);
                c.cells[j]=static_cast<unsigned char>(kind);c.shape[j]=0;c.root.erase(j);
            };
            int bed=c.seabed[column];
            if(bed>deck-2){
                bed=deck-2;
                c.seabed[column]=static_cast<signed char>(bed);
                set(-3,Rock);
            }
            for(int l=-2;l<-deck;++l)set(l,Air);
            bool pier=dock?a==4&&dz%3==0:(a%5==0&&b%4==0)||(a+b>=11&&a==b);
            if(pier)for(int l=bed-deck;l<=-2;++l)set(l,l%4==0?Marker:Metal);
            set(-2,Metal);
            set(-1,a==0&&b==0?Lamp:a==2||b==2?Metal:Pavement);
            if(dock){
                if(a==4){set(-1,Marker);if(dz%2){set(0,Metal);set(1,Lamp);}}
                else if(a==2)set(-1,Lamp);
                continue;
            }
            c.airDeck[column]=static_cast<signed char>(deck);
            c.oxygen=pump(k,deck);
            // An octagonal pressure hall with a two-metre air lock in
            // each wall. The north gate opens on the submarine slip.
            bool rim=a==7||b==7||a+b==12;
            bool gate=(a==7&&b==0)||(b==7&&a==0);
            if(rim){
                bool brace=a+b>=11||a==1||b==1;
                for(int l=0;l<4;++l)
                    set(l,gate&&l<2?Air:gate&&l==2?Lamp:brace?(l==3?Marker:Metal):l==1||l==2?GlassBlock:Metal);
                set(4,brace?Lamp:Metal);
                if(a==6&&b==6){set(5,Metal);set(6,Lamp);}
                continue;
            }
            // Four residential pods with open doorways towards the plaza.
            if(a>=3&&a<=6&&b>=2&&b<=6){
                bool edge=a==3||a==6||b==2||b==6;
                bool door=a==3&&b==4;
                if(edge&&!door){
                    set(0,dx<0?Metal:Pavement);
                    set(1,a==3||b==2?GlassBlock:Metal);
                }
                set(2,door?Lamp:edge?(dz<0?Marker:Metal):GlassBlock);
                if(a==5&&b==4)set(-1,Lamp);
            }
            set(4,(a==0&&b==0)||(a==2&&b==3)?Lamp:(a==2||b==2||a==0||b==0)?Metal:GlassBlock);
            if(!a&&!b){set(5,Marker);set(6,Lamp);}
        }
    }
}
