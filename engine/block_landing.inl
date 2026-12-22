    // Absolute time keeps the animation and camera deterministic across saves.
    bool cover=false,portraitCover=false;
    static constexpr int landingFrames=36*60;
    float beat(float begin,float end)const{return smooth((t()-begin)/(end-begin));}
    bool hasGuide()const{return active&&(playing()||(panel==13&&clock>=31*60));}
    string caption()const{
        if(panel<13)return script[panel];
        if(panel!=13)return "";
        struct Cue {float start,end;const char* line;};
        static constexpr Cue lines[]={
            {8.75f,11.15f,"이런.. 여기가 대체 어디야..?"},
            {11.45f,14.62f,"세상이 블록으로 되어있네? 이런 행성도 있었나?"},
            {15.2f,17.95f,"아니 잠만, 내 몸은 왜 이래?"},
            {17.98f,20.86f,"내 몸은 멀쩡한데 왜 이건…? 아들이 준 건데…"},
            {21.05f,23.77f,"그래도 불시착한 거니, 탐색을 좀 해야겠어."},
            {27.15f,29.55f,"그래도 이건 멀쩡하네."}
        };
        for(auto& cue:lines)if(t()>=cue.start&&t()<cue.end)return cue.line;
        return "";
    }
    V landingFeet()const{
        V p=mix(V{5.6f,floorY,-7.55f},V{5.6f,floorY,-2.8f},beat(5.55f,8.69f));
        p.z+=.43f*beat(15.3f,15.7f);
        p=mix(p,V{5.6f,floorY,-4.86f},beat(23.35f,24.93f));
        p.z+=.56f*beat(26.15f,27.1f);
        return mix(p,pos,beat(31,35.42f));
    }
    void landingCamera(Camera& c)const{
        V p=landingFeet();
        float stand=beat(7.87f,9.15f),close=beat(9.18f,11.2f),shock=beat(14.6f,15.38f)-beat(17.38f,18.62f);
        float search=beat(22.15f,24.68f),book=beat(25.8f,27.45f);
        V eye=p+V{1.35f-2.27f*close+1.21f*shock,1.09f+1.05f*stand+.45f*shock,5.f-2.13f*close+.53f*shock};
        V focus=p+up*(.82f+.77f*stand+.41f*close-.12f*shock);
        eye=mix(eye,p+V{3.84f,2.15f,2.1f},search);
        focus=mix(focus,p+V{0,1.31f,-.54f},search);
        eye=mix(eye,p+V{1.07f,2.25f,2.88f},book);
        focus=mix(focus,p+V{0,1.8f,-.18f},book);
        float loss=beat(17.3f,18.36f)-beat(20.21f,21.48f);
        eye=mix(eye,p+V{-.60f,2.43f,2.31f},loss);
        focus=mix(focus,p+V{0,1.93f,.64f},loss);
        float entry=beat(5.8f,7.05f),out=beat(30.41f,35.94f);
        // End on the normal over-the-shoulder gameplay camera.
        V target=pos+up*1.7f+right*1.96f;
        c.eye=mix(mix(V{7,10,13},eye,entry),target-Q::euler(look)*front*6.8f,out);
        focus=mix(mix(ship(),focus,entry),target,out);
        if(cover){
            c.eye=p+V{-1.34f,1.95f,4.86f};
            focus=p+V{-1.94f,1.55f,0};
            if(portraitCover){c.eye=p+V{-1.25f,2.17f,5.76f};focus=p+up*1.62f;}
        }
        c.forward=(focus-c.eye).unit();
        c.horizontal=cross(c.forward,up).unit();c.vertical=cross(c.horizontal,c.forward);
        c.fov=65-10*entry-7*close*(1-search)-6*book*(1-out);
        c.farPlane=175+115*out;
    }
