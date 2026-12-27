#pragma once
#import <Metal/Metal.h>
#import <simd/simd.h>
#include "SpatialFrame.h"
#include <algorithm>
#include <cmath>

// Single render-queue owner. Atlas and geometry have separate lifetimes. A
// head turn updates only the per-eye uniforms, never the text or the mesh.
namespace SAOSurface {
struct Uniform {
    simd_float4x4 clip,relative;
    simd_float4 eye,entrance,tuning,wave,tint;
};
static_assert(sizeof(Uniform)==208);
inline bool fits(MTLViewport v,id<MTLTexture> t){
    return t && v.originX>=0 && v.originY>=0 && v.width>0 && v.height>0 &&
        v.originX+v.width<=t.width && v.originY+v.height<=t.height;
}
inline Uniform parameters(const Eye& eye,const Frame& state,MTLViewport v){
    Uniform u{};
    memcpy(&u.clip,eye.matrix,sizeof(eye.matrix));
    memcpy(&u.relative,eye.relative,sizeof(eye.relative));
    u.eye=simd_make_float4(v.originX,v.originY,v.width,v.height);
    u.entrance=simd_make_float4(state.portal?0.f:1.f,state.phase,0.f,0.f);
    u.wave=simd_make_float4(state.radius,state.width,state.sky,state.hasGrid?1.f:0.f);
    u.tuning=simd_make_float4(state.blur,state.blurMix,state.bend,state.response);
    u.tint=simd_make_float4(state.tint[0],state.tint[1],state.tint[2],0.f);
    return u;
}
struct Renderer {
    id<MTLRenderPipelineState> opaque=nil,window=nil,sheet=nil,tracking=nil;
    id<MTLDepthStencilState> keep=nil,replace=nil,front=nil,visible=nil;
    id<MTLTexture> ink=nil,letters=nil;
    id<MTLBuffer> vertices=nil,indices=nil,tiles=nil;
    std::shared_ptr<const Mesh> shape;
    std::shared_ptr<const Ink> print;
    std::shared_ptr<const Patches> applied;
    MTLPixelFormat colorFormat=MTLPixelFormatInvalid,depthFormat=MTLPixelFormatInvalid,areaFormat=MTLPixelFormatInvalid;
    bool configure(id<MTLLibrary> library,MTLPixelFormat color,MTLPixelFormat depth,MTLPixelFormat area){
        if(!library)return false;
        if(opaque && window && sheet && colorFormat==color && depthFormat==depth && areaFormat==area)return true;
        id<MTLDevice> device=library.device;
        colorFormat=color;depthFormat=depth;areaFormat=area;
        auto pipeline=[&](NSString* vs,NSString* fs,bool blend,bool alpha,bool ids){
            auto p=[MTLRenderPipelineDescriptor new];
            p.label=fs;
            p.vertexFunction=[library newFunctionWithName:vs];
            p.fragmentFunction=[library newFunctionWithName:fs];
            p.depthAttachmentPixelFormat=depth;
            auto target=p.colorAttachments[0];
            target.pixelFormat=ids?area:color;
            if(alpha)target.writeMask=MTLColorWriteMaskAlpha;
            if(blend){
                target.blendingEnabled=YES;
                target.sourceRGBBlendFactor=target.sourceAlphaBlendFactor=MTLBlendFactorOne;
                target.destinationRGBBlendFactor=target.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
            }
            NSError* error=nil;
            auto result=[device newRenderPipelineStateWithDescriptor:p error:&error];
            if(!result)NSLog(@"[SAO] %@ pipeline %@",fs,error);
            return result;
        };
        auto test=[&](bool write,MTLCompareFunction cmp){
            auto desc=[MTLDepthStencilDescriptor new];
            desc.depthWriteEnabled=write;desc.depthCompareFunction=cmp;
            return [device newDepthStencilStateWithDescriptor:desc];
        };
        keep=test(false,MTLCompareFunctionAlways);
        replace=test(true,MTLCompareFunctionAlways);
        front=test(true,MTLCompareFunctionGreaterEqual);
        visible=test(false,MTLCompareFunctionGreaterEqual);
        opaque=pipeline(@"stageVS",@"opaqueFS",false,true,false);
        window=pipeline(@"stageVS",@"windowFS",false,false,false);
        sheet=pipeline(@"sheetVS",@"sheetFS",true,false,false);
        tracking=area==MTLPixelFormatInvalid?nil:pipeline(@"sheetVS",@"sheetRegionFS",false,false,true);
        return opaque && window && sheet && keep && replace && front;
    }
    // Only the render queue writes to live textures. Blit commands retain
    // the small staging buffers until both views have consumed the change.
    bool update(id<MTLCommandBuffer> command,const Frame& state){
        if(state.patches==applied)return true;
        if(!state.patches)return false;
        id<MTLBlitCommandEncoder> blit=nil;
        for(size_t cell=0;cell<state.patches->size();cell++){
            const auto& patch=(*state.patches)[cell];
            if(!patch || (applied && (*applied)[cell]==patch))continue;
            const auto& a=*patch;
            if(a.width<=0 || a.height<=0 || a.x<0 || a.y<0 ||
               a.x+a.width>print->width || a.y+a.height>print->height ||
               a.bgra.size()!=size_t(a.width)*a.height*4 || (!a.letters.empty() && a.letters.size()!=size_t(a.width)*a.height)){
                [blit endEncoding];return false;
            }
            if(!blit)blit=[command blitCommandEncoder];
            if(!blit)return false;
            auto copy=[&](id<MTLTexture> target,const uint8_t* data,int bpp){
                const NSUInteger row=a.width*bpp,stride=(row+255)&~NSUInteger(255);
                auto stage=[command.device newBufferWithLength:stride*a.height options:MTLResourceStorageModeShared];
                if(!stage)return false;
                auto* dest=static_cast<uint8_t*>(stage.contents);
                for(int y=0;y<a.height;y++)memcpy(dest+y*stride,data+y*row,row);
                [blit copyFromBuffer:stage sourceOffset:0 sourceBytesPerRow:stride sourceBytesPerImage:stride*a.height
                    sourceSize:MTLSizeMake(a.width,a.height,1) toTexture:target destinationSlice:0
                    destinationLevel:0 destinationOrigin:MTLOriginMake(a.x,a.y,0)];
                return true;
            };
            if(!copy(ink,a.bgra.data(),4) || (!a.letters.empty() && !copy(letters,a.letters.data(),1))){
                [blit endEncoding];return false;
            }
        }
        [blit endEncoding];applied=state.patches;
        return true;
    }
    bool prepare(id<MTLCommandBuffer> command,const Frame& state){
        auto device=command.device;
        if(!state.ink || !state.mesh || state.mesh->indices.empty())return false;
        if(state.ink!=print){
            const auto& a=*state.ink;
            if(a.width<=0 || a.height<=0 || a.bgra.size()!=size_t(a.width)*a.height*4 ||
               a.letters.size()!=size_t(a.width)*a.height)return false;
            auto upload=[&](MTLPixelFormat format,const uint8_t* data,int stride){
                auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:a.width height:a.height mipmapped:NO];
                d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;
                auto texture=[device newTextureWithDescriptor:d];
                [texture replaceRegion:MTLRegionMake2D(0,0,a.width,a.height) mipmapLevel:0 withBytes:data bytesPerRow:stride];
                return texture;
            };
            ink=upload(MTLPixelFormatBGRA8Unorm_sRGB,a.bgra.data(),a.width*4);
            letters=upload(MTLPixelFormatR8Unorm,a.letters.data(),a.width);
            if(!ink || !letters)return false;
            print=state.ink;applied.reset();
        }
        if(!update(command,state)){print.reset();return false;}
        if(state.mesh!=shape){
            auto buffer=[&](const auto& v){
                return [device newBufferWithBytes:v.data() length:v.size()*sizeof(v[0]) options:MTLResourceStorageModeShared];
            };
            vertices=buffer(state.mesh->vertices);indices=buffer(state.mesh->indices);tiles=buffer(state.mesh->tiles);
            if(!vertices || !tiles || !indices)return false;
            shape=state.mesh;
        }
        return true;
    }
    void draw(id<MTLRenderCommandEncoder> enc,const Uniform& u){
        [enc setVertexBuffer:vertices offset:0 atIndex:0];[enc setVertexBuffer:tiles offset:0 atIndex:1];
        [enc setVertexBytes:&u length:sizeof(u) atIndex:2];
        [enc setFragmentBuffer:tiles offset:0 atIndex:1];
        [enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:shape->indices.size()
            indexType:MTLIndexTypeUInt16 indexBuffer:indices indexBufferOffset:0];
    }
    void drawIDs(id<MTLRenderCommandEncoder> enc,const Uniform& u,const uint32_t* values){
        if(!tracking || !shape)return;
        [enc setDepthStencilState:visible];
        [enc setRenderPipelineState:tracking];
        [enc setFragmentTexture:ink atIndex:0];
        [enc setFragmentBytes:values length:133*sizeof(uint32_t) atIndex:0];
        draw(enc,u);
    }
    bool encode(id<MTLCommandBuffer> command,id<MTLTexture> world,id<MTLTexture> sceneDepth,id<MTLTexture> color,id<MTLTexture> depth,
                const Frame& state,const Eye* eyes,const MTLViewport* views,int count){
        if(!world || world==color || !color || !depth || !opaque || !window || !sheet ||
           world.textureType!=MTLTextureType2D || color.textureType!=MTLTextureType2D ||
           depth.textureType!=MTLTextureType2D || color.sampleCount!=1 || world.sampleCount!=1 ||
           depth.sampleCount!=1 || color.width!=depth.width || color.height!=depth.height ||
           world.framebufferOnly || (world.usage!=MTLTextureUsageUnknown && !(world.usage&MTLTextureUsageShaderRead)))return false;
        const bool waiting=state.portal && !state.arriving;
        if(state.arriving && (!sceneDepth || sceneDepth==depth || sceneDepth.sampleCount!=1 ||
            sceneDepth.textureType!=MTLTextureType2D || sceneDepth.framebufferOnly ||
            (sceneDepth.usage!=MTLTextureUsageUnknown && !(sceneDepth.usage&MTLTextureUsageShaderRead))))return false;
        for(int i=0;i<count;i++)if(!fits(views[i],color) || !fits(views[i],world) ||
            (state.arriving && !fits(views[i],sceneDepth)))return false;
        const bool show=prepare(command,state);
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        auto target=pass.colorAttachments[0];target.texture=color;
        // While the player decides, clear BOTH eyes to system passthrough.
        // The world may already be loaded, but it contributes no colour or depth.
        target.loadAction=waiting?MTLLoadActionClear:MTLLoadActionLoad;
        target.clearColor=MTLClearColorMake(0.,0.,0.,0.);target.storeAction=MTLStoreActionStore;
        pass.depthAttachment.texture=depth;
        pass.depthAttachment.loadAction=waiting?MTLLoadActionClear:MTLLoadActionLoad;
        pass.depthAttachment.clearDepth=0.;pass.depthAttachment.storeAction=MTLStoreActionStore;
        auto enc=[command renderCommandEncoderWithDescriptor:pass];
        if(!enc)return false;
        enc.label=@"SAO mixed entry and glass";
        for(int i=0;i<count;i++){
            const auto v=views[i];auto u=parameters(eyes[i],state,v);
            [enc setViewport:v];
            [enc setScissorRect:MTLScissorRect{NSUInteger(v.originX),NSUInteger(v.originY),NSUInteger(v.width),NSUInteger(v.height)}];
            [enc setFragmentBytes:&u length:sizeof(u) atIndex:0];[enc setFragmentTexture:world atIndex:0];
            if(!state.portal){
                [enc setDepthStencilState:keep];[enc setRenderPipelineState:opaque];
                [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            }else if(state.arriving){
                [enc setDepthStencilState:replace];[enc setRenderPipelineState:window];
                [enc setFragmentTexture:sceneDepth atIndex:1];
                [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            }
            if(show){
                [enc setDepthStencilState:state.rescue?replace:front];[enc setRenderPipelineState:sheet];
                [enc setFragmentTexture:ink atIndex:1];[enc setFragmentTexture:letters atIndex:2];
                draw(enc,u);
            }
        }
        [enc endEncoding];
        return !state.mesh || state.mesh->indices.empty() || show;
    }
};
}
