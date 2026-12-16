// Native film gate for Blender on unified-memory Apple GPUs.
// Mesh corners are from evaluated Blender geometry. Materials, sun, optics and shutter are supplied per pass.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <math.h>
static id<MTLDevice> device;
static id<MTLCommandQueue> queue;
static id<MTLComputePipelineState> rays, skylight, occlusion;
static id<MTLAccelerationStructure> scene;
static id<MTLBuffer> positions, surface, materials, indirect, colour, z;
static id<MTLTexture> paint, bump, dome;
static NSUInteger capacity;
static unsigned vertexCount;
static int submit(id<MTLCommandBuffer> cb) {
    [cb commit];
    [cb waitUntilCompleted];
    if (cb.status==MTLCommandBufferStatusError) {
        fprintf(stderr,"Film execution: %s\n",cb.error.description.UTF8String);
        return 1;
    }
    return 0;
}
static id<MTLTexture> photographs(void* base,unsigned side,unsigned layers,MTLPixelFormat format) {
    MTLTextureDescriptor *p=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:side height:side mipmapped:YES];
    p.textureType=MTLTextureType2DArray;
    p.arrayLength=layers;
    p.usage=MTLTextureUsageShaderRead;
    p.storageMode=MTLStorageModeShared;
    id<MTLTexture> texture=[device newTextureWithDescriptor:p];
    if(!texture)return nil;
    for(unsigned i=0;i<layers;i++) {
        [texture replaceRegion:MTLRegionMake2D(0,0,side,side) mipmapLevel:0 slice:i
                    withBytes:(char*)base+4*side*side*i bytesPerRow:side*4 bytesPerImage:4*side*side];
    }
    return texture;
}
static int loadGPU(const char *program) {
    device=MTLCreateSystemDefaultDevice();
    if (!device || !device.supportsRaytracing) return 11;
    queue=[device newCommandQueue];
    NSError *error=nil;
    NSString *path=[NSString stringWithUTF8String:program];
    NSString *src=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:&error];
    if (!src) return 12;
    MTLCompileOptions *options=[MTLCompileOptions new];
    if (@available(macOS 15.0,*))options.mathMode=MTLMathModeSafe;
    id<MTLLibrary> lib=[device newLibraryWithSource:src options:options error:&error];
    if (lib) {
        rays=[device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"expose"] error:&error];
        skylight=[device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"ambient"] error:&error];
    }
    if(lib)occlusion=[device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"shelter"] error:&error];
    if(!lib || !rays || !skylight || !occlusion) {
        fprintf(stderr,"Compiler: %s\n",error.description.UTF8String);
        return 13;
    }
    fprintf(stderr,"Optical transport: %s, HW traversal, %lu threads\n",device.name.UTF8String,rays.maxTotalThreadsPerThreadgroup);
    return 0;
}
int film_check(const char *program) {
    @autoreleasepool {return loadGPU(program);}
}
static int structure(void *xyz,void *attrs,unsigned count) {
    positions=[device newBufferWithBytes:xyz length:36UL*count options:MTLResourceStorageModeShared];
    surface=[device newBufferWithBytes:attrs length:72UL*count options:MTLResourceStorageModeShared];
    indirect=[device newBufferWithLength:24UL*count options:MTLResourceStorageModePrivate];
    if (!positions || !surface || !indirect) return 22;
    MTLAccelerationStructureTriangleGeometryDescriptor *geo=[MTLAccelerationStructureTriangleGeometryDescriptor descriptor];
    geo.vertexBuffer=positions;
    geo.vertexStride=12;
    geo.vertexFormat=MTLAttributeFormatFloat3;
    geo.triangleCount=count;
    geo.opaque=YES;
    MTLPrimitiveAccelerationStructureDescriptor *desc=[MTLPrimitiveAccelerationStructureDescriptor descriptor];
    desc.geometryDescriptors=@[geo];
    MTLAccelerationStructureSizes sizes=[device accelerationStructureSizesWithDescriptor:desc];
    scene=[device newAccelerationStructureWithSize:sizes.accelerationStructureSize];
    id<MTLBuffer> scratch=[device newBufferWithLength:sizes.buildScratchBufferSize options:MTLResourceStorageModePrivate];
    if(!scene || !scratch)return 23;
    id<MTLCommandBuffer> buf=[queue commandBuffer];
    id<MTLAccelerationStructureCommandEncoder> build=[buf accelerationStructureCommandEncoder];
    [build buildAccelerationStructure:scene descriptor:desc scratchBuffer:scratch scratchBufferOffset:0];
    [build endEncoding];
    return submit(buf);
}
int film_open(const char *program,void *xyz,void *attrs,unsigned count,void *model,unsigned modelCount,
              void *maps,void *relief,unsigned resolution,unsigned layers,void *sky,unsigned width,unsigned height) {
    @autoreleasepool {
        int e=loadGPU(program);if(e)return e;
        vertexCount=count*3;
        int status=0;
        @autoreleasepool {status=structure(xyz,attrs,count);}
        if(status)return status;
        materials=[device newBufferWithBytes:model length:modelCount*64 options:MTLResourceStorageModeShared];
        paint=photographs(maps,resolution,layers,MTLPixelFormatRGBA8Unorm_sRGB);
        bump=photographs(relief,resolution,layers,MTLPixelFormatRGBA8Unorm);
        MTLTextureDescriptor *desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:width height:height mipmapped:YES];
        desc.usage=MTLTextureUsageShaderRead;
        desc.storageMode=MTLStorageModeShared;
        dome=[device newTextureWithDescriptor:desc];
        if(!materials || !paint || !bump || !dome)return 24;
        [dome replaceRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0 withBytes:sky bytesPerRow:width*8];
        id<MTLCommandBuffer> buf=[queue commandBuffer];
        id<MTLBlitCommandEncoder> enc=[buf blitCommandEncoder];
        [enc generateMipmapsForTexture:paint];
        [enc generateMipmapsForTexture:bump];
        [enc generateMipmapsForTexture:dome];
        [enc endEncoding];
        fprintf(stderr,"Geometry: %d triangles, memory %.1f MiB\n",count,device.currentAllocatedSize/1048576.);
        return submit(buf);
    }
}
static id<MTLComputeCommandEncoder> bindScene(id<MTLCommandBuffer> cb,id<MTLComputePipelineState> pipeline,const float *settings) {
    id<MTLComputeCommandEncoder> enc=[cb computeCommandEncoder];
    [enc setComputePipelineState:pipeline];
    [enc setAccelerationStructure:scene atBufferIndex:0];
    [enc setBuffer:positions offset:0 atIndex:1];
    [enc setBuffer:surface offset:0 atIndex:2];
    [enc setBuffer:materials offset:0 atIndex:3];
    [enc setBuffer:indirect offset:0 atIndex:4];
    [enc setBytes:settings length:256 atIndex:5];
    [enc setTexture:paint atIndex:0];
    [enc setTexture:bump atIndex:1];
    [enc setTexture:dome atIndex:2];
    return enc;
}
int film_bounce(const float *settings) {
    unsigned batch=262144;
    for(unsigned i=0;i<vertexCount;i+=batch) {
        @autoreleasepool {
            id<MTLCommandBuffer> buf=[queue commandBuffer];
            id<MTLComputeCommandEncoder> enc=bindScene(buf,skylight,settings);
            [enc setBytes:&i length:sizeof(i) atIndex:6];
            [enc dispatchThreads:MTLSizeMake(MIN(vertexCount-i,batch),1,1) threadsPerThreadgroup:MTLSizeMake(64,1,1)];
            [enc endEncoding];
            if(submit(buf))return 25;
        }
    }
    return 0;
}
int film_draw(const float *settings,unsigned width,unsigned height,void *image,void *depth) {
    @autoreleasepool {
        const unsigned band=96;
        NSUInteger length=16UL*width*band;
        if (length>capacity) {
            colour=[device newBufferWithLength:length options:MTLResourceStorageModeShared];
            z=[device newBufferWithLength:length/4 options:MTLResourceStorageModeShared];
            capacity=length;
        }
        if(!colour||!z)return 26;
        for(unsigned y=0;y<height;y+=band){
            @autoreleasepool {
                unsigned h=MIN(height-y,band);
                id<MTLCommandBuffer> buf=[queue commandBuffer];
                id<MTLComputeCommandEncoder> enc=bindScene(buf,rays,settings);
                [enc setBytes:&y length:4 atIndex:6];
                [enc setBuffer:colour offset:0 atIndex:7];
                [enc setBuffer:z offset:0 atIndex:8];
                [enc dispatchThreads:MTLSizeMake(width,h,1) threadsPerThreadgroup:MTLSizeMake(8,8,1)];
                [enc endEncoding];
                if(submit(buf))return 27;
                memcpy((float*)image+4UL*y*width,colour.contents,16UL*width*h);
                memcpy((float*)depth+1UL*y*width,z.contents,4UL*width*h);
            }
        }
        return 0;
    }
}
int film_shelter(const float *source,void *dest) {
    @autoreleasepool {
        const unsigned count=8;
        NSUInteger stride=256*256*4;
        id<MTLBuffer> buf=[device newBufferWithLength:stride*count options:MTLResourceStorageModeShared];
        if(!buf)return 29;
        for(unsigned slice=0;slice<176;slice+=count) {
            @autoreleasepool {
                id<MTLCommandBuffer> cb=[queue commandBuffer];
                id<MTLComputeCommandEncoder> enc=[cb computeCommandEncoder];
                [enc setComputePipelineState:occlusion];
                [enc setAccelerationStructure:scene atBufferIndex:0];
                [enc setBuffer:buf offset:0 atIndex:1];
                [enc setBytes:source length:16 atIndex:2];
                [enc setBytes:&slice length:4 atIndex:3];
                [enc dispatchThreads:MTLSizeMake(256,256,count) threadsPerThreadgroup:MTLSizeMake(8,8,1)];
                [enc endEncoding];
                if(submit(cb))return 30;
                memcpy((char*)dest+stride*slice,buf.contents,stride*count);
            }
        }
    }
    return 0;
}
void film_close(void) {
    positions=nil;surface=nil;materials=nil;indirect=nil;scene=nil;paint=nil;bump=nil;dome=nil;
    colour=nil;z=nil;capacity=0;vertexCount=0;skylight=nil;rays=nil;occlusion=nil;queue=nil;device=nil;
}
