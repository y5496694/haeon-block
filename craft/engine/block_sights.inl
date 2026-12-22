    // Camera-space view models. The zero of each sight is exactly camera.forward.
    V barrelExit{};
    const bool hipView=!y.onShuttle()&&y.firstPerson&&y.armed()&&!paddling&&!y.swimming;
    if(!y.onShuttle()&&y.armed()&&(hipView||y.zoom>.52f)&&(y.gun!=B::Sniper||y.zoom<=.52f)){
        const bool pistol=y.gun==B::Pistol,pump=y.gun==B::Shotgun,launcher=y.gun==B::Bazooka,sniper=y.gun==B::Sniper;
        const int age=y.shotAge();
        const float kick=y.recoil(),charge=y.reloadProgress(),reload=sinf(pi*charge);
        const float entry=1-smooth(hipView?y.zoom*(sniper?1.91f:1.08f):(y.zoom-.52f)/.48f);
        const float portrait=smooth((1.04f-aspect)/.63f)*entry;
        const float size=1-.46f*portrait;
        const float step=entry*y.runBlend,run=entry*y.sprintBlend;
        const float cycle=pump?smooth((age-5.f)/9.f)*(1-smooth((age-15.f)/11.f)):0.f;
        const float insert=smooth((charge-.09f)/.27f)*(1-smooth((charge-.53f)/.24f));
        const float bolt=sniper?smooth((age-10.f)/11.f)*(1-smooth((age-23.f)/12.f)):pistol?kick:0.f;
        static constexpr float lift[]={4.1f,8.f,6.f,10.f,7.f};
        // Anchor the stock to the shoulder and swivel the entire assembly
        // onto the aim ray. At rest in ADS the local origin is the camera.
        float pitch=entry*(pistol?8.f:11.f)-run*8.f+kick*(1.35f+lift[y.gun]*entry)-reload*5.f;
        float yaw=entry*(pistol?11.f:13.f)+reload*13.f+step*sinf(y.walk)*1.6f;
        float roll=entry*(-5.f+step*cosf(y.walk)*2.f)-reload*(launcher?12.f:24.f)-run*13.f;
        V travel{entry*(launcher?.22f:pistol?.32f:.406f)+step*.024f*sinf(y.walk),
                 -entry*(pistol?.265f:launcher?.30f:.334f)+step*.017f*sinf(y.walk*2)-run*.043f,
                 -entry*(sniper?.51f:.42f)+kick*(.018f+.046f*entry)};
        travel.x*=1-.55f*portrait;
        if(sniper)travel.z+=.104f*smooth(y.zoom/.52f);
        travel+=V{.066f*reload,-.065f*reload-.04f*portrait,-.10f*portrait-.075f*reload};
        const M cameraFrame{camera.horizontal,camera.vertical,-camera.forward,camera.eye};
        const M gunPose=M::pose(travel,Q::euler({pitch,yaw,roll}),one*size);
        frame=cameraFrame*gunPose;
        auto piece = [&](int color, V at, V dim, V rot = V{}) {
            part.shadow = false;
            emit(scene.blockMesh[4], scene.blockBase + color, frame * M::pose(at, Q::euler(rot), dim), part);
        };
        if (y.ironSight()) {
            float tip = pump ? 1.13f : .77f;
            float gap = pump ? .027f : .017f;
            int accent = pump ? Red : Alloy;
            if(pistol)frame=frame*M::pose({0,0,bolt*.054f});
            // Sight plane, receiver, grip and support hand.
            piece(Ink, {0, -.144f, -.41f}, {.17f, .19f, .32f});
            piece(Steel, {0, -.09f, -.505f}, {.135f, .096f, .41f});
            piece(accent, {0, -.114f, -.281f}, {.148f, .053f, .027f});
            piece(Rubber, {0, -.142f, -.293f}, {.112f, .05f, .088f});
            piece(Ink, {0, -.074f, -(tip + .33f) * .5f}, {.112f, .068f, tip - .26f});
            piece(Steel, {0, -.041f, -(tip + .33f) * .5f}, {.062f, .007f, tip - .32f});
            for (float side : {-1.f, 1.f}) {
                piece(accent, {side * .069f, -.078f, -.514f}, {.021f, .066f, .416f});
                piece(Rubber, {side * .095f, -.158f, -.43f}, {.062f, .11f, .18f}, {-12, 0, side * 18});
                for (int i = 0; i < 5; i++)
                    piece(Ink, {side * .069f, -.046f, -.375f - i * .023f}, {.021f, .008f, .009f});
            }
            if (pump) {
                for (float s : {-1.f, 1.f})
                    piece(Steel, {s * .044f, -.096f, -.95f}, {.078f, .083f, .5f});
                for (int k = 0; k < 6; k++)
                    piece(k % 2 ? Rubber : Orange, {-.009f, -.144f, -.78f - k * .04f + cycle * .13f},
                          {.207f, .11f, .039f});
                piece(Ink,{-.124f,-.19f,-.755f+cycle*.13f},{.109f,.125f,.21f},{0,0,-23});
                piece(Red,{0,-.068f,-1.133f},{.141f,.066f,.083f});
                for(int k=0;k<3;++k)piece(Amber,{-.092f,-.132f,-.33f-k*.049f},{.04f,.098f,.027f});
            }
            // Back plate, recessed channel and hardware.
            piece(Steel, {0, -.105f, -.247f}, {.127f, .079f, .012f});
            piece(Ink, {0, -.103f, -.239f}, {.112f, .065f, .005f});
            piece(pump ? Red : Alloy, {0, -.086f, -.235f}, {.066f, .006f, .004f});
            for (float s : {-1.f, 1.f}) {
                piece(Rubber, {s * .045f, -.085f, -.235f}, {.009f, .009f, .006f}, {0, 0, 45});
                for (int j = 0; j < 3; j++)
                    piece(Steel, {s * .026f, -.099f - .009f * j, -.235f}, {.035f, .003f, .004f});
            }
            // Rear notch and two luminous reference dots. Only the front blade touches the aim ray.
            piece(Rubber, {0, -.044f, -.364f}, {.151f, .035f, .034f});
            for (float side : {-1.f, 1.f}) {
                piece(Ink, {side * (gap + .024f), -.022f, -.373f}, {.048f, .044f, .041f});
                piece(Grey, {side * (gap + .024f), -.0024f, -.373f}, {.048f, .0048f, .041f});
                piece(pump ? Amber : Glow, {side * (gap + .012f), -.012f, -.351f}, {.008f, .008f, .004f});
            }
            piece(Ink, {0, -.026f, -tip}, {.026f, .052f, .044f});
            piece(pump ? Amber : Hot, {0, -.0065f, -tip + .023f}, {.014f, .013f, .003f});
        } else if (y.gun == B::Rifle) {
            piece(Steel,{0,-.166f,-.81f},{.16f,.142f,.516f});
            piece(Ink,{0,-.162f,-1.201f},{.092f,.096f,.298f});
            piece(Sun,{0,-.158f,-1.336f},{.116f,.116f,.089f});
            for(int i=0;i<6;++i){
                piece(Rubber,{0,-.089f,-.597f-i*.071f},{.143f,.027f,.037f});
                piece(Sun,{-.079f,-.158f,-.652f-i*.062f},{.023f,.082f,.041f});
            }
            // A low, open reflex housing with bevelled corners and a single red dot.
            piece(Rubber, {0, -.138f, -.458f}, {.176f, .081f, .419f});
            piece(Ink, {0, -.119f, -.44f}, {.159f, .081f, .277f});
            piece(Steel, {0, -.102f, -.344f}, {.154f, .037f, .019f});
            piece(Sun, {0, -.106f, -.333f}, {.106f, .008f, .006f});
            for (float side : {-1.f, 1.f}) {
                piece(Sun, {side * .092f, -.155f, -.45f}, {.031f, .082f, .4f});
                piece(Ink, {side * .096f, -.013f, -.436f}, {.019f, .146f, .063f});
                piece(Steel, {side * .096f, -.013f, -.402f}, {.014f, .142f, .006f});
                piece(Ink, {side * .082f, .071f, -.436f}, {.019f, .043f, .063f}, {0, 0, side * 45});
                piece(Steel, {side * .082f, .071f, -.402f}, {.014f, .041f, .006f}, {0, 0, side * 45});
                for (float dy : {-.066f, .047f})
                    piece(Rubber, {side * .096f, dy, -.398f}, {.008f, .008f, .005f});
                for (int k = 0; k < 3; k++)
                    piece(Rubber, {side * .091f, -.135f, -.292f - k * .028f}, {.04f, .018f, .016f});
            }
            piece(Ink, {0, .084f, -.436f}, {.144f, .019f, .063f});
            piece(Steel, {0, .084f, -.402f}, {.141f, .014f, .006f});
            piece(Ink, {0, -.082f, -.436f}, {.212f, .022f, .092f});
            piece(Ink, {.12f, -.063f, -.436f}, {.035f, .046f, .051f});
            piece(Ink, {0, 0, -.421f}, {.0043f, .0043f, .001f}, {0, 0, 45});
            piece(Hot, {0, 0, -.42f}, {.0029f, .0029f, .001f}, {0, 0, 45});
            piece(Hot, {0, 0, -.42f}, {.0031f, .0031f, .001f});
        }else if(sniper){
            piece(DarkBlue,{0,-.196f,-.675f},{.18f,.174f,.971f});
            piece(Grey,{0,-.131f,-.542f},{.14f,.052f,.774f});
            piece(Ink,{0,-.163f,-1.346f},{.092f,.084f,.748f});
            piece(Steel,{0,-.165f,-1.728f},{.143f,.141f,.15f});
            piece(Blue,{0,-.166f,-1.651f},{.151f,.145f,.028f});
            // Open scope rings let the terrain come into view as the
            // camera slides forward, before the full-screen reticle takes over.
            for(float z:{-.41f,-.78f})piece(Ink,{0,-.104f,z},{.094f,.072f,.066f});
            for(int i=0;i<16;++i){
                float a=tau*i/16;
                V n{cosf(a),sinf(a),0},spin{0,0,a*deg};
                piece(DarkBlue,n*.089f+front*.546f,{.021f,.037f,.748f},spin);
                piece(Rubber,n*.093f+front*.187f,{.031f,.04f,.072f},spin);
                piece(i%4?Grey:Alloy,n*.097f+front*.147f,{.018f,.041f,.009f},spin);
                piece(Blue,n*.077f+front*.16f,{.01f,.032f,.021f},spin);
            }
            float glass=.124f*(1-smooth((y.zoom-.12f)/.22f));
            if(glass>.002f){
                piece(Shallows,{0,0,-.157f},{glass,glass,.006f});
                piece(Foam,{-.21f*glass,.26f*glass,-.151f},{.46f*glass,.095f*glass,.006f});
            }
            piece(Grey,{0,.09f,-.501f},{.081f,.068f,.087f});
            piece(Ink,{-.133f,-.159f,-.494f+bolt*.16f},{.159f,.046f,.039f});
            piece(Alloy,{-.21f,-.155f,-.494f+bolt*.16f},{.067f,.073f,.069f});
        } else {
            piece(Leaf,{.283f,-.151f,-.881f},{.178f,.181f,.731f});
            for(float z:{-.64f,-.79f,-1.23f}){
                piece(Rubber,{.283f,-.151f,z},{.205f,.205f,.072f});
                piece(Sun,{.283f,-.151f,z-.047f},{.20f,.20f,.028f});
            }
            // The tube sits to the right of the left-mounted optic. The rail connects the two.
            piece(DarkBlue, {.218f, -.141f, -.614f}, {.163f, .179f, .618f});
            piece(Leaf, {.18f, -.087f, -.42f}, {.15f, .178f, .269f});
            piece(Ink, {.18f, -.088f, -.306f}, {.166f, .19f, .043f});
            piece(Grey, {.18f, -.088f, -.282f}, {.158f, .18f, .009f});
            piece(Steel, {.176f, -.089f, -.275f}, {.126f, .147f, .009f});
            piece(Leaf, {.176f, -.089f, -.269f}, {.106f, .13f, .008f});
            piece(Sun, {.176f, -.061f, -.263f}, {.081f, .012f, .006f});
            piece(Ink, {.16f, -.091f, -.43f}, {.144f, .037f, .091f});
            piece(Steel, {.125f, -.074f, -.43f}, {.036f, .055f, .06f});
            for (int k = 0; k < 24; k++) {
                float a = k * tau / 24;
                V n{cosf(a), sinf(a), 0};
                V angle{0, 0, a * deg};
                piece(Ink, n * .098f + front * .436f, {.026f, .028f, .081f}, angle);
                piece(Steel, n * .094f + front * .393f, {.016f, .026f, .008f}, angle);
                piece(Rubber, n * .086f + front * .386f, {.009f, .024f, .008f}, angle);
                if (k % 3 == 0) piece(Alloy, n * .095f + front * .387f, {.005f, .005f, .007f}, angle);
            }
            piece(Ink, {0, .111f, -.436f}, {.041f, .025f, .056f});
            piece(Leaf, {0, .122f, -.436f}, {.044f, .009f, .055f});
            // Etched stadia and a luminous central chevron on the glass.
            for (float s : {-1.f, 1.f}) {
                piece(Ink, {s * .048f, 0, -.415f}, {.057f, .0017f, .001f});
                piece(Amber, {s * .0032f, -.003f, -.414f}, {.009f, .00155f, .001f}, {0, 0, s * -44});
                for (int j = 0; j < 4; j++)
                    piece(Ink, {s * (.024f + j * .013f), 0, -.415f}, {.0011f, j % 2 ? .006f : .01f, .001f});
            }
            for (int j = 1; j <= 4; j++)
                piece(Ink, {0, -.013f * j, -.415f}, {.026f - j * .004f, .0012f, .001f});
            piece(Hot, {0, 0, -.41f}, {.0022f, .0022f, .0009f});
        }
        // Hands and movable components use the same local coordinates as
        // the sights. A reload never transforms the sight independently.
        frame=cameraFrame*gunPose;
        V rightGrip=launcher?V{.18f,-.244f,-.435f}:V{0,-.246f,-.398f};
        V fore=pistol?rightGrip+V{-.085f,-.027f,-.103f}:
               launcher?V{.218f,-.263f,-.763f}:V{-.049f,-.219f,pump?-.896f+cycle*.13f:-.813f};
        V mag{0,-.292f,pistol?-.388f:-.564f};
        if(launcher){
            V shell{.283f+.038f*insert,-.151f-.19f*insert,-1.16f-.284f*insert};
            if(insert>.01f){
                piece(DarkBlue,shell,{.125f,.125f,.352f});
                piece(Orange,shell+front*.13f,{.128f,.128f,.066f});
            }
            fore=mix(fore,shell+V{-.056f,-.071f,.08f},insert);
        }else if(pump){
            float feed=reload*(.5f+.5f*sinf(charge*tau*3));
            fore=mix(fore,V{-.086f,-.262f,-.513f},reload);
            fore.y-=.083f*feed;
            if(reload>.2f)piece(Amber,fore+V{.018f,.091f,-.035f},{.06f,.061f,.149f});
        }else{
            mag+=V{-.097f,-.184f,.063f}*insert;
            float moved=smooth(charge/.14f)*(1-smooth((charge-.77f)/.21f));
            fore=mix(fore,mag+V{-.061f,-.071f,-.009f},moved);
            piece(Rubber,mag,{.123f,.211f,.154f},{-11,0,0});
            piece(pistol?Grey:sniper?Blue:Sun,mag-up*.085f,{.139f,.036f,.165f});
        }
        piece(Ink,rightGrip+up*.047f,{.125f,.203f,.131f},{12,0,0});
        auto glove=[&](V p,float side){
            piece(Rubber,p,{.16f,.156f,.185f});
            for(int i=-1;i<=1;++i)
                piece(Ink,p+V{side*.045f,.055f,.051f*i},{.121f,.101f,.043f});
            piece(Grey,p+V{side*.082f,.022f,0},{.042f,.082f,.112f});
            // Keep the lower ends of both forearms outside the screen.
            V wrist=gunPose*p,elbow{side*.49f,-.91f,-.19f};
            V arm=elbow-wrist,dir=arm.unit(),axis=cross(up,dir);
            Q angle=Q::axis(axis.unit(),acosf(std::clamp(dir.y,-1.f,1.f)));
            auto sleeve=[&](int color,float from,float to,float width){
                part.shadow=false;
                emit(scene.blockMesh[4],scene.blockBase+color,cameraFrame*M::pose(wrist+arm*((from+to)*.5f),angle,
                     {size*width,arm.len()*(to-from),size*width}),part);
            };
            sleeve(DarkBlue,.065f,1.f,.157f);
            sleeve(Orange,.088f,.20f,.175f);
            sleeve(Ivory,.212f,.234f,.169f);
        };
        glove(rightGrip,1);
        glove(fore,-1);
        V muzzle=launcher?V{.283f,-.151f,-1.35f}:V{0,pistol||pump?-.068f:-.161f,
                    pistol?-.87f:pump?-1.245f:sniper?-1.871f:-1.45f};
        barrelExit=frame*muzzle;
        if(age<3){
            float strength=(1-age*.27f)*(launcher?1.45f:pistol?.71f:1.f);
            piece(Amber,muzzle,{.129f*strength,.129f*strength,.215f*strength});
            piece(Bright,muzzle+front*.084f,one*(.091f*strength));
            for(int i=0;i<5;++i){
                float a=(i*.2f+y.shotsFired%11*.09f)*tau;
                piece(i%2?Bright:Amber,muzzle+V{cosf(a),sinf(a),-.84f}*(.116f*strength),
                      V{.102f,.03f,.174f}*strength,{0,0,a*deg});
            }
        }
        frame = {};
    }
