// macOS GPU backend. All character geometry and posing lives in the UE C++ module.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>
#import <simd/simd.h>
#include "Colour.h"
#include <cstdio>
#include <fstream>
#include <array>
#include <filesystem>
#include <cstring>
namespace ain::studio {
static void check(bool ok,NSError* error, const char* label){
    if(!ok)throw std::runtime_error(error ? error.localizedDescription.UTF8String : label);
}
static simd_float4 xyz(V p,double w=0){return simd_make_float4(float(p.x),float(p.y),float(p.z),float(w));}
struct Workshop::Implementation{
    id<MTLDevice> gpu;
    id<MTLCommandQueue> queue;
    id<MTLLibrary> shaders;
    id<MTLRenderPipelineState> meshRaster,lightRaster;
    id<MTLComputePipelineState> composite;
    id<MTLDepthStencilState> nearer;
    id<MTLTexture> zbuf,normals,depth,shadow,pigment,film;
    id<MTLBuffer> vertices,elements,atlas;
    int width,height;
    Implementation(int w,int h,int s,int side):width(w),height(h){
        gpu=MTLCreateSystemDefaultDevice();check(gpu,nil,"no Metal GPU");
        queue=[gpu newCommandQueue];
        NSError* err=nil;
        NSString* source=[NSString stringWithContentsOfFile:@"Woven.metal" encoding:NSUTF8StringEncoding error:&err];
        check(source,err,"Metal source not found");
        shaders=[gpu newLibraryWithSource:source options:nil error:&err];
        check(shaders,err,"compile Metal");
        auto makePipeline=[&](bool shadowPass){
            auto desc=[MTLRenderPipelineDescriptor new];
            desc.vertexFunction=[shaders newFunctionWithName:shadowPass?@"shadeMap":@"castView"];
            if(!shadowPass){
                desc.fragmentFunction=[shaders newFunctionWithName:@"clay"];
                desc.colorAttachments[0].pixelFormat=MTLPixelFormatRGBA16Float;
                desc.colorAttachments[1].pixelFormat=MTLPixelFormatR32Float;
                desc.colorAttachments[2].pixelFormat=MTLPixelFormatRGBA8Unorm;
            }
            if(shadowPass)desc.fragmentFunction=[shaders newFunctionWithName:@"silhouette"];
            desc.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
            NSError* msg=nil;auto res=[gpu newRenderPipelineStateWithDescriptor:desc error:&msg];
            check(res,msg,"render pipeline");return res;
        };
        meshRaster=makePipeline(false);lightRaster=makePipeline(true);
        std::vector<unsigned char> atlasBytes(4096*4,0);
        for (unsigned part=0;part<2;++part) for (unsigned slot=0;slot<50;++slot){
            auto path=std::string("geom/mask-")+std::to_string(part)+"-"+std::to_string(slot)+".rg";
            if(!std::filesystem::exists(path))continue;
            std::ifstream src(path,std::ios::binary);
            unsigned width_=0,height_=0;
            src.read((char*)&width_,4);src.read((char*)&height_,4);
            if(width_>8192||height_>8192||!src)throw std::runtime_error("mask");
            unsigned entry[4]={unsigned(atlasBytes.size()),width_,height_,0};
            std::memcpy(atlasBytes.data()+16*((part+1)*100+slot),entry,sizeof(entry));
            size_t start=atlasBytes.size(),nn=size_t(width_)*height_*2;
            atlasBytes.resize(start+nn);src.read((char*)atlasBytes.data()+start,nn);
            if(!src)throw std::runtime_error("short mask");
        }
        atlas=[gpu newBufferWithBytes:atlasBytes.data() length:atlasBytes.size() options:MTLResourceStorageModeShared];
        check(atlas,nil,"atlas allocation");
        composite=[gpu newComputePipelineStateWithFunction:[shaders newFunctionWithName:@"composite"] error:&err];
        check(composite,err,"compose");
        auto ds=[MTLDepthStencilDescriptor new];
        ds.depthCompareFunction=MTLCompareFunctionLess;ds.depthWriteEnabled=YES;
        nearer=[gpu newDepthStencilStateWithDescriptor:ds];
        auto makeTexture=[&](MTLPixelFormat pf,int x,int y,bool output=false){
            auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:pf width:x height:y mipmapped:NO];
            desc.storageMode=output?MTLStorageModeShared:MTLStorageModePrivate;
            desc.usage=output?MTLTextureUsageShaderWrite:(MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead);
            auto tex=[gpu newTextureWithDescriptor:desc];check(tex,nil,"texture allocation failed");return tex;
        };
        normals=makeTexture(MTLPixelFormatRGBA16Float,w*s,h*s);
        depth=makeTexture(MTLPixelFormatR32Float,w*s,h*s);
        zbuf=makeTexture(MTLPixelFormatDepth32Float,w*s,h*s);
        shadow=makeTexture(MTLPixelFormatDepth32Float,side,side);
        pigment=makeTexture(MTLPixelFormatRGBA8Unorm,w*s,h*s);
        film=makeTexture(MTLPixelFormatRGBA8Unorm,w,h,true);
        fprintf(stderr,"Fitting  %s  %dx%d  ss=%d  shadow=%d\n",gpu.name.UTF8String,w,h,s,side);
    }
    void paint(const Geometry& g,const Camera& c,Plate& out){
        if(out.width!=width||out.height!=height||g.indices.empty()||g.points.empty())throw std::runtime_error("invalid frame");
        const auto bytes=g.points.size()*sizeof(Geometry::Point),count=g.indices.size()*sizeof(uint32_t);
        if(!vertices||vertices.length<bytes)vertices=[gpu newBufferWithLength:bytes+8388608 options:MTLResourceStorageModeShared];
        if(!elements||elements.length<count)elements=[gpu newBufferWithLength:count+4194304 options:MTLResourceStorageModeShared];
        std::memcpy(vertices.contents,g.points.data(),bytes);
        std::memcpy(elements.contents,g.indices.data(),count);
        const V direction=unit(c.center-c.eye),right=unit(cross(direction,Z)),up=cross(right,direction);
        V key=unit(right*std::sin(c.light)-direction*std::cos(c.light)+Z*.89);
        const V axis=unit(cross(-key,Z));
        const double ry=c.span*.5/(c.perspective?length(c.center-c.eye):1.);
        simd_float4 uniforms[]={xyz(c.eye),xyz(direction,double(c.perspective)),xyz(right,ry*width/height),xyz(up,ry),
            xyz(c.center,c.shadowSpan),xyz(key),xyz(axis),xyz(cross(axis,-key)),xyz({c.radius,c.backdrop,0}),xyz({double(c.floor),c.base.x,c.base.y},c.stageSize)};
        auto commands=[queue commandBuffer];
        auto pass=[&](bool light){
            auto desc=[MTLRenderPassDescriptor renderPassDescriptor];
            desc.depthAttachment.texture=light?shadow:zbuf;
            desc.depthAttachment.clearDepth=1.;desc.depthAttachment.loadAction=MTLLoadActionClear;
            desc.depthAttachment.storeAction=light?MTLStoreActionStore:MTLStoreActionDontCare;
            if(!light)for(int k=0;k<3;k++){
                desc.colorAttachments[k].texture=k==2?pigment:k?depth:normals;
                desc.colorAttachments[k].loadAction=MTLLoadActionClear;
                desc.colorAttachments[k].storeAction=MTLStoreActionStore;
                desc.colorAttachments[k].clearColor=MTLClearColorMake(0,0,0,0);
            }
            auto draw=[commands renderCommandEncoderWithDescriptor:desc];
            [draw setCullMode:MTLCullModeNone];
            [draw setDepthStencilState:nearer];
            [draw setRenderPipelineState:light?lightRaster:meshRaster];
            [draw setVertexBuffer:vertices offset:0 atIndex:0];
            [draw setVertexBytes:uniforms length:sizeof(uniforms) atIndex:1];
            [draw setFragmentBuffer:atlas offset:0 atIndex:0];
            [draw drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:g.indices.size()
                          indexType:MTLIndexTypeUInt32 indexBuffer:elements indexBufferOffset:0];
            [draw endEncoding];
        };
        pass(true);pass(false);
        auto enc=[commands computeCommandEncoder];
        [enc setComputePipelineState:composite];
        [enc setBytes:uniforms length:sizeof(uniforms) atIndex:0];
        [enc setTexture:normals atIndex:0];[enc setTexture:depth atIndex:1];
        [enc setTexture:shadow atIndex:2];[enc setTexture:film atIndex:3];[enc setTexture:pigment atIndex:4];
        [enc dispatchThreads:MTLSizeMake(width,height,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
        [enc endEncoding];[commands commit];[commands waitUntilCompleted];
        check(commands.status==MTLCommandBufferStatusCompleted,commands.error,"GPU failure");
        [film getBytes:out.pixels.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
    }
};
Workshop::Workshop(int w,int h,int s,int shadow):impl(new Implementation(w,h,s,shadow)){}
Workshop::~Workshop(){delete impl;}
void Workshop::paint(const Geometry& g,const Camera& c,Plate& out){@autoreleasepool{impl->paint(g,c,out);}}
static CGContextRef canvas(const Plate& im){
    auto gray=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto ctx=CGBitmapContextCreate((void*)im.pixels.data(),im.width,im.height,8,4*im.width,gray,kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(gray);return ctx;
}
void Plate::png(const std::string& path)const{
    @autoreleasepool{
        auto ctx=canvas(*this);
        CGImageRef frame=CGBitmapContextCreateImage(ctx);
        NSURL* file=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
        CGImageDestinationRef writer=CGImageDestinationCreateWithURL((__bridge CFURLRef)file,CFSTR("public.png"),1,nil);
        check(writer,nil,"create image");
        CGImageDestinationAddImage(writer,frame,nil); const bool ok=CGImageDestinationFinalize(writer);
        CFRelease(writer);CGImageRelease(frame);CGContextRelease(ctx);
        check(ok,nil,"save png");
    }
}
void Plate::type(const std::string& text,double x,double y,double size,uint32_t ink,double spacing,bool center,bool bold){
    @autoreleasepool{
        auto ctx=canvas(*this);
        auto font=CTFontCreateWithName(bold?CFSTR("PingFangSC-Semibold"):CFSTR("PingFangSC-Regular"),size,nullptr);
        auto color=CGColorCreateSRGB(((ink>>16)&255)/255.,((ink>>8)&255)/255.,(ink&255)/255.,1.);
        NSDictionary* attrib=@{(__bridge id)kCTFontAttributeName:(__bridge id)font,(__bridge id)kCTKernAttributeName:@(spacing),
             (__bridge id)kCTForegroundColorAttributeName:(__bridge id)color};
        auto content=[[NSAttributedString alloc] initWithString:[NSString stringWithUTF8String:text.c_str()] attributes:attrib];
        auto line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)content);
        const double w=CTLineGetTypographicBounds(line,nullptr,nullptr,nullptr);
        CGContextSetTextPosition(ctx,x-(center?(w-spacing)/2:0),height-y); CTLineDraw(line,ctx);
        CFRelease(line); CGColorRelease(color); CFRelease(font);CGContextRelease(ctx);
    }
}
} // namespace ain::studio
