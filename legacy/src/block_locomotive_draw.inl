                box(Ink,{0,.85f,0},{2.13f,.68f,7.5f});
                box(m,{0,1.34f,0},{3.98f,.68f,7.92f});
                bool reverse=dot(b.v,b.q()*front)<-.05f;
                for(float side:{-1.f,1.f}){
                    box(Ivory,{1.991f*side,1.44f,0},{.024f,.119f,7.88f});
                    box(Ink,{1.993f*side,1.19f,0},{.026f,.19f,1.64f});
                    for(int n=-2;n<=2;++n)
                        box(Alloy,{2.f*side,1.19f,n*.25f},{.05f,.14f,.092f},{-26,0,0});
                    box(Steel,{1.56f*side,.98f,0},{.37f,.11f,7.71f});
                    bool head=(side<0)!=reverse;
                    box(Ink,{0,.87f,side*3.78f},{3.75f,.42f,.39f});
                    box(Grey,{0,.61f,side*3.76f},{1.06f,.24f,.46f});
                    for(int n=-3;n<=3;++n)
                        box(Sun,{n*.46f,.87f,side*3.976f},{.23f,.37f,.035f},{0,0,-25});
                    for(float end:{-1.f,1.f}){
                        box(DarkBlue,{end*1.34f,1.32f,side*3.96f},{.96f,.46f,.052f});
                        box(!b.on?Steel:head?Bright:Hot,{end*1.34f,1.32f,side*3.994f},{.76f,.23f,.035f});
                        auto underframe=frame;
                        float z=end*2.46f;
                        float swing=std::clamp(b.steering,-1.f,1.f)*asinf(z/B::bendRadius);
                        float inset=b.steering*(B::bendRadius-sqrtf(B::bendRadius*B::bendRadius-z*z));
                        frame=underframe*M::pose({inset,0,z},Q::axis(up,swing))*M::pose({0,0,-z},Q{});
                        box(Grey,{side*1.45f,.74f,end*2.46f},{.73f,.41f,2.44f});
                        for(float axle:{-.68f,.68f}){
                            V hub{side*1.32f,.51f,end*2.46f+axle};
                            cyl(Rubber,hub,1.02f,.62f,{0,0,90});
                            cyl(Steel,hub+right*(side*.33f),.91f,.1f,{0,0,90});
                            cyl(Ink,hub+right*(side*.40f),.71f,.09f,{0,0,90});
                            box(Amber,hub+right*(side*.46f),{.04f,.12f,.59f},{-b.spin/rad,0,0});
                            cyl(Alloy,hub+right*(side*.49f),.26f,.08f,{0,0,90});
                        }
                        box(m,{side*1.92f,.72f,end*2.46f},{.1f,.13f,2.08f});
                        frame=underframe;
                    }
                    box(Steel,{side*1.58f,.53f,0},{.2f,.86f,1.54f});
                    for(float step:{.35f,.62f,.89f})box(Grey,{1.81f*side,step,0},{.35f,.11f,1.54f});
                }
