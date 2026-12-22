// Only materialize a sample on first use. It is a normal persistent build:
// re-entering must not duplicate it, undo edits or repair failed components.
void visitVehicle(World& w,int choice){
    auto& list=w.data.at("blocks").at("garage");
    require(!voyage.active&&choice>=0&&choice<int(list.size()),"창의 모드에서만 시승할 수 있어요");
    require(grip<0&&driver<0&&rowing<0&&!bagOpen&&!palette,"들고 있는 부품을 놓고 하차해 주세요");
    const auto& spec=list[choice];
    string id=spec.str("seat");
    int at=index(id);
    if(at<0){
        require(spec.at("parts").size()>0,"기존 탈것의 제어석이 없습니다");
        int first=size();
        size_t oldBonds=bonds.size(),oldWires=wires.size();
        // Append only. Roll back the appended suffix if the bay is occupied.
        try{
            for(auto& obj:spec.at("parts").items()){
                require(index(obj.str("id"))<0,"이 시승차의 부품이 남아 있어요");
                int i=add(obj,true);
                require(!blocked(parts[i],i),"시승 위치에 다른 블록이 있어요");
                for(int j=first;j<i;++j)link(j,i);
            }
            at=get(id);
            for(auto& obj:spec.at("wires").items())cable(at,get(obj.text()));
            auto g=groups(),net=groups(true);
            auto c=bus(at,g,net);
            require((c.gears&(1<<spec.integer("gear")))!=0,"부품 결합과 배선을 확인하세요");
        }catch(...){
            wires.resize(oldWires);bonds.resize(oldBonds);parts.resize(first);
            throw;
        }
    }
    require(!parts[at].orbit,"궤도에 있는 기체입니다");
    require(!reservedSeats.contains(at),"다른 사람이 시승하고 있어요");
    w.player.feet=parts[at].p+up*2.f;
    w.player.velocity=knock={};
    pushing=-1;
    joinAnchor.clear();
    seat(w,at,true);
    auto g=groups(),net=groups(true);
    auto c=bus(at,g,net);
    int mode=spec.integer("gear");
    if(c.gears&(1<<mode)){
        if(c.gear!=mode)shiftGear(w,mode);
        if(!bus(at,g,net).manual)switchOn(at,true);
        note(w,spec.str("label")+"  ·  "+gearNames[mode]);
    }else note(w,"고장과 배선을 확인하세요 · 망치로 수리");
}
