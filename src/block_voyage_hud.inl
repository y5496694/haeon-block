    auto& v=y.voyage;
    auto dark=RGB(6,13,24);
    if(v.cover){
        const float x=W*.079f,unit=std::min(7.7f,W*.42f/72.f);
        static constexpr float glyphs[][4]={
            {2,0,5,2},{0,3,9,2},{1,6,7,2},{1,8,2,4},{6,8,2,4},{1,12,7,2},{10,1,2,14},{12,7,2,2},{14,0,2,16},
            {20,0,11,2},{20,2,2,3},{29,2,2,3},{20,5,11,2},{24,7,3,2},{18,9,15,2},{20,12,3,4},{22,14,10,2},
            {40,0,3,6},{50,0,3,6},{43,1,7,2},{43,4,7,2},{39,7,15,1.6f},{40,9.5f,13,1.5f},{50,11,3,1},{40,12,13,1.5f},{40,13.5f,3,1},{40,14.5f,13,1.5f},
            {56,0,9,2},{62,2,3,1.5f},{56,3.5f,9,2},{56,5.5f,3,1.5f},{56,7,9,2},{66,3.5f,3,2},{69,0,3,10},{58,11,14,2},{69,13,3,3}
        };
        for(int pass=0;pass<3;++pass)for(auto& r:glyphs){
            float l=x+r[0]*unit,t=232+r[1]*unit;
            bool warm=r[0]>=39;
            float pad=pass==0?unit*.67f:0;
            float depth=pass==2?0:unit*.87f;
            block(l-pad,t-pad,l+r[2]*unit+pad,t+r[3]*unit+depth+pad,pass==0?navy:pass==1?(warm?RGB(204,78,31):RGB(102,143,158)):warm?gold:RGB(255,253,228));
        }
        float width=std::min(350.f,W*.38f);
        for(int i=0;i<3;++i){
            float t=431+i*86.f;
            block(x,t,x+width,t+74,i?RGB(7,21,39):RGB(203,77,24));
            block(x,t,x+width,t+68,i==2?RGB(17,90,98):i?navy:gold);
            text(x+26,t+17,i==2?"멀티 생존":i?"창의 모드":"서바이벌",25,i?white:navy);
            text(x+width-21,t+22,i==2?"3":i?"2":"Enter",17,i?dim:navy,2);
        }
        text(W-36,27,"F11   전체 화면",16,white,2,false,true);
        text(x,722,w.message.empty()?"F9   이어하기":w.message,18,white,0,false,true);
    }else if(v.panel<13){
        block(0,0,W,810,dark);
        int atlas=v.panel/4;
        static int cached=-1;
        static Pixels art{};
        if(cached!=atlas){
            auto file=std::to_string(atlas)+".png";
            auto source=w.folder/"assets"/"story"/file;
            if(!fs::exists(source))source=w.folder.parent_path()/"story"/file;
            if(!fs::exists(source))source=fs::path("story")/file;
            if(fs::exists(source)){
                art=decodeImage(bytesOf(source));
                for(size_t i=0;i<art.data.size();i+=4)std::swap(art.data[i],art.data[i+2]);
                cached=atlas;
            }
        }
        float widePic=std::min(W-50,1066.f),high=widePic*9/16,left=mid-widePic*.5f;
        if(cached==atlas){
            BITMAPINFO info{};
            auto& head=info.bmiHeader;
            head.biSize=sizeof(head);head.biWidth=art.w;head.biHeight=-art.h;
            head.biPlanes=1;head.biBitCount=32;head.biCompression=BI_RGB;
            int across=atlas==3?1:2,pw=art.w/across,ph=art.h/across;
            int mode=SetStretchBltMode(dc,HALFTONE);
            SetBrushOrgEx(dc,0,0,nullptr);
            StretchDIBits(dc,x(left),x(354-high*.5f),x(widePic),x(high),pw*(v.panel%across)+4,
                ph*(across-1-(v.panel/2)%across)+4,pw-8,ph-8,art.data.data(),&info,DIB_RGB_COLORS,SRCCOPY);
            SetStretchBltMode(dc,mode);
        }
        text(left,20,"항해 일지    /    2046",18,gold);
        text(left+widePic,20,num(float(v.panel+1))+"    /    13",18,dim,2);
        for(int j=0;j<13;++j){
            float a=widePic/13.f;
            block(left+a*j,661,left+a*(j+1)-3,665,j<=v.panel?gold:slate);
        }
        string caption=v.caption();auto newline=caption.find('\n');
        text(mid,newline==string::npos?698:681,caption.substr(0,newline),23,white,1);
        if(newline!=string::npos)text(mid,716,caption.substr(newline+1),23,white,1);
        text(mid,768,"클릭 / Space  다음 컷        K  건너뛰기        Esc  설정",16,dim,1);
    }else if(!v.playing()){
        float lid=54*(1-v.beat(31.f,35.75f));
        block(0,0,W,lid,dark);block(0,810-lid,W,810,dark);
        if(!v.caption().empty())text(mid,766,"해온   "+v.caption(),22,white,1);
        text(W-27,19,"K   건너뛰기",15,dim,2);
    }
