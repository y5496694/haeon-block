    if(!w.paused&&y.voyage.active&&!y.inScene()){
        if(s.integer("storyScene")){
            block(0,0,W,44,navy);block(0,755,W,810,navy);
            panel(mid-450,626,mid+450,751,gold);
            text(mid-424,638,s.str("lineName"),19,gold);
            text(mid-424,673,s.str("line2"),22,white);
            text(mid-424,716,s.str("lineNote"),17,cyan);
            text(mid+425,639,s.integer("storyScene")==B::Conversation?"E  대화 계속     우클릭  닫기":"E  다음     K  건너뛰기",16,dim,2);
            if(s.integer("storyScene")>=B::FirstShard&&s.integer("storyScene")<=B::RestorePendant){
                panel(mid-151,62,mid+151,112,red);text(mid,73,"블록 목걸이 조각   "+num(y.tale.total())+" / 300",20,white,1);
            }
        }else if(y.dragon.phase){
            panel(mid-317,25,mid+317,127,red);
            text(mid-295,38,"우주 드래곤    /    "+num(y.dragon.phase)+"단계",22,white);
            text(mid+295,41,num(y.dragon.hp)+" / "+num(y.dragon.maxHp()),18,gold,2);
            bar(mid-295,75,590,float(y.dragon.hp)/y.dragon.maxHp(),red);
            text(mid,93,s.str("bossHint")+"     "+std::to_string(s.num("bossTime")).substr(0,3)+"초",18,s.yes("bossWarning")?gold:cyan,1);
            for(float d:{-1.f,1.f}){
                auto tint=s.yes("bossHit")?red:white;
                block(mid+std::min(7*d,16*d),404,mid+std::max(7*d,16*d),406,tint);
                block(mid-1,405+std::min(7*d,16*d),mid+1,405+std::max(7*d,16*d),tint);
            }
            panel(mid-258,704,mid+258,785,s.yes("bossWarning")?red:cyan);
            text(mid,715,s.yes("bossWarning")?"위험!    공격 범위를 벗어나세요":"WASD  회피     마우스  조준     좌클릭  발사",18,white,1);
            text(mid-237,751,"HP   "+num(y.health),16,white);bar(mid-147,759,375,y.health/100,cyan);
        }else if(!y.bagOpen&&!y.quests.open&&!y.palette&&!y.bigMap){
            auto label=s.str("townAction");
            if(!s.str("riftLabel").empty())label=s.str("riftLabel");
            if(!label.empty()){
                panel(mid-225,506,mid+225,553,gold);text(mid,518,label,18,white,1);
            }
            if(!s.str("townGoal").empty()&&!y.quests.folded&&!s.yes("space")){
                panel(22,342,402,387,cyan);text(36,354,s.str("townGoal"),16,white);
            }
        }
    }