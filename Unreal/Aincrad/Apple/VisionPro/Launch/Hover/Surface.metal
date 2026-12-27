// The resolved UE colour is still available in the swapchain. Draw the
// raised tiles once, directly on the drawable. Refraction, print and tracking
// all interpolate the same perspective-correct vertex attributes.
#include <metal_stdlib>
using namespace metal;
struct SheetView {
    float4x4 clip,relative;
    float4 eye;       // pixel origin and extent
    float4 entrance;  // virtual backdrop available, confirmed scene phase
    float4 tuning;    // sigma, mix, bend, feedback
    float4 wave;      // world radius, width in metres, sky, M_HoloGrid available
    float4 tint;      // undercoat change in the print colour space
};
struct SheetTile {float4 size,state,rail,knob;};
struct SheetVertex {float4 position;float4 atlas;};
struct Fragment {
    float4 position [[position]];
    float4 atlas;
    float4 size [[flat]];
    float4 state [[flat]];
    float4 rail [[flat]];
    float4 knob [[flat]];
};
vertex Fragment sheetVS(uint id [[vertex_id]], const device SheetVertex* vertices [[buffer(0)]],
                        const device SheetTile* tiles [[buffer(1)]], constant SheetView& view [[buffer(2)]]){
    SheetVertex v=vertices[id];SheetTile t=tiles[uint(v.position.w)];
    return {view.clip*float4(v.position.xyz,1.),v.atlas,t.size,t.state,t.rail,t.knob};
}
vertex float4 stageVS(uint id [[vertex_id]]){
    return float4(id==1?3.:-1.,id==2?3.:-1.,0.,1.);
}
fragment float4 opaqueFS(){return float4(1.);}
struct PortalOutput {float4 color [[color(0)]];float z [[depth(any)]];};
constexpr sampler linearPixels(coord::pixel,filter::linear,address::clamp_to_edge);
constexpr sampler inkUV(coord::normalized,filter::linear,address::clamp_to_edge);
// Only after confirmation. The wave starts at the captured foot position.
fragment PortalOutput windowFS(float4 p [[position]],constant SheetView& view [[buffer(0)]],
                              texture2d<float> world [[texture(0)]],depth2d<float> sceneDepth [[texture(1)]]){
    const float z=sceneDepth.read(uint2(p.xy));
    const float phase=view.entrance.y;
    float a=0.f;
    float3 rgb=world.read(uint2(p.xy)).rgb;
    {
        const float2 ndc=((p.xy-view.eye.xy)/view.eye.zw-.5f)*float2(2.f,-2.f);
        const float4 local=view.relative*float4(ndc,z,1.f);
        const float3 surface=local.xyz/max(local.w,1.e-7f);
        const float distance=length(surface*float3(1.f,1.f,.32f));
        const float radius=view.wave.x;
        const float width=view.wave.y;
        const float head=radius+width*1.9f;
        const float feather=clamp(fwidth(distance),.008f,width*.24f);
        const float arrived=1.f-smoothstep(head-feather,head+feather,distance);
        const float crest=1.f-smoothstep(.003f,.011f+feather,abs(distance-radius));
        // The UE material draws the cyan mesh on terrain and architecture.
        // A validated depth-only fallback uses a world-space lattice on the
        // same surfaces when the optional material is unavailable.
        const float3 cells=surface/float3(.72f,.72f,.54f);
        const float3 d=abs(fract(cells-.5f)-.5f)/max(fwidth(cells),float3(.001f));
        const float2 diag=float2(cells.x+cells.y,cells.x-cells.y)*.707107f;
        const float2 dg=abs(fract(diag-.5f)-.5f)/max(fwidth(diag),float2(.001f));
        const float mesh=max(1.f-smoothstep(.28f,1.3f,min(d.x,d.y)),
                             .56f*(1.f-smoothstep(.2f,1.15f,min(dg.x,dg.y))));
        const float advance=1.f-smoothstep(.68f,.98f,phase);
        const bool solid=z>1.e-7f && local.w>0.f;
        if(solid && view.wave.w<.5f){
            const float grid=max(mesh,(1.f-smoothstep(.28f,1.28f,d.z))*smoothstep(.001f,.015f,fwidth(cells.z)));
            const float reveal=smoothstep(radius-width,radius+width,distance);
            rgb=mix(rgb,float3(.008f,.055f,.136f)+float3(.16f,.76f,1.f)*grid,reveal*.92f*advance);
        }
        if(solid)rgb+=float3(.72f,.53f,.18f)*crest*advance;
        a=max(view.wave.z,solid?arrived:0.f);
    }
    if(a<1.f/255.f)return {float4(0.f),0.f};
    return {float4(rgb*a,a),max(z,1.e-6f)};
}
inline float3 scene(texture2d<float> world,float2 at,constant SheetView& v){
    float2 pos=clamp(at,v.eye.xy+.5f,v.eye.xy+v.eye.zw-.5f);
    return world.sample(linearPixels,pos).rgb;
}
inline float3 underType(texture2d<float> world,float2 at,constant SheetView& v){
    // A 5 x 5 separable Gaussian, restricted to the feathered glyph mask.
    // Sigma is specified in drawable pixels and clamped to this eye.
    float3 c=0.;
    constexpr float w[]={.05448868f,.24420134f,.40261995f,.24420134f,.05448868f};
    for(int y=0;y<5;y++)for(int x=0;x<5;x++)
        c+=scene(world,at+float2(x-2,y-2)*v.tuning.x,v)*w[x]*w[y];
    return c;
}
// The visible sheet and the system tracking pass resolve the same
// inset regions from the same local coordinates, after late projection.
inline SheetTile controlAt(Fragment f,const device SheetTile* tiles){
    const uint first=uint(f.knob.z),count=uint(f.knob.w);
    for(uint i=0;i<count;i++){
        SheetTile part=tiles[first+i];
        float2 p=abs(f.atlas.zw-part.knob.zw);
        if(any(p>part.size.xy))continue;
        float2 corner=max(p-part.size.xy+part.size.z,0.f);
        if(dot(corner,corner)<=part.size.z*part.size.z)return part;
    }
    return {};
}
fragment float4 sheetFS(Fragment f [[stage_in]],constant SheetView& v [[buffer(0)]],
                        const device SheetTile* tiles [[buffer(1)]],
                        texture2d<float> world [[texture(0)]],texture2d<float> ink [[texture(1)]],
                        texture2d<float> letters [[texture(2)]]){
    float2 point=f.position.xy,uv=f.atlas.xy;
    float4 face=ink.sample(inkUV,uv);
    float opacity=f.size.w;
    float hot=saturate(f.state.x),press=f.state.y;
    if(face.a<.006f || opacity<.01f)discard_fragment();
    if(f.state.z==1.f || f.state.z==2.f){
        float a=face.a*opacity;
        return float4(face.rgb*a*(1.f+.24f*hot-.16f*press),a);
    }
    float2 q=f.atlas.zw,halfSize=f.size.xy;
    float cap=min(f.size.z,min(halfSize.x,halfSize.y));
    float2 edge=abs(q)-halfSize+cap;
    float sdf=length(max(edge,0.f))+min(max(edge.x,edge.y),0.f)-cap;
    if(sdf>0.f)discard_fragment();
    float2 gradient=float2(dfdx(sdf),dfdy(sdf));
    float2 normal=gradient*rsqrt(max(dot(gradient,gradient),1.e-5f));
    float band=clamp(cap*.46f,5.f,20.f);
    float roll=saturate(1.f+sdf/band);
    float rim=smoothstep(0.f,1.65f,-sdf);
    float wave=sin(roll*2.72f)*smoothstep(0.f,.89f,roll)*rim;
    float displacement=clamp(band*(.53f+.13f*hot-.11f*press)*v.tuning.z*wave,0.f,16.f);
    float2 at=point-normal*displacement;
    const float backdrop=v.entrance.x;
    float3 base=backdrop>0.f?scene(world,at,v):float3(0.f);
    float2 px=1.45f/float2(letters.get_width(),letters.get_height());
    float mask=letters.sample(inkUV,uv).r*.36f;
    mask+=.16f*(letters.sample(inkUV,uv+px).r+letters.sample(inkUV,uv-px).r+
                letters.sample(inkUV,uv+float2(px.x,-px.y)).r+letters.sample(inkUV,uv+float2(-px.x,px.y)).r);
    mask*=v.tuning.y;
    if(backdrop>0.f && mask>.003f && v.tuning.x>.001f)base=mix(base,underType(world,at,v),mask);
    float light=dot(normal,normalize(float2(-.56f+.32f*hot,-1.f)));
    float spec=pow(saturate(light),6.f)+.46f*pow(saturate(-light),4.f);
    float lip=exp(-89.f*(roll-.78f)*(roll-.78f));
    float highlight=spec*rim*(.29f*lip+.17f*wave)*(.84f+hot*.67f);
    // Compose the printed face last. No sample of the world contains UI.
    float alpha=face.a+backdrop*(1.f-face.a);
    if(any(v.tint.rgb>0.f)){
        // The coat was laid down before the highlights and opaque glyphs.
        // Recover just its fraction of the print using source-over alpha.
        float coat=saturate((.365f/.635f)*(1.f-face.a)/max(face.a,.01f));
        float3 dyed=saturate(sqrt(face.rgb)+coat*v.tint.rgb);
        face.rgb=dyed*dyed;
    }
    float3 color=face.rgb*face.a+base*backdrop*(1.f-face.a);
    float feedback=clamp((.105f*hot-.17f*press)*v.tuning.w,-.36f,.29f);
    color=color*(1.f+feedback)+float3(.70f,.92f,1.f)*alpha*(highlight+.045f*hot);
    if(f.state.z==4.f){
        SheetTile child=controlAt(f,tiles);
        if(child.state.w>0.f){
            q-=child.knob.zw;
            float2 d=abs(q)-child.size.xy+child.size.z;
            float fade=1.f-smoothstep(-5.f,-1.f,length(max(d,0.f))+min(max(d.x,d.y),0.f)-child.size.z);
            float focus=(.12f*child.state.x-.10f*child.state.y)*fade*v.tuning.w;
            color+=float3(.69f,.88f,1.f)*focus;
            f.state=child.state;f.rail=child.rail;f.knob=child.knob;
        }
    }
    if(f.state.z==3.f){
        // Both halves of the groove and the raised glass use a single
        // signed cross-section measured from the same physical centreline.
        const float2 axisPoint=float2(f.rail.z,f.rail.y);
        float2 local=q-axisPoint;
        const float width=f.rail.x;
        const float groove=length(float2(max(abs(q.x)-width,0.f),local.y))-4.2f;
        const float aa=clamp(fwidth(groove)*.68f,.44f,1.5f);
        const float track=1.f-smoothstep(-aa,aa,groove);
        const float filled=1.f-smoothstep(-aa,aa,local.x);
        const float3 railColor=mix(mix(color,float3(.29f,.32f,.36f),.69f),float3(.008f,.255f,1.f),filled);
        color=mix(color,railColor,track);
        const float2 cap=float2(max(abs(local.x)-f.knob.y,0.f),local.y);
        const float edge=length(cap)-f.knob.x;
        const float widthAA=clamp(fwidth(edge)*.7f,.44f,1.7f);
        const float dome=1.f-smoothstep(-widthAA,widthAA,edge);
        // Contact darkening sits on the host surface, under the bevel.
        color*=1.f-.25f*exp(-.14f*max(edge,0.f)*max(edge,0.f));
        const float edgeLight=1.f-smoothstep(.1f,2.5f,-edge);
        const float shine=saturate(.5f-.5f*local.y/f.knob.x);
        float3 pearl=mix(float3(.72f,.80f,.88f),float3(1.f),shine);
        float3 pressed=mix(backdrop>0.f?scene(world,point+local*.14f,v):base,float3(.79f,.93f,1.f),.65f);
        pressed=mix(pressed,float3(.015f,.34f,.98f),filled*.28f);
        float3 handle=mix(pearl,pressed,f.rail.w);
        handle=mix(handle,float3(1.f),edgeLight*(.54f+.46f*shine));
        color=mix(color,handle,dome);
    }
    if(alpha*opacity<1.f/255.f)discard_fragment();
    return float4(max(color,0.f)*opacity,alpha*opacity);
}
fragment uint sheetRegionFS(Fragment f [[stage_in]],constant uint *values [[buffer(0)]],
                            texture2d<float> ink [[texture(0)]],const device SheetTile* tiles [[buffer(1)]]){
    if(f.state.z==4.f){
        float2 edge=max(abs(f.atlas.zw)-f.size.xy+f.size.z,0.f);
        if(dot(edge,edge)>f.size.z*f.size.z)discard_fragment();
        SheetTile child=controlAt(f,tiles);
        f.state=child.state;f.rail=child.rail;
        f.atlas.zw-=child.knob.zw;
    }
    uint id=uint(f.state.w);
    if(id==0 || id>132 || values[id]==0 || f.size.w<=.94f)discard_fragment();
    if(f.state.z==3.f && abs(f.atlas.w-f.rail.y)>23.f)discard_fragment();
    if(ink.sample(inkUV,f.atlas.xy).a<.024f)discard_fragment();
    return values[id];
}
