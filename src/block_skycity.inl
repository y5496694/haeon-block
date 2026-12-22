// The high district gets a separate layer. Preserve the seabed, cave maps,
// natural tree roots and water underneath the deck.
static constexpr int skyDeck=39;
int skyAxis=-1;
Key hub()const{return planet?Key{0,0}:Key{68,14};}
Key skyKey()const{auto k=hub();k.second+=skyAxis*71;return k;}
V highPlaza()const{return harborPoint(skyKey(),skyDeck);}
V skyPort(bool high)const{
    return high?highPlaza()-V{0,0,36.f*skyAxis}:plaza(hub())+V{0,0,40.f*skyAxis};
}
string skyName()const{return skyName(planet);}
static string skyName(int planet){
    static constexpr const char* names[]={"바람누리","붉은날개","별바람","눈보라항"};
    return names[planet];
}
bool overSkyDeck(V p,float margin=0)const{
    V d=absv(p-highPlaza());
    return skyAxis&&d.x<57.f+margin&&d.z<57.f+margin&&p.y>=skyDeck*2-2-margin&&p.y<112+margin;
}
static bool skyFoot(int a,int b){
    return std::max(a,b)<=28&&a+b<=54;
}
// Pick the other side of the hub when upgrading a world with a high build.
// Never silently replace an existing craft, platform or mining operation.
unsigned skyObstructed=0;
void retainSky(V p,int body,float radius){
    if(p.y+radius<66||p.y-radius>108)return;
    V delta=p-(body?V{1,6,1}:V{137,6,29});
    if(fabsf(delta.x)>70+radius)return;
    if(fabsf(delta.z+142)<70+radius)skyObstructed|=1;
    if(fabsf(delta.z-142)<70+radius)skyObstructed|=2;
}
void preserveSkyParts(const J& yard){
    auto& v=yard.at("voyage");
    if(v.has("skyAxis")||!yard.at("playKit").yes("survival"))return;
    for(auto& item:yard.at("parts").items())
        retainSky(vec(item.at("at")),v.integer("planet"),9.f);
}
void chooseSky(const J& s){
    if(s.has("skyAxis")){
        skyAxis=std::clamp(s.integer("skyAxis"),-1,1);return;
    }
    auto protect=[&](auto& columns){
        for(auto& [k,col]:columns)if(abs(k.first)<32&&abs(k.second)<32)
            for(auto& [id,val]:col){
                Cell c{k.first*16+(id&15),base+id/256,k.second*16+((id>>4)&15)};
                retainSky(c.center(),planet,2);
            }
    };
    protect(edits);protect(damage);
    skyAxis=planet?1:-1;
    if(skyObstructed&(skyAxis<0?1:2))skyAxis=-skyAxis;
    if(skyObstructed==3)skyAxis=0;
}
static bool skyHangar(int a,int b){
    int lane=std::min(a,b);
    return std::max(a,b)==28&&(lane==6||lane==18);
}
static int towerHeight(int x,int z,int body){
    return 6+int(hash(x+body*57,z-426)%3)*3;
}
void buildSky(Key tile,Chunk& c){
    auto k=skyKey();
    int x0=tile.first*16,z0=tile.second*16;
    if(!skyAxis||abs(x0+8-k.first)>38||abs(z0+8-k.second)>38)return;
    for(int x=x0;x<x0+16;++x)for(int z=z0;z<z0+16;++z){
        int dx=x-k.first,dz=z-k.second,a=abs(dx),b=abs(dz),d=std::max(a,b),lane=std::min(a,b);
        if(!skyFoot(a,b))continue;
        auto set=[&](int y,int kind,int mask=0){
            int id=addr(x,skyDeck+y,z);
            c.cells[id]=static_cast<unsigned char>(kind);
            c.shape[id]=static_cast<unsigned char>(mask);
            c.root.erase(id);
        };
        // Ribbed underside, load beams and hinged mounts for the sixteen
        // twin-rotor lift units. The upper ring road stays six metres wide.
        set(-2,Metal);
        if((lane==6||lane==18||d==27||a==b)&&d>3)set(-3,(a+b)%6?Pavement:Lamp);
        if(skyHangar(a,b)){set(-3,Lamp);set(-2,Marker);}
        int paving=Pavement;
        if(d>=23&&d<=26)paving=lane<=1?Marker:d==26||d==23?Pavement:Metal;
        else if(lane<=2)paving=lane==2?Marker:Metal;
        if(d==28||a+b==54){
            paving=Marker;
            set(0,(a+b)%5?GlassBlock:Metal);
            if((a+b)%5==0)set(1,Lamp);
        }
        if(d<=5)paving=d==5?Metal:d==4?Lamp:d==3?Marker:Pavement;
        if((a<=4&&abs(dz+18*skyAxis)<=4)||(a<=4&&abs(dz-18*skyAxis)<=4))
            paving=a==4||abs(b-18)==4?Lamp:Metal;
        set(-1,paving);
        if(d>=23)continue;
        if(lane<5){
            if(lane==4&&(d==6||d==11||d==22)){
                set(0,Metal);set(1,Metal);set(2,Lamp);
            }
            if(d>6&&d<14&&!lane&&d%3==0)set(-1,Lamp);
            continue;
        }
        int i=a>13?18:8,j=b>13?18:8,u=a-i,v=b-j;
        int border=std::max(abs(u),abs(v));
        if(border>3)continue;
        // The inner market canopies are open on four sides. Gardens occupy
        // the opposite pair, with a glass lookout strip above the valley.
        if(i==8&&j==8){
            if(dz<0){
                if(abs(u)==3&&abs(v)==3){set(0,Metal);set(1,Marker);set(2,Metal);}
                set(3,border==3?Marker:u%2?GlassBlock:Ice);
                if(u==0)set(4,Lamp);
            }else{
                if(!u){set(-1,GlassBlock);set(-2,GlassBlock);}
                else set(-1,Grass);
                if(abs(u)==2&&abs(v)==2){
                    set(0,Wood);set(1,Wood);set(2,Leaves);set(3,Leaves);
                    set(4,Lamp);
                }else if((abs(u)==2&&abs(v)%2)||(abs(v)==2&&abs(u)%2))set(2,Leaves);
            }
            continue;
        }
        int cx=k.first+(dx<0?-i:i),cz=k.second+(dz<0?-j:j);
        int top=towerHeight(cx,cz,planet);
        int trim=(((i+j)/10+(dx<0)+(dz<0)+planet)&1)?Ice:Marker;
        // A six-step spiral opens only the tread cells on each floor.
        // Half-height cells let the character climb without jumping.
        if(border==3){
            bool pier=abs(u)==3&&abs(v)==3;
            for(int h=0;h<top;++h){
                if(h<2&&v==-3&&abs(u)<=1)continue;
                int wall=pier?Metal:h%3==2?trim:GlassBlock;
                if(h%3==1&&u==3&&v==0)wall=Lamp;
                set(h,wall);
            }
        }else{
            int edge=u==2?v+2:v==2?6-u:u==-2?10-v:v==-2?14+u:-1;
            for(int h=0;h+3<top;h+=3){
                int step=edge<0?16:(edge-2*h+32)%16;
                if(step>=6){set(h+2,Metal);continue;}
                int rise=step+1;
                for(int n=0;n<rise/2;++n)set(h+n,Pavement);
                if(rise%2)set(h+rise/2,Pavement,15);
            }
        }
        set(top,border==3?trim:Metal);
        if(top<12&&border<=1)set(top+1,border?GlassBlock:Lamp);
    }
}
// Only coarse silhouettes are needed beyond the physics window. Clip every
// roof to its own chunk to avoid drawing across a neighbouring live block.
void skySilhouette(int x0,int z0,vector<Tile>& out)const{
    Key k=skyKey();
    int dx=x0-k.first,dz=z0-k.second;
    if(!skyAxis||abs(dx+8)>36||abs(dz+8)>36)return;
    auto add=[&](int x,int z,int r,int from,int to,int type){
        int l=std::max(dx,x-r),a=std::max(dz,z-r);
        int h=std::min(dx+16,x+r+1),b=std::min(dz+16,z+r+1);
        if(l>=h||a>=b)return;
        V at=highPlaza()+V{float(l+h-1),float(from+to),float(a+b-1)};
        out.push_back({at,V{float(h-l),float(to-from),float(b-a)}*2,type});
    };
    add(0,0,28,-2,0,Metal);
    for(int x:{-18,-8,8,18})for(int z:{-18,-8,8,18}){
        bool inner=abs(x)==8&&abs(z)==8;
        int height=inner?3:towerHeight(k.first+x,k.second+z,planet);
        add(x,z,3,0,height,inner&&z>0?Leaves:Metal);
        add(x,z,3,height,height+1,inner?Marker:Pavement);
    }
}
