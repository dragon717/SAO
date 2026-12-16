// Local off-line Metal transport. Producer and consumer share linear Blender pixels in unified memory.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

static id<MTLDevice> gpu;
static id<MTLCommandQueue> commands;
static id<MTLComputePipelineState> illuminate, travel;
static id<MTLTexture> clouds, detail, light, solid;
static const unsigned char *sunCache;
void aerial_shadow(const unsigned char *p){ sunCache=p; }
static id<MTLBuffer> input, distanceZ, output;
static NSUInteger allocated;

static id<MTLTexture> volume(NSUInteger x,NSUInteger y,NSUInteger z,MTLPixelFormat format,
                             const unsigned char* data,NSUInteger stride) {
    MTLTextureDescriptor *desc=[[MTLTextureDescriptor alloc] init];
    desc.textureType=MTLTextureType3D;
    desc.width=x;desc.height=y;desc.depth=z;desc.pixelFormat=format;
    desc.storageMode=data ? MTLStorageModeShared : MTLStorageModePrivate;
    desc.usage=data ? MTLTextureUsageShaderRead : MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;
    id<MTLTexture> tex=[gpu newTextureWithDescriptor:desc];
    if (data) [tex replaceRegion:MTLRegionMake3D(0,0,0,x,y,z) mipmapLevel:0 slice:0
                  withBytes:data bytesPerRow:x*stride bytesPerImage:x*y*stride];
    return tex;
}
static int complete(id<MTLCommandBuffer> cb,id<MTLComputeCommandEncoder> encoder) {
    [encoder endEncoding];[cb commit];[cb waitUntilCompleted];
    if (cb.status==MTLCommandBufferStatusError) {
        fprintf(stderr,"%s\n",cb.error.description.UTF8String);
        return 2;
    }
    return 0;
}
int aerial_open(const char *source,const unsigned char *vdb,const unsigned char *noise,const float *sun,int seed) {
    @autoreleasepool {
        gpu=MTLCreateSystemDefaultDevice();
        if (!gpu) return 11;
        commands=[gpu newCommandQueue];
        NSError *err=nil;
        NSString *code=[NSString stringWithContentsOfFile:[NSString stringWithUTF8String:source] encoding:NSUTF8StringEncoding error:&err];
        if (!code) return 12;
        id<MTLLibrary> lib=[gpu newLibraryWithSource:code options:nil error:&err];
        if (!lib) {fprintf(stderr,"%s\n",err.description.UTF8String);return 13;}
        illuminate=[gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:@"illuminate"] error:&err];
        travel=[gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:@"march"] error:&err];
        if (!illuminate || !travel){fprintf(stderr,"%s\n",err.description.UTF8String);return 14;}
        clouds=volume(768,768,200,MTLPixelFormatR8Unorm,vdb,1);
        detail=volume(128,128,128,MTLPixelFormatRGBA8Unorm,noise,4);
        light=volume(768,768,200,MTLPixelFormatRGBA8Unorm,NULL,4);
        const unsigned char blank[4]={0,0,0,0};
        solid=sunCache?volume(256,256,176,MTLPixelFormatRGBA8Unorm,sunCache,4):volume(1,1,1,MTLPixelFormatRGBA8Unorm,blank,4);
        sunCache=NULL;
        if(!clouds || !detail || !light || !solid)return 15;
        // Work in slabs on shared graphics devices. Every slab reads the unchanged source volume.
        for (unsigned int z=0;z<200;z+=16) {
            @autoreleasepool {
                id<MTLCommandBuffer> cmd=[commands commandBuffer];
                id<MTLComputeCommandEncoder> enc=[cmd computeCommandEncoder];
                [enc setComputePipelineState:illuminate];
                [enc setTexture:clouds atIndex:0];[enc setTexture:light atIndex:1];[enc setTexture:solid atIndex:2];
                [enc setBytes:sun length:16 atIndex:0];
                [enc setBytes:&z length:4 atIndex:1];
                [enc dispatchThreads:MTLSizeMake(768,768,MIN(16,200-z)) threadsPerThreadgroup:MTLSizeMake(8,8,2)];
                if(complete(cmd,enc))return 16;
            }
        }
        fprintf(stderr,"Air · %s · %u\n",gpu.name.UTF8String,seed);
    }
    return 0;
}
int aerial_draw(unsigned width,unsigned height,const float *p,const float *rgba,const float *depth,float *result) {
    @autoreleasepool {
        NSUInteger size=(NSUInteger)width*height*4*sizeof(float);
        if(size>allocated) {
            input=[gpu newBufferWithLength:size options:MTLResourceStorageModeShared];
            distanceZ=[gpu newBufferWithLength:size/4 options:MTLResourceStorageModeShared];
            output=[gpu newBufferWithLength:size options:MTLResourceStorageModeShared];
            allocated=size;
        }
        if (!input || !distanceZ || !output) return 22;
        memcpy(input.contents,rgba,size);memcpy(distanceZ.contents,depth,size/4);
        for(unsigned y=0;y<height;y+=384){
            @autoreleasepool {
                id<MTLCommandBuffer> cmd=[commands commandBuffer];
                id<MTLComputeCommandEncoder> enc=[cmd computeCommandEncoder];
                [enc setComputePipelineState:travel];
                [enc setTexture:light atIndex:0];[enc setTexture:detail atIndex:1];[enc setTexture:solid atIndex:2];
                [enc setBuffer:input offset:0 atIndex:0];[enc setBuffer:distanceZ offset:0 atIndex:1];
                [enc setBuffer:output offset:0 atIndex:2];
                [enc setBytes:p length:128 atIndex:3];[enc setBytes:&y length:4 atIndex:4];
                [enc dispatchThreads:MTLSizeMake(width,MIN(384,height-y),1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
                if(complete(cmd,enc))return 23;
            }
        }
        memcpy(result,output.contents,size);
    }
    return 0;
}
void aerial_close(void) {
    input=nil;distanceZ=nil;output=nil;allocated=0;
    clouds=nil;detail=nil;solid=nil;light=nil;illuminate=nil;travel=nil;commands=nil;gpu=nil;
}

