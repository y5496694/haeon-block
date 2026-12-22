// Independent dive seats keep the pressure seal when two hulls are joined.
if(!previewModel&&y.seating(i)&&pressureGroups[assemblies.find(i)]){
    box(Ink,{0,2.69f,0},{1.86f,.11f,1.8f});
    box(Sun,{0,2.78f,0},{1.59f,.095f,1.59f});
    cyl(Steel,up*2.87f,.83f,.12f);
    hoop(Alloy,up*2.98f,.57f);
    box(Glow,{0,2.77f,.86f},{.7f,.07f,.06f});
    for(float side:{-1.f,1.f}){
        for(float end:{-1.f,1.f})
            box(DarkBlue,{side*.91f,1.49f,end*.88f},{.10f,2.36f,.10f});
        // A narrow highlight suggests glass without a stippled veil over the crew.
        box(Glass,{side*.93f,.91f,0},{.043f,.48f,1.75f});
        box(Glass,{0,.91f,side*.91f},{1.8f,.48f,.043f});
        box(ClearMint,{side*.93f,2.44f,0},{.034f,.27f,1.75f});
        box(ClearMint,{0,2.44f,side*.91f},{1.8f,.27f,.034f});
        box(Foam,{side*.93f,2.31f,0},{.038f,.045f,1.75f});
        box(Foam,{0,2.31f,side*.91f},{1.8f,.045f,.038f});
        box(Steel,{side*.91f,.64f,0},{.15f,.13f,1.87f});
    }
}
