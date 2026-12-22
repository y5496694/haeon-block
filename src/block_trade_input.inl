    auto& session=*w.yard;
    if(session.driver>=0||session.rowing>=0){
        w.marketOpen=false;pressed(VK_F6);
    }else if(w.incomingTrade.object()){
        w.marketOpen=false;
        int ticket=w.incomingTrade.integer("ticket");
        if(pressed(VK_F7)&&w.incomingTrade.str("to")==w.local)
            w.pendingTrade=J{{"ticket",ticket},{"accept",true}};
        if(pressed(VK_F8))w.pendingTrade=J{{"ticket",ticket},{"cancel",true}};
        pressed(VK_F6);
    }else if(pressed(VK_F6)){
        w.marketOpen=!w.marketOpen;
        w.marketPrice=0;w.marketQty=1;w.marketWant=BlockYard::purseKind;w.marketTarget.clear();
        int item=session.hot[session.activeSlot];
        w.marketSlot=item<BlockYard::Count?item:BlockYard::purseKind;
    }
    if(w.marketOpen){
        dx=dy=scroll=0;
        vector<string> peers;
        for(auto& [id,p]:w.remote.fields())
            if(id!=w.local&&!p.yes("seat")&&(vec(p.at("at"))-w.player.feet).sq()<=36)peers.push_back(id);
        // Never redirect a composed offer when the target leaves or the list changes.
        int count=int(peers.size()),direction=int(pressed(VK_RIGHT))-int(pressed(VK_LEFT));
        int peerIndex=int(std::find(peers.begin(),peers.end(),w.marketTarget)-peers.begin());
        if(count&&(direction||w.marketTarget.empty())){
            if(peerIndex==count)peerIndex=direction<0?count-1:0;
            else peerIndex=(peerIndex+direction+count)%count;
            w.marketTarget=peers[peerIndex];
        }
        w.marketInRange=peerIndex<count;
        vector<int> goods{BlockYard::purseKind};
        for(int i=0;i<BlockYard::Count;++i)if(session.stock[i]>0)goods.push_back(i);
        int index=int(std::find(goods.begin(),goods.end(),w.marketSlot)-goods.begin());
        int change=int(pressed(VK_DOWN))-int(pressed(VK_UP));
        if(change){
            w.marketQty=1;
            int n=int(goods.size());
            w.marketSlot=goods[(n+index+change)%n];
        }
        int available=w.marketSlot<0?session.tale.coins:session.stock[w.marketSlot];
        int step=held[VK_SHIFT]?10:1;
        w.marketQty=std::clamp(w.marketQty+step*(int(pressed(VK_PRIOR))-int(pressed(VK_NEXT))),1,std::max(1,available));
        w.marketPrice=std::clamp(w.marketPrice+step*(int(pressed(VK_OEM_PLUS)||pressed(VK_ADD))-
            int(pressed(VK_OEM_MINUS)||pressed(VK_SUBTRACT))),0,100000000);
        int request=step*(int(pressed(VK_OEM_6))-int(pressed(VK_OEM_4)));
        if(request){
            int n=1+int(BlockYard::Count),i=w.marketWant<0?0:w.marketWant+1;
            i=(i+request+n)%n;
            w.marketWant=i?i-1:BlockYard::purseKind;
            if(!w.marketPrice)w.marketPrice=1;
        }
        if(pressed(VK_BACK))w.marketWant=BlockYard::purseKind;
        bool valid=!w.marketPrice||w.marketWant!=w.marketSlot;
        if(pressed(VK_RETURN)&&available&&w.marketInRange&&valid){
            w.pendingTrade=J{{"to",w.marketTarget},{"kind",w.marketSlot},{"qty",w.marketQty},
                             {"want",w.marketWant},{"price",w.marketPrice}};
            w.marketOpen=false;
        }
        pressed(VK_LBUTTON);pressed(VK_RBUTTON);pressed(VK_TAB);
        return {};
    }
