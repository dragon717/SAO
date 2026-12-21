#import <Metal/Metal.h>
#import <CompositorServices/CompositorServices.h>
#import <simd/simd.h>
// Compile PSO once per device/format using bundled Handle.metallib.
id<MTLRenderPipelineState> BuildHandle(id<MTLLibrary> lib, MTLPixelFormat format, NSError **error) {
    MTLRenderPipelineDescriptor *p = [MTLRenderPipelineDescriptor new];
    p.vertexFunction = [lib newFunctionWithName:@"handleVS"];
    p.fragmentFunction = [lib newFunctionWithName:@"handleFS"];
    p.colorAttachments[0].pixelFormat = format;
    return [lib.device newRenderPipelineStateWithDescriptor:p error:error];
}
#include "Shader.inc"
#include <mutex>
namespace {
struct Area { float x,y,ax,ay,bx,by,w,h,r; uint32_t value; };
static_assert(sizeof(Area)==40);
struct Pair { unsigned frame, count[2]; Area areas[2][64]; };
std::mutex lock;
Pair pending{};
}
extern "C" void SAOHoverEye(unsigned frame,int eye,const void* data,unsigned count){
    if(eye<0 || eye>1 || count>64 || (count&&!data))return;
    std::lock_guard guard(lock);
    if(frame!=pending.frame){pending={};pending.frame=frame;}
    if(count)memcpy(pending.areas[eye],data,count*sizeof(Area));
    pending.count[eye]=count;
}
extern "C" void SAOEncodeHover(void* raw,void* command){
    Pair current;
    { std::lock_guard guard(lock);current=pending;pending={}; }
    if(!raw||!command)return;
    if(@available(visionOS 26.0,*)){
        auto d=(cp_drawable_t)raw;
        if(cp_drawable_get_tracking_areas_texture_count(d)!=1)return;
        auto tex=cp_drawable_get_tracking_areas_texture(d,0);
        if(!tex)return;
        static id<MTLRenderPipelineState> pso;
        static MTLPixelFormat format;
        static dispatch_once_t once;
        dispatch_once(&once,^{
            format=tex.pixelFormat;
            auto bytes=dispatch_data_create(Handle_metallib,Handle_metallib_len,nullptr,^{});
            NSError *err=nil;
            auto lib=[tex.device newLibraryWithData:bytes error:&err];
            if(lib)pso=BuildHandle(lib,format,&err);
            if(!pso)NSLog(@"SAO hover unavailable %@",err);
        });
        auto cb=(__bridge id<MTLCommandBuffer>)command;
        if(tex.textureType!=MTLTextureType2D || tex.sampleCount!=1 || tex.device!=cb.device)return;
        static bool reported=false;
        if(!reported && pso && current.count[0]>0 && current.count[1]>0){
            reported=true;
            NSLog(@"[SAO] hover.stereo left=%u right=%u",current.count[0],current.count[1]);
        }
        uint32_t values[133]={};
        bool seen[133]={};
        const bool ready=pso && pso.device==tex.device && format==tex.pixelFormat && cp_drawable_get_view_count(d)==2;
        if(ready)for(int eye=0;eye<2;++eye)for(unsigned i=0;i<current.count[eye];++i){
            auto &a=current.areas[eye][i];
            const unsigned id=a.value;
            if(!id || id>132){a.value=0;continue;}
            if(!seen[id]){
                seen[id]=true;
                auto area=cp_drawable_add_tracking_area(d,id);
                if(area && cp_tracking_area_add_automatic_hover_effect(area))
                    values[id]=cp_tracking_area_get_render_value(area);
            }
            a.value=values[id];
        }
        // Always clear the whole shared texture, including frames with zero regions.
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        auto color=pass.colorAttachments[0];
        color.texture=tex;
        color.loadAction=MTLLoadActionClear;
        color.clearColor=MTLClearColorMake(0,0,0,0);
        color.storeAction=MTLStoreActionStore;
        auto enc=[cb renderCommandEncoderWithDescriptor:pass];
        if(!enc)return;
        enc.label=@"SAO tracking areas";
        if(ready){
            [enc setRenderPipelineState:pso];
            for(int eye=0;eye<2;++eye){
                if(!current.count[eye])continue;
                auto map=cp_view_get_view_texture_map(cp_drawable_get_view(d,eye));
                if(cp_view_texture_map_get_texture_index(map)!=0 || cp_view_texture_map_get_slice_index(map)!=0)continue;
                auto v=cp_view_texture_map_get_viewport(map);
                if(!(v.originX>=0 && v.originY>=0 && v.width>0 && v.height>0 &&
                     v.originX+v.width<=tex.width && v.originY+v.height<=tex.height))continue;
                [enc setViewport:v];
                [enc setVertexBytes:current.areas[eye] length:current.count[eye]*sizeof(Area) atIndex:0];
                [enc drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:current.count[eye]];
            }
        }
        [enc endEncoding];
    }
}
