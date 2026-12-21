// World-locked UVs allow a 10 km view and a footprint-sized view to
// agree without a separate city model. IDs follow ain::Finish.
struct Coat {
    float3 color,normal;
    float roughness,metal,ambient,glow,wet;
};
struct Tile { float3 albedo;float3 normal;float3 arm; };
Tile materialAt(texture2d_array<float> library,int i,float2 uv,float lod) {
    constexpr sampler wrap(coord::normalized,address::repeat,filter::linear,mip_filter::linear);
    return {pow(library.sample(wrap,uv,3*i,level(lod)).rgb,float3(2.2f)),
            library.sample(wrap,uv,3*i+1,level(lod)).rgb*2.f-1,
            library.sample(wrap,uv,3*i+2,level(lod)).rgb};
}
Coat paint(texture2d_array<float> library,float3 pos,float3 n,float3 rayDir,
           float tone,int kind,float px,constant Lens& u){
    float3 ax=abs(n);
    float3 tangent=ax.z>.64f?float3(1,0,0):ax.x>ax.y?float3(0,sign(n.x),0):float3(-sign(n.y),0,0);
    float3 bitangent=ax.z>.64f?float3(0,sign(n.z),0):float3(0,0,1);
    float2 uv=float2(dot(pos,tangent),dot(pos,bitangent));
    float3 pigment=float3(1.f);
    int slot=1;
    float span=4.30f,normalScale=.53f,surfaceWeight=.68f,metal=.01f,glow=0.f,wet=0,ao=.97f;
    float rough=.67f,broad=field(pos.xy*.092f+pos.z*.034f);
    float flecks=field(pos.xy*.86f+pos.z*.395f);
    switch(kind){
        case 1: { // cut limestone setts after a short rain
            slot=0;span=3.34f;surfaceWeight=.64f;normalScale=.256f;uv.y*=1.32f;
            float radius=length(pos.xy-float2(0,-4800));
            float porch=1-smoothstep(39.f,43.f,radius);
            float avenue=(1-smoothstep(0.f,8.f,abs(pos.x)))*(1.f-smoothstep(-4711.f,-4701.f,pos.y));
            float market=saturate(1-abs(pos.x-66.f)*.22f)*.59f;
            float film=saturate(max(max(porch,market),avenue));
            if(pos.y> -4697.f && abs(pos.x)<40.f) film=.024f;
            wet=film*(.07f+.88f*smoothstep(.36f,.72f,.63f*field(uv*.35f)+.27f*field(uv*.88f)+.10f*flecks));
            if(pos.y>0)wet=0;
            pigment=float3(.39,.332,.283)*mix(.97f,.67f,wet);
            rough=mix(.82f,.18f,wet);
            if(length(pos.xy-float2(0,-4667))<31.f)pigment=float3(.153,.167,.19);
            if(pos.y> -4502.f){
                float path=smoothstep(4.f,10.f,abs(pos.x)+4.6f*(broad-.5));
                if(pos.y>4640.f)path*=1-smoothstep(4640.f,4677.f,pos.y);
                if(pos.y>=4674.f){slot=5;path=0.f;}
                if(pos.y<4674.f)slot=path>.69f?4:7;
                pigment=mix(float3(.561,.437,.276),float3(.144,.28,.043),path);
            }
            break;
        }
        case 2: pigment=float3(.576,.471,.347);span=4.83;surfaceWeight=.68;normalScale=.47;
                if(pos.z>108.3f){
                    pigment=float3(.839,.746,.598);
                    if(abs(pos.z-108.6f)<.01f){
                        float dist=length(pos.xy-float2(0,4953));
                        float outside=smoothstep(10.44f,11.33f,dist+2*(broad-.5f))*smoothstep(3.97f,7.5f,abs(pos.x));
                        pigment=mix(pigment,float3(.116,.233,.077),outside);
                        if(outside>.53f){slot=4;span=5.3;normalScale=.87f;}
                    }
                }
                if(ax.z<.48){float damp=1.f-smoothstep(.27f,2.73f,pos.z+broad*.9f);
                    pigment=mix(pigment,pigment*float3(.43,.46,.41),damp*.72);}
                break;
        case 3:{ // long, brushed courses on the lower and upper iron rings
            slot=2;span=257.;normalScale=.27f;metal=.71;rough=.42;
            float angle=atan2(pos.y,pos.x);
            uv=float2(4622.f*angle,pos.z);
            if(ax.z>.72f)uv=pos.xy;
            float q=field(float2(angle*139.f,pos.z*.0020f));
            float veining=field(float2(angle*532.f,pos.z*.009f));
            float mass=field(float2(angle*9.65f,pos.z*.00085f));
            float runoff=.48f+.32f*mass+.21f*q+.20f*veining;
            pigment=mix(float3(.136,.174,.222),float3(.172,.255,.256),smoothstep(.62f,.82f,q))*runoff;
            float joint=abs(fract(uv.x*.0044f)-.5f);
            pigment*=.83f+.17f*smoothstep(0.f,.018f,joint);
            if(pos.z<0.f)pigment*=float3(1.11,.93,.77);
            if(tone<.20f)pigment*=.19f;
            surfaceWeight=.39f;break;
        }
        case 4:slot=3;span=515;normalScale=.81;surfaceWeight=.72;rough=.9;
               pigment=mix(float3(.121,.148,.181),float3(.195,.218,.204),broad);break;
        case 5:slot=4;span=10.7;normalScale=.86;surfaceWeight=.74;
               pigment=mix(float3(.115,.24,.067),float3(.462,.587,.119),broad)*.72;rough=.87;break;
        case 6:slot=5;span=4.53;normalScale=.68;surfaceWeight=.79;rough=.73;
               pigment=float3(.65,.525,.387);break;
        case 7:slot=6;span=1.96;normalScale=.33;surfaceWeight=.86;rough=.64;
               pigment=float3(.565,.293,.135);break;
        case 8:slot=7;span=5.1;surfaceWeight=.62;normalScale=.82;rough=.76;
               pigment=float3(.579,.471,.321);if(pos.y>4580.f)pigment=float3(.576,.428,.259);break;
        case 9:slot=2;span=5.76;surfaceWeight=.27;normalScale=.21;metal=.65;rough=.45;
               pigment=float3(.062,.109,.148);break;
        case 10:slot=5;span=3.21;normalScale=.59;rough=.58;surfaceWeight=.49;
                pigment=mix(float3(.413,.119,.071),float3(.245,.109,.087),broad);
                if(tone<.284)pigment*=float3(.48,.84,1.44);
                break;
        case 11:slot=2;span=1.85;surfaceWeight=.35;metal=.76;rough=.29;
                pigment=float3(.851,.484,.159);normalScale=.21;break;
        case 12:slot=2;surfaceWeight=.0;metal=.51;rough=.11;normalScale=0;glow=.84f;
                pigment=float3(.043,.779,1.607);break;
        case 13:surfaceWeight=0;glow=2.08f;normalScale=0;rough=.27;
                pigment=float3(1.78,.89,.241);break;
        case 14:slot=4;span=2.5;normalScale=.98f;rough=.85f;surfaceWeight=.657f;
                pigment=mix(float3(.038,.153,.058),float3(.238,.402,.091),broad)*1.23;break;
        case 15:slot=3;span=6;surfaceWeight=0;wet=1;rough=.10f;normalScale=.077;
                pigment=float3(.062,.429,.496);break;
        case 16:slot=2;span=3.27f;metal=.62;rough=.42;normalScale=.18;surfaceWeight=.38;
                pigment=float3(.089,.113,.134);break;
        case 17:slot=2;span=92;metal=.51f;surfaceWeight=.42;rough=.33;normalScale=.33;
                pigment=float3(.58,.087,.043);break;
        case 18:slot=2;span=1.47;metal=.63;surfaceWeight=.23;rough=.30;normalScale=.18;
                pigment=float3(.88,.565,.213);break;
        case 19:slot=5;span=56;normalScale=.05;surfaceWeight=.07;break;
        case 20:slot=6;span=1.55;normalScale=.16;surfaceWeight=.16;rough=.94;
                pigment=float3(.118,.265,.346);break;
        case 21:slot=3;span=5.06;normalScale=.67;rough=.84;surfaceWeight=.79;
                pigment=pos.z>108.f?mix(float3(.226,.254,.229),float3(.463,.427,.361),broad):float3(.441,.394,.344);
                if(pos.z>108.f)pigment*=.85+.25*field(pos.xy*.16f+pos.z*.78f);
                break;
        case 22:slot=5;span=4.55;normalScale=.42;surfaceWeight=.61f;rough=.73;
                pigment=float3(.374,.408,.445);break;
        case 23:slot=2;span=106;metal=.7;normalScale=.21;surfaceWeight=.40;rough=.37;
                pigment=float3(.433,.316,.197);break;
        case 24:slot=3;span=.50;surfaceWeight=.12;rough=.41f;normalScale=.065;
                pigment=mix(float3(.717,.053,.019),float3(.807,.525,.095),flecks);break;
        case 25:slot=2;span=1.71;metal=.37;surfaceWeight=.14;normalScale=.113;rough=.29;
                pigment=float3(.10,.162,.189);glow=(field(float2(floor(pos.x*.26f)+floor(pos.y*.24f),floor(pos.z*.33f)))>.74f)?1.74f:0.f;
                if(glow>0)pigment=float3(1.32,.613,.117);
                break;
        case 26:slot=4;span=2.12;normalScale=.88;rough=.87;surfaceWeight=.52;
                pigment=mix(float3(.084,.262,.087),float3(.642,.577,.091),broad);break;
        case 27:slot=2;span=3.31;normalScale=.15;surfaceWeight=.39;rough=.38;metal=.61;
                pigment=float3(.353,.245,.121);break;
        case 30:slot=6;span=2.31;rough=.91;normalScale=.64;surfaceWeight=.91;
                pigment=float3(.32,.211,.103);break;
        default:slot=1;span=3.21;surfaceWeight=.46;normalScale=.29;rough=.75;break;
    }
    if(kind>=32 && kind<=lastDye){
        pigment=tint[kind].rgb;
        glow=tint[kind].w;metal=metalness[kind];
        slot=3;span=1.87f;rough=.754f;normalScale=.31f;surfaceWeight=.231f;
        if(kind==32||kind==33||kind==34){slot=4;span=.99f;surfaceWeight=.49f;normalScale=.64f;}
        if(kind==37){span=.081;rough=.257;normalScale=.117;surfaceWeight=.126;
            pigment+=float3(.081,.036,.006)*saturate(field(pos.xz*64.f));}
        if(kind==38){span=.12;normalScale=.21;surfaceWeight=.077;}
        if(kind==39||kind==42){slot=6;span=.48f;normalScale=.39f;}
        if(kind==41||kind==43||kind==61){slot=2;span=.76;rough=.23;normalScale=.21;}
        if(kind==54){slot=7;span=2.38;surfaceWeight=.64;normalScale=.47;}
        if(kind==68||kind==69){slot=6;span=.68;normalScale=.55;surfaceWeight=.64f;}
        if(glow>.1){normalScale=.05;surfaceWeight=.02;}
    }
    float slope=max(.24f,abs(dot(n,rayDir)));
    float lod=clamp(log2(1024.f*px/span/slope)+.14f,0.f,10.f);
    Tile t=materialAt(library,slot,uv/span,lod);
    float3 tex=t.albedo;
    float luminance=dot(tex,float3(.245,.647,.108));
    float expectation[8]={.33,.469,.35,.477,.171,.094,.175,.30};
    float3 natural=mix(float3(luminance),tex,.29f);
    float3 modulation=clamp(natural/expectation[slot],float3(.14),float3(2.18));
    float3 color=pigment*mix(float3(1),modulation,surfaceWeight);
    float3 bump=(t.normal.x*tangent+t.normal.y*bitangent)*normalScale;
    bump*=1.f-smoothstep(6.f,10.f,lod);
    bump-=n*dot(bump,n);
    n=normalize(n+bump);
    rough=clamp(rough*(.73f+.47f*t.arm.y),.083f,1.f);
    ao*=mix(1.f,t.arm.r,.76f*surfaceWeight);
    return {color*clamp(tone*1.43f,.245f,1.22f),n,rough,metal,ao,glow,wet};
}
float3 reflectance(float3 n,float3 view,float3 l,Coat c,float visibility){
    float3 h=normalize(view+l);
    float nl=saturate(dot(n,l)),nv=max(.035f,dot(n,view));
    float nh=saturate(dot(n,h)),vh=saturate(dot(view,h));
    float a=max(.049f,c.roughness*c.roughness),a2=a*a;
    float f=1.f+nh*nh*(a2-1.f);
    float D=a2/(3.141593f*f*f+.00001f);
    float g=(c.roughness+1.f)*(c.roughness+1.f)/8;
    float G=1.f/(mix(nl,1.f,g)*mix(nv,1.f,g)+.00001f);
    float3 ref=mix(float3(.042),c.color,c.metal);
    float3 F=ref+(1.f-ref)*pow(1-vh,5.f);
    return min(float3(4),D*G*F*.25f)*nl*visibility;
}
float3 aerialSky(float3 dir,constant Lens& u){
    float3 s=sky(dir,u);
    float cloud=smoothstep(.006f,.50f,s.r-.33f*s.b);
    s=mix(s*float3(.42,.81,1.23),s*(1.23f+.24f*dir.z),cloud);
    float3 steel=mix(s,float3(dot(s,float3(.29,.65,.06))),.53f)*float3(.91,.93,.985);
    float rain=(1.f-u.params.x)*(1.f-u.params.y)*.85f;
    s=mix(s,steel,rain);
    return mix(s,s*float3(1.23,.94,.83),u.params.x);
}
// The first stone is two six-sided cones sharing a belt. Intersect its
// actual cutting planes so internal reflections move when the viewer moves.
float3 quartzExit(float3 point,float3 dir,thread float3& normal){
    float best=7.f;
    float apothem=.86f*.8660254038f;
    for(int k=0;k<6;k++){
        float a=(float(k)+.5f)*1.04719755f;
        float2 out=float2(cos(a),sin(a));
        for(int j=0;j<2;j++){
            float3 plane=float3(out,j==0?apothem/1.19f:-(apothem-.0138564f)/1.91f);
            float inc=dot(dir,plane);
            float t=(apothem-dot(point,plane))/max(inc,.00001f);
            if(inc>.0001f && t>.0002f && t<best){
                normal=normalize(plane);
                best=t;
            }
        }
    }
    return point+dir*best;
}
float3 prism(float3 pos,float3 rayIn,float3 geom,constant Lens& u){
    float3 local=pos-float3(0,-4800,3.78);
    float3 surface=local;
    float3 q=refract(rayIn,geom,1.f/1.488f);
    float3 normal=geom;
    float3 core=float3(0);
    float total=0;
    float3 through=-geom;
    for(int k=0;k<4;k++){
        float3 prev=surface;
        surface=quartzExit(prev,q,normal);
        float len=length(prev-surface);
        total+=len;
        float closest=clamp(dot(-prev,q),0.f,len);
        float3 m=prev+q*closest;
        float centerDistance=length(float3(m.xy,m.z*.48f));
        float3 glow=float3(.062f,.838f,1.53f);
        core+=glow*(.049f+.91f*exp(-centerDistance*6.f))*min(1.f,len);
        float3 escape=refract(q,-normal,1.488f);
        if(dot(escape,escape)>.5f){through=escape;break;}
        q=reflect(q,normal);
        through=q;
    }
    float fresnel=.043f+.94f*pow(1.f-saturate(dot(-geom,rayIn)),4.6f);
    float3 reflected=reflect(rayIn,geom);
    float3 above=aerialSky(through,u);
    float3 away=aerialSky(reflected,u);
    float2 slab=surface.xy+through.xy*(surface.z+3.75f)/max(.08f,-through.z);
    float floorLight=.18f+.24f*field(slab*.447f);
    float3 ground=mix(float3(.83,.62,.34),float3(.38,.474,.563),smoothstep(1.43f,1.81f,length(slab)))*floorLight;
    float3 view=mix(ground,above*1.28f,smoothstep(.06f,.31f,through.z));
    float sun=saturate(dot(through,u.sun.xyz));
    float flare=pow(sun,46.f)+.39f*pow(sun,7.f);
    float3 absorption=exp(-float3(2.55f,.494f,.14f)*min(5.f,total));
    float3 fray=core+view*absorption+float3(.011,.118,.28)+float3(1.03,1.58,1.63)*flare;
    // Frosted arrises at the junction of neighbouring cuts.
    float phi=atan2(local.y,local.x)/1.04719755f;
    float lineDist=min(abs(local.z),length(local.xy)*abs(round(phi)-phi));
    float girdle=1.f-smoothstep(.0027f,.013f,lineDist);
    float3 color=mix(fray,away,fresnel)+float3(.78f,1.78f,2.86f)*girdle*.81f;
    return color+float3(.26,.78,.96)*(.046f+.031f*sin(u.lightX.w*1.63f+local.z*3.f));
}
float3 wetReflection(float2 uv,float3 n,float3 dir,float3 plane,float px,Coat c,constant Lens& u,
                     texture2d<float> mirror){
    constexpr sampler filterMip(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);
    float3 refl=reflect(dir,n);
    float2 ripple=float2(n.x+.36f*n.y,n.y);
    float2 sampleUV=uv+ripple*(c.wet==1.f?.27f:(.010f+.047f*c.roughness));
    float4 reflection=mirror.sample(filterMip,sampleUV,level(1.1f+c.roughness*4.1f));
    float3 skyColor=aerialSky(refl,u);
    return reflection.rgb+skyColor*(1-saturate(reflection.a));
}
float3 lightScene(float3 pos,float3 d,float3 n,float tone,int kind,
                  float ao,float vis,float px,float2 uv,constant Lens& u,
                  texture2d_array<float> library,texture2d<float> mirror){
    Coat c=paint(library,pos,n,d,tone,kind,px,u);
    float3 v=-d,l=u.sun.xyz;
    if(kind==15){
        float time=u.lightX.w;
        float x=pos.x+pos.y*.22;
        float y=pos.y-pos.x*.11;
        float reach=1.f-smoothstep(.081f,.45f,px);
        float2 ripples=float2(cos(.25*x+.81*time)+.52*sin(x*.66-y*.76+time*.91),
                               sin(y*.91+x*.17-.69*time)+.73*sin(y*1.12+x*.68+time*1.14));
        ripples+=reach*float2(.31*cos(x*3.6+y*1.92+time*1.7),.49*sin(y*4.54-x*2.68-time*2.28));
        if(tone<.33f){
            float2 root=pos.xy*3.17f;
            float2 cell=floor(root);
            float id=field(cell+7.27f);
            float phase=fract(time*(1.3f+id)+id*17.f);
            float2 radial=fract(root)-.5f;
            float k=(length(radial)-phase*.43f)*43.f;
            float drop=sin(k)*exp(-abs(k)*.33f)*(1.f-phase)*u.storm.y;
            ripples=.13f*ripples+radial*drop*8.f;
        }
        c.normal=normalize(float3(ripples*float2(.032,.047),1));
        c.roughness=.164f;
    }
    float nl=saturate(dot(l,c.normal));
    float3 daylight=mix(float3(1.41,1.30,1.13),float3(2.08,1.39,.844),u.params.x);
    float nv=saturate(dot(v,c.normal));
    float3 hemisphere=mix(float3(.24,.198,.163),float3(.362,.509,.713),.5f+.5f*c.normal.z);
    float3 amb=hemisphere*(.593f+.17f*c.normal.y)*pow(ao,1.46f)*c.ambient;
    // The haze under a gallery is cooler than the sun through its rim.
    amb+=float3(.08,.115,.166)*saturate(dot(c.normal,float3(.64,-.62,.474)))*ao;
    float3 spec=reflectance(c.normal,v,l,c,vis);
    float3 direct=c.color*nl*vis*daylight*mix(1.f,.58f,c.metal);
    float3 col=c.color*amb+direct*(.52f+.48f*ao)+daylight*spec*.79f;
    if(length(pos.xy-float2(0,-4800))<52.f){
        float radius=length(pos.xy-float2(0,-4800));
        float shade=smoothstep(39.5f,44.8f,radius)*(1.f-smoothstep(48.f,51.f,radius));
        col*=mix(1.f,.16f,shade);
        float gateShade=smoothstep(41.1f,43.1f,radius)*(1.f-smoothstep(49.2f,50.9f,radius));
        col*=1.f-.665f*gateShade;
    }
    if(kind==15){
        float depth=clamp((pos.z-.04f)/3.f,0.f,1.f);
        float3 caustics=mix(float3(.045,.352,.314),float3(.028,.197,.239),depth);
        if(pos.z>2){
            float shore=1-smoothstep(296.f,341.f,pos.x);
            caustics=mix(caustics,float3(.095,.363,.248),shore);
        }
        col=caustics*(.78f+.33f*field(pos.xy*.43f))*(.54f+.46f*vis);
        if(tone<.33f){
            float silt=.73f+.27f*field(pos.xy*2.43f);
            col=silt*float3(.119,.097,.071)*(.61f+.39f*vis);
        }
        float3 sunVector=normalize(float3(-.51,-.38,.219));
        col+=float3(.86,.87,.84)*pow(saturate(dot(reflect(d,c.normal),sunVector)),465.f);
    }
    if(u.lightY.w>.5f && pos.z<15.f && abs(pos.y+4336.f)<35.f){
        float falloff=1.f-smoothstep(26.f,33.f,length(pos.xy-float2(-92,-4336)));
        if(kind==5 || kind==14 || kind==26 || (kind>=55 && kind<=59)){
            float back=saturate(-dot(l,c.normal));
            col+=float3(.89,.865,.42)*c.color*(.36+.93*back)*(.2+.8*vis)*ao;
            col*=1.f+.27f*falloff;
        }
        if(kind==54)col+=float3(.036,.019,.007)*falloff;
    }
    if(c.metal>.25f){
        float3 env=aerialSky(reflect(d,c.normal),u);
        if(kind==9||kind==16){
            float3 refl=reflect(d,c.normal);
            float sparkle=pow(saturate(dot(refl,normalize(float3(.7,-.6,.31)))),13.f);
            env+=float3(.83,.89,1.02)*sparkle*2.f;
        }
        col+=env*(.072f+.14f*pow(1.f-nv,3.f))*c.metal*ao*(.36f+.64f*vis);
    }
    if(c.wet>0 && u.params.y<.02 && u.slice.x==0 && n.z>.75f && (kind==15 || abs(pos.z)<.04f)){
        float3 reflected=wetReflection(uv,c.normal,d,pos,px,c,u,mirror);
        float fresnel=.07f+.83f*pow(1.f-nv,3.45f);
        float weight=kind==15?.26f+.61f*fresnel:(.027f+.47f*fresnel)*c.wet;
        if(kind==15&&tone<.33f){
            weight=.085f+.695f*pow(1.f-nv,3.12f);
            reflected=mix(reflected,float3(.27f,.31f,.365f),.16f+.28f*u.storm.x);
        }
        col=mix(col,reflected*(.54f+.46f*ao),weight);
    }
    if(c.glow>0)col+=c.glow*c.color;
    if(abs(pos.x)<5.f && abs(pos.y+4800)<5.f && pos.z<3.f){
        float3 source=float3(0,-4800,3.04)-pos;
        float3 s=pos-float3(0,-4800,1.55);
        float p=.78f+.22f*sin(u.lightX.w*1.63f);
        float edge=.62f+.38f*pow(abs(cos(atan2(s.y,s.x)*3.f)),8.f);
        float strength=(.18f+.82f*saturate(dot(c.normal,normalize(source))))/(.70f+dot(source,source));
        col+=edge*strength*p*float3(.048,.91,1.85);
    }
    if(kind==12){
        float f=pow(1.f-abs(dot(n,v)),2.5f);
        col=(.51f+.52f*dot(n,l))*float3(.051,.57,1.13)+f*float3(.59,1.27,1.73);
        if(length(pos.xy-float2(0,-4800))<1.12f && pos.z>1.84f && pos.z<5.03f)col=prism(pos,d,n,u);
    }
    return col;
}
