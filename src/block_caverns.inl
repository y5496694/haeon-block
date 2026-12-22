// Underground galleries use one column description for generation and for
// extractors queried after their home chunk has left the simulation window.
static constexpr int galleryY=-17,abyssY=-29;
enum CaveStyle {PrismHall,SporeHall,DripHall,RedVault};
static Key cavernCentre(int x,int z){return {((x-11+16)>>5)*32+11,((z+7+16)>>5)*32-7};}
int cavernStyle(Key centre)const{
    return (((centre.first-11)/32)+2*((centre.second+7)/32)+planet)&3;
}
static const char* galleryName(int style){
    static constexpr const char* names[]={"청빛 수정굴","황금버섯 숲","종유석 회랑","붉은 협곡"};
    return names[style];
}
// Remember the previous terrain beneath legacy construction and old digs.
// A 4 x 4 group of columns is stored just once even for a multi-storey base.
std::set<Key> caveKeep;
void preserveColumn(int x,int z,int r){
    for(int i=(x-r)>>2;i<=(x+r)>>2;i++)for(int j=(z-r)>>2;j<=(z+r)>>2;j++)
        caveKeep.insert({i,j});
}
void preserveSites(const J& yard){
    if(!yard.at("playKit").yes("survival")||yard.at("voyage").has("caveKeep"))return;
    for(auto& p:yard.at("parts").items()){
        V at=vec(p.at("at"));
        if(at.sq()>1.e12f)continue;
        preserveColumn(cell(at.x),cell(at.z),3);
        V vein=vec(p.at("vein"));
        if(vein.sq()>0&&vein.sq()<1.e12f)preserveColumn(cell(vein.x),cell(vein.z),1);
    }
}
J caveSave()const{
    J a=A{};
    for(auto [x,z]:caveKeep)a.push(A{x,z});
    return a;
}
bool protectedCave(int x,int z)const{
    return !caveKeep.empty()&&caveKeep.contains({x>>2,z>>2});
}
static bool caveGate(int x,int z){
    // The first gate points down to the dry shelf of the original oil camp.
    if(x==11&&z==27)return true;
    if(hash(x+14,z-72)%3||castleLand(x,z)||river(x,z))return false;
    int h=altitude(x,z);
    return h>=2&&h<=4&&altitude(x,z-4)>1&&altitude(x,z-10)>1;
}
struct CaveColumn {
    bool active=false,shaft=false;
    int level=0,roofY=0,lower=0,lowerRoof=0,style=0,rock=Rock,deepRock=Rock;
    int step=0,axis=0,oil=0,root=0,form=0;
    bool beacon=false;
    int terrain(int y,int type)const{
        if(!active||type==Oil)return type;
        // Stairs expose one metre at a time. No ore cell has a partial face.
        if(axis&&y==step-1)return beacon?Lamp:Rock;
        if(axis&&y>=step&&y<step+4)return Air;
        if(oil&&y>=oil-4&&y<=oil+3)return type;
        if(shaft&&y>=abyssY&&y<galleryY+2)return Air;
        if(lower){
            if(y==lower-1)return deepRock==Rock&&type>=CoalRock?type:deepRock;
            if(y>=lower&&y<lowerRoof)return Air;
        }
        if(level){
            if(y==level-1)return rock==Rock&&type>=CoalRock?type:rock;
            if(y>=level&&y<roofY)return Air;
            if(y==roofY&&type==Air)return Rock;
        }
        return type;
    }
    int mask(int y)const{return axis&&y==step-1?(axis==1?207:95):0;}
};
CaveColumn cavern(int x,int z,int h)const{
    CaveColumn c;
    // A river crosses the eastern stairs. Keep the river bed and two
    // additional solid layers, and route the lower tunnel underneath.
    bool underRiver=h<=0&&river(x,z);
    if((h<1&&!underRiver)||castleLand(x,z)||protectedCave(x,z))return c;
    Key centre=cavernCentre(x,z);
    int a=x-centre.first,b=z-centre.second;
    unsigned n=hash(x+317,z-152);
    c.style=cavernStyle(centre);
    int g=(z-7)&31;
    if(!underRiver&&abs(a)<=1&&g>=1&&g<=20&&caveGate(centre.first,z-g+20)){
        c.axis=1;c.step=galleryY+g;
        c.beacon=a!=0&&g%5==0;
    }
    int slope=a-2;
    if(slope>=1&&slope<=12&&abs(b+4)<=1){
        c.axis=2;c.step=galleryY-slope+1;
        c.beacon=b==-5&&slope%4==1;
    }
    int rx=(x+12)>>5,rz=(z+14)>>5;
    unsigned camp=hash(rx+6,rz-91);
    int dx=x-(rx*32+int(camp%9)),dz=z-(rz*32+int((camp>>4)%7));
    if(dx*dx+dz*dz<43||(campSite(rx,rz,camp)&&dx>=5&&dx<=8&&abs(dz)<=3))
        c.oil=-12-int(camp%12);
    int width=8+int(hash(centre.first+29,centre.second)%4);
    int depth=6+int(hash(centre.first,centre.second+12)%4);
    int q=(a*a*100)/(width*width)+(b*b*100)/(depth*depth);
    // Vary the roof, carve side niches and leave freestanding supports.
    bool gallery=abs(a)<=1||abs(b)<=1;
    bool hall=q<98+int(n%28);
    bool column=!gallery&&abs(a)>=3&&abs(b)>=2&&n%21==0;
    if((gallery||hall)&&!column){
        c.level=galleryY;
        int tall=hall?4+std::max(0,102-q)/23+int(n%3):3+int(n%2);
        if(!gallery&&c.style==DripHall){
            c.level+=int(n%3);
            tall=std::max(3,tall-int((n>>8)%4));
        }
        if(!gallery&&c.style==RedVault&&abs(a)>3)tall+=3;
        c.roofY=std::min(underRiver?h-3:-4,c.level+tall);
        if(!gallery&&n%7==1)c.rock=c.style==PrismHall?CopperRock:c.style==SporeHall?CoalRock:
            c.style==DripHall?IronRock:GoldRock;
        if(!gallery&&n%31==5&&c.style==PrismHall)c.rock=DiamondRock;
        if(!gallery&&!c.axis&&!c.oil&&n%5==2){c.root=c.level-1;c.form=c.style+1;}
        if(gallery&&(a==1||b==-1)&&n%9==0&&!c.oil)c.rock=Lamp;
    }
    // A second network passes under the first. Stairs in the north-east
    // corner meet it at a different height from the vertical sinkhole.
    int deepX=((x-centre.first-14+16)&31)-16,deepZ=b+4;
    int r=deepX*deepX+deepZ*deepZ;
    if(abs(deepZ)<=1||abs(deepX)<=1||r<40+int(n%19)){
        c.lower=abyssY;c.lowerRoof=abyssY+(r<50?5+int(n%4):3);
        if(n%29==1)c.deepRock=UraniumRock;
        else if(n%19==0)c.deepRock=DiamondRock;
        if(n%12==0&&!c.axis&&!c.oil){c.root=abyssY-1;c.form=4;}
        if(abs(deepX)==1&&n%10==0)c.deepRock=Lamp;
    }
    int edge=(a+5)*(a+5)+(b+4)*(b+4);
    c.shaft=edge<4&&!c.oil;
    if(c.shaft){
        c.lower=abyssY;c.lowerRoof=galleryY+2;
        c.level=galleryY;c.roofY=galleryY+4;
        c.form=0;
    }
    if(edge>=4&&edge<=6&&c.level&&!c.oil)c.rock=Lamp;
    c.active=c.level||c.lower||c.axis;
    return c;
}
void boreCaverns(Key k,Chunk& chunk){
    for(int i=0;i<256;++i){
        int x=k.first*16+(i&15),z=k.second*16+(i>>4),h=chunk.seabed[i];
        auto profile=cavern(x,z,h);
        if(!profile.active)continue;
        int high=std::max(profile.roofY,profile.axis?profile.step+3:galleryY);
        if(!profile.level)high=profile.axis?profile.step+3:profile.lowerRoof;
        int low=profile.lower?abyssY-1:galleryY-1;
        if(profile.axis)low=std::min(low,profile.step-1);
        for(int y=low;y<=high&&y<h;++y){
            int n=addr(x,y,z);
            int t=profile.terrain(y,chunk.cells[n]);
            if(!t||t!=chunk.cells[n]||profile.mask(y)){
                chunk.cells[n]=static_cast<unsigned char>(t);
                chunk.shape[n]=static_cast<unsigned char>(t==Oil?0:profile.mask(y));
            }
        }
        if(profile.form)chunk.grotto.push_back({{x,profile.root,z},profile.form});
    }
}
bool caveGrowth(Cell root)const{
    if(root.y>galleryY||root.y<abyssY-1||!block(root)||block({root.x,root.y+1,root.z}))return false;
    auto it=edits.find(key(root.x,root.z));
    return it==edits.end()||!it->second.contains(addr(root.x,root.y,root.z));
}
