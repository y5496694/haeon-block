    if(!w.local.empty()&&s.yes("multiplayer")&&!w.paused){
        if(!y.bigMap&&!y.bagOpen&&!y.quests.open&&y.zoom<.05f){
            if(y.driver<0&&y.rowing<0)text(mid,23,s.integer("respawnShield")?"부활 보호  "+num(ceilf(s.num("respawnShield")/60))+"초  ·  공격하면 해제":
                "멀티 생존    "+num(s.num("population"))+"명    ·    F6  거래",17,cyan,1,false,true);
            auto camera=w.camera();
            for(auto& [id,peer]:w.remote.fields()){
                if(id==w.local)continue;
                V d=vec(peer.at("at"))+up*3.48f-camera.eye;
                float depth=dot(d,camera.forward);
                if(depth<.1f||depth>52)continue;
                float unit=405.f/(tanf(.5f*camera.fov*rad)*depth);
                float px=mid+dot(d,camera.horizontal)*unit,py=405.f-dot(d,camera.vertical)*unit;
                if(px<40||px>W-40||py<58||py>743)continue;
                text(px,py,peer.str("name"),16,cyan,1,false,true);
            }
        }
        if(w.incomingTrade.object()){
            auto& t=w.incomingTrade;
            bool receive=t.str("to")==w.local;
            string who=w.remote.at(t.str(receive?"from":"to")).str("name");
            panel(mid-285,62,mid+285,211,gold);
            text(mid,75,who+(receive?"님의 제안":"님에게 제안 중")+"   ·   "+num(t.num("seconds"))+"초",17,gold,1);
            string sent=t.str("label")+" ×"+std::to_string(t.integer("qty"));
            string cost=t.integer("price")?t.str("cost")+" ×"+std::to_string(t.integer("price")):"없음";
            text(mid,107,"받기    "+(receive?sent:cost),19,cyan,1,false,false,530);
            text(mid,137,"보내기    "+(receive?cost:sent),19,white,1,false,false,530);
            text(mid,175,receive?"F7  수락      F8  거절":"F8  제안 취소",18,gold,1);
        }else if(w.marketOpen){
            panel(mid-314,193,mid+314,597,cyan);
            text(mid,210,"탐험가 거래",26,white,1);
            string name=w.marketTarget.empty()?"6m 안에 탐험가가 없습니다":!w.marketInRange?
                "상대가 멀어졌습니다  ·  좌우 키로 다시 선택":w.remote.at(w.marketTarget).str("name");
            text(mid,264,"◀    "+name+"    ▶",18,w.marketInRange?cyan:orange,1);
            int k=w.marketSlot,left=k<0?y.tale.coins:y.stock[k];
            text(mid,316,"보내기    "+B::lootTitle(k)+" ×"+std::to_string(w.marketQty)+"    /    보유 "+std::to_string(left),21,left?white:orange,1,false,false,584);
            string cost=B::lootTitle(w.marketWant)+" ×"+std::to_string(w.marketPrice);
            text(mid,359,"받기    "+cost+(w.marketPrice?"":"   ·   선물"),21,gold,1,false,false,584);
            text(mid,423,"↑ ↓  보낼 물품     Page Up / Down  보낼 수량",17,dim,1);
            text(mid,453,"[  ]  받을 물품      + −  받을 수량      Backspace  코인",17,dim,1);
            text(mid,483,"Shift  10씩 조절      ← →  상대 변경",17,dim,1);
            bool same=w.marketPrice&&w.marketWant==k;
            text(mid,540,same?"받을 품목을 바꾸거나 수량을 0으로 설정하세요":
                !left?"보낼 물품을 선택하세요":w.marketInRange?"Enter  제안 보내기         Esc  취소":"Esc  취소",
                19,same||!left?orange:cyan,1);
        }
    }
