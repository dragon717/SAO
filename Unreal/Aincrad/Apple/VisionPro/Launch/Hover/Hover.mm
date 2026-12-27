#import <Metal/Metal.h>
#import <CompositorServices/CompositorServices.h>
#include "Shader.inc"
#include "SurfaceRenderer.h"
#include <mutex>

namespace {
struct Area { float x,y,ax,ay,bx,by,w,h,r; uint32_t value; };
static_assert(sizeof(Area)==40);
struct Pair {
    unsigned frame=0,count[2]{};
    bool seen[2]{};
    Area areas[2][64]{};
    SAOSurface::Eye views[2];
    SAOSurface::Snapshot sheet;
};
std::mutex lock;
Pair pending{};
}
extern "C" void SAOHoverEye(unsigned frame,int eye,const void* data,unsigned count,
                             const SAOSurface::Eye& view,const SAOSurface::Snapshot& sheet){
    if(eye<0 || eye>1 || count>64 || (count&&!data))return;
    std::lock_guard guard(lock);
    if(frame!=pending.frame){pending={};pending.frame=frame;}
    if(count)memcpy(pending.areas[eye],data,count*sizeof(Area));
    pending.count[eye]=count;
    pending.seen[eye]=true;pending.views[eye]=view;pending.sheet=sheet;
}
extern "C" void SAOEncodeHover(void* raw,void* command,void* buffer,void* zbuffer){
    Pair current;
    { std::lock_guard guard(lock);current=std::move(pending);pending={}; }
    if(!raw||!command)return;
    if(@available(visionOS 26.0,*)){
        auto d=(cp_drawable_t)raw;
        auto cb=(__bridge id<MTLCommandBuffer>)command;
        auto world=(__bridge id<MTLTexture>)buffer;
        auto distances=(__bridge id<MTLTexture>)zbuffer;
        if(cp_drawable_get_view_count(d)!=2 || cp_drawable_get_texture_count(d)!=1)return;
        auto color=cp_drawable_get_color_texture(d,0);
        auto depth=cp_drawable_get_depth_texture(d,0);
        auto tex=cp_drawable_get_tracking_areas_texture_count(d)==1?cp_drawable_get_tracking_areas_texture(d,0):nil;
        if(tex && (tex.textureType!=MTLTextureType2D || tex.sampleCount!=1 || tex.device!=cb.device))tex=nil;
        MTLViewport views[2]{};
        for(int eye=0;eye<2;eye++){
            auto map=cp_view_get_view_texture_map(cp_drawable_get_view(d,eye));
            if(cp_view_texture_map_get_texture_index(map)!=0 || cp_view_texture_map_get_slice_index(map)!=0)return;
            views[eye]=cp_view_texture_map_get_viewport(map);
        }
        static id<MTLLibrary> lib;
        static id<MTLRenderPipelineState> pso;
        static SAOSurface::Renderer renderer;
        static dispatch_once_t once;
        dispatch_once(&once,^{
            auto bytes=dispatch_data_create(Handle_metallib,Handle_metallib_len,nullptr,^{});
            NSError *err=nil;
            lib=[cb.device newLibraryWithData:bytes error:&err];
            if(!lib)NSLog(@"[SAO] glass library unavailable %@",err);
            if(tex && lib){
                auto p=[MTLRenderPipelineDescriptor new];
                p.vertexFunction=[lib newFunctionWithName:@"handleVS"];
                p.fragmentFunction=[lib newFunctionWithName:@"handleFS"];
                p.colorAttachments[0].pixelFormat=tex.pixelFormat;
                p.depthAttachmentPixelFormat=depth.pixelFormat;
                pso=[cb.device newRenderPipelineStateWithDescriptor:p error:&err];
                if(!pso)NSLog(@"[SAO] handle tracking unavailable %@",err);
            }
        });
        // Turning off system hover must never turn off room compositing or UI.
        bool painted=false;
        const bool stereo=current.seen[0] && current.seen[1] && current.sheet;
        if(stereo && color && depth && renderer.configure(lib,color.pixelFormat,depth.pixelFormat,
                                                          tex?tex.pixelFormat:MTLPixelFormatInvalid)){
            painted=renderer.encode(cb,world,distances,color,depth,*current.sheet,current.views,views,2);
        }
        static int report=-1;
        int state=painted?(current.sheet->portal?1:2):0;
        if(stereo && state!=report){
            report=state;
            NSLog(@"[SAO] glass.stereo stage=%d source=%lux%lu usage=%lu tracking=%d",state,
                  (unsigned long)world.width,(unsigned long)world.height,(unsigned long)world.usage,tex!=nil);
        }
        if(!tex || tex.width!=depth.width || tex.height!=depth.height)return;
        uint32_t values[133]={};
        bool seen[133]={};
        auto registerArea=[&](uint32_t id){
            if(!id || id>132)return 0u;
            if(!seen[id]){
                seen[id]=true;
                auto area=cp_drawable_add_tracking_area(d,id);
                if(area && cp_tracking_area_add_automatic_hover_effect(area))
                    values[id]=cp_tracking_area_get_render_value(area);
            }
            return values[id];
        };
        const bool menu=painted && current.sheet->mesh && !current.sheet->mesh->indices.empty();
        if(menu)for(const auto& tile:current.sheet->mesh->tiles)registerArea(uint32_t(tile.interaction));
        for(int eye=0;eye<2;++eye)for(unsigned i=0;i<current.count[eye];++i){
            auto& a=current.areas[eye][i];a.value=registerArea(a.value);
        }
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        auto target=pass.colorAttachments[0];
        target.texture=tex;target.loadAction=MTLLoadActionClear;
        target.clearColor=MTLClearColorMake(0,0,0,0);target.storeAction=MTLStoreActionStore;
        // Re-test against the depth just written by the same triangles.
        // A foreground object cannot receive a hidden button's gaze effect.
        pass.depthAttachment.texture=depth;
        pass.depthAttachment.loadAction=MTLLoadActionLoad;pass.depthAttachment.storeAction=MTLStoreActionStore;
        auto enc=[cb renderCommandEncoderWithDescriptor:pass];
        if(!enc)return;
        enc.label=@"SAO tracking areas";
        for(int eye=0;eye<2;++eye){
            auto v=views[eye];if(!SAOSurface::fits(v,tex))continue;
            [enc setViewport:v];
            [enc setScissorRect:MTLScissorRect{NSUInteger(v.originX),NSUInteger(v.originY),NSUInteger(v.width),NSUInteger(v.height)}];
            if(pso && current.count[eye]){
                [enc setDepthStencilState:renderer.keep];[enc setRenderPipelineState:pso];
                [enc setVertexBytes:current.areas[eye] length:current.count[eye]*sizeof(Area) atIndex:0];
                [enc drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:current.count[eye]];
            }
            if(menu)renderer.drawIDs(enc,SAOSurface::parameters(current.views[eye],*current.sheet,v),values);
        }
        [enc endEncoding];
    }
}
