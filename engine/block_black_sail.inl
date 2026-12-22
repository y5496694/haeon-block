                // A stud-mounted spar with a curved canvas and a pennant.
                float wind=w.frame*.084f+b.p.x*.054f+b.p.z*.04f;
                int rim=m==Red?Red:Plum;
                box(Bark,up*5.63f,{.58f,11.26f,.58f});
                box(Earth,up*.57f,{1.9f,1.16f,1.9f});
                for(int j=0;j<4;++j)box(j==3?Sun:Ink,up*(.24f+j*.27f),{2,.09f,2});
                for(float side:{-1.f,1.f}){
                    cord(Bark,{0,10.58f,0},{side*4.95f,9.55f,0},.1f);
                    cord(Earth,{side*4.86f,9.51f,0},{side*3.99f,4.31f,-.47f},.084f);
                    cord(Bark,{side*3.99f,4.3f,-.47f},{0,1.16f,0},.07f);
                    box(Sun,{side*4.96f,9.63f,0},{.28f,.36f,.41f});
                }
                box(Earth,up*9.61f,{10,.26f,.32f});
                box(Ink,up*10.24f,{1.43f,.61f,1.43f});
                box(Amber,up*10.5f,{1.49f,.11f,1.49f});
                box(Sun,up*11.45f,one*.41f,{0,45,0});
                for(int j=0;j<10;++j){
                    float v=j/9.f,z=-.39f-.76f*sinf(v*pi)+v*.16f*sinf(wind+v*4);
                    float width=9.53f-1.86f*v;
                    box(j==0||j==9?rim:Ink,{0,9.24f-v*4.88f,z},{width,.61f,.18f});
                    for(float side:{-1.f,1.f})box(j%2?rim:Sun,{side*(width*.5f-.21f),9.24f-v*4.88f,z},{.32f,.61f,.235f});
                }
                // Block skull and bones on the windward side.
                box(Ivory,{0,7.63f,-1.43f},{2.45f,1.56f,.15f});
                box(Ivory,{0,6.75f,-1.43f},{1.42f,.57f,.14f});
                for(float side:{-1.f,1.f}){
                    box(Ink,{side*.58f,7.67f,-1.52f},{.64f,.52f,.06f},{0,0,side*14});
                    box(Ink,{side*.23f,6.59f,-1.52f},{.11f,.26f,.06f});
                    box(Ivory,{0,5.58f,-1.29f},{4.48f,.18f,.14f},{0,0,side*16});
                    for(float edge:{-1.f,1.f})box(Ivory,{edge*2.09f,5.58f+edge*side*.59f,-1.29f},one*.33f);
                }
                box(Ink,{0,7.16f,-1.52f},one*.19f,{0,0,45});
                for(int j=0;j<7;++j){
                    float wave=sinf(wind-.61f*j);
                    box(j==2?Ivory:Red,{wave*j*.051f,11.13f-.067f*j,.36f+.46f*j},{.13f+.03f*j,.79f-j*.086f,.55f},{0,11*wave,0});
                }
