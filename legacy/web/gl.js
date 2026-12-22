// Haeon WebGL 2 forward renderer. Buffer layouts match Vertex and M in geometry.hpp.
const shared=`
precision highp float;
precision highp int;
uniform vec3 eye,forward,right,up,sun,sunlight,ambient,horizon,zenith,mist;
uniform vec2 tangent;
uniform vec4 flightEnv,flightGuide,worlds[4],skyCycle;
uniform float farClip,seconds,exposure,energy,fog,envPower;
uniform mat3 lightSpace;
uniform vec3 lightCenter;
uniform int pass,style;
uniform float accent;
uniform vec4 toon,shadeTint,inkColor,rimTint;
uniform vec2 pixelStep;
vec3 shadowPoint(vec3 p){return lightSpace*(p-lightCenter)/vec3(40.,40.,-180.);}
`;
const vertex=`#version 300 es
`+shared+`
layout(location=0)in vec3 position;
layout(location=1)in vec3 normal;
layout(location=2)in vec2 texCoord;
layout(location=3)in vec3 x;
layout(location=4)in vec3 y;
layout(location=5)in vec3 z;
layout(location=6)in vec3 t;
out vec3 pos,N;
out vec2 uv;
void main(){
    if(pass==2||pass==4){
        uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2)*2.-1.;
        gl_Position=vec4(uv,1.,1.);N=pos=vec3(0.);return;
    }
    pos=mat3(x,y,z)*position+t;
    if(style==2)pos.x+=sin(dot(pos.xz,vec2(.84,.61))+seconds*1.6)*.14*texCoord.y*accent;
    if(style==3)pos.y+=accent*(sin(dot(pos.xz,vec2(.59,.7))+seconds)+.42*sin(pos.z*1.18-seconds*.8));
    N=normalize(mat3(cross(y,z),cross(z,x),cross(x,y))*normal);
    uv=texCoord;
    if(style==18||style==19){
        vec3 q=style==18?pos:position*vec3(length(x),length(y),length(z))+1.;
        uv=abs(normal.y)>.5?q.xz:vec2(abs(normal.x)>.5?q.z:q.x,-q.y);
    }
    vec3 p=pos-eye;
    float d=dot(forward,p),nearZ=.055;
    gl_Position=pass==1?vec4(shadowPoint(pos),1.):
        vec4(vec2(dot(p,right),dot(p,up))/tangent,((farClip+nearZ)*d-2.*nearZ*farClip)/(farClip-nearZ),d);
    if(pass==3){
        vec2 axis=vec2(dot(N,right),dot(N,up));
        gl_Position.xy+=axis/max(length(axis),.12)*2.*pixelStep*inkColor.w*d;
        gl_Position.z+=d*.00004;
    }
}
`;
const fragment=`#version 300 es
`+shared+`
in vec3 N,pos;
in vec2 uv;
uniform vec3 base;
uniform float metal,rough,emission,repeatUV,opacity;
uniform int lights,planetCount;
uniform vec4 bulbs[8],cones[8];
uniform vec3 colors[8];
uniform sampler2D albedo,normals,orm,environmentMap;
uniform highp sampler2DShadow shadows;
uniform vec4 maps;
out vec4 pixel;
float hash(vec2 p){vec3 q=fract(p.xyx*vec3(.1031,.103,.0973));q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float noise(vec2 p){
    vec2 a=floor(p),f=fract(p);f=f*f*(3.-2.*f);
    return mix(mix(hash(a),hash(a+vec2(1,0)),f.x),mix(hash(a+vec2(0,1)),hash(a+1.),f.x),f.y);
}
float spaceNoise(vec2 uv){
    return noise(uv)*.55+noise(uv*2.13)*.26+noise(uv*4.64)*.13+noise(uv*9.8)*.06;
}
// Work in angular radius. Sphere intersections, atmosphere and selection
// use the same direction and apparent size as the simulation's aiming ray.
vec3 celestial(vec3 d,int body,vec3 bg){
    vec4 sphere=worlds[body];
    vec3 f=sphere.xyz;
    float facing=dot(d,f);
    if(facing<=0.)return bg;
    float radius=max(.000001,sphere.w);
    vec3 tangentRay=d-f*facing;
    float angle=length(tangentRay);
    float rim=max(.0016,flightGuide.w*1.8);
    if(angle>radius*2.15+rim*3.)return bg;
    vec3 x=normalize(cross(f,abs(f.y)>.995?vec3(0.,0.,1.):vec3(0.,1.,0.)));
    vec3 y=cross(x,f);
    vec2 p=vec2(dot(d,x),dot(d,y))/radius;
    float r=dot(p,p);
    vec2 ring=vec2(p.x*.961+p.y*.277,p.y*.961-p.x*.277);
    float rr=length(ring*vec2(1.,4.1));
    float bands=smoothstep(1.14,1.22,rr)*(1.-smoothstep(2.04,2.1,rr));
    if(r<1.){
        float z=sqrt(max(0.,1.-r));
        vec3 n=normalize((d*facing-f)/radius-d*z);
        float lit=dot(n,normalize(vec3(.66,.53,.54)));
        float lat=n.y*.842+n.z*.54;
        vec2 uv=floor(vec2(atan(n.x,n.z*.842-n.y*.54)*12.+flightEnv.w*.032,asin(clamp(lat,-1.,1.))*12.)*5.)*.2;
        float terrain=spaceNoise(uv*.32+8.4);
        vec3 surface;
        if(body==0){
            surface=mix(vec3(.006,.027,.16),vec3(.02,.42,.76),smoothstep(.28,.53,terrain));
            if(terrain>.5)surface=vec3(.78,.65,.34);
            if(terrain>.52)surface=mix(vec3(.042,.39,.148),vec3(.42,.72,.25),smoothstep(.55,.74,terrain));
            if(terrain>.7)surface=vec3(.51,.42,.26);
            if(terrain>.76||abs(lat)>.89+.086*noise(uv))surface=vec3(.88,.94,1.);
            float clouds=spaceNoise(uv*vec2(.185,.53)+vec2(flightEnv.w*.006,12.7));
            surface=mix(surface,vec3(.89,.97,1.),smoothstep(.55,.72,clouds)*.88);
        }else if(body==1){
            float stripes=noise(vec2(floor((lat+.043*terrain)*47.),3.1));
            surface=mix(vec3(.42,.079,.022),vec3(1.52,.95,.44),stripes)*(.67+.54*terrain);
        }else if(body==2){
            surface=mix(vec3(.06,.018,.15),vec3(.79,.41,.92),smoothstep(.24,.73,terrain));
            if(terrain>.67)surface=vec3(1.32,.65,.59);
        }else{
            surface=mix(vec3(.018,.18,.32),vec3(.59,1.,1.18),smoothstep(.31,.58,terrain));
            if(terrain>.6||abs(lat)>.76)surface=vec3(.88,.98,1.19);
        }
        surface*=.14+1.33*max(lit,0.);
        if(body==0&&lit<0.&&terrain>.52&&hash(uv)>.938)surface+=vec3(.74,.4,.12)*.52;
        vec3 air=body==1?vec3(1.1,.55,.14):body==2?vec3(.62,.23,1.):vec3(.19,.61,1.1);
        surface+=air*pow(1.-z,2.7)*(.42+.71*smoothstep(-.42,.28,lit));
        bg=mix(bg,surface,1.-smoothstep(.989,1.,r));
    }else if(body==0||body==3)bg+=vec3(.08,.41,.95)*exp(-15.*(r-1.));
    if(body==1&&(ring.y<0.||r>1.))bg=mix(bg,vec3(.95,.61,.33),bands*(.54+.34*sin(rr*52.)));
    bool chosen=abs(flightGuide.y-float(body))<.1;
    if(chosen||abs(flightGuide.x-float(body))<.1){
        float edge=abs(angle-radius-rim*.68)/rim;
        vec3 hue=chosen?vec3(.015,2.2,.42):vec3(2.5,2.5,2.5);
        bg=mix(bg,hue,1.-smoothstep(.42,.94,edge))+hue*.23*exp(-.85*edge);
    }
    return bg;
}
vec3 outerSpace(vec3 d){
    vec2 q=vec2(atan(d.x,-d.z),asin(clamp(d.y,-1.,1.)));
    float veil=spaceNoise(q*4.2);
    float dust=exp(-4.*abs(d.y+d.x*.43-.25+veil*.28));
    vec3 bg=vec3(.002,.004,.016)+mix(vec3(.025,.065,.13),vec3(.19,.05,.27),veil)*dust*veil*veil;
    vec2 uv=q*159.;
    float chance=hash(floor(uv));
    float dist=length(fract(uv)-.5);
    float size=chance>.997?.32:.143;
    float brightness=step(.952,chance)*(1.-smoothstep(.01,size,dist));
    bg+=mix(vec3(.43,.65,1.),vec3(1.,.87,.68),hash(floor(uv)+3.9))*brightness*(chance>.997?3.:1.1);
    float gleam=max(0.,dot(d,normalize(vec3(.57,.34,-1.))));
    bg+=vec3(1.,.8,.55)*(.032*pow(gleam,13.)+.43*pow(gleam,340.)+4.*smoothstep(.9993,.99956,gleam));
    if(flightEnv.z>.001){
        // A fixed angular track and staggered phase make individual star
        // trails flow outwards instead of flashing randomly between frames.
        vec2 a=vec2(dot(d,right),dot(d,up));
        float theta=atan(a.y,a.x)*63.;
        float radius=length(a);
        float seed=hash(vec2(floor(theta),30.));
        float thread=1.-smoothstep(.012,.17,abs(fract(theta)-.5));
        float travel=fract(seed*37.-flightEnv.w*(.58+seed)+log(max(radius,.01))*.59);
        float streak=smoothstep(.71,.995,travel)*thread*smoothstep(.12,.65,radius)*step(.26,seed);
        bg+=flightEnv.z*(vec3(.025,.118,.28)*radius+streak*mix(vec3(.24,.67,1.55),vec3(1.4,1.94,2.35),seed));
    }
    // Shade the closest planet last. A uniform bound keeps drivers from
    // inlining the complete procedural surface for every planet at link time.
    int nearest=int(flightGuide.z+.5);
    int count=planetCount>0?planetCount:4;
    for(int i=0;i<count;i++){
        int body=i==count-1?nearest:(i<nearest?i:i+1);
        bg=celestial(d,body,bg);
    }
    return bg;
}
vec3 highCloud(vec3 d,vec3 eyePos){
    vec2 drift=eyePos.xz*.0022+eyePos.y*vec2(.0024,.0043)+flightEnv.w*vec2(.011,.027);
    vec2 uv=d.xy*2.36+d.zy*.82+drift;
    float v=spaceNoise(uv)+.26*noise(uv*5.4+flightEnv.w*.061);
    return mix(vec3(.26,.42,.65),vec3(1.21,1.34,1.43),smoothstep(.18,.93,v));
}
// Survival sky. Project stars from view direction so they stay fixed while the player turns.
vec3 terraSky(vec3 d,bool clouds){
    float h=max(0.,d.y),night=skyCycle.x,gold=skyCycle.y;
    vec3 c=mix(horizon,zenith,pow(min(1.,h*1.34),.52));
    if(night<0.)return c;
    vec3 dayDir=normalize(vec3(skyCycle.z,.12+.84*skyCycle.w,-.42));
    float light=clamp(dot(dayDir,d),0.,1.);
    if(night>0.&&h>.015){
        vec3 moon=normalize(vec3(-skyCycle.z,.12-.84*skyCycle.w,-.42));
        float facing=clamp(dot(moon,d),0.,1.);
        float disc=smoothstep(.99822,.99854,facing);
        vec3 delta=d-moon;
        float shade=smoothstep(.054,.06,length(delta-vec3(.029,-.023,.012)));
        float lunar=.04*pow(facing,24.)+.21*pow(facing,264.)+disc*(.09+shade*2.7);
        vec3 stars=vec3(0.);
        if(clouds){
            vec2 uv=d.xz*145./(.86+h);
            float seed=hash(floor(uv));
            float size=seed>.996?.31:.173;
            float strength=step(.957,seed)*(1.-smoothstep(.01,size,length(fract(uv)-.5)));
            stars=mix(vec3(.32,.56,1.),vec3(1.,.78,.51),hash(floor(uv)+5.1))*strength*(1.-disc);
        }
        c+=(stars+vec3(.61,.8,1.)*lunar)*night*night*smoothstep(.015,.15,h);
    }
    c+=vec3(1.,.27,.05)*gold*pow(light,6.)*exp(-h*3.)*.82;
    c+=sunlight*(1.-night)*(.17*pow(light,4.)+.44*pow(light,36.)+.0014/(1.001-light)+6.*smoothstep(.99873,.99894,light));
    if(clouds&&h>.002){
        vec2 p=d.xz*vec2(1.65,3.2)/(h+.055)+seconds*.003;
        float f=noise(p)*.54+noise(p*2.2)*.28+noise(p*4.8)*.13+noise(p*11.)*.05;
        float alpha=smoothstep(.49,.72,f)*smoothstep(.02,.15,h);
        vec3 lit=mix(vec3(.78,.82,.91),vec3(1.,.36,.18),gold)+light*light*sunlight*.62;
        vec3 cloud=mix(lit,vec3(.26,.27,.44),smoothstep(.5,.85,f));
        c=mix(c,mix(cloud,vec3(.036,.066,.13),night),alpha*.85);
    }
    // Looking past the loaded end of a deep gallery should fade to stone.
    return mix(c,vec3(.008,.014,.031),smoothstep(3.,14.,-eye.y-d.y*45.));
}
vec3 lowerSky(vec3 d,float lod){
    if(skyCycle.x<0.||dot(skyCycle.zw,skyCycle.zw)>.5)return terraSky(d,lod<.01);
    if(envPower>0.)return envPower*pow(textureLod(environmentMap,vec2(.5+atan(d.z,d.x)/6.283185,acos(clamp(d.y,-1.,1.))/3.14159),lod).rgb,vec3(2.2));
    float light=max(0.,dot(sun,d)),h=max(d.y,0.);
    vec3 c=mix(horizon,zenith,pow(min(1.,h*1.5),.52));
    vec2 p=d.xz*vec2(2.,3.7)/(h+.06)+seconds*.004;
    float f=noise(p)*.54+noise(p*2.2)*.28+noise(p*4.8)*.13+noise(p*11.)*.05;
    c=mix(c,mix(vec3(.8,.78,.82),sunlight,light),smoothstep(.49,.72,f)*smoothstep(.02,.15,h)*.7);
    return c+sunlight*(.19*pow(light,4.)+.54*pow(light,36.)+.0015/(1.001-light)+8.*smoothstep(.99927,.99949,light));
}
vec3 sky(vec3 d, float lod){
    float vapor=flightEnv.x,escape=flightEnv.y;
    // Keep a single call site for each atmosphere, including reflections.
    if(escape>0.){
        vec3 space=outerSpace(d);
        if(escape>=.9999)return space;
        vec3 cloudColor=highCloud(d,eye);
        float billow=cloudColor.g-.88;
        float coverage=smoothstep(0.,1.,escape-(billow-.16*d.y)*escape*(1.-escape)*2.1);
        return mix(cloudColor,space,coverage);
    }
    vec3 air=lowerSky(d,lod);
    if(vapor<=0.)return air;
    return mix(air,highCloud(d,eye),vapor);
}
vec3 tone(vec3 c){
    c=max(c*exposure,vec3(0.));
    return pow(clamp((c*(2.51*c+.03))/(c*(2.43*c+.59)+.14),0.,1.),vec3(1./2.2));
}
vec3 brdf(vec3 n,vec3 v,vec3 l,vec3 b,float r,float m){
    vec3 h=normalize(v+l);
    float nl=max(0.,dot(n,l)),nv=max(.001,dot(n,v)),nh=max(0.,dot(n,h)),vh=clamp(dot(v,h),0.,1.);
    float a=r*r,k=(r+1.)*(r+1.)/8.,f=nh*nh*(a*a-1.)+1.;
    float D=a*a/(3.14159*f*f+.000001),G=.25/(mix(nl,1.,k)*mix(nv,1.,k));
    vec3 F=mix(vec3(.04),b,m);F+=(1.-F)*pow(1.-vh,5.);
    return ((1.-F)*(1.-m)*b/3.14159+D*G*F)*nl;
}
void main(){
    if(pass==4){pixel=texture(albedo,vec2(.5+.5*uv.x,.5-.5*uv.y));return;}
    if(pass==1||pass==6){pixel=vec4(1.);return;}
    if(pass==2){pixel=vec4(tone(sky(normalize(forward+uv.x*tangent.x*right+uv.y*tangent.y*up),0.)),1.);return;}
    vec3 v=normalize(eye-pos),n=normalize(N),b=base;
    if(dot(n,v)<0.)n=-n;
    float r=rough,m=metal,ao=1.;
    vec2 tex=uv*repeatUV;
#ifndef BLOCK_ONLY
    if(style==7)tex*=vec2(3.875,4.);
    if(style==8)tex=(pos.xz+pos.y*vec2(.34,.71))*.176;
    if(style==11){
        float edge=pow(1.-clamp(dot(n,v),0.,1.),2.);
        float scan=.5+.5*sin(pos.y*132.+seconds*6.);
        if(pass==5){pixel=vec4(.13,.95,1.,.16+.42*edge+.06*scan);return;}
        if(.26+.37*edge+.18*scan<hash(floor(gl_FragCoord.xy)))discard;
        pixel=vec4(.086,.59+.39*edge,.74+.26*scan,1.);return;
    }
    if(style==12){
        float pores=hash(floor((pos.xy+.71*pos.z)*815.));
        b*=.61+.72*pores;r=.58+.21*pores;
    }
#endif
    bool voxel=style==18||style==19;
    vec2 sampleUV=tex;
    if(voxel){
        vec2 f=fract(tex*128.);
        vec2 edge=max(fwidth(tex)*128.,vec2(.17));
        sampleUV+=(clamp(f/edge,0.,1.)-clamp((1.-f)/edge,0.,1.)+1.-2.*f)/256.;
    }
    vec4 col=texture(albedo,sampleUV);
    if(style==18&&accent==1.)b*=mix(vec3(.71,.90,.97),vec3(1.21,1.07,.78),noise(pos.xz*.085+pos.y*.014));
    if(maps.x>0.)b*=pow(col.rgb,vec3(2.2));
    if(opacity*mix(1.,col.a,maps.x)<hash(floor(gl_FragCoord.xy)))discard;
    if(maps.y>0.){
        vec3 dx=dFdx(pos),dy=dFdy(pos);vec2 du=dFdx(tex),dv=dFdy(tex);
        vec3 T=dx*dv.y-dy*du.y,B=dy*du.x-dx*dv.x;
        vec3 nt=texture(normals,tex).xyz*2.-1.;
        if(dot(T,T)>1.e-12 && dot(B,B)>1.e-12)n=normalize(n*nt.z+sign(du.x*dv.y-du.y*dv.x)*(normalize(T)*nt.x+normalize(B)*nt.y));
    }
    if(maps.z>0.){vec3 channels=texture(orm,tex).rgb;if(style==7||style==8)r=mix(.3,.91,channels.g);else {ao=channels.r;r*=channels.g;m*=channels.b;}}
#ifndef BLOCK_ONLY
    if(style==10){
        vec2 t=abs(uv-.5)*2.;
        float cover=1.-smoothstep(.57,1.,max(t.x,t.y));
        if(pass==5){pixel=vec4(.014,.018,.026,cover*.93);return;}
        if(cover<hash(floor(gl_FragCoord.xy))+.005)discard;
        pixel=vec4(.024,.027,.034,1.);return;
    }
    if(style==7){
        vec2 p=uv*vec2(15.5,16.);
        float grain=noise(p*108.);
        float wet=smoothstep(.48,.77,noise(p*.17)*.63+noise(p*vec2(.81,.3))*.37);
        b*=mix(1.,.6,wet);
        r=mix(.64*r+.13*grain+.09,.14+.23*grain,wet);
        float streak=abs(fract(p.x/3.81+.485+noise(p.yy*.074)*.04)-.5);
        float t=smoothstep(.05,.156,abs(streak-.22));
        b*=(.49+grain*.49+noise(p*5.)*.52+noise(p*21.)*.14)*(.63+.37*t)*(.78+.37*noise(p*vec2(1.,.061)));
        n=normalize(n+vec3(grain-.5,0.,noise(p*69.)-.5)*.19*min(1.,9./length(pos-eye)));
    }
    if(style==8||style==9){
        vec2 p=pos.xz+pos.y*vec2(.37,.73);
        float g=noise(p*.23)*.36+noise(p*.86)*.29+noise(p*2.82)*.21+noise(p*11.)*.14;
        b*=.22+1.25*g;
        if(style==8){
            float cracks=abs(noise(p*.12+vec2(.74*g))-0.5);
            b*=.68+.32*smoothstep(.0,.063,cracks);
            b=mix(b,b*vec3(.46,.81,.38),smoothstep(.51,.86,g+.18*n.y));
            n=normalize(n+.26*vec3(noise(p*2.53)-.5,noise(p*4.1)-.5,noise(p*5.)-.5));
        }else b*=.65+.57*noise(p*12.);
    }
    if(style==1){
        vec2 p=(abs(n.y)>.65?pos.xz:abs(n.x)>.65?pos.zy:pos.xy)*repeatUV;
        float l=noise(p*.61),g=noise(p*3.2+l),d=noise(p*21.3);
        float h=l*.45+g*.32+d*.23;
        b*=.46+h;b=mix(b,vec3(.12,.17,.054)*(.53+d),accent*smoothstep(.47,.71,h+.12*n.y));
        n=normalize(n+vec3(noise(p*19.)-.5,noise(p*22.)-.5,d-.5)*.19);
    }
#endif
    vec3 projected=shadowPoint(pos+n*.042)*.5+.5;float vis=1.;
    if(maps.w>0. && all(lessThan(abs(projected-.5),vec3(.495)))){
        projected.z-=.00038;
        vec2 px=.63/vec2(textureSize(shadows,0));
        vis=.25*(texture(shadows,projected+vec3(px,0.))+texture(shadows,projected-vec3(px,0.))+
            texture(shadows,projected+vec3(px.x,-px.y,0.))+texture(shadows,projected+vec3(-px.x,px.y,0.)));
    }
    if(style==20){
        vec2 q=floor(pos.xz*vec2(4.,7.))/vec2(4.,7.);
        float wa=noise(q*vec2(.23,.62)+vec2(seconds*.16,seconds*.24));
        float wb=noise(q*vec2(.51,1.46)-vec2(seconds*.15,seconds*.41));
        float dist=distance(pos,eye),nearWeight=1.-smoothstep(19.,83.,dist);
        float ripple=(wa*.62+wb*.38-.5)*nearWeight;
        vec3 normal=normalize(n+vec3(wa-.5,0.,wb-.5)*(.21*nearWeight));
        vec3 ray=reflect(-v,normal);
        float rim=pow(1.-clamp(dot(normal,v),0.,1.),3.);
        float day=clamp(energy*.52,0.,1.);
        vec3 ocean=mix(vec3(.008,.164,.295),vec3(.018,.425,.436),accent);
        ocean=mix(ocean,vec3(.016,.282,.441),.36+.31*sin(pos.x*.088+pos.z*.047+seconds*.28));
        ocean*=1.+ripple*.77;
        vec3 skyTint=mix(horizon,zenith,clamp(ray.y,0.,1.));
        vec3 surface=mix(ocean,skyTint,.07+.42*rim);
        surface*=(.23+.77*day)*(.64+.36*vis);
        float glint=pow(clamp(dot(ray,sun),0.,1.),160.);
        surface+=sunlight*day*vis*glint*.95;
        surface+=vec3(.22,.55,.56)*smoothstep(.27,.385,ripple)*(.28+.72*day)*vis;
        vec3 vapor=mist*.9+sunlight*pow(max(dot(-v,sun),0.),12.)*.43;
        pixel=vec4(tone(mix(surface,vapor,1.-exp(-dist*fog))),1.);
        return;
    }
#ifndef BLOCK_ONLY
    if(style==3){
        vec2 p=pos.xz*vec2(.71,1.57)+seconds*.41;
        n=normalize(n+vec3(noise(p)-.5,0.,noise(p*2.)-.5)*.27);r=.21;
    }
#endif
    r=clamp(r,.09,1.);
    vec3 c=b*ambient*ao*(.51+.33*n.y)*(1.-.62*m);
    c+=brdf(n,v,sun,b,r,m)*sunlight*energy*vis*2.52;
    float cave=skyCycle.x>=0.&&dot(skyCycle.zw,skyCycle.zw)>.5?smoothstep(2.,14.,-pos.y):0.;
    c*=1.-cave*.56;
    if(skyCycle.x<0.){
        float d=distance(pos,eye);
        float cone=smoothstep(.76,.98,dot(-v,forward));
        float beam=cone*(1.-smoothstep(3.,18.,d))*smoothstep(3.,21.,-eye.y);
        vec2 q=pos.xz+pos.y*vec2(.49,.36);
        float phase=sin(q.x*2.1+seconds)+sin(q.y*1.78-seconds*.8)+sin(dot(q,vec2(2.9,1.4))+seconds*.42);
        float ripple=(1.-smoothstep(.04,.26,abs(phase)))*(1.-smoothstep(0.,24.,-pos.y));
        c+=b*vec3(.36,.83,1.)*(.3+.7*max(dot(n,v),0.))*(.09+beam*1.12+ripple*.39);
    }
    if(voxel&&accent==2.)c+=b*m*1.72;
    vec3 refl=sky(reflect(-v,n),r*8.);
    c+=min(refl,vec3(4.))*mix(vec3(.04),b,m)*ao*(1.-r*.85);
    for(int i=0;i<8;i++){
        if(i>=lights)break;
        vec3 delta=bulbs[i].xyz-pos;
        if(dot(delta,delta)>=bulbs[i].w*bulbs[i].w||dot(n,delta)<=0.)continue;
        float fall=max(0.,1.-length(delta)/bulbs[i].w);
        vec3 dir=normalize(delta);
        float cone=cones[i].w<-1.?1.:smoothstep(cones[i].w,min(1.,cones[i].w+.12),dot(-dir,cones[i].xyz));
        c+=brdf(n,v,dir,b,r,m)*colors[i]*fall*fall*6.*cone;
    }
#ifndef BLOCK_ONLY
    if(style==3)c=mix(c,min(refl,vec3(1.5)),.1+.6*pow(1.-max(0.,dot(n,v)),4.));
    if(style==7)c+=refl*pow(1.-clamp(dot(n,v),0.,1.),5.)*(1.-r)*.21*(.38+.62*vis);
    if(style==6){
        vec3 d=reflect(-v,n);
        vec2 q=normalize(d.xz+vec2(.00001));
        float ridge=.018+.105*noise(q*6.+pos.xz*.015)+.071*noise(q*33.+pos.xz*.083);
        vec2 local=pos.xz+q*13.;
        ridge+=.21*smoothstep(.43,.68,noise(local*.92)*.45+noise(local*3.62)*.3+noise(local*8.1)*.25);
        vec3 under=mix(vec3(.013,.016,.018),vec3(.119,.115,.106),clamp(-d.y,0.,1.));
        vec3 env=mix(under,sky(d,0.),smoothstep(ridge-.04,ridge+.04,d.y));
        c*=.48+.55*smoothstep(-.55,.24,d.y);
        env=mix(env,refl,smoothstep(.32,.78,d.y)*.61);
        c+=b*.034*noise(pos.xz*174.+pos.y*101.)*vis;
        env+=vec3(.4)*(1.-smoothstep(.008,.024,abs(d.y+.10)));
        c+=env*(.046+.79*pow(1.-clamp(dot(n,v),0.,1.),4.)+m*.24)*(.54+.46*vis);
    }
    if(style==5){
        float nl=dot(n,sun);
        float band=smoothstep(toon.x-toon.y,toon.x+toon.y,nl)*smoothstep(.08,.82,vis);
        vec3 dark=shadeTint.rgb*(.68+.32*smoothstep(-.58,-.36,nl))+ambient*shadeTint.a;
        vec3 key=mix(vec3(1.),sunlight,.47)*(.75+energy*.16);
        vec3 cel=b*mix(dark,key,band)*(.58+.42*ao);
        cel+=smoothstep(.965-.1*r,.982-.1*r,dot(n,normalize(v+sun)))*toon.z*band*mix(vec3(1.),b,m);
        cel+=rimTint.rgb*rimTint.a*smoothstep(.52,.92,1.-max(0.,dot(n,v)))*clamp(.55+nl,0.,1.);
        c=mix(c,cel,toon.w);
    }
    if(pass==3){if(dot(N,eye-pos)>=0.)discard;c=inkColor.rgb;}
#endif
    if(style==4)c=b;
    if(pass!=3)c+=b*emission;
    vec3 haze=mist*.9+sunlight*pow(max(dot(-v,sun),0.),12.)*.43;
    float density=mix(fog,.052,cave);
    haze=mix(haze,vec3(.008,.014,.031),cave);
    if(flightEnv.x>.001){haze=highCloud(-v,eye);density=.046*flightEnv.x;}
    pixel=vec4(tone(mix(c,haze,1.-exp(-distance(pos,eye)*density))),1.);
}
`;


const unit=a=>a.map(x=>x/Math.hypot(...a)),cross=(a,b)=>a.map((_,i)=>a[(i+1)%3]*b[(i+2)%3]-a[(i+2)%3]*b[(i+1)%3]);
const linear=hex=>[1,3,5].map(i=>(parseInt(hex.slice(i,i+2),16)/255)**2.2);
export async function graphics(canvas,mod,game,init,files){
    const gl=canvas.getContext("webgl2",{alpha:false,antialias:game.quality==="high"||!!game.circuit&&game.quality!=="low"});
    if(!gl)throw Error("WebGL 2 is required");
    const program=gl.createProgram(),w=game.world, T=gl.TEXTURE_2D;
    // Only omit branches when every material is covered. A custom material
    // in a block project must still select the general-purpose shader.
    const blockOnly=game.blocks&&init.materials.every(m=>[0,4,18,19,20].includes(m.style));
    const surface=blockOnly?fragment.replace("#version 300 es","#version 300 es\n#define BLOCK_ONLY"):fragment;
    const parallel=gl.getExtension("KHR_parallel_shader_compile");
    for(const [type,src] of [[gl.VERTEX_SHADER,vertex],[gl.FRAGMENT_SHADER,surface]]){
        const shader=gl.createShader(type);gl.shaderSource(shader,src);gl.compileShader(shader);
        if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(shader));
        gl.attachShader(program,shader);
    }
    gl.linkProgram(program);
    // Yield while the driver links the fragment shader, including on a cold
    // shader cache. Browsers without the extension use the normal status query.
    if(parallel){
        gl.flush();
        while(!gl.isContextLost()&&!gl.getProgramParameter(program,parallel.COMPLETION_STATUS_KHR))
            await new Promise(resolve=>setTimeout(resolve,16));
    }
    if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
    gl.useProgram(program);
    const uniforms=new Map(), loc=k=>{
        if(!uniforms.has(k))uniforms.set(k,gl.getUniformLocation(program,k));
        return uniforms.get(k);
    };
    const f=(k,v)=>gl.uniform1f(loc(k),v),i=(k,v)=>gl.uniform1i(loc(k),v),v=(k,a)=>gl.uniform3fv(loc(k),a);
    const baseSun=unit(w.sun||[.42,.3,-1]),blend3=(a,b,t)=>a.map((x,j)=>x+(b[j]-x)*t);
    function setLight(dir){
        const axis=unit(cross(Math.abs(dir[1])>.99?[1,0,0]:[0,1,0],dir)),y=cross(dir,axis);
        v("sun",dir);
        gl.uniformMatrix3fv(loc("lightSpace"),false,dir.flatMap((s,j)=>[axis[j],y[j],s]));
    }
    i("planetCount",4);
    f("exposure",w.exposure??1);f("envPower",w.environment?(w.ibl??1):0);
    const textures=new Map();
    function make(key){
        const t=gl.createTexture();textures.set(key,t);gl.bindTexture(T,t);return t;
    }
    make("");gl.texImage2D(T,0,gl.RGBA,1,1,0,gl.RGBA,gl.UNSIGNED_BYTE,new Uint8Array([255,255,255,255]));
    gl.texParameteri(T,gl.TEXTURE_MIN_FILTER,gl.LINEAR);
    for(const [key,[p,n]] of Object.entries(init.embedded))files.set(key,mod.HEAPU8.slice(p,p+n));
    for(const name of new Set([w.environment,...init.materials.flatMap(m=>[m.albedo,m.normal,m.orm])])){
        if(!name)continue;
        const img=new Image(),url=URL.createObjectURL(new Blob([files.get(name)]));
        img.src=url;await img.decode();make(name);
        gl.texImage2D(T,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,img);
        gl.generateMipmap(T);URL.revokeObjectURL(url);
    }
    ["albedo","normals","orm","environmentMap","shadows"].forEach((s,j)=>i(s,j));
    const bind=(j,t)=>{gl.activeTexture(gl.TEXTURE0+j);gl.bindTexture(T,t)};
    const dim=game.quality==="high"?2048:game.quality==="low"?512:1024;
    const shadow=make(null),fb=gl.createFramebuffer();
    gl.texStorage2D(T,1,gl.DEPTH_COMPONENT24,dim,dim);
    gl.texParameteri(T,gl.TEXTURE_MIN_FILTER,gl.LINEAR);
    gl.texParameteri(T,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE);
    gl.bindFramebuffer(gl.FRAMEBUFFER,fb);gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.DEPTH_ATTACHMENT,T,shadow,0);
    gl.drawBuffers([gl.NONE]);gl.readBuffer(gl.NONE);
    if(gl.checkFramebufferStatus(gl.FRAMEBUFFER)!==gl.FRAMEBUFFER_COMPLETE)throw Error("Shadow framebuffer");
    // Use a second complete depth texture while rendering to the shadow atlas.
    const blank=make(false);
    gl.texStorage2D(T,1,gl.DEPTH_COMPONENT24,1,1);
    gl.texParameteri(T,gl.TEXTURE_MIN_FILTER,gl.NEAREST);gl.texParameteri(T,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE);
    bind(0,textures.get(""));bind(3,textures.get(w.environment||""));
    // The baked terrain maps are 24-bit BMPs. Other textures can have
    // alpha cutouts and placement previews use partial coverage.
    const terrain=init.materials.map(m=>m.style===18&&m.opacity===1&&m.albedo.startsWith("@terrain/"));
    const solid=init.materials.map((m,id)=>terrain[id]||(!m.albedo&&m.opacity===1));
    const SHADOW=1,SKY=2,OUTLINE=3,CONTACT=5,PREPASS=6;
    let cache=[],streams=[];
    const attr=(id,n,stride,off,div)=>{
        gl.enableVertexAttribArray(id);gl.vertexAttribPointer(id,n,gl.FLOAT,false,stride,off);gl.vertexAttribDivisor(id,div);
    };
    function release(j){
        const old=cache[j];if(!old)return;
        gl.deleteBuffer(old.v);gl.deleteBuffer(old.i);cache[j]=null;
    }
    let climate="",lightKey="";
    function render(r){
        const cycle=r.state?.voyage?r.state:null,deep=!!(r.immersed??r.state?.underwater);
        const night=cycle?.skyNight||0,gold=cycle?.skyGlow||0;
        const east=cycle?.skyEast||0,altitude=cycle?.skyAltitude||0;
        const blend=r.state?.spaceBlend||0;
        gl.uniform4f(loc("flightEnv"),r.state?.cloudDepth||0,blend,r.state?.warpFX||0,r.frame/60);
        if(blend>0){
            gl.uniform4f(loc("flightGuide"),r.state.focusPlanet,r.state.route,r.state.nearPlanet,1.18/Math.max(1,canvas.height));
            for(let n=0;n<4;n++)gl.uniform4fv(loc("worlds["+n+"]"),r.state["planet"+n]);
        }
        const directionKey=[east,altitude,deep,blend].join("/");
        if(lightKey!==directionKey){
            lightKey=directionKey;
            gl.uniform4f(loc("skyCycle"),deep?-1:night,gold,east,altitude);
            const key=unit([east*(1-2*night),.12+.84*Math.abs(altitude),-.42]);
            setLight(cycle?unit(blend3(key,baseSun,blend)):baseSun);
        }
        const water=deep?Math.round((r.seaShade||0)*128)/128:0;
        const next=[!!cycle,deep,water,Math.round(night*512),Math.round(gold*512),blend].join("/");
        if(next!==climate){
            climate=next;
            canvas.classList.toggle("submerged",deep);
            const tint=(day,warm,cool)=>blend3(blend3(linear(day),linear(warm),gold),linear(cool),night);
            const fog=cycle?Math.min(w.fog??.008,.0047):(w.fog??.008);
            const ocean=(a,b)=>blend3(linear(a),linear(b),water);
            f("fog",(1-blend)*(deep?.056+.038*water:fog+(.0085-fog)*night));
            f("energy",2.4*blend+(1-blend)*(w.energy??2)*(1-.83*night)*(1-.33*gold)*(deep?.32-.26*water:1));
            const sunColor=w.sunlight||"#ffdfae";
            v("sunlight",deep?ocean("#7ccae6","#1c4f80"):blend3(tint(sunColor,"#ffa65e","#789ad5"),linear(sunColor),blend));
            v("horizon",deep?ocean("#116383","#061331"):tint(w.horizon||"#ffc88f","#ff9371","#294764"));
            v("zenith",deep?ocean("#4299ad","#123965"):tint(w.zenith||"#1e628c","#52539b","#07172f"));
            v("mist",deep?ocean("#206e8a","#061331"):tint(w.mist||"#92b2c9","#e79d82","#1a3751"));
            const ambient=deep?ocean("#69c5df","#5890d5"):tint(w.ambient||"#b8d2ec","#e3bdc9","#89a9dc");
            const fill=deep?.64-.19*water:(w.fill??.79)*(1-night)+.48*night;
            v("ambient",blend3(ambient.map(x=>x*fill),linear("#95b4ee").map(x=>x*.61),blend));
        }
        const mem=mod.HEAPU8;
        r.meshes.forEach(([version,p,len,index,n,skin],j)=>{
            if(cache[j]?.version!==version){
                release(j);if(!version)return;
                const rec=cache[j]={version,v:gl.createBuffer(),i:gl.createBuffer(),n};
                gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,rec.i);
                gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,mem.subarray(index,index+n*4),gl.STATIC_DRAW);
                gl.bindBuffer(gl.ARRAY_BUFFER,rec.v);
                gl.bufferData(gl.ARRAY_BUFFER,mem.subarray(p,p+len*32),skin?gl.DYNAMIC_DRAW:gl.STATIC_DRAW);
            }else if(skin){
                gl.bindBuffer(gl.ARRAY_BUFFER,cache[j].v);gl.bufferSubData(gl.ARRAY_BUFFER,0,mem.subarray(p,p+len*32));
            }
        });
        // Shadow, depth and colour passes all read the same matrix stream.
        // Rebind only when a draw slot changes geometry or the mesh is rebuilt.
        let denseGround=false;
        r.draw.forEach(([mesh,mat,p,n],j)=>{
            if(!n)return;
            if(terrain[mat]&&n>=512)denseGround=true;
            const s=streams[j]??={buffer:gl.createBuffer(),vao:gl.createVertexArray()};
            gl.bindBuffer(gl.ARRAY_BUFFER,s.buffer);
            gl.bufferData(gl.ARRAY_BUFFER,mem,gl.STREAM_DRAW,p,n*48);
            const b=cache[mesh];
            if(s.mesh===b)return;
            gl.bindVertexArray(s.vao);
            gl.bindBuffer(gl.ARRAY_BUFFER,b.v);
            attr(0,3,32,0,0);attr(1,3,32,12,0);attr(2,2,32,24,0);
            gl.bindBuffer(gl.ARRAY_BUFFER,s.buffer);
            for(let k=0;k<4;k++)attr(k+3,3,48,k*12,1);
            gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,b.i);
            s.mesh=b;
        });
        gl.bindVertexArray(null);
        let tan=Math.tan(r.fov*Math.PI/360);
        if(game.circuit){
            const aspect=canvas.width/canvas.height;
            const preview=r.state.phase==="ready"||r.state.phase==="finish";
            // Keep the entire vehicle in the frame when rotating a phone.
            tan*=Math.max(1,Math.min(preview?3.6:1.85,(preview?1.71:.97)/aspect));
        }
        gl.uniform2f(loc("tangent"),tan*canvas.width/canvas.height,tan);
        for(const key of ["forward","eye","right","up"])v(key,r[key]);
        f("farClip",r.far);f("seconds",r.frame/60);
        v("lightCenter",r.eye.map((a,j)=>a+r.forward[j]*18));
        i("lights",r.lights.length);
        r.lights.forEach(([pos,col,range,dir,cos],j)=>{
            gl.uniform4f(loc("bulbs["+j+"]"),...pos,range);
            gl.uniform4f(loc("cones["+j+"]"),...dir,cos);
            v("colors["+j+"]",col);
        });
        const casting=w.shadows!==false;
        const t=w.toon||{};
        gl.uniform2f(loc("pixelStep"),1/canvas.width,1/canvas.height);
        gl.uniform4f(loc("toon"),t.edge??.12,t.softness??.055,t.highlight??.23,t.mix??.94);
        gl.uniform4f(loc("shadeTint"),...linear(t.shade||"#938bc4"),t.bounce??.14);
        gl.uniform4f(loc("inkColor"),...linear(t.ink||"#251d37"),t.outline??1.3);
        gl.uniform4f(loc("rimTint"),...linear(t.rimColor||"#ffe0b0"),t.rim??.42);
        function batches(pass=0){
            i("pass",pass);
            if(pass===PREPASS)i("style",0);
            r.draw.forEach(([id,mat,p,n,cast],j)=>{
                if(!n||(pass===SHADOW&&!cast))return;
                const m=init.materials[mat],b=cache[id];
                // Only repeat large groups of simple solids (at most a box).
                if(pass===PREPASS&&(!solid[mat]||n<16||b.n>36))return;
                if(pass===OUTLINE&&m.style!==5)return;
                if((m.style===10||m.style===11)!==(pass===CONTACT))return;
                if(pass!==PREPASS){i("style",m.style);f("accent",m.accent);}
                if(pass!==SHADOW&&pass!==PREPASS){
                    v("base",m.base);f("metal",m.metal);f("rough",m.rough);
                    f("opacity",m.opacity);f("emission",m.glow);f("repeatUV",m.scale);
                    const names=[m.albedo,m.normal,m.orm];
                    names.forEach((name,k)=>bind(k,textures.get(name)));
                    gl.uniform4f(loc("maps"),...names.map(x=>x?1:0),casting?1:0);
                }
                gl.bindVertexArray(streams[j].vao);
                gl.drawElementsInstanced(gl.TRIANGLES,b.n,gl.UNSIGNED_INT,0,n);
            });
            gl.bindVertexArray(null);
        }
        gl.enable(gl.DEPTH_TEST);
        if(casting){
            bind(4,blank);
            gl.bindFramebuffer(gl.FRAMEBUFFER,fb);gl.viewport(0,0,dim,dim);gl.clear(gl.DEPTH_BUFFER_BIT);batches(SHADOW);
        }
        bind(4,shadow);
        gl.bindFramebuffer(gl.FRAMEBUFFER,null);gl.viewport(0,0,canvas.width,canvas.height);
        gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
        if(blockOnly&&denseGround){
            // Fill depth with cheap silhouettes before sampling the buried
            // layers. Bias away so the original LESS test still decides ties.
            gl.colorMask(false,false,false,false);
            gl.enable(gl.POLYGON_OFFSET_FILL);gl.polygonOffset(0,2);
            batches(PREPASS);
            gl.disable(gl.POLYGON_OFFSET_FILL);
            gl.colorMask(true,true,true,true);
        }
        // The sky triangle has depth 1. Draw into the gaps after opaque
        // blocks, before translucent outlines and contact decals.
        if(blockOnly)batches();
        gl.depthFunc(gl.LEQUAL);gl.depthMask(false);
        i("pass",SKY);gl.drawArrays(gl.TRIANGLES,0,3);
        gl.depthMask(true);gl.depthFunc(gl.LESS);
        if(!blockOnly)batches();
        if(t.outline!==0&&init.materials.some(m=>m.style===5))batches(OUTLINE);
        if(init.materials.some(m=>m.style===10||m.style===11)){
            gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);
            gl.depthMask(false);batches(CONTACT);
            gl.depthMask(true);gl.disable(gl.BLEND);
        }
        if(gl.isContextLost())throw Error("WebGL context lost");
    }
    function clear(){
        streams.forEach(s=>{
            gl.deleteVertexArray(s.vao);
            gl.deleteBuffer(s.buffer);
        });
        streams.length=0;
        cache.forEach((_,j)=>release(j));
    }
    return {render,clear,error:()=>gl.getError()};
}
