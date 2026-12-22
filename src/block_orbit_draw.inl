    // The flight camera uses a local origin. Project the port into the same
    // frustum as the rift, preserving apparent size while crossing the shell.
    if(w.state.yes("space")&&!w.state.str("dockShip").empty()){
        int wing=y.index(w.state.str("dockShip"));
        if(y.live(wing)){
            const auto& flight=y.parts[wing];
            int body=flight.nav.nearest();
            V delta=flight.nav.portDelta(body);
            float distance=delta.len();
            V radial=flight.nav.relative(body);
            V closest=radial-delta.unit()*std::clamp(dot(radial,delta.unit()),0.f,distance);
            if(closest.sq()>B::planets[body].radius*B::planets[body].radius){
                int tint=body==1?Amber:body==2?Plum:body==3?Bright:Glow;
                part.farRange=1400;
                V at=flight.p+delta.unit()*std::clamp(distance,130.f,850.f);
                M hub=M::pose(at,Q::euler({-31,0,9}),one*std::clamp(850.f/std::max(distance,1.f),.043f,1.f));
                frame=hub;
                cyl(Ink,{},47,16);
                cyl(tint,up*7,49,2);
                cyl(Alloy,up*13,28,12);
                cyl(Mint,up*20,17,3);
                cyl(Steel,up*34,2,29);
                box(Hot,up*49,one*3);
                hoop(Steel,{},165);
                hoop(tint,up*3,162);
                hoop(Alloy,-up*4,148);
                for(int i=0;i<8;++i){
                    frame=hub*M::pose({},Q::axis(up,i*tau/8));
                    box(Steel,{0,0,49},{12,7,61});
                    box(tint,{0,3.6f,49},{2,.4f,58});
                    box(Alloy,{0,0,78},{21,11,16});
                    box(Ink,{0,4,85},{19,4,3});
                    box(Bright,{0,4,87},{16,1,1});
                    if(distance>5500)continue;
                    for(float sign:{-1.f,1.f}){
                        float h=14+7*(i%3);
                        box(Ivory,{sign*8,h*.5f,65},{6,h,8});
                        box(tint,{sign*8,h,65},{6,1,8});
                    }
                    if(i%2){
                        box(Alloy,{0,0,104},{2,3,44});
                        for(float s:{-1.f,1.f})for(int n=0;n<4;++n){
                            box(DarkBlue,{s*11,0,95+9.f*n},{19,1,8});
                            box(Blue,{s*11,.6f,95+9.f*n},{18,.4f,.6f});
                        }
                    }
                }
                // The freighter occupies the east berth. Match the cargo
                // colours and engine layout of its walkable deck.
                frame=hub*M::pose({99,0,0});
                box(DarkBlue,{}, {24,11,44});
                box(Ivory,{0,4,-11},{27,10,19});
                box(Amber,{0,6,-21},{23,3,1.1f});
                box(Ink,{0,10,-13},{16,5,12});
                box(Glow,{0,11,-19},{14,2,1});
                for(float side:{-1.f,1.f}){
                    box(Orange,{12*side,0,0},{5,8,34});
                    cyl(Steel,{7*side,1,22},9,9,{90,0,0});
                    cyl(Glow,{7*side,1,27},6.5f,2,{90,0,0});
                    for(int n=0;n<3;++n)
                        box(n==1?Alloy:Orange,{side*7,6,3+6.f*n},{7,6,5.5f});
                }
                part.farRange=0;frame={};
            }
        }
    }
    if(y.voyage.orbital){
        using Port=B::Voyage;
        V gate=Port::airlock(),core=Port::concourse();
        float t=w.frame/60.f;
        int tint=y.voyage.planet==1?Amber:y.voyage.planet==2?Plum:y.voyage.planet==3?Bright:Glow;
        frame=M::pose(gate);
        hoop(Bright,{0,.06f,0},5.6f);
        hoop(Glow,{0,.08f,0},4.8f);
        for(float side:{-1.f,1.f}){
            V foot{side*5.5f,0,3};
            box(Steel,foot+up*5,{1.8f,10,1.8f});
            box(Glow,foot+V{0,5,-.95f},{.37f,9,.17f});
            box(Bright,foot+up*10,one*1.32f);
            box(Ivory,{side*3.6f,10,3},{5.8f,1.6f,2},{0,0,-side*26});
        }
        box(Glow,{0,11.25f,3},{3.25f,1.7f,2.2f});
        localLight({gate+up*4,{.2f,2.5f,4.3f},up,9,-2});
        V pier=Port::freightPad();
        frame=M::pose(pier);
        hoop(Amber,{0,.06f,0},5.6f);
        hoop(Bright,{0,.08f,0},4.8f);
        for(float side:{-1.f,1.f}){
            box(Orange,{side*5.6f,2,3.8f},{1.1f,4,1.4f});
            box(Amber,{side*5.6f,4.4f,3.8f},{.73f,.86f,.73f});
        }
        localLight({pier+up*4,{4.1f,1.78f,.41f},up,10,-2});
        localLight({Port::freightDesk()+V{0,3.1f,3.5f},{2.8f,2.f,1.5f},up,9,-2});
        for(float x:{-14.f,14.f})
            localLight({core+V{x,3.5f,-9},{2.1f,1.86f,1.52f},up,8,-2});
        // Engine bells and a rotating communications dish above the bridge.
        frame=M::pose({99,26,1});
        for(float side:{-1.f,1.f}){
            cyl(Ink,{side*6,1,26},7,7,{90,0,0});
            cyl(Orange,{side*6,1,28},7.4f,1,{90,0,0});
            cyl(Glow,{side*6,1,29.6f},5.8f,.35f,{90,0,0});
            box(Orange,{side*13.2f,2,0},{1.6f,3,31});
            box(Amber,{side*14.04f,2,0},{.23f,.53f,28});
        }
        frame=M::pose({99,42,-17},Q::axis(up,t*.36f));
        cyl(Alloy,up*2,1.4f,4);
        hoop(Bright,up*5,6.6f,{45,0,0});
        box(Amber,up*5,one*1.4f,{30,30,0});
        frame=M::pose(core);
        for(int i=0;i<4;++i){
            frame=M::pose(core,Q::axis(up,i*tau/4));
            for(float side:{-1.f,1.f})for(float z:{14.f,31.f,48.f,67.f}){
                V p{side*8,0,z};
                box(Ink,p+up*2.5f,{.66f,5,.66f});
                box(Ivory,p+up*5,{1.1f,.7f,1.1f});
                box(tint,p+up*6,{.67f,1.7f,.67f});
                box(Steel,p+up*7,{.9f,.45f,.9f});
                localLight({frame*(p+up*5),{.64f,1.8f,3.7f},up,10,-2});
            }
        }
        V beacon=core+up*(9+.4f*sinf(t));
        frame=M::pose(beacon,Q::axis(up,t*.42f));
        hoop(tint,{},9,{28,0,0});hoop(Amber,{},7.3f,{0,0,67});
        box(Bright,{},one*2.8f,{35,30,45});
        for(int n=0;n<4;++n){
            float a=t*.8f+n*tau/4;
            box(n%2?Sun:Lagoon,{cosf(a)*5,sinf(a)*1.9f,sinf(a)*5},one*1.1f,{0,45,45});
        }
        localLight({beacon-up*3,{1.5f,2.8f,4.2f},up,13,-2});
        frame={};
    }
