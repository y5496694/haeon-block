// A port shares the parent world's sky and progression, but owns a separate
// editable deck. Old saves use slots 0..3 for the original planets.
bool orbital=false;
int zone()const{return planet+(orbital?4:0);}
static constexpr int orbitalDeck=13;
static V airlock(){return {1,orbitalDeck*unit,63};}
static V concourse(){return {1,orbitalDeck*unit,1};}
static V freightPad(){return {97,orbitalDeck*unit,9};}
static V freightDesk(){return {97,orbitalDeck*unit,-3};}
static bool dockFloor(Cell c){
    if(c.y==orbitalDeck-1&&abs(c.x-48)<=2&&abs(c.z-4)<=2)return true;
    return c.y==orbitalDeck-1&&abs(c.x)<=2&&abs(c.z-31)<=2;
}
void buildOrbital(Key k,Chunk& c)const{
    int x0=k.first*side,z0=k.second*side;
    if(x0>55||z0>40||x0+side<=-40||z0+side<=-40)return;
    for(int x=x0;x<x0+side;++x)for(int z=z0;z<z0+side;++z){
        int r=x*x+z*z,a=abs(x),b=abs(z);
        auto put=[&](int offset,int kind,int mask=0){
            int i=addr(x,orbitalDeck+offset,z);
            c.cells[i]=static_cast<unsigned char>(kind);
            c.shape[i]=static_cast<unsigned char>(mask);
        };
        // The east pier connects directly to the merchant vessel. Its hold,
        // bulkheads and roof are ordinary blocks outside the landing area.
        if(x>=39&&x<=55&&b<=12){
            if(x<=42&&b<=3){
                put(-2,Metal);put(-1,b==3?Lamp:Pavement);
                if(b==3)put(0,GlassBlock,15);
                continue;
            }
            if(x>=43&&abs(x-49)+b<=14){
                int side=abs(x-49);
                bool edge=side==6||side+b==14||b==12;
                put(-2,Metal);
                put(-1,b==9||side==5?Lamp:Pavement);
                if(abs(x-48)<=2&&abs(z-4)<=2)put(-1,(x==48||z==4)?Lamp:Marker);
                if(edge&&(x!=43||b>=3)){
                    put(0,Metal);put(1,GlassBlock);put(2,GlassBlock);put(3,b%4?Metal:Lamp);
                }
                if(z<-6||edge||x==43)put(4,side==4?Lamp:Metal);
                if(z<-7&&side<4){
                    put(5,Metal);put(6,GlassBlock);put(7,b==9?Lamp:Metal);
                }
                if((x==53||x==54)&&b<=7)for(int h=0;h<2;++h)put(h,(z+10)%4?Marker:Metal);
                continue;
            }
        }
        if(r>40*40)continue;
        bool avenue=a<=4||b<=4;
        bool ring=r>=31*31||r<=15*15;
        bool diagonal=abs(a-b)<=3;
        int u=abs(a-12),v=abs(b-12);
        bool garden=u<=5&&v<=5;
        int tx=abs(std::max(a,b)-24),tz=abs(std::min(a,b)-12);
        bool district=tx<=7&&tz<=7;
        if(!avenue&&!ring&&!diagonal&&!garden&&!district)continue;
        bool seam=a==4||b==4||abs(a-b)==3||r>=39*39||(r<33*33&&r>=31*31);
        int floor=seam?Metal:avenue||ring?Pavement:GlassBlock;
        if((a==2||b==2)&&std::max(a,b)%4==0)floor=Lamp;
        if((a<=2&&abs(z-31)<=2)||r<12)floor=(x==0||z==31)?Lamp:Marker;
        put(-1,floor);
        if(seam||district||garden||r<=25||r>=38*38)put(-2,Metal);
        if(r>39*39){
            put(0,(a+b)%5==0?Lamp:GlassBlock,15);
            continue;
        }
        if(garden){
            // Open arcades around four planted atriums, facing the plaza.
            if(u==4&&v==4){
                for(int h=0;h<4;++h)put(h,h==2?Lamp:Metal);
            }
            if(u==4||v==4)put(4,(a+b)%3?Metal:Lamp,15);
            if(u<3&&v<3){
                put(-1,Grass);
                if(!u&&!v)for(int h=0;h<4;++h)put(h,Wood);
                if(u+v<=2)put(3+int(u+v<=1),Leaves);
                if(u+v<=1)put(5,Leaves);
            }
        }
        if(district&&tx<=4&&tz<=4&&tx+tz<=6){
            // Bevelled towers. Recessed glass lobbies are open on all axes.
            unsigned seed=hash((x<0?-1:1)*(a>b?13:27)+planet*101,z<0?17:43);
            int height=10+3*(seed%5);
            bool edge=tx==4||tz==4||tx+tz==6;
            put(-1,Metal);
            for(int h=0;h<=height;++h){
                if(h<3&&(!edge||!tx||!tz))continue;
                bool strip=h%3==0||h==height;
                if(!edge&&!strip)continue;
                int kind=strip||tx+tz==6?Metal:GlassBlock;
                if(h==height||(!strip&&(a+b+h+planet)%9==0))kind=Lamp;
                put(h,kind);
            }
            if(tx<=1&&tz<=1)put(height+1,Metal);
            if(!tx&&!tz)for(int h=2;h<=6;++h)put(height+h,h==6?Lamp:Marker);
        }
    }
}
