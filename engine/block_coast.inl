    // Sea water shares the terrain's 2 x 2 x 2 occupancy mask. Open water is
    // implicit. Only wet pieces below the original shore need a flood map.
    std::map<Cell,unsigned char> flooded;
    bool coastDirty=true;
    static constexpr int axes[3]={1,2,4};
    static Cell adjacent(Cell c,int axis,int sign){
        (axis==1?c.x:axis==2?c.z:c.y)+=sign;
        return c;
    }
    static int throughFace(int bits,int axis,int sign){
        int low=axis==1?0x55:axis==2?0x33:0x0f;
        return sign>0?(bits&~low)>>axis:(bits&low)<<axis;
    }
    static int connectedBits(int seed,int open){
        int wet=seed&open;
        if(!wet||open==255)return wet?255:0;
        for(;;){
            int prev=wet;
            for(int axis:axes)wet|=open&(throughFace(wet,axis,-1)|throughFace(wet,axis,1));
            if(wet==prev)return wet;
        }
    }
    int openings(Cell c)const{
        if(!block(c))return 255;
        int mask=maskAt(c);
        return mask?(255^mask):0;
    }
    int nativeSea(Cell c)const{
        if(orbital)return 0;
        if(c.y>=0||c.y<=base)return 0;
        auto it=chunks.find(key(c.x,c.z));
        if(it==chunks.end())return altitude(c.x,c.z)<=c.y?255:0;
        auto& ch=it->second;
        if(airColumn(ch,c)&&pressurized(ch.oxygen))return 0;
        if(ch.seabed[(c.z&15)*16+(c.x&15)]>c.y)return 0;
        int i=addr(c.x,c.y,c.z);
        return !ch.cells[i]?255:ch.shape[i]?255^ch.shape[i]:0;
    }
    int seaBits(Cell c)const{
        if(!active||c.y>=0)return 0;
        if(int bits=nativeSea(c))return bits;
        auto it=flooded.find(c);
        return it==flooded.end()?0:it->second;
    }
    bool ocean(Cell c)const{return seaBits(c)!=0;}
    bool seaAt(V p)const{return (seaBits(gridAt(p))&bitAt(p))!=0;}
    void refreshCoast(){
        if(!active||!coastDirty)return;
        coastDirty=false;
        flooded.clear();
        if(orbital)return;
        vector<Cell> pending;
        auto admit=[&](Cell c,int bits){
            if(!bits||c.y>=0||c.y<=base||!chunks.contains(key(c.x,c.z))||nativeSea(c)||dryCell(c))return;
            int open=openings(c);
            if(!(open&bits))return;
            auto& wet=flooded[c];
            if(!(open&bits&~wet))return;
            wet=static_cast<unsigned char>(wet|connectedBits(bits,open));
            pending.push_back(c);
        };
        auto seed=[&](Cell c){
            if(c.y>=0||nativeSea(c))return;
            for(int axis:axes)for(int sign:{-1,1}){
                Cell other=adjacent(c,axis,sign);
                int bits=nativeSea(other);
                if(bits)admit(c,throughFace(bits,axis,-sign));
            }
        };
        for(auto& [k,ch]:chunks){
            for(int z=0;z<side;++z)for(int x=0;x<side;++x){
                int h=ch.seabed[z*16+x];
                for(int y=h-1;y>=h-2&&y>=base;--y)
                    if(y<0&&ch.shape[addr(x,y,z)])seed({k.first*16+x,y,k.second*16+z});
            }
            if(auto it=edits.find(k);it!=edits.end())for(auto [i,t]:it->second)
                if(!t||(t>>8))seed({k.first*16+(i&15),base+i/256,k.second*16+((i>>4)&15)});
        }
        for(size_t j=0;j<pending.size();++j){
            Cell c=pending[j];int bits=flooded.at(c);
            for(int axis:axes)for(int sign:{-1,1})
                admit(adjacent(c,axis,sign),throughFace(bits,axis,sign));
        }
        // Cache unit-width shore contours as merged strips. Adjacent rows
        // with identical water coverage cost only one draw per run.
        for(auto& [k,ch]:chunks){
            ch.waterTiles.clear();ch.foamTiles.clear();
            // Cache the occupied half-voxel rows. Shared chunk borders are
            // sampled from the same flood mask to avoid white seams at sea.
            unsigned coverage[32]{};
            for(int z=0;z<side;++z){
                unsigned rows[2]{};
                for(int x=0;x<side;++x){
                    int top=seaBits({k.first*16+x,-1,k.second*16+z})>>4;
                    rows[0]|=unsigned(top&3)<<(2*x);
                    rows[1]|=unsigned(top>>2)<<(2*x);
                }
                coverage[2*z]=rows[0];coverage[2*z+1]=rows[1];
                bool same=rows[0]==rows[1];
                for(int r=0;r<(same?1:2);++r){
                    unsigned row=rows[r];
                    for(int x=0;x<32;){
                        if(!(row&(1u<<x))){++x;continue;}
                        int from=x++;
                        bool shallow=ch.seabed[z*16+from/2]>=-2;
                        while(x<32&&(row&(1u<<x))&&(ch.seabed[z*16+x/2]>=-2)==shallow)++x;
                        ch.waterTiles.push_back({{k.first*32+(x+from)*.5f,-.085f,k.second*32+2*z+(same?1.f:r+.5f)},
                            {float(x-from),.16f,same?2.f:1.f},shallow?Sand:Air});
                    }
                }
            }
            auto wet=[&](int x,int z){
                if(x>=0&&x<32&&z>=0&&z<32)return (coverage[z]&(1u<<x))!=0;
                return seaAt({k.first*32+x+.5f,-.12f,k.second*32+z+.5f});
            };
            // Merge consecutive edges in each direction, including shelves
            // exposed when a player digs a new inlet.
            for(int edge=0;edge<4;++edge)for(int j=0;j<32;++j){
                bool alongX=edge<2;
                int step=edge%2?1:-1;
                auto rim=[&](int i){
                    return alongX?wet(i,j)&&!wet(i,j+step):wet(j,i)&&!wet(j+step,i);
                };
                for(int i=0;i<32;){
                    if(!rim(i)){++i;continue;}
                    int start=i++;while(i<32&&rim(i))++i;
                    float run=(i+start)*.5f,center=j+.5f;
                    V p={k.first*32+(alongX?run:center),.021f,k.second*32+(alongX?center:run)};
                    ch.foamTiles.push_back({p,alongX?V{float(i-start),.02f,.1f}:V{.1f,.02f,float(i-start)},edge});
                }
            }
        }
    }
