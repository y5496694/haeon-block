// Natural trees span chunk borders. Find only crowns touched by this cut,
// and never let two neighbouring trees suspend each other through foliage.
void settleTrees(){
    if(lostSupports.empty()||!voyage.active)return;
    static constexpr int offsets[][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    auto neighbour=[](Cell a,const int* d){return Cell{a.x+d[0],a.y+d[1],a.z+d[2]};};
    std::set<Cell> roots;
    for(auto cut:lostSupports)for(auto& d:offsets){
        Cell c=neighbour(cut,d);
        auto it=voyage.chunks.find(Voyage::key(c.x,c.z));
        if(it==voyage.chunks.end())continue;
        auto& records=it->second.root;
        auto root=records.find(Voyage::addr(c.x,c.y,c.z));
        if(root!=records.end())roots.insert(root->second);
    }
    std::set<Voyage::Key> dirty;
    for(Cell root:roots){
        std::set<Cell> loose;
        for(int x=root.x-2;x<=root.x+2;++x)for(int z=root.z-2;z<=root.z+2;++z){
            auto it=voyage.chunks.find(Voyage::key(x,z));
            if(it==voyage.chunks.end())continue;
            auto& records=it->second.root;
            for(int y=root.y;y<=root.y+10;++y){
                auto member=records.find(Voyage::addr(x,y,z));
                if(member!=records.end()&&member->second==root)loose.insert({x,y,z});
            }
        }
        vector<Cell> anchored;
        if(voyage.block({root.x,root.y-1,root.z})&&loose.erase(root))anchored.push_back(root);
        // Roots, branches and the crown transmit support in both directions.
        for(size_t j=0;j<anchored.size();++j)for(auto& d:offsets){
            Cell c=neighbour(anchored[j],d);
            if(loose.erase(c))anchored.push_back(c);
        }
        vector<int> detached;
        for(auto c:loose){
            int t=voyage.block(c),mask=voyage.maskAt(c);
            float hp=1-cellWear(c);
            Voyage::cuts(c,mask,[&](Voyage::Cut shape){
                V at=shape.center-up*shape.half.y;
                int kind=t==Voyage::Leaves?LeafCube:!mask?WoodCube:
                    shape.half.y>.75f?SplitLog:shape.half.x>.75f?TwigLog:SmallLog;
                float yaw=kind==SplitLog&&shape.half.x>.75f?90.f:0.f;
                int part=add(J{{"id",nextId()},{"kind",catalog[kind].key},{"at",at.json()},{"hp",hp},
                    {"yaw",yaw}},true);
                // Connect only touching faces from this tree. Adjacent trees
                // and rocks keep their own supports and velocity.
                for(int other:detached)link(other,part);
                detached.push_back(part);
            });
            voyage.change(c,0,0,false);
            dirty.insert(Voyage::key(c.x,c.z));
        }
    }
    for(auto key:dirty)voyage.chunks.at(key).bake(key.first*16,key.second*16);
}

// Rest the boot on the highest terrain under its circular footprint. The
// rounded capsule alone loses support as it rolls over each outside corner.
float treadHeight(const World& w,V feet,size_t first,size_t end,float limit)const{
    float radius=w.player.radius+.002f,top=-1e5f;
    for(size_t i=first;i<end;++i){
        const auto& box=w.physics.bodies[i];
        float y=box.center.y+box.half.y;
        if(y<=top||y>limit||y<feet.y-1.1f)continue;
        V d=feet-box.center;
        if(flat(d-clamp(d,-box.half,box.half)).sq()<radius*radius)top=y;
    }
    return top;
}
void walkTerrace(World& w,V move,size_t first,size_t end){
    auto& h=w.player;
    if(first==end||move.sq()<.00001f)return;
    V ahead=h.feet+move;
    float top=treadHeight(w,ahead,first,end,h.feet.y+1.015f);
    if(top<=h.feet.y+.02f)return;
    // A step cannot lift the player through an overhang or a second riser.
    for(const auto& b:w.physics.bodies){
        if(!b.active||b.center.y-b.half.y>=top+h.height||b.center.y+b.half.y<=top+.005f)continue;
        for(V at:{h.feet,ahead}){
            V local=b.q.inverse()*(at-b.center);
            if(flat(local-clamp(local,-b.half,b.half)).sq()<h.radius*h.radius)return;
        }
    }
    h.feet.y=top;
}
// Physical feet clear the riser immediately. Share a short smoothstep
// transition between the model and the eye, never the collision volume.
float terraceOffset=0;
int terraceTime=0;
void followTerrace(float dy,bool stepped){
    constexpr int duration=8;
    if(stepped&&fabsf(dy)>.19f&&fabsf(dy)<=1.03f){
        terraceOffset-=dy;
        terraceTime=duration;
    }
    if(terraceTime>0){
        float from=smooth(float(terraceTime)/duration);
        --terraceTime;
        terraceOffset*=smooth(float(terraceTime)/duration)/from;
    }
}
