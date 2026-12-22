#pragma once
#include "world.hpp"
#include <numeric>
#include <tuple>

namespace hn {
// One pitch is one world unit. Positions denote the centre of the receiver face.
// Each component is a rigid translation + yaw; individual links retain their own wear.
struct BlockYard {
    enum Kind {
        Pin,
        Brick,
        Beam,
        Plate,
        Deck,
        Post,
        Weight,
        Wheels,
        Motor,
        Battery,
        Control,
        Generator,
        Solar,
        Fuel,
        Skids,
        Rotor,
        Propeller,
        Boat,
        MachineGun,
        WallFirst,
        WallLast = WallFirst + 17,
        FloorFirst,
        FloorLast = FloorFirst + 17,
        Door,
        Pane,
        Fusion,
        Uranium,
        TurfCube, SoilCube, RockCube, SandCube, WoodCube, LeafCube, SnowCube,
        Paving, SteelCube, LightCube, GlassCube, MarkerCube,
        Ramp1,Ramp2,Ramp3,Ramp4,Ramp6,Ramp8,Workbench,Apple,
        Plank,Stick,Pebble,CoalOre,CopperOre,IronOre,GoldOre,DiamondOre,
        UraniumOre,Coal,Copper,IronBar,GoldBar,Diamond,UraniumBar,CopperBar,
        Furnace,Industry,Refinery,Hydro,Chest,Bed,Rowboat,Torch,
        WoodDoor,TarRoad,Chip,Plastic,Tar,OilFuel,Can,Powder,
        AmmoBox,RocketShot,Bucket,WaterPail,OilPail,Seed,Wheat,Potato,
        Carrot,Bread,BakedPotato,RepairKit,ScrewKit,WireKit,Club,RifleKit,
        ShotKit,BazookaKit,PistolKit,SniperKit,WoodPick,StonePick,IronPick,GoldPick,
        GemPick,WoodSpade,StoneSpade,IronSpade,GoldSpade,GemSpade,WoodAxe,StoneAxe,
        IronAxe,GoldAxe,GemAxe,WoodHoe,StoneHoe,IronHoe,GoldHoe,GemHoe,
        Color0,Color1,Color2,Color3,Color4,Color5,Color6,IronWheels,
        GoldWheels,GemWheels,IronBoat,GoldBoat,GemBoat,IronSkids,GoldSkids,GemSkids,
        Miner,Conveyor,
        UpBelt,DownBelt,Splitter,Merger,OilRig,Reservoir,Crude,OilBelt,OilUp,OilDown,Carbon,Starframe,Jet,SmallLog,SplitLog,TwigLog,
        CopperVest,IronVest,GoldVest,StarVest,Chair,
        Cookpot,Stew,ApplePie,Toast,Planter,Bookshelf,TableLamp,Submarine,Oxygen,Fillet,Kelp,SeaSoup,Mast,WildBerry,Chanterelle,GameMeat,ForestSpit,Feather,CloudFlower,WindChime,BearPelt,RaptorFang,
        Rail,Locomotive,BendRail,CrossRail,
        HallClock,WayFlag,Aquarium,StreetLight,Orrery,DeepPearl,TerraCase,AurumCase,ViolaCase,NivalisCase,
        DriveTyre,SteerTyre,TrackUnit,RailTruck,FloatPod,ScrewPod,Fin,TrimTank,TailFan,Airfoil,Elevon,VectorJet,Oar,
        Count
    };
    struct Spec {
        const char *key, *label;
        int w, d;
        float h, mass, limit;
        bool studs;
        int paint;
    };
    static constexpr Spec catalog[Count] = {{"pin", "단위 블록", 1, 1, .75f, 1, 14, true, 0},
                                            {"brick", "정사각 블록", 2, 2, .75f, 3, 40, true, 1},
                                            {"beam", "가로보", 4, 1, .75f, 3, 32, true, 2},
                                            {"plate", "바닥판", 4, 2, .42f, 4, 48, true, 3},
                                            {"deck", "긴 상판", 6, 2, .6f, 6, 68, true, 0},
                                            {"post", "지지 기둥", 1, 1, 2.25f, 2, 11, true, 4},
                                            {"weight", "하중 추", 2, 2, 1.45f, 21, 120, true, 5},
                                            {"wheels", "4륜 차대", 4, 6, 1.5f, 16, 180, true, 3},
                                            {"engine", "구동 엔진", 2, 2, 1.35f, 6, 48, true, 0},
                                            {"battery", "배터리", 2, 2, 1.2f, 5, 48, false, 2},
                                            {"control", "운전 제어석", 2, 2, 1.65f, 4, 40, false, 1},
                                            {"generator", "연료 발전기", 2, 2, 1.7f, 8, 56, false, 4},
                                            {"solar", "태양광 패널", 4, 2, .86f, 4, 26, false, 3},
                                            {"fuel", "연료통", 1, 1, 1.22f, 2, 10, false, 0},
                                            {"skids", "헬기 동체", 4, 6, 1.15f, 10, 150, true, 1},
                                            {"motor", "로터 모터", 2, 2, 3.25f, 6, 42, true, 5},
                                            {"propeller", "프로펠러", 2, 2, .72f, 3, 25, false, 0},
                                            {"boat", "모터보트 선체", 4, 6, 1.2f, 12, 150, true, 3},
                                            {"machinegun", "블록 머신건", 2, 2, 2.24f, 4, 46, false, 1},
                                            {"wall2x1x2", "벽 2×1×2", 2, 1, 1.5, 2, 30, true, 4},
                                            {"wall2x1x4", "벽 2×1×4", 2, 1, 3, 3, 30, true, 4},
                                            {"wall2x1x8", "벽 2×1×8", 2, 1, 6, 6, 30, true, 4},
                                            {"wall4x1x2", "벽 4×1×2", 4, 1, 1.5, 3, 60, true, 4},
                                            {"wall4x1x4", "벽 4×1×4", 4, 1, 3, 6, 60, true, 4},
                                            {"wall4x1x8", "벽 4×1×8", 4, 1, 6, 11, 60, true, 4},
                                            {"wall8x1x2", "벽 8×1×2", 8, 1, 1.5, 6, 120, true, 4},
                                            {"wall8x1x4", "벽 8×1×4", 8, 1, 3, 11, 120, true, 4},
                                            {"wall8x1x8", "벽 8×1×8", 8, 1, 6, 22, 120, true, 4},
                                            {"wall2x2x2", "벽 2×2×2", 2, 2, 1.5, 3, 60, true, 4},
                                            {"wall2x2x4", "벽 2×2×4", 2, 2, 3, 6, 60, true, 4},
                                            {"wall2x2x8", "벽 2×2×8", 2, 2, 6, 11, 60, true, 4},
                                            {"wall4x2x2", "벽 4×2×2", 4, 2, 1.5, 6, 120, true, 4},
                                            {"wall4x2x4", "벽 4×2×4", 4, 2, 3, 11, 120, true, 4},
                                            {"wall4x2x8", "벽 4×2×8", 4, 2, 6, 22, 120, true, 4},
                                            {"wall8x2x2", "벽 8×2×2", 8, 2, 1.5, 11, 240, true, 4},
                                            {"wall8x2x4", "벽 8×2×4", 8, 2, 3, 22, 240, true, 4},
                                            {"wall8x2x8", "벽 8×2×8", 8, 2, 6, 44, 240, true, 4},
                                            {"floor1x2x1", "바닥 1×2×1", 1, 2, 0.75f, 1, 30, true, 5},
                                            {"floor1x4x1", "바닥 1×4×1", 1, 4, 0.75f, 2, 48, true, 5},
                                            {"floor1x8x1", "바닥 1×8×1", 1, 8, 0.75f, 3, 84, true, 5},
                                            {"floor2x2x1", "바닥 2×2×1", 2, 2, 0.75f, 2, 48, true, 5},
                                            {"floor2x4x1", "바닥 2×4×1", 2, 4, 0.75f, 3, 84, true, 5},
                                            {"floor2x8x1", "바닥 2×8×1", 2, 8, 0.75f, 6, 156, true, 5},
                                            {"floor4x4x1", "바닥 4×4×1", 4, 4, 0.75f, 6, 156, true, 5},
                                            {"floor4x8x1", "바닥 4×8×1", 4, 8, 0.75f, 11, 300, true, 5},
                                            {"floor8x8x1", "바닥 8×8×1", 8, 8, 0.75f, 22, 588, true, 5},
                                            {"floor1x2x2", "바닥 1×2×2", 1, 2, 1.5f, 2, 36, true, 5},
                                            {"floor1x4x2", "바닥 1×4×2", 1, 4, 1.5f, 3, 60, true, 5},
                                            {"floor1x8x2", "바닥 1×8×2", 1, 8, 1.5f, 6, 108, true, 5},
                                            {"floor2x2x2", "바닥 2×2×2", 2, 2, 1.5f, 3, 60, true, 5},
                                            {"floor2x4x2", "바닥 2×4×2", 2, 4, 1.5f, 6, 108, true, 5},
                                            {"floor2x8x2", "바닥 2×8×2", 2, 8, 1.5f, 11, 204, true, 5},
                                            {"floor4x4x2", "바닥 4×4×2", 4, 4, 1.5f, 11, 204, true, 5},
                                            {"floor4x8x2", "바닥 4×8×2", 4, 8, 1.5f, 22, 396, true, 5},
                                            {"floor8x8x2", "바닥 8×8×2", 8, 8, 1.5f, 44, 780, true, 5},
                                            {"door", "블록 문", 4, 1, 3.75f, 6, 65, true, 3},
                                            {"window", "블록 창문", 4, 1, 3.f, 5, 60, true, 2},
                                            {"fusion", "핵융합 발전기", 2, 2, 2.35f, 12, 72, false, 6},
                                            {"uranium", "우라늄통", 1, 1, 1.36f, 3, 16, false, 2},
                                            {"grass","잔디",2,2,2,4,60,true,2},
                                            {"soil","흙",2,2,2,5,72,true,1},
                                            {"rock","돌",2,2,2,10,125,true,5},
                                            {"sand","모래",2,2,2,4,40,true,4},
                                            {"log","원목",2,2,2,6,95,true,1},
                                            {"leaves","나뭇잎",2,2,2,1,25,true,2},
                                            {"snow","눈",2,2,2,2,32,true,4},
                                            {"paving","포장 블록",2,2,2,9,150,true,5},
                                            {"steelCube","강철",2,2,2,12,190,true,5},
                                            {"lampCube","조명",2,2,2,3,40,true,1},
                                            {"glassCube","유리",2,2,2,3,35,true,3},
                                            {"markerCube","표지 블록",2,2,2,4,45,true,0},
                                            {"ramp1","경사 1/8",4,8,1,6,180,false,5},
                                            {"ramp2","경사 2/8",4,8,2,8,210,false,5},
                                            {"ramp3","경사 3/8",4,8,3,10,225,false,5},
                                            {"ramp4","경사 4/8",4,8,4,12,240,false,5},
                                            {"ramp6","경사 6/8",4,8,6,15,255,false,5},
                                            {"ramp8","경사 8/8",4,8,8,18,270,false,5},
                                            {"workbench","작업대",2,2,1.65f,8,98,true,1},
                                            {"apple","사과",1,1,.6f,1,12,false,0},
        {"plank","판자",2,2,.5,2,55,true,1},
        {"stick","막대기",1,2,.24,.6,12,true,1},
        {"pebble","돌멩이",1,1,.65,2,14,true,5},
        {"coalOre","석탄 원석",2,2,2,10,120,true,5},
        {"copperOre","구리 원석",2,2,2,10,120,true,5},
        {"ironOre","철 원석",2,2,2,10,120,true,5},
        {"goldOre","금 원석",2,2,2,10,120,true,5},
        {"diamondOre","다이아 원석",2,2,2,10,120,true,5},
        {"uraniumOre","우라늄 원석",2,2,2,10,120,true,5},
        {"coal","석탄",1,1,1,2,22,true,5},
        {"copper","구리",1,1,1,3,38,true,1},
        {"ironBar","철 주괴",1,2,.65,5,95,true,5},
        {"goldBar","금 주괴",1,2,.65,7,100,true,1},
        {"diamond","다이아몬드",1,1,1,3,126,true,2},
        {"uraniumBar","우라늄 주괴",1,2,.65,6,110,true,2},
        {"copperBar","구리 주괴",1,2,.65,4,73,true,1},
        {"furnace","화로",2,2,2,12,122,true,5},
        {"industry","첨단 작업대",3,2,2,15,140,true,3},
        {"refinery","석유 정제기",3,3,4,22,160,true,5},
        {"hydro","수력 발전기",2,2,2,10,100,true,3},
        {"chest","상자",2,2,1.55,5,65,true,1},
        {"bed","침대",2,4,1,6,48,true,0},
        {"rowboat","나무 배",4,6,1.2,13,96,false,1},
        {"torch","횃불",1,1,1.7,1,8,true,1},
        {"woodDoor","판자 문",4,1,3.75,5,50,true,1},
        {"tarRoad","아스팔트",4,4,.36,8,220,true,5},
        {"circuit","회로",1,2,.24,1,20,true,2},
        {"plastic","플라스틱",1,2,.6,1,22,true,4},
        {"tar","타르",1,1,1,3,21,true,5},
        {"oilFuel","기름",1,1,1,1,15,true,1},
        {"can","빈 기름통",1,1,1,1,15,true,1},
        {"powder","화약",1,1,1,1,15,true,1},
        {"ammoBox","탄약",1,1,1,1,15,true,1},
        {"rocketShot","로켓탄",1,1,1,1,15,true,1},
        {"bucket","철 양동이",1,1,1,1,15,true,1},
        {"waterPail","물 양동이",1,1,1,1,15,true,1},
        {"oilPail","석유 양동이",1,1,1,1,15,true,1},
        {"seed","밀 씨앗",1,1,1,1,15,true,1},
        {"wheat","밀",1,1,1,1,15,true,1},
        {"potato","감자",1,1,1,1,15,true,1},
        {"carrot","당근",1,1,1,1,15,true,1},
        {"bread","빵",1,1,1,1,15,true,1},
        {"bakedPotato","구운 감자",1,1,1,1,15,true,1},
        {"repairKit","수리 망치",1,1,1,1,15,true,1},
        {"screwKit","드라이버",1,1,1,1,15,true,1},
        {"wireKit","전선",1,1,1,1,15,true,1},
        {"club","배트",1,1,1,1,15,true,1},
        {"rifleKit","블록 건",1,1,1,1,15,true,1},
        {"shotKit","샷건",1,1,1,1,15,true,1},
        {"bazookaKit","바주카",1,1,1,1,15,true,1},
        {"pistolKit","권총",1,1,1,1,15,true,1},
        {"sniperKit","저격총",1,1,1,1,15,true,1},
        {"woodPick","나무 곡괭이",1,1,1,1,15,true,1},
        {"stonePick","돌 곡괭이",1,1,1,1,15,true,1},
        {"ironPick","철 곡괭이",1,1,1,1,15,true,1},
        {"goldPick","금 곡괭이",1,1,1,1,15,true,1},
        {"gemPick","다이아 곡괭이",1,1,1,1,15,true,1},
        {"woodSpade","나무 삽",1,1,1,1,15,true,1},
        {"stoneSpade","돌 삽",1,1,1,1,15,true,1},
        {"ironSpade","철 삽",1,1,1,1,15,true,1},
        {"goldSpade","금 삽",1,1,1,1,15,true,1},
        {"gemSpade","다이아 삽",1,1,1,1,15,true,1},
        {"woodAxe","나무 도끼",1,1,1,1,15,true,1},
        {"stoneAxe","돌 도끼",1,1,1,1,15,true,1},
        {"ironAxe","철 도끼",1,1,1,1,15,true,1},
        {"goldAxe","금 도끼",1,1,1,1,15,true,1},
        {"gemAxe","다이아 도끼",1,1,1,1,15,true,1},
        {"woodHoe","나무 괭이",1,1,1,1,15,true,1},
        {"stoneHoe","돌 괭이",1,1,1,1,15,true,1},
        {"ironHoe","철 괭이",1,1,1,1,15,true,1},
        {"goldHoe","금 괭이",1,1,1,1,15,true,1},
        {"gemHoe","다이아 괭이",1,1,1,1,15,true,1},
        {"color0","빨강 블록",2,2,.75,2,60,true,0},
        {"color1","노랑 블록",2,2,.75,2,60,true,1},
        {"color2","민트 블록",2,2,.75,2,60,true,2},
        {"color3","파랑 블록",2,2,.75,2,60,true,3},
        {"color4","아이보리 블록",2,2,.75,2,60,true,4},
        {"color5","회색 블록",2,2,.75,2,60,true,5},
        {"color6","보라 블록",2,2,.75,2,60,true,6},
        {"ironWheels","철 차대",4,6,1.5,14,175,true,5},
        {"goldWheels","금 차대",4,6,1.5,14,175,true,1},
        {"gemWheels","다이아 차대",4,6,1.5,14,175,true,2},
        {"ironBoat","철 선체",4,6,1.5,14,175,true,5},
        {"goldBoat","금 선체",4,6,1.5,14,175,true,1},
        {"gemBoat","다이아 선체",4,6,1.5,14,175,true,2},
        {"ironSkids","철 헬기",4,6,1.5,14,175,true,5},
        {"goldSkids","금 헬기",4,6,1.5,14,175,true,1},
        {"gemSkids","다이아 헬기",4,6,1.5,14,175,true,2},
        {"miner","자동 채굴기",2,2,2,14,135,false,1},
        {"conveyor","컨베이어 벨트",2,2,.58f,4,68,false,5},
        {"beltUp","오르막 벨트",2,2,2.58,5,72,false,1},
        {"beltDown","내리막 벨트",2,2,2.58,5,72,false,3},
        {"splitter","벨트 분할기",2,2,.58,6,83,false,1},
        {"merger","벨트 병합기",2,2,.58,6,83,false,2},
        {"oilRig","석유 시추기",2,2,3.4,17,164,false,1},
        {"oilTank","원유 저장통",2,2,2,9,118,false,5},
        {"crude","원유통",2,2,2,9,118,false,5},
        {"oilBelt","원유 벨트",2,2,.58,5,76,false,6},
        {"oilUp","원유 오르막",2,2,2.58,6,80,false,6},
        {"oilDown","원유 내리막",2,2,2.58,6,80,false,6},
        {"carbonFiber","탄소 섬유",1,2,.42,2,104,true,5},
        {"starframe","우주선 뼈대",12,8,1.35,27,390,true,4},
        {"jet","제트 모터",2,2,1.8,9,136,false,5},
        {"smallLog","작은 원목",1,1,1, .75f,18,false,1},
        {"splitLog","작은 원목",1,2,2,3,48,false,1},
        {"twigLog","작은 원목",2,1,1,1.5f,26,false,1},
        {"copperVest","1급 구리 방어구",1,1,1,2,16,false,1},
        {"ironVest","2급 철 방어구",1,1,1,3,32,false,4},
        {"goldVest","3급 합금 방어구",1,1,1,4,48,false,3},
        {"starVest","4급 우주 방어구",1,1,1,3,75,false,2},
        {"chair","동승 의자",2,2,1.65f,3,64,false,2},
        {"cookpot","조리대",2,2,1.8f,9,102,false,1},
        {"stew","채소 스튜",1,1,.45f,1,10,false,1},
        {"applePie","사과 파이",1,1,.35f,1,10,false,1},
        {"toast","당근 토스트",1,1,.3f,1,10,false,1},
        {"planter","꽃 화분",1,1,1.6f,2,24,false,6},
        {"bookshelf","장식 책장",2,1,3.f,6,63,false,1},
        {"tableLamp","유리 등불",1,1,1.5f,2,32,false,3},
        {"submarine","잠수함 선체",4,8,2.f,24,230,true,1},
        {"oxygen","비상 산소캔",1,1,1,1,18,false,2},
        {"fillet","생선 살",1,1,.42f,1,10,false,1},
        {"kelp","다시마",1,1,.36f,1,10,false,5},
        {"seaSoup","다시마 생선탕",1,1,.53f,1,10,false,2},
        {"mast","검은돛 돛대",2,2,11.5f,11,90,false,5},
        {"wildBerry","들딸기",1,1,.48f,1,10,false,0},
        {"chanterelle","꾀꼬리버섯",1,1,.63f,1,10,false,4},
        {"gameMeat","짐승 고기",1,1,.48f,1,10,false,0},
        {"forestSpit","숲속 모둠 꼬치",1,1,.74f,1,10,false,4},
        {"feather","비행 깃털",1,1,.32f,1,10,false,2},
        {"cloudFlower","구름꽃",1,1,.61f,1,10,false,3},
        {"windChime","구름꽃 풍경",2,1,3.f,5,65,false,1},
        {"bearPelt","동굴곰 가죽",1,1,.53f,2,12,false,1},
        {"raptorFang","랩터 송곳니",1,1,.76f,1,10,false,2},
        {"rail","직선 선로",4,8,.32f,16,280,false,5},
        {"locomotive","전동 열차 차체",4,8,1.68f,31,310,true,0},
        {"bendRail","곡선 선로",10,10,.32f,27,410,false,5},
        {"crossRail","교차 선로",8,8,.32f,30,460,false,5},
        {"hallClock","황동 괘종시계",2,1,3.8f,8,56,false,1},
        {"wayFlag","길잡이 깃발",3,1,4.2f,4,36,false,2},
        {"aquarium","바다 수조",4,2,2.5f,12,70,false,3},
        {"streetLight","황혼 가로등",1,1,4.75f,7,58,false,5},
        {"orrery","궤도 행성 모형",2,2,2.6f,6,54,false,6},
        {"deepPearl","심해 진주",1,1,.75f,1,42,false,6},
        {"terraCase","테라행 화물",2,2,1.5f,8,80,false,2},
        {"aurumCase","아우룸행 화물",2,2,1.5f,9,80,false,1},
        {"violaCase","비올라행 화물",2,2,1.5f,10,80,false,6},
        {"nivalisCase","니발리스행 화물",2,2,1.5f,11,80,false,4},
        {"driveTyre","구동 바퀴",1,2,1.08f,2.2f,78,true,0},
        {"steerTyre","조향 바퀴",1,2,1.08f,2.2f,78,true,1},
        {"trackUnit","무한궤도",1,4,1.08f,5,150,true,5},
        {"railTruck","철도 바퀴",4,2,1.08f,8,170,true,5},
        {"floatPod","부력 블록",2,2,.78f,2,90,true,3},
        {"screwPod","수중 추진기",1,2,.78f,2,70,true,2},
        {"fin","방향타",1,2,.78f,1,60,true,1},
        {"trimTank","평형수 탱크",2,2,1.2f,4,90,true,3},
        {"tailFan","꼬리 로터",1,2,1.42f,2,50,true,5},
        {"airfoil","주날개",4,2,.42f,4,90,true,4},
        {"elevon","승강 보조익",2,1,.42f,1,50,true,2},
        {"vectorJet","자세 제어기",2,2,1.25f,6,142,true,4},
        {"oar","노",1,2,1.1f,1,45,true,1}
    };
    static bool ramp(int i){return i>=Ramp1&&i<=Ramp8;}
    static bool smallWood(int i){return i>=SmallLog&&i<=TwigLog;}
    static bool treePart(int i){return i==WoodCube||i==LeafCube||smallWood(i);}
    static bool natural(int i){return i>=TurfCube&&i<=MarkerCube;}
    static bool floorKind(int kind) { return kind >= FloorFirst && kind <= FloorLast; }
    static bool floorPanel(int kind) { return floorKind(kind) || kind == Plate || kind == Deck; }
    static bool wallKind(int kind) { return kind >= WallFirst && kind <= WallLast; }
    static bool opening(int kind) { return kind == Door || kind == Pane || kind == WoodDoor; }
    static bool wallPanel(int kind) { return wallKind(kind) || opening(kind); }
    static constexpr double cellCapacity = 100.;
    static constexpr float generatorRate = 8.f, fusionBoost = 20.f;
    static bool generator(int type) { return type == Generator || type == Fusion; }
    static bool canister(int type) { return type == Fuel || type == Uranium; }
    static int tankFor(int type) { return type == Fusion ? Uranium : Fuel; }
    static constexpr int cellsPerPage = 4;
    int batteryPage = 0;
#include "block_navigation.inl"
    struct Part {
        bool operator==(const Part&)const = default;
        string id;
        static constexpr int tumbleDuration = 46;
        int activeGear=0; bool manual=false;
        int gear=-1; // -1 chooses the first complete drive until a gear is selected
        int materialKit=-1;
        int cargo=-1,process=0,turnout=0,crudeUnits=0;
        bool gridSource=false; // runtime diagnostics, rebuilt by balance()
        int products[3]{};
        bool orbit=false;
        Navigation nav;
        // Cache local joint positions. Adding thousands of tiny world-space
        // flight steps to each stud separately used to shear the airframe.
        int frameAnchor=-1;
        V frameOffset{};
        float yawOffset=0;
        V vein{},inlet{0,0,1};
        int type = 0, paint = 0, motif = 0, ignition = 0, tumble = 0;
        V p, v;
        float yaw = 0, hp = 1, load = 0, stress = 0, spin = 0;
        double oil = 0; // Same precision as stored charge, including fractional ticks at full output.
        double charge = 0;
        bool on = false, alive = true, open = false;
        bool failed=false;
        void fail(){
            failed=true;
            hp=.01f;
            on=manual=false;
            activeGear=0;
            rpm=spinRate=steering=output=0;
            solarIn=fuelIn=drain=0;
            poweredBy=-1;
            hoverHeight=-1;
            ignition=0;
        }
        float aperture = 0;
        // Door leaves retract into the posts. These boxes are also the visible
        // opening used by walking, soldier navigation, and bullet sweeps.
        template<class Visit> void solids(Visit visit) const {
            if(ramp(type)){
                for(int i=0;i<24;++i){
                    float h=spec().h*(24-i)/24;
                    visit(V{0,(h-spec().h)*.5f,-4.f+(i+.5f)/3},V{2,h*.5f,1.f/6});
                }
                return;
            }
            if (!opening(type) || aperture <= .001f) {
                visit(V{},half());
                return;
            }
            float base = type == Pane ? .83f : 0.f;
            V e = half();
            float gap = (e.x - .27f) * aperture;
            for (float side : {-1.f,1.f})
                visit(V{side*(e.x+gap)*.5f,0,0}, V{(e.x-gap)*.5f,e.y,e.z});
            visit(V{0,e.y-.13f,0}, V{gap,.13f,e.z});
            if (base > 0) visit(V{0,(base*.5f-e.y),0}, V{gap,base*.5f,e.z});
        }
        float rpm = 0, steering = 0, pitch = 0, bank = 0, frameYaw = 0;
        float hoverHeight = -1;
        std::array<float, 4> travel{};
        int contacts = 0, shaftMotors = 0;
        int poweredBy = -1; // Recomputed by the electrical solver. Never saved as a part index.
        float support = 0, pressure = 0, grade = 0, output = 0, topSpeed = 0;
        float drift = 0, spinRate = 0;
        bool marking[2]{};
        V lastPatch[2];
        float rating() const {
            return type==Hydro?4.f:type == Fusion ? generatorRate * fusionBoost : type == Generator ? generatorRate :
                   type == Solar ? .65f : 0.f;
        }
        // Both full canisters support the same runtime at rated output.
        double energyPerUnit() const { return type == Fusion ? 3. * fusionBoost : 3.; }
        V pivot;
        float lastImpulse = 0;
        // Impact damage is permanent until repaired. Its outline lasts two
        // seconds at full width, then tapers out over one more second.
        float edgeVisibility(int frame) const {
            if (lastImpulse <= 0 || load > 1) return 1.f;
            return smooth((180.f - (float(frame) - hitFrame)) / 60.f);
        }
        double solarIn = 0, fuelIn = 0, drain = 0;
        int hitFrame = -1000;
        const Spec& spec() const { return catalog[type]; }
        V center() const { return p + up * (spec().h * .5f); }
        V half() const { return V{float(spec().w), spec().h, float(spec().d)} * .5f; }
        Q q() const { return Q::axis(up, yaw * rad); }
        // Pitch and bank belong to the vehicle. A rotated attachment keeps
        // its own mounting angle, but never changes the axes of that tilt.
        Q tilt() const {
            if (tumble) {
                V axis = cross(up, v).unit();
                float angle = tau * (spec().mass > 10 ? 1 : 2) * (1.f - float(tumble) / tumbleDuration);
                return Q::axis(axis.sq() > .1f ? axis : right, angle);
            }
            auto heading = Q::axis(up, frameYaw * rad);
            return heading * Q::euler({pitch, 0, bank}) * heading.inverse();
        }
        V visualPoint(V world) const {
            V at = tumble ? center() : p + pivot;
            return at + tilt() * (world - at);
        }
        M visualPose() const {
            return M::pose(visualPoint(p), tilt() * q());
        }
        V localJack() const {
            if(BlockYard::slopeBelt(type))return {.84f,2.46f,BlockYard::rising(type)?-.88f:.88f};
            if(type==Jet||type==Hydro||BlockYard::machine(type))return {.78f,spec().h+.07f,.68f};
            if (type == MachineGun) return {0, .36f, 1.1f};
            return {type == Wheels ? -1.67f : 0, spec().h - .15f, spec().d * .5f + .14f};
        }
        V stud(int i) const {
            auto& s = spec();
            return p + q() * V{float(i % s.w) - .5f * (s.w - 1), 0, float(i / s.w) - .5f * (s.d - 1)};
        }
        bool port() const { return type==DriveTyre||type==TrackUnit||type==RailTruck||type==ScrewPod||type==TrimTank||type==VectorJet||type==Locomotive||type==Jet||BlockYard::machine(type)||type==Hydro || (type >= Wheels && type <= Solar) || type == Fusion || type == Rotor || BlockYard::poweredHull(type) || type == MachineGun; }
    };
    struct Bond {
        bool operator==(const Bond&)const = default;
        int a, b, n;
        float hp = 1, load = 0;
        enum Fastener { Standard, Screw, Glue } fastener = Standard;
        int seam=0;
    };
    struct Cable {
        bool operator==(const Cable&)const = default;
        int a, b;
    };
    struct Groups {
        vector<int> root;
        explicit Groups(int n) : root(n) { std::iota(root.begin(), root.end(), 0); }
        int find(int i) {
            while (i != root[i]) {
                root[i] = root[root[i]];
                i = root[i];
            }
            return i;
        }
        void join(int a, int b) {
            a = find(a);
            b = find(b);
            root[std::max(a, b)] = std::min(a, b);
        }
        bool same(int a, int b) { return find(a) == find(b); }
    };
    // Moving native rigid bodies share impulse damage with the modular parts.
    J bodyHP = J::obj();
    vector<std::pair<int, V>> nativeStart;
    void wearBody(const Body& b, float impulse) {
        if (b.invMass <= 0 || impulse <= 10.f) return;
        bodyHP[b.id] =
            std::max(0.f, bodyHP.num(b.id, 1.f) - (impulse - 10.f) / (98.f * (1.f + .023f / b.invMass)));
    }
    // Each avatar runs its own input, locomotion, inventory and damage tick.
    // Only one of them advances the shared simulation on a given planet.
    bool extraTurn=false,menuTurn=false;
    int requestedPlanet=-1;
    bool requestedFreighter=false;
    std::set<int> reservedSeats,remoteHeld;
    vector<Part> parts;
    vector<Bond> bonds;
    vector<Cable> wires;
    int grip = -1, driver = -1, source = -1, aim = -1, selection = 1, tint = -1, serial = 0, flash = 0,
        swing = 0, stun = 0, breaks = 0, hits = 0, lastPins = 0, warning = 0;
    float health = 100, day = 1, walk = 0, reach = 11, turn = 0, extent = 48;
    V knock, point, gaitDir{0, 0, -1};
    int standingSeat = -1, standingBlock = -1;
    V inheritedMotion;
    bool releaseMove = false, releaseJump = false;
    bool wiring = false, allowed = false;
    enum Tool { Hammer = Count, Joiner, Bat, Wire, Gun, Hands };
    int hot[9]={Hammer,Joiner,Bat,Wire,Gun,Hands,Hands,Hands,Hands};
    // Keep the recoil visual only: the attack ray and movement never drift.
    int painTicks=0,combo=0;
    float lastLoss=0;
    bool leftJab=false;
    enum class Harm { Other, Gunshot, Pellets, Sniper, Sword, Blast, Fuel, Collision, Drowning, Hunger, Bite, Moonfire };
    Harm lastHarm = Harm::Other;
    struct Bearing {
        float degrees = 0;
        int time = 0;
    };
    // Clockwise from world north. Keep a second sector for fire from two sides.
    static constexpr int bearingLife = 52;
    std::array<Bearing, 2> incomingHits{};
    void signalDamage(float amount, Harm cause = Harm::Other, V from = {}) {
        shieldLoss=0;
        lastLoss = std::min(health, amount);
        lastHarm = cause;
        painTicks = 30;
        if (amount >= health || flat(from).sq() < .0025f) {
            incomingHits = {};
            return;
        }
        float angle = atan2f(from.x, -from.z) * deg;
        auto separated = [&](Bearing hit) {
            return hit.time && fabsf(std::remainder(angle - hit.degrees, 360.f)) > 48.f;
        };
        if (separated(incomingHits[0])) incomingHits[1] = incomingHits[0];
        else if (!separated(incomingHits[1])) incomingHits[1] = {};
        incomingHits[0] = {angle, bearingLife};
    }
    void damageState(J& s) const {
        static constexpr const char* labels[] = {"", "총탄", "산탄", "저격", "근접 공격", "폭발",
                                                  "연료 폭발", "충돌", "호흡 부족", "허기", "물린 상처", "달불"};
        s["damageCause"] = painTicks ? (shieldLoss>0&&lastLoss==0?"방어구":labels[int(lastHarm)]) : "";
        s["lossTail"] = std::min(100.f - health, lastLoss * smooth(painTicks / 21.f));
        J arcs = A{};
        for (int i = 0; i < 2; ++i) {
            auto hit = incomingHits[i];
            if (!hit.time) continue;
            float fade = smooth(hit.time / 24.f);
            float pulse = 1 - smooth((bearingLife - hit.time) / 9.f);
            float radius = 98.f + 13 * pulse + 10 * (1 - fade);
            float span = (i ? 15.f : 20.f + 3 * pulse) * fade;
            float width = (i ? 5.f : 8.f + 3 * pulse) * fade;
            arcs.push(A{hit.degrees, radius, span, width, fade * (i ? .63f : 1.f)});
        }
        s["damageArcs"] = std::move(arcs);
    }
    const char* respawnNotice() const {
        if (!voyage.active) return "작업장 입구에서 다시 시작합니다";
        return homeBed.empty() ? "추락 지점에서 부활  ·  지도에 마지막 사망 위치 표시" : "침대에서 부활  ·  지도에 마지막 사망 위치 표시";
    }
    float pain()const{
        return sat(painTicks/22.f)*(.58f+.42f*sat(lastLoss/24.f));
    }
    bool pairedHands()const{
        return bare()&&toolGroup(item())<0&&item()!=RepairKit;
    }
    float handDrive(float side)const{
        if(!hitHand)return 0;
        if(toolGroup(item())>=0){
            if(side<0)return 0;
            // Contact and chips happen at the start of a strike. Snap forward,
            // then lift the head along a longer recovery arc.
            float t=float(12-hitHand);
            return t<2?.61f+.195f*t:1-smooth((t-2)/9.f);
        }
        if(!combo||!pairedHands())return side>0?sinf(pi*hitHand/12.f):0;
        if((side<0)!=leftJab)return 0;
        float age=float(12-hitHand);
        return age<2?.7f+.15f*age:1-smooth((age-2)*.11f);
    }
    // A capability of the current school connection, never part of a save or Visit.
    bool schoolCreative=false;
    void supplyCreative(){
        if(!schoolCreative)return;
        for(int& n:stock)n=std::max(n,99);
        health=fullness=100;
    }
    int stock[Count]{},activeSlot=0,bagPage=0,grabbedKind=-1,hitHand=0,wallAim=-1;
    bool bagOpen=false,bigMap=false,firstPerson=false;
    // Steering animation lives on the fixed 60 Hz simulation clock.
    float handWheel=0,handVelocity=0;
    M steeringPose(int seat) const {
        float angle=seat==driver?-handWheel*1.17f:0;
        return M::pose({0,1.265f,-.62f},Q::axis(right,65.f*rad)*Q::axis(up,angle));
    }
    int equipped=-1;
    int current()const{return wiring?int(Wire):item();}
    static bool isTool(int k){return k>=RepairKit&&k<=GemHoe;}
    static bool isResource(int k){return (k>=OilFuel&&k<=GemHoe)||armorItem(k)||dish(k)||k==Oxygen||k==Fillet||k==Kelp||(k>=WildBerry&&k<=GameMeat)||k==Feather||k==CloudFlower||k==BearPelt||k==RaptorFang||k==DeepPearl||isShipment(k);}
    static int actual(int k){
        if(k>=IronWheels&&k<=GemSkids)return k<IronBoat?Wheels:k<IronSkids?Boat:Skids;
        return k;
    }
    static float resilience(const Part& b){
        if(b.materialKit>=IronWheels&&b.materialKit<=GemSkids){
            constexpr float grade[]={1.52f,1.78f,2.20f};
            return grade[(b.materialKit-IronWheels)%3];
        }
        return vehicleBase(b.type)||b.type==Locomotive||b.type==Rowboat?1.28f:1.f;
    }
    bool bare()const{return item()==Hands||item()<Count;}
    bool placing()const{return item()>=0&&item()<Count&&item()!=Apple&&!isResource(item())&&!wiring;}
    static string itemLabel(int k){
        if(k<0||k>Hands)return "";
        return k<Count?catalog[k].label:k==Hands?"맨손":toolLabels[k-Count];
    }
    static constexpr int tools[] = {Hammer, Joiner, Bat, Wire, Gun};
    static constexpr const char* toolLabels[] = {"망치", "결합 공구", "배트", "전선", "블록 건"};
    static constexpr int glueRecipe = Count + 2;
    bool sticky = false;
    string joinAnchor;
    int slot = 0, batFrames = 0, throwFrames = 0, pushing = -1, useFrames = 0, hover = -1,
        originalPaint = -1;
    Part plan;
    bool showPlan = false, validPlan = false, planUnder = false;
    int planPins = 0;
    const char* planIssue=nullptr;
    const char* planMessage()const{
        return showPlan&&planIssue?planIssue:"놓을 바닥이나 부품을 조준하세요";
    }
    // Window preferences live outside saved game state.
    static constexpr int pauseTop=204, pausePitch=63, pauseButtonHeight=55;
    bool desktopFullscreen=false;
    bool palette = false, dismantle = false, below = false, under = false, pending = false;
    V water, waterHalf, hill;
    float yardGravity = 19.f;
    // The renderer, tyres, walking controller and throw predictor sample the same test hill.
    static float basin(V p,V center,V half){
        // Six metres of shallow launch apron, then a smooth slope to the dive pool.
        float edge=std::min(half.x-fabsf(p.x-center.x),half.z-fabsf(p.z-center.z));
        return -42.f*smooth((edge-6.f)/43.f);
    }
    float road(V p) const {
        if(voyage.active)return terrainHeight(p);
        if(afloat(p))return basin(p,water,waterHalf);
        if(!voyage.edits.empty())return terrainHeight(p);
        return hillSurface(p);
    }
    float hillSurface(V p)const{
        if (hill.y <= 0) return 0;
        float along = sat((50.f - fabsf(p.z - hill.z)) / 45.f);
        float across = sat((27.f - fabsf(p.x - hill.x)) / 18.f);
        return hill.y * along * across;
    }
    float gradient(V p, V direction) const {
        return (trackHeight(p + direction * 1.89f) - trackHeight(p - direction * 1.89f)) / 3.78f;
    }
    static float slopeSin(float grade) { return grade / sqrtf(1.f + grade * grade); }
    static float thrust(float mass, int motors, float traction) {
        return std::min(32.f * traction, 800.f * motors / mass);
    }
    bool afloat(V p) const {
        if(voyage.active)return p.y<.15f&&voyage.seaAt({p.x,-.1f,p.z});
        return waterHalf.x > 0 && waterHalf.z > 0 && fabsf(p.x - water.x) < waterHalf.x &&
               fabsf(p.z - water.z) < waterHalf.z;
    }
    static constexpr float partsTop = 135, partsPitch = 88, wallTop = 434, floorTop = 594, panelPitch = 63;
    static int cellAt(float x, float y) {
        if(x>=-298&&x<64&&y>=76&&y<125)return shelfButton;
        x += 507;
        if (y >= 724) {
            if (x < 0 || x >= 1020 || y >= 778 || fmodf(x,204.f)>196.f) return -1;
            int tile = int(x / 204.f);
            return tile < 4 ? Door + tile : glueRecipe;
        }
        if (y >= wallTop) {
            bool floor = y >= floorTop;
            x -= 96;
            y -= floor ? floorTop : wallTop;
            if (x < 0 || x >= 927 || y >= 2*panelPitch || fmodf(x, 103.f) > 96 ||
                fmodf(y, panelPitch) > panelPitch-6) return -1;
            return (floor ? FloorFirst : WallFirst) + int(y / panelPitch) * 9 + int(x / 103);
        }
        y -= partsTop;
        if (x < 0 || x >= 1022 || y < 0 || y >= 3*partsPitch || fmodf(x, 146.f) > 138 ||
            fmodf(y, partsPitch) > partsPitch-6) return -1;
        int tile = int(y / partsPitch) * 7 + int(x / 146);
        return tile <= MachineGun ? tile : Count + tile - MachineGun - 1;
    }
    bool building = false, aimThrow = false, strong = false, chargingThrow = false;
    int wireAim = -1;
    float throwPower = .5f;
    static V wirePoint(V a, V b, float t) {
        return mix(a, b, t) + up * (4 * t * (1 - t) * std::min(2.5f, (a - b).len() * .35f + .53f));
    }
    V jack(int i) const {
        auto& b = parts[i];
        return b.visualPose() * b.localJack();
    }
    // The visible jack is outside the body's box. Pick it separately without letting a
    // wire in front of it steal the add action, or reaching through intervening blocks.
    void aimJack(const Camera& c, float range) {
        if ((!wiring && source < 0) || driver >= 0 || grip >= 0 || palette) return;
        for (int i = 0; i < size(); ++i) {
            if (!live(i) || !parts[i].port()) continue;
            V d = jack(i) - c.eye;
            float along = dot(d, c.forward);
            if (along <= .2f || along > range) continue;
            float radius = std::clamp(along * .022f, .22f, .33f);
            if ((d - c.forward * along).sq() > radius * radius) continue;
            aim = i;
            range = along;
        }
    }
    bool portAimed() const { return live(aim) && parts[aim].port(); }
    bool alreadyWired(int a, int b) const {
        if (a > b) std::swap(a, b);
        for (auto e : wires)
            if (e.a == a && e.b == b) return true;
        return false;
    }
    void aimWire(const Camera& c, float range) {
        wireAim = -1;
        if (!wiring && (item()==Joiner || (live(aim) && opening(parts[aim].type)))) return;
        if (driver >= 0 || grip >= 0 || palette || (!wiring && source >= 0)) return;
        float best = 1e9f;
        for (int k = 0; k < int(wires.size()); k++) {
            auto e = wires[k];
            V a = jack(e.a), b = jack(e.b), p = a;
            // The arch stays within 2.5 m of its chord. Skip distant runs
            // without losing a long cable that crosses the player's reach.
            V ab = b - a;
            float u = sat(dot(c.eye - a, ab) / std::max(1.e-8f, ab.sq()));
            if ((a + ab * u - c.eye).sq() > (range + 2.7f) * (range + 2.7f)) continue;
            for (int j = 1; j <= 12; j++) {
                V q = wirePoint(a, b, j / 12.f), d = q - p;
                V projected = d - c.forward * dot(d, c.forward);
                float t = sat(dot(c.eye - p, projected) / std::max(1e-8f, projected.sq()));
                V closest = p + d * t - c.eye;
                float along = dot(c.forward, closest);
                if (along > .2f && along < range) {
                    float miss = (closest - c.forward * along).len();
                    // At a crossing prefer the strand under the reticle, then the nearer one.
                    float score = miss / along + along * .00003f;
                    if (miss < .155f && score < best) {
                        wireAim = k;
                        best = score;
                    }
                }
                p = q;
            }
        }
    }
    void cancelThrow() {
        chargingThrow = aimThrow = strong = false;
        throwPower = .5f;
        trajectory.clear();
        collisionTarget.clear();
    }
    float runBlend = 0, driveInput = 0;
    bool ballastInput=false;
    V throwSpeed, landing;
    vector<V> trajectory;
    string collisionTarget, meterId, watchCell;
    bool pinned = false;
    int item() const {
        if(equipped>=RifleKit&&equipped<=SniperKit)return Gun;
        if(equipped==Club)return Bat;
        if(equipped==ScrewKit)return Joiner;
        if(equipped==WireKit)return Wire;
        return equipped>=0?equipped:tools[slot];
    }
    int hammerPaint() const { return tint >= 0 ? tint : catalog[selection].paint; }
    vector<int> held;
    vector<V> ghost;
    vector<float> angles;
    // World-space snap guide is independent of the pose locked to the hands.
    vector<V> placement;
    vector<float> placementYaw;
    bool carryValid = false, carryUnder = false;
    int carryPins = 0;
    static constexpr float dt = 1.f / 60;
    int size() const { return int(parts.size()); }
    bool live(int i) const { return i >= 0 && i < size() && parts[i].alive; }
    bool seating(int i)const{return live(i)&&(parts[i].type==Control||parts[i].type==Chair);}
    bool passenger()const{return live(driver)&&parts[driver].type==Chair;}
    string name(int i) const { return live(i) ? parts[i].id : ""; }
    int index(const string& id) const {
        for (int i = 0; i < size(); i++)
            if (live(i) && parts[i].id == id) return i;
        return -1;
    }
    int get(string id) const {
        int i = index(id);
        require(i >= 0, "Unknown block: " + id);
        return i;
    }
    static int type(const string& key) {
        for (int i = 0; i < Count; i++)
            if (key == catalog[i].key) return i;
        throw std::runtime_error("Unknown part: " + key);
    }
    static V flat(V p) { return {p.x, 0, p.z}; }
    bool carrying(int i) const { return std::binary_search(held.begin(), held.end(), i)||remoteHeld.contains(i); }
    bool motorContact(const Bond& e) const {
        int kind = parts[e.a].type;
        return e.hp > 0 && e.n > 0 && parts[e.b].type == kind && verticalJoint(e) &&
               (kind == Motor || (kind == Rotor && e.n == 4));
    }
    Groups groups(bool electric = false) const {
        Groups g(size());
        if (electric)
            for (auto e : wires)
                g.join(e.a, e.b);
        // A snapped motor connector conducts only while the joint exists. Never
        // turn a chassis or arbitrary supporting plate into a power cable.
        for (const auto& e : bonds)
            if (!electric || motorContact(e)) g.join(e.a, e.b);
        if(electric)connectBelts(g);
        return g;
    }
    // The 12 x 8 airframe has the widest diagonal in the catalogue.
    // Leave room for floating point roundoff at the tips of the wings.
    static constexpr float maxPartSpan=14.43f;
    // SAT against upright oriented boxes. Returns minimum translation axis (a -> b).
    static float overlap(const Part& a, const Part& b, V& normal) {
        V d = b.center() - a.center(), A = a.half(), B = b.half();
        float depth = A.y + B.y - fabsf(d.y);
        if (depth < -.001f || fabsf(d.x) > maxPartSpan || fabsf(d.z) > maxPartSpan) return -1;
        normal = up * (d.y < 0 ? -1.f : 1.f);
        auto u = a.q() * right, v = a.q() * front, r = b.q() * right, s = b.q() * front;
        for (V axis : {u, v, r, s}) {
            float proj = dot(d, axis);
            float pen = A.x * fabsf(dot(u, axis)) + A.z * fabsf(dot(v, axis)) + B.x * fabsf(dot(r, axis)) +
                        B.z * fabsf(dot(s, axis)) - fabsf(proj);
            if (pen < depth) {
                depth = pen;
                normal = axis * (proj < 0 ? -1.f : 1.f);
            }
        }
        return depth;
    }
    const char* obstruction(const Part& a, int omit = -1, bool skipHeld = false) const {
        if (!std::isfinite(a.p.sq()) || a.p.y > 100 || fabsf(a.p.x) > extent || fabsf(a.p.z) > extent)
            return "건설 범위를 벗어났습니다";
        if (a.p.y < road(a.p) - .002f || (terrainEnabled()&&terrainOverlaps(a)))
            return "지형과 겹칩니다";
        if (nearFort(a.p))
            for (auto& m : fort) if (wallPush(m, a).sq() > .000004f) return "성벽과 겹칩니다";
        V n;
        for (int i = 0; i < size(); i++)
            if (live(i) && i != omit && !(skipHeld && carrying(i)) && overlap(a, parts[i], n) > .002f)
                return "다른 부품과 겹칩니다";
        return nullptr;
    }
    bool blocked(const Part& a, int omit = -1, bool skipHeld = false) const {
        return obstruction(a,omit,skipHeld)!=nullptr;
    }
    // Merely driving into a bumper never
    // creates a bond. Only an explicit snap can latch the sockets.
#include "block_armor.inl"
#include "block_combat.inl"
#include "block_movement.inl"
    // Links are stored in increasing local X or Z order. link() checks the
    // reverse order too, so either end of a row can be built first.
    enum Coupling { NoCoupling, Lengthwise, SideBySide, FloorEdge, StickyFace };
    Coupling dockPreview = NoCoupling;
    static bool vehicleBase(int kind) { return kind == Wheels || kind == Skids || poweredHull(kind) || kind==Starframe; }
    static Coupling coupling(const Part& a, const Part& b) {
        if (a.type != b.type || !vehicleBase(a.type) ||
            fabsf(std::remainder(a.yaw - b.yaw, 360.f)) > .02f) return NoCoupling;
        V d = a.q().inverse() * (b.p - a.p);
        if (fabsf(d.y) >= .003f) return NoCoupling;
        if (fabsf(d.x) < .01f && fabsf(d.z - a.spec().d) < .01f) return Lengthwise;
        if (fabsf(d.z) < .01f && fabsf(d.x - a.spec().w) < .01f) return SideBySide;
        return NoCoupling;
    }
    struct Neighbours {
        bool left = false, right = false, nose = false, tail = false;
    };
    vector<Neighbours> neighbours() const {
        vector<Neighbours> result(size());
        for (const auto& e : bonds) {
            auto kind = coupling(parts[e.a], parts[e.b]);
            if (kind == Lengthwise) result[e.a].tail = result[e.b].nose = true;
            if (kind == SideBySide) result[e.a].right = result[e.b].left = true;
        }
        return result;
    }
    // Edge connectors use the same one-cell pitch as the top studs. A quarter
    // turn can pair a narrow strip with just part of a larger panel's edge.
    static bool floorPair(const Part& a, const Part& b) {
        return (floorKind(a.type) || floorKind(b.type)) && floorPanel(a.type) && floorPanel(b.type) &&
               fabsf(a.p.y - b.p.y) < .003f;
    }
    static int edgePins(const Part& a, const Part& b, J* pairs = nullptr) {
        float angle = std::remainder(b.yaw - a.yaw, 180.f);
        if (fabsf(std::remainder(angle, 90.f)) > .02f) return 0;
        V center = a.q().inverse() * (b.p - a.p);
        auto e = a.half(), f = b.half();
        if (fabsf(angle) > 45.f) std::swap(f.x, f.z);
        int axis = fabsf(fabsf(center.x) - e.x - f.x) < .003f ? 0 : 2;
        int along = 2 - axis;
        if (fabsf(fabsf(center[axis]) - e[axis] - f[axis]) >= .003f) return 0;
        float lo = center[along] - f[along] + e[along];
        if (fabsf(lo - roundf(lo)) > .003f) return 0;
        int begin = std::max(0, int(roundf(lo)));
        int end = std::min(int(2*e[along]), int(roundf(lo) + 2*f[along]));
        if (end <= begin) return 0;
        if (pairs) {
            float sign = std::copysign(1.f, center[axis]);
            V p{};
            p[axis] = sign * (e[axis] - .5f);
            auto socket = [](V v, const Part& part) {
                V x = v + part.half();
                return int(floorf(x.z)) * part.spec().w + int(floorf(x.x));
            };
            for (int j = begin; j < end; ++j) {
                p[along] = j + .5f - e[along];
                V neighbour = p;
                neighbour[axis] += sign;
                V local = b.q().inverse() * (a.q() * (neighbour - center));
                pairs->push(A{socket(p, a), socket(local, b)});
            }
        }
        return end - begin;
    }
    static int pins(const Part& a, const Part& b) {
        if(treePart(a.type)&&treePart(b.type))return faceStrength(a,b);
        if (floorPair(a, b)) return edgePins(a, b);
        auto joint = coupling(a, b);
        if (joint != NoCoupling) return joint == SideBySide ? a.spec().d : a.spec().w;
        auto& s = a.spec();
        auto& t = b.spec();
        if (!s.studs || fabsf(a.p.y + s.h - b.p.y) > .003f || fabsf(std::remainder(a.yaw - b.yaw, 90.f)) > .02f)
            return 0;
        if (flat(a.p - b.p).sq() > maxPartSpan*maxPartSpan) return 0;
        int n = 0;
        for (int j = 0; j < s.w * s.d; j++) {
            V p = b.q().inverse() * (a.stud(j) - b.p);
            float x = p.x + (t.w - 1) * .5f, z = p.z + (t.d - 1) * .5f;
            if (x > -.003f && z > -.003f && x < t.w - .997f && z < t.d - .997f &&
                fabsf(x - roundf(x)) < .003f && fabsf(z - roundf(z)) < .003f)
                n++;
        }
        return n;
    }
#include "block_join.inl"
    int link(int a, int b) {
        // Only adjacent parts can be linked. Reject distant candidates
        // before scanning the existing joints of a large floor or wall.
        if (flat(parts[a].p - parts[b].p).sq() > maxPartSpan*maxPartSpan) return 0;
        int n = pins(parts[a], parts[b]);
        if (!n) {
            std::swap(a, b);
            n = pins(parts[a], parts[b]);
        }
        if (!n) return 0;
        for (const auto& e : bonds)
            if ((e.a == a && e.b == b) || (e.b == a && e.a == b)) return 0;
        bonds.push_back({a, b, n});
        return n;
    }
    int connect(int i) {
        int n = 0;
        for (int j = 0; j < size(); j++)
            if (live(j) && i != j && parts[i].type!=RockCube && parts[j].type!=RockCube) n += link(i, j);
        return n;
    }
    void isolate(int i) {
        std::erase_if(bonds, [&](Bond e) { return e.a == i || e.b == i; });
        parts[i].on = false;
    }
    void uncable(int i) {
        std::erase_if(wires, [&](Cable e) { return e.a == i || e.b == i; });
        if (source == i) source = -1;
    }
    void cable(int a, int b, bool remove = false) {
        require(a != b && parts[a].port() && parts[b].port(), "전원 단자가 있는 서로 다른 부품을 선택하세요");
        if (a > b) std::swap(a, b);
        for (auto it = wires.begin(); it != wires.end(); ++it)
            if (it->a == a && it->b == b) {
                require(remove, "이미 연결된 전선입니다");
                wires.erase(it);
                return;
            }
        require(!remove, "전선이 없습니다");
        wires.push_back({a, b});
    }
    int add(const J& j, bool restoring = false) {
        Part p;
        p.id = j.str("id");
        p.type = type(j.str("kind"));
        if(p.type==Crude){p.type=Reservoir;p.crudeUnits=1;}
        if(actual(p.type)!=p.type){p.materialKit=p.type;p.type=actual(p.type);}
        if(j.has("builtWith")){
            int m=type(j.str("builtWith"));
            if(actual(m)==p.type&&m>=IronWheels&&m<=GemSkids)p.materialKit=m;
        }
        p.p = vec(j.at("at"));
        p.v = vec(j.at("velocity"));
        if(p.type==Miner||p.type==OilRig){
            p.vein=vec(j.at("vein"));
            if(!restoring){
                p.vein=findVein(p);
                require(!voyage.active||p.vein.sq()>0,p.type==Miner?"원석에 맞춰 배치하세요":"석유층을 조준하세요");
                require(ownerOf(p.vein)<0,"이미 채굴기가 연결된 광맥입니다");
            }
        }
        if(p.type==Control)p.gear=std::clamp(j.integer("gear",-1),-1,int(GearCount)-1);
        if(restoring&&spaceCore(p.type)){
            p.orbit=j.yes("orbit");
            if(p.orbit)p.nav.load(j.at("navigation"));
        }
        if(restoring&&machine(p.type)){
            p.crudeUnits=std::clamp(j.integer("crudeUnits",p.crudeUnits),0,32);
            p.turnout=std::clamp(j.integer("turnout"),0,3);
            for(int l=0;l<3;++l)p.products[l]=std::clamp(int(j.at("products")[l].real()),0,100);
            p.inlet=vec(j.at("inlet"),{0,0,1});
            if(j.has("cargo")&&!j.str("cargo").empty()){
                int k=type(j.str("cargo"));
                require(k<Count,"저장된 생산품을 확인하세요");
                p.cargo=k;
            }
            p.process=std::clamp(j.integer("process"),0,cycleFrames(p.type));
        }
        p.yaw = std::remainder(j.num("yaw"), 360.f);
        p.paint = j.integer("paint", p.spec().paint);
        if(int n=furnishingModes(p.type))p.motif=std::clamp(j.integer("motif"),0,n-1);
        if (opening(p.type)) {
            p.open = j.yes("open",p.type == Pane);
            p.aperture = sat(j.num("aperture", p.open ? 1.f : 0.f));
        }
        p.charge = p.type == Battery ? std::clamp(j.at("charge").real(40), 0., cellCapacity) : 0;
        p.oil = generator(p.type) || canister(p.type)
                    ? std::clamp(j.at("fuel").real(canister(p.type) ? 30. : 0.), 0., 120.)
                    : 0;
        require(!p.id.empty() && (restoring || index(p.id) < 0) && p.paint >= 0 && p.paint < 7 && p.v.len() <= 150 &&
                    std::isfinite(p.yaw),
                "Invalid block ID, colour or velocity");
        require(restoring ? std::isfinite(p.p.sq()) : !blocked(p), "블록이 겹치거나 작업장을 벗어납니다");
        if (restoring) {
            p.hp = sat(j.num("hp", 1));
            p.on = j.yes("on");
            p.stress = j.num("stress");
            p.spin = j.num("spin");
            p.rpm = sat(j.num("rpm"));
            p.steering = j.num("steering");
            p.pitch = j.num("pitch");
            p.bank = j.num("bank");
            p.frameYaw = j.num("frameYaw", p.yaw);
            p.hoverHeight = j.num("hoverHeight", -1);
            p.pivot = vec(j.at("pivot"));
            p.lastImpulse = j.num("impulse");
            p.hitFrame = j.integer("hitFrame", -1000);
            if (p.type == Fuel && p.oil > 0) p.ignition = std::clamp(j.integer("ignition"), 0, 15);
            p.tumble = std::clamp(j.integer("tumble"), 0, Part::tumbleDuration);
            for (int k = 0; k < 4; k++)
                p.travel[k] = j.at("travel")[k].f();
            p.contacts = j.integer("contacts");
            p.support = j.num("supportedMass");
            p.pressure = sat(j.num("brakePressure"));
            p.drift = sat(j.num("drift"));
            p.grade = j.num("grade");
            if(j.yes("failed"))p.fail();
            p.topSpeed = j.num("topSpeed");
            p.load = j.num("load");
        }
        int i = restoring ? size() : 0;
        while (i < size() && live(i))
            i++;
        if (i == size()) {
            parts.push_back(p);
        } else {
            for (auto& round : rounds)
                if (round.mount == i) round.mount = -1;
            parts[i] = p;
        }
        if (!restoring && j.yes("snap", true)) {
            auto previous=bonds.size();
            lastPins = connect(i);
            if(lastPins&&vehicleBase(p.type)){
                Groups original(size());
                for(size_t k=0;k<previous;++k)original.join(bonds[k].a,bonds[k].b);
                auto& e=bonds[previous];
                markSeam(previous,original,e.a,e.b);
            }
            // A part fitted in motion starts with the velocity of its mount.
            if (lastPins && !j.has("velocity"))
                for (auto& edge : bonds)
                    if (edge.a == i || edge.b == i) {
                        parts[i].v = parts[edge.a == i ? edge.b : edge.a].v;
                        break;
                    }
        }
        if(voyage.active&&!restoring&&p.type==Workbench)quests.credit(putBench);
        return i;
    }
    static void note(World& w, string msg, const char* sound = "click") {
        w.message = msg;
        w.messageUntil = w.frame + 105;
        if (w.sounds.size() < 48 && w.data.at("assets").has(sound)) w.sounds.push_back({sound, -6, false, ""});
    }
    void lift(int i, bool single) {
        require(grip < 0 && driver < 0, "들고 있는 조립체를 먼저 놓으세요");
        if(!remoteHeld.empty()||!reservedSeats.empty()){
            auto net=groups();
            for(int j:remoteHeld)require(!live(j)||!net.same(i,j),"다른 탐험가가 들고 있습니다");
            for(int j:reservedSeats)require(!live(j)||!net.same(i,j),"탑승 중인 탈것입니다");
        }
        if (single){checkRemoval(i);isolate(i);}
        auto g = groups();
        held.clear();
        for (int j = 0; j < size(); j++)
            if (live(j) && g.same(i, j)) {
                held.push_back(j);
                parts[j].v = {};
                parts[j].on = false;
                parts[j].tumble = 0;
                parts[j].rpm = 0;
                parts[j].pitch = parts[j].bank = 0;
                parts[j].pivot = {};
                parts[j].travel = {};
            }
        // Tethers to fixed stations unplug. Internal cables stay with a lifted vehicle.
        std::erase_if(wires, [&](Cable e) { return carrying(e.a) != carrying(e.b); });
        if (parts[i].type == Battery) {
            meterId = watchCell = parts[i].id;
            pinned = true;
        } else if (parts[i].port() || parts[i].type == Skids) {
            meterId = parts[i].id;
            pinned = false;
        }
        grip = i;
        originalPaint = parts[i].paint;
        cancelThrow();
        pending = false;
        turn = 0;
        below = under = false;
        wiring = false;
        building = false;
        aimThrow = false;
        batFrames = 0;
        swing = 0;
        source = -1;
        allowed = false;
    }
    void preview(V at, float targetAngle) {
        ghost.clear();
        angles.clear();
        allowed = true;
        lastPins = 0;
        auto q = Q::axis(up, (targetAngle - parts[grip].yaw) * rad);
        for (int j : held) {
            Part t = parts[j];
            t.p = at + q * (t.p - parts[grip].p);
            t.yaw = std::remainder(t.yaw + targetAngle - parts[grip].yaw, 360.f);
            ghost.push_back(t.p);
            angles.push_back(t.yaw);
            if (blocked(t, -1, true)) allowed = false;
            for (int k = 0; k < size(); k++)
                if (live(k) && !carrying(k)) lastPins += std::max(pins(t, parts[k]), pins(parts[k], t));
        }
    }
    void release(V velocity = {}, bool snap = true) {
        require(grip >= 0 && allowed && ghost.size() == held.size(), "놓을 공간이 부족합니다");
        for (size_t k = 0; k < held.size(); k++) {
            auto& b = parts[held[k]];
            b.p = ghost[k];
            b.yaw = angles[k];
            b.v = velocity;
        }
        if (snap) {
            auto firstNew = bonds.size();
            auto before=groups();
            for (int j : held)
                connect(j);
            if (dockPreview==StickyFace && live(aim) && !carrying(aim) && faceStrength(parts[aim],parts[grip]))
                fasten(aim,grip,Bond::Glue);
            for (size_t k = firstNew; k < bonds.size(); ++k) {
                auto& edge = bonds[k];
                if (carrying(edge.a) == carrying(edge.b)) continue;
                markSeam(firstNew,before,edge.a,edge.b);
                auto& anchor = parts[carrying(edge.a) ? edge.b : edge.a];
                for (int j : held) parts[j].v = anchor.v;
                break;
            }
        }
        grip = -1;
        held.clear();
        ghost.clear();
        angles.clear();
        building = aimThrow = false;
        trajectory.clear();
        allowed = false;
        turn = 0;
    }
    void refuel(int gen, int tank) {
        auto& g = parts[gen];
        auto& t = parts[tank];
        require(!g.failed&&!t.failed,"고장 난 부품을 먼저 수리하세요");
        checkRemoval(tank);
        require(generator(g.type) && t.type == tankFor(g.type),
                g.type == Fusion ? "핵융합 발전기에는 우라늄통을 사용하세요" : "연료 발전기에는 연료통을 사용하세요");
        require(t.oil > 0, "빈 통입니다");
        require(!carrying(gen) && (!carrying(tank) || held.size() == 1), "통 한 개만 들어 넣으세요");
        require(carrying(tank) || (g.p - t.p).len() <= 5, "통을 발전기에서 5m 이내로 옮기세요");
        double use = std::min(120. - g.oil, t.oil);
        require(use > 0, "연료가 가득 찼습니다");
        g.oil += use;
        t.oil -= use;
        if (t.oil < 1.e-10) {
            isolate(tank);
            uncable(tank);
            t.alive = false;
            if (carrying(tank)) {
                grip = -1;
                held.clear();
                ghost.clear();
                angles.clear();
                building = aimThrow = false;
                trajectory.clear();
                allowed = false;
            }
        }
    }
    struct Circuit;
#include "block_gears.inl"
#include "block_integrity.inl"
    struct Circuit {
        GearInventory gearParts;
        int gear=Neutral, gears=1;
        bool manual=false;
        vector<int> modules;
        int train = -1, motor = -1, cell = -1, car = -1, rotor = -1, blade = -1, hull = -1;
        vector<int> motors, axles, rotors, blades, hulls, shaftCounts, turrets;
        int wing=-1;
        V wingCenter{};
        vector<int> jets;
        float isotope=0;
        bool spacecraft()const{return (gear==AirGear||isotope>0)&&wing>=0&&cell>=0&&!jets.empty();}
        int wiredCell = -1;
        float mass = 0;
        bool aircraft() const { return rotor >= 0 && blade >= 0; }
        bool propulsion() const { return (!manual && gear!=Neutral) && (spacecraft() || (cell >= 0 && (aircraft() || hull >= 0 || train >= 0 || (motor >= 0 && car >= 0)))); }
        bool complete() const { return propulsion() || (!turrets.empty() && wiredCell >= 0); }
    };
    Circuit bus(int seat, Groups& g, Groups& net) const {
        Circuit c;
        int wingCount=0;
        // Each aligned rotor shaft has at most one motor directly beneath it.
        // Zero is the terminator. Indices are stored plus one to include part 0.
        vector<int> shaft(size()), blade(size());
        for (const auto& e : bonds)
            if (parts[e.a].type == Rotor && e.n == 4 && e.hp > 0 && verticalJoint(e)) {
                if(parts[e.b].type==Propeller&&net.same(e.a,seat)&&g.same(seat,e.a))++c.gearParts.bladeMounts;
                if(parts[e.a].failed||parts[e.b].failed)continue;
                if (parts[e.b].type == Propeller) blade[e.a] = e.b + 1;
                if (motorContact(e)) shaft[e.b] = e.a + 1;
            }
        for (int j = 0; j < size(); j++)
            if (live(j) && g.same(seat, j)) {
                c.mass += parts[j].spec().mass;
                int kind=parts[j].type;
                if(kind==TrackUnit&&net.same(seat,j))c.gearParts.trackMount(parts[j],parts[seat]);
                if(parts[j].failed||parts[seat].failed)continue;
                c.gearParts.count(parts[j],j,parts[seat],net.same(seat,j));
                if(kind==FloatPod){
                    c.hulls.push_back(j);
                    if(c.hull<0)c.hull=j;
                }
                if(spaceCore(kind)||kind==Airfoil){
                    if(c.wing<0)c.wing=j;
                    c.wingCenter+=parts[j].p;
                    ++wingCount;
                }
                if (!net.same(seat, j)) continue;
                auto& p = parts[j];
                if(p.type==Jet)c.jets.push_back(j);
                if(railDrive(p.type)&&c.train<0)c.train=j;
                if(p.type==ScrewPod||p.type==TrimTank||p.type==VectorJet)c.modules.push_back(j);
                if(p.type==Fusion)c.isotope+=float(p.oil);
                if (p.type == MachineGun) c.turrets.push_back(j);
                if (p.type == Wheels||p.type==DriveTyre||p.type==TrackUnit) {
                    if (c.car < 0) c.car = j;
                    c.axles.push_back(j);
                }
                if (poweredHull(p.type)) {
                    if (c.hull < 0||p.type==Submarine) c.hull = j;
                    c.hulls.push_back(j);
                }
                if (p.type == Motor) {
                    c.motor = j;
                    c.motors.push_back(j);
                }
                if (p.type == Rotor && blade[j]) {
                    c.rotor = j;
                    c.blade = blade[j] - 1;
                    c.blades.push_back(c.blade);
                    int count = 0;
                    for (int k = j; k >= 0; k = shaft[k] - 1) {
                        c.rotors.push_back(k);
                        ++count;
                    }
                    c.shaftCounts.push_back(count);
                }
                // The mounted battery anchors the circuit. Energy belongs to the entire wired bank.
                if (p.type == Battery && c.cell < 0) c.cell = j;
            }
        selectCircuit(c,seat);
        if(wingCount)c.wingCenter=c.wingCenter/float(wingCount);
        // A wired, off-platform supply can feed a fixed gun, never a drivetrain.
        c.wiredCell = c.cell;
        if (c.cell < 0 && !c.turrets.empty())
            for (int k = 0; k < size(); ++k)
                if (live(k) && !carrying(k) && !parts[k].failed && parts[k].type == Battery && net.same(seat, k)) {
                    c.wiredCell = k;
                    break;
                }
        return c;
    }
    void switchOn(int i, bool value) {
        require(parts[i].type == Control && !carrying(i), "제어석을 선택하세요");
        if (value) {
            require(!parts[i].failed,"운전 제어석 고장 · 망치로 수리하세요");
            auto g = groups(), net = groups(true);
            auto c = bus(i, g, net);
            require(!c.manual,"노와 돛은 시동 없이 움직입니다");
            require(c.gear!=Neutral||!c.turrets.empty(),"기어와 부품 결합 · 배선을 확인하세요");
            if(c.wing>=0)require(c.spacecraft(),"제트 모터, 배터리, 우라늄이 든 핵융합 발전기의 결합과 배선을 확인하세요");
            require(c.complete(), "제어석과 배터리, 구동 부품 또는 머신건의 결합과 배선을 확인하세요");
            double stored = 0;
            for (int k = 0; k < size(); k++)
                if (live(k) && !parts[k].failed && parts[k].type == Battery && net.same(i, k)) stored += parts[k].charge;
            require(stored > 0, "연결된 배터리가 모두 방전됐습니다");
            for (int j = 0; j < size(); j++)
                if (live(j) && parts[j].type == Control && g.same(i, j)) parts[j].on = false;
        }
        parts[i].on = value;
        parts[i].hoverHeight = -1;
    }
    struct BatteryBank {
        vector<int> cells, panels, generators, machines;
        vector<std::pair<int, Circuit>> loads;
        double stored = 0, requested = 0;
    };

    // One interval is solved once per electrical component. Limiting cells take
    // only what they can accept or supply. Their share goes to the rest immediately.
    template <typename Limit, typename Apply>
    static double distribute(const vector<int>& ids, double amount, Limit limit, Apply apply) {
        if (amount <= 0 || ids.empty()) return 0;
        vector<std::pair<double, int>> limits;
        for (int id : ids) {
            double room = limit(id);
            if (room > 0) limits.emplace_back(room, id);
        }
        std::sort(limits.begin(), limits.end());
        double remaining = amount;
        auto count = limits.size();
        for (auto [available, id] : limits) {
            double share = std::min(available, remaining / double(count--));
            apply(id, share);
            remaining -= share;
        }
        return amount - remaining;
    }

    float requestedPower(const Circuit& c, int i, float throttle) const {
        auto* operatorYard=this;
        if(fight)for(auto* player:fight->actors)if(player->yard->driver==i){
            operatorYard=player->yard.get();
            break;
        }
        bool active=operatorYard->driver==i;
        float brake=driveInput;
        if(operatorYard!=this){
            throttle=operatorYard->driveOrder.forward;
            brake=operatorYard->driveOrder.jump?1.4f:0.f;
        }
        float gunRate = float(c.turrets.size()) * (.08f + (active && operatorYard->mountDelay > 0 ? 1.35f : 0.f));
        if(c.spacecraft()){
            // Keep takeoff at full load. In thin air and vacuum less power
            // is needed to maintain momentum on long round trips.
            const auto& frame=parts[c.wing];
            float density=frame.orbit?0.f:1.f-smooth((frame.p.y-240.f)/cloudBase);
            float demand=active?std::max(0.f,throttle):0.f;
            return gunRate+float(c.jets.size())*((.45f+1.65f*demand)*(1-density)+(4.f+28.f*demand)*density);
        }
        if (!c.propulsion()) return gunRate;
        float rate = c.aircraft() ? (1.6f + (active ? fabsf(throttle) * 1.3f + brake : 0.f))
                                  : (.36f + (active ? fabsf(throttle) * 2.4f : 0.f));
        if (c.aircraft()) {
            float n = float(c.rotors.size());
            rate *= n * (.72f + .28f * std::clamp(c.mass / (28.f * n), .5f, 2.f));
        } else if (c.hull >= 0) {
            if(c.gear==DiveGear){
                bool pump=active&&(operatorYard==this?ballastInput:operatorYard->driveOrder.jump||operatorYard->driveOrder.sprint);
                float load=std::clamp(c.mass/(42.f*float(c.hulls.size())),.55f,2.f);
                return gunRate+.19f*float(c.hulls.size())+load*((pump?.64f:0.f)+(active?fabsf(throttle)*1.42f:0.f));
            }
            float n = float(c.hulls.size() + c.motors.size());
            rate *= n * (.8f + .2f * std::clamp(c.mass / (21.f * n), .5f, 4.f));
        } else {
            if(c.train>=0){
                float traction=active&&brake==0?fabsf(throttle):0.f;
                return gunRate+.15f+traction*1.5f*std::clamp(c.mass/44.f,.7f,3.f);
            }
            // Uphill work adds mass * g * sin(angle) to the requested tractive effort.
            float grade = gradient(parts[c.car].p, parts[c.car].q() * front);
            float gas = active && brake == 0 ? throttle : 0.f;
            float motors = float(c.motors.size());
            float load = std::clamp(c.mass / (37.f * motors), .5f, 5.f);
            float climb = std::max(0.f, slopeSin(grade) * gas);
            rate = motors * (.36f + fabsf(gas) * 2.4f * (.8f + .2f * load)) +
                   2.4f * c.mass * yardGravity * climb / 800.f;
        }

        return rate + gunRate;
    }

    void balance(BatteryBank& bank, float step, vector<double>& received) {
        if (bank.cells.empty()&&bank.machines.empty()) return;
        const double interval = step > 0 ? step : dt;
        const double demand = bank.requested * interval;
        const double space = std::max(0., cellCapacity * bank.cells.size() - bank.stored);
        // Use the available sunlight first. Fuel is consumed only for delivered power.
        auto produce = [&](const vector<int>& ids, double amount) {
            return distribute(
                ids, amount,
                [&](int id) {
                    const auto& p = parts[id];
                    return p.type==Hydro?waterPower(p.p)*p.rating()*interval:p.type == Solar ? day * p.rating() * interval
                                           : std::min(p.oil * p.energyPerUnit(), p.rating() * interval);
                },
                [&](int id, double energy) {
                    auto& p = parts[id];
                    p.output = float(energy / interval);
                    p.on = energy > 0;
                    if (step > 0 && generator(p.type)) {
                        p.oil -= energy / p.energyPerUnit();
                        if (p.oil < 1.e-10) p.oil = 0.;
                    }
                });
        };
        double solar = produce(bank.panels, space + demand);
        double fuel = produce(bank.generators, space + demand - solar);
        double supplied = solar + fuel;
        // Factory equipment can use either live generation or stored charge.
        // A brownout freezes the whole connected line without partially moving goods.
        bool online=bank.stored+supplied+1e-10>=demand;
        for(int i:bank.machines){
            parts[i].on=online;
            parts[i].gridSource=!bank.cells.empty()||!bank.panels.empty()||!bank.generators.empty();
        }
        // During a zero-duration inspection rates are projected, never committed.
        double accepted = distribute(
            bank.cells, std::min(space, supplied), [&](int id) { return cellCapacity - parts[id].charge; },
            [&](int id, double energy) { received[id] = energy; });
        double bypass = std::clamp(supplied - accepted, 0., demand);
        distribute(
            bank.cells, demand - bypass, [&](int id) { return parts[id].charge + received[id]; },
            [&](int id, double energy) { parts[id].drain = energy; });
        double remaining = 0;
        for (int k : bank.cells) {
            auto& cell = parts[k];
            double input = received[k], used = cell.drain;
            if (step > 0) {
                cell.charge = std::clamp(cell.charge + input - used, 0., cellCapacity);
                if (cell.charge < 1.e-10) cell.charge = 0;
                if (cellCapacity - cell.charge < 1.e-10) cell.charge = cellCapacity;
            }
            double through = bypass / double(bank.cells.size());
            double rate = (input + through) / interval;
            cell.solarIn = supplied > 0 ? rate * solar / supplied : 0.;
            cell.fuelIn = supplied > 0 ? rate * fuel / supplied : 0.;
            cell.drain = (used + through) / interval;
            cell.on = input > used;
            remaining += cell.charge;
        }
        for (auto& [id, c] : bank.loads) {
            bool running = remaining > 0;
            parts[id].on = running;
            for (int k : c.turrets) {
                parts[k].on = running;
                parts[k].poweredBy = running ? id : -1;
            }
            for(int k:c.modules){
                auto& p=parts[k];
                p.on=running&&((p.type==TrimTank&&c.gear==DiveGear)||(p.type==ScrewPod&&(c.gear==WaterGear||c.gear==DiveGear))||
                              (p.type==VectorJet&&c.gear==SpaceGear));
            }
            if(c.spacecraft()){
                for(int k:c.jets)parts[k].on=running;
                continue;
            }
            if (!c.propulsion()) continue;
            if (c.aircraft()) {
                for (int k : c.rotors)
                    parts[k].on = running;
                for (size_t k = 0; k < c.blades.size(); ++k) {
                    auto& blade = parts[c.blades[k]];
                    blade.on = running;
                    blade.shaftMotors = running ? c.shaftCounts[k] : 0;
                }
            } else {
                if(c.train>=0)parts[c.train].on=running;
                for (int k : c.hulls)
                    parts[k].on = running;
                for (int k : c.motors)
                    parts[k].on = running;
                for (int k : c.axles)
                    parts[k].on = running;
            }
        }
    }

    void power(float step, float throttle) {
        faultsChanged=false;
        auto g = groups(), net = groups(true);
        std::map<int, BatteryBank> banks;
        for (int i = 0; i < size(); ++i) {
            auto& p = parts[i];
            if (p.type != Control||p.failed) p.on = false;
            p.poweredBy = -1;
            p.shaftMotors = 0;
            p.solarIn = p.fuelIn = p.drain = p.output = 0;
            if (!live(i) || carrying(i)||p.failed) continue;
            if(machine(p.type)){
                auto& bank=banks[net.find(i)];
                bank.machines.push_back(i);
                bank.requested+=electricLoad(p);
            }else if (p.type == Battery) {
                auto& bank = banks[net.find(i)];
                bank.cells.push_back(i);
                bank.stored += p.charge;
            } else if (generator(p.type))
                banks[net.find(i)].generators.push_back(i);
            else if (p.type == Solar||p.type==Hydro)
                banks[net.find(i)].panels.push_back(i);
        }
        for (int i = 0; i < size(); ++i)
            if (live(i) && parts[i].type == Control && (parts[i].on||i==driver)) {
                auto c = bus(i, g, net);
                // Latch the first working mode, so breaking a wire cannot
                // silently divert the same throttle to a different drive.
                if(parts[i].gear<0&&c.gear!=Neutral)parts[i].gear=c.gear;
                parts[i].activeGear=c.gear;
                parts[i].manual=c.manual;
                if(c.gear==Neutral&&parts[i].gear>0)parts[i].gear=Neutral;
                if(!parts[i].on)continue;
                auto& bank = banks[net.find(i)];
                if (!c.complete() || (c.wing>=0&&!c.spacecraft()) || bank.stored <= 0 || carrying(i)) {
                    parts[i].on = false;
                    continue;
                }
                bank.requested += requestedPower(c, i, throttle);
                bank.loads.emplace_back(i, std::move(c));
            }
        // Each cell belongs to one bank. Share the per-part scratch space
        // across all circuits rather than clearing it for each battery.
        vector<double> received(size());
        for (auto& [_, bank] : banks)
            balance(bank, step, received);
        for (auto& p : parts)
            if (p.type == Control && !p.on) p.hoverHeight = -1;
    }
    // Apply a normal impulse at one face. Compute all paths before removing any joints.
    // The shortest bond path and inward depth both attenuate transmitted shock.
    void damage(World& w, int i, float momentum, V dir, bool direct = false) {
        if (!live(i) || carrying(i) || momentum <= 10.f) return;
        auto& p = parts[i];
        V inward = dir.unit();
        vector<int> todo{i}, dist(size(), -1);
        dist[i] = 0;
        for (size_t at = 0; at < todo.size(); at++) {
            int k = todo[at];
            for (auto& e : bonds) {
                int j = e.a == k ? e.b : e.b == k ? e.a : -1;
                if (j >= 0 && dist[j] < 0) {
                    dist[j] = dist[k] + 1;
                    todo.push_back(j);
                }
            }
        }
        float shock = momentum - 10.f;
        int chassisCount = 0;
        bool vehicle=std::any_of(todo.begin(),todo.end(),[&](int k){return vehicleAnchor(parts[k].type);});
        vector<float> force(size());
        for (int k : todo) {
            auto& b = parts[k];
            chassisCount += b.type == Wheels;
            float depth = std::max(0.f, dot(b.center() - p.center(), inward));
            float loss = powf(.5f, float(dist[k])) / (1 + .29f * depth);
            force[k] = shock * loss;
            b.lastImpulse = force[k];
            b.hitFrame = w.frame;
            float armour = 1.f + .023f * b.spec().mass;
            float wear = std::min(.94f, force[k] / (98.f * armour*resilience(b))) * .91f;
            if(vehicle){
                float local=std::max(0.f,force[k]-(k==i?9.f:22.f));
                wearVehicle(w,b,local*(k==i?1.f:.18f)/(140.f*armour*resilience(b)));
            }else if(!b.failed)b.hp = std::max(.025f, b.hp - wear);
            b.stress = std::max(b.stress, sat(force[k] / 60));
        }
        if(vehicle)return;
        for (auto& e : bonds)
            if (dist[e.a] >= 0) {
                float resistance = 22 + 12.f * sqrtf(float(e.n));
                // Reinforced end locks and multi-stud mounts carry chassis impacts.
                if (e.fastener != Bond::Standard) resistance *= 4.f;
                if (coupling(parts[e.a], parts[e.b])) resistance *= 4.f;
                else if (chassisCount > 1 && (parts[e.a].type == Wheels || parts[e.b].type == Wheels) && e.n >= 2)
                    resistance *= 1.65f;
                e.hp -= std::max(force[e.a], force[e.b]) / resistance;
            }
        int lost = 0;
        std::erase_if(bonds, [&](Bond e) {
            if (e.hp > 0) return false;
            lost++;
            return true;
        });
        if (lost) {
            breaks += lost;
            p.v += inward * std::min(6.f, shock * .035f) + up * 1.25f;
            note(w, "충격으로 결합 분리  × " + std::to_string(lost), "crack");
        }
        if (direct && p.hp <= .026f && i != driver && !reservedSeats.contains(i)) {
            breakPieces(p, inward*6.f);
            isolate(i);
            uncable(i);
            p.alive = false;
            breaks++;
            note(w, "파괴 · " + string(p.spec().label), "crack");
        }
    }
    void batStrike(World& w, int i) {
        require(live(i) && !carrying(i) && grip < 0 && driver < 0, "배트로 칠 블록을 선택하세요");
        auto& p = parts[i];
        V origin = w.player.feet + up * (1.4f-stanceDrop()*.6f);
        V nearest = p.center() + p.q() * clamp(p.q().inverse() * (origin - p.center()), -p.half(), p.half());
        require((nearest - origin).len() < 4.6f, "배트가 닿도록 가까이 다가가세요");
        V dir = (flat(p.center() - origin).unit() + up * .33f).unit();
        damage(w, i, 72.f, dir, true);
        if (live(i)) p.v += dir * std::min(44.f, 72.f / p.spec().mass);
        note(w, p.alive ? "강타 · " + string(p.spec().label) : "파괴 · " + string(p.spec().label), "crack");
    }
    void repair(World& w, int i) {
        auto& p = parts[i];
        require(item()==Hammer||item()==RepairKit,"수리 망치를 선택하세요");
        p.failed=false;
        p.hp = 1;
        p.stress = 0;
        for (auto& e : bonds)
            if (e.a == i || e.b == i) {
                e.hp = 1;
                parts[e.a].stress = 0;
                parts[e.b].stress = 0;
            }
        swing = 23;
        note(w, "수리 완료 · " + string(p.spec().label), "hammer");
    }
    // Load flows downhill once per frame. Each contact shares the weight by
    // stud count, including loose weights resting on a supported slab.
    void strain(World& w) {
        auto mechanical = groups();
        vector<unsigned char> protectedRoot(size());
        for(int i=0;i<size();++i)if(live(i)&&vehicleAnchor(parts[i].type))protectedRoot[mechanical.find(i)]=1;
        vector<int> order;
        vector<float> weight(size());
        for (int i = 0; i < size(); i++)
            if (live(i)) {
                auto& p = parts[i];
                p.stress = std::max(0.f, p.stress - dt * .44f);
                p.load = 0;
                p.support = 0;
                if (!carrying(i)) {
                    weight[i] = p.spec().mass;
                    order.push_back(i);
                }
            }
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return parts[a].p.y > parts[b].p.y; });
        // Build the downward support list once, in original joint order.
        vector<vector<int>> supports(size());
        for (int k = 0; k < int(bonds.size()); ++k) {
            auto& e = bonds[k];
            e.load = 0;
            if (verticalJoint(e)) supports[e.b].push_back(k);
        }
        vector<int> fail;
        // Split vertical reactions between chassis in the same rigid frame, biased by
        // the load above each chassis and by the number of tyres still in contact.
        std::map<int, vector<int>> frames;
        for (int i : order)
            if (parts[i].type == Wheels) frames[mechanical.find(i)].push_back(i);
        for (int i : order) {
            auto& p = parts[i];
            if (p.type == Wheels) {
                auto& axles = frames[mechanical.find(i)];
                if (!axles.empty()) {
                    float total = 0, load = 0, supported = 0;
                    for (int a : axles) {
                        auto& wheel = parts[a];
                        total += weight[a];
                        wheel.support = 0;
                        for (auto pad : wheelPatches(a, mechanical))
                            if (pad.h - wheel.p.y >= -.54f) wheel.support += .25f;
                        supported += wheel.support;
                        load += weight[a] * wheel.support;
                    }
                    for (int a : axles) {
                        auto& wheel = parts[a];
                        if (supported > 0)
                            weight[a] = total * wheel.support *
                                        (.5f / supported + .5f * weight[a] / std::max(.001f, load));
                        wheel.support = weight[a];
                    }
                    axles.clear();
                }
            }
            float above = std::max(0.f, weight[i] - p.spec().mass);
            float ratio = above / p.spec().limit;
            p.load = ratio;
            if (ratio > 1){
                float wear=dt*std::min(2.f,.34f*(ratio-1)+.135f);
                if(protectedRoot[mechanical.find(i)])wearVehicle(w,p,wear*.3f);
                else p.hp-=wear;
            }
            if (p.hp <= 0) fail.push_back(i);
            if (p.type == Wheels && p.v.y <= 3) {
                auto patches = wheelPatches(i, mechanical);
                int count = 0;
                for (auto pad : patches)
                    if (pad.h - p.p.y >= -.42f) count++;
                for (auto pad : patches)
                    if (pad.id >= 0 && pad.h - p.p.y >= -.42f) weight[pad.id] += weight[i] / std::max(1, count);
                continue;
            }
            if (p.p.y < .002f) continue;
            struct Foot {
                int id, n, link;
            };
            vector<Foot> feet;
            int total = 0;
            for (int k : supports[i]) {
                auto& e = bonds[k];
                feet.push_back({e.a, e.n, k});
                total += e.n;
            }
            if (!total)
                for (int j : order) {
                    auto& b = parts[j];
                    V n;
                    if (fabsf(b.p.y + b.spec().h - p.p.y) < .012f && overlap(p, b, n) >= -.001f && n.y < -.9f) {
                        feet.push_back({j, 1, -1});
                        total++;
                    }
                }
            for (auto f : feet) {
                float share = weight[i] * f.n / float(total);
                weight[f.id] += share;
                if (f.link < 0) continue;
                auto& e = bonds[f.link];
                float span = flat(p.p - parts[f.id].p).len();
                float leverage = feet.size() == 1 ? 1 + span * .28f : 1;
                e.load = share * leverage / (f.n * 19.f);
                if (e.load > 1&&!protectedRoot[mechanical.find(e.a)]) e.hp -= dt * (e.load - .9f) * .5f;
                float risk = std::max(e.load, 1 - e.hp);
                if (risk > .68f || e.hp < .56f) {
                    p.stress = std::max(p.stress, .8f);
                    parts[f.id].stress = std::max(parts[f.id].stress, .8f);
                }
            }
        }
        std::erase_if(bonds, [&](Bond e) {
            if (e.hp > 0) return false;
            breaks++;
            parts[e.b].v += V{2, 1, 0};
            note(w, "결합부 파손 · 하중을 분산하세요", "crack");
            return true;
        });
        for (int i : fail) {
            auto& b = parts[i];
            breakPieces(b, up*2.f);
            isolate(i);
            uncable(i);
            b.alive = false;
            if (source == i) source = -1;
            if (driver == i) driver = -1;
            breaks++;
            note(w, "지지대 압괴 · " + b.id, "crack");
        }
    }
    void hit(World& w, V velocity, float mass) {
        if(schoolCreative)return;
        float speed = velocity.len();
        if (stun || speed <= 5.5f) return;
        float impact = (speed - 5.5f) * std::clamp(mass * .365f, .3f, 3.5f);
        knock = flat(velocity).unit() * std::min(38.f, impact * 1.08f);
        w.player.velocity.y = std::clamp(impact * .53f + velocity.y * .12f, 2.f, 17.f);
        w.player.grounded = false;
        float spill=armor.absorb(impact*2.4f);
        signalDamage(spill, Harm::Collision, -velocity.unit());
        shieldLoss=impact*2.4f-spill;
        health = std::max(0.f, health - spill);
        stun = 32;
        flash = 20;
        hits++;
        note(w, string(spill>0?"충돌!  체력 -":"충돌!  방어구 -") + std::to_string(int((spill>0?spill:shieldLoss) + .5f)), "crack");
        if (health <= 0) respawnAfterDefeat(w);
    }
    // Each tyre has its own contact patch, travel and load path into the blocks below it.
    struct Patch {
        float h = 0;
        int id = -1;
    };
    static V patchOffset(int kind,int k){
        float x=tyre(kind)?.28f:1.97f,z=kind==TrackUnit?1.45f:tyre(kind)?.35f:1.89f;
        return {k/2?x:-x,0,k%2?z:-z};
    }
    std::array<Patch, 4> wheelPatches(int i, Groups& group) const {
        auto& b = parts[i];
        std::array<Patch, 4> result{};
        for (int k = 0; k < 4; k++) {
            V pos=b.p+b.q()*patchOffset(b.type,k);
            result[k].h = trackHeight(pos);
            for (int j = 0; j < size(); j++)
                if (live(j) && !carrying(j) && !group.same(i, j)) {
                    auto& block = parts[j];
                    float y = block.p.y + block.spec().h;
                    if (y <= result[k].h || y - b.p.y > .81f || b.p.y - y > .75f || block.v.y > 2.f) continue;
                    V delta = block.q().inverse() * (pos - block.p), half = block.half();
                    V edge = flat(delta - clamp(delta, -half, half));
                    // A round tyre rolls onto the edge before its centre crosses it.
                    float r = std::max(0.f, edge.len() - .23f);
                    if (r > .78f) continue;
                    float support = y + sqrtf(std::max(0.f, .78f * .78f - r * r)) - .78f;
                    if (support > result[k].h) result[k] = {support, j};
                }
        }
        return result;
    }
    struct Rigid {
        int gear=-1,seat=-1;
        bool manual=false;
        int screws=0;
        bool modular=false;
        vector<int> ids;
        float mass = 0, minY = 1e5f;
        V v;
        int train = -1, axle = -1, blade = -1, hull = -1, motors = 0, controller = -1;
        int wing=-1,wings=0,jets=0;
        vector<int> axles, blades, hulls;
        V pivot;
        float roadLevel = 0, yawRate = 0;
        bool rolling = false,submersible=false;
        World* pilot=nullptr;
    };
#include "block_rail.inl"
#include "block_crew.inl"
#include "block_guard_contacts.inl"
    void turnAssembly(Rigid& r, V pivot, float steer) {
        r.yawRate = steer * rad / dt;
        auto q = Q::axis(up, steer * rad);
        for (int i : r.ids) {
            auto& b = parts[i];
            b.p = pivot + q * (b.p - pivot);
            b.yaw = std::remainder(b.yaw + steer, 360.f);
        }
    }
    float wheelImmersion(const Part& p)const{
        if(!afloat(p.p))return 0;
        return smooth((water.y-p.p.y-.025f)/.63f);
    }
    void suspension(World& w, Rigid& r, Groups& g, bool piloted, const Input& input) {
        auto& axle = parts[r.axle];
        float wet=0;
        int steerTotal=0,steerLive=0,driveTotal=0,driveLive=0;
        for(int id:r.axles){
            auto& t=parts[id];
            wet+=wheelImmersion(t);
            if(t.type==SteerTyre||t.type==TrackUnit){++steerTotal;steerLive+=!t.failed;}
            if(t.type!=SteerTyre){++driveTotal;driveLive+=!t.failed;}
        }
        wet/=float(r.axles.size());
        float steerFactor=steerTotal?float(steerLive)/steerTotal:1.f;
        float driveFactor=driveTotal?float(driveLive)/driveTotal:0.f;
        auto basis=tyre(axle.type)&&r.seat>=0?parts[r.seat].q():axle.q();
        V heading = basis * front, side = basis * right;
        float plane = 0, load = 0, driven = 0, frontOffset = 0, rearOffset = 0;
        int n = 0;

        for (int i : r.axles) {
            r.pivot += parts[i].p;
            float offset = dot(parts[i].p - axle.p, heading);
            frontOffset = std::max(frontOffset, offset);
            rearOffset = std::min(rearOffset, offset);
        }
        r.pivot = r.pivot / float(r.axles.size());
        r.roadLevel = trackHeight(r.pivot);
        float grade = gradient(r.pivot, heading);
        float camber = gradient(r.pivot, side);
        float pitch = 0, bank = 0;
        for (int i : r.axles) {
            auto& wheel = parts[i];
            auto pads = wheelPatches(i, g);
            wheel.contacts = 0;
            for (int k = 0; k < 4; k++) {
                auto patch = pads[k];
                V offset=wheel.q()*patchOffset(wheel.type,k);
                float depth = patch.h - wheel.p.y - (trackHeight(wheel.p + offset) - r.roadLevel);
                if (depth >= -.42f) {
                    plane += depth;
                    wheel.contacts++;
                    n++;
                }
                wheel.travel[k] = std::clamp(depth, -.42f, .81f);
            }
            if (wheel.on) driven += wheel.contacts * .25f;
            load += wheel.support;
            auto& t = wheel.travel;
            pitch += (t[0] + t[2] - t[1] - t[3]) / 7.56f;
            bank += (t[2] + t[3] - t[0] - t[1]) / 7.88f;
            float steerInput = !wheel.failed&&piloted ? input.side*steerFactor*(1-.72f*wet) : 0;
            wheel.steering += (steerInput - wheel.steering) * .23f;
        }
        float count = float(r.axles.size());
        float traction = n / (4.f * count);
        float mass = std::max(r.mass, load);
        float gradeTotal = grade + pitch / count;
        axle.pitch += (atanf(gradeTotal) * deg - axle.pitch) * .31f;
        axle.bank += (atanf(camber + bank / count) * deg - axle.bank) * .31f;
        r.rolling = n > 0 && r.v.y < 6;
        if (!r.rolling) {
            for (int j : r.axles) parts[j].drift = 0;
            return;
        }
        float h = plane / n;
        if (r.v.y >= -6.f) {
            r.v.y += std::clamp(240 * h - 26 * r.v.y, -w.physics.gravity, 88.f) * dt;
            if (fabsf(h) < .0002f && fabsf(r.v.y) < .01f) r.v.y = 0;
            if (h > .24f) {
                float step = h - .24f;
                for (int j : r.ids)
                    parts[j].p.y += step;
                r.pivot.y += step;
                r.minY += step;
                for (int j : r.axles)
                    for (auto& travel : parts[j].travel)
                        travel -= step;
            }
        } else
            r.v.y -= w.physics.gravity * dt;

        // Motor thrust and rolling resistance compete with downslope gravity.
        // Drag limits speed continuously, including after disconnecting a drive unit.
        float v = dot(r.v, heading);
        bool brake = piloted && input.jump;
        float drive = piloted && !brake ? input.forward : !piloted&&r.controller>=0?ownerThrottle(r.controller,axle.p,heading):0.f;
        // Water drag is independent of contact. A wheel on the lake bed is still submerged.
        float pull = thrust(mass,r.motors,std::min(1.f,(tyre(axle.type)?2.f:1.f)*driven / count));
        pull=std::min(pull,thrust(mass,r.motors,1.f)*driveFactor)*(1-.87f*wet);
        float slope = w.physics.gravity * slopeSin(gradeTotal);
        float top = sqrtf(std::max(0.f, (pull - slope - .55f) / (.025f+.32f*wet)));
        float downhill = sat(-(v < 0 ? -grade : grade) * 5.f);
        float delay = .11f + .16f * sat(mass / (72.f * count)) + .49f * downhill;
        float pressure = brake ? sat(axle.pressure + dt / delay) : std::max(0.f, axle.pressure - dt * 10);
        // Rear tyres lose lateral grip progressively under braking in a fast turn.
        // Low speeds and straight stops retain the regular brake curve.
        float driftTarget = brake ? sat((fabsf(v) - 5.f) / 6.f) * sat(fabsf(axle.steering) * 1.8f) *
                                    sat(pressure * 2.25f) * traction : 0.f;
        float drift = axle.drift + (driftTarget - axle.drift) * (driftTarget > axle.drift ? .28f : .17f);
        if (drift < .003f) drift = 0;
        float braking = std::min(34.f, 1160.f * count / mass) * traction * pressure * (1 - .39f * drift);
        float effort = drive * pull;
        if (drive < 0 && v < -10) effort *= sat((v + 13.f) / 3.f);
        v += (effort - slope) * dt;
        float coast = drive == 0 && !brake ? (piloted ? 1.4f : 2.4f) : .55f;
        float loss = (coast + (.025f+.32f*wet)*v*v + wet*fabsf(v)*.86f + braking) * dt;
        v = std::copysign(std::max(0.f, fabsf(v) - loss), v);
        // At the same steering angle a longer wheelbase traces a wider arc.
        // Side-by-side axles keep the original steering response.
        float wheelbase = (tyre(axle.type)?1.25f:3.78f) + frontOffset - rearOffset;
        float steer = -axle.steering * std::clamp(v * .3f, -1.f, 1.f) * dt * 86 * traction *
                      (3.78f / wheelbase) * (1 + .64f * drift);
        float slip = dot(r.v, side);
        // During a slide the chassis turns faster than the velocity vector. Resolve
        // momentum against the new tyre axes before dissipating lateral speed.
        V momentum = Q::axis(up, -steer * drift * rad) * V{slip, 0, -v};
        float grip = (brake ? .15f : .32f) * (1 - .92f * drift);
        turnAssembly(r, r.pivot, steer);
        if (piloted && !turretView(w)) w.yaw += steer;
        for (int j : r.axles) {
            auto& wheel = parts[j];
            if(wheel.failed)continue;
            wheel.spin = std::remainder(wheel.spin + (v+(wheel.type==TrackUnit?(dot(wheel.p-r.pivot,side)<0?1:-1)*wheel.steering*3:0)) * dt / (tyre(wheel.type)?.48f:.78f), tau);
            wheel.drift = drift;
            wheel.pressure = pressure;
            wheel.grade = grade;
            wheel.topSpeed = top;
        }
        momentum.x *= 1 - traction * grip;
        r.v = up * r.v.y + (tyre(axle.type)&&r.seat>=0?parts[r.seat].q():axle.q()) * momentum;
    }
#include "block_flight.inl"
    void liftRotor(World& w, Rigid& r, bool piloted, const Input& input) {
        auto& blade = parts[r.blade];
        float lift = 0;
        for (int i : r.blades) {
            auto& b = parts[i];
            // Extra motors spin up the same shaft faster, without duplicating the blade area.
            b.rpm = sat(b.rpm + dt * (b.on ? 1.55f * sqrtf(float(b.shaftMotors)) : -2.1f));
            b.spinRate = b.rpm * 28.f;
            b.spin = std::remainder(b.spin + b.spinRate * dt, tau);
            if (b.on) lift += b.rpm * b.rpm;
            r.pivot += b.p;
        }
        r.pivot = r.pivot / float(r.blades.size());
        // Each motor and four-pin propeller pair can support 48 mass units at full RPM.
        float margin = 48.f * lift / r.mass;
        float authority = sat(margin);
        float climb = piloted ? (input.jump     ? 15.f * sat((margin - 1.f) * .82f)
                                 : input.sprint ? -5.f
                                                : 0.f)
                              : 0.f;
        float yaw = piloted ? -input.side * 83.f * dt * authority : 0;
        // The altitude controller requests lift through the same rotor limits
        // as the pilot. An unpowered or overloaded aircraft can still descend.
        bool altitudeHold = !piloted && live(r.controller) && parts[r.controller].hoverHeight >= 0;
        if (altitudeHold) {
            const auto& seat = parts[r.controller];
            climb = std::clamp(1.4f * (seat.hoverHeight - seat.p.y), -5.f, 5.f);
        }
        float drive = piloted ? input.forward : 0;
        float gravity = w.physics.gravity;
        float accel = std::clamp(gravity + 3.7f * (climb - r.v.y), 0.f, gravity * margin);
        r.v.y += dt * (accel - gravity);
        if (r.minY > 67) r.v.y = std::min(r.v.y, 0.f);
        if (r.minY > road(r.pivot) + .07f) {
            turnAssembly(r, r.pivot, yaw);
            if (piloted && !turretView(w)) w.yaw += yaw;
            auto heading = piloted ? parts[fight?w.yard->driver:driver].q() * front : blade.q() * front;
            r.v += (heading * (drive * 19.f) - flat(r.v)) * ((altitudeHold ? 3.8f : 1.35f) * dt * authority);
        }
        blade.pitch += (-10.f * drive * authority - blade.pitch) * .09f;
        blade.bank += (yaw * 7.f - blade.bank) * .12f;
    }
    // Both clients use the same sign, thresholds and warnings, including after a dismount.
#include "block_submarine.inl"
    void driveInstruments(J& s, int axle, int hull, int blade) const {
        s["driveMode"] = "";
        s["driveStatus"] = "";
        s["driveExtra"] = "";
        s["driveLoad"] = 0;
        s["driveAccent"] = 0;
        if(s.yes("submarine")&&live(hull)){subInstruments(s,hull);return;}
        if(passenger()){
            s["driveMode"]="chair";s["driveStatus"]="동승 의자";
            s["driveExtra"]="E  내리기";s["driveLoad"]=sat(s.num("speed")/30.f);
            return;
        }
        if (!live(driver) || s.yes("jetFlight") || s.yes("gunStation")) return;
        bool air = s.yes("aircraft"), wet = s.yes("afloat");
        bool boat = !air && live(hull) && (wet || !live(axle));
        if (!air && !boat && !live(axle)) return;
        const auto& frame = parts[air ? driver : boat ? hull : axle];
        const float speed = s.num("speed"), climb = frame.v.y;
        const bool back = dot(frame.v, frame.q() * front) < -.32f;
        const bool braking = !air && s.num("brakePressure") > .045;
        const bool sliding = s.yes("drifting") && s.integer("groundedWheels") && speed > 1.2f;
        const bool powered = s.yes("running");
        auto whole = [](float n){ return std::to_string(int(roundf(n))); };
        string status, extra;
        int accent = 0;
        float load = speed / (boat ? 22.f : std::max(10.f, frame.topSpeed));
        if (air) {
            float height = s.num("altitude");
            float clearance = height - road(frame.p);
            load = live(blade) ? parts[blade].rpm : 0.f;
            extra = "고도 " + whole(height) + " m";
            if (powered && s.num("liftCapacity") <= s.num("vehicleMass")) {
                status = "양력 부족";
                accent = 2;
            } else if (powered && load < .97f && fabsf(climb) < .3f) status = "회전 준비";
            else if (height >= 67.f && fabsf(climb) < .3f) status = "한계 고도";
            else if (climb > .3f) status = "상승";
            else if (climb < -.3f) status = "하강";
            else status = clearance <= .1f ? "착륙" : speed > .5f ? "비행" : "제자리 비행";
        } else {
            if (boat) extra = "흘수 " + whole(s.num("draft") * 100.f) + " cm";
            else if (sliding) extra = "미끄럼 " + whole(fabsf(s.num("sideSlip")) * 3.6f) + " km/h";
            else if (braking) extra = "제동력 " + whole(s.num("brakePressure") * 100.f) + "%";
            else extra = "경사 " + whole(s.num("roadGrade") * 100.f) + "%";
            if (braking) load = s.num("brakePressure");
            if (boat && !wet) { status = "물 밖"; accent = 2; }
            else if (boat && s.num("vehicleMass") > s.num("buoyancy")) { status = "과적"; accent = 2; }
            else if (!boat && !s.integer("groundedWheels")) status = "공중";
            else if (sliding) { status = "드리프트"; accent = 1; }
            else if (braking) { status = "제동"; accent = 2; }
            else if (back) { status = "후진"; accent = 1; }
            else status = speed < .32f ? "정지" : boat ? "항해" : "주행";
        }
        if (!powered && !braking && !sliding) {
            status = s.yes("circuit") ? "시동 꺼짐" : "전원 확인";
            accent = speed > 1.f || (air && climb < -.3f) ? 2 : 3;
        }
        if(boat&&wet&&!powered&&!braking){
            auto group=groups();
            for(int i=0;i<size();++i)if(live(i)&&parts[i].type==Mast&&group.same(hull,i)){
                status=speed>.33f?"돛 항해":"돛 준비";accent=0;break;
            }
        }
        s["driveMode"] = air ? "air" : boat ? "water" : "road";
        s["driveStatus"] = status;
        s["driveExtra"] = extra;
        s["driveLoad"] = sat(load);
        s["driveAccent"] = accent;
    }
    void navigateBoat(World& w, Rigid& r, bool piloted, const Input& input) {
        auto& hull = parts[r.hull];
        V forward = (hull.type==FloatPod&&r.seat>=0?parts[r.seat]:hull).q() * front;
        float v = dot(r.v, forward), steer = piloted ? input.side : 0;
        float lift = 0, wave = 0, powered = 0, wet = 0;
        for (int i : r.hulls) {
            auto& b = parts[i];
            r.pivot += b.p;
            float ripple =
                .045f * sinf(.08f * w.frame + .39f * b.p.x) + .026f * cosf(.05f * w.frame + .39f * b.p.z);
            float draft = std::clamp(water.y + ripple - b.p.y, 0.f, 1.25f);
            lift += std::max(0.f, 45.f * draft - 6.f * r.v.y);
            wet += sat(draft * 4);
            wave += ripple;
            if (b.on&&(b.type!=FloatPod||r.screws)) powered += sat(draft * 4);
            if(b.type==FloatPod)r.modular=true;
        }
        float count = float(r.hulls.size());
        r.pivot = r.pivot / count;
        wet /= count;
        wave /= count;
        r.v.y += w.physics.gravity * (lift / r.mass - 1) * dt;
        auto& rower=fight?*w.yard:*this;
        bool paddle=hull.type==Rowboat&&r.hull==rower.rowing&&rower.hasPaddle();
        if(paddle){steer=input.side;powered=.4f*wet;}
        int sails=0;
        for(int j:r.ids)if(parts[j].type==Mast&&!parts[j].failed)++sails;
        bool autopilot=sails&&!piloted&&commanded(r);
        if(autopilot){
            V radial=flat(r.pivot-pirateBay());
            float radius=radial.len();
            float desired=atan2f(-radial.z,radial.x)/rad+std::clamp((radius-12.f)*6.8f,-67.f,67.f);
            float correction=std::remainder(desired-hull.yaw,360.f);
            steer=std::clamp(-.32f-correction*.061f,-1.f,1.f);
        }
        // The same stop control as a wheeled chassis. Cut throttle first, then
        // ramp up water drag and reverse thrust without crossing through zero.
        const bool stop = piloted && input.jump;
        const float pressure = stop ? sat(hull.pressure + dt * 6.f) : 0.f;
        float drive = !stop && (piloted||paddle) && powered > 0 ? input.forward : 0;
        if(r.modular)powered=std::min(powered,float(r.screws)*wet);
        if(r.manual&&piloted)for(int j:r.ids)if(parts[j].type==Oar&&!parts[j].failed){powered=.46f*wet;drive=stop?0:input.forward;break;}
        float thrustUnits = powered + (powered > 0 ? r.motors * wet : 0.f);
        if(sails&&powered<=0&&!stop&&(piloted||autopilot)){
            drive=autopilot?.85f:input.forward;
            thrustUnits=std::min(.39f*count,1.55f*sails)*wet;
        }
        float massRatio = std::clamp(r.mass / (22.5f * count), .65f, 3.f);
        float resistance = .47f / sqrtf(massRatio) + .038f * fabsf(v) + .035f * (count - 1);
        if (!voyage.active&&r.minY < .015f && r.mass > count * 45.f * water.y) resistance += 4.f;
        v += dt * (drive * 414.f * thrustUnits / r.mass - v * resistance * wet);
        if (stop) {
            float decel = 4.f * wet + std::min(22.f, 355.f * thrustUnits / r.mass);
            v = std::copysign(std::max(0.f, fabsf(v) - dt * pressure * decel), v);
        }
        float yaw = -steer * std::clamp(v * .45f, -1.f, 1.f) * dt * 65.f * wet;
        turnAssembly(r, r.pivot, yaw);
        if ((piloted||paddle) && !turretView(w)) w.yaw += yaw;
        for (int i : r.hulls) {
            auto& b = parts[i];
            b.steering += (steer - b.steering) * .18f;
            b.pressure = pressure;
            float reverse = pressure * std::clamp(v * .4f, -1.f, 1.f);
            b.spinRate = b.on ? (drive - reverse) * 37 : 0;
            b.spin = std::remainder(b.spin + b.spinRate * dt, tau);
        }
        hull.pitch += (drive * 4.4f + wave * 22 - hull.pitch) * .12f;
        hull.bank += (-yaw * 7.5f + wave * 9 - hull.bank) * .11f;
        auto basis=(hull.type==FloatPod&&r.seat>=0?parts[r.seat]:hull).q();
        V side = basis * right;
        r.v = basis * front * v + up * r.v.y + side * (dot(side, r.v) * (1 - (.09f + .14f * pressure) * wet));
    }
    // Candidate pairs are local to a substep. Keep the original root and
    // part order when resolving them so stacked blocks settle consistently.
    template<class Visit>
    void visitContacts(std::map<int,Rigid>& objects, Visit visit) const {
        if (objects.size() < 2) return;
        if (size() < 192) {
            for (auto it = objects.begin(); it != objects.end(); ++it)
                for (auto jt = std::next(it); jt != objects.end(); ++jt)
                    for (int i : it->second.ids)
                        for (int j : jt->second.ids)
                            visit(it->first, jt->first, i, j, it->second, jt->second);
            return;
        }
        struct Bounds { V lo, hi; int root, id; };
        vector<Bounds> boxes;
        boxes.reserve(size());
        float x0=1e6f, x1=-1e6f, z0=x0, z1=x1;
        for (auto& [root,r] : objects)
            for (int id : r.ids) {
                const auto& b = parts[id];
                V center = b.center(), h = b.half();
                Q q = b.q();
                // Leave a small margin for contact corrections earlier in this step.
                V radius = absv(q*right)*h.x + up*h.y + absv(q*front)*h.z + one*.08f;
                boxes.push_back({center-radius,center+radius,root,id});
                x0=std::min(x0,center.x); x1=std::max(x1,center.x);
                z0=std::min(z0,center.z); z1=std::max(z1,center.z);
            }
        int axis = x1-x0 >= z1-z0 ? 0 : 2, other = 2-axis;
        std::sort(boxes.begin(), boxes.end(), [axis](const Bounds& a,const Bounds& b) {
            return a.lo[axis] < b.lo[axis];
        });
        vector<std::array<int,4>> pairs;
        for (auto it=boxes.begin(); it!=boxes.end(); ++it) {
            const auto& a=*it;
            for (auto jt=std::next(it); jt!=boxes.end() && jt->lo[axis]<=a.hi[axis]; ++jt) {
                const auto& b=*jt;
                if (a.root==b.root || b.lo.y>a.hi.y || a.lo.y>b.hi.y ||
                    b.lo[other]>a.hi[other] || a.lo[other]>b.hi[other]) continue;
                if (a.root<b.root) pairs.push_back({a.root,b.root,a.id,b.id});
                else pairs.push_back({b.root,a.root,b.id,a.id});
            }
        }
        std::sort(pairs.begin(),pairs.end());
        for (auto [a,b,i,j] : pairs) visit(a,b,i,j,objects.at(a),objects.at(b));
    }
    void integrate(World& w, const Input& input) {
        auto group = groups();
        deckStations(group);

        const auto adjoining = neighbours();
        std::map<int, Rigid> objects;
        float fastest = 1;
        for (int i = 0; i < size(); i++)
            if (live(i) && !carrying(i)) {
                auto& p = parts[i];
                if (p.tumble && (p.p.y > road(p.p) + .05f || p.v.y > 1))
                    --p.tumble;
                else
                    p.tumble = 0;
                p.spinRate = 0;
                auto& r = objects[group.find(i)];
                float m = p.spec().mass;
                r.ids.push_back(i);
                if(p.type==Control&&(r.seat<0||i==driver||(r.seat!=driver&&p.on)))r.seat=i;
                if (p.type == Control && p.on) r.controller = i;
                if(p.type==ScrewPod&&p.on&&afloat(p.p)&&p.p.y<water.y+.05f)++r.screws;
                r.mass += m;
                r.minY = std::min(r.minY, p.p.y);
                r.v += p.v * m;
                if (p.type == Wheels||tyre(p.type)) {
                    if (r.axle < 0 || (!parts[r.axle].on && p.on)) r.axle = i;
                    r.axles.push_back(i);
                }
                if(p.failed)continue;
                if(railDrive(p.type)&&(r.train<0||p.on))r.train=i;
                if(spaceCore(p.type)){if(r.wing<0)r.wing=i;++r.wings;}
                if(p.type==Jet&&p.on)++r.jets;
                if (p.type == Motor && p.on) r.motors++;
                if (p.type == Propeller && (p.on || p.rpm > 0)) {
                    if (r.blade < 0 || (!parts[r.blade].on && p.on)) r.blade = i;
                    r.blades.push_back(i);
                }
                if ((poweredHull(p.type)||p.type==Rowboat||p.type==FloatPod) && afloat(p.p) && p.p.y < water.y + .055f) {
                    if (r.hull < 0 || (p.type==Submarine&&!r.submersible) ||
                        (!parts[r.hull].on&&p.on&&(!r.submersible||p.type==Submarine)))r.hull=i;
                    r.submersible|=p.type==Submarine;
                    r.hulls.push_back(i);
                }
            }
        for (auto& [root, r] : objects) {
            r.v = r.v / r.mass;
            if(r.seat>=0||r.wing>=0||r.hull>=0||r.axle>=0||r.blade>=0||r.train>=0)r.pilot=pilotOf(root,group,w);
            World& helm=r.pilot?*r.pilot:w;
            bool piloted=r.pilot&&(fight?helm.yard->driver:driver)>=0;
            const auto& order=(&helm==&w)?input:helm.yard->driveOrder;
            float oldYaw=helm.yaw,oldPitch=helm.pitch;
            if(live(r.seat)){
                auto& seat=parts[r.seat];
                r.gear=seat.activeGear;
                r.manual=seat.manual;
                if(r.gear!=SpaceGear&&!(r.wing>=0&&parts[r.wing].orbit)){
                    r.wing=-1;r.wings=0;
                    if(r.gear==AirGear)for(int id:r.ids)if(parts[id].type==Airfoil&&!parts[id].failed){
                        if(r.wing<0)r.wing=id;
                        ++r.wings;
                    }
                }
                if(r.gear!=RotorGear){r.blade=-1;r.blades.clear();}
                if(r.gear!=RailGear)r.train=-1;
                r.submersible=r.gear==DiveGear&&r.hull>=0;
                if(r.gear==RoadGear&&r.axle>=0&&parts[r.axle].p.y<=trackHeight(parts[r.axle].p)+.35f){
                    r.hull=-1;r.hulls.clear();
                }
                if(r.gear!=RoadGear&&r.hull<0)r.motors=0;
                if(r.gear==RailGear||r.wing>=0||r.blade>=0){r.hull=-1;r.hulls.clear();r.submersible=false;}
            }
            r.submersible=r.submersible&&r.wing<0&&r.blade<0;
            // Accumulating independent positions on a turning fleet shears
            // shared hull seams. Preserve local coordinates for multi-hulls too.
            int basis=r.wing>=0?r.wing:r.hulls.size()>1?r.hull:r.train;
            if(basis>=0){
                const auto& origin=parts[basis];
                for(int id:r.ids){
                    auto& b=parts[id];
                    V local=origin.q().inverse()*(b.p-origin.p);
                    if(b.frameAnchor!=basis||(local-b.frameOffset).sq()>.0004f){
                        b.frameAnchor=basis;b.frameOffset=local;
                        b.yawOffset=std::remainder(b.yaw-origin.yaw,360.f);
                    }
                }
            }
            const Input idle{};
            const bool selected=r.gear!=Neutral;
            const auto& command=selected?order:idle;
            for(int j:r.ids){
                auto& p=parts[j];
                if(p.failed)continue;
                if(p.type==Fin||p.type==Elevon||p.type==Oar){
                    float inputValue=p.type==Elevon?float(command.jump)-float(command.sprint):command.side;
                    p.steering+=((piloted?inputValue:0)-p.steering)*.19f;
                }
                if(p.type==ScrewPod||p.type==TailFan){
                    bool running=p.type==ScrewPod?p.on:r.blade>=0&&parts[r.blade].on;
                    p.spinRate+=((running?(p.type==TailFan?44.f:command.forward*33.f):0)-p.spinRate)*.11f;
                    p.spin=std::remainder(p.spin+p.spinRate*dt,tau);
                }
            }
            if(r.wing>=0)flyJet(helm,r,piloted&&selected,command);
            else if(r.submersible)navigateSub(helm,r,piloted,order);
            else if (r.hull >= 0 && r.blade < 0)
                navigateBoat(helm, r, piloted&&(r.gear<0||r.gear==WaterGear||r.gear==DiveGear), r.gear<0?order:command);
            else if (r.blade >= 0) {
                liftRotor(helm, r, piloted, order);
                if (piloted) rotorWash(w, parts[r.blade]);
                for (int j : r.ids)
                    if (parts[j].type == Skids) {
                        parts[j].spin = parts[r.blade].spin * 2;
                        parts[j].spinRate = parts[r.blade].spinRate * 2;
                    }
            } else {
                if (r.train >= 0) driveTrain(helm,r,group,piloted,order);
                else if (r.axle >= 0) suspension(helm, r, group, piloted&&(r.gear<0||r.gear==RoadGear),r.gear<0||r.gear==RoadGear?order:idle);
                if (!r.rolling) {
                    // A loose assembly has no axle pivot. Check the actual
                    // contact under a low part, including elevated or dug-out
                    // ground, so derailed vehicles and broken parts coast to rest.
                    if (r.v.y<=0 && flat(r.v).sq()>0 && std::any_of(r.ids.begin(),r.ids.end(),[&](int id){
                        auto foot=parts[id].p;
                        return foot.y<=r.minY+.002f && foot.y<=road(foot+up*.16f)+.002f;
                    })) {
                        float f = std::max(0.f, 1 - 12.f * dt / std::max(.01f, flat(r.v).len()));
                        r.v.x *= f;
                        r.v.z *= f;
                    }
                    r.v.y = std::max(-70.f, r.v.y - w.physics.gravity * dt);
                }
            }
            if(live(pushing)&&group.same(root,pushing)){
                V d=Q::axis(up,w.yaw*rad)*V{input.side,0,-input.forward};
                if(d.sq()>1)d=d.unit();
                float speed=std::clamp(115.f/r.mass,1.1f,3.1f);
                V shove=d*speed;
                r.v.x=shove.x;r.v.z=shove.z;
            }
            if(fight&&r.pilot){
                followTurn(helm,oldYaw,oldPitch);
                if(r.yawRate!=0)for(auto* guest:fight->actors){
                    auto& rider=*guest->yard;
                    if(!live(rider.driver)||parts[rider.driver].type!=Chair||!group.same(root,rider.driver))continue;
                    float turn=r.yawRate*dt/rad;
                    guest->yaw=std::remainder(guest->yaw+turn,360.f);
                    rider.helmYaw=std::remainder(rider.helmYaw+turn,360.f);
                }
            }
            int mount = r.wing>=0?r.wing:r.blade >= 0 ? r.blade : r.hull >= 0 ? r.hull : r.train >= 0 ? r.train : r.axle;
            // The pilot defines forward in flight. Cars and boats use the
            // driving axle or hull, even if the seat faces a different way.
            int heading = r.wing>=0?r.wing:r.blade >= 0 && r.controller >= 0 ? r.controller : mount;
            for (int i : r.ids) {
                auto& p = parts[i];
                p.frameYaw = heading >= 0 ? parts[heading].yaw : p.yaw;
                p.pitch = mount >= 0 ? parts[mount].pitch : 0;
                p.bank = mount >= 0 ? parts[mount].bank : 0;
                p.pivot = mount >= 0 ? r.pivot - p.p : V{};
            }
            if(r.wing<0||!parts[r.wing].orbit)fastest = std::max(fastest, r.v.len());
        }
        for (auto [id, p] : nativeStart)
            fastest = std::max(fastest, (w.physics.bodies[id].center - p).len() / dt);
        int sub = std::clamp(int(ceilf(fastest * dt / .15f)), 1, 64);
        auto shift = [&](Rigid& r, V d) {
            r.pivot += d;
            for (int i : r.ids)
                parts[i].p += d;
        };
        struct Shock {
            float momentum = 0;
            V dir;
            int part = -1;
        };
        std::map<std::pair<int, int>, Shock> peaks;
        // Equal and opposite normal impulse, once per pair of rigid assemblies per tick.
        auto remember = [&](int i, int other, float impulse, V n, float closing = 12.f) {
            int root = group.find(i);
            // A shield knocked against a parked can is not a throw. Require
            // the can's own incoming motion before the contact solver rebounds it.
            if (parts[i].type == Fuel && objects.at(root).ids.size() == 1 &&
                closing >= 3.f && (other == -1 || dot(parts[i].v, n) <= -2.5f))
                ignite(i, 1);
            auto& peak = peaks[{root, other}];
            // Keep the full physical impulse on both bodies. The bumper absorbs
            // part of a low-speed contact before damage reaches the frame.
            if (parts[i].type == Wheels && objects.at(root).axles.size() > 1 && fabsf(n.y) < .2f) {
                float severity = sat((closing - 2.2f) / 8.f);
                impulse *= .12f + .88f * severity * severity;
            }
            if (impulse <= 10.f || impulse <= peak.momentum) return;
            auto& r = objects.at(root);
            if ((parts[i].type == Wheels||tyre(parts[i].type)) && fabsf(n.y) < .2f) {
                auto& p = parts[i];
                V direction = p.q().inverse() * (-n);
                float best = 0;
                for (int j : r.ids)
                    if (j != i) {
                        auto& b = parts[j];
                        float along = dot(b.center() - p.center(), -n);
                        float depth = dot(absv(direction), p.half());
                        float edge = along + dot(absv(b.q().inverse() * (-n)), b.half());
                        if (edge >= depth - .05f && along > best && b.p.y - p.p.y < 1.6f) {
                            best = along;
                            i = j;
                        }
                    }
            }
            peak = {impulse, n, i};
        };
        auto lowStep = [&](const Rigid& r, int i, int j) {
            if ((parts[i].type != Wheels&&!tyre(parts[i].type)) || !r.rolling) return false;
            auto& floor = parts[j];
            if(ramp(floor.type))return true;
            float rise = floor.p.y + floor.spec().h - parts[i].p.y;
            if (rise > .81f || floor.p.y > parts[i].p.y + .32f || fabsf(floor.v.y) > 3) return false;
            // A stack taller than the axle's climb limit is a wall.
            for (auto& e : bonds)
                if (e.a == j && parts[e.b].p.y + parts[e.b].spec().h > parts[i].p.y + .81f) {
                    V n;
                    if (overlap(parts[i], parts[e.b], n) > 0) return false;
                }
            return true;
        };
        for (int step = 0; step < sub; step++) {
            for (auto& [root, r] : objects) {
                if(r.wing>=0&&parts[r.wing].orbit)continue;
                if(r.submersible&&voyage.active){
                    for(int axis:{1,0,2}){
                        V motion{};
                        motion[axis]=r.v[axis]*(dt/sub);
                        if(motion[axis]==0)continue;
                        shift(r,motion);
                        if(!subBlocked(r))continue;
                        shift(r,-motion);
                        float speed=fabsf(r.v[axis]);
                        if(speed>6.f)remember(r.hull,-23-axis,(speed-5.f)*r.mass*.45f,-motion.unit(),speed);
                        r.v[axis]=0;
                    }
                }else shift(r, r.v * (dt / sub));
                if (r.rolling && r.train<0 && hill.y > 0) {
                    float next = trackHeight(r.pivot);
                    shift(r, up * (next - r.roadLevel));
                    r.roadLevel = next;
                }
                if(voyage.active)for (int boat : r.hulls)
                    for (int axis : {0, 2}) {
                        float dist = parts[boat].p[axis] - water[axis],
                              edge = fabsf(dist) - waterHalf[axis] + 2.6f;
                        if (edge > 0) {
                            V n{};
                            n[axis] = dist > 0 ? -1.f : 1.f;
                            shift(r, n * edge);
                            if (dot(n, r.v) < 0) {
                                if (fabsf(r.v[axis]) > 4)
                                    remember(boat, -12 - axis, fabsf(r.v[axis]) * r.mass, n);
                                r.v[axis] *= -.23f;
                            }
                        }
                    }
                for (int i : r.ids) {
                    auto& b = parts[i];
                    float ground = r.rolling ? r.roadLevel : road(b.p+up*.16f);
                    if(voyage.active&&b.type==Hydro&&b.p.y>-.65f&&afloat(b.p))
                        ground=std::max(ground,water.y-.13f);
                    if(!r.submersible&&terrainEnabled()&&r.v.sq()>32&&b.type!=Fuel&&flat(r.v).sq()>24){
                        V dir=flat(r.v).unit();
                        Cell c=Voyage::gridAt(b.center()+dir*std::max(b.half().x,b.half().z));
                        if(voxelSolid(b.center()+dir*std::max(b.half().x,b.half().z))){
                            mineCell(w,c,std::min(1.3f,r.v.len()*r.mass*.012f),r.v*.4f);
                            remember(i,-17,r.v.len()*r.mass,-dir);
                            r.v*=.28f;
                        }
                    }
                    if (b.p.y < ground) {
                        if(terrainEnabled()&&(voyage.active||ground>.05f)&&r.v.y<-10.f&&b.type!=Fuel)
                            mineCell(w,Voyage::gridAt(V{b.p.x,ground-.06f,b.p.z}),std::min(1.1f,-r.v.y*r.mass*.009f),r.v*.25f);
                        // A crown and trunk settle as one object after a single
                        // two-unit cut. Higher drops can still break joints.
                        bool timber=treePart(b.type)&&std::all_of(r.ids.begin(),r.ids.end(),
                            [&](int k){return treePart(parts[k].type);});
                        if (r.v.y < (timber?-11.f:-5.5f) || (b.type == Fuel && r.v.y <= -3.f))
                            remember(i, -1, -r.v.y * r.mass, up, -r.v.y);
                        shift(r, up * (ground - b.p.y));
                        r.v.y = r.v.y < -6 ? -r.v.y * .11f : std::max(0.f, r.v.y);
                    }
                    for (int k : {0, 2}) {
                        float side = b.p[k] < 0 ? -1.f : 1.f;
                        float edge = fabsf(b.p[k]) - (r.wing>=0?500000.f:extent);
                        if (edge > 0) {
                            V n{};
                            n[k] = -side;
                            shift(r, n * edge);
                            if (r.v[k] * side > 3.f)
                                remember(i, -2 - k, r.v[k] * side * r.mass, n, r.v[k] * side);
                            if (r.v[k] * side > 0) r.v[k] *= -.18f;
                        }
                    }
                    if (nearFort(b.p)) {
                        for (auto& m : fort) {
                            V push = wallPush(m, b);
                            if (push.sq() <= 1e-8f) continue;
                            shift(r, push);
                            V n = push.unit();
                            float speed = -dot(r.v, n);
                            if (speed > 4 || (b.type == Fuel && speed >= 3)) remember(i, -8, speed * r.mass, n, speed);
                            if (speed > 0) r.v += n * (speed * 1.1f);
                        }
                    }
                    if (!guards.empty()||!townsfolk.empty()||!wildlife.empty()) contactGuards(w, r, i, root + 1, group, step, sub, adjoining[i]);
                    if(fight&&r.v.sq()>5.5f*5.5f){
                        for(auto* other:fight->actors)if(r.v.sq()>5.5f*5.5f&&strikePedestrian(*other,r.pilot,b,r.v,r.mass,i,group)){
                            // Recoil is limited by the mass of the pedestrian.
                            // A long train of linked cars should not snap every joint.
                            float recoil=std::min(.32f,2.15f/r.mass);
                            remember(i,-7,r.v.len()*r.mass*recoil,-r.v.unit());
                            r.v*=1-recoil;
                        }
                    }else if (!fight && driver < 0 && !stun && r.v.len() > 5.5f &&
                        !(live(standingBlock) && group.same(standingBlock, i))) {
                        auto& h = w.player;
                        V v = b.q().inverse() * (h.feet - b.center()), e = b.half();
                        // A walking or descending capsule may meet a rocking
                        // deck just before the character sweep resolves it.
                        bool landingOnDeck = v.y >= e.y - .16f && h.velocity.y <= 0 &&
                                       r.v.y >= 0 && r.v.y < 5.5f &&
                                       fabsf(v.x) <= e.x && fabsf(v.z) <= e.z;
                        if (!landingOnDeck && v.y < e.y && v.y + h.height > -e.y &&
                            flat(v - clamp(v, -e, e)).sq() <= h.radius * h.radius) {
                            hit(w, r.v, r.mass);
                            remember(i, -7, r.v.len() * r.mass * .32f, -r.v.unit());
                            r.v *= .68f;
                        }
                    }
                }
            }
            // Sweep each dynamic prop over the same substeps as the moving assemblies.
            for (auto& [id, start] : nativeStart) {
                auto& body = w.physics.bodies[id];
                float fraction = (step + 1.f) / sub;
                V center = mix(start, body.center, fraction);
                if (body.invMass > 0 && (!guards.empty()||!townsfolk.empty()||!wildlife.empty())) {
                    V recoil=guardContact(w,{center,body.half,body.q},body.velocity,body.spin,
                                          1/body.invMass,-1-id,body.shape==Shape::sphere);
                    body.velocity -= recoil;
                    start += recoil * (fraction * dt);
                    body.center -= recoil * ((1-fraction) * dt);
                }
                for (auto& [root, r] : objects)
                    for (int i : r.ids) {
                        auto& p = parts[i];
                        V local = p.q().inverse() * (center - p.center());
                        V half = p.half();
                        V n;
                        float overlapDepth;
                        if (body.shape == Shape::sphere) {
                            V delta = local - clamp(local, -half, half);
                            overlapDepth = body.half.x - delta.len();
                            n = p.q() * delta.unit();
                        } else {
                            // Project a rotating prop's half-extents onto the block's axes.
                            auto q = body.q.inverse() * p.q();
                            V h = half + V{dot(absv(q * right), body.half), dot(absv(q * up), body.half),
                                           dot(absv(q * front), body.half)};
                            V depth = h - absv(local);
                            int k = depth.x < depth.y ? 0 : 1;
                            if (depth.z < depth[k]) k = 2;
                            overlapDepth = depth[k];
                            V axis;
                            axis[k] = local[k] < 0 ? -1.f : 1.f;
                            n = p.q() * axis;
                        }
                        if (overlapDepth <= .0001f || n.sq() < .5f) continue;
                        float inv = r.minY < .002f && n.y > .9f ? 0 : 1 / r.mass;
                        float den = inv + body.invMass;
                        float speed = dot(r.v - body.velocity, n);
                        V fix = n * (overlapDepth * body.invMass / den);
                        shift(r, -n * (overlapDepth * inv / den));
                        if (speed > 0) {
                            float impulse = speed * (speed > 4 ? 1.12f : 1.f) / den;
                            r.v -= n * (impulse * inv);
                            V kick = n * (impulse * body.invMass);
                            body.velocity += kick;
                            // Rebase the segment at this hit so later substeps follow the reflected path.
                            start -= kick * (fraction * dt);
                            body.center += kick * ((1 - fraction) * dt);
                            if (speed > 2.2f) {
                                remember(i, -100 - id, impulse, -n, speed);
                                wearBody(body, impulse);
                            }
                        }
                        start += fix;
                        body.center += fix;
                        center += fix;
                    }
            }
            visitContacts(objects, [&](int firstRoot, int secondRoot, int i, int j, Rigid& a, Rigid& b) {
                V n;
                float dep = overlap(parts[i], parts[j], n);
                if (dep <= .0001f) return;
                if((a.rolling&&a.train<0&&ramp(parts[j].type))||(b.rolling&&b.train<0&&ramp(parts[i].type)))return;
                if (lowStep(a, i, j) || lowStep(b, j, i)) return;
                float ia = 1 / a.mass, ib = 1 / b.mass;
                if (n.y > .9f && a.minY <= .002f) ia = 0;
                if (n.y < -.9f && b.minY <= .002f) ib = 0;
                float denom = ia + ib;
                if (denom <= 0) return;
                shift(a, -n * (dep * ia / denom));
                shift(b, n * (dep * ib / denom));
                float rel = dot(a.v - b.v, n);
                if (rel > 0) {
                    float impulse = rel * (rel > 4 ? 1.16f : 1.f) / denom;
                    a.v -= n * (impulse * ia);
                    b.v += n * (impulse * ib);
                    // Coulomb friction for loose blocks resting on other assemblies.
                    V slip = a.v - b.v;
                    slip -= n * dot(slip, n);
                    V shear = slip.unit() * std::min(impulse * .63f, slip.len() / denom);
                    a.v -= shear * ia;
                    b.v += shear * ib;
                    if (rel > 2.2f) {
                        remember(i, secondRoot, impulse, -n, rel);
                        remember(j, firstRoot, impulse, n, rel);
                    }
                }
            });
        }
        for (auto& [_, r] : objects)
            for (int i : r.ids){
                auto& b=parts[i];
                b.v=r.v;
                int basis=r.wing>=0?r.wing:r.hulls.size()>1?r.hull:r.train;
                if(basis<0){b.frameAnchor=-1;continue;}
                const auto& origin=parts[basis];
                b.p=origin.p+origin.q()*b.frameOffset;
                b.yaw=std::remainder(origin.yaw+b.yawOffset,360.f);
            }
        for (auto& [pair, peak] : peaks)
            if(live(peak.part)){
                damage(w,peak.part,peak.momentum,peak.dir);
                if(live(peak.part)&&!parts[peak.part].failed&&parts[peak.part].hp<=.026f&&parts[peak.part].type!=Fuel&&peak.momentum>36)
                    wearPart(w,peak.part,.25f,peak.dir*6);
            }
    }
    void choose(int index) {
        require(index >= 0 && index < 5 && index != 3, "도구 번호를 확인하세요");
        equipped=-1;
        if (index != 4) zoom = 0;
        joinAnchor.clear();
        if (slot != index) swing = batFrames = 0;
        slot = index;
        wiring = false;
        dismantle = false;
        source = -1;
    }
    void selectPart(int kind) {
        choose(0);
        if (selection != kind) {
            tint = -1;
            turn = 0;
            below = false;
        }
        selection = kind;
    }
    void hammerMode(bool on) {
        if (on) {
            choose(0);
            if (live(grip)) originalPaint = parts[grip].paint;
        }
        below = under = false;
        building = on;
        aimThrow = false;
        trajectory.clear();
    }
    // Grip the near edge of the assembly. This pose follows the hands, never the aiming ray.
    void holdPose(const World& w) {
        auto yaw = Q::axis(up, w.yaw * rad);
        float angle = w.yaw + turn;
        auto rotate = Q::axis(up, (angle - parts[grip].yaw) * rad);
        float bottom = 1e6f, nearEdge = -1e6f, left = 1e6f, rightEdge = -1e6f;
        for (int i : held) {
            auto& p = parts[i];
            V d = yaw.inverse() * (rotate * (p.p - parts[grip].p));
            auto q = (yaw.inverse() * rotate * p.q()).inverse();
            float dx = dot(absv(q * right), p.half()), dz = dot(absv(q * front), p.half());
            left = std::min(left, d.x - dx);
            rightEdge = std::max(rightEdge, d.x + dx);
            nearEdge = std::max(nearEdge, d.z + dz);
            bottom = std::min(bottom, d.y);
        }
        float height = 1.34f + fabsf(sinf(walk)) * runBlend * .09f + (aimThrow ? .22f : 0.f);
        preview(w.player.feet + yaw * V{-(rightEdge + left) * .5f, height - bottom, -.91f - nearEdge}, angle);
        lastPins = 0;
    }
    void projectThrow(const World& w, bool fast) {
        trajectory.clear();
        collisionTarget.clear();
        float elevation = std::clamp(w.pitch + 21.f, -54.f, 58.f);
        V dir = Q::euler({elevation, w.yaw, 0}) * front;
        float mass = 0;
        for (int j : held)
            mass += parts[j].spec().mass;
        throwSpeed =
            dir * ((fast ? 56.f : 19.f + 37.f * throwPower) / sqrtf(1 + std::max(0.f, mass - 4.f) * .014f));
        if (!allowed || !aimThrow) return;
        vector<Part> test;
        for (size_t j = 0; j < held.size(); j++) {
            auto b = parts[held[j]];
            b.p = ghost[j];
            b.yaw = angles[j];
            test.push_back(b);
        }
        int main = int(std::find(held.begin(), held.end(), grip) - held.begin());
        V velocity = throwSpeed;
        trajectory.push_back(test[main].center());
        // The same semi-implicit gravity and SAT bounds as the free-flying assembly.
        for (int tick = 1; tick <= 360; tick++) {
            velocity.y = std::max(-70.f, velocity.y - w.physics.gravity * dt);
            int steps = std::clamp(int(ceilf(velocity.len() * dt / .15f)), 1, 24);
            for (int sub = 0; sub < steps; sub++) {
                for (auto& t : test)
                    t.p += velocity * (dt / steps);
                for (auto& t : test) {
                    if (t.p.y <= road(t.p)) {
                        landing = t.p;
                        landing.y = road(t.p) + .055f;
                        collisionTarget = "ground";
                    } else if (fabsf(t.p.x) > extent || fabsf(t.p.z) > extent) {
                        landing = t.center();
                        collisionTarget = "wall";
                    } else
                        for (int k = 0; k < size(); k++)
                            if (live(k) && !carrying(k)) {
                                auto& p = parts[k];
                                if (fabsf(t.p.x - p.p.x) > maxPartSpan || fabsf(t.p.z - p.p.z) > maxPartSpan) continue;
                                V n;
                                if (overlap(t, p, n) > .0001f) {
                                    collisionTarget = p.id;
                                    landing = t.center() + n * dot(absv(t.q().inverse() * n), t.half());
                                    break;
                                }
                            }
                    if (!collisionTarget.empty()) {
                        trajectory.push_back(landing);
                        return;
                    }
                }
            }
            if (tick % 2 == 0) trajectory.push_back(test[main].center());
        }
    }
    void launch(World& w, bool fast) {
        require(grip >= 0, "먼저 물건을 드세요");
        building = false;
        holdPose(w);
        projectThrow(w, fast);
        release(throwSpeed, false);
        cancelThrow();
        throwFrames = 17;
        note(w, fast ? "강한 투척" : "투척");
    }
    void drop(World& w) {
        if (building) {
            int n = lastPins;
            release();
            note(w, n ? "결합 완료 · 돌기 " + std::to_string(n) + "개" : "배치 완료");
            return;
        }
        holdPose(w);
        require(allowed, "앞에 놓을 공간이 부족합니다");
        // Free drop keeps the can at hand height so impact, not the key press, ignites it.
        float descent = held.size() == 1 && parts[grip].type == Fuel ? 0.f : 1.65f;
        for (size_t j = 0; j < held.size(); j++) {
            Part p = parts[held[j]];
            p.p = ghost[j];
            p.yaw = angles[j];
            descent = std::min(descent, p.p.y - road(p.p));
            for (int k = 0; k < size(); k++)
                if (live(k) && !carrying(k)) {
                    auto& b = parts[k];
                    float gap = p.p.y - b.p.y - b.spec().h;
                    if (gap < -.001f || gap >= descent) continue;
                    auto t = p;
                    t.p.y -= gap + .01f;
                    V n;
                    if (overlap(t, b, n) > .0001f) descent = gap;
                }
        }
        for (auto& p : ghost)
            p.y -= descent;
        release({}, false);
        note(w, "내려놓기");
    }
    // Reach is a fraction of the normal third-person boom. Always sweep
    // from the player, so a thin wall cannot be skipped by a fast turn.
#include "block_voyage.inl"
#include "block_sprites.inl"
#include "block_citizens.inl"
#include "block_market.inl"
#include "block_ecology.inl"
#include "block_decor.inl"
#include "block_ocean.inl"
#include "block_crafting.inl"
#include "block_quests.inl"
#include "block_hunters.inl"
#include "block_skyport.inl"
#include "block_chronicle.inl"
#include "block_pirates.inl"
#include "block_salvage.inl"
#include "block_traffic.inl"
#include "block_hijack.inl"
#include "block_law.inl"
#include "block_dragon.inl"
#include "block_inventory.inl"
#include "block_pickups.inl"
#include "block_factory.inl"
    float cameraReach = 1.f;
    // Recompute from the assembled frames, also before the first physics
    // tick when older saves have no vehicle pivot yet.
    V wingCenter{};
    float wingRadius = 0;
    float clearCameraArm(V pivot, V arm, float limit) const {
        constexpr float padding = .23f; // Near-plane corners and protruding studs.
        auto trim = [&](V origin, V direction, V half) {
            limit = rayBox(origin, direction, half + one * padding, limit);
        };
        if (nearFort(pivot) || (driver >= 0 && pivot.z < -150.f))
            for (const auto& m : fort)
                if (m.hp > 0) trim(pivot - m.center, arm, m.half);
        // The pilot must not collide with their own seat, rotor or fuselage.
        auto vehicle = live(driver) ? groups() : Groups(0);
        const float radius = arm.len() * limit + 7.f;
        for (int i = 0; i < size(); ++i) {
            const auto& b = parts[i];
            if (!b.alive || carrying(i) || (live(driver) && vehicle.same(driver,i))) continue;
            if ((b.center()-pivot).sq() > radius*radius && !b.tumble && b.pitch == 0 && b.bank == 0) continue;
            V center = b.visualPoint(b.center());
            Q inv = (b.tilt() * b.q()).inverse();
            V start = inv * (pivot-center), ray = inv * arm;
            b.solids([&](V offset, V half) { trim(start-offset, ray, half); });
        }
        for (const auto& car : carriers) if (car.hp > 0) {
            Q inv = car.facing().inverse();
            trim(inv * (pivot-car.center()), inv * arm, car.half());
        }
        // Retest the extended shoulder too. A narrow strip of sand or a
        // river cliff can sit between the helmet and the camera near plane.
        if(terrainEnabled()&&arm.sq()>.0001f&&
           std::min(pivot.y,pivot.y+arm.y*limit)<Voyage::roof*Voyage::unit+1.f){
            float length=arm.len();
            V dir=arm/length;
            for(float l=.1f;l<length*limit+.11f;l+=.14f){
                V at=pivot+dir*l;
                if(voxelSolid(at)||voxelSolid(at-up*.17f)||voxelSolid(at+up*.17f)||
                   (voyage.active&&!voyage.zone()&&Voyage::wreckHull(at,.18f))){
                    limit=std::max(0.f,(l-.32f)/length);break;
                }
            }
        }
        return limit;
    }
    Camera view(const World& w, float* resolvedReach = nullptr) const {
        if(inScene())return voyage.camera(w);
        if(voyage.active&&(dragon.phase||tale.scene))return storyCamera(w);
        Camera c;
        bool flight = driver >= 0 && w.state.yes("aircraft");
        c.fov = driver >= 0 ? 61.f : grip >= 0 && !building ? 61.f : 55.f;
        c.farPlane = w.state.yes("jetFlight")?1500.f:std::max(290.f, extent * 2.8f);
        if(onShuttle()){
            auto q=Q::euler({std::clamp(w.pitch,-65.f,41.f),w.yaw,0});
            c.forward=q*front;c.horizontal=q*right;c.vertical=q*up;
            float narrow=smooth((1.1f-w.viewportAspect)/.69f);
            c.fov=64+12*narrow;
            V aim=airTaxi(skyTrip>0?1:-1).p+up*3.35f;
            V arm=-c.forward*(17.f+12*narrow);
            float extension=clearCameraArm(aim,arm,1);
            c.eye=aim+arm*extension;
            return c;
        }
        if (mountAiming()) {
            auto sight = mountRotation(w);
            c.forward = sight * front;
            c.horizontal = sight * right;
            c.vertical = sight * up;
            c.eye = mountPivot(parts[mountIndex]) + c.vertical * .48f + c.forward * .44f;
            c.fov = 49.f;
            return c;
        }
        auto q = Q::euler({w.state.yes("jetFlight")?std::clamp(w.pitch,-89.f,89.f):std::clamp(w.pitch, firstPerson?-89.f:-78.f, firstPerson?88.f:63.f), w.yaw, 0});
        c.forward = q * front;
        c.horizontal = q * right;
        c.vertical = q * up;
        if(firstPerson && live(driver)){
            const auto& chair=parts[driver];
            c.eye=chair.visualPose()*V{0,1.94f,.19f};
            // Follow the frame through suspension travel while keeping the horizon stable.
            auto look=slerp(Q{},chair.tilt(),flight?.38f:.62f)*q;
            c.forward=look*front;c.horizontal=look*right;c.vertical=look*up;
            c.fov=78.f+10.f*smooth((1.1f-w.viewportAspect)/.66f);
            return c;
        }
        V feet = onTop(w.player, standingBlock) ? parts[standingBlock].visualPoint(w.player.feet) : w.player.feet;
        if(driver<0&&!live(rowing))feet.y+=terraceOffset;
        const bool wide = w.state.integer("axles") > 1 || w.state.integer("hulls") > 1;
        const bool ship = driver >= 0 && !flight && w.state.integer("hulls") >= 6 && !w.state.yes("submarine");
        const bool carryingPart = grip >= 0 && !building;
        const bool jet = flight && w.state.yes("jetFlight");
        float distance = flight ? (jet ? 20.f : w.state.integer("rotorPairs") > 1 ? 21.f : 17.f)
                             : driver >= 0 ? (wide ? 18.5f : 14.f)
                             : onTop(w.player, standingBlock) ? 9.5f
                             : carryingPart ? 7.4f : 6.8f;
        float shoulder = driver >= 0 ? 0.f : carryingPart ? 2.45f : 1.96f;
        // Keep the avatar around the left quarter of a narrow screen. The
        // reticle, tool ray and projectiles use this same camera.
        float aspect = std::max(.36f, w.viewportAspect);
        float narrow = smooth((1.2f-aspect)/.76f);
        if(ship)distance=24.f+11.f*narrow;
        if (jet) {
            // The seat can be on either wing. Fit the wing assembly inside the
            // horizontal cone even while it banks or the player looks sideways.
            c.fov += narrow * 14.f;
            const float cone = atanf(tanf(c.fov * rad * .5f) * aspect);
            distance = std::clamp(1.12f * wingRadius / sinf(cone), distance, 120.f);
        } else if (narrow > 0 && !(firstPerson && driver < 0)) {
            c.fov += narrow * (driver >= 0 ? (wide ? 18.f : 12.f) : 19.f);
            c.fov = std::max(c.fov, 2.f*deg*atanf(.35f/aspect));
            float halfWidth = distance * tanf(c.fov * rad * .5f) * aspect;
            shoulder = std::min(shoulder, halfWidth * (carryingPart ? .54f : .49f));
        }
        V target = feet + up * (flight ? 1.17f : ship ? 3.75f : driver >= 0 ? .43f : aimThrow ? 2.14f : 1.7f - stanceDrop()*.82f)
                        + c.horizontal * shoulder;
        if (jet) {
            const float lift = .12f + .12f * w.state.num("spaceBlend");
            target = wingCenter + c.vertical * (lift * distance);
        }
        c.eye = target - c.forward * distance;
        V eye = feet + up * (2.15f-stanceDrop());
        c.fov += sprintBlend*3.75f + skid*5.f;
        float floorY=road(c.eye)+.6f;
        if(!voyage.active||floorY<c.eye.y+1.05f)c.eye.y=std::max(c.eye.y,floorY);
        if(firstPerson && driver<0){
            c.eye=eye;c.fov=armed()?74+(aimFov()-74)*smooth(zoom):74.f+sprintBlend*4.f;
            return c;
        }
        V arm = c.eye - eye;
        float reachNow = clearCameraArm(eye, arm, cameraReach);
        if (resolvedReach) *resolvedReach = reachNow;
        arm *= reachNow;
        if (driver < 0 && reachNow < 1.f) {
            // Keep the helmet left of the reticle in a tight room. Recheck
            // the wider shoulder angle against corners and open door frames.
            float depth = -dot(arm,c.forward);
            c.fov += 10.f * smooth((4.8f - depth)/3.f);
            float offset = dot(arm,c.horizontal);
            float clearance = 1.2f - narrow*.34f;
            float side = offset + std::max(0.f, clearance - offset) * smooth((depth-.85f)/1.05f);
            // A wall alongside the avatar can block the reticle even if the
            // camera itself fits just beyond the end of that wall.
            side *= clearCameraArm(eye, c.horizontal * side, 1.f);
            if (fabsf(side-offset) > .001f) {
                arm += c.horizontal * (side-offset);
                arm *= clearCameraArm(eye, arm, 1.f);
            }
        }
        c.eye = eye + arm;
        if (armed()) {
            float k = smooth(zoom);
            c.fov += (aimFov() - c.fov) * k;
            c.eye = mix(c.eye, eye, k);
        }
        return c;
    }
    void target(World& w, bool advanceCamera = false) {
        // Rendering and targeting read the same pose. Only simulation ticks
        // extend the boom, never render passes, snapshots or repeated queries.
        if (advanceCamera) cameraReach = std::min(1.f, cameraReach + std::min(.075f, (1.f-cameraReach)*.15f + .003f));
        auto c = view(w, advanceCamera ? &cameraReach : nullptr);
        V v = c.forward;
        float range = reach + 6.5f;
        if(firstPerson&&driver<0)range=reach;
        if ((!voyage.active||!terrainEnabled())&&v.y < -.01f) range = std::min(range, -c.eye.y / v.y);
        wallAim=-1;voyage.aimType=0;
        auto land=terrainRay(c.eye,v,range);
        if(land.type)range=land.distance;
        float seaHit=-1;
        if((placing()||item()==Hammer)&&(selection==Rowboat||selection==FloatPod||poweredHull(actual(selection))||selection==Hydro)&&v.y<-.01f){
            float d=-c.eye.y/v.y;
            if(d>0&&d<range&&afloat(c.eye+v*d))seaHit=range=d;
        }
        if (hill.y > 0 && fabsf(c.eye.x - hill.x) < 27 + range) {
            for (float t = .1f; t < range; t += .1f) {
                V at = c.eye + v * t;
                if (at.y <= hillSurface(at)&&hillSurface(at)>0) {
                    range = t;
                    break;
                }
            }
        }
        if (nearFort(c.eye))
            for (const auto& m : fort)
                if (m.hp > 0) {
                    float d=rayBox(c.eye-m.center,v,m.half,range);
                    if(d<range){range=d;wallAim=int(&m-fort.data());}
                }
        aim = -1;
        for (int i = 0; i < size(); i++)
            if (live(i) && !carrying(i)) {
                auto& b = parts[i];
                Q inv = (b.tilt() * b.q()).inverse();
                V o = inv * (c.eye - b.visualPoint(b.center())), d = inv * v, h = b.half();
                float nearT = .15f, farT = range;
                for (int j = 0; j < 3; j++) {
                    if (fabsf(d[j]) < 1e-6f) {
                        if (fabsf(o[j]) > h[j]) farT = -1;
                        continue;
                    }
                    float a = (-h[j] - o[j]) / d[j], z = (h[j] - o[j]) / d[j];
                    nearT = std::max(nearT, std::min(a, z));
                    farT = std::min(farT, std::max(a, z));
                }
                if(ramp(b.type)){
                    float t=range;
                    b.solids([&](V offset,V half){t=rayBox(o-offset,d,half,t);});
                    nearT=t;farT=range;
                }
                if (nearT < farT && nearT < range) {
                    range = nearT;
                    aim = i;
                }
            }
        point = c.eye + v * range;
        if (live(aim)) {
            const auto& b = parts[aim];
            V pivot = b.p + b.pivot;
            point = pivot + b.tilt().inverse() * (point - pivot);
        }
        if(live(aim))wallAim=-1;
        if(!live(aim)&&wallAim<0&&land.type&&land.distance<=range+.01f){
            voyage.aimType=land.type;voyage.aim=land.cell;voyage.place=land.free;
            voyage.aimPiece=voyage.pieceAt(land.cell,point+v*.001f);
        }else if(!live(aim)&&source<0&&wallAim<0)point.y=seaHit>=0?0:road(point);
        aimJack(c, range);
        aimWire(c, range);
        showPlan = validPlan = planUnder = false;
        planIssue=nullptr;
        planPins = 0;
        dockPreview = NoCoupling;
        placement.clear();
        placementYaw.clear();
        carryValid = carryUnder = false;
        carryPins = 0;
        if (grip >= 0) {
            if (!building) {
                if (!aimThrow && (live(aim) || v.y < -.01f)) {
                    alignHeld(w, v);
                    carryValid = allowed;
                    carryPins = lastPins;
                    carryUnder = under;
                    placement.swap(ghost);
                    placementYaw.swap(angles);
                }
                holdPose(w);
                if (aimThrow)
                    projectThrow(w, strong);
                else
                    trajectory.clear();
                return;
            }
            alignHeld(w, v);
        } else if ((item() == Hammer||placing()||hammerReady()) && driver < 0 && !w.state.yes("space") && !wiring && source < 0 && !dismantle &&
                   !palette && (live(aim)||voyage.aimType||v.y < -.01f)) {
            // The hammer guide is not a world part. It cannot be hit, powered, saved or counted.
            showPlan = true;
            planUnder = underside(v);
            if(hammerReady())selection=chosenPlan().product;
            plan.type = actual(selection);
            plan.materialKit=plan.type!=selection?selection:-1;
            plan.paint = hammerPaint();
            float base = live(aim) ? parts[aim].yaw : 0;
            plan.yaw = std::remainder(base + turn, 360.f);
            plan.p = {};
            plan.p = snapPoint(plan.stud(0) + up * (planUnder ? plan.spec().h : 0), planUnder);
            if (!planUnder) {
                dockFrame(plan.type, plan.p, plan.yaw);
                if (wallPanel(plan.type)) dockWall(plan.type, plan.p, plan.yaw);
                if (floorPanel(plan.type)) dockFloor(plan.type, plan.p, plan.yaw);
                adhesivePose(plan.type,plan.p,plan.yaw);
            }
            if(!live(aim)&&wallAim<0&&seaHit>=0&&afloat({plan.p.x,0,plan.p.z})){
                plan.p.y=0;
                if(plan.type==Submarine&&playerInside(plan,w.player)){
                    V start=plan.p,dir=flat(v).unit();
                    for(int i=1;i<=6;++i){
                        V q=start+V{roundf(dir.x*i),0,roundf(dir.z*i)};
                        if(!afloat(q)||flat(q-w.player.feet).sq()>reach*reach)break;
                        plan.p=q;
                        if(!playerInside(plan,w.player))break;
                    }
                }
            }
            if((placing()||hammerReady()||(item()==Hammer&&selection>Uranium))&&voyage.aimType){
                V face=voyage.place.center();
                if(terrainType(selection))plan.p=face-up;
                else if(voyage.place.y!=voyage.aim.y)plan.p.y=face.y-1;
                if(voyage.maskAt(voyage.aim)&&voyage.place.y>voyage.aim.y)
                    plan.p.y=voyage.aimPiece.center.y+voyage.aimPiece.half.y;
            }
            if((placing()||item()==Hammer)&&linePart(plan.type)){
                snapFactory(plan);
                if(extractor(plan.type)){
                    if(!plan.vein.sq()&&voyage.active){
                        planIssue=plan.type==OilRig?"석유층 위에 설치하세요":"원석의 윗면이나 옆면을 조준하세요";
                        return;
                    }
                    if(ownerOf(plan.vein)>=0){planIssue="이미 채굴 설비가 연결되어 있습니다";return;}
                }
            }
            if(!planUnder&&live(aim)&&railway(parts[aim].type)&&(railway(plan.type)||railDrive(plan.type))){
                dockPreview=NoCoupling;
                dockRail(plan.type,plan.p,plan.yaw);
            }
            if(hammerReady()&&!affordPlan()){planIssue="건축 재료가 부족합니다";return;}
            if(placing()&&voyage.active&&!stock[item()]){planIssue="보유한 블록이 없습니다";return;}
            if(placing()&&voyage.aimType&&fields.contains({voyage.place.x,voyage.place.y-1,voyage.place.z})){
                planIssue="작물을 먼저 수확하세요";return;
            }
            if(playerInside(plan,w.player)){planIssue="한 걸음 물러나세요";return;}
            if(occupiedByPeer(plan,w)){planIssue="다른 탐험가와 겹칩니다";return;}
            if(voyage.orbital){
                for(V pad:{Voyage::airlock(),Voyage::freightPad()}){
                    V d=absv(plan.center()-pad-up*1.75f)-plan.half();
                    if(d.x<4&&d.z<4&&d.y<1.75f){planIssue="도킹장 출입구를 비워 주세요";return;}
                }
            }
            planIssue=obstruction(plan);
            if(planIssue)return;
            for (const auto& part : parts)
                if (part.alive&&plan.type!=RockCube&&part.type!=RockCube) planPins += std::max(pins(plan, part), pins(part, plan));
            if (dockPreview==StickyFace) {
                int contact=faceStrength(parts[aim],plan);
                if (!contact){planIssue="붙일 면을 맞추세요";return;}
                planPins=std::max(planPins,contact);
            }
            validPlan = !planUnder || (plan.spec().studs && planPins);
            if(!validPlan)planIssue="아래쪽 결합 돌기를 맞추세요";
        }
    }
    bool underside(V v) const {
        return live(aim) && (below || (v.y > .001f && fabsf(point.y - parts[aim].p.y) < .012f));
    }
    void dockFloor(int kind, V& at, float heading) {
        if (!live(aim) || !floorPanel(parts[aim].type) || !(floorKind(kind) || floorKind(parts[aim].type))) return;
        const auto& base = parts[aim];
        V local = base.q().inverse() * (point - base.p);
        V ext = base.half();
        float dx = ext.x - fabsf(local.x), dz = ext.z - fabsf(local.z);
        int axis = dx < dz ? 0 : 2, along = 2 - axis;
        // Keep a useful stacking area even on a one-cell-wide strip.
        if (std::min(dx,dz) > std::min(.38f, ext[axis]*.44f)) return;
        const auto& s = catalog[kind];
        V next{.5f*s.w,0,.5f*s.d};
        if (fabsf(std::remainder(heading-base.yaw,180.f)) > 45.f) std::swap(next.x,next.z);
        V offset{};
        offset[axis] = std::copysign(ext[axis] + next[axis], local[axis]);
        float slack = fabsf(ext[along] - next[along]);
        offset[along] = std::clamp(roundf(local[along]+slack)-slack, -slack, slack);
        at = base.p + base.q() * offset;
        dockPreview = FloorEdge;
    }
    // Snap a wall end to the neighbouring panel. The top uses real studs,
    // including the half-pitch offset when changing thickness or turning a corner.
    void dockWall(int kind, V& at, float heading) const {
        if (!live(aim) || !wallPanel(parts[aim].type)) return;
        const auto& base = parts[aim];
        const auto& spec = catalog[kind];
        V local = base.q().inverse() * (point - base.p);
        bool corner = fabsf(std::remainder(heading - base.yaw, 180.f)) > 45.f;
        float width = corner ? spec.d : spec.w, depth = corner ? spec.w : spec.d;
        float side = std::copysign(1.f, local.x);
        float face = std::copysign(1.f, local.z);
        float align = face * (base.spec().d - depth) * .5f;
        bool edge = fabsf(local.x) >= base.half().x - .42f && local.y < base.spec().h - .02f;
        if (edge) {
            at = base.p + base.q() * V{side * (base.spec().w + width) * .5f, 0, align};
        } else {
            float x = (base.spec().w - width) * .5f;
            x = x > 0 ? std::clamp(roundf(local.x + x) - x, -x, x) : 0.f;
            at = base.p + base.q() * V{x, base.spec().h, align};
        }
    }
    // Face hits and the outside lip of the deck extend the footprint. Leave
    // the centre of the top face and the entire underside for ordinary studs.
    void dockFrame(int kind, V& at, float& heading, int heldBase = -1) {
        if (!vehicleBase(kind) || !live(aim) || parts[aim].type != kind) return;
        const auto& base = parts[aim];
        V local = base.q().inverse() * (point - base.p);
        float xGap = fabsf(fabsf(local.x) - base.half().x);
        float zGap = fabsf(fabsf(local.z) - base.half().z);
        if (std::min(xGap, zGap) > .42f) return;
        dockPreview = xGap < zGap ? SideBySide : Lengthwise;
        V axis = dockPreview == SideBySide ? V{std::copysign(1.f,local.x),0,0}
                                           : V{0,0,std::copysign(1.f,local.z)};
        heading = base.yaw;
        at = base.p + base.q() * (axis * (dockPreview == SideBySide ? base.spec().w : base.spec().d));
        if (heldBase < 0) return;
        // When carrying a whole strip, place its leading edge flush with the
        // target, even if it was picked up by a seat or by the far end.
        const auto& ref = parts[heldBase];
        heading = parts[grip].yaw + base.yaw - ref.yaw;
        Q rotate = Q::axis(up, (base.yaw - ref.yaw) * rad);
        V normal = base.q() * axis;
        V anchor = rotate * (ref.p - parts[grip].p);
        for (int j : held) {
            const auto& unit = parts[j];
            if (unit.type != kind || fabsf(unit.p.y - ref.p.y) > .003f ||
                fabsf(std::remainder(unit.yaw - ref.yaw, 360.f)) > .02f) continue;
            V offset = rotate * (unit.p - parts[grip].p);
            float advance = dot(offset - anchor, normal);
            if (advance < -.01f || (fabsf(advance) < .01f && offset.sq() < anchor.sq())) anchor = offset;
        }
        at -= anchor;
    }
    V snapPoint(V offset, bool bottom) const {
        Q grid = live(aim) ? parts[aim].q() : Q{};
        V origin = live(aim) ? parts[aim].stud(0) + up * (bottom ? 0 : parts[aim].spec().h) : V{.5f, 0, .5f};
        V aimPoint = point;
        if (bottom) {
            V local = grid.inverse() * (point - parts[aim].p), e = parts[aim].half();
            local.x = std::clamp(local.x, .5f - e.x, e.x - .5f);
            local.z = std::clamp(local.z, .5f - e.z, e.z - .5f);
            aimPoint = parts[aim].p + grid * local;
        }
        V dest = grid.inverse() * (aimPoint + offset - origin);
        V at = origin + grid * V{roundf(dest.x), 0, roundf(dest.z)} - offset;
        if (!live(aim)) at.y += voyage.aimType ? voyage.aimPiece.center.y+voyage.aimPiece.half.y:road(at);
        return at;
    }
    void alignHeld(const World& w, V v) {
        under = underside(v);
        int surface = grip;
        auto level = [&](int i) { return parts[i].p.y + (under ? parts[i].spec().h : 0); };
        for (int j : held)
            if (under ? level(j) > level(surface) : level(j) < level(surface)) surface = j;
        float base = live(aim) ? parts[aim].yaw : 0;
        float heading = base + roundf((parts[grip].yaw - base) / 90) * 90 + turn;
        Q delta = Q::axis(up, (heading - parts[grip].yaw) * rad);
        auto& face = parts[surface];
        V offset = delta * (face.stud(0) - parts[grip].p) + up * (under ? face.spec().h : 0);
        V at = snapPoint(offset, under);
        if (!under && live(aim) && vehicleBase(parts[aim].type)) {
            int anchor = parts[grip].type == parts[aim].type ? grip : surface;
            dockFrame(parts[anchor].type, at, heading, anchor);
        }
        if (!under && held.size() == 1 && floorPanel(parts[grip].type)) dockFloor(parts[grip].type, at, heading);
        if (!under && held.size() == 1 && wallPanel(parts[grip].type)) dockWall(parts[grip].type, at, heading);
        if (!under) adhesivePose(parts[grip].type,at,heading);
        if(!under&&live(aim)&&railway(parts[aim].type)&&(railDrive(face.type)||(railway(face.type)&&held.size()==1))){
            dockPreview=NoCoupling;
            dockRail(face.type,at,heading,surface);
        }
        preview(at, heading);
        if (dockPreview==StickyFace) {
            Part t=parts[grip];
            t.p=at;
            t.yaw=heading;
            int contact=faceStrength(parts[aim],t);
            if (!contact) allowed=false;
            lastPins=std::max(lastPins,contact);
        }
        if (under && (!face.spec().studs || !lastPins)) allowed = false;
        for (size_t j = 0; j < held.size(); j++) {
            Part t = parts[held[j]];
            t.p = ghost[j];
            t.yaw = angles[j];
            if (playerInside(t,w.player)||occupiedByPeer(t,w)) allowed=false;
        }
    }
    static bool playerInside(const Part& b, const Character& h) {
        V local=b.q().inverse()*(h.feet-b.center());
        bool inside=false;
        b.solids([&](V offset,V e){
            V v=local-offset;
            if (v.y<e.y-.03f && v.y+h.height>-e.y &&
                flat(v-clamp(v,-e,e)).sq()<=h.radius*h.radius) inside=true;
        });
        return inside;
    }
#include "block_arrival.inl"
    bool onTop(const Character& h, int i) const {
        return driver<0&&restsOn(h,i);
    }
    bool restsOn(const Character& h, int i) const {
        if (!h.grounded || !live(i) || carrying(i)) return false;
        const auto& b = parts[i];
        V d = b.q().inverse() * (h.feet - b.p);
        auto e = b.half();
        return fabsf(d.y - b.spec().h) < .035f &&
               flat(d - clamp(d, -e, e)).sq() < h.radius * h.radius;
    }
    bool onSeat(const Character& h) const {
        return onTop(h, standingSeat) && seating(standingSeat);
    }
    void updateSupport(Character& h) { resolveSupport(h,*this); }
    void resolveSupport(Character& h,BlockYard& rider) const {
        if(rider.driver>=0||live(rider.rowing)||rider.onShuttle()){
            rider.standingSeat=rider.standingBlock=-1;
            return;
        }
        int& support=rider.standingBlock;
        // A fresh spawn or warp can be resting exactly on a moving surface
        // before Physics::move has had a chance to set its grounded flag.
        if (!h.grounded && fabsf(h.velocity.y) < .001f) {
            Character resting = h;
            resting.grounded = true;
            for (int i = 0; i < size(); ++i) {
                if (!restsOn(resting, i) || fabsf(parts[i].v.y) > 1.f) continue;
                if (fabsf(parts[i].p.y + parts[i].spec().h - h.feet.y) < .003f) {
                    h.grounded = true;
                    support = i;
                    break;
                }
            }
        }
        if (!restsOn(h,support)) {
            support = -1;
            if (h.grounded)
                for (int i = 0; i < size(); ++i)
                    if (restsOn(h, i)) {
                        support = i;
                        break;
                    }
        }
        rider.standingSeat = seating(support) ? support : -1;
    }
    // Only step onto a low, adjoining surface. Test headroom both at the
    // riser and at the destination before the normal capsule sweep.
    int deckStep(Character& h, V delta, Groups& group) const {
        if (!live(standingBlock) || delta.sq() < 1e-9f) return -1;
        int step = -1;
        float rise = 0;
        for (int i = 0; i < size(); ++i) {
            if (!live(i) || i == standingBlock || !group.same(standingBlock, i)) continue;
            const auto& b = parts[i];
            float dy = b.p.y + b.spec().h - h.feet.y;
            if (dy < .015f || dy > .91f) continue;
            auto local = b.q().inverse() * (h.feet - b.p);
            auto next = local + b.q().inverse() * delta;
            V e = b.half();
            float gap = flat(next - clamp(next, -e, e)).len();
            if (dy > rise && gap < h.radius && gap < flat(local - clamp(local, -e, e)).len()) {
                step = i;
                rise = dy;
            }
        }
        if (rise <= 0) return -1;
        Character raised = h;
        raised.feet.y += rise + .001f;
        for (int i = 0; i < size(); ++i)
            if (live(i) && !carrying(i) && playerInside(parts[i], raised)) return -1;
        raised.feet += delta;
        for (int i = 0; i < size(); ++i)
            if (live(i) && !carrying(i) && playerInside(parts[i], raised)) return -1;
        h.feet.y = raised.feet.y;
        return step;
    }
    void seat(World& w, int i, bool enter) {
        if (enter) {
            require(driver < 0 && grip < 0 && seating(i), "제어석이나 동승 의자를 선택하세요");
            require((w.player.feet - parts[i].p).len() < 9 && !carrying(i), "제어석에 가까이 이동하세요");
            require(!reservedSeats.contains(i)&&!wheelOwner(i),"이미 탑승 중인 좌석입니다");
            if(parts[i].type==Control&&!reservedSeats.empty()){
                auto frames=groups();
                for(int j:reservedSeats)if(live(j)&&parts[j].type==Control)
                    require(!frames.same(i,j),"운전자가 있습니다 · 빈 동승 의자를 선택하세요");
            }
            swimming=underwater=shoreLaunch=false;
            driver = i;
            handWheel=handVelocity=0;
            mountIndex = -1;
            standingSeat = standingBlock = -1;
            inheritedMotion = {};
            parts[i].hoverHeight = -1;
            useFrames = 0;
            pinned = false;
            meterId = parts[i].id;
            knock = {};
            w.yaw = parts[i].yaw;
            w.pitch = -13;
            auto g = groups(), net = groups(true);
            if (auto c=bus(i,g,net);c.aircraft()||c.wing>=0)w.pitch=-18;
            if(!passenger())for(int id=0;id<size();++id)if(live(id)&&parts[id].type==Locomotive&&g.same(i,id)){
                w.yaw=parts[id].yaw;
                note(w,"전동 열차  ·  E 시동  ·  W / S 전후진  ·  Space 제동");
                break;
            }
            if(!passenger())for(int id=0;id<size();++id)if(live(id)&&parts[id].type==Submarine&&g.same(i,id)){
                note(w,"잠수함  ·  E 시동  ·  Shift 잠항  ·  Space 부상");
                break;
            }
            source = -1;
            wiring = false;
            w.player.feet = parts[i].p + up * .45f;
            w.player.velocity = {};
        } else {
            require(live(driver), "탑승 중이 아닙니다");
            leaveMount(w);
            auto& b = parts[driver];
            auto test = w.player;
            auto g = groups();
            float clearance = 1e6f;
            bool helicopter = false,diving=false;
            for (int j = 0; j < size(); ++j)
                if (live(j) && g.same(driver, j)) {
                    const auto& p = parts[j];
                    diving|=voyage.active&&p.type==Submarine&&b.p.y<-1.56f&&waterAt(b.p);
                    helicopter |= spaceCore(p.type) || p.type==Airfoil || p.type == Skids || p.type == Rotor || p.type == Propeller;
                    clearance = std::min(clearance, p.p.y - road(p.p));
                }
            if (orbitCore(driver,g)>=0 || (helicopter && clearance > .05f)) {
                test.feet = b.p + up * (b.spec().h + .001f);
                for (int j = 0; j < size(); ++j)
                    if (j != driver && live(j))
                        require(!playerInside(parts[j], test), "조종대 위에 서 있을 공간이 부족합니다");
                standingSeat = standingBlock = driver;
                inheritedMotion={};
                releaseMove=releaseJump=true;
                if (b.on) b.hoverHeight = b.p.y;
                w.player.feet = test.feet;
                w.player.velocity = knock = {};
                w.player.grounded = true;
                driver = -1;
                useFrames = 0;
                note(w, b.type==Chair?"동승 의자 위에 섰습니다 · E 재탑승":b.on ? "조종대 위 하차 · 시동 유지 · E 재탑승" : "조종대 위 하차 · 시동 OFF");
                return;
            }
            bool found = false;
            for (int sign : {-1, 1})
                for (int k = 4; k <= 9 && !found; k++) {
                    test.feet = b.p + b.q() * right * (float(sign * k));
                    if(diving){
                        // A lock opens next to the seat, never at the remote surface.
                        if(!waterAt(test.feet)||voxelSolid(test.feet+up)||voxelSolid(test.feet+up*test.height))continue;
                    }else{
                        test.feet.y = road(test.feet);
                        if(voyage.active&&afloat(test.feet))test.feet.y=std::max(-1.56f,test.feet.y);
                    }
                    found = true;
                    for (auto& obj : parts)
                        if (obj.alive && playerInside(obj, test)) found = false;
                    if(!voyage.active&&afloat(test.feet))test.feet.y=std::max(test.feet.y,water.y-.38f);
                    if (fabsf(test.feet.x) > extent || fabsf(test.feet.z) > extent || insideFort(test)) found = false;
                }
            require(found, "하차 공간이 부족합니다");
            w.player.feet = test.feet;
            w.player.velocity = {};
            driver = -1;
            useFrames = 0;
            note(w, b.type==Chair?"동승 의자에서 내렸습니다":b.on ? "하차 · 시동 유지" : "하차 · 시동 OFF");
        }
    }
    void attach(int targetId, int stud, int socket, int quarter, bool bottom) {
        require(live(grip) && !carrying(targetId), "Hold a separate assembly");
        auto& parent = parts[targetId];
        auto& foot = parts[grip];
        auto& lower = bottom ? foot : parent;
        auto& upper = bottom ? parent : foot;
        require(lower.spec().studs && stud >= 0 && stud < lower.spec().w * lower.spec().d, "Unavailable stud");
        require(socket >= 0 && socket < upper.spec().w * upper.spec().d, "Invalid socket");
        float yaw = parent.yaw + (quarter % 4) * 90.f;
        V offset = Q::axis(up, (yaw - foot.yaw) * rad) * (foot.stud(bottom ? stud : socket) - foot.p);
        preview(parent.stud(bottom ? socket : stud) + up * (bottom ? -foot.spec().h : parent.spec().h) - offset,
                yaw);
        require(allowed && lastPins, "Occupied or incompatible receiver");
        release();
    }
    void sync(World& w) {
        auto g = groups(), net = groups(true);
        int ref = driver >= 0 ? driver : (grip >= 0 ? grip : aim), control = -1, cell = -1;
        float closest = 1e8f;
        int total = 0;
        for (int i = 0; i < size(); i++)
            if (live(i)) {
                total++;
                if (parts[i].type == Control) {
                    float d = flat(parts[i].p - w.player.feet).sq();
                    if (live(ref) && g.same(i, ref)) d -= 10000;
                    if (d < closest) {
                        closest = d;
                        control = i;
                    }
                }
            }
        if (driver >= 0) control = driver;
        else if(seating(aim))control=aim;
        else if(control<0||reservedSeats.contains(control)){
            float best=36;
            for(int i=0;i<size();++i)if(live(i)&&parts[i].type==Chair&&!reservedSeats.contains(i)){
                float d=(parts[i].p-w.player.feet).sq();
                if(d<best){control=i;best=d;}
            }
        }
        // Seat proximity is only for interaction. A meter follows its selected device by ID.
        // Never substitute the nearest powered vehicle for an empty or unplugged one.
        if (pinned && index(watchCell) < 0) {
            pinned = false;
            watchCell.clear();
            meterId.clear();
        }
        if (driver >= 0) {
            pinned = false;
            meterId = name(driver);
        } else if (!pinned && live(ref) &&
                   (parts[ref].port() || parts[ref].type == Skids || parts[ref].type == Propeller))
            meterId = name(ref);
        if (meterId.empty() && live(control)) meterId = name(control);
        int meter = index(pinned ? watchCell : meterId), seatId = -1;
        if (live(meter))
            for (int i = 0; i < size(); i++)
                if (live(i) && parts[i].type == Control && g.same(i, meter)) {
                    seatId = i;
                    if (i == driver || parts[i].on) break;
                }
        Circuit c;
        if (live(seatId)) c = bus(seatId, g, net);
        if (live(meter)) {
            auto& m = parts[meter];
            bool supply = m.rating() > 0;
            if (m.type == Battery&&!m.failed)
                cell = meter;
            else if (!supply && live(c.wiredCell))
                cell = c.wiredCell;
            else
                for (int j = 0; j < size(); j++)
                    if (live(j) && !parts[j].failed && parts[j].type == Battery &&
                        (supply ? net.same(meter, j) : g.same(meter, j))) {
                        if (cell < 0 || parts[j].id == watchCell) cell = j;
                    }
        }
        bool wired = live(cell) && (!live(seatId) || net.same(cell, seatId));
        if (live(cell)) watchCell = name(cell);
        double solar = 0, fuelRate = 0, drain = 0, totalCharge = 0;
        J cells = J::list();
        int focusIndex = 0;
        for (int k = 0; live(cell) && k < size(); k++) {
            if (!live(k) || parts[k].failed || parts[k].type != Battery || !net.same(k, cell)) continue;
            const auto& battery = parts[k];
            if (k == cell) focusIndex = int(cells.size());
            double incoming = battery.solarIn + battery.fuelIn;
            cells.push(J{{"id", battery.id},
                         {"charge", battery.charge},
                         {"capacity", cellCapacity},
                         {"chargeRate", incoming},
                         {"drainRate", battery.drain},
                         {"netRate", incoming - battery.drain},
                         {"mounted", live(seatId) && g.same(k, seatId)}});
            totalCharge += battery.charge;
            solar += battery.solarIn;
            fuelRate += battery.fuelIn;
            drain += battery.drain;
        }
        const int cellCount = int(cells.size());
        int pages = std::max(1, (cellCount + cellsPerPage - 1) / cellsPerPage);
        if (w.state.str("batteryId") != name(cell)) batteryPage = focusIndex / cellsPerPage;
        batteryPage = std::clamp(batteryPage, 0, pages - 1);
        bool onCable = false;
        for (auto wire : wires)
            if (wire.a == cell || wire.b == cell) onCable = true;
        bool station = live(meter) && (parts[meter].rating() > 0 ||
                                       (parts[meter].type == Battery && !live(seatId)));
        warning = 0;
        for (auto& p : parts)
            if (p.alive && (p.load >= .75f || p.hp < .62f || p.stress > .65f)) warning++;
        auto& s = w.state;
        combatState(w);
        s["palette"] = palette;
        s["dismantle"] = dismantle;
        s["canPush"] = behind(w) >= 0;
        s["pushing"] = name(pushing);
        // Instruments measure the hardware still fitted to the frame, even with the power bus open.
        int axle = c.car, hull = c.hull, blade = c.blade, train=c.train;
        s["gearMode"]=c.gear;
        s["gearMask"]=c.gears;
        s["gearManual"]=c.manual;
        s["gearName"]=gearNames[c.gear];
        bool aircraft = c.aircraft()||c.wing>=0;
        flightInfo(w,c,g);
        int axles = 0, contacts = 0, hulls = 0, subs=0, installedMotors = 0, installedRotors = 0, failedCount=0;
        float support = 0;
        float altitude = live(seatId) ? parts[seatId].p.y : 0;
        wingRadius = 0;
        wingCenter = c.wingCenter;
        for (int i = 0; live(seatId) && i < size(); i++) {
            if (!live(i) || !g.same(i, seatId)) continue;
            const auto& p = parts[i];
            if(p.failed){++failedCount;continue;}
            if (spaceCore(p.type)||p.type==Airfoil)
                wingRadius = std::max(wingRadius, (p.p-wingCenter).len() + flat(p.half()).len());
            if (p.type == Motor) ++installedMotors;
            if (railDrive(p.type)&&train<0)train=i;
            if (p.type == Rotor) ++installedRotors;
            if (p.type == Wheels||tyre(p.type)) {
                axles++;
                support += p.support;
                contacts += tyre(p.type)?int(p.contacts>0):p.contacts;
                if (axle < 0) axle = i;
            }
            if (poweredHull(p.type)||p.type==FloatPod) {
                hulls++;
                if(p.type==Submarine){
                    if(!subs||(p.on&&!parts[hull].on))hull=i;
                    ++subs;
                }
                if(subs)continue;
                // An extension may still be afloat when the first bow hits the shore.
                if (hull < 0 || (p.p.y <= water.y && afloat(p.p) &&
                    (parts[hull].p.y > water.y || !afloat(parts[hull].p)))) hull = i;
            }
            if (c.gear==RotorGear&&(p.type == Skids || p.type == Rotor)) aircraft = true;
            if (p.type == Propeller && blade < 0) blade = i;
            altitude = std::min(altitude, p.p.y);
        }
        if(live(driver)&&!passenger()){
            if(c.gear!=RoadGear)axle=-1;
            if(c.gear!=RailGear)train=-1;
            if(c.gear!=RotorGear)blade=-1;
            if(c.gear!=WaterGear&&c.gear!=DiveGear)hull=-1;
            if(c.gear==DiveGear)subs=hulls;
            else subs=0;
        }
        s["boat"] = live(hull);
        s["afloat"] = live(hull) && afloat(parts[hull].p) && parts[hull].p.y <= water.y;
        s["aircraft"] = aircraft;
        if(!s.yes("jetFlight")&&!s.yes("space"))s["altitude"] = altitude;
        s["climb"] = live(seatId) ? parts[seatId].v.y : 0;
        s["rpm"] = aircraft && live(blade) ? parts[blade].rpm * 267.f : 0;
        s["groundedWheels"] = contacts;
        s["axles"] = axles;
        s["poweredAxles"] = c.axles.size();
        int couplers = 0;
        for (const auto& e : bonds)
            if (live(seatId) && g.same(seatId, e.a) && coupling(parts[e.a], parts[e.b])) ++couplers;
        s["chassisCouplers"] = couplers;
        s["installedMotors"] = installedMotors;
        s["installedRotorMotors"] = installedRotors;
        s["motors"] = c.motors.size();
        s["rotorMotors"] = c.rotors.size();
        s["rotorPairs"] = c.blades.size();
        s["liftCapacity"] = float(c.blades.size()) * 48.f;
        s["hulls"] = hulls;
        s["marineMotors"] = c.hulls.empty() ? 0 : int(c.hulls.size() + c.motors.size());
        s["draft"] = live(hull) && afloat(parts[hull].p) ? std::max(0.f, water.y - parts[hull].p.y) : 0.f;
        s["buoyancy"] = (hulls-subs) * (voyage.active?1.25f:std::min(1.25f, water.y)) * 45.f + subs*subLift;
        bool sub=live(driver)&&!aircraft&&subs&&live(hull);
        s["submarine"]=sub;
        s["subDepth"]=sub?s.num("draft"):0;
        s["subClearance"]=sub?std::max(0.f,parts[hull].p.y-road(parts[hull].p)):0;
        s["subPower"]=sub&&parts[hull].on;
        s["vehicleMass"] = std::max(c.mass, support);
        s["testGrade"]=int(roundf(hill.y*100/45));
        s["roadGrade"] = live(axle) ? parts[axle].grade : 0.f;
        s["brakePressure"] = s.yes("afloat") && !aircraft ? parts[hull].pressure :
                             live(axle) ? parts[axle].pressure : 0.f;
        s["drifting"] = driver >= 0 && !aircraft && !live(hull) && live(axle) && parts[axle].drift > .28f;
        s["sideSlip"] = live(axle) ? dot(parts[axle].v, parts[axle].q() * right) : 0.f;
        s["topSpeed"] = live(axle) ? parts[axle].topSpeed : 0.f;
        s["testHill"] = hill.y > 0;
        float generation = 0, capacity = 0, fusionOutput = 0;
        bool oilPower = false;
        for (int i = 0; live(cell) && i < size(); ++i)
            if (live(i) && net.same(cell, i)) {
                generation += parts[i].output;
                if (parts[i].type == Fusion) fusionOutput += parts[i].output;
                if (parts[i].type == Generator && parts[i].output > 0) oilPower = true;
                capacity += parts[i].rating();
            }
        s["generation"] = generation;
        s["fusionOutput"] = fusionOutput;
        s["generationCapacity"] = capacity;
        s["targetSupport"] = live(aim) ? parts[aim].support : 0.f;
        s["targetOutput"] = live(aim) ? parts[aim].output : 0.f;
        s["targetRated"] = live(aim) ? parts[aim].rating() : 0.f;
        s["page"] = 1;
        s["slot"] = wiring || source >= 0 ? 4 : slot + 1;
        s["sticky"] = sticky;
        s["joinAnchor"] = name(index(joinAnchor));
        s["joinHint"] = joinHint();
        s["opening"] = live(aim) && opening(parts[aim].type);
        s["opened"] = live(aim) && parts[aim].open;
        s["item"] = wiring || source >= 0 ? "전선" : itemLabel(item());
        s["hammerPart"] = catalog[selection].key;
        s["hammerPaint"] = hammerPaint();
        s["hammerPreview"] = showPlan;
        s["hammerValid"] = validPlan;
        s["planIssue"]=showPlan&&!validPlan&&planIssue?planIssue:"";
        s["hammerPins"] = planPins;
        s["extension"] = dockPreview == StickyFace ? "끈적이" : dockPreview == FloorEdge ? "바닥 연결" : dockPreview == SideBySide ? "가로 확장" : dockPreview == Lengthwise ? "세로 확장" : "";
        s["placementPreview"] = !placement.empty();
        s["placementValid"] = carryValid;
        s["placementPins"] = carryPins;
        s["placementUnder"] = carryUnder;
        s["wireAim"] = wireAim >= 0 ? name(wires[wireAim].a) + " / " + name(wires[wireAim].b) : "";
        s["wirePort"] = portAimed() ? name(aim) : "";
        s["wireLinked"] = source >= 0 && portAimed() && alreadyWired(source, aim);
        s["wireTooLong"] = false; // Retained for older save and HUD clients.
        s["throwPower"] = aimThrow ? (strong ? 1 : throwPower) : 0.f;
        s["under"] = building && under;
        s["aimThrow"] = aimThrow;
        s["building"] = building;
        s["throwHit"] = aimThrow ? collisionTarget : "";
        s["throwDistance"] = trajectory.empty() ? 0 : (landing - trajectory.front()).len();
        s["jumpBuffer"] = jumpQueue;
        s["edgeGrace"] = edgeGrace;
        s["landingBend"] = impactBend;
        s["wakeCount"] = int(ripples.size());
        s["health"] = health;armorStatus(s);
        s["count"] = total;
        s["links"] = bonds.size();
        s["cables"] = wires.size();
        s["driver"] = name(driver);
        s["wheelAngle"]=handWheel*1.17f*deg;
        s["cockpit"]=live(driver)&&firstPerson&&!mountAiming();
        s["passenger"] = passenger();
        s["standingSeat"] = onSeat(w.player) ? name(standingSeat) : "";
        s["standingBlock"] = onTop(w.player, standingBlock) ? name(standingBlock) : "";
        s["rotation"] = turn;
        s["hammerUnder"] = planUnder;
        s["below"] = below;
        s["hoverActive"] = live(seatId) && parts[seatId].on && parts[seatId].hoverHeight >= 0;
        s["hoverHeight"] = live(seatId) ? parts[seatId].hoverHeight : -1;
        if(driver<0&&s.yes("space")&&live(standingBlock)){
            control=-1;
            float nearest=81.f;
            for(int j=0;j<size();++j)if(seating(j)&&g.same(standingBlock,j)&&!reservedSeats.contains(j)){
                float score=(parts[j].p-w.player.feet).sq();
                if(score>=81.f)continue;
                if(parts[j].type==Control)score-=100.f;
                if(score<nearest){nearest=score;control=j;}
            }
        }
        s["canEnter"] = live(control) && (parts[control].p - w.player.feet).len() < 9.f;
        s["control"] = name(control);
        s["running"] = live(seatId) && parts[seatId].on;
        s["station"] = station;
        s["hasCell"] = live(cell);
        s["circuit"] = c.complete();
        int mounts = 0;
        if (live(driver))
            for (int j = 0; j < size(); ++j)
                if (live(j) && parts[j].type == MachineGun && g.same(j, driver)) ++mounts;
        s["machineGuns"] = mounts;
        s["wiredGuns"] = c.turrets.size();
        s["gunPower"] = live(driver) && parts[driver].on && !c.turrets.empty() && c.complete();
        s["train"]=live(driver)&&train>=0&&c.gear==RailGear;
        s["onRail"]=false;
        s["railAhead"]=s["railBehind"]=s["railCurve"]=0;
        s["railCrossing"]=s["railBlocked"]=false;
        s["gunStation"] = mounts && !aircraft && !hulls && !axles && train<0;
        s["gunAiming"] = mountAiming();
        s["gunFiring"] = mountAiming() && mountDelay > 0;
        s["mountShots"] = mountShots;
        // Keep charge and batteryId paired for older agents. All composite values are explicit.
        s["charge"] = live(cell) ? parts[cell].charge : 0.;
        s["batteryCount"] = cellCount;
        s["totalCharge"] = totalCharge;
        s["totalCapacity"] = cellCapacity * cellCount;
        s["chargePercent"] = cellCount ? totalCharge * 100. / (cellCapacity * cellCount) : 0.;
        s["netPercentRate"] = cellCount ? (solar + fuelRate - drain) * 100. / (cellCapacity * cellCount) : 0.;
        s["batteryPage"] = batteryPage + 1;
        s["batteryPages"] = pages;
        s["batteries"] = std::move(cells);
        s["batteryId"] = name(cell);
        s["meter"] = name(meter);
        s["pinned"] = pinned;
        s["chargeRate"] = solar + fuelRate;
        s["drainRate"] = drain;
        s["netRate"] = solar + fuelRate - drain;
        s["supply"] = fusionOutput > 0 && oilPower ? "복합 발전"
                      : fusionOutput > 0 ? (solar > 0 ? "태양광 + 핵융합" : "핵융합")
                      : solar > 0 && fuelRate > 0 ? "태양광 + 발전기"
                      : solar > 0               ? "태양광"
                      : fuelRate > 0            ? "발전기"
                                                : "";
        int frameId = -1;
        if (live(aim) && driver < 0) {
            for (int j = 0; j < size(); j++)
                if (live(j) && g.same(j, aim) && parts[j].type == Control) {
                    frameId = j;
                    break;
                }
        }
        bool mounted = false;
        if (live(frameId))
            for (int j = 0; j < size(); j++)
                if (live(j) && g.same(j, frameId) && parts[j].type == Battery) mounted = true;
        s["missingBattery"] = live(frameId) && !mounted && !live(c.wiredCell);
        s["batteryLinked"] = wired && onCable;
        s["charging"] = solar + fuelRate > 0;
        s["hits"] = hits;
        s["broken"] = breaks;
        s["warning"] = warning;
        s["carried"] = held.size();
        s["pins"] = lastPins;
        s["focus"] = name(aim);
        s["speed"] = s.yes("jetFlight")?s.num("flightSpeed"):live(driver) ? flat(parts[driver].v).len() : flat(w.player.velocity).len();
        driveInstruments(s, axle, hull, blade);
        if(live(driver)&&!passenger()&&c.gear==Neutral){
            s["driveMode"]="idle";s["driveStatus"]="중립";s["driveExtra"]=c.gears==1?"부품 · 배선 확인":"기어 선택";
        }
        s["canVisit"]=!voyage.active&&!s.yes("space")&&driver<0&&grip<0&&rowing<0&&!palette&&!bagOpen&&!bigMap&&!quests.open&&!armed();
        bool waterDrag=false;
        if(live(driver)&&c.gear==RoadGear){
            for(int i:c.axles)if(wheelImmersion(parts[i])>.15f){waterDrag=true;break;}
        }
        s["waterDrag"]=waterDrag;
        if(waterDrag)s["driveExtra"]=(c.gears&(1<<WaterGear))?"물 저항 · 항해로 변속":"물 저항 · 구동력 저하";
        s["failedCount"]=failedCount;
        s["failedPart"]=live(aim)&&parts[aim].failed;
        if(live(driver)&&!passenger()&&failedCount){
            if(parts[driver].failed)s["driveStatus"]="제어석 고장";
            s["driveExtra"]="고장 "+std::to_string(failedCount)+"개 · 망치 수리";
            s["driveAccent"]=2;
        }
        if(c.manual)s["driveStatus"]=c.gearParts.oar?"노 젓기":"돛 항해";
        if(s.yes("train")&&!passenger())railInstruments(s,train,g);
        s["part"] = catalog[selection].label;
        s["tool"] = (wiring || source >= 0) ? "wire"
                    : grip >= 0             ? (building ? "build" : "carry")
                    : item() == Gun         ? "gun"
                    : item() == Joiner      ? "join"
                    : item() == Bat         ? "bat"
                    : item() == Hammer      ? "hammer"
                                            : "part";
        s["target"] = live(aim) ? parts[aim].spec().label : "";
        s["canFit"] = placement.empty() ? allowed : carryValid;
        s["wear"] = live(aim) ? parts[aim].hp : 1;
        s["load"] = live(aim) ? parts[aim].load : 0;
        s["fuel"] = live(aim) ? parts[aim].oil : 0;
        s["fusion"] = live(aim) && parts[aim].type == Fusion;
        s["uranium"] = live(aim) && parts[aim].type == Uranium;
        s["source"] = name(source);
        s["shake"] = flash;
        s["pain"]=pain();s["loss"]=painTicks?(lastLoss>0?lastLoss:shieldLoss):0;
        damageState(s);
        s["punchSide"]=hitHand?(combo&&leftJab?-1:1):0;
        s["held"] = live(grip) ? parts[grip].spec().label : "";
        s["sunlight"] = day;
        s["paint"] = live(grip) ? parts[grip].paint : hammerPaint();
        w.prompt = live(aim) ? string(parts[aim].spec().label) : "";
        sharedState(w);
        decorInfo(w);
        if(driver<0&&grip<0&&live(aim)&&!wiring&&railway(parts[aim].type)){
            if(showPlan&&plan.type==BendRail)s["worldAction"]="곡선 연결 · 휠로 좌우 전환";
            else if(showPlan&&railway(plan.type))s["worldAction"]="연장할 선로 끝을 겨냥하세요";
            else s["worldAction"]=parts[aim].type==CrossRail?"교차로 · 선로 끝으로 진행 축 선택":"선로에 철도 바퀴를 설치하세요";
        }
        if(driver<0&&grip<0&&live(aim)&&!wiring&&parts[aim].type==Locomotive)
            s["worldAction"]="제어석·배터리와 구동 장치 배선";
        if(driver<0&&grip<0&&seating(aim)&&parts[aim].type==Chair&&s.yes("canEnter")&&!wiring)
            s["worldAction"]=reservedSeats.contains(aim)?"동승 의자 · 사용 중":"E  ·  동승 의자에 앉기";
    }
    void command(World& w, const J& a) {
        auto key = a.str("cmd"), id = a.str("id");
        auto item = [&]() { return get(id); };
        auto second = [&]() { return get(a.str("to")); };
        V v = vec(a.at("velocity"));
        require(v.len() <= 140, "Max block speed 140");
        if (key == "spawn") {
            require(a.has("at"), "Missing block position");
            add(a);
        } else if (key == "join") {
            driverJoin(w, item(), second());
        } else if (key == "bond") {
            int i = item(), j = second();
            require(!carrying(i) && !carrying(j) && i != j, "Invalid endpoints");
            lastPins = link(i, j);
            require(lastPins > 0, "No free aligned studs");
        } else if (key == "separate") {
            separate(w,item());
        } else if (key == "detach") {
            int i = item();
            require(!carrying(i), "Place held parts first");
            checkRemoval(i);
            isolate(i);
        } else if (key == "grab")
            lift(item(), a.yes("single"));
        else if (key == "attach")
            attach(item(), a.integer("stud"), a.integer("socket"), a.integer("quarter"), a.yes("below"));
        else if (key == "place") {
            require(grip >= 0 && a.has("at"), "Hold an assembly and give its bottom centre");
            preview(vec(a.at("at")), a.num("yaw", parts[grip].yaw));
            release(v, a.yes("snap", true));
        } else if (key == "impact") {
            int i = item();
            require(!carrying(i), "Place held parts first");
            parts[i].v += v;
            damage(w, i, parts[i].spec().mass * v.len(), v);
        } else if (key == "repair")
            repair(w, item());
        else if (key == "wire" || key == "unwire")
            cable(item(), second(), key == "unwire");
        else if (key == "fuel")
            refuel(item(), second());
        else if (key == "switch")
            switchOn(item(), a.yes("on"));
        else if (key == "enter")
            seat(w, item(), true);
        else if (key == "exit")
            seat(w, -1, false);
        else if (key == "monitor") {
            pinned = a.yes("on");
            if (pinned) {
                int k = item();
                require(parts[k].type == Battery, "배터리를 선택하세요");
                watchCell = meterId = id;
            } else
                meterId = name(index(w.state.str("control")));
        } else if (key == "select")
            selectPart(type(a.str("kind")));
        else if (key == "cancel") {
            if (aimThrow)
                cancelThrow();
            else
                cancelBuild(w);
        } else if (key == "recipe") {
            selectPart(type(a.str("kind")));
            craft(w, selection);
        } else if (key == "disassemble") {
            pickRecipe(Count);
        } else if (key == "slot") {
            require(grip < 0, "먼저 물건을 놓으세요");
            require(a.integer("page", 1) == 1, "도구는 한 줄만 있습니다");
            if (a.integer("slot") == 4) pickRecipe(Count + 1);
            else choose(a.integer("slot") - 1);
            activeSlot=a.integer("slot")-1;
        } else if (key == "build") {
            require(grip >= 0, "먼저 물건을 드세요");
            hammerMode(a.yes("on"));
        } else if (key == "aim") {
            require(grip >= 0, "먼저 물건을 드세요");
            building = false;
            cancelThrow();
            aimThrow = a.yes("on");
            strong = a.yes("strong");
            throwPower = sat(a.num("power", .5f));
        } else if (key == "throw") {
            throwPower = sat(a.num("power", throwPower));
            launch(w, a.yes("strong", strong));
        } else if (key == "bat") {
            int i = item();
            choose(2);
            batStrike(w, i);
            batFrames = 15;
        } else if (key == "sun")
            day = sat(a.num("sunlight"));
        else if (key == "paint") {
            auto paint = a.integer("paint");
            require(paint >= 0 && paint < 7, "Colour 0..6");
            parts[item()].paint = paint;
        } else if (key == "scrap") {
            int i = item();
            require(!carrying(i) && i != driver, "Cannot remove occupied part");
            removePart(i);
        } else
            throw std::runtime_error("Unknown block operation");
        power(0, 0);
        if (!mountAiming()) leaveMount(w);
        target(w);
        sync(w);
    }
    // Touch any reachable face to push a non-running vehicle. The tether follows
    // the assembly, so backwards input pulls even an unpowered jet or a boat.
    int behind(const World& w) const {
        if(driver>=0||grip>=0||wiring||palette||bagOpen||bigMap||live(rowing)||live(standingBlock))return -1;
        V hand=w.player.feet+up;
        auto near=[&](int i,float reach){
            if(!live(i)||carrying(i)||flat(parts[i].v).sq()>25.f)return false;
            auto& b=parts[i];
            V d=b.q().inverse()*(hand-b.center());
            return (d-clamp(d,-b.half(),b.half())).sq()<reach*reach;
        };
        int at=near(pushing,4.f)?pushing:near(aim,3.5f)?aim:-1;
        if(at<0){
            float best=2.25f;
            for(int i=0;i<size();++i){
                if(!live(i)||flat(parts[i].p-hand).sq()>80||!near(i,best))continue;
                V d=parts[i].q().inverse()*(hand-parts[i].center());
                float gap=(d-clamp(d,-parts[i].half(),parts[i].half())).len();
                if(gap<best){at=i;best=gap;}
            }
        }
        if(at<0)return -1;
        auto g=groups();bool vehicle=false;
        for(int i=0;i<size();++i)if(live(i)&&g.same(i,at)){
            if((parts[i].type==Control&&parts[i].on)||reservedSeats.contains(i)||parts[i].orbit)return -1;
            vehicle|=vehicleAnchor(parts[i].type);
        }
        return vehicle?at:-1;
    }
    string nextId() {
        string id;
        do {
            id = "built" + std::to_string(++serial);
        } while (index(id) >= 0);
        return id;
    }
    void craft(World& w, int kind) {
        require(grip < 0 && driver < 0, "들고 있는 물건부터 놓으세요");
        int i = add(J{{"id", nextId()}, {"kind", catalog[kind].key}, {"at", A{0, 50, 0}},
                       {"paint", hammerPaint()}, {"snap", false}});
        lift(i, false);
        hammerMode(true);
        pending = true;
        selection = kind;
        tint = parts[i].paint;
        dismantle = false;
        palette = false;
        target(w);
    }
    void cancelBuild(World& w) {
        require(grip >= 0, "취소할 부품이 없습니다");
        if (pending && held.size() == 1) {
            uncable(grip);
            isolate(grip);
            parts[grip].alive = false;
            grip = -1;
            pending = false;
            held.clear();
            ghost.clear();
            angles.clear();
        }
        if (live(grip) && originalPaint >= 0) parts[grip].paint = originalPaint;
        hammerMode(false);
        allowed = false;
        lastPins = 0;
        note(w, grip >= 0 ? "배치 취소 · 손에 들고 이동" : "배치 취소");
    }
    void pickRecipe(int recipe) {
        require(recipe >= 0 && recipe <= glueRecipe && grip < 0 && driver < 0, "잘못된 부품 선택");
        palette = false;
        choose(0);
        if (recipe == glueRecipe) {
            sticky = !sticky;
            return;
        }
        dismantle = recipe == Count;
        if (recipe == Count + 1) {
            wiring = true;
            return;
        }
        if (!dismantle) selectPart(recipe);
    }
    void wireClick(World& w) {
        require(portAimed(), "전원 단자가 있는 부품을 조준하세요");
        if (source < 0) {
            source = aim;
            note(w, "");
        } else if (source == aim) {
            source = -1;
            note(w, "단자 선택 취소");
        } else {
            // Add is never a toggle. Failed attempts retain the first terminal for retry.
            cable(source, aim);
            if (parts[aim].type == Battery || parts[source].type == Battery) {
                watchCell = meterId = name(parts[aim].type == Battery ? aim : source);
                pinned = true;
            }
            source = -1;
            note(w, "전선 연결 완료");
        }
    }
    void removePart(int i) {
        checkRemoval(i);
        breakPieces(parts[i], {});
        isolate(i);
        uncable(i);
        parts[i].alive = false;
        if (source==i) source=-1;
        if (standingBlock==i) standingSeat=standingBlock=-1;
        if (pushing==i) pushing=-1;
    }
#include "block_garage.inl"
    void controls(World& w, const Input& in) {
        if(!voyage.active&&!w.state.yes("space"))for(auto& cmd:in.buttons)
            if(cmd.size()==5&&cmd.compare(0,4,"Demo")==0&&cmd[4]>='A'&&cmd[4]<='Z'){
                visitVehicle(w,cmd[4]-'A');return;
            }
        auto has = [&](string key) {
            return std::find(in.buttons.begin(), in.buttons.end(), key) != in.buttons.end();
        };
        bool left = has("LMB") || has("L"), use = in.use || has("E");
        if(live(rowing)){
            if(use||has("RMB")||has("Exit")){
                w.player.feet=parts[rowing].p+up*1.24f+parts[rowing].q()*right*2.75f;
                rowing=-1;
            }
            return;
        }
        if (use && !voyage.active && !switchHeld && canUseRaid(w)) {
            switchHeld=true;
            toggleRaid(w);
            return;
        }
        if(use && switchHeld)return;
        if(use&&voyage.active&&!palette&&takeTraffic(w))return;
        if (!palette && has("N"))
            batteryPage = (batteryPage + 1) % std::max(1, w.state.integer("batteryPages"));
        if (driver >= 0) {
            for(auto& cmd:in.buttons)if(cmd.size()==5&&cmd.compare(0,4,"Gear")==0&&cmd[4]>='0'&&cmd[4]<='7'){
                shiftGear(w,cmd[4]-'0');
                return;
            }
            if(has("V")&&!mountAiming()){
                firstPerson=!firstPerson;
                w.pitch=firstPerson?-12.f:-15.f;
                w.yaw=parts[driver].yaw;
                target(w);
                return;
            }
            if(passenger()){
                if(use||has("Exit")){
                    seat(w,-1,false);
                    switchHeld=true;
                }
                return;
            }
            bool toggle = false;
            if (use) useFrames = 1;
            if (has("Exit") || (useFrames && in.eHeld && ++useFrames >= 32)) {
                useFrames = 0;
                seat(w, -1, false);
                releaseMove = live(standingSeat) && (fabsf(in.forward) + fabsf(in.side) > .01f);
                releaseJump = live(standingSeat) && in.jump;
                return;
            }
            if (useFrames && !in.eHeld) {
                toggle = true;
                useFrames = 0;
            }
            if (toggle) {
                if(toggleRoute(w))return;
                switchOn(driver, !parts[driver].on);
                power(0, in.forward);
                note(w, parts[driver].on ? "시동 ON" : "시동 OFF");
            }
            return;
        }
        if (palette) {
            hover = in.hover;
            if (has("MMB") || has("RMB") || has("Close"))
                palette = false;
            else if (left && hover >= 0) {
                if(item()==Hammer&&hover==shelfButton){showShelf();return;}
                if (item() != Gun) pickRecipe(hover>=Uranium+1&&hover<=Uranium+3?Count+hover-Uranium-1:hover);
                else if (hover < WeaponCount) {
                    if (gun != hover) loading = 0;
                    gun = hover;
                    palette = false;
                    waitRelease = true;
                    note(w, guns[gun].label);
                }
            }
            // Apply the selected swatch after the recipe resets its default paint.
            for (int i = 0; i < 7; ++i)
                if (has("Paint" + std::to_string(i))) tint = i;
            return;
        }
        if(grip<0&&driver<0){
            for(int j=0;j<9;++j)if(has(std::to_string(j+1))||has("Slot"+std::to_string(j+1))){
                equip(j);target(w);
                if(!has("MMB")&&!left&&!has("RMB"))return;
            }
            if(has("V")){firstPerson=!firstPerson;target(w);return;}
            if(placing()||hammerReady()){
                int ticks=in.wheel+int(has("WheelUp"))-int(has("WheelDown"))+int(hammerReady()&&has("Z"));
                if(ticks){turn=std::remainder(turn+90.f*ticks,360.f);target(w);}
            }else if(in.wheel&&item()!=Hammer){
                equip((activeSlot-in.wheel+90)%9);target(w);return;
            }
        }
        // Tapping the active hotbar slot always browses. Only the dedicated
        // remove control or a real middle click may dismantle a target.
        const bool browse = has("BrowseTool") && !voyage.active && (item()==Hammer || item()==Gun);
        if ((has("MMB") || browse) && grip < 0) {
            if(voyage.active){openBag(item()==RepairKit?int(RepairKit):-1);return;}
            if(bare()){openBag();return;}
            if (!browse && item()==Hammer && !wiring && source<0 && !dismantle && live(aim) && !has("1") && !has("5")) {
                removePart(aim);
                swing=17;
                note(w,"부품 제거","crack");
                return;
            }
            require(item() == Hammer || item() == Gun, "1번 망치 또는 5번 블록 건을 선택하세요");
            choose(item() == Gun ? 4 : 0);
            zoom = 0;
            palette = true;
            hover = -1;
            return;
        }
        if ((has("Travel") || has("TravelNext") || (has("K") && !fort.empty())) && grip < 0 && hill.y > 0) {
            V at = w.player.feet;
            bool nearHill = fabsf(at.x - hill.x) < 23, nearFlat = fabsf(at.x - hill.x - 42) < 19;
            bool nearPad = fabsf(at.x + hill.x) < 22;
            bool nearPort = fabsf(at.x + 27) < 10 && at.z > 12;
            int place = nearPort ? (fort.empty() ? 0 : 5) : nearPad ? 4 : nearFlat ? 3 : nearHill ? 2 : 1;
            if (!fort.empty() && (at - castle).sq() < 93 * 93) place = 0;
            if (has("K") && !fort.empty()) place = 5;
            if (has("Travel")) {
                require(in.hover >= 0 && in.hover < (fort.empty() ? 5 : 6), "이동할 시험장을 선택하세요");
                place = in.hover;
            }
            V destination = place == 0   ? w.spawn
                            : place == 5 ? entrance
                            : place == 4 ? V{-25.f, 0, 18.8f}
                            : place == 3 ? V{-75.f, 0, 5.f}
                                         : V{hill.x + (place == 2 ? 42.f : 0.f) - 4.5f, 0, hill.z + 72.f};
            if(terrainEnabled()){
                voyage.pos=destination;voyage.stream();
                Cell surface=Voyage::gridAt(destination);
                while(surface.y<Voyage::roof&&voyage.block(surface))++surface.y;
                destination.y=surface.y*Voyage::unit;
            }
            destination.y=terrainEnabled()?terrainHeight(destination):road(destination);
            auto test = w.player;
            test.feet = destination;
            for (auto& b : parts)
                if (b.alive && playerInside(b, test)) throw std::runtime_error("시험장 이동 지점이 막혔습니다");
            stand(w);
            w.player.feet = destination;
            w.player.velocity = knock = inheritedMotion = {};
            standingBlock = standingSeat = -1;
            w.yaw = place == 0 ? -32.f : place == 4 ? 180.f : 0.f;
            w.pitch = place == 5 ? -1.f : -13.f;
            zoom = 0;
            pinned = wiring = dismantle = false;
            source = -1;
            meterId.clear();
            static constexpr const char* destinations[] = {
                "조립 작업장", "경사 시험장 · 8륜", "평지 시험장 · 8륜", "헬기장 · 화물 헬기", "부두 · 쌍동선", "북문 성채  ·  5 블록 건    휠 클릭 무기 선택"};
            note(w, destinations[place]);
            return;
        }
        if (has("T") && (grip >= 0 || (item() == Hammer && !wiring))) {
            sticky = !sticky;
            note(w,sticky ? "끈적이 ON · 옆면을 겨냥하세요" : "끈적이 OFF");
            target(w);
        }
        if (has("I")) {
            int target = live(grip) && parts[grip].type == Battery ? grip
                         : live(aim) && parts[aim].type == Battery ? aim
                                                                   : index(w.state.str("batteryId"));
            if (pinned) {
                pinned = false;
                meterId = live(aim) ? name(aim) : name(index(w.state.str("control")));
                note(w, "배터리 추적 해제");
            } else if (live(target)) {
                pinned = true;
                watchCell = meterId = name(target);
                note(w, "배터리 추적 · " + name(target));
            }
        }
        if (!voyage.active&&has("Y")) {
            day = day > 0 ? 0.f : 1.f;
            note(w, day > 0 ? "일조량 100%" : "일조량 0%");
        }
        if (grip >= 0) {
            if ((aimThrow || has("G")) && (has("RMB") || has("Cancel"))) {
                cancelThrow();
                note(w, "투척 취소");
                return;
            }
            if ((building && has("RMB")) || has("Cancel")) {
                cancelBuild(w);
                return;
            }
            if (!voyage.active && (has("H") || (!building && (has("1") || has("Slot1")))))
                hammerMode(!building);
            else if (building) {
                for (int j = 0; j < 7; j++)
                    if (has(std::to_string(j + 1))) parts[grip].paint = j;
                if (has("C")) parts[grip].paint = (parts[grip].paint + 1) % 7;
                if (has("B")) below = !below;
            }
            if (!building && !aimThrow && has("B")) below = !below;
            if (has("U")) {
                building = false;
                aimThrow = !aimThrow;
            }
            if (has("G") && in.gHeld) {
                throwTrim=false;chargingThrow = true;
                throwPower = 0;
                building = false;
                aimThrow = true;
                strong = false;
            }
            if (chargingThrow) {
                if (!in.gHeld) {
                    chargingThrow = false;
                    try {
                        launch(w, false);
                    } catch (...) {
                        cancelThrow();
                        throw;
                    }
                } else if(throwTrim||throwPower>=.999f){
                    throwTrim=true;
                    int trim=in.wheel?in.wheel:int(has("WheelUp"))-int(has("WheelDown"));
                    throwPower=std::clamp(throwPower+.025f*trim,.025f,1.f);
                }else throwPower = sat(throwPower + dt / 1.2f);
                return;
            }
            turn = std::remainder(
                turn + 90.f * (in.wheel + int(has("Z") || has("WheelUp")) - int(has("WheelDown"))), 360.f);
            target(w);
            if (use && live(aim) && canister(parts[grip].type) && generator(parts[aim].type)) {
                refuel(aim, grip);
                note(w, parts[aim].type == Fusion ? "핵융합 발전기 · 우라늄 충전 완료" : "발전기 급유 완료");
                return;
            }
            if (has("G")) {
                if (!aimThrow) throwPower = 0;
                launch(w, false);
            } else if ((left||has("RMB")) && !building && !aimThrow) {
                // Use the carry camera's actual reticle. Keep the grip on any rejected placement.
                require(!placement.empty(), "놓을 바닥이나 부품을 조준하세요");
                require(carryValid, "배치할 공간이 부족합니다");
                ghost.swap(placement);
                angles.swap(placementYaw);
                allowed = true;
                lastPins = carryPins;
                release();
                note(w, lastPins ? "결합 완료 · 돌기 " + std::to_string(lastPins) + "개" : "배치 완료");
            } else if (has("F") || (left && building))
                drop(w);
            else if (has("Delete") && held.size() == 1) {
                if(!pending) {
                    Part removed=parts[grip];
                    if(!ghost.empty())removed.p=ghost.front();
                    breakPieces(removed,{});
                }
                isolate(grip);
                uncable(grip);
                parts[grip].alive = false;
                grip = -1;
                held.clear();
                ghost.clear();
                angles.clear();
                building = aimThrow = false;
                trajectory.clear();
            }
            return;
        }
        if(use&&furnishingTarget()){changeDecor(w);return;}
        if(use&&seating(aim)&&parts[aim].type==Chair&&!wiring&&source<0){
            seat(w,aim,true);switchHeld=true;return;
        }
        if(voyage.active&&(use||(has("RMB")&&live(aim)&&(parts[aim].type==Rowboat||poweredHull(parts[aim].type))))){
            int boat=boardTarget(w);
            if(live(boat)){boardFromWater(w,boat);return;}
        }
        if(voyage.active&&item()==RepairKit&&!wiring&&grip<0){
            if(left){buildWithHammer(w);return;}
            if(has("RMB")){
                if(live(aim))repair(w,aim);
                else{buildRecipe=-1;openBag(RepairKit);}
                return;
            }
            if(in.fireHeld&&!has("Z"))return;
        }
        if(lineInput(w,use,has("Z")))return;
        if(voyage.active&&live(aim)&&has("RMB")&&!wiring&&source<0){
            auto& p=parts[aim];
            if(stationKind(p.type)&&!linePart(item())){openBag(p.type);return;}
            if(p.type==Bed){
                if(!night()){note(w,"밤에 잘 수 있습니다");return;}
                homePoint=p.p+up*1.05f;homeBed=p.id;w.spawn=homePoint;
                solarClock=6000;day=1;health=100;clearNight();
                for(auto& [pos,crop]:fields)
                    if(!crop.ready()&&irrigated(pos)&&!voyage.block({pos.x,pos.y+1,pos.z}))crop.age=ripeAge;
                note(w,"아침입니다 · 침대에 부활 지점 저장");return;
            }
        }
        if(bare()&&!wiring&&itemControls(w,in,left,has("RMB"),has("G")))return;
        if (!wiring && source < 0) {
            if (use && live(aim) && generator(parts[aim].type)) {
                int tank = -1, kind = tankFor(parts[aim].type);
                float best = 25.f;
                for (int i = 0; i < size(); i++) {
                    if (!live(i) || parts[i].type != kind || parts[i].oil <= 0) continue;
                    float d = (parts[i].p - parts[aim].p).sq();
                    if (d <= best) { tank = i; best = d; }
                }
                if (tank >= 0) {
                    refuel(aim, tank);
                    note(w, kind == Uranium ? "핵융합 발전기 · 우라늄 충전 완료" : "발전기 급유 완료");
                    return;
                }
                if (kind == Uranium) {
                    note(w, "우라늄통을 5m 안에 놓고 E    ·    배선은 4번");
                    return;
                }
            }
            if (use && live(aim) && opening(parts[aim].type)) {
                toggleOpening(w, aim);
                return;
            }
            if (item()==Joiner && (left || has("RMB"))) {
                if (has("RMB")) {
                    separate(w,aim);
                } else joinClick(w);
                return;
            }
        }
        bool cut = wiring ? has("RMB") : (source < 0 && (use || (left && dismantle)));
        if (wireAim >= 0 && (has("Delete") || cut)) {
            wires.erase(wires.begin() + wireAim);
            wireAim = -1;
            source = -1;
            note(w, "조준한 전선 제거");
            return;
        }
        if (wiring || source >= 0) {
            if (has("RMB")) {
                note(w, source >= 0 ? "단자 선택 취소" : "제거할 전선을 조준하세요");
                source = -1;
            } else if (use || left)
                wireClick(w);
            return;
        }
        if (use) {
            if (onSeat(w.player)) {
                seat(w, standingSeat, true);
                return;
            }
            int control = index(w.state.str("control"));
            if(w.state.yes("space")&&live(standingBlock)&&live(control)){
                auto group=groups();
                if(group.same(standingBlock,control)){seat(w,control,true);return;}
            }
            if (live(aim) && parts[aim].port() && parts[aim].type != Control &&
                !((parts[aim].type == Wheels || parts[aim].type>=DriveTyre || railDrive(parts[aim].type) || poweredHull(parts[aim].type)) && live(control) &&
                  groups().same(aim, control))) {
                wireClick(w);
                return;
            }
            seat(w, control, true);
            return;
        }
        if (dismantle && has("RMB")) {
            dismantle = false;
            return;
        }
        if (item() == Hammer && !dismantle) {
            turn = std::remainder(
                turn + 90.f * (in.wheel + int(has("Z") || has("WheelUp")) - int(has("WheelDown"))), 360.f);
            if (has("B")) below = !below;
            if (has("C") && !slideFrames && !(in.sprint && runBlend > .69f)) tint = (hammerPaint() + 1) % 7;
        }
        if (armed()) {
            if (has("R")) reload(w);
            if (left || in.fireHeld) triggerGun(w);
        }
        if(has("G")&&!live(aim)&&voyage.aimType){grabResource(w,true);return;}
        if (has("G") || has("X") || (left && dismantle)) {
            require(live(aim), "블록을 조준하세요");
            lift(aim, has("X") || dismantle);
            dismantle = false;
        } else if (left && item() == Bat) {
            if (!batFrames) batFrames = 25;
        } else if (item() == Hammer && has("RMB")) {
            require(live(aim), "수리할 부품을 조준하세요");
            repair(w, aim);
        } else if (item() == Hammer && left) {
            target(w);
            require(showPlan && validPlan, planMessage());
            if(mineral(terrainType(selection))&&voyage.aimType&&!live(aim)&&!voyage.block(voyage.place)&&
               voyage.place.y>Voyage::base&&voyage.place.y<Voyage::roof&&
               (plan.p+up-voyage.place.center()).sq()<.001f&&voyage.block({voyage.place.x,voyage.place.y-1,voyage.place.z})){
                voyage.change(voyage.place,terrainType(selection));
                swing=23;note(w,itemLabel(selection)+" 배치 완료","hammer");return;
            }
            int placed=add(J{{"id", nextId()}, {"kind", catalog[selection].key}, {"at", plan.p.json()},
                  {"yaw", plan.yaw}, {"paint", plan.paint},{"vein",plan.vein.json()}});
            if (dockPreview==StickyFace && live(aim)) {
                fasten(aim,placed,Bond::Glue);
                parts[placed].v=parts[aim].v;
            }
            swing = 23;
            note(w, string(plan.spec().label) + (lastPins ? " 결합 완료" : " 배치 완료"), "hammer");
        } else if (has("Delete") && live(aim)) {
            removePart(aim);
        }
    }
    void tick(World& w, const Input& in) {
        auto dec = [](int& n) {
            if (n) n--;
        };
        if(!in.use && !in.eHeld && std::find(in.buttons.begin(),in.buttons.end(),"E")==in.buttons.end())switchHeld=false;
        dec(raidReport);
        if(!extraTurn)tickOpenings(w);
        if(voyage.active){
            if(!voyage.orbital)launchFlagship(w);
            marketTick(w);
            if(!voyage.orbital)tickWildlife(w);
        }
        tickPickups(w);
        dec(stun);dec(respawnShield);
        dec(flash);dec(painTicks);dec(combo);
        for (auto& hit : incomingHits) dec(hit.time);
        dec(swing);dec(hitHand);if(voyage.toast)--voyage.toast;if(voyage.chips)--voyage.chips;
        dec(batFrames);
        dec(throwFrames);
        dec(hitMark);dec(armorFeedback);armor.tick();
        dec(cooldown);
        dec(mountDelay);
        if (loading && !--loading) {
            ammo[gun] = guns[gun].capacity;
            if (armed()) combatSound(w, "click", -12);
        }
        if (!in.fireHeld) waitRelease = false;
        bool scope = in.scopeHeld || std::find(in.buttons.begin(), in.buttons.end(), "RMB") != in.buttons.end();
        pushing = in.push ? behind(w) : -1;
        stance(w,in);
        float enter = ironSight() ? .135f : gun==Rifle ? .08f : gun==Bazooka ? .055f : .035f;
        zoom = armed() && !palette ? sat(zoom + (scope ? enter : -std::max(.06f,enter))) : 0;
        target(w);
        try {
            if(batFrames==15&&!batGuard(w)&&!batWall(w)){
                if(live(aim))batStrike(w,aim);
                else if(voyage.aimType)mineCell(w,voyage.aim,.56f,front);
            }
            if(!menuTurn&&!onShuttle())controls(w, in);
        } catch (const std::runtime_error& e) {
            note(w, e.what(), "deny");
        }
        tickMount(w, in, scope);
        if(live(driver)&&!passenger()&&parts[driver].activeGear!=Neutral){
            const float steer=std::clamp(in.side,-1.f,1.f);
            const float target=fabsf(steer)<.04f?0.f:steer;
            handVelocity+=(target-handWheel)*.085f-handVelocity*.48f;
            handWheel=std::clamp(handWheel+handVelocity,-1.f,1.f);
            if(fabsf(handWheel)<.0001f&&target==0)handWheel=handVelocity=0;
        }else handWheel=handVelocity=0;
        if(!extraTurn){
            if(!voyage.active||castleReady)tickGuards(w);
            tickRounds(w);
        }
        if (!armed()) zoom = 0;
        if (driver>=0 || grip>=0 || palette) pushing=-1;
        driveInput = in.jump ? 1.4f : 0.f;
        ballastInput=in.jump||in.sprint;
        if(!extraTurn){
            strain(w);
            updateClaims();
            power(dt, in.forward);
            transferGoods();
        }
        auto linkCount = bonds.size(), wireCount = wires.size();
        // Follow just the rigid transform of the supporting surface. Walking
        // is solved afterwards, so crossing a seam can change support each tick.
        if(!extraTurn){
            if(fight)for(auto* actor:fight->actors)captureDeck(*actor);
            else captureDeck(w);
            integrate(w, in);
            tyreMarks();
            if(fight)for(auto* actor:fight->actors)carryOnDeck(*actor);
            else carryOnDeck(w);
        }else if(standingBlock!=deckContact.support||!onTop(w.player,standingBlock)){
            // An interaction after the shared step may have changed our footing.
            updateSupport(w.player);
        }
        V surfaceVelocity=standingBlock==deckContact.support?deckContact.velocity:V{};
        // Recompute drive interlocks in the same tick as a crash.
        auto oldSupply = groups();
        if (faultsChanged||wires.size() != wireCount || bonds.size() != linkCount) power(0, in.forward);
        auto net = groups(true);
        for (int i = 0; i < size(); i++)
            if (live(i) && parts[i].type == Control && parts[i].on && !bus(i, oldSupply, net).complete())
                power(0, 0);
        auto& h = w.player;
        ageTrail();
        if(skyTrip)moveShuttle(w);
        if(onShuttle()){
            resetStride();runBlend=0;
        }else if(live(rowing)){
            resetStride();
            auto& boat=parts[rowing];
            if (w.frame % 8 == 0 && flat(boat.v).sq() > 1.f) {
                V stern = boat.p - flat(boat.v).unit()*1.62f - up*.68f;
                for (float k : {-1.f,1.f}) wake(stern + boat.q()*right*(k*.9f),1.62f);
            }
            h.feet=boat.p+up*.94f;h.velocity=boat.v;h.grounded=false;
        }else if (driver < 0) {
            auto& bodies = w.physics.bodies;
            auto count = bodies.size();
            if(terrainEnabled()){
                for(auto& body:bodies)if(body.id=="foundation")body.center.y=voyage.active||afloat(h.feet)?-130.f:-.3f;
                terrainBodies(w);
            }
            auto terrainEnd=bodies.size();
            for (int i = 0; i < size(); i++)
                if (live(i) && !carrying(i)) {
                    auto& p = parts[i];
                    if(ramp(p.type))continue;
                    Body b;
                    b.id = p.id;
                    b.q = p.q();
                    p.solids([&](V offset,V half) {
                        b.center = p.center() + b.q * offset;
                        b.half = half;
                        bodies.push_back(b);
                    });
                }
            if (nearFort(h.feet)) {
                for (auto& m : fort) {
                    if (m.hp <= 0 || flat(m.center - h.feet).sq() > 20 * 20) continue;
                    Body b;
                    b.center = m.center;
                    b.half = m.half;
                    bodies.push_back(b);
                }
            }
            for(const auto& c:carriers)if(c.hp>0 && (c.at-h.feet).sq()<15*15){
                Body b;
                b.center=c.center();
                b.half=c.half();
                b.q=c.facing();
                bodies.push_back(b);
            }
            V desired = Q::axis(up, w.yaw * rad) * V{in.side, 0, -in.forward};
            releaseMove &= live(standingSeat) && desired.sq() > .0001f;
            releaseJump &= live(standingSeat) && in.jump;
            if (releaseMove) desired = {};
            if (desired.sq() > 1) desired = desired.unit();
            desired *= swimming?(swimEnergy>0?3.7f:1.15f):!voyage.active&&afloat(h.feet) && h.feet.y < water.y ? 3.f : crouch>.05f ? 2.65f : in.sprint ? 9.f : 5.6f;
            if(slideFrames) desired=slideDir*(3.f+11.5f*slideFrames/slideDuration);
            if (live(pushing)) {
                desired=flat(parts[pushing].v);
            }
            V beforeMove = h.feet;
            shoreStep(w,desired,in,count,terrainEnd);
            bool supported = h.grounded;
            float fall = -h.velocity.y;
            // Orbital navigation moves virtually. Keep boots in the local frame
            // even when the craft has flown beyond the creative yard bounds.
            int tether=orbitCore(standingBlock,oldSupply);
            int lastDeck=standingBlock;
            bool jumping = tether<0&&takeOff(w,in);
            if (h.grounded) inheritedMotion = {};
            bool followGround=h.grounded&&!jumping&&!swimming&&!live(standingBlock)&&knock.sq()<.1f;
            if(followGround)walkTerrace(w,desired*dt,count,terrainEnd);
            int riser = jumping ? -1 : deckStep(h, desired * dt, oldSupply);
            w.physics.move(h, desired + knock + inheritedMotion, jumping, terrainEnabled()?9.65f:9.f, dt);
            // A rounded capsule just touching the edge of a stair can lose
            // contact for a tick. Keep the boot sole supported up to its rim.
            if (!jumping && live(standingBlock) && h.velocity.y <= 0 && knock.sq() < .01f) {
                const auto& floor = parts[live(riser) ? riser : standingBlock];
                V local = floor.q().inverse() * (h.feet - floor.p), e = floor.half();
                if (fabsf(local.y - floor.spec().h) < .1f &&
                    flat(local - clamp(local, -e, e)).sq() < h.radius * h.radius) {
                    h.feet.y = floor.p.y + floor.spec().h;
                    h.velocity.y = 0;
                    h.grounded = true;
                }
            }
            if (live(standingBlock) && !h.grounded) {
                inheritedMotion = flat(surfaceVelocity);
                if (inheritedMotion.len() > 55.f) inheritedMotion = inheritedMotion.unit() * 55.f;
                h.velocity.y += std::clamp(surfaceVelocity.y, -20.f, 20.f);
            }
            float surface = !voyage.active&&afloat(h.feet) ? std::max(0.f,water.y-.38f) : trackHeight(h.feet);
            if(followGround&&terrainEnd>count){
                // The capsule's ground probe may drop up to .095 at a corner.
                surface=std::max(surface,treadHeight(w,h.feet,count,terrainEnd,h.feet.y+.105f));
            }
            // Follow a descending ramp or a single dry step without a short
            // fall. Leave the capsule solver in control on decks and cliffs.
            float drop=followGround&&!h.grounded&&!waterAt(h.feet-up*.08f)?1.02f:.04f;
            if ((surface<=h.feet.y+.68f||(!voyage.active&&afloat(h.feet))) && h.feet.y <= surface + drop && h.velocity.y <= 0) {
                h.feet.y = surface;
                h.velocity.y = 0;
                h.grounded = true;
            }
            followTerrace(h.feet.y-beforeMove.y,followGround&&h.grounded);
            bodies.resize(count);
            knock *= h.grounded ? .84f : .975f;
            if(tether>=0){
                // Step down to a lower connected panel, or stop at the edge.
                int next=-1;
                float top=-1e9f;
                for(int j=0;j<size();++j)if(live(j)&&oldSupply.same(j,tether)){
                    const Part& deck=parts[j];
                    V local=deck.q().inverse()*(h.feet-deck.p),half=deck.half();
                    float y=deck.p.y+deck.spec().h;
                    if(fabsf(local.x)>half.x+.01f||fabsf(local.z)>half.z+.01f||
                       y>h.feet.y+.11f||y<beforeMove.y-2.4f||y<=top)continue;
                    next=j;top=y;
                }
                if(next<0){h.feet=beforeMove;standingBlock=lastDeck;}
                else {h.feet.y=top;standingBlock=next;}
                h.grounded=true;h.velocity=knock=inheritedMotion={};
            }else{
                h.feet.x = std::clamp(h.feet.x, -extent, extent);
                h.feet.z = std::clamp(h.feet.z, -extent, extent);
            }
            if (h.feet.y < (terrainEnabled()?Voyage::base*2.f-3:-6.f)) {
                incomingHits = {};
                if (voyage.active) respawnAfterDefeat(w);
                else {
                    if (raidWave) {raidDefeatPending=true; health=100; stun=110;}
                    h.feet=w.spawn;
                }
                h.velocity = {};
                knock = {};
            }
            updateSupport(h);
            if (h.grounded) inheritedMotion = {};
            V travel = flat(h.feet - beforeMove);
            float distance = std::min(travel.len(), desired.len() * dt);
            if(slideFrames && distance<.01f)slideFrames=0;
            if ((h.feet-beforeMove).sq() < 16.f) strideContact(w,beforeMove,supported,fall,jumping);
            else resetStride();
            footsteps(w,travel,in.sprint);
            float run = std::min(1.f, distance / (9.f * dt));
            runBlend += (run - runBlend) * .19f;
            if (h.grounded && distance > .0001f) {
                gaitDir = Q::axis(up, -w.yaw * rad) * travel.unit();
                walk = std::remainder(walk + distance * (pushing >= 0 ? 3.75f : 1.83f - .34f * run), tau);
            }
        } else {
            stand(w);
            dust.clear();
            h.feet = parts[driver].p + up * .46f;
            h.velocity = parts[driver].v;
            h.grounded = false;
        }
        if(voyage.orbital&&h.feet.y<10){
            if(live(grip))release({},false);
            driver=rowing=standingSeat=standingBlock=-1;
            h.feet=Voyage::airlock();h.velocity={};h.grounded=true;knock={};
            terraceOffset=0;terraceTime=0;inheritedMotion={};resetStride();
            protectArrival(w,true);
            note(w,"구조 케이블  ·  남쪽 도킹장으로 복귀");
        }
        if(driver>=0||live(rowing)||swimming){terraceOffset=0;terraceTime=0;}
        if (raidDefeatPending) finishDefeat(w);
        if(!flagship.empty())surveyTrench(w);
        if(voyage.active&&!fight)lawTick(w);
        if(!voyage.active){settleYard();settleFort(w);}
        if (!mountAiming()) leaveMount(w);
        target(w, true);
        sync(w);
    }
    J savePart(const Part& b)const{
        J record=J{{"id", b.id},
                       {"kind", b.spec().key},
                       {"at", b.p.json()},
                       {"velocity", b.v.json()},
                       {"yaw", b.yaw},
                       {"paint", b.paint},
                       {"hp", b.hp},
                       {"charge", b.charge},
                       {"on", b.on},
                       {"fuel", b.oil},
                       {"open", b.open},
                       {"aperture", b.aperture},
                       {"ignition", b.ignition},
                       {"tumble", b.tumble},
                       {"spin", b.spin},
                       {"solarIn", b.solarIn},
                       {"fuelIn", b.fuelIn},
                       {"drain", b.drain},
                       {"rpm", b.rpm},
                       {"steering", b.steering},
                       {"pitch", b.pitch},
                       {"bank", b.bank},
                       {"frameYaw", b.frameYaw},
                       {"hoverHeight", b.hoverHeight},
                       {"pivot", b.pivot.json()},
                       {"travel", A{b.travel[0], b.travel[1], b.travel[2], b.travel[3]}},
                       {"contacts", b.contacts},
                       {"supportedMass", b.support},
                       {"brakePressure", b.pressure},
                       {"drift", b.drift},
                       {"grade", b.grade},
                       {"topSpeed", b.topSpeed},
                       {"ratedOutput", b.rating()},
                       {"builtWith",catalog[b.materialKit<0?b.type:b.materialKit].key},
                       {"output", b.output},
                       {"impulse", b.lastImpulse},
                       {"hitFrame", b.hitFrame},
                       {"stress", b.stress},
                       {"load", b.load},
                       {"mass", b.spec().mass},
                       {"capacity", b.spec().limit}};
        if(furnishingModes(b.type))record["motif"]=b.motif;
        if(live(b.frameAnchor)&&poweredHull(parts[b.frameAnchor].type)){
            record["hullFrame"]=name(b.frameAnchor);
            record["hullOffset"]=b.frameOffset.json();
            record["hullYaw"]=b.yawOffset;
        }
        if(b.type==Control)record["gear"]=b.gear;
        if(b.failed)record["failed"]=true;
        if(spaceCore(b.type)){record["orbit"]=b.orbit;if(b.orbit)record["navigation"]=b.nav.save();}
        if(machine(b.type)){
            record["turnout"]=b.turnout;
            record["crudeUnits"]=b.crudeUnits;
            record["products"]=A{b.products[0],b.products[1],b.products[2]};
            record["cargo"]=b.cargo<0?"":catalog[b.cargo].key;
            record["process"]=b.process;
            record["inlet"]=b.inlet.json();
            if(b.type==Miner||b.type==OilRig)record["vein"]=b.vein.json();
        }
        return record;
    }
    J saveParts()const{
        J objects=J::list();
        objects.elements().reserve(parts.size());
        for(auto& b:parts)if(b.alive)objects.push(savePart(b));
        return objects;
    }
    J saveLinks()const{
        J links=J::list();
        links.elements().reserve(bonds.size());
        for (auto& e : bonds) {
            J pairs = J::list();
            const auto& a = parts[e.a];
            const auto& b = parts[e.b];
            auto hitch = coupling(a, b);
            bool edge = floorPair(a,b) && edgePins(a,b)>0;
            if (edge) {
                edgePins(a, b, &pairs);
            } else if (hitch == SideBySide) {
                for (int z = 0; z < a.spec().d; ++z)
                    pairs.push(A{(z + 1) * a.spec().w - 1, z * b.spec().w});
            } else if (hitch == Lengthwise) {
                for (int x = 0; x < a.spec().w; ++x)
                    pairs.push(A{(a.spec().d - 1) * a.spec().w + x, x});
            } else if (verticalJoint(e)) {
                for (int j = 0; j < a.spec().w * a.spec().d; j++)
                    for (int k = 0; k < b.spec().w * b.spec().d; k++)
                        if (flat(a.stud(j) - b.stud(k)).sq() < .0001f) pairs.push(A{j, k});
            }
            links.push(J{{"a", a.id}, {"b", b.id}, {"pins", e.n}, {"sockets", pairs},
                         {"kind", edge ? "floorEdge" : hitch ? "coupler" : motorContact(e) ? "motorContact" :
                                  e.fastener==Bond::Glue ? "sticky" : e.fastener==Bond::Screw ? "screw" : "stud"},
                         {"fastener", e.fastener == Bond::Glue ? "sticky" : e.fastener == Bond::Screw ? "screw" : ""},
                         {"seam",e.seam},{"hp", e.hp}, {"load", e.load}});
        }
        return links;
    }
    J saveWires()const{
        J lines=J::list();
        lines.elements().reserve(wires.size());
        for (auto& e : wires)
            lines.push(J{{"a", name(e.a)},
                         {"b", name(e.b)},
                         {"kind", "wire"},
                         {"length", (parts[e.a].p - parts[e.b].p).len()}});
        return lines;
    }
    J save(bool parked=false,bool includeAssembly=true) const {
        J hand=J::list();
        for (int i : held)
            hand.push(name(i));
        J path = J::list(), poses = J::list(), guide = J::list();
        for (auto p : trajectory)
            path.push(p.json());
        for (size_t i = 0; i < held.size() && i < ghost.size(); i++)
            poses.push(J{{"id", name(held[i])}, {"at", ghost[i].json()}, {"yaw", angles[i]}});
        for (size_t i = 0; i < held.size() && i < placement.size(); i++)
            guide.push(J{{"id", name(held[i])}, {"at", placement[i].json()}, {"yaw", placementYaw[i]}});
        J views=A{};if(!parked)for(auto& surface:surfaces)views.push(surface);
        J out{{"dragon",dragon.save()},{"meterId", meterId},
                 {"watchCell", watchCell},
                 {"batteryPage", batteryPage},
                 {"pinned", pinned},
                 {"bodyHP", bodyHP},
                 {"stance",stanceSave()},
                 {"palette", palette},
                 {"dismantle", dismantle},
                 {"pushing", name(pushing)},
                 {"useFrames", useFrames},
                 {"standingSeat", name(standingSeat)},
                 {"standingBlock", name(standingBlock)},
                 {"inheritedMotion", inheritedMotion.json()},
                 {"gaitDir", gaitDir.json()},
                 {"landing", trajectory.empty() ? V{}.json() : landing.json()},
                 {"building", building},
                 {"originalPaint", originalPaint},
                 {"pending", pending && grip >= 0},
                 {"below", below},
                 {"aimThrow", aimThrow},
                 {"strong", strong},
                 {"throwPower", throwPower},
                 {"flagship",flagship},{"hillHeight",hill.y},{"cameraReach", cameraReach},
                 {"terraceOffset",terraceOffset},{"terraceTime",terraceTime},
                 {"toolLayout", 2},
                 {"sticky", sticky},
                 {"slot", slot},
                 {"page", 0},
                 {"runBlend", runBlend},
                 {"batFrames", batFrames},
                 {"throwFrames", throwFrames},
                 {"motorStackContacts", true},
                 {"chassisCouplers", true},
                 {"grip", name(grip)},
                 {"turn", turn},
                 {"driver", name(driver)},
                 {"wiring", wiring},
                 {"source", name(source)},
                 {"sunlight", day},
                 {"serial", serial},
                 {"health", health},
                 {"knock", knock.json()},
                 {"stun", stun},
                 {"flash", flash},{"painTicks",painTicks},{"loss",lastLoss},{"armorLoss",shieldLoss},
                 {"lossKind", int(lastHarm)},
                 {"bearings", A{A{incomingHits[0].degrees, incomingHits[0].time},
                                A{incomingHits[1].degrees, incomingHits[1].time}}},
                 {"handTicks",hitHand},{"combo",combo},{"leftJab",leftJab},
                 {"swing", swing},
                 {"hits", hits},
                 {"broken", breaks},
                 {"walk", walk},
                 {"selection", catalog[selection].key},
                 {"paint", tint},
                 {"pins", lastPins},
                 {"warning", warning}};
        // Avoid deep copies through the const initializer_list for large payloads.
        out["surfaces"]=std::move(views);
        out["combat"]=combatSave();
        out["held"]=std::move(hand);
        out["heldPose"]=std::move(poses);
        out["placementPreview"]=std::move(guide);
        out["trajectory"]=std::move(path);
        if(salvage.mask)out["salvage"]=J{{"echoes",salvage.mask},{"cache",salvage.cache}};
        out["wildlife"]=wildlifeSave();
        out["vendors"]=marketSave(true);
        out["townsfolk"]=marketSave(false);
        out["playKit"]=saveKit();
        out["otherMode"]=parked?J{}:alternate;
        out["voyage"]=voyage.save();
        if(includeAssembly){
            out["parts"]=saveParts();
            out["links"]=saveLinks();
            out["wires"]=saveWires();
        }
        return out;
    }
    BlockYard(World& w, const J& restore, Voyage* previous=nullptr) {
        auto& config = w.data.at("blocks");
        bool resume = restore.object();
        auto& s = resume ? restore : config;
        meterId = s.str("meterId");
        watchCell = s.str("watchCell");
        batteryPage = std::max(0, s.integer("batteryPage")); // sync clamps to the actual bank.
        pinned = s.yes("pinned");
        if (s.at("bodyHP").object()) bodyHP = s.at("bodyHP");
        yardGravity = w.physics.gravity;
        hill = vec(config.at("testHill"));
        hill.y = std::clamp(hill.y, 0.f, 12.f);
        if(resume&&hill.y>0)hill.y=std::clamp(s.num("hillHeight",hill.y),.5f,27.f);
        water = vec(config.at("waterCenter"));
        waterHalf = {config.at("waterSize")[0].f() * .5f, 0, config.at("waterSize")[1].f() * .5f};
        extent = std::clamp(config.num("extent", 48), 12.f, 1000.f);
        bool survival=s.at("playKit").yes("survival");
        if (config.yes("castle") && extent >= 256&&!survival) makeCastle();
        voyage.hosted=w.survivalHost;
        loadKit(w,s,survival,previous);
        if(survival){
            flagship=s.str("flagship");
            salvage.cache=s.at("salvage").str("cache");
            salvage.mask=salvage.cache.empty()?(s.at("salvage").integer("echoes")&3):3;
            wildlifeLoad(s.at("wildlife"));marketLoad(s.at("vendors"),true);marketLoad(s.at("townsfolk"),false);
        }
        restoreStance(w,s.at("stance"));
        day = sat(s.num("sunlight", 1));
        serial = s.integer("serial");
        health = std::clamp(s.num("health", 100), 0.f, 100.f);
        knock = vec(s.at("knock"));
        stun = s.integer("stun");
        flash = s.integer("flash");
        shieldLoss=std::clamp(s.num("armorLoss"),0.f,85.f);
        painTicks=std::clamp(s.integer("painTicks"),0,30);lastLoss=std::clamp(s.num("loss"),0.f,100.f);
        lastHarm = Harm(std::clamp(s.integer("lossKind"), 0, int(Harm::Moonfire)));
        for (int i = 0; i < 2; ++i) {
            const auto& cue = s.at("bearings")[i];
            incomingHits[i] = {std::clamp(cue[0].f(), -180.f, 180.f),
                               int(std::clamp(cue[1].f(), 0.f, float(bearingLife)))};
        }
        hitHand=std::clamp(s.integer("handTicks"),0,12);combo=std::clamp(s.integer("combo"),0,23);
        leftJab=s.yes("leftJab");
        swing = s.integer("swing");
        breaks = s.integer("broken");
        hits = s.integer("hits");
        walk = s.num("walk");
        gaitDir = s.has("gaitDir") ? vec(s.at("gaitDir")).unit() : front;
        selection = type(s.str("selection", "brick"));
        tint = std::clamp(s.integer("paint", -1), -1, 6);
        warning = s.integer("warning");
        // Keep a temporary index during bulk loading. Live slots can be
        // recycled later, so this index must not outlive the constructor.
        std::map<string,int> loadedParts;
        parts.reserve(s.at("parts").size());
        for (const auto& obj : s.at("parts").items()) {
            require(loadedParts.emplace(obj.str("id"),size()).second, "Duplicate block ID");
            add(obj, resume);
        }
        // Retain the authored local coordinates of connected pontoons.
        // Recovering offsets from rounded world positions on every reload
        // can alter a socket by one float step and accumulate yaw drift.
        if(resume)for(const auto& obj:s.at("parts").items())if(obj.has("hullFrame")){
            auto it=loadedParts.find(obj.str("hullFrame"));
            if(it==loadedParts.end()||!poweredHull(parts[it->second].type))continue;
            Part& b=parts[loadedParts.at(obj.str("id"))];
            auto& frame=parts[it->second];
            V offset=vec(obj.at("hullOffset"));
            float yaw=obj.num("hullYaw");
            if((frame.p+frame.q()*offset-b.p).sq()>.000004f||
               fabsf(std::remainder(frame.yaw+yaw-b.yaw,360.f))>.01f)continue;
            b.frameAnchor=it->second;b.frameOffset=offset;b.yawOffset=yaw;
        }
        auto loadedId = [&](const string& id) {
            auto it = loadedParts.find(id);
            require(it != loadedParts.end(), "Unknown block: " + id);
            return it->second;
        };
        bonds.reserve(s.at("links").size());
        restoreCombat(s.at("combat"));
        if (resume)
            for (auto& obj : s.at("links").items()) {
                int a = loadedId(obj.str("a")), b = loadedId(obj.str("b")), count = obj.integer("pins");
                auto fastener = obj.str("fastener")=="sticky" ? Bond::Glue :
                                obj.str("fastener")=="screw" ? Bond::Screw : Bond::Standard;
                int actual = pins(parts[a], parts[b]);
                if (!actual && fastener != Bond::Standard) actual = faceStrength(parts[a],parts[b]);
                require(a != b && count >= 1 && count == actual, "Invalid saved joint");
                bonds.push_back({a,b,count,sat(obj.num("hp",1)),obj.num("load"),fastener,std::clamp(obj.integer("seam"),-1000000000,1000000000)});
                seamSerial=std::max(seamSerial,abs(bonds.back().seam));
            }
        wires.reserve(s.at("wires").size());
        std::set<std::pair<int,int>> knownWires;
        for (const auto& obj : s.at("wires").items()) {
            int a = loadedId(obj.str("a")), b = loadedId(obj.str("b"));
            if (a > b) std::swap(a,b);
            require(a != b && parts[a].port() && parts[b].port(), "Invalid wire terminals");
            require(knownWires.emplace(a,b).second, "Duplicate wire");
            wires.push_back({a,b});
        }
        grip = index(s.str("grip"));
        driver = index(s.str("driver"));
        standingSeat = index(s.str("standingSeat"));
        standingBlock = index(s.str("standingBlock", s.str("standingSeat")));
        inheritedMotion = flat(vec(s.at("inheritedMotion")));
        source = index(s.str("source"));
        for (auto& obj : s.at("held").items())
            held.push_back(loadedId(obj.text()));
        std::sort(held.begin(), held.end()); // lift() also gathers in ascending part order.
        require((grip < 0 && held.empty()) || (grip >= 0 && carrying(grip) && driver < 0),
                "Invalid held assembly");
        require(driver < 0 || seating(driver), "Invalid driver");
        if (resume && live(driver) && !s.at("parts")[0].has("frameYaw")) {
            auto chassis = groups();
            int heading = driver;
            for (int i = 0; i < size(); ++i)
                if (chassis.same(driver, i) && (parts[i].type == Wheels || poweredHull(parts[i].type))) {
                    heading = i;
                    break;
                }
            for (int i = 0; i < size(); ++i)
                if (chassis.same(driver, i)) parts[i].frameYaw = parts[heading].yaw;
        }
        // Older builds had no sockets above an engine. Recover resting, aligned
        // stacks once, never reattach an intentionally separated motor on future loads.
        if (resume && !s.yes("motorStackContacts")) {
            for (int i = 0; i < size(); ++i)
                if (parts[i].type == Motor && !carrying(i))
                    for (int j = i + 1; j < size(); ++j)
                        if (parts[j].type == Motor && !carrying(j) && (parts[i].v - parts[j].v).sq() < .01f)
                            link(i, j);
        }
        if (resume && !s.yes("chassisCouplers")) {
            auto frame = groups(), net = groups(true);
            for (int i = 0; i < size(); ++i)
                if (parts[i].type == Wheels && !carrying(i))
                    for (int j = i + 1; j < size(); ++j)
                        if (!carrying(j) && (frame.same(i, j) || net.same(i, j)) &&
                            (coupling(parts[i], parts[j]) == Lengthwise ||
                             coupling(parts[j], parts[i]) == Lengthwise))
                            link(i, j);
        }
        // Old part slots map to the hammer with their saved recipe. Only row one had a bat.
        if (s.integer("toolLayout") >= 2) {
            slot = std::clamp(s.integer("slot"),0,4);
            if (slot == 3) slot = 0;
        } else {
            slot = s.integer("page") == 0 && s.integer("slot") == 1 ? 2 : 0;
            if (s.has("combat") && s.integer("slot") == 3) slot = 4;
        }
        cameraReach = sat(s.num("cameraReach", 1.f));
        terraceTime=std::clamp(s.integer("terraceTime"),0,8);
        terraceOffset=terraceTime?std::clamp(float(s.num("terraceOffset")),-1.25f,1.25f):0.f;
        sticky = s.yes("sticky");
        originalPaint = std::clamp(s.integer("originalPaint", -1), -1, 6);
        pending = grip >= 0 && s.yes("pending");
        below = s.yes("below");
        building = grip >= 0 && s.yes("building");
        aimThrow = grip >= 0 && !building && s.yes("aimThrow");
        strong = s.yes("strong");
        throwPower = sat(s.num("throwPower", .5f));
        batFrames = s.integer("batFrames");
        throwFrames = s.integer("throwFrames");
        runBlend = s.num("runBlend");
        palette = s.yes("palette");
        dismantle = s.yes("dismantle");
        pushing = index(s.str("pushing"));
        updateSupport(w.player);
        useFrames = 0;
        wiring = s.yes("wiring");
        turn = s.num("turn");
        lastPins = s.integer("pins");
        if(s.has("playKit"))restoreEquipped(s.at("playKit"));
        if(voyage.active&&!s.at("playKit").has("guide")){
            // Existing saves can already have a workshop or a ship in the field.
            for(int i=0;i<Count;++i)if(stock[i])quests.credit(i,stock[i]);
            for(int i=0;i<size();++i)if(live(i)){
                int k=parts[i].type;
                if(k==Workbench){quests.credit(Plank,4);quests.credit(putBench);}
                if(k==Furnace)quests.credit(RockCube,8);
                quests.credit(k);
            }
            if(stock[Workbench])quests.credit(Plank,4);
        }
        if(voyage.active){rowing=index(s.at("playKit").at("ecology").str("row"));refreshWater();}
        updateClaims();
        power(0, 0);
        target(w);
        sync(w);
        if(!s.has("playKit")&&s.at("voyage").yes("active")){
            switchWorld(w,true);
            voyage.restore(s.at("voyage"));
            w.player.feet=voyage.pos;
            for(int i=1;i<=7;++i)stock[TurfCube+i-1]=voyage.counts[i];
            sharedState(w);
        }
    }
};
} // namespace hn
