// Creative scenery is stored as terrain until it loses support. Search only
// the components touching a cut. A path to an intact foundation ends a search.
void settleYard(){
    using S=Voyage;
    if(voyage.active||lostSupports.empty())return;
    auto category=[](int t){
        if(t==S::Wood||t==S::Leaves)return 1;
        if(t==S::Rock||t==S::Sand||t==S::Ice||mineral(t))return 2;
        return 3;
    };
    auto loaded=[&](Cell c){return voyage.chunks.contains(S::key(c.x,c.z));};
    std::set<S::Key> dirty;
    std::set<Cell> fixed;
    vector<Cell> queue;
    auto around=[&](Cell c){
        for(int axis:S::axes)for(int sign:{1,-1})queue.push_back(S::adjacent(c,axis,sign));
    };
    for(auto c:lostSupports)around(c);
    for(size_t cursor=0;cursor<queue.size();++cursor){
        Cell first=queue[cursor];
        int type=voyage.block(first);
        if(!type||first.y<=S::base||!loaded(first)||fixed.contains(first))continue;
        int group=category(type);
        auto owner=voyage.grove.find(first);
        vector<Cell> region{first};
        std::set<Cell> seen{first};
        bool anchored=false;
        for(size_t k=0;k<region.size()&&!anchored;++k){
            Cell c=region[k],below=S::adjacent(c,4,-1);
            int foot=voyage.block(below);
            if(c.y<=S::base||fixed.contains(c)){anchored=true;break;}
            // Loose rocks have no side bonds. Tree crowns may transfer a
            // load to a trunk but never hang from the side of a building.
            if(foot&&(group==2||category(foot)!=group)){anchored=true;break;}
            if(group==2)continue;
            if(foot&&c.y<=0){
                Cell support=below;
                while(support.y>S::base&&voyage.block(support))--support.y;
                if(support.y==S::base){anchored=true;break;}
            }
            for(int axis:S::axes)for(int sign:{-1,1}){
                Cell next=S::adjacent(c,axis,sign);
                if(!loaded(next)){anchored=true;break;}
                int t=voyage.block(next);
                if(!t||category(t)!=group)continue;
                if(group==1&&owner!=voyage.grove.end()){
                    auto tree=voyage.grove.find(next);
                    if(tree==voyage.grove.end()||tree->second!=owner->second)continue;
                }
                if(seen.insert(next).second)region.push_back(next);
            }
        }
        if(anchored){fixed.insert(seen.begin(),seen.end());continue;}
        std::map<Cell,int> freed;
        for(Cell c:region){
            int t=voyage.block(c);
            int kind=mineral(t)?CoalOre+t-S::CoalRock:oreDrop(t);
            if(!terrainType(kind))continue;
            int id=add(J{{"id",nextId()},{"kind",catalog[kind].key},
                {"at",(c.center()-up).json()},{"hp",1-cellWear(c)}},true);
            freed[c]=id;
            voyage.change(c,0,0,false);
            dirty.insert(S::key(c.x,c.z));
            Cell above=S::adjacent(c,4,1);
            fixed.erase(above);queue.push_back(above);
        }
        if(group!=2)for(auto [c,id]:freed)for(int axis:S::axes){
            auto b=freed.find(S::adjacent(c,axis,1));
            if(b!=freed.end()){
                if(group==1)link(id,b->second);
                else fasten(id,b->second,Bond::Glue);
            }
        }
    }
    for(auto key:dirty)voyage.chunks.at(key).bake(key.first*16,key.second*16);
    lostSupports.clear();
}

// Castle sections keep their combat identities. Only unsupported sections
// move, so drawing, projectile cover and character contacts agree after a fall.
void settleFort(World& w){
    if(voyage.active||fort.empty())return;
    for(auto& m:fort){
        if(m.hp<=0||m.kind==RaidSwitch)continue;
        float bottom=m.center.y-m.half.y,rest=0;
        if(m.kind==Gate){
            rest=-100;
            for(const auto& post:fort)if(post.kind==Tower&&post.hp>0&&
               fabsf(post.center.z-m.center.z)<.1f&&fabsf(post.center.x-m.center.x)<=m.half.x+post.half.x+.01f)
                rest=std::max(rest,post.center.y-post.half.y+7.f);
            if(rest>=bottom-.001f){m.fall=0;continue;}
        }
        if(!terrainEnabled()||voyage.edits.empty())rest=std::max(rest,0.f);
        else{
            if(m.kind!=Gate)rest=-100;
            int x0=Voyage::cell(m.center.x-m.half.x+.01f),x1=Voyage::cell(m.center.x+m.half.x-.01f);
            int z0=Voyage::cell(m.center.z-m.half.z+.01f),z1=Voyage::cell(m.center.z+m.half.z-.01f);
            if(!voyage.chunks.contains(Voyage::key(x0,z0))||!voyage.chunks.contains(Voyage::key(x1,z1)))continue;
            for(int z=z0;z<=z1&&rest<bottom-.001f;++z)for(int x=x0;x<=x1;++x){
                float y=terrainHeight({x*2.f+1,bottom,z*2.f+1});
                rest=std::max(rest,y);
                if(rest>=bottom-.001f)break;
            }
        }
        if(rest>=bottom-.001f){m.fall=0;continue;}
        for(auto& b:parts)if(b.alive){
            float top=b.p.y+b.spec().h;
            if(top>bottom+.01f||top<rest)continue;
            auto e=b.half();
            if(fabsf((b.q()*right).z)>.7f)std::swap(e.x,e.z);
            if(fabsf(b.p.x-m.center.x)<e.x+m.half.x&&fabsf(b.p.z-m.center.z)<e.z+m.half.z)rest=top;
        }
        m.fall=std::min(70.f,m.fall+w.physics.gravity*dt);
        m.center.y=std::max(rest,bottom-m.fall*dt)+m.half.y;
        if(m.center.y<=rest+m.half.y+.001f)m.fall=0;
    }
}
