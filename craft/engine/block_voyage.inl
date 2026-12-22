// Chunk storage and prologue. Both modes use BlockYard for play.
struct Voyage {
    enum {Air,Grass,Soil,Rock,Sand,Wood,Leaves,Ice,Pavement,Metal,Lamp,GlassBlock,Marker,CoalRock,CopperRock,IronRock,GoldRock,DiamondRock,UraniumRock,Oil,Tilled,Types};
    static constexpr const char* labels[]={"","잔디","흙","돌","모래","원목","잎","눈","포장 블록","강철","조명","유리","표지 블록","석탄 원석","구리 원석","철 원석","금 원석","다이아 원석","우라늄 원석","석유","경작지"};
    static constexpr const char* script[]={
        "2046년, 지구.",
        "인류는 수많은 과학적 진보 끝에 우주로 나아갔다.",
        "누군가는 여전히 아이와 놀아 주고,",
        "누군가는 여전히 운동을 하며,",
        "누군가는 여전히 시를 쓰고 있다.",
        "나? 나도 열심히 살아가고 있지.",
        "우주 항해 기술이 많이 발전했어도, 아직 사람이 필요하거든.",
        "아, 이거 봐. 내 소중한 가족이야.\n이번 항해가 끝나면 패밀리 레스토랑에 가기로 했어.",
        "아들이 잘 다녀오라고 준 장난감이야. 하하, 아직 안 만든 블록 세트도 많은데.\n돌아가면 같이 놀아 줘야지.",
        "아, 이번 항해가 얼추 끝나 간다는군. 데이터가 꽤 모였대.",
        "이제 돌아가기만 하…!?",
        "뭐… 뭐야, 이건…?",
        "으아악!"
    };
    static constexpr float unit=2.f, floorY=6.f;
    static constexpr int base=-36, roof=52, side=16;
    struct Cell {
        int x=0,y=0,z=0;
        bool operator==(const Cell&) const=default;
        bool operator<(const Cell& b)const{
            return x!=b.x?x<b.x:y!=b.y?y<b.y:z<b.z;
        }
        V center() const {return V{x+.5f,y+.5f,z+.5f}*unit;}
    };
    static int cell(float t){return int(floorf(t/unit));}
    static Cell gridAt(V p){return {cell(p.x),cell(p.y),cell(p.z)};}
    using Key=std::pair<int,int>;
    static Key key(int x,int z){return {x>>4,z>>4};}
    static int addr(int x,int y,int z){return ((y-base)*side+(z&15))*side+(x&15);}
    struct Tile {V p,size;int type;};
    // The eight unit cubes of a terrain cell, with x as the low bit,
    // z next and y last. Zero in a chunk means a normal full-size cell.
    struct Cut {V center,half;int bits;};
    static int bitAt(V p){
        return 1<<((int(floorf(p.x))&1)+2*(int(floorf(p.z))&1)+4*(int(floorf(p.y))&1));
    }
    template<class F> static void cuts(Cell c,int mask,F fn){
        if(!mask||mask==255){fn(Cut{c.center(),one,255});return;}
        while(mask){
            int n=0;while(!(mask&(1<<n)))++n;
            int bits=1<<n;
            V dim=one;
            auto grow=[&](int stride,float& axis){
                if(!(n&stride)&&(mask&(bits<<stride))==(bits<<stride)){
                    bits|=bits<<stride;axis=2;
                }
            };
            grow(4,dim.y);grow(1,dim.x);grow(2,dim.z);
            V origin=c.center()-one+V{float(n&1),float(n>>2),float(n>>1&1)};
            fn(Cut{origin+dim*.5f,dim*.5f,bits});
            mask&=~bits;
        }
    }
    struct Chunk {
        unsigned char shape[side*side*(roof-base)]{};
        std::map<int,Cell> root;
        unsigned char cells[side*side*(roof-base)]{};
        signed char seabed[256]{},airDeck[256]{};
        Cell oxygen{};
        vector<Tile> tiles,waterTiles,foamTiles;
        vector<Cell> vents,gardens,meadow;
        vector<std::pair<Cell,int>> grotto;
        void bake(int x0,int z0){
            tiles.clear();
            // Merge runs across rows and vertically. Full solid columns keep
            // newly exposed walls visible even when digging at chunk borders.
            for(int z=0;z<side;++z){
                int done[side]{};
                for(int y=base;y<roof;++y)for(int x=0;x<side;){
                    auto read=[&](int a,int b){
                        if(shape[addr(a,b,z)])return 0;
                        int type=int(cells[addr(a,b,z)]);
                        if(!type||b>=0||a==0||a==15||z==0||z==15)return type;
                        int i=addr(a,b,z);
                        if(cells[i-1]&&cells[i+1]&&cells[i+16]&&cells[i-16]&&
                           (b==base||cells[i-256])&&cells[i+256])return 0;
                        return type;
                    };
                    int id=addr(x,y,z);
                    if(shape[id]&&cells[id]){
                        cuts({x0+x,y,z0+z},shape[id],[&](const Cut& p){
                            tiles.push_back({p.center,p.half*2,cells[id]});
                        });
                        ++x;continue;
                    }
                    int type=read(x,y);
                    if(!type||done[x]>y-base){++x;continue;}
                    int h=1,n=1;
                    while(y+h<roof&&read(x,y+h)==type)++h;
                    while(x+n<side&&done[x+n]<=y-base){
                        int m=0;
                        while(m<h&&read(x+n,y+m)==type)++m;
                        if(m!=h || (y+h<roof&&read(x+n,y+h)==type))break;
                        ++n;
                    }
                    for(int j=x;j<x+n;++j)done[j]=y+h-base;
                    tiles.push_back({V{x0+x+n*.5f,y+h*.5f,z0+z+.5f}*unit,V{float(n),float(h),1}*unit,type});
                    x+=n;
                }
            }
        }
    };
    std::map<Key,Chunk> chunks;
    std::map<Key,std::map<int,int>> edits;
    Key center{999999,999999};
    static unsigned hash(int x,int z){
        unsigned h=unsigned(x)*0x9e3779b1u+unsigned(z)*0x632be59bu+2046u;
        h=(h^(h>>16))*0x7feb352du;
        h=(h^(h>>15))*0x846ca68bu;
        return h^(h>>16);
    }
    static float smooth(float x){x=sat(x);return x*x*(3-2*x);}
    static float noise(float x,float z){
        int a=int(floorf(x)),b=int(floorf(z));
        float u=smooth(x-a),v=smooth(z-b);
        auto row=[&](int k){return ((hash(a,k)&65535)*(1-u)+(hash(a+1,k)&65535)*u)/32768.f-1.f;};
        return row(b)*(1-v)+row(b+1)*v;
    }
    static bool campSite(int rx,int rz,unsigned seed){return (!rx&&!rz)||(seed>>9)%4==0;}
    static int geology(int x,int y,int z,int h){
        if(y==base)return Rock;
        int depth=h-y;
        // Rooms interlock with narrow sinuous galleries in each stratum.
        int rx=(x+12)>>5,rz=(z+14)>>5;
        unsigned seed=hash(rx+6,rz-91);
        int dx=x-(rx*32+int(seed%9)),dz=z-(rz*32+int((seed>>4)%7));
        int level=-12-int(seed%12);
        int d=dx*dx+dz*dz;
        // Leave a dry stone shelf beside the oil pool at a miner's camp.
        if(campSite(rx,rz,seed)&&dx>=5&&dx<=8&&abs(dz)<=3){
            if(y==level-4)return Rock;
            if(y>=level-3&&y<=level)return Air;
        }
        if(h>0&&d<43&&abs(y-level)<=3){
            if(y==level-3&&d<26)return Oil;
            return Air;
        }
        if(depth>4&&y>base+2){
            int band=((y+55)/10);
            float axis=7.f*sinf(.18f*x+band*3)+5.f*cosf(.23f*z-x*.057f);
            float lattice=fabsf(remainderf(z+.62f*x+axis,26.f));
            int centerY=band*10-50+int(sinf(.2f*x+.19f*z)*1.9f);
            if(lattice<2.25f&&abs(y-centerY)<2)return Air;
        }
        unsigned v=hash((x>>1)+y/2*217,(z>>1)-y/2*97)%1000;
        if(depth>=20&&y<-22&&v<21)return UraniumRock;
        if(depth>=18&&y<-15&&v>=21&&v<53)return DiamondRock;
        if(depth>=13&&y<-7&&v>=53&&v<98)return GoldRock;
        if(depth>=6&&v>=98&&v<187)return IronRock;
        if(depth>=4&&v>=187&&v<270)return CopperRock;
        if(depth>=3&&v>=270&&v<374)return CoalRock;
        return Rock;
    }
    static bool river(int x,int z){
        return abs(x-31-int(6*sinf(.094f*z)))<=3;
    }
    static bool castleLand(int x,int z){return abs(x)<=25&&abs(z+106)<=23;}
    int revision=0;
#include "block_coast.inl"
    // A chimney is part of the solid seabed. Its plume stops when mined.
    static bool chimney(int x,int z){
        return (x==-38&&z==-2)||hash(x+63,z-81)%83==0;
    }
    static float surfaceAt(int x,int z){
        if(castleLand(x,z))return 0;
        if(river(x,z))return -4+int(hash(x,z)%2);
        float coast=noise(x*.016f+5,z*.016f+10);
        float hill=noise(x*.043f,z*.043f),rough=noise(x*.11f,z*.11f);
        float ridge=smooth((coast-.20f)*1.9f);
        float h=3+hill*2+rough+ridge*(17+8*hill+3*rough)-smooth((-coast-.2f)*2)*10;
        float dist=sqrtf(float(x)*x+float(z)*z);
        // The crash clearing overlooks a western bay and a ridge to the north.
        float local=3+smooth((-z-9.f)/29)*(15+hill*7+rough*2)-smooth((-x-6.f)/16)*10;
        h=local+(h-local)*smooth((dist-34)/38);
        // Keep beaches, shallow bays and river banks on the existing grid.
        // Outside the shelf a winding fault cuts through ridges of basalt.
        h=std::clamp(h,-9.f,32.f);
        if(h>=-2||dist<=26)return h;
        float shelf=smooth((-h-2)/4)*smooth((dist-26)/12);
        float fault=1-smooth(fabsf(noise(x*.036f-17,z*.036f+8))*2.2f);
        float basin=smooth((-coast-.39f)*2.9f);
        float west=smooth((58-dist)/17);
        float relief=9+5*basin+9*fault+3*rough;
        h-=shelf*(relief+(24+2*rough-relief)*west);
        if(h<-19&&chimney(x,z))h+=2+int(hash(z,x)%3);
        return std::max(h,float(base+4));
    }
    static int altitude(int x,int z){
        return int(roundf(surfaceAt(x,z)));
    }
    static bool tree(int x,int z){
        if(castleLand(x,z)||river(x,z))return false;
        if((x==6&&z==-2)||(x==-5&&z==-2))return true;
        if(abs(x)<13&&z<=-3&&z>=-12)return false;
        return (abs(x)>8||abs(z)>10)&&hash(x,z)%47==0;
    }
    std::map<Key,std::map<int,int>> scenery;
    std::map<Cell,Cell> grove;
    std::map<Key,std::map<int,float>> damage;
    void landscape(const World& w){
        for(auto& [name,e]:w.data.at("entities").fields()){
            if(!name.ends_with("_1"))continue;
            string m=e.str("mat");
            int material=m=="wood"?Wood:m=="grass"||m=="forest"||m=="green"?Leaves:
                m=="window"?GlassBlock:m=="mist"||m=="snow"?Ice:m=="mount"?Rock:
                m=="bulb"||m=="light"?Lamp:m=="orange"||m=="yellow"?Marker:Metal;
            for(auto& inst:e.at("instances").items()){
                V p=vec(inst),half=V{inst[6].f(),inst[7].f(),inst[8].f()}*.5f;
                if(half.y<.07f || half.y>17 || half.x>40||half.z>40)continue;
                Cell l=gridAt(p-half+one*.05f),h=gridAt(p+half-one*.05f);
                if(half.x<1)l.x=h.x=cell(p.x);
                if(half.z<1)l.z=h.z=cell(p.z);
                for(int x=l.x;x<=h.x;++x)for(int z=l.z;z<=h.z;++z)
                    for(int y=std::max(material==Leaves?1:0,l.y);y<=std::min(roof-1,h.y);++y){
                        auto& v=scenery[key(x,z)][addr(x,y,z)];
                        if(!v||material!=Leaves){
                            v=material;
                            if(v==Wood||v==Leaves)grove[{x,y,z}]={cell(p.x),0,cell(p.z)};
                        }
                    }
            }
        }
    }
    // Mark the seabed once per chunk. Edits below checked separately so
    // replacing a harvested root never duplicates ingredients.
    enum Blossom{Bramble=1,GoldenCap,Lupine,Spurge,IceBell,Fern};
    int blossom(int x,int z)const{
        if(!planet&&z==5&&x==6)return Bramble;
        if(!planet&&z==4&&x==8)return GoldenCap;
        unsigned h=hash(x+382+planet*31,z-39);
        return h%11?0:1+int((h>>8)%4);
    }
    int wildPlant(Cell c)const{
        if(orbital)return 0;
        if(!active||c.y<0)return 0;
        int kind=block(c);
        if(kind!=Grass&&kind!=Ice&&kind!=Rock&&kind!=Sand)return 0;
        int form=blossom(c.x,c.z);
        if(!form)return 0;
        auto k=key(c.x,c.z);
        auto it=chunks.find(k);
        if(it==chunks.end()||it->second.seabed[(c.z&15)*16+(c.x&15)]!=c.y+1)return 0;
        auto changed=edits.find(k);
        if(changed!=edits.end()&&changed->second.contains(addr(c.x,c.y,c.z)))return 0;
        int mask=maskAt(c);
        if((mask&&!(mask&136))||block({c.x,c.y+1,c.z}))return 0;
        if(kind==Sand)return Spurge;
        if(kind==Ice)return IceBell;
        if(kind==Rock)return form==GoldenCap?GoldenCap:Fern;
        return form==Spurge?Fern:form;
    }
    V plantRoot(Cell c)const{
        int mask=maskAt(c);
        return c.center()+up*((!mask||(mask&128))?1.f:0.f)+V{.25f,0,.25f};
    }
    static int reefType(Cell c){
        unsigned h=hash(c.x+349,c.z-711);
        if(h%9)return 0;
        return c.y<-18&&h%7<4?3:h%5<3?1:2;
    }
    int seaPlant(Cell c)const{
        if(!active||c.y>-4)return 0;
        int style=reefType(c);
        if(!style)return 0;
        auto k=key(c.x,c.z);
        auto chunk=chunks.find(k);
        if(chunk==chunks.end()||chunk->second.seabed[(c.z&15)*16+(c.x&15)]!=c.y+1)return 0;
        int type=block(c);
        if(type!=Sand&&type!=Rock)return 0;
        auto changes=edits.find(k);
        if(changes!=edits.end()&&changes->second.contains(addr(c.x,c.y,c.z)))return 0;
        V root=c.center()+up;
        if(!seaAt(root+up*.3f)||!seaAt(root+up*1.82f))return 0;
        return style;
    }
#include "block_harbors.inl"
#include "block_districts.inl"
#include "block_caverns.inl"
#include "block_minetown.inl"
#include "block_skycity.inl"
#include "block_orbital.inl"
    void generate(Key k){
        auto& c=chunks[k];
        int x0=k.first*side,z0=k.second*side;
        if(orbital)buildOrbital(k,c);
        else generateSurface(k,c,x0,z0);
        finishChunk(k,c,x0,z0);
    }
    void generateSurface(Key k,Chunk& c,int x0,int z0){
        auto set=[&](int x,int y,int z,int type){
            if(key(x,z)==k) c.cells[addr(x,y,z)]=static_cast<unsigned char>(type);
        };
        // Creative uses a single static foundation. Stream only scenery and builds above it.
        if(active)for(int x=x0;x<x0+side;++x)for(int z=z0;z<z0+side;++z){
            int h=altitude(x,z),levels[4]={h*2,h*2,h*2,h*2};
            if(h>=-1&&h<=12&&!tree(x,z)&&!river(x,z)&&!castleLand(x,z)){
                // Four samples at unit pitch. Keep the crash clearing, ore
                // deposits and building foundations on the original grid.
                float center=surfaceAt(x,z);
                float dx=(surfaceAt(x+1,z)-surfaceAt(x-1,z))*.25f;
                float dz=(surfaceAt(x,z+1)-surfaceAt(x,z-1))*.25f;
                int top=-100;
                for(int n=0;n<4;++n){
                    float value=2*center+((n&1)?dx:-dx)+((n&2)?dz:-dz);
                    levels[n]=std::clamp(int(roundf(value)),h*2-2,h*2+2);
                    if(h<=0)levels[n]=std::min(0,levels[n]);
                    top=std::max(top,levels[n]);
                }
                h=int(ceilf(top*.5f));
            }
            c.seabed[(z&15)*16+(x&15)]=static_cast<signed char>(h);
            for(int y=base;y<h;++y){
                int kind=y<h-2?geology(x,y,z,h):h<=1?Sand:y<h-1?(h>13?Rock:Soil):h>16?Ice:h>12?Rock:Grass;
                if(h<=-14&&y>=h-2){
                    unsigned vein=hash(x+53,z+275)%101;
                    if(chimney(x,z)){
                        kind=y==h-1?IronRock:Rock;
                        if(y==h-1)c.vents.push_back({x,y,z});
                    }else if(y==h-1&&h<=-18&&vein<6){
                        kind=h<=-24&&!vein?DiamondRock:vein<=2?GoldRock:CopperRock;
                    }else if(y==h-2||vein>=35)kind=Rock;
                }
                if(y>=h-2&&(kind==Sand||kind==Grass||kind==Soil)){
                    int mask=0;
                    for(int n=0;n<4;++n){
                        if(levels[n]>2*y)mask|=1<<n;
                        if(levels[n]>2*y+1)mask|=16<<n;
                    }
                    if(!mask)continue;
                    if(mask!=255)c.shape[addr(x,y,z)]=static_cast<unsigned char>(mask);
                    if(kind==Grass&&mask!=255&&fabsf(surfaceAt(x+1,z)-surfaceAt(x-1,z))+
                       fabsf(surfaceAt(x,z+1)-surfaceAt(x,z-1))>2.6f)kind=Soil;
                }
                if(planet&&kind==Grass)kind=planet==3?Ice:planet==2?Rock:Sand;
                set(x,y,z,kind);
            }
        }
        if(active)boreCaverns(k,c);
        // Sample neighbouring roots too so canopies cross seams in either load order.
        if(active)for(int x=x0-2;x<x0+side+2;++x)for(int z=z0-2;z<z0+side+2;++z)if(tree(x,z)){
            int h=altitude(x,z);
            if(h<2||h>11)continue;
            auto mouth=cavernCentre(x,z);
            int descent=(z-7)&31;
            if(abs(x-mouth.first)<=1&&descent>=16&&descent<=20&&!protectedCave(x,z)&&
               caveGate(mouth.first,z-descent+20))continue;
            unsigned seed=hash(z,x);
            int style=seed%4,top=h+3+int(seed/11%3)+(style==1?2:0);
            auto grow=[&](int dx,int y,int dz,int kind,int mask=0){
                int i=addr(x+dx,y,z+dz);
                if(key(x+dx,z+dz)!=k||y>=roof)return;
                if(c.cells[i]&&(kind==Leaves||c.cells[i]!=Leaves))return;
                c.cells[i]=static_cast<unsigned char>(kind);
                c.shape[i]=static_cast<unsigned char>(mask);
                c.root[i]={x,h,z};
            };
            for(int y=h;y<=top;++y)
                grow(0,y,0,Wood,y==top&&style!=1?0x55:y>=h+2&&style==1?0x33:0);
            // A broad crown, tiered pine, spreading fork or compact round crown.
            int side=seed&16?1:-1;
            if(style!=1){
                grow(side,top-1,0,Wood,0x03);
                grow(-side,top-1,0,Wood,side>0?0x02:0x01);
                grow(0,top-1,1,Wood,0x33);
                if(style==2)grow(side,top,0,Wood,0x55);
            }
            for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j)for(int l=-3;l<=3;++l){
                int r=abs(i)+abs(j);
                bool leaf=style==0?l>=-1&&l<=2&&r+abs(l)<=3:
                    style==1?l<=2&&r<=(l==-3?2:l==2?0:1):
                    style==2?l>=0&&l<=2&&abs(abs(i)-1)+abs(j)+l<=3:
                    l>=-1&&l<=2&&r+abs(l)<=2;
                if(leaf)grow(i,top+l,j,Leaves);
            }
        }
        if(active){buildCity(k,c);buildHarbor(k,c);buildMineTown(k,c);buildSky(k,c);}
        if(auto initial=scenery.find(k);initial!=scenery.end())
            for(auto [i,t]:initial->second)c.cells[i]=static_cast<unsigned char>(t);
    }
    void finishChunk(Key k,Chunk& c,int x0,int z0){
        auto found=edits.find(k);
        if(!active&&!scenery.contains(k)&&found==edits.end())return;
        if(found!=edits.end())for(auto [i,t]:found->second){
            if(!active&&base+i/256<0)continue;
            c.cells[i]=static_cast<unsigned char>(t&255);
            c.shape[i]=static_cast<unsigned char>(t>>8);
            c.root.erase(i);
        }
        if(active&&!orbital)for(int col=0;col<256;++col){
            Cell root{x0+(col&15),c.seabed[col]-1,z0+(col>>4)};
            if(root.y<=-4&&reefType(root))c.gardens.push_back(root);
            if(root.y>=0&&blossom(root.x,root.z))c.meadow.push_back(root);
        }
        c.bake(x0,z0);
    }
    // The simulation still owns the same 9 x 9 full chunks. Beyond them
    // cache just the visible columns, water and silhouettes, never cave data.
    static constexpr int outerRadius=8;
    static constexpr float horizon=256;
    std::map<Key,vector<Tile>> horizonTiles;
    void buildHorizon(Key k){
        auto& out=horizonTiles[k];
        int x0=k.first*side,z0=k.second*side;
        auto add=[&](V p,V dimensions,int kind){out.push_back({p,dimensions,kind});};
        if(!active){
            auto it=scenery.find(k);
            if(it!=scenery.end()){
                Chunk c;
                for(auto [index,t]:it->second)c.cells[index]=static_cast<unsigned char>(t);
                c.bake(x0,z0);
                out.insert(out.end(),c.tiles.begin(),c.tiles.end());
            }
            return;
        }
        skySilhouette(x0,z0,out);
        int surface[side+2][side+2];
        for(int z=-1;z<=side;++z)for(int x=-1;x<=side;++x)
            surface[z+1][x+1]=std::max(0,altitude(x0+x,z0+z));
        // Merge equal-height ground rectangles, including a skirt deep enough
        // to close cliffs on all four sides. Zero is an ocean surface.
        int depth[side]{};
        for(int z=0;z<side;++z)for(int x=0;x<side;){
            if(depth[x]>z){++x;continue;}
            int h=surface[z+1][x+1],width=1,length=1;
            while(x+width<side&&depth[x+width]<=z&&surface[z+1][x+width+1]==h)++width;
            while(z+length<side){
                int i=0;
                while(i<width&&surface[z+1+length][x+1+i]==h)++i;
                if(i<width)break;
                ++length;
            }
            int bottom=h-1;
            for(int i=0;i<width;++i){
                depth[x+i]=z+length;
                bottom=std::min({bottom,surface[z][x+1+i],surface[z+length+1][x+i+1]});
            }
            for(int i=0;i<length;++i)
                bottom=std::min({bottom,surface[z+i+1][x],surface[z+i+1][x+width+1]});
            int type=h==0?Air:h<=1?Sand:h>16?Ice:h>12?Rock:Grass;
            if(type==Grass&&planet)type=planet==3?Ice:planet==2?Rock:Sand;
            add({float(2*(x0+x)+width),h==0?-.1f:float(h+bottom),float(2*(z0+z)+length)},
                {float(2*width),h==0?.18f:float((h-bottom)*2),float(length*2)},type);
            x+=width;
        }
        for(int z=z0;z<z0+side;++z)for(int x=x0;x<x0+side;++x){
            int h=surface[z-z0+1][x-x0+1];
            if(h<2||h>11||!tree(x,z))continue;
            int top=h+3+int(hash(z,x)%3);
            add({x*2.f+1,float(h+top),z*2.f+1},{2,2.f*(top-h),2},Wood);
            add({x*2.f+1,2.f*top+1,z*2.f+1},{8,6,8},Leaves);
            add({x*2.f+1,2.f*top+5,z*2.f+1},{4,2,4},Leaves);
        }
    }
    void streamHorizon(Key k){
        auto needed=[&](Key key){
            int dx=abs(key.first-k.first),dz=abs(key.second-k.second);
            return (dx>4||dz>4)&&dx*dx+dz*dz<=(outerRadius+1)*(outerRadius+1);
        };
        std::erase_if(horizonTiles,[&](const auto& pair){return !needed(pair.first);});
        for(int i=-outerRadius;i<=outerRadius;++i)for(int j=-outerRadius;j<=outerRadius;++j){
            Key next{k.first+i,k.second+j};
            if(needed(next)&&!horizonTiles.contains(next))buildHorizon(next);
        }
    }
    bool hosted=false;
    std::set<Key> windows;
    // Server terrain is shared across all viewers. Keep a physics halo even
    // when two players travel in opposite directions. No horizon meshes here.
    void streamParty(const std::set<Key>& focus){
        if(windows==focus)return;
        windows=focus;
        std::set<Key> needed;
        if(orbital){
            // The west ring and east freighter are farther apart than the
            // planet streaming radius. Keep the full 7 x 6 deck in physics.
            // Outside it only retain nearby space and visible construction.
            for(int x=-3;x<=3;++x)for(int z=-3;z<=2;++z)needed.emplace(x,z);
            for(auto [x,z]:focus)
                for(int i=-4;i<=4;++i)for(int j=-4;j<=4;++j){
                    Key k{x+i,z+j};
                    if((abs(i)<=1&&abs(j)<=1)||edits.contains(k))needed.insert(k);
                }
        }else for(auto [x,z]:focus){
            survey({x,z});
            for(int i=-3;i<=3;++i)for(int j=-3;j<=3;++j)needed.emplace(x+i,z+j);
        }
        std::erase_if(chunks,[&](auto& pair){return !needed.contains(pair.first);});
        for(auto k:needed)if(!chunks.contains(k))generate(k);
        ++revision;coastDirty=true;
        refreshCoast();
    }
    void stream(){
        auto k=key(cell(pos.x),cell(pos.z));
        if(hosted){center=k;return;}
        if(k==center)return;
        if(orbital){center=k;streamParty({k});return;}
        survey(k);
        center=k;++revision;coastDirty=true;streamHorizon(k);
        std::erase_if(chunks,[&](auto& pair){
            return abs(pair.first.first-k.first)>4||abs(pair.first.second-k.second)>4;
        });
        for(int a=-4;a<=4;++a)for(int b=-4;b<=4;++b){
            Key next{k.first+a,k.second+b};
            if(!chunks.contains(next))generate(next);
        }
        refreshCoast();
    }
    int block(Cell c)const{
        if(!active&&c.y<0)return Air;
        if(c.y<base)return Rock;
        if(c.y>=roof)return Air;
        auto it=chunks.find(key(c.x,c.z));
        return it==chunks.end()?0:it->second.cells[addr(c.x,c.y,c.z)];
    }
    int maskAt(Cell c)const{
        if(c.y<base||c.y>=roof)return 0;
        auto it=chunks.find(key(c.x,c.z));
        return it==chunks.end()?0:it->second.shape[addr(c.x,c.y,c.z)];
    }
    Cut pieceAt(Cell c,V point)const{
        Cut part{c.center(),one,255};
        int bit=bitAt(point);
        cuts(c,maskAt(c),[&](Cut p){if(part.bits==255||(p.bits&bit))part=p;});
        return part;
    }
    void change(Cell c,int t,int mask=0,bool bake=true){
        if(!active&&c.y<0)return;
        auto k=key(c.x,c.z);
        auto& chunk=chunks.at(k);
        int i=addr(c.x,c.y,c.z);
        if(c.y<0)coastDirty=true;
        ++revision;edits[k][i]=t|(mask<<8);
        chunk.root.erase(i);
        chunk.shape[i]=static_cast<unsigned char>(mask);
        if(damage.contains(k))damage[k].erase(i);
        chunk.cells[i]=static_cast<unsigned char>(t);
        if(bake)chunk.bake(k.first*side,k.second*side);
    }
    bool active=false,started=false,first=false,bag=false,heldJump=false,grounded=true;
    int panel=0,clock=0,slot=1,counts[Types]{},dig=0,aimType=0,limit=0,oldFrame=0;
    int chips=0,chipType=0,toast=0;
    string notice;
    V pos{.75f,floorY,4.25f},oldLook{},look{-16,0,0},chipPos{};
    float speedY=0,stride=0,walking=0;
    Cell aim,place;
    Cut aimPiece{};
    float t()const{return clock/60.f;}
    bool playing()const{return panel==14;}
    bool swimming()const{return pos.y<-1.55f;}
#include "block_landing.inl"
    V ship()const{
        float a=playing()?6.f:std::max(0.f,t()-1);
        if(a<2.5f)return {-22+a*6,38-4.78f*a*a,-14+a*2};
        float b=std::min(a-2.5f,2.f);
        float bounce=b<1?3.8f*4*b*(1-b):b<1.6f?1.1f*(b-1)*(1.6f-b)/.09f:.12f*sinf((b-1.6f)*7.854f);
        return {-7+12*b-3*b*b,8.125f+bounce,-9.f+.5f*b};
    }
    static bool wreckHull(V p,float radius=0){
        V d=absv(p-V{5,8.125f,-8});
        return d.x<4.1f+radius&&d.y<2.15f+radius&&d.z<1.85f+radius;
    }
    float patrol=0;
    Camera camera(const World& w)const{
        Camera c;
        c.farPlane=175;
        if(panel<13)return c;
        auto aimAt=[&](V from,V at){
            c.eye=from;c.forward=(at-from).unit();
            c.horizontal=cross(c.forward,up).unit();c.vertical=cross(c.horizontal,c.forward);
        };
        if(cover){
            const V hub=plaza({68,14});
            float a=patrol+.62f;
            aimAt(hub+V{66.f*sinf(a),62.f+4.f*cosf(2*a),64.f*cosf(a)},
                  hub+V{5.f*cosf(a),13.f,5.f*sinf(a)});
            c.fov=55;
            return c;
        }
        if(panel==13&&t()<5.8f){
            V centerShip=ship();
            float pan=smooth((t()-1.6f)*.63f);
            V from=mix(V{1,14,21},V{7,10,13},pan);
            float hit=std::max(0.f,1-fabsf(t()-3.54f)*1.8f);
            from.y+=hit*.33f*sinf(t()*80);
            aimAt(from,centerShip+up*(1-pan)*-3.f);
            return c;
        }
        landingCamera(c);
        return c;
    }
    void hud(World& w)const{
        auto& s=w.state;
        s["voyage"]=active;
        if(!active)return;
        s["titleScreen"]=cover;s["chapter"]=panel;s["line"]=caption();s["storyClock"]=clock;
        s["aimSensitivity"]=1.f;

        s["mining"]=limit?float(dig)/limit:0.f;
        s["targetVoxel"]=labels[aimType];s["pickup"]=toast?notice:"";
        s["region"]=swimming()?"바다":pos.y>17?"산악":pos.y<2?"해변":"평원";
        s["regionX"]=center.first;s["regionZ"]=center.second;
        for(int i=1;i<Types;++i)s["inv"+std::to_string(i)]=counts[i];
    }
    void update(World& w,const Input& in){
        auto has=[&](const string& b){return std::find(in.buttons.begin(),in.buttons.end(),b)!=in.buttons.end();};
        ++clock;
        if(!playing()){
            w.pitch=look.x;w.yaw=look.y;
            bool next=has("LMB")||(in.jump&&!heldJump)||in.use;
            heldJump=in.jump;
            if(has("K")||has("Skip")){panel=14;clock=0;}
            else if(panel<13){
                if(next||clock>=(panel==8?440:panel==7?345:panel>=10?142:244)){
                    ++panel;clock=0;
                    if(panel==10||panel==12)note(w,"","blast");
                }
            }else{
                if(clock==62||clock==210||clock==270)note(w,"","blast");
                if(clock==306)note(w,"","crack");
                if(clock>=landingFrames){panel=14;clock=0;}
            }
            if(panel>=13)stream();
            return;
        }
    }
    J save()const{
        if(!started&&edits.empty()&&damage.empty())return J{};
        J delta=A{},bagItems=A{};
        for(auto& [k,values]:edits)for(auto [i,t]:values)delta.push(A{k.first,k.second,i,t});
        for(int n:counts)bagItems.push(n);
        J wear=A{};
        for(auto& [k,values]:damage)for(auto [i,d]:values)wear.push(A{k.first,k.second,i,d});
        return J{{"planet",planet},{"orbital",orbital},{"caveKeep",caveSave()},{"mineKeep",mineSave()},{"skyAxis",skyAxis},{"districts",citySave()},{"rate",cityRate},{"base",base},{"wear",wear},{"active",active},{"cover",cover},{"panel",panel},{"clock",clock},{"at",pos.json()},{"speed",speedY},
            {"first",first},{"oldFrame",oldFrame},{"look",look.json()},{"oldLook",oldLook.json()},
            {"slot",slot},{"items",bagItems},{"edits",delta}};
    }
    void restore(const J& s,Voyage* previous=nullptr){
        if(!s.object())return;
        planet=std::clamp(s.integer("planet"),0,3);orbital=s.yes("orbital");
        // Previously rolled districts stay intact, even on legacy low-rate saves.
        for(auto& row:s.at("districts").items())if(row.size()==3&&fabs(row[0].real())<300000&&fabs(row[1].real())<300000)
            districts[{int(row[0].real()),int(row[1].real())}]=row[2].real()>0;
        started=true;active=s.yes("active");cover=s.yes("cover");first=s.yes("first");
        panel=std::clamp(s.integer("panel"),0,14);clock=std::max(0,s.integer("clock"));
        slot=std::clamp(s.integer("slot"),1,7);
        pos=vec(s.at("at"),pos);speedY=s.num("speed");
        require(pos.sq()<1.e12f&&fabsf(speedY)<100,"Invalid explorer position");
        look=vec(s.at("look"),look);oldLook=vec(s.at("oldLook"));oldFrame=s.integer("oldFrame");
        for(int i=1;i<Types;++i)counts[i]=std::max(0,int(s.at("items")[i].real()));
        for(auto& d:s.at("edits").items()){
            int i=int(d[2].real())+(s.integer("base",-12)-base)*256,t=int(d[3].real());
            require(i>=0&&i<side*side*(roof-base)&&t>=0&&t<65536&&(t&255)<Types,"Invalid terrain edit");
            edits[{int(d[0].real()),int(d[1].real())}][i]=t;
        }
        for(auto& d:s.at("wear").items()){
            int i=int(d[2].real())+(s.integer("base",-12)-base)*256;
            if(i>=0&&i<side*side*(roof-base))damage[{int(d[0].real()),int(d[1].real())}][i]=sat(d[3].f());
        }
        if(orbital)skyAxis=0;else if(active){restoreMineSites(s);chooseSky(s);}
        if(s.has("caveKeep")){
            for(auto& d:s.at("caveKeep").items())if(d.size()==2&&fabs(d[0].real())<300000&&fabs(d[1].real())<300000)
                caveKeep.emplace(int(d[0].real()),int(d[1].real()));
        }else if(active){
            auto shelter=[&](const auto& values){
                for(auto& [k,columns]:values)for(auto& [n,t]:columns)
                    if(abs(k.first)<70000&&abs(k.second)<70000)
                        preserveColumn(k.first*16+(n&15),k.second*16+((n>>4)&15),1);
            };
            shelter(edits);shelter(damage);
        }
        // A remote view changes twenty times per second. Keep baked chunks
        // and the horizon and rebuild only chunks edited since the last view.
        if(previous&&active&&previous->active&&previous->zone()==zone()&&previous->caveKeep==caveKeep&&previous->skyAxis==skyAxis&&previous->mineKeep==mineKeep&&!previous->chunks.empty()){
            chunks=std::move(previous->chunks);
            harbors=std::move(previous->harbors);
            mineTowns=std::move(previous->mineTowns);
            horizonTiles=std::move(previous->horizonTiles);
            flooded=std::move(previous->flooded);
            grove=std::move(previous->grove);
            center=previous->center;revision=previous->revision;coastDirty=previous->coastDirty;
            if(edits!=previous->edits){
                for(auto& [k,c]:chunks){
                    auto old=previous->edits.find(k),next=edits.find(k);
                    if((old==previous->edits.end())!=(next==edits.end())||
                       (next!=edits.end()&&old->second!=next->second)){
                        c=Chunk{};generate(k);++revision;coastDirty=true;
                    }
                }
            }
        }
        if(active&&panel>=13)stream();
    }
};
Voyage voyage;
