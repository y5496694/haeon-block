// Compact rect sprites. Coordinates refer to an 18 by 18 logical grid.
static constexpr const char* pigments[]={"112339","3f5670","7d95aa","becfdd","f7f5df","653522","ae6937","efad5a","ffe387","ffbd24","e95737","842830","ed96b0","8966d6","164b48","32995d","85d952","12cbb0","87f6ff","3988e9","1d4378","613c70","ff8d36","393649"};
static string sprite(int k){
    if(k<0||k>Hands)return {};
    string a;
    auto r=[&](int x,int y,int w,int h,int p){for(int i:{x,y,w,h,p})a+=char('A'+i);};
    auto dot=[&](int x,int y,int p){r(x,y,2,2,p);};
    auto slash=[&](int n,int p){for(int i=0;i<n;i++)r(2+i,14-i,2,2,p);};
    auto flecks=[&](int p,int s){
        for(auto [x,y]:std::array<std::pair<int,int>,4>{{{4,6},{9,10},{11,5},{5,12}}}){
            r(x,y,3,3,s);r(x,y,2,2,p);
        }
    };
    auto solid=[&](int top,int face,int shade){
        r(2,4,14,12,shade);r(2,5,11,10,face);r(3,2,12,2,top);r(2,4,14,2,top);
    };
    auto leaf=[&](){r(9,1,2,5,14);r(11,1,4,2,16);r(5,2,4,2,15);};
    if(k>=DriveTyre&&k<Count){
        if(tyre(k)||k==RailTruck){
            int g=k==DriveTyre?10:k==SteerTyre?9:k==RailTruck?19:3;
            r(2,3,14,3,g);r(1,6,16,7,0);r(3,13,12,2,1);
            if(k==TrackUnit||k==RailTruck){r(3,7,4,4,3);r(11,7,4,4,3);}
            else{r(5,5,8,8,2);r(7,7,4,4,g);}
        }else if(k==FloatPod||k==TrimTank){
            solid(4,k==FloatPod?19:17,20);r(2,8,14,2,4);r(5,3,5,2,1);
        }else if(k==Airfoil||k==Elevon||k==Fin||k==Oar){
            r(8,2,2,14,3);r(2,5,14,5,k==Oar?6:k==Fin?9:19);r(3,10,12,2,2);
        }else{
            r(2,2,14,14,1);r(4,4,10,10,0);r(3,8,12,2,4);r(8,3,2,12,4);
            r(7,7,4,4,k==VectorJet?18:k==ScrewPod?17:9);
        }
        return a;
    }
    if(armorItem(k)){
        int rank=k-CopperVest+1,tone=rank==1?22:rank==2?3:rank==3?9:18;
        r(1,3,16,5,0);r(3,4,12,12,0);r(2,2,4,5,tone);r(12,2,4,5,tone);
        r(4,6,10,8,tone);r(6,4,6,3,1);r(7,3,4,3,0);
        r(4,9,10,2,1);r(7,8,4,4,0);r(8,9,2,2,tone);
        for(int i=0;i<rank;++i)r(10-2*rank+4*i,14,2,2,tone);
    }else if(k==Cookpot){
        r(2,10,14,7,1);r(4,11,10,6,0);r(6,13,6,4,10);r(8,12,2,5,9);
        r(0,4,18,2,1);r(3,4,12,6,0);r(4,4,8,5,2);r(3,3,12,2,3);r(7,1,4,2,0);
    }else if(k==Stew){
        r(1,7,16,5,5);r(3,10,12,4,6);r(5,13,8,3,5);r(2,6,14,4,8);
        r(3,7,12,2,22);dot(4,6,16);dot(8,7,10);dot(12,6,4);r(5,2,1,3,3);r(10,1,1,3,3);
    }else if(k==ApplePie){
        r(1,6,16,7,6);r(3,12,12,3,5);r(3,4,12,7,10);
        for(int i:{4,8,12}){r(i,3,2,8,8);r(2,i,14,1,7);}
        r(1,10,16,2,8);
    }else if(k==Toast){
        r(3,3,12,13,5);r(2,2,14,7,6);r(4,4,10,10,8);r(5,5,8,8,4);
        r(10,4,2,4,16);r(12,6,3,2,15);r(7,7,5,3,22);r(6,9,4,2,22);dot(5,10,22);
    }else if(k==Planter){
        r(8,5,2,7,14);r(4,8,5,2,15);r(10,7,4,2,16);
        r(7,1,4,7,12);r(5,3,8,3,10);dot(8,3,9);r(4,11,10,6,5);r(5,11,6,5,22);r(3,10,12,2,7);
    }else if(k==Bookshelf){
        r(2,1,14,16,5);r(4,2,10,13,0);
        for(int j:{3,10}){r(4,j,3,5,10);r(7,j+1,2,4,17);r(10,j,3,5,19);r(4,j+2,9,1,8);r(2,j+5,14,1,7);}
    }else if(k==Mast){
        r(8,1,2,16,5);r(2,3,14,2,6);r(3,4,12,9,0);r(4,12,10,2,10);
        r(6,5,6,5,4);r(7,7,1,2,0);r(10,7,1,2,0);r(10,1,5,2,10);
        r(7,10,4,1,4);r(6,15,6,2,5);r(2,3,2,2,9);r(14,3,2,2,9);
    }else if(k==Feather){
        r(9,2,7,6,20);r(6,5,8,7,19);r(4,8,6,6,18);r(6,7,6,3,17);
        r(10,3,5,4,17);r(11,3,3,2,4);
        for(int j=0;j<12;++j)r(2+j,15-j,2,2,4);
        r(9,11,5,1,20);r(6,7,4,1,4);
    }else if(k==CloudFlower){
        r(8,10,2,7,15);r(5,12,4,2,16);r(10,13,4,2,17);
        r(2,5,14,5,20);r(6,1,6,12,19);r(3,3,12,8,18);r(4,5,10,5,4);
        r(7,3,4,8,4);r(7,5,4,4,9);r(8,6,2,2,8);
    }else if(k==BendRail){
        r(1,1,16,16,1);r(2,2,14,14,0);
        for(int n=0;n<=14;++n){
            float t=n*tau/56.f;
            int x=int(15.5f-10*cosf(t)),y=int(15.5f-10*sinf(t));
            if(n%2==0)r(x-2,y-2,5,5,6);
        }
        for(int d:{7,12})for(int n=0;n<=14;++n){
            float t=n*tau/56.f;
            dot(int(15.5f-d*cosf(t)),int(15.5f-d*sinf(t)),n%2?4:3);
        }
        r(11,14,5,2,9);r(14,11,2,5,9);
    }else if(k==CrossRail){
        r(1,1,16,16,1);r(2,2,14,14,5);
        for(int n:{4,11}){
            r(n,1,3,16,0);r(1,n,16,3,0);
        }
        for(int n:{4,11}){r(n,1,2,16,3);r(1,n,16,2,4);}
        for(int i:{1,15})for(int j:{1,15})dot(i,j,9);
    }else if(k==Rail){
        for(int n=0;n<4;++n){
            r(1,3+n*4,16,2,5);r(2,3+n*4,14,1,7);
        }
        for(int x:{4,11}){r(x,1,3,17,1);r(x,1,2,16,3);r(x,1,1,15,4);}
    }else if(k==Locomotive){
        r(1,10,16,4,0);r(2,5,14,7,11);r(2,3,14,7,10);r(3,1,12,2,1);
        r(4,4,10,4,0);r(5,4,3,3,18);r(10,4,3,3,18);r(2,9,14,1,8);
        dot(3,10,4);dot(13,10,4);r(6,11,6,1,0);r(6,13,6,2,2);
        for(int x:{3,11}){r(x,13,4,4,0);dot(x+1,14,3);}
    }else if(k==BearPelt){
        r(1,2,5,4,5);r(12,2,5,4,5);r(4,4,10,10,5);
        r(1,12,5,4,5);r(12,12,5,4,5);r(5,3,8,12,6);
        r(3,2,2,3,6);r(13,2,2,3,6);r(3,12,3,3,6);r(12,12,3,3,6);
        r(6,6,6,7,7);r(7,5,4,2,8);r(8,9,2,4,5);
    }else if(isShipment(k)){
        int tint=k==TerraCase?17:k==AurumCase?9:k==ViolaCase?13:18;
        r(1,4,16,13,0);r(2,2,14,4,0);r(3,3,12,3,3);r(2,5,14,10,1);
        r(3,7,12,7,20);r(2,6,14,1,0);
        for(int x:{3,13}){r(x,3,2,13,tint);r(x,7,2,2,4);r(x,12,2,2,3);}
        if(k==TerraCase){r(6,9,6,3,17);r(7,8,4,5,19);dot(7,8,16);dot(9,11,16);}
        else if(k==AurumCase){r(7,8,4,5,9);r(6,10,6,1,4);r(8,9,2,3,8);}
        else if(k==ViolaCase){r(6,9,6,3,13);dot(8,8,12);dot(8,11,12);r(6,10,6,1,4);}
        else{r(8,8,2,5,18);r(6,10,6,1,4);for(int x:{6,11})for(int y:{8,12})r(x,y,1,1,18);}
    }else if(k==DeepPearl){
        r(2,4,14,8,21);r(4,2,10,11,21);r(6,1,6,3,13);
        for(int x:{3,6,10,13})r(x,x==3||x==13?5:3,2,7,12);
        r(1,10,16,3,20);r(3,12,12,3,13);r(6,15,6,2,21);
        r(5,6,8,7,0);r(6,5,6,9,0);r(6,7,6,5,18);r(7,6,4,7,18);
        r(7,6,3,4,4);dot(9,7,4);r(8,12,3,1,19);
        dot(2,10,18);dot(14,10,18);r(14,1,1,3,4);r(13,2,3,1,4);
    }else if(k==RaptorFang){
        r(3,3,12,6,1);r(5,2,10,4,11);r(5,2,8,3,10);r(4,5,10,3,8);
        r(5,6,9,5,3);r(5,6,7,5,4);r(7,10,6,4,3);r(7,10,5,3,4);
        r(9,13,5,2,3);r(10,13,3,1,4);r(12,14,4,2,4);dot(6,3,7);
    }else if(k==WindChime){
        r(2,14,14,3,5);r(2,3,2,12,6);r(14,3,2,12,6);r(1,2,16,3,5);
        r(3,1,12,3,7);r(5,4,1,6,3);r(12,4,1,7,3);r(8,4,2,4,9);
        r(7,6,4,4,18);r(4,9,3,3,19);r(11,10,3,3,17);r(8,6,2,2,4);
    }else if(k==WildBerry){
        r(8,2,2,7,14);r(3,2,5,3,15);r(5,4,4,2,16);r(10,3,6,4,14);r(12,2,4,2,15);
        for(auto [x,y]:{std::pair{2,6},std::pair{10,7},std::pair{6,10}}){
            r(x,y+1,6,4,11);r(x+1,y,4,6,11);r(x+1,y,4,4,10);r(x+1,y+1,2,1,4);
        }
    }else if(k==Chanterelle){
        r(4,7,9,3,6);r(7,8,4,8,7);r(6,14,6,2,4);r(8,9,2,6,4);
        r(2,4,14,4,22);r(1,3,4,3,9);r(13,2,4,4,9);r(4,5,10,2,9);r(6,6,5,1,8);
        r(4,8,2,2,22);r(12,8,2,2,22);
    }else if(k==GameMeat){
        r(2,8,5,6,8);r(4,6,10,9,4);r(7,3,7,12,8);r(12,5,4,7,4);r(5,7,9,6,11);
        r(8,4,5,7,10);r(4,9,6,4,10);r(6,9,2,2,7);r(9,8,2,2,8);r(11,7,2,2,4);r(9,5,3,1,4);
    }else if(k==ForestSpit){
        for(int i=1;i<=14;++i)r(i,15-i,2,2,5);
        for(int i:{4,8,12}){
            r(i-2,13-i,5,5,5);r(i-2,12-i,5,5,i==8?15:22);r(i-2,14-i,5,2,i==8?14:10);
            r(i-1,12-i,2,1,8);dot(i,15-i,5);
        }
    }else if(k==Fillet){
        r(2,8,14,5,0);r(5,5,9,9,0);r(8,4,4,2,0);r(3,9,12,3,3);
        r(6,6,7,7,4);r(7,6,5,6,12);r(4,9,10,2,10);
        r(8,6,1,6,4);r(11,6,1,5,4);r(9,5,3,2,12);
    }else if(k==Kelp){
        r(7,13,6,3,14);r(8,6,3,9,16);r(10,2,3,6,15);r(12,2,2,3,17);
        r(5,8,4,5,15);r(3,4,4,6,14);r(4,4,2,4,17);r(11,10,4,3,15);r(13,7,3,4,16);
    }else if(k==SeaSoup){
        r(2,7,14,5,20);r(4,10,10,4,19);r(6,14,6,2,0);r(2,6,14,4,4);r(3,6,12,3,7);
        r(5,6,4,2,15);r(10,6,3,3,10);r(4,2,2,3,3);r(8,1,2,3,4);r(12,2,2,3,3);
        r(5,11,8,1,18);r(4,6,2,2,17);
    }else if(k==Oxygen){
        r(7,1,5,3,0);r(6,1,3,2,9);r(8,2,2,3,2);r(5,4,8,13,0);r(4,6,10,9,0);
        r(6,5,6,11,19);r(5,6,8,8,18);r(6,6,2,8,17);r(6,7,1,3,4);
        r(5,9,8,4,4);r(8,9,2,4,19);r(7,10,4,2,19);r(6,14,6,1,20);
    }else if(k==Submarine){
        r(5,2,5,2,1);r(8,3,2,4,1);r(6,5,6,3,0);r(7,5,4,2,18);
        r(2,7,13,8,0);r(1,8,15,5,9);r(3,13,11,2,6);r(3,7,11,1,8);
        for(int x:{3,7,11}){r(x,9,3,3,20);r(x,9,2,2,18);}
        r(14,7,2,3,10);r(16,8,1,6,1);r(4,15,2,1,0);r(11,15,2,1,0);
    }else if(k==HallClock){
        r(4,2,10,14,5);r(5,1,8,2,6);r(3,3,12,1,7);r(3,15,12,2,6);
        r(6,3,6,6,9);r(5,4,8,4,9);r(6,4,6,4,4);r(8,4,1,3,0);r(9,6,2,1,10);
        r(6,9,6,6,0);r(8,9,1,4,7);r(7,12,3,2,9);r(4,15,10,1,7);
    }else if(k==WayFlag){
        r(3,2,2,14,5);r(2,15,5,2,1);dot(3,1,9);r(5,3,8,8,14);r(5,3,7,7,17);
        r(12,4,4,7,15);r(12,4,2,6,17);r(7,6,4,3,4);dot(8,5,4);r(8,7,1,2,14);
    }else if(k==Aquarium){
        r(1,3,16,13,0);r(2,5,14,9,20);r(2,5,14,2,19);r(2,5,1,8,18);r(3,13,12,1,7);
        r(4,9,1,4,16);r(5,11,1,2,15);r(13,10,1,3,17);r(6,8,2,3,10);r(8,8,5,3,22);
        r(9,8,1,3,4);r(11,9,1,1,0);r(3,4,12,1,18);r(12,6,1,1,4);r(7,7,1,1,18);
    }else if(k==StreetLight){
        r(8,7,2,9,1);r(6,14,6,3,0);r(7,13,4,2,2);r(5,2,8,8,0);r(6,3,6,5,9);
        r(7,3,4,4,8);dot(8,4,4);r(4,2,10,1,1);r(6,1,6,1,19);r(7,9,4,1,7);
        for(int x:{2,14}){dot(x,5,9);r(x,8,1,1,8);}
    }else if(k==Orrery){
        r(4,14,10,3,0);r(5,14,8,1,9);r(8,10,2,4,18);r(4,3,10,9,20);r(5,2,8,9,19);
        r(5,3,4,2,16);r(6,4,2,3,15);r(10,7,3,2,17);r(10,9,1,2,16);
        for(int j=0;j<7;j++)r(2+2*j,11-j,2,1,8);dot(14,4,9);dot(2,2,4);
    }else if(k==TableLamp){
        r(6,1,6,5,1);r(4,5,10,11,0);r(5,6,8,8,9);r(7,7,4,6,4);r(3,4,12,2,2);r(3,14,12,3,1);r(4,14,10,1,7);
    }else if(k==Chair){
        r(3,2,11,9,0);r(4,1,9,9,17);r(5,2,7,2,4);r(6,5,6,4,19);
        r(2,10,14,4,1);r(3,10,12,3,17);r(3,14,3,3,2);r(12,14,3,3,2);
        r(1,7,3,5,2);r(13,7,3,5,2);r(1,7,4,2,4);r(12,7,4,2,4);
    }else if(smallWood(k)){
        r(3,6,11,9,5);r(4,5,8,9,6);r(3,4,11,3,8);r(5,5,7,1,6);r(6,8,1,5,7);r(10,10,1,4,5);
    }else if(k>=TurfCube&&k<=MarkerCube){
        if(k==WoodCube){solid(8,6,5);r(5,3,7,2,6);r(7,3,3,1,8);r(5,8,1,6,5);r(10,6,1,6,7);}
        if(k==LeafCube){solid(16,15,14);flecks(16,14);}
        if(k==RockCube||k==Paving||k==SteelCube){solid(3,k==Paving?1:2,1);
            if(k==SteelCube){r(4,12,10,1,4);dot(4,7,3);dot(11,7,3);}
            else{r(2,10,12,1,0);r(6,6,1,4,0);r(10,11,1,5,0);}}
        if(k==SoilCube||k==TurfCube||k==SandCube||k==SnowCube){
            solid(k==TurfCube?16:k==SoilCube?7:k==SnowCube?4:8,k==SnowCube?3:k==SandCube?8:6,k==SnowCube?2:k==SandCube?7:5);
            if(k==TurfCube){r(2,6,14,2,15);dot(5,8,15);dot(11,8,15);}
            dot(4,12,k==SnowCube?4:k==SandCube?7:5);dot(9,9,k==SnowCube?18:7);}
        if(k==GlassCube){solid(4,19,18);for(int i=0;i<5;++i)dot(4+i,11-i,18);r(9,12,3,1,4);}
        if(k==LightCube){solid(8,9,6);r(4,7,8,6,4);r(7,6,2,9,8);}
        if(k==MarkerCube){solid(7,22,10);r(2,9,14,3,4);}
    }else if(k>=CoalOre&&k<=UraniumOre){
        int t=k-CoalOre;int lights[]={1,22,3,8,18,16},shades[]={0,6,1,9,17,14};
        solid(2,1,23);flecks(lights[t],shades[t]);r(3+t,3,3,1,lights[t]);
    }else if(k>=IronBar&&k<=CopperBar&&k!=Diamond){
        int p=k==GoldBar?9:k==IronBar?3:k==CopperBar?22:16;
        r(1,10,16,5,1);r(3,6,12,5,p);r(2,9,14,4,p);r(5,5,9,2,4);r(3,10,12,1,8);
        if(k==UraniumBar){r(7,7,4,5,14);dot(8,8,16);}else r(5,11,3,2,4);
    }else if(k==Diamond){r(4,3,10,2,4);r(2,5,14,5,17);r(4,5,8,4,18);
        for(int j=0;j<6;++j)r(3+j,10+j,12-2*j,1,j<3?19:17);r(6,5,2,5,4);dot(10,6,4);
    }else if(k==Pebble||k==Coal||k==Copper||k==Tar||k==Powder){
        int p=k==Pebble?2:k==Copper?22:k==Tar?21:k==Powder?1:23;
        int u=k==Pebble?3:k==Copper?7:k==Tar?13:k==Powder?2:1;
        for(int j=0;j<3;++j){int x=j==1?1:j==2?10:6,y=j?10:4;
            r(x,y+2,7,4,p);r(x+1,y,5,3,u);r(x+1,y,2,1,k==Copper?8:3);}
        if(k==Powder)for(int i=2;i<15;i+=3)dot(i,14,2);
    }else if(k==Plank){
        for(int j=0;j<3;j++){r(2+j%2,3+j*4,14,4,5);r(2+j%2,3+j*4,14,3,7);r(5+j,4+j*4,5,1,6);}
    }else if(k==Stick||k==Torch||k==Club){
        slash(11,6);for(int j=2;j<11;++j)r(2+j,14-j,1,1,7);
        if(k==Torch){r(10,2,5,6,10);r(11,1,3,6,9);r(12,4,2,3,4);}
        if(k==Club){for(int i=6;i<=11;++i)r(1+i,12-i,4,5,7);r(3,11,3,2,10);}
    }else if(k>=WoodPick&&k<=GemHoe){
        static constexpr int face[]={7,2,3,9,18},shade[]={6,1,2,22,17},edge[]={8,3,4,8,4};
        int type=toolGroup(k),grade=(k-WoodPick)%5;
        int p=face[grade],deep=shade[grade],shine=edge[grade];
        slash(11,6);
        for(int j=1;j<10;++j)r(2+j,14-j,1,1,7);
        r(2,13,4,3,5);dot(4,12,p);
        if(type==0){
            r(4,3,10,3,deep);r(6,2,6,3,p);r(3,4,4,2,p);r(2,5,2,3,shine);
            r(12,4,3,5,p);r(14,7,2,5,deep);r(13,10,2,3,shine);r(7,2,4,1,shine);
        }else if(type==1){
            r(9,4,6,6,deep);r(11,2,6,6,p);r(9,3,6,4,p);r(13,2,4,1,shine);r(16,3,1,3,shine);
            r(10,6,2,2,deep);r(11,5,2,2,deep);
        }else if(type==2){
            r(6,2,8,5,deep);r(4,4,6,6,p);r(6,1,6,5,p);r(12,3,3,3,p);
            r(4,3,2,5,shine);r(5,8,2,2,shine);r(7,10,2,1,shine);
        }else{
            r(6,2,9,3,deep);r(6,2,7,2,p);r(4,3,4,5,p);r(2,5,3,4,deep);
            r(2,7,4,2,shine);r(3,9,3,1,shine);
        }
        if(type!=1){r(10,3,3,3,5);r(11,3,2,1,shine);}
    }else if(k==RepairKit||k==ScrewKit){
        slash(11,k==ScrewKit?3:6);
        if(k==RepairKit){r(6,2,8,5,3);r(12,4,4,6,2);r(5,1,4,5,4);dot(11,5,9);}
        else{r(2,9,7,6,9);r(3,10,3,4,22);dot(13,2,4);}
        dot(2,14,5);
    }else if(k==Starframe){
        r(7,2,4,15,0);r(8,1,2,13,4);
        for(int j=0;j<6;++j){r(6-j,5+j,6+2*j,4,2);r(6-j,5+j,6+2*j,2,4);}
        r(1,10,2,3,22);r(15,10,2,3,22);r(7,4,4,9,20);r(8,4,2,4,18);r(4,14,10,2,3);
    }else if(k==Jet){
        r(2,5,13,9,0);r(2,6,12,3,3);r(10,4,4,11,6);r(10,5,3,7,9);
        r(14,7,4,5,17);r(14,8,4,2,18);r(4,6,2,6,1);r(1,7,2,5,2);
    }else if(k==Carbon){
        r(1,4,16,10,0);for(int x=2;x<16;x+=3)for(int y=5;y<13;y+=3)r(x,y,2,2,(x+y)%2?1:2);
        r(1,13,16,2,20);r(2,13,12,1,17);
    }else if(k==Reservoir||k==Crude){
        r(3,3,12,13,0);r(4,2,10,3,2);r(5,1,4,2,1);
        for(int y:{5,12})r(2,y,14,2,k==Crude?9:3);
        r(6,8,6,4,13);r(8,6,2,5,13);r(7,9,2,2,4);
    }else if(k==OilRig){
        r(1,14,16,3,0);for(int j=0;j<6;j++){r(6-j/2,3+j*2,2,3,2);r(10+j/2,3+j*2,2,3,2);}
        r(3,2,13,3,9);r(12,4,3,5,6);r(8,4,2,10,13);r(3,11,12,2,1);dot(7,2,4);
    }else if(k==Splitter||k==Merger){
        solid(2,1,0);int p=k==Merger?17:9;
        r(8,4,2,11,p);r(3,8,12,2,p);
        for(int side:{-1,1}){int x=9+side*(k==Splitter?5:2);r(x,6,2,6,p);}
        r(6,3,6,2,4);dot(8,1,4);
    }else if(k==OilBelt||k==OilUp||k==OilDown||k==UpBelt||k==DownBelt){
        bool liquid=k==OilBelt||k==OilUp||k==OilDown;
        for(int j=0;j<7;j++){int y=k==OilBelt?7:k==OilUp||k==UpBelt?11-j:5+j;
            r(2+j*2,y,2,5,0);r(2+j*2,y,2,2,liquid?13:9);dot(2+j*2,y+3,2);}
        r(1,14,16,2,1);r(13,2,3,2,liquid?12:17);
    }else if(k==Miner){
        r(1,13,16,4,0);r(2,13,14,2,2);
        for(int x:{2,13}){r(x,3,3,11,6);r(x,3,2,9,9);r(x,8,3,2,0);}
        r(1,2,16,4,0);r(2,1,14,3,9);r(5,1,7,2,22);r(13,2,2,2,18);
        r(7,5,4,8,1);for(int i=0;i<3;++i)r(6+i,6+i*3,6-i*2,2,3);r(8,13,2,2,18);
    }else if(k==Conveyor){
        r(1,6,16,8,1);r(2,5,14,3,0);r(1,13,16,2,9);
        for(int j=2;j<=12;j+=5){r(j,9,4,4,0);dot(j+1,10,3);}
        r(4,2,5,4,22);r(5,2,2,2,8);
        r(10,3,6,2,17);r(13,1,2,6,17);r(15,2,1,4,17);r(16,3,1,2,17);
    }else if(k>=Color0&&k<=Color6){
        int paint[]={10,9,17,19,4,2,13};int p=paint[k-Color0];solid(p,p,1);
        r(2,5,12,1,4);for(int j:{4,11}){r(j,1,3,2,p);r(j,1,2,1,4);}
    }else if(k==Bed){r(1,5,2,11,6);r(14,9,3,7,6);r(2,9,14,5,5);r(2,7,14,5,10);r(2,6,5,4,4);r(8,8,7,1,12);}
    else if(k==WoodDoor){r(4,1,10,16,6);r(6,3,6,6,14);r(8,3,1,6,7);r(6,5,6,1,7);r(6,11,5,4,5);dot(11,10,9);}
    else if(k==Chip){r(1,4,16,11,15);r(5,6,8,7,0);r(7,7,4,4,1);for(int j=2;j<16;j+=3){r(j,2,1,4,9);r(j,13,1,3,9);}}
    else if(k==Plastic){for(int i=0;i<3;i++){r(3-i,3+4*i,12,4,17);r(4-i,3+4*i,12,2,4);}}
    else if(k==TarRoad){r(2,2,14,14,23);r(3,2,1,14,3);r(14,2,1,14,3);for(int i=2;i<15;i+=5)r(8,i,2,3,9);}
    else if(k==Chest||k==Furnace||k==Industry){
        solid(k==Chest?7:3,k==Chest?6:k==Industry?20:1,k==Chest?5:0);r(2,8,14,2,0);
        if(k==Chest){r(7,7,4,5,9);dot(8,8,4);r(3,13,9,1,7);}
        else if(k==Furnace){r(4,9,9,6,0);r(5,12,7,3,22);r(8,10,2,5,8);r(4,5,8,2,0);}
        else{r(4,5,9,5,0);r(5,6,7,2,17);dot(4,12,9);r(13,1,2,6,2);}
    }else if(k==Refinery||k==Hydro){
        r(1,14,16,3,1);r(3,4,5,10,2);r(10,1,5,13,3);
        if(k==Hydro){r(3,3,12,12,20);r(8,2,2,14,18);r(2,8,14,2,18);for(int j=3;j<15;j++){dot(j,j,17);dot(17-j,j,17);}r(7,7,4,4,9);}
        else{for(int y:{4,10})r(10,y,5,2,22);r(4,2,8,2,7);r(3,6,5,4,0);dot(5,7,9);}
    }else if(k==Rowboat||k>=IronWheels&&k<=GemSkids){
        int g=k==Rowboat?7:(k-IronWheels)%3==0?3:(k-IronWheels)%3==1?9:18;
        r(2,8,14,5,g);r(4,12,10,2,1);r(4,7,10,2,4);
        if(k>=IronSkids){r(8,2,2,6,1);r(1,2,16,1,3);r(2,15,14,1,2);r(3,8,4,4,20);}
        else if(k>=IronWheels&&k<IronBoat){for(int x:{2,11}){r(x,11,5,5,0);dot(x+1,12,2);}r(7,4,6,3,g);}
        else{r(1,15,16,1,19);r(1,7,2,4,g);r(15,7,2,4,g);slash(10,6);}
    }else if(k>=Bucket&&k<=OilPail||k==OilFuel||k==Can){
        int p=k==WaterPail?19:k==OilPail?23:k==OilFuel?9:2;
        r(4,2,10,2,3);r(3,3,2,8,3);r(13,3,2,8,3);r(3,8,12,6,2);r(5,14,8,2,1);
        r(2,6,14,2,4);r(4,6,10,3,p);r(5,10,2,4,3);
        if(k==Can||k==OilFuel){r(3,5,12,11,p);r(5,8,8,2,4);r(5,5,2,10,3);}
    }else if(k==AmmoBox||k==RocketShot){
        if(k==AmmoBox)for(int j=3;j<16;j+=5){r(j,6,3,9,9);r(j+1,3,1,4,22);r(j,12,3,1,6);}
        else{r(6,5,6,9,2);r(7,2,4,5,10);r(8,1,2,3,10);r(5,12,8,4,14);r(6,8,6,2,9);}
    }else if(k==Carrot||k==Potato||k==Bread||k==BakedPotato||k==Seed||k==Wheat){
        if(k==Carrot){leaf();r(5,5,9,5,22);r(6,9,6,4,22);r(7,12,3,4,22);r(5,7,4,1,8);}
        else if(k==Seed||k==Wheat){for(int j:{3,8,13}){int p=k==Seed?16:9;
            r(j,6,1,10,k==Seed?15:7);for(int y:{3,6,9}){dot(j-2,y,p);dot(j+1,y-1,p);}}}
        else{int p=k==Bread?7:k==Potato?8:6;r(2,7,14,7,5);r(4,5,10,8,p);r(2,8,14,4,p);
            for(int i=4;i<14;i+=4)r(i,6+i%3,2,k==Bread?4:2,k==Potato?6:8);}
    }
    return a;
}
// Use the same artwork as the hotbar. Items drawn by native HUD geometry
// instead of sprites also need a silhouette when a storage box is broken.
static string pickupArt(int k){
    auto a=sprite(k);
    if(!a.empty())return a;
    auto rect=[&](int x,int y,int w,int h,int p){for(int v:{x,y,w,h,p})a+=char(65+v);};
    if(k==Workbench){
        rect(2,8,3,8,5);rect(13,8,3,8,6);rect(2,12,14,2,6);
        rect(1,5,16,4,6);rect(1,4,16,2,7);rect(8,2,6,3,3);rect(10,1,4,1,2);
    }else if(k==Apple){
        rect(2,5,14,8,11);rect(4,4,9,11,10);rect(8,1,2,4,5);rect(10,1,4,2,16);rect(4,6,3,2,4);
    }else if(k==Door||k==Pane){
        rect(3,1,12,16,5);rect(5,3,8,12,k==Door?7:18);
        rect(8,3,2,12,6);rect(5,8,8,2,6);if(k==Door)rect(11,9,2,2,9);
    }else if(k==WireKit){
        rect(3,6,3,10,9);rect(5,13,8,3,22);rect(11,6,3,10,9);rect(2,3,5,4,2);rect(10,3,5,4,2);
    }else if((k>=RifleKit&&k<=SniperKit)||k==MachineGun){
        rect(2,6,k==PistolKit?10:15,k==BazookaKit?6:4,0);rect(4,9,3,6,1);rect(3,6,8,2,2);
        if(k==SniperKit||k==RifleKit)rect(6,3,6,2,2);
        if(k==MachineGun)rect(6,12,8,3,22);
        if(k==BazookaKit)rect(14,5,3,8,15);
    }else if(k==Fuel||k==Uranium){
        rect(4,2,10,14,1);rect(3,4,12,10,k==Uranium?16:10);rect(3,7,12,3,4);rect(6,1,6,2,0);
    }else if(k==Fusion||k==Generator||k==Motor||k==Battery||k==Solar||k==Control){
        rect(2,4,14,12,1);rect(2,3,12,11,k==Fusion?13:k==Generator?22:2);
        rect(4,5,8,6,0);rect(5,6,6,4,k==Solar?19:k==Battery?16:17);rect(4,12,4,2,4);
        if(k==Control)rect(2,1,4,6,10);
    }else if(k==Boat||k==Wheels||k==Skids||k==Propeller||k==Rotor){
        rect(1,8,16,5,k==Boat?19:2);rect(3,6,12,3,4);
        if(k==Wheels||k==Skids){rect(2,11,4,4,0);rect(12,11,4,4,0);}
        else rect(8,3,2,12,9);
    }else if(ramp(k)){
        for(int i=0;i<5;++i)rect(1+i*3,12-i*2,3,i*2+3,1+i%2);
    }else{
        int h=wallKind(k)?11:floorPanel(k)?4:k==Post?13:7,w=k==Post?5:14;
        rect(9-w/2,15-h,w,h,1);rect(9-w/2,14-h,w,h-1,19);
        for(int i=0;i<w/3;++i)rect(10-w/2+i*3,13-h,2,2,3);
    }
    return a;
}
