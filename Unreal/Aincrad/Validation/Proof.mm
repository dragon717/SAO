// Shared-mesh evidence renderer for macOS. No alternative world or gameplay state.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <simd/simd.h>
#include "Views.h"
#include "Field.h"
#include "../Source/Aincrad/Play/Storm.h"
#include "PlayRecord.h"
#include "Glass.h"
#include "../Source/Aincrad/Spatial/Transient.h"
#include "Surfaces.h"
#include "Section.h"
#include <chrono>
#include <iostream>
#include <cstring>

namespace {
using namespace tour;
using Four=simd_float4;
Four f4(V v,double value){return {float(v.x),float(v.y),float(v.z),float(value)};}
struct Lens {
    Four eye,right,up,front,sun,focus,lightX,lightY,params,size,slice,storm,stormEye,stormHit,wind,cloudAnchor;
};
struct Vertex {Four p,n;};
struct Chunk {const Part* part;NSUInteger first,count;V min,max;};
struct Engine {
    id<MTLDevice> gpu;
    id<MTLCommandQueue> queue;
    id<MTLBuffer> vertices,fragments,live,drops;
    NSUInteger dropsCount=0;
    NSUInteger liveCount=0,shadowCount=0;
    id<MTLTexture> zmap,albedo,ao,shadowMap,pixels,clouds,tiles,reflection,reflectionDepth;
    id<MTLRenderPipelineState> shade,sun,mirrorPipeline,rainPipe;
    id<MTLComputePipelineState> ambient,expose,glass;
    Etching uiLayer;
    bool paintUI=false;
    id<MTLDepthStencilState> ztest,dtest,rainDepth;
    int width,height,side,samples;
    size_t draws=0;
    std::vector<Chunk> parts;
    std::vector<unsigned char> image;
    bool showArt=false;
    V cachedFocus{};
    double cachedCut=-1, cachedRadius=-1;
    V cachedLight{};
    void check(id val,NSError* e){
        if(!val)throw std::runtime_error(e?e.localizedDescription.UTF8String:"No Metal object");
    }
    id<MTLTexture> texture(MTLPixelFormat format,int w,int h,MTLTextureUsage use,bool shared=false){
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:NO];
        desc.storageMode=shared?MTLStorageModeShared:MTLStorageModePrivate;
        desc.usage=use;
        auto t=[gpu newTextureWithDescriptor:desc];
        check(t,nil);
        return t;
    }
    Engine(const World& w,int x,int y,int res,int taps):width(x),height(y),side(res),samples(taps){
        gpu=MTLCreateSystemDefaultDevice();
        check(gpu,nil);
        queue=[gpu newCommandQueue];
        showArt=std::getenv("AINCRAD_ART") && std::string(std::getenv("AINCRAD_ART"))=="1";
        if(showArt) tiles=tileSet(gpu,queue);
        else{
            auto white=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:1 height:1 mipmapped:NO];
            white.textureType=MTLTextureType2DArray;
            tiles=[gpu newTextureWithDescriptor:white];
        }
        NSError* error=nil;
        auto file=[NSString stringWithContentsOfFile:@"Validation/Daylight.metal" encoding:NSUTF8StringEncoding error:&error];
        check(file,error);
        auto common=[NSString stringWithContentsOfFile:@"Validation/Clouds.metal" encoding:NSUTF8StringEncoding error:&error];
        check(common,error);
        file=[file stringByReplacingOccurrencesOfString:@"#include \"Clouds.metal\"" withString:common];
        auto finish=[NSString stringWithContentsOfFile:@"Validation/Stone.metal" encoding:NSUTF8StringEncoding error:&error];
        check(finish,error);
        std::ostringstream table;
        table<<std::setprecision(8)<<"constant float4 tint[] = {";
        for(int j=0;j<=int(field::dye::Condensation);++j){
            auto swatch=field::pigment(j);
            table<<"float4("<<swatch.r<<","<<swatch.g<<","<<swatch.b<<","<<swatch.glow<<"),";
        }
        table<<"};\nconstant float metalness[] = {";
        for(int j=0;j<=int(field::dye::Condensation);++j)table<<field::pigment(j).metal<<",";
        table<<"};\nconstant int lastDye = "<<int(field::dye::Condensation)<<";\n";
        NSString* prefix=[NSString stringWithUTF8String:table.str().c_str()];
        file=[file stringByReplacingOccurrencesOfString:@"#include \"Stone.metal\"" withString:[prefix stringByAppendingString:finish]];
        auto polish=[NSString stringWithContentsOfFile:@"Validation/Glass.metal" encoding:NSUTF8StringEncoding error:&error];check(polish,error);
        file=[file stringByAppendingFormat:@"\n%@",polish];
        id<MTLLibrary> lib=[gpu newLibraryWithSource:file options:nil error:&error];
        check(lib,error);
        auto make=[&](NSString* vertex,NSString* fragment){
            MTLRenderPipelineDescriptor* desc=[[MTLRenderPipelineDescriptor alloc] init];
            desc.vertexFunction=[lib newFunctionWithName:vertex];
            if(fragment){
                desc.fragmentFunction=[lib newFunctionWithName:fragment];
                desc.colorAttachments[0].pixelFormat=MTLPixelFormatRGBA16Float;
            }
            desc.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
            NSError* err=nil;
            auto result=[gpu newRenderPipelineStateWithDescriptor:desc error:&err];
            check(result,err);
            return result;
        };
        auto compute=[&](NSString* name){
            NSError* err=nil;
            auto pipeline=[gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:name] error:&err];
            check(pipeline,err);
            return pipeline;
        };
        shade=make(@"surface",@"normals"); sun=make(@"shadow",nil);
        mirrorPipeline=make(@"surface",@"reflected");
        ambient=compute(@"ambient"); expose=compute(@"expose");glass=compute(@"glassFilm");
        auto rain=[MTLRenderPipelineDescriptor new];
        rain.vertexFunction=[lib newFunctionWithName:@"rainVertex"];
        rain.fragmentFunction=[lib newFunctionWithName:@"rainFragment"];
        rain.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
        auto rainColor=rain.colorAttachments[0];
        rainColor.pixelFormat=MTLPixelFormatRGBA8Unorm;
        rainColor.blendingEnabled=YES;
        rainColor.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;
        rainColor.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
        rainColor.sourceAlphaBlendFactor=MTLBlendFactorZero;
        rainColor.destinationAlphaBlendFactor=MTLBlendFactorOne;
        rainPipe=[gpu newRenderPipelineStateWithDescriptor:rain error:&error];check(rainPipe,error);
        auto cloudShader=compute(@"cloudField");
        MTLTextureDescriptor* volume=[[MTLTextureDescriptor alloc] init];
        volume.pixelFormat=MTLPixelFormatR16Float;
        volume.textureType=MTLTextureType3D;
        volume.width=volume.height=volume.depth=128;
        volume.storageMode=MTLStorageModePrivate;
        volume.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;
        clouds=[gpu newTextureWithDescriptor:volume];
        id<MTLCommandBuffer> bake=[queue commandBuffer];
        auto init=[bake computeCommandEncoder];
        [init setComputePipelineState:cloudShader];
        [init setTexture:clouds atIndex:0];
        [init dispatchThreads:MTLSizeMake(128,128,128) threadsPerThreadgroup:MTLSizeMake(8,8,4)];
        [init endEncoding]; [bake commit];
        MTLDepthStencilDescriptor* dd=[[MTLDepthStencilDescriptor alloc] init];
        dd.depthCompareFunction=MTLCompareFunctionGreater;
        dd.depthWriteEnabled=YES;
        ztest=[gpu newDepthStencilStateWithDescriptor:dd];
        dd.depthCompareFunction=MTLCompareFunctionLess;
        dtest=[gpu newDepthStencilStateWithDescriptor:dd];
        dd.depthCompareFunction=MTLCompareFunctionGreater;
        dd.depthWriteEnabled=NO;
        rainDepth=[gpu newDepthStencilStateWithDescriptor:dd];
        MTLTextureUsage render=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
        shadowMap=texture(MTLPixelFormatDepth32Float,side,side,render);
        zmap=texture(MTLPixelFormatDepth32Float,width,height,render);
        auto mirrorDesc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float
                            width:showArt?(width/2):4 height:showArt?(height/2):4 mipmapped:YES];
        mirrorDesc.usage=render;
        mirrorDesc.storageMode=MTLStorageModePrivate;
        reflection=[gpu newTextureWithDescriptor:mirrorDesc];
        reflectionDepth=texture(MTLPixelFormatDepth32Float,int(reflection.width),int(reflection.height),render);
        albedo=texture(MTLPixelFormatRGBA16Float,width,height,render);
        ao=texture(MTLPixelFormatR16Float,width,height,MTLTextureUsageShaderWrite|MTLTextureUsageShaderRead);
        pixels=texture(MTLPixelFormatRGBA8Unorm,width,height,MTLTextureUsageShaderWrite|MTLTextureUsageShaderRead|MTLTextureUsageRenderTarget,true);
        fragments=[gpu newBufferWithLength:sizeof(Vertex)*3072 options:MTLResourceStorageModeShared];
        image.resize(size_t(width)*height*4);
        std::vector<Vertex> buffer;
        buffer.reserve(1800000);
        auto chunkBounds=[&](const Part& part,NSUInteger start){
            return Chunk{&part,start,0,{1.e9,1.e9,1.e9},{-1.e9,-1.e9,-1.e9}};
        };
        for(const auto& part:w.parts){
            Chunk chunk=chunkBounds(part,buffer.size());
            for(const auto& t:part.tris){
                if(buffer.size()-chunk.first>=3*4096){
                    chunk.count=buffer.size()-chunk.first;
                    parts.push_back(chunk);
                    chunk=chunkBounds(part,buffer.size());
                }
                V n=unit(cross(t.b-t.a,t.c-t.a));
                bool set=part.name.find("Encounter.")==0;
                double key=showArt?(set?int(t.tone):static_cast<int>(finishOf(part,t))):0.;
                double strength=set?t.tone-std::floor(t.tone):t.tone;
                for(V v:{t.a,t.b,t.c}){
                    chunk.min={std::min(chunk.min.x,v.x),std::min(chunk.min.y,v.y),std::min(chunk.min.z,v.z)};
                    chunk.max={std::max(chunk.max.x,v.x),std::max(chunk.max.y,v.y),std::max(chunk.max.z,v.z)};
                    buffer.push_back({f4(v,1),f4(n,key+std::min(strength,.96))});
                }
            }
            chunk.count=buffer.size()-chunk.first;
            if(chunk.count) parts.push_back(chunk);
        }
        vertices=[gpu newBufferWithBytes:buffer.data() length:buffer.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
        check(vertices,nil);
        std::cerr<<gpu.name.UTF8String<<" / "<<width<<"x"<<height<<" shadow "<<side<<" AO "<<samples<<" tris "<<buffer.size()/3<<"\n";
    }
    void setLive(const field::Model& mesh){
        NSUInteger requested=0;
        for(const auto& p:mesh.w.parts)requested+=3*p.tris.size();
        if(!live || [live length]<requested*sizeof(Vertex)){
            live=[gpu newBufferWithLength:(requested+15000)*sizeof(Vertex) options:MTLResourceStorageModeShared];
            check(live,nil);
        }
        auto* ptr=static_cast<Vertex*>([live contents]);
        liveCount=0;shadowCount=0;dropsCount=0;
        for(const auto& p:mesh.w.parts){
            if(p.name=="StormRain"){
                dropsCount=p.tris.size()*3;
                if(dropsCount%6!=0)throw std::runtime_error("partial drop quad");
                if(!drops||[drops length]<dropsCount*sizeof(Vertex)){
                    drops=[gpu newBufferWithLength:(dropsCount+3600)*sizeof(Vertex) options:MTLResourceStorageModeShared];
                    check(drops,nil);
                }
                auto* at=static_cast<Vertex*>([drops contents]);
                for(const auto& t:p.tris)for(V q:{t.a,t.b,t.c})*at++={f4(q+field::origin,1),f4({},t.tone)};
                continue;
            }
            for(const auto& t:p.tris){
            V normal=unit(cross(t.b-t.a,t.c-t.a));
            bool storm=p.name=="Storm"||p.name=="StormSurface";
            int id=int(t.tone);
            double material=storm&&(id==field::dye::Silver||id==field::dye::Foam||id==field::dye::Glacier||id==field::dye::Dew)?
                (id==field::dye::Silver?84.:id==field::dye::Dew?85.:86.)+(t.tone-id):t.tone;
            if(p.name=="Weave"&&id==field::dye::Iron&&t.tone-id<.33)material=15.+t.tone-id;
            for(V q:{t.a,t.b,t.c})ptr[liveCount++]={f4(q+field::origin,1),f4(normal,showArt?material:t.tone-std::floor(t.tone))};
            if(!storm)shadowCount=liveCount;
            }
        }
    }
    Lens lens(const Shot& s){
        V forward=unit(s.aim-s.eye),right=unit(cross(forward,{0,0,1})),up=cross(right,forward);
        const double slope=s.orthoWidth>0?s.orthoWidth*.5:std::tan(s.field*ain::pi/360.);
        const V light=unit(s.light),tx=unit(cross({0,0,1},light)),ty=cross(light,tx);
        return {f4(s.eye,s.macro*.97+.03),f4(right,slope),f4(up,slope*height/width),f4(forward,s.fog),
                f4(light,s.radius),f4(s.focus,s.exclude),f4(tx,s.seconds),f4(ty,s.local?1.:0.),
                {float(s.sky),float(s.macro),float(s.exclude<1e5),float(s.hazeStart)},
                {float(width),float(height),float(s.exposure),float(samples)},
                {float(s.orthoWidth>0?2*length(s.aim-s.eye):0),float(s.sliceDepth),float(s.registerTime),showArt?1.f:0.f},
                {float(s.cloud),float(s.rain),float(s.age),float(s.flash)},
                f4(s.stormEye,0),f4(s.stormHit,s.pulse),f4(s.wind,0),f4(s.cloudAnchor,0)};
    }
    int motionCount=0;
    int motion(const Shot& s){
        if(s.orthoWidth>0 || (!showArt && s.registerTime<0))return 0;
        auto* buffer=static_cast<Vertex*>(fragments.contents);
        int used=0;
        plazaMotion(s.seconds,s.registerTime,[&](V a,V b,V c,Transient material){
            if(used+3>3072) throw std::runtime_error("Transient buffer full");
            double tone=material==Transient::Shard?31.25:(material==Transient::Tip?16.26:2.72);
            if(!showArt && material!=Transient::Shard)return;
            V normal=unit(cross(b-a,c-a));
            for(V p:{a,b,c}) buffer[used++]={f4(p,0),f4(normal,tone)};
        });
        return used;
    }
    void geometry(id<MTLCommandBuffer> cb,const Shot& s,const Lens& lens,bool shadow,bool reflect=false,double waterZ=0){
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        pass.depthAttachment.texture=shadow?shadowMap:(reflect?reflectionDepth:zmap);
        pass.depthAttachment.clearDepth=shadow?1:0;
        pass.depthAttachment.loadAction=MTLLoadActionClear;
        pass.depthAttachment.storeAction=MTLStoreActionStore;
        if(!shadow){
            auto c=pass.colorAttachments[0]; c.texture=reflect?reflection:albedo;c.loadAction=MTLLoadActionClear;c.storeAction=MTLStoreActionStore;
        }
        auto cmd=[cb renderCommandEncoderWithDescriptor:pass];
        [cmd setRenderPipelineState:shadow?sun:(reflect?mirrorPipeline:shade)];
        [cmd setDepthStencilState:shadow?dtest:ztest];
        [cmd setCullMode:MTLCullModeNone];
        [cmd setVertexBytes:&lens length:sizeof(Lens) atIndex:0];
        [cmd setVertexBuffer:vertices offset:0 atIndex:1];
        Four diff={0,0,0,reflect?float(waterZ+.026):0.f};
        if(reflect){
            [cmd setFragmentBytes:&lens length:sizeof(Lens) atIndex:0];
            [cmd setFragmentTexture:tiles atIndex:0];
            [cmd setFragmentTexture:shadowMap atIndex:1];
        }
        [cmd setVertexBytes:&diff length:sizeof(diff) atIndex:2];
        for(const auto& chunk:parts){
            V delta{};
            if(reflect && (chunk.max.z<=waterZ+.014 || chunk.min.z>202))continue;
            if(chunk.min.x>s.exclude) continue;
            if(!shadow && s.orthoWidth==0){
                const V center=(chunk.max+chunk.min)*.5;
                const V half=(chunk.max-chunk.min)*.5;
                const auto three=[](Four v){return V{v[0],v[1],v[2]};};
                const V deltaEye=center-three(lens.eye),f=three(lens.front);
                auto behind=[&](V n){
                    double extent=std::abs(n.x)*half.x+std::abs(n.y)*half.y+std::abs(n.z)*half.z;
                    return dot(deltaEye,n)+extent<-.07;
                };
                V rx=three(lens.right),ry=three(lens.up);
                if(behind(f) || behind(f*lens.right[3]-rx) || behind(f*lens.right[3]+rx) ||
                   behind(f*lens.up[3]-ry) || behind(f*lens.up[3]+ry))continue;
            }
            if(shadow){
                // Exterior plates and the artificial sky are occluders for
                // the main view. Local sunlight only traverses one level.
                if(s.macro==0 && s.orthoWidth==0 && s.radius<=768.) {
                    if(chunk.part->floor>2)continue;
                    if(chunk.part->floor==2 && s.eye.z<70. && s.eye.y<4350.)continue;
                    if(chunk.part->name=="F03.Plate")continue;
                }
                V q=s.focus;
                double r=s.radius*2.52;
                if(chunk.min.z+delta.z>q.z+r || chunk.max.z+delta.z<q.z-r ||
                   chunk.min.x>q.x+r || chunk.max.x<q.x-r || chunk.min.y>q.y+r || chunk.max.y<q.y-r) continue;
            }
            if(diff[2]!=float(delta.z)){
                diff=f4(delta,0);
                [cmd setVertexBytes:&diff length:sizeof(diff) atIndex:2];
            }
            [cmd drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:chunk.first vertexCount:chunk.count];
            draws++;
        }
        if(liveCount>0){
            [cmd setVertexBuffer:live offset:0 atIndex:1];
            [cmd drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:(shadow?shadowCount:liveCount)];
        }
        if(!shadow){
            int count=motionCount;
            if(count){
                [cmd setVertexBuffer:fragments offset:0 atIndex:1];
                [cmd drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:count];
            }
        }
        [cmd endEncoding];
    }
    void draw(const Shot& s){
        Lens u=lens(s);
        motionCount=motion(s);
        id<MTLCommandBuffer> cb=[queue commandBuffer];
        auto submit=[&](id<MTLCommandBuffer> b,const char* pass){
            [b commit];[b waitUntilCompleted];
            if(b.error)throw std::runtime_error(std::string(pass)+" at "+std::to_string(s.seconds)+"s, eye y="+
                std::to_string(s.eye.y)+"m: "+b.error.localizedDescription.UTF8String);
        };
        if(liveCount || length(cachedLight-s.light)>.0001 ||
           cachedRadius!=s.radius || cachedCut!=s.exclude || length(cachedFocus-s.focus)>.001){
            geometry(cb,s,u,true);
            submit(cb,"shadow");cb=[queue commandBuffer];
            cachedLight=s.light;cachedRadius=s.radius;cachedCut=s.exclude;cachedFocus=s.focus;
        }
        if(showArt && s.macro<.02 && s.orthoWidth==0){
            double waterZ=s.local?field::origin.z+.0227:(s.eye.y> -3500.&&s.eye.y< -1400.)?3.:0.;
            Lens mirrored=u;
            mirrored.eye[2]=float(2*waterZ)-mirrored.eye[2];
            for(auto* basis:{&mirrored.front,&mirrored.up,&mirrored.right})(*basis)[2]*=-1;
            geometry(cb,s,mirrored,false,true,waterZ);
            auto generate=[cb blitCommandEncoder];
            [generate generateMipmapsForTexture:reflection];[generate endEncoding];
            submit(cb,"reflection");cb=[queue commandBuffer];
        }
        geometry(cb,s,u,false);
        for(int i=0;i<2;i++){
            id<MTLComputeCommandEncoder> compute=[cb computeCommandEncoder];
            [compute setComputePipelineState:i?expose:ambient];
            [compute setBytes:&u length:sizeof(u) atIndex:0];
            [compute setTexture:zmap atIndex:0];
            [compute setTexture:albedo atIndex:1];
            [compute setTexture:ao atIndex:2];
            if(i){[compute setTexture:shadowMap atIndex:3];[compute setTexture:pixels atIndex:4];[compute setTexture:clouds atIndex:5];[compute setTexture:tiles atIndex:6];[compute setTexture:reflection atIndex:7];}
            [compute dispatchThreads:MTLSizeMake(width,height,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
            [compute endEncoding];
        }
        if(dropsCount){
            auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
            auto attachment=pass.colorAttachments[0];
            attachment.texture=pixels;attachment.loadAction=MTLLoadActionLoad;attachment.storeAction=MTLStoreActionStore;
            pass.depthAttachment.texture=zmap;
            pass.depthAttachment.loadAction=MTLLoadActionLoad;
            pass.depthAttachment.storeAction=MTLStoreActionStore;
            auto rain=[cb renderCommandEncoderWithDescriptor:pass];
            [rain setRenderPipelineState:rainPipe];
            [rain setDepthStencilState:rainDepth];
            [rain setCullMode:MTLCullModeNone];
            [rain setVertexBytes:&u length:sizeof(u) atIndex:0];
            [rain setVertexBuffer:drops offset:0 atIndex:1];
            [rain drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:dropsCount];
            [rain endEncoding];
        }
        if(paintUI){
            auto pass=[cb computeCommandEncoder];
            [pass setComputePipelineState:glass];
            [pass setBytes:&uiLayer.menu length:sizeof(GMenu) atIndex:0];
            [pass setTexture:pixels atIndex:0];[pass setTexture:uiLayer.ink atIndex:1];[pass setTexture:uiLayer.result atIndex:2];
            [pass dispatchThreads:MTLSizeMake(width,height,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
            [pass endEncoding];
        }
        submit(cb,"primary");
    }
    void raw(const World& w,const Shot& shot){
        [((paintUI)?uiLayer.result:pixels) getBytes:image.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
        section(w,shot,width,height,image.data());
        if(fwrite(image.data(),1,image.size(),stdout)!=image.size())throw std::runtime_error("pipe closed");
    }
};
} // namespace
int main(int argc,char** argv){
    @autoreleasepool {
        try {
            if(argc<6)throw std::runtime_error("proof WIDTH HEIGHT SHADOW AO VIEW [VIEW ...] | trace CSV [start count step]");
            World w;build(w);
            const std::string action=argv[5];
            if(action=="field" || action=="play")placeScenery(w);
            int x=std::atoi(argv[1]),y=std::atoi(argv[2]),res=std::atoi(argv[3]),taps=std::atoi(argv[4]);
            if(x<2||y<2||res<16||taps<1) return 2;
            Engine engine(w,x,y,res,taps);
            double startTime=CFAbsoluteTimeGetCurrent();
            int count=0;
            auto writeFrame=[&](Shot s){
                s.seconds=static_cast<double>(count)/30.;
                @autoreleasepool {
                    engine.draw(s);
                    engine.raw(w,s);
                    count++;
                    if(count%150==0)std::cerr<<count<<" frames, "<<CFAbsoluteTimeGetCurrent()-startTime<<" s\n";
                }
            };
            if(action=="play" && argc>=8){
                field::Session session;field::Interface ui;
                const std::string key=argv[6];
                int frames=atoi(argv[7]),stride=argc>8?std::max(1,atoi(argv[8])):1;
                uint64_t lastEvent=0;
                std::ofstream log;
                if(argc>9)log.open(argv[9]);
                for(int n=0;n<frames;n++){
                    if(key=="glass" || key=="link" || key=="style"){
                        @autoreleasepool{
                            ui.draw(session);
                            field::Command c;
                            bool settings=key=="style";
                            int focus=n<42?-1:n<74?3:n<155?-1:n<197?5:n<231?10:n<279?20:n<313?21:n<347?24:-1;
                            if(settings && n>=187)focus=n<223?17:n<279?61:n<340?62:n<378?63:n<423?69:n<491?71:n<527?75:n<585?61:13;
                            ui.changeFocus(focus,session.elapsed);
                            if(n==67 || n==183 || n==222 || (settings?(n==268 || n==291 || n==357 || n==391 || n==449 || n==504 || n==553 || n==599):n==331)){
                                const field::Pane* found=nullptr;
                                for(int j=0;j<ui.count;++j)if(ui.panels[j].id==focus)found=&ui.panels[j];
                                if(!found)throw std::runtime_error("missing expected menu item");
                                V at=ui.plane.at({(found->x-800.)/ui.ppm,0,(450.-found->y)/ui.ppm});
                                int id=n==222?ui.selectTip(at):ui.selectRay(session.head(),unit(at-session.head()));
                                if(id!=focus || !ui.accept(c,id,n==222?field::InputType::Finger:field::InputType::SpatialTap,session.elapsed))
                                    throw std::runtime_error("button did not accept contact");
                            }
                            if(n==362&&!settings)c.press=true;
                            if(n==422&&!settings)c.release=true;
                            c.hasRay=true;c.rayOrigin=session.head();c.ray=unit(V{2.13,12.4,1.06}-c.rayOrigin);
                            session.advance(w,c,1./30.);
                            ui.draw(session);
                            engine.paintUI=true;
                            if(n%stride==0)engine.uiLayer.paint(engine.gpu,x,y,ui,session);
                        }
                    }else fieldTake(key,n,w,session);
                    for(const auto& ev:session.events)if(ev.serial>lastEvent){
                        if(log)log<<ev.time<<','<<field::cueName(ev.cue)<<','<<ev.pos.x<<','<<ev.pos.y<<','<<ev.pos.z<<','<<ev.level<<','<<ev.id<<'\n';
                        lastEvent=ev.serial;
                    }
                    if(n%stride!=0)continue;
                    field::Model live;
                    field::objects(live,session);
                    field::boar(live,session,key=="walk"?1:key=="trot"?2:key=="run"?3:key=="turn"?4:key=="step"?5:0);
                    if(key=="target")field::heldEquipment(live,session);
                    field::drawArts(live,session);field::drawWeather(live,session);
                    engine.setLive(live);
                    auto shot=playShot(key,session,n);
                    if(key=="storm"){
                        const auto& sky=session.sim.weather;
                        auto frame=field::storm::sample(sky,session.head());
                        shot.stormEye=field::origin+frame.eye;
                        shot.cloudAnchor=field::origin+field::storm::cloudCentre(session);
                        shot.wind=frame.wind;
                        shot.cloud=frame.cloud;shot.rain=frame.rain;shot.age=sky.t;shot.flash=frame.flash;
                        for(auto it=session.events.rbegin();it!=session.events.rend();++it)if(it->cue==field::Sound::Thunder){
                            double age=session.elapsed-it->time;
                            if(age>=0&&age<1){shot.stormHit=field::origin+it->pos;shot.pulse=field::storm::returnStroke(age);}
                            break;
                        }
                    }
                    if(key=="glass" || key=="link" || key=="style"){
                        double a=key=="style"?0.:field::smooth((n-350.)/38.)*(1.-field::smooth((n-430.)/25.));
                        shot=fieldCamera({-.013,0,1.65},{.41+.64*std::sin(n*.019),11,1.19+a*3.11},84.);
                        if(n>68&&n<140)shot.registerTime=1.54+(n-68)*.084;
                    }
                    writeFrame(shot);
                }
                std::cerr<<session.summary()<<"\n";
            }else if(action=="field"){
                field::Session session;session.mode=field::Entry::Field;session.page=field::Page::Hidden;
                field::Model model;field::objects(model,session);field::boar(model,session);
                engine.setLive(model);
                for(int j=6;j<argc;j++)writeFrame(fieldView(argv[j]));
            }else if(std::string(argv[5])=="welcome"&&argc>=7){
                auto data=readFrames(argv[6]);
                for(size_t n=0;n<data.size();n++){
                    Shot s=walking(data[n]);
                    s.registerTime=double(n)/30.;
                    writeFrame(s);
                }
            }else if(std::string(argv[5])=="arrive"&&argc>=7){
                const int total=std::atoi(argv[6]);
                for(int n=0;n<total;n++){
                    double t=double(n)/30.;
                    double ease=blend(t/6.8);
                    auto p=spawn();
                    p.yaw+=.080*std::sin(1.63*t)*std::sin(ease*ain::pi);
                    p.pitch+=.045*std::cos(1.37*t)*std::sin(ease*ain::pi);
                    Shot s=walking(p);s.registerTime=t;
                    writeFrame(s);
                }
            }else if((std::string(argv[5])=="flight"||std::string(argv[5])=="orbit") && argc>=7){
                int total=std::max(2,atoi(argv[6]));
                for(int n=0;n<total;n++){double f=double(n)/(total-1);writeFrame(std::string(argv[5])=="flight"?approach(f):orbit(f));}
            }else if(std::string(argv[5])=="trace" && argc>=7){
                auto data=readFrames(argv[6]);
                int start=argc>7?atoi(argv[7]):0;
                int end=argc>8?std::min(int(data.size()),start+atoi(argv[8])):int(data.size());
                int stride=argc>9?std::max(1,atoi(argv[9])):1;
                for(int j=start;j<end;j+=stride)writeFrame(walking(data.at(j)));
            }else{
                for(int i=5;i<argc;++i)writeFrame(view(argv[i]));
            }
            std::cerr<<count<<" frames / "<<CFAbsoluteTimeGetCurrent()-startTime<<" s\n";
            return 0;
        }catch(const std::exception& e){std::cerr<<"proof: "<<e.what()<<"\n";return 1;}
    }
}
