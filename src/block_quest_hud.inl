    if(!s.integer("storyScene")&&!y.dragon.phase&&y.voyage.hasGuide()&&!w.paused&&!y.bigMap&&!y.bagOpen&&!y.palette){
        const auto& log=y.quests;
        int index=log.current;
        auto book=[&](float x,float top){
            block(x,top,x+52,top+52,navy);
            block(x+10,top+6,x+41,top+46,gold);
            block(x+12,top+36,x+40,top+44,white);
            block(x+12,top+6,x+42,top+38,orange);
            block(x+12,top+6,x+16,top+38,slate);
            block(x+20,top+20,x+37,top+25,white);
            block(x+26,top+14,x+31,top+31,white);
            block(x+31,top+39,x+36,top+48,red);
        };
        if(log.open&&s.integer("townPage",-1)>=0){
            float l=mid-481,r=mid+481;
            panel(l,78,r,731,cyan);book(l+19,94);
            text(l+85,99,s.str("townTitle"),23,white);
            text(l+85,138,"목걸이 조각   "+num(y.tale.total())+" / 300      "+s.str("shardList"),16,gold);
            text(r-24,107,"K  /  Esc    닫기",17,dim,2);
            bar(l+26,168,910,y.tale.total()/300.f,cyan);
            for(int i=0;i<8;++i){
                string k=num(i),step=s.str("townStep"+k);float t=194+i*58;
                bool active=s.integer("trailRow",-1)==i;
                bool selectable=step!="완료"&&step!="잠김";
                block(l+22,t,r-22,t+53,active?RGB(30,82,90):slate);
                if(active)block(l+22,t,l+28,t+53,gold);
                text(l+38,t+14,num(i+1),16,selectable?cyan:dim);
                text(l+65,t+14,step,16,step=="진행 중"?gold:step=="보상 받기"?cyan:dim);
                text(l+159,t+14,s.str("townWho"+k),17,white);
                if(active)text(r-105,t+14,"추적 중",16,gold,2);
                text(l+308,t+14,s.str("townWhat"+k),16,step=="완료"?dim:white);
                text(r-45,t+14,s.str("townPay"+k),17,gold,2);
            }
            text(mid,680,"‹   휠로 마을 전환     ·     클릭 또는 1~8  추적 / 해제      "+num(y.tale.page+1)+" / "+num(s.integer("townCount"))+"   ›",18,cyan,1);
        }else if(log.open){
            float l=mid-481,r=mid+481;
            panel(l,78,r,731,gold);book(l+19,94);
            text(l+81,98,"불시착 가이드",26,white);
            text(l+82,134,"퀘스트   "+num(index)+" / "+num(B::questCount),16,cyan);
            text(r-24,107,"K  /  Esc    닫기",17,dim,2);
            if(s.integer("townCount"))text(mid+53,119,"휠  ›  마을 의뢰    "+num(s.integer("jobsActive"))+" 진행 중",19,gold,1);
            bar(l+26,168,910,float(index)/B::questCount,cyan);
            for(int i=0;i<B::questCount;++i){
                int rows=(B::questCount+1)/2;
                float x=l+24+(i/rows)*464,top=190+(i%rows)*59;
                bool now=i==index,done=i<index;
                auto& q=B::journal[i];
                if(now){block(x,top,x+449,top+56,slate);block(x,top,x+4,top+56,gold);}
                block(x+9,top+8,x+47,top+47,now?gold:done?cyan:slate);
                text(x+28,top+17,num(i+1),17,done||now?navy:white,1);
                text(x+59,top+5,q.title,19,now?gold:done?cyan:white);
                text(x+59,top+32,q.hint,15,now?white:dim);
                if(now||done)text(x+437,top+7,done?"완료":"진행 중",15,done?cyan:gold,2);
            }
        }else if(y.zoom<.5f){
            float x=22,top=222;
            if(!log.folded){
                string progress=s.num("questGoal")>1?"   "+num(s.num("questNow"))+" / "+num(s.num("questGoal")):"";
                block(x,top,x+357,top+77,navy);
                text(x+58,top+7,s.str("questTitle")+progress,18,gold);
                text(x+58,top+33,s.str("questHint"),15,white);
                text(x+58,top+55,"Alt + 클릭  접기    K  전체",13,dim);
            }
            book(x,top);
            if(log.folded)text(x+25,top+33,"K",13,navy,1);
            auto line=log.speech();
            if(y.voyage.playing()&&!line.empty()&&!s.yes("swim")&&!y.painTicks)
                text(mid,597+6*(1-sat(log.age/10.f)),"해온   "+line,20,white,1,false,true);
        }
    }
