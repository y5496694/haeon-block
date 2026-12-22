            if(b.type==B::BendRail||b.type==B::CrossRail){
                const bool bend=b.type==B::BendRail;
                const bool detail=previewModel||(eyePosition-b.p).sq()<36.f*36.f;
                auto bed=frame;
                box(Grey,up*.048f,{a-.03f,.096f,d-.03f});
                for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){
                    V p{x*(a*.5f-.36f),.107f,z*(d*.5f-.36f)};
                    box(Ink,p,{.61f,.04f,.61f});
                    box(Sun,p+up*.034f,{.39f,.043f,.39f},{0,45,0});
                }
                if(bend){
                    const float length=B::railLength(b.type);
                    const int steps=detail?18:10;
                    for(int n=0;n<steps;++n){
                        auto sample=B::localRail(b.type,0,(n+.5f)*length/steps);
                        frame=bed*M::pose(sample.p,Q::axis(up,sample.yaw*rad));
                        if(!detail||n%2==0)box(n%4?Bark:Earth,up*.14f,{3.87f,.09f,.42f});
                        for(float side:{-1.f,1.f}){
                            float span=length/steps*(1-side*1.32f/B::bendRadius);
                            if(detail)box(Ink,{side*1.32f,.212f,0},{.142f,.12f,span+.035f});
                            box(Alloy,{side*1.32f,.286f,0},{.226f,.068f,span+.038f});
                        }
                    }
                    frame=bed;
                    for(int i=0;i<4;i++){
                        float h=i*1.1f;
                        box(Ink,{4.12f-h,.112f,4.12f},{.93f,.035f,.39f});
                        box(Ink,{4.12f,.112f,4.12f-h},{.39f,.035f,.93f});
                    }
                    // The chevrons also make the direction of the preview legible.
                    for(float offset:{0.f,1.26f}){
                        box(Sun,{1.85f+offset,.14f,2.58f+offset},{.37f,.055f,1.87f});
                        box(Sun,{2.58f+offset,.14f,1.85f+offset},{1.87f,.055f,.37f});
                    }
                }else{
                    box(Ink,up*.133f,{4.42f,.095f,4.42f});
                    for(int lane=0;lane<2;++lane){
                        frame=bed*M::pose({},Q::axis(up,lane*tau*.25f));
                        for(float side:{-1.f,1.f}){
                            for(float z:{2.5f,3.5f})box(Bark,{0,.143f,z*side},{3.89f,.12f,.49f});
                            for(float x:{-1.32f,1.32f}){
                                box(Grey,{x,.22f,side*2.76f},{.165f,.14f,2.46f});
                                box(Alloy,{x,.286f,side*2.76f},{.225f,.068f,2.46f});
                            }
                            box(Alloy,{side*1.32f,.286f,0},{.225f,.068f,2.25f});
                            box(Steel,{side*.97f,.224f,0},{.09f,.08f,1.94f});
                            for(float z:{-1.32f,1.32f})
                                box(Steel,{side*1.32f,.20f,z},{.54f,.14f,.54f},{0,45,0});
                        }
                    }
                    frame=bed;
                    for(float yaw:{45.f,-45.f})box(Sun,up*.191f,{.21f,.043f,1.93f},{0,yaw,0});
                }
                continue;
            }
            if(b.type==B::Rail){
                // Fewer fasteners at a distance on long lines.
                bool detail=previewModel||(eyePosition-b.p).sq()<28.f*28.f;
                for(int n=0;n<8;++n){
                    float z=n-3.5f;
                    box(n%2?Bark:Earth,{0,.085f,z},{3.86f,.17f,.43f});
                    if(detail)for(float side:{-1.f,1.f})
                        box(Ink,{side*1.32f,.19f,z},{.51f,.075f,.29f});
                }
                for(float side:{-1.f,1.f}){
                    box(Grey,{1.32f*side,.225f,0},{.136f,.14f,8});
                    box(Alloy,{1.32f*side,.288f,0},{.232f,.064f,8});
                }
                continue;
            }
