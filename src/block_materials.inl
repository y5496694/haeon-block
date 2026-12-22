// Terrain materials are baked once, including tangent-space normals. The same
// bitmaps go through the ordinary mipmapped D3D and WebGL material loaders.
// A sheet contains sixteen 32 x 32 cells. Pattern coordinates wrap at the
// sheet boundary so chunk edits never stretch or re-roll the artwork.
namespace terrainArt {
enum Kind { Meadow, Sod, Loam, Shale, Beach, Trunk, Endgrain, Crown, Frost,
            SeamCoal, SeamCopper, SeamIron, SeamGold, SeamGem, SeamUranium, Timber, Kinds };
constexpr int side=128, cell=32;
unsigned hash2(int x,int y,unsigned seed){
    unsigned h=unsigned(x)*0x9e3779b1u+unsigned(y)*0x6c8e9cf5u+seed*0x94d049bbu;
    h=(h^(h>>16))*0x7feb352du;h=(h^(h>>15))*0x846ca68bu;
    return h^(h>>16);
}
float rand01(int x,int y,unsigned seed){return float(hash2(x,y,seed)>>8)*(1.f/16777216.f);}
float wave(float x,float y,int w,int h,unsigned seed){
    float u=x/w,v=y/h;
    int a=int(floorf(u)),b=int(floorf(v));
    u-=a;v-=b;u=u*u*(3-2*u);v=v*v*(3-2*v);
    auto value=[=](int i,int j){return rand01(i&(side/w-1),j&(side/h-1),seed);};
    return std::lerp(std::lerp(value(a,b),value(a+1,b),u),std::lerp(value(a,b+1),value(a+1,b+1),u),v);
}
V rgb(int c){return V{float((c>>16)&255),float((c>>8)&255),float(c&255)};}
V gradient(int a,int b,float value){return mix(rgb(a),rgb(b),sat(value));}
struct Pixel { V paint;float relief=0,metal=0; };
struct Canvas {
    vector<Pixel> data=vector<Pixel>(side*side);
    Pixel& at(int x,int y){return data[(y&(side-1))*side+(x&(side-1))];}
    template<class F>void fill(F f){
        for(int y=0;y<side;++y)for(int x=0;x<side;++x)at(x,y)=f(x,y);
    }
    void dab(int x,int y,V tint,float z){
        auto& p=at(x,y);p.paint=tint;p.relief+=z;
    }
    void grass(){
        fill([](int x,int y){
            float broad=wave(x,y,16,16,71),clump=wave(x,y,4,4,75);
            float tone=.53f*broad+.35f*clump+.12f*rand01(x,y,72);
            float band=floorf(tone*12)/11;
            V col=gradient(0x448f55,0xa6c951,band);
            return Pixel{col,clump*.36f+band*.32f};
        });
        // Bent blades, paired shoots and sparse seed heads.
        for(int i=0;i<930;++i){
            auto bits=hash2(i,14,23);
            int x=bits&127,y=(bits>>8)&127,dir=bits&0x10000?1:-1;
            V c=at(x,y).paint;
            dab(x,y,c*V{.69f,.83f,.87f},-.12f);
            dab(x+dir,y,c*V{1.18f,1.085f,.91f},.22f);
            if(i%3)continue;
            dab(x+dir,y-1,c*V{1.32f,1.15f,.94f},.26f);
            dab(x-dir,y-1,c*V{.82f,.88f,.85f},.08f);
            if(i%37==0)dab(x+dir,y-2,rgb(i&1?0xf7d961:0xe6efaa),.3f);
        }
    }
    void soil(){
        fill([](int x,int y){
            float v=.46f*wave(x,y,8,8,15)+.40f*wave(x,y,4,2,28)+.14f*rand01(x,y,5);
            float q=floorf(v*10)*.1f;
            return Pixel{gradient(0x693c30,0xc58650,q),q*.83f};
        });
        for(int i=0;i<370;++i){
            unsigned h=hash2(i,23,10);int x=h&127,y=(h>>7)&127;
            V c=i%5?rgb(0xa66744):rgb(0x9b8b7b);
            for(int k=0;k<1+int(h>>29)%4;++k){
                dab(x+k,y+1,c*.69f,-.15f);
                dab(x+k,y,c*(k?1.04f:1.22f),.36f);
            }
        }
    }
    void cover(const Canvas& green){
        for(int y=0;y<side;++y)for(int x=0;x<side;++x){
            int j=y%cell;
            int depth=3+int(6*wave(x,y-j,4,8,17)+2*wave(x,y-j,2,8,81));
            int d=depth-j;
            auto& p=at(x,y);
            if(d>=0){
                p=green.data[y*side+x];
                p.paint*=d==0?.69f:d==1?.88f:j==0?1.16f:1.f;
                p.relief+=.48f;
            }else if(d>=-2){
                p.paint*=d==-1?.61f:.82f;p.relief-=.19f;
                if(d==-1&&hash2(x,y,2)%5==0)p.paint=rgb(0x598134);
            }
        }
        for(int i=0;i<62;++i){
            unsigned s=hash2(i,7,3);
            int x=s&127,y=(s>>8)%4*cell+6;
            for(int j=0;j<3+int((s>>12)%7);++j){
                if(j%4==1)x+=((s>>j)&1)?1:-1;
                if(at(x,y+j).paint.x>at(x,y+j).paint.y)
                    dab(x,y+j,at(x,y+j).paint*(i%4?.77f:1.28f),.13f);
            }
        }
    }
    void beach(){
        fill([](int x,int y){
            float u=wave(x,y,32,16,1),r=wave(x,y+u*9,16,4,3);
            float t=floorf((.34f*u+.52f*r+.14f*rand01(x,y,41))*12)/12;
            V c=gradient(0xd3985d,0xffe6a6,t);
            if(hash2(x,y,27)%25==1)c*=.83f;
            return Pixel{c,r*.75f+t*.16f};
        });
        for(int i=0;i<52;++i){
            unsigned h=hash2(i,72,17);int x=h&127,y=(h>>8)&127;
            dab(x,y+1,rgb(0xc38b55),-.2f);dab(x,y,rgb(0xffebbe),.26f);
            if(i%3==0){dab(x+1,y,rgb(0xf4c890),.18f);dab(x+1,y-1,rgb(0xffe5b6),.13f);}
        }
    }
    void lumber(bool cut){
        fill([=](int a,int b){
            int x=cut?b:a,y=cut?a:b;
            float broad=wave(x,y,8,32,10);
            float bend=x+5.f*broad+1.8f*wave(x,y,4,16,91);
            float line=wave(bend,y,2,16,23);
            float grain=wave(bend,y,1,8,7);
            float z=.57f*line+.30f*broad+.13f*grain;
            float band=floorf(z*10)*.1f;
            V c=cut?gradient(0x9c5633,0xf5bf70,band):gradient(0x402638,0xb47543,band);
            if(line<.17f||grain<.048f){c*=cut?.84f:.7f;z-=.24f;}
            if(line>.69f&&grain>.53f)c*=1.12f;
            if(cut&&x%8==0)c*=.85f;
            return Pixel{c,z*(cut?.5f:1.38f)};
        });
        for(int i=0;i<16;++i){
            int cx=(i%4)*32+8+int(hash2(i,3,6)%15),cy=(i/4)*32+9+int(hash2(i,4,5)%14);
            for(int u=-5;u<=5;++u)for(int v=-9;v<=9;++v){
                int dx=u+v/5;float r=dx*dx*.078f+v*v*.018f;
                if(r>=1.16f)continue;
                auto& p=at(cut?cy+v:cx+u,cut?cx+u:cy+v);
                float k=r<.15f?.53f:r<.42f?1.21f:r<.75f?.72f:r<.94f?1.22f:1.f;
                if(cut)k=.46f+.54f*k;
                p.paint*=k;p.relief+=k-.97f;
            }
        }
    }
    void rings(){
        fill([](int x,int y){
            int cx=x%cell,cy=y%cell;
            float a=cx-14-wave(x,y,32,32,27)*4,b=cy-14-wave(x,y,32,32,6)*4;
            float r=std::max(fabsf(a),fabsf(b))+.21f*std::min(fabsf(a),fabsf(b))+wave(x,y,4,4,18);
            int edge=std::min({cx,cy,31-cx,31-cy});
            if(edge<2)return Pixel{gradient(0x432533,0x885335,wave(x,y,2,2,5)),.23f};
            float t=fmodf(r,3.9f)*.25f;
            return Pixel{gradient(0xa26638,0xe9ad62,t<.25f?.12f:.58f+t*.36f),.34f+t*.16f};
        });
    }
    void leaves(){
        fill([](int x,int y){float t=wave(x,y,8,8,2);return Pixel{gradient(0x104441,0x38844b,t),.22f*t};});
        // Stagger the leaf clusters so they overlap like scales, not a grid.
        for(int layer=0;layer<3;++layer)for(int i=0;i<680;++i){
            unsigned s=hash2(i,layer,45);
            int x=s&127,y=(s>>7)&127,dir=(s&0x4000)?1:-1;
            int size=2+int((s>>16)%3);
            float lum=wave(x,y,16,8,34)*.51f+rand01(i,layer,22)*.38f+.13f*layer;
            V leaf=gradient(0x0e5346,0x7abc47,lum);
            for(int dx=0;dx<size+1;++dx)for(int dy=0;dy<size;++dy){
                if(dx+dy<size/2||dx+dy>size+size/2)continue;
                int px=x+dx*dir,py=y+dy;
                auto& p=at(px,py);
                p={leaf*(dy==0?1.18f:dy==size-1?.79f:1.f),.25f+lum*.42f+(dy==0?.22f:0)};
                if(dy==size-1)at(px,py+1).paint*=.80f;
            }
        }
    }
    void stone(bool ice=false){
        // Warped cellular strata. The nearest two facets define a bevel and
        // point fractures. Sampling a wrapping lattice keeps all four edges seamless.
        fill([=](int x,int y){
            float X=(x+wave(x,y,8,8,2)*3.2f)*.0625f;
            float Y=(y+wave(x,y,4,4,31)*1.55f)*.125f;
            float a=99,b=99,light=0;
            int ix=int(X),iy=int(Y);
            for(int u=ix-1;u<=ix+1;++u)for(int v=iy-1;v<=iy+1;++v){
                float dx=X-(u+.14f+.72f*rand01(u&7,v&15,2));
                float dy=Y-(v+.12f+.76f*rand01(u&7,v&15,4));
                float d=dx*dx+dy*dy;
                if(d<a){b=a;a=d;light=rand01(u&7,v&15,33);}
                else if(d<b)b=d;
            }
            float broad=wave(x,y,16,8,52),grain=wave(x,y,4,2,16);
            float f=.26f*light+.46f*broad+.2f*grain+.08f*rand01(x,y,5);
            float seam=(b-a<.08f&&grain<.66f)?1.f:0.f;
            float z=floorf(f*12)/12.f;
            V c=ice?gradient(0x9ec8de,0xfcffff,.33f+z*.8f):gradient(0x49516a,0x9fa6aa,z);
            if(ice)c=mix(c,rgb(0xeefaff),seam*.64f);
            else{
                c*=1.f-.19f*seam;
                if(grain>.83f)c*=1.13f;
            }
            return Pixel{c,(light*.32f+z*.53f-seam*.26f)*(ice?.48f:1.f)};
        });
    }
    void ore(int k){
        // Shadow pocket, dark face, main facet, lit face, sharp reflection.
        static constexpr int palette[][5]={
            {0x333944,0x161c2d,0x232b40,0x38465b,0x6d8490},
            {0x3a5254,0x843e2b,0xce662d,0xf89b53,0xffdb98},
            {0x53454a,0x885a46,0xc38963,0xe5b38d,0xffe8d2},
            {0x624932,0xab5a17,0xeb9a14,0xffd233,0xfff5a2},
            {0x215074,0x0874a6,0x0ec4d8,0x5ff5f4,0xe0ffff},
            {0x32493b,0x407829,0x7ec42c,0xb4ef31,0xf5ffa1}
        };
        const int* ink=palette[k];
        for(int j=0;j<16;++j){
            int ox=(j%4)*cell,oy=(j/4)*cell;
            auto seed=hash2(j,k,33);
            int flip=seed&1?1:-1;
            auto mark=[&](int x,int y,int level){
                if(x<1||x>=31||y<1||y>=31)return;
                auto& p=at(ox+x,oy+y);
                if(level==0&&p.metal>0)return;
                p={rgb(ink[level]),level==0?.07f:.29f+.18f*level,level==0?0.f:level==1?.44f:1.f};
            };
            int bend=5+int((seed>>4)%6);
            auto spine=[&](int x){return 16+flip*((x-16)/2+int(3*sinf((x+bend)*.24f)));};
            for(int x=4;x<28;++x){
                int y=spine(x);
                mark(x,y+1,0);mark(x,y,1);
                if(k==3||k==1||k==5)mark(x,y-1,2);
            }
            for(int i=0;i<8;++i){
                unsigned bits=hash2(i,j,k+69);
                int x=5+(i*7)%22,y=spine(x)+(i<5?int(bits%7)-3:(i&1?9:-9));
                int a=i<5?2+int((bits>>5)%3):1+int((bits>>5)%2);
                int b=k==5?a+2:k==1||k==3?std::max(1,a-1):a;
                for(int u=-a-1;u<=a+1;++u)for(int v=-b-1;v<=b+1;++v){
                    float h=fabsf(float(u))/a,l=fabsf(float(v))/b;
                    float edge=k==4?h+l*.85f:std::max(h,l)+std::min(h,l)*.47f;
                    float jitter=k==4||k==5?0.f:rand01(x+u,y+v,2)*.22f;
                    if(edge>1.25f+jitter)continue;
                    int face=edge>1+jitter?0:v>b*.46f||u>a*.65f?1:v<0&&u<=0?3:2;
                    if(k==1&&i>5&&face>0){
                        at(ox+x+u,oy+y+v)={gradient(0x23726a,0x62c3a6,face*.3f),.42f,.34f};
                        continue;
                    }
                    if(face==3&&v==-b&&u>=-1)face=4;
                    mark(x+u,y+v,face);
                }
            }
        }
    }
    // Standard 24-bit BMP is lossless and needs no run-time dependency.
    // Each row is a multiple of four bytes. Input y=0 is the upper edge.
    string bitmap(int channel){
        constexpr unsigned bytes=side*side*3+54;
        string out(bytes,'\0');
        auto put=[&](int index,unsigned n){for(int j=0;j<4;++j)out[index+j]=char((n>>(j*8))&255);};
        out[0]='B';out[1]='M';put(2,bytes);put(10,54);put(14,40);
        put(18,side);put(22,side);put(26,1+24*65536);put(34,bytes-54);
        int offset=54;
        for(int y=side-1;y>=0;--y)for(int x=0;x<side;++x){
            auto p=at(x,y);
            V c=p.paint;
            if(channel==1){
                float dx=at(x-1,y).relief-at(x+1,y).relief;
                float dy=at(x,y-1).relief-at(x,y+1).relief;
                c=(one+V{dx,dy,1.55f}.unit())*127.5f;
            }else if(channel==2)c=V{1.f,1.f-.65f*p.metal,p.metal}*255.f;
            else{
                float shadow=at(x,y-1).relief-p.relief;
                c*=1.f-std::clamp(shadow*.22f,-.072f,.15f);
            }
            for(int j=2;j>=0;--j)out[offset++]=char(int(std::clamp(c[j]+.5f,0.f,255.f)));
        }
        return out;
    }
};
struct Texture {string color,normal,surface;};
using Library=std::array<Texture,Kinds>;
Library bake(){
    Library result;
    auto save=[&](int k,Canvas& c){
        auto& m=result[k];m.color=c.bitmap(0);m.normal=c.bitmap(1);
        if(k>=SeamCoal&&k<=SeamUranium)m.surface=c.bitmap(2);
    };
    Canvas green,soil,stone,art;
    green.grass();save(Meadow,green);
    soil.soil();save(Loam,soil);soil.cover(green);save(Sod,soil);
    art.beach();save(Beach,art);
    art.lumber(false);save(Trunk,art);art.rings();save(Endgrain,art);
    art.lumber(true);save(Timber,art);art.leaves();save(Crown,art);
    art.stone(true);save(Frost,art);
    stone.stone();save(Shale,stone);
    for(int i=SeamCoal;i<=SeamUranium;++i){art=stone;art.ore(i-SeamCoal);save(i,art);}
    return result;
}
void install(Scene& scene){
    static const Library library=bake();
    for(int local=0;local<=1;++local)for(int i=0;i<Kinds;++i){
        string key="@terrain/"+std::to_string(i);
        auto& tex=library[i];
        Material m;
        m.style=18+local;m.scale=.125f;
        m.opaqueTexture=true; // The generated 24-bit BMPs have no alpha channel.
        m.roughness=i==Frost?.47f:i==Crown?.78f:i==Timber?.68f:.9f;
        m.albedo=key+"-base.bmp";m.normal=key+"-normal.bmp";
        if(i==Meadow||i==Crown)m.accent=1;
        if(!tex.surface.empty()){
            m.metal=.41f;m.orm=key+"-orm.bmp";
            if(i==SeamGem||i==SeamUranium)m.accent=2;
        }
        if(!local){
            scene.embedded[m.albedo]=tex.color;scene.embedded[m.normal]=tex.normal;
            if(!m.orm.empty())scene.embedded[m.orm]=tex.surface;
        }
        scene.materials.push_back(m);
    }
}
} // namespace terrainArt
