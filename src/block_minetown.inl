// Lantern towns are cut into the dry stratum between the river and the
// lower galleries. Their west gates always meet a north-south mine passage.
std::set<Key> mineTowns,mineKeep;
static Key mineCentre(int x,int z){
    return {int(floorf((x-25+80)/160.f))*160+25,int(floorf((z+21+80)/160.f))*160-21};
}
static V minePoint(Key k){return harborPoint(k,galleryY);}
static bool mineFootprint(int a,int b){
    return (abs(a)<=9&&abs(b)<=8)||(a>=-14&&a<-9&&abs(b)<=1);
}
static bool mineRoom(Key k,V p,float extra=0){
    V d=absv(p-minePoint(k));
    return d.x<=18.f+extra&&d.z<=16.f+extra&&p.y>=galleryY*2-2&&p.y<galleryY*2+14;
}
bool atMine(V p)const{
    Key k=mineCentre(cell(p.x),cell(p.z));
    return mineTowns.contains(k)&&mineRoom(k,p);
}
// Older underground builds retain their surrounding rock, including ore
// feeding a drill in another chunk. Persist the exclusions, not the cache.
void retainMine(int x,int y,int z,int margin=0){
    if(y<galleryY-2-margin||y>galleryY+9+margin)return;
    Key k=mineCentre(x,z);
    int a=x-k.first,b=abs(z-k.second);
    if((abs(a)<=9+margin&&b<=8+margin)||(a>=-14-margin&&a<-9&&b<=1+margin))
        mineKeep.insert(k);
}
void preserveMineParts(const J& yard){
    if(!yard.at("playKit").yes("survival")||yard.at("voyage").has("mineKeep"))return;
    for(auto& p:yard.at("parts").items())for(auto key:{"at","vein"}){
        V pos=vec(p.at(key));
        if(pos.sq()>0&&pos.sq()<1.e12f)retainMine(cell(pos.x),cell(pos.y),cell(pos.z),4);
    }
}
void restoreMineSites(const J& s){
    if(s.has("mineKeep")){
        for(auto& d:s.at("mineKeep").items())if(d.size()==2&&fabs(d[0].real())<600000&&fabs(d[1].real())<600000)
            mineKeep.emplace(int(d[0].real()),int(d[1].real()));
    }else{
        auto retain=[&](const auto& rows){
            for(auto& [k,column]:rows)if(abs(k.first)<70000&&abs(k.second)<70000)
                for(auto& [n,t]:column)retainMine(k.first*16+(n&15),base+n/256,k.second*16+((n>>4)&15),1);
        };
        retain(edits);retain(damage);
    }
}
J mineSave()const{
    J list=A{};
    for(auto [x,z]:mineKeep)list.push(A{x,z});
    return list;
}
bool mineSite(Key k)const{
    if(mineKeep.contains(k))return false;
    if((planet||k!=Key{25,-21})&&hash(k.first+113*planet,k.second-603)%100>=cityRate)return false;
    for(int a=-14;a<=9;a++)for(int b=-8;b<=8;b++){
        if(!mineFootprint(a,b))continue;
        int x=k.first+a,z=k.second+b;
        if(castleLand(x,z)||altitude(x,z)<-5)return false;
        int rx=(x+12)>>5,rz=(z+14)>>5;
        unsigned seed=hash(rx+6,rz-91);
        int dx=x-rx*32-int(seed%9),dz=z-rz*32-int((seed>>4)%7);
        if(dx*dx+dz*dz<26||(campSite(rx,rz,seed)&&dx>=5&&dx<=8&&abs(dz)<=3))return false;
    }
    return true;
}
void surveyMines(int x,int z){
    Key near=mineCentre(x,z);
    for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j){
        Key k{near.first+i*160,near.second+j*160};
        if(abs(k.first-x)>105||abs(k.second-z)>105||mineTowns.contains(k))continue;
        if(mineSite(k))mineTowns.insert(k);
    }
}
void buildMineTown(Key tile,Chunk& chunk){
    int x0=tile.first*16,z0=tile.second*16;
    Key k=mineCentre(x0+8,z0+8);
    if(!mineTowns.contains(k)||abs(k.first-x0-8)>22||abs(k.second-z0-8)>16)return;
    int ox=k.first,oz=k.second;
    for(int x=x0;x<x0+16;++x)for(int z=z0;z<z0+16;++z){
        int dx=x-ox,dz=z-oz,a=abs(dx),b=abs(dz);
        if(!mineFootprint(dx,dz))continue;
        auto set=[&](int level,int type){
            int n=addr(x,galleryY+level,z);
            chunk.cells[n]=static_cast<unsigned char>(type);chunk.shape[n]=0;
        };
        // Timber arches lead from the crystal seam to the market.
        if(dx<-9){
            set(-1,b?Pavement:dx%2?Metal:Lamp);
            for(int h=0;h<3;h++)set(h,Air);
            if(dx%2==0){if(b&&dx!=-14){set(0,Wood);set(1,Wood);}set(2,b?Wood:Lamp);}
            set(3,Rock);
            continue;
        }
        bool edge=a==9||b==8;
        bool gate=dx==-9&&b<2;
        int top=7-int(a>=7||b>=6)-int(a>=9||b>=8);
        for(int h=0;h<top;++h)set(h,Air);
        set(top,Rock);
        set(-2,Rock);
        set(-1,edge||a==3||b==2?Metal:Pavement);
        if(!dx&&!dz)set(-1,Lamp);
        if((!dx&&b==4)||(!dz&&a==6)||(a==3&&b==2))set(-1,Lamp);
        if((a==1&&b==0)||(b==1&&a==0))set(-1,Marker);
        if(edge){
            bool strut=a==2||b==2||a==8||b==7;
            for(int h=0;h<top;++h){
                if(gate&&h<3)continue;
                bool glow=h==2&&(strut||a==0||b==0);
                set(h,glow?Lamp:h==3&&gate?Marker:strut?Wood:h==1&&dx>0?Metal:Rock);
            }
            continue;
        }
        // The four houses have inward doors, a glazing course and a
        // stepped roof. A ridge light is visible above each doorway.
        if(a>=4&&b>=3){
            bool end=a==4||a==8,side=b==3||b==7,door=a==6&&b==3;
            if((end||side)&&!door){
                set(0,end&&side?Wood:dz>0?Pavement:Metal);
                set(1,end&&side?Wood:GlassBlock);
            }
            set(2,door?Lamp:dx>0?Wood:Metal);
            if(!end)set(3,dz>0?Marker:Pavement);
            if(a==6)set(4,b==5?Lamp:Wood);
            if(a==6&&b==5)set(-1,Lamp);
        }else if((a==3&&b>=3)||(a>=4&&b==2)){
            set(5,Wood);
            if(a==3&&b==7){for(int h=0;h<5;++h)set(h,h==2?Lamp:Metal);}
        }
        if(!a&&!b){set(6,Metal);set(5,Lamp);}
    }
    std::erase_if(chunk.grotto,[&](auto p){
        auto c=p.first;
        return c.y>=galleryY-2&&mineFootprint(c.x-ox,c.z-oz);
    });
}
