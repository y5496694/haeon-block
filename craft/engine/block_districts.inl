// Roll each district once, before its first detailed terrain chunk loads.
int planet=0;
static constexpr int cityRate=65;
std::map<Key,bool> districts;
static V plaza(Key k){return {2.f*k.first+1,6,2.f*k.second+1};}
void survey(Key focus){
    if(!active)return;
    int x=focus.first*16+8,z=focus.second*16+8;
    surveyHarbors(x,z);
    surveyMines(x,z);
    int u=int(roundf(x/160.f)),v=int(roundf(z/160.f));
    for(int i=u-1;i<=u+1;++i)for(int j=v-1;j<=v+1;++j){
        unsigned n=hash(i+137*planet,j-537);
        bool first=!i&&!j;
        Key k=first?(planet?Key{0,0}:Key{68,14}):Key{i*160+int(n%41)-20,j*160+int(n/81%39)-19};
        if(abs(x-k.first)>111||abs(z-k.second)>111||districts.contains(k))continue;
        if(abs(k.first)<55&&abs(k.second+106)<54)continue;
        districts[k]=first||int(hash(k.first+591,k.second+planet*33)%100)<cityRate;
    }
}
J citySave()const{
    J a=A{};for(auto [k,b]:districts)a.push(A{k.first,k.second,b?1:0});return a;
}
void buildCity(Key tile,Chunk& c){
    int x0=tile.first*16,z0=tile.second*16;
    auto it=districts.lower_bound({x0-35,-1000000});
    for(;it!=districts.end()&&it->first.first<=x0+50;++it){
        auto [k,yes]=*it;if(!yes||abs(k.second-z0-8)>43)continue;
        int ox=k.first,oz=k.second;
        unsigned townSeed=hash(ox+planet,oz+257);
        for(int x=x0;x<x0+16;++x)for(int z=z0;z<z0+16;++z){
            int a=x-ox,b=z-oz,d=std::max(abs(a),abs(b));
            if(d>35)continue;
            auto set=[&](int y,int t){
                int n=addr(x,y,z);c.cells[n]=static_cast<unsigned char>(t);c.shape[n]=0;c.root.erase(n);
            };
            if(d>27){
                // Taper all four approaches into the natural terrain.
                int h=altitude(x,z);
                int level=int(roundf(3+(h-3)*smooth((d-26.f)/10.f)));
                if(level==h)continue;
                c.seabed[(z&15)*16+(x&15)]=static_cast<signed char>(level);
                for(int y=std::min(-10,h-2);y<roof;++y)set(y,y>=level?Air:y<level-2?Rock:y<level-1?Soil:level<=1?Sand:planet==3?Ice:planet==2?Rock:planet==1?Sand:Grass);
                continue;
            }
            auto& bed=c.seabed[(z&15)*16+(x&15)];
            int foundation=std::min(-10,int(bed)-2);
            bed=3;
            for(int y=foundation;y<roof;y++)set(y,y<1?Rock:y<2?Soil:y==2?Pavement:Air);
            if(d==27&&std::min(abs(a),abs(b))>3){set(3,Metal);if((a+b)%5==0)set(4,Lamp);}
            if(d>=24&&d<=25){
                // Keep the ring road unobstructed at all four intersections.
                int lane=std::min(abs(a),abs(b));
                if(lane<=2)set(2,lane%2?Pavement:Metal);
                else if(d==25&&lane%5==1)set(2,Marker);
                continue;
            }
            // Two clear columns make a four-metre right of way. This also
            // moves the crossing lamps out of the train's swept volume.
            // Ground platforms leave room to board from the side at both
            // termini. Keep the approach open for rotor blades as well.
            if(((a==12||a==15)&&abs(abs(b)-18)<=2)||(a>=-16&&a<=-10&&abs(b)<=3)){
                set(2,a<0?(abs(a+13)==2||abs(b)==2?Marker:Pavement):abs(b)==18?Lamp:Pavement);
                continue;
            }
            if(a==13||a==14){
                set(2,abs(b)>=16&&abs(b)<=20?Marker:Metal);
                continue;
            }
            if(d<5){set(2,d==4?Marker:d==3?Metal:Pavement);continue;}
            if(abs(a)<3||abs(b)<3){
                if(a==0||b==0)set(2,d%4<2?Lamp:Metal);
                if((abs(a)==2&&abs(b)%10==4)||(abs(b)==2&&abs(a)%10==4)){
                    set(3,Metal);set(4,Metal);set(5,Lamp);
                }
                continue;
            }
            int i=abs(a)>14?19:8,j=abs(b)>14?19:8;
            int dx=abs(a)-i,dz=abs(b)-j;
            int border=std::max(abs(dx),abs(dz));
            unsigned n=hash(ox+(a<0?-i:i),oz+(b<0?-j:j)+planet*56)^townSeed;
            if(border>4)continue;
            if(i==8&&j==8&&a<0&&b>0){
                if(dx*dx+dz*dz<6)set(3,GlassBlock);
                if(abs(dx)==3&&abs(dz)==3){
                    set(3,Wood);set(4,Wood);set(5,Leaves);set(6,Leaves);
                }
                continue;
            }
            int stories=1+int((n>>7)%4)+(i==19&&j==19?2:0);
            if(i==8&&j==8&&b<0){
                // Covered market stalls flank the avenue.
                if(abs(dx)==4&&abs(dz)==4){set(3,Wood);set(4,Wood);set(5,Wood);}
                if(abs(dx)==3&&dx<0&&abs(dz)<3)set(3,dz%2?Wood:Leaves);
                set(6,dx%2?Marker:Ice);
                if(abs(dz)<3)set(7,dx%2?Marker:Ice);
                if(!dx&&!dz)set(5,Lamp);
                continue;
            }
            int top=3+stories*3;
            if(border<4){
                for(int y=6;y<top;y+=3)if(dx!=2||dz!=2)set(y,Metal);
            }else for(int y=3;y<top;++y){
                if(y<5&&((dz==-4&&abs(dx)<=1)||(dx==-4&&dz==0)))continue;
                bool corner=abs(dx)==4&&abs(dz)==4;
                int trim=(n>>6)%3==0?Ice:(n&1)?Marker:Pavement;
                int material=corner?(n%5?Metal:Wood):y%3==2?trim:((abs(dx+dz)%3==0)?Metal:GlassBlock);
                if((n&8)&&y%3==0&&!corner&&abs(dx+dz)%5==1)material=Lamp;
                set(y,material);
            }
            set(top,border==4?Marker:Metal);
            if(border==4&&abs(dx)==4&&abs(dz)==4)set(top+1,Lamp);
            if(stories<4){
                int height=4-abs(dx);
                for(int step=0;step<=height;++step)set(top+step,step==height?(n%2?Marker:Ice):Metal);
                if(dx==0)set(top+5,Wood);
            }
            if(border<=2&&stories>=4){set(top+1,GlassBlock);set(top+2,Pavement);}
            if(!border&&stories>=4){set(top+3,Metal);set(top+4,Lamp);}
        }
    }
}
