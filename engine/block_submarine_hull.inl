                // Studded deck, armoured ballast tanks and a recessed screw.
                box(Rubber,{0,.5f,0},{3.5f,.91f,7.28f});
                box(m,{0,1.14f,0},{3.9f,1.34f,7.74f});
                box(Steel,{0,1.83f,0},{3.94f,.22f,7.86f});
                box(m,{0,1.95f,0},{3.97f,.10f,7.97f});
                if(!joined.nose){
                    box(DarkBlue,{0,1.02f,-3.84f},{3.18f,1.12f,.33f});
                    box(Glass,{0,1.13f,-4.01f},{1.71f,.51f,.07f});
                    for(float sign:{-1.f,1.f}){
                        cyl(Alloy,{sign*1.24f,1.09f,-4.01f},.58f,.2f,{90,0,0});
                        cyl(b.on?Bright:Foam,{sign*1.24f,1.09f,-4.13f},.4f,.04f,{90,0,0});
                    }
                    if(b.on){
                        V lamp=frame*V{0,1.14f,-4.38f};
                        localLight({lamp,{2.9f,5.1f,6.2f},(frame*V{0,.9f,-5.38f}-lamp).unit(),21,.58f});
                    }
                }
                for(float sign:{-1.f,1.f}){
                    if(sign<0?joined.left:joined.right)continue;
                    box(Ink,{sign*1.969f,.73f,0},{.18f,.39f,7.29f});
                    box(Ivory,{sign*2.065f,.8f,0},{.048f,.084f,6.86f});
                    for(float z:{-3.f,3.f}){
                        box(m,{sign*2.07f,.65f,z},{.79f,.16f,1.24f},{b.pitch,0,0});
                        box(Steel,{sign*2.47f,.65f,z},{.079f,.2f,1.23f},{b.pitch,0,0});
                    }
                    for(int j=-2;j<=2;++j){
                        cyl(Ink,{sign*1.967f,1.34f,j*1.27f},.64f,.15f,{0,0,90});
                        cyl(b.on?Glow:Glass,{sign*2.056f,1.34f,j*1.27f},.44f,.052f,{0,0,90});
                        hoop(Alloy,{sign*2.091f,1.34f,j*1.27f},.48f,{0,0,90});
                    }
                }
                if(!joined.tail){
                    box(Ink,{0,1.04f,3.90f},{3.32f,1.21f,.22f});
                    cyl(Steel,{0,.95f,4.0f},1.57f,.23f,{90,0,0});
                    cyl(Rubber,{0,.95f,4.12f},1.35f,.07f,{90,0,0});
                    for(int j=0;j<3;++j){
                        Q q=Q::axis(-front,b.spin+j*tau/3);
                        prim(0,Sun,V{0,.95f,4.18f}+q*up*.39f,{.205f,.58f,.095f},q);
                    }
                    cyl(Alloy,{0,.95f,4.23f},.32f,.19f,{90,0,0});
                    for(float sign:{-1.f,1.f}){
                        box(b.on?Hot:Red,{sign*1.35f,1.34f,4.03f},{.27f,.21f,.09f});
                        for(int slat=0;slat<3;++slat)
                            box(Grey,{sign*1.29f,.62f+slat*.16f,4.031f},{.52f,.066f,.087f});
                    }
                    if(!previewModel&&!lifting&&fabsf(b.spinRate)>2&&y.afloat(b.p)&&(b.p-eyePosition).sq()<40*40){
                        for(int j=0;j<15;++j){
                            float t=fmodf(w.frame*.024f+j/15.f,1.f);
                            V pos{.51f*sinf(j*7.05f+t*3),.94f+.39f*cosf(j*4.f)+t*t,4.32f+t*3.4f};
                            if(y.waterAt(frame*pos))prim(4,j%3?Foam:White,pos,one*(.113f-.092f*t));
                        }
                    }
                }
