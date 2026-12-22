uniform float craftReach;
// Avoid the expensive per-pixel reflections, procedural water and BRDF on mobile.
void main(){
    if(pass==1||pass==6){pixel=vec4(1.);return;}
    if(pass==2){
        vec3 d=normalize(forward+uv.x*tangent.x*right+uv.y*tangent.y*up);
        vec3 c=mix(horizon,zenith,sqrt(clamp(d.y*1.4,0.,1.)));
        if(flightEnv.y>.001)c=mix(c,outerSpace(d),flightEnv.y);
        else if(skyCycle.x>=0.){
            float sunDot=max(0.,dot(sun,d));
            c+=sunlight*(.19*sunDot*sunDot+.003/(1.003-sunDot)+5.*smoothstep(.9991,.9995,sunDot));
            if(d.y>.015){
                vec2 p=d.xz/(d.y+.06)*vec2(2.5,5.)+seconds*.005;
                c=mix(c,sunlight,smoothstep(.57,.71,noise(p)*.75+noise(p*2.)*.25)*.44*smoothstep(.02,.2,d.y));
            }
        }
        pixel=vec4(tone(c),1.);return;
    }
    vec3 delta=pos-eye,n=N;
    if(dot(n,delta)>0.)n=-n;
    float dist=length(delta);
    vec3 b=base;
    if(maps.x>.5){
        vec4 texel=texture(albedo,uv*repeatUV);
        b*=texel.rgb*texel.rgb;
    }
    if(opacity<.999&&opacity<hash(floor(gl_FragCoord.xy)))discard;
    float light=max(0.,dot(n,sun));
    if(maps.w>.5&&light>0.){
        vec3 q=shadowPoint(pos+n*.055)*.5+.5;
        if(all(lessThan(abs(q-.5),vec3(.495))))light*=texture(shadows,q-vec3(0.,0.,.00052));
    }
    vec3 c=b*(ambient*(.63+.25*n.y)+sunlight*(.76*energy*light)+.058);
    if(style==4)c=b;
    if(style==20)c=mix(vec3(.012,.23,.39),vec3(.025,.43,.48),accent)*(.38+.36*energy);
    if(style==18&&accent==2.)c+=b*metal*1.72;
    c+=b*emission;
    if(lights>0){
        for(int j=0;j<2;j++){
            if(j>=lights)break;
            vec3 offset=bulbs[j].xyz-pos;
            float fall=max(0.,1.-length(offset)/max(.01,bulbs[j].w));
            c+=b*colors[j]*fall*fall*max(0.,dot(n,normalize(offset)))*1.7;
        }
    }
    if(skyCycle.x<0.)c+=b*vec3(.24,.58,.75)*max(0.,1.-dist*.065);
    float haze=1.-1./(1.+dist*fog);
    if(craftReach>0.)haze=max(haze,smoothstep(.68,1.04,dot(delta,forward)/craftReach));
    pixel=vec4(tone(mix(c,mix(mist,horizon,.38),haze)),1.);
}
