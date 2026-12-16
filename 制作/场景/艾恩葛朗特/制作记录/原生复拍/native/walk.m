// Instanced, animated Blender set, offline Metal render backend. Runtime never loads these buffers.
#import <Metal/Metal.h>
#import <Foundation/Foundation.h>
typedef unsigned int U;
typedef struct {
    U vertex,triangle,vertices,triangles,weight,keys,delta,cutout;
} Piece;
typedef struct {
    U points,triangles,parts,count,deltas,weights,shaders,layers,side,skyWidth,skyHeight,lamps;
} Layout;
static id<MTLDevice> gpu;
static id<MTLCommandQueue> queue;
static id<MTLComputePipelineState> walk,flex;
static id<MTLBuffer> bindMesh,positions,polygons,attributes,shapes,nodes,instances,weights,materials,emitters;
static id<MTLTexture> paint,relief,dome;
static id<MTLAccelerationStructure> world;
static MTLInstanceAccelerationStructureDescriptor *stage;
static NSMutableArray<MTLPrimitiveAccelerationStructureDescriptor*> *descriptors;
static NSMutableArray<id<MTLAccelerationStructure>> *accels;
static id<MTLBuffer> scratch,film;
static NSUInteger footprint;
static Layout settings;
static Piece *groups;
static BOOL built;

static int commit(id<MTLCommandBuffer> buf) {
    [buf commit];[buf waitUntilCompleted];
    if(buf.status==MTLCommandBufferStatusError){
        fprintf(stderr,"Metal: %s\n",buf.error.description.UTF8String);return 9;
    }
    return 0;
}
static id<MTLTexture> sampleMaps(void* pixels,U side,U layers,MTLPixelFormat type) {
    MTLTextureDescriptor *desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:type width:side height:side mipmapped:YES];
    desc.textureType=MTLTextureType2DArray;
    desc.arrayLength=layers;
    desc.usage=MTLTextureUsageShaderRead;
    desc.storageMode=MTLStorageModeShared;
    id<MTLTexture> tex=[gpu newTextureWithDescriptor:desc];
    if (!tex)return nil;
    for(U i=0;i<layers;i++){
        [tex replaceRegion:MTLRegionMake2D(0,0,side,side) mipmapLevel:0 slice:i
           withBytes:(char*)pixels+4UL*side*side*i bytesPerRow:4*side bytesPerImage:4*side*side];
    }
    return tex;
}
static id<MTLBuffer> load(void* base,size_t n) {
    if(n==0)return [gpu newBufferWithLength:16 options:MTLResourceStorageModeShared];
    return [gpu newBufferWithBytes:base length:n options:MTLResourceStorageModeShared];
}
int walk_compile(const char *file) {
    @autoreleasepool {
        gpu=MTLCreateSystemDefaultDevice();
        if(!gpu.supportsRaytracing)return 10;
        queue=[gpu newCommandQueue];
        NSError *err=nil;
        NSString *program=[NSString stringWithContentsOfFile:[NSString stringWithUTF8String:file] encoding:NSUTF8StringEncoding error:&err];
        if(!program)return 11;
        MTLCompileOptions *options=[MTLCompileOptions new];
        if (@available(macOS 15.0,*)) options.mathMode=MTLMathModeSafe;
        id<MTLLibrary> lib=[gpu newLibraryWithSource:program options:options error:&err];
        if(lib){
            flex=[gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:@"samplePose"] error:&err];
            walk=[gpu newComputePipelineStateWithFunction:[lib newFunctionWithName:@"photograph"] error:&err];
        }
        if(!lib||!walk||!flex){fprintf(stderr,"%s\n",err.description.UTF8String);return 12;}
        return 0;
    }
}
static void transform(const float *m) {
    MTLAccelerationStructureInstanceDescriptor *rows=instances.contents;
    memcpy(nodes.contents,m,settings.count*20UL*sizeof(float));
    for(U i=0;i<settings.count;i++){
        const float *src=m+i*20;
        float *matrix=(float*)&rows[i].transformationMatrix;
        for(U c=0;c<4;c++)for(U r=0;r<3;r++)matrix[c*3+r]=src[r*4+c];
        rows[i].options=MTLAccelerationStructureInstanceOptionDisableTriangleCulling;
        rows[i].mask=(U)src[15];
        rows[i].intersectionFunctionTableOffset=0;
        rows[i].accelerationStructureIndex=(U)src[16];
    }
}
static int indexScene(void) {
    descriptors=[NSMutableArray arrayWithCapacity:settings.parts];
    accels=[NSMutableArray arrayWithCapacity:settings.parts];
    NSUInteger space=0;
    for(U i=0;i<settings.parts;i++){
        Piece mesh=groups[i];
        MTLAccelerationStructureTriangleGeometryDescriptor *tri=[MTLAccelerationStructureTriangleGeometryDescriptor descriptor];
        tri.vertexBuffer=positions;
        tri.vertexFormat=MTLAttributeFormatFloat3;
        tri.vertexBufferOffset=12UL*mesh.vertex;
        tri.vertexStride=12;
        tri.indexBuffer=polygons;
        tri.indexType=MTLIndexTypeUInt32;
        tri.indexBufferOffset=12UL*mesh.triangle;
        tri.triangleCount=mesh.triangles;
        tri.opaque=!mesh.cutout;
        MTLPrimitiveAccelerationStructureDescriptor *desc=[MTLPrimitiveAccelerationStructureDescriptor descriptor];
        desc.geometryDescriptors=@[tri];
        if(mesh.keys)desc.usage=MTLAccelerationStructureUsageRefit;
        MTLAccelerationStructureSizes sizes=[gpu accelerationStructureSizesWithDescriptor:desc];
        space=MAX(space,MAX(sizes.buildScratchBufferSize,sizes.refitScratchBufferSize));
        id<MTLAccelerationStructure> accel=[gpu newAccelerationStructureWithSize:sizes.accelerationStructureSize];
        if(!accel)return 13;
        [accels addObject:accel];
        [descriptors addObject:desc];
    }
    stage=[MTLInstanceAccelerationStructureDescriptor descriptor];
    stage.instanceCount=settings.count;
    stage.instanceDescriptorBuffer=instances;
    stage.instancedAccelerationStructures=accels;
    stage.usage=MTLAccelerationStructureUsageRefit;
    MTLAccelerationStructureSizes sizes=[gpu accelerationStructureSizesWithDescriptor:stage];
    space=MAX(space,MAX(sizes.buildScratchBufferSize,sizes.refitScratchBufferSize));
    world=[gpu newAccelerationStructureWithSize:sizes.accelerationStructureSize];
    scratch=[gpu newBufferWithLength:MAX(space,128UL) options:MTLResourceStorageModePrivate];
    if(!world || !scratch)return 14;
    fprintf(stderr,"Native %s, %u parts, %u placements, %u triangles, %.1f MiB\n",gpu.name.UTF8String,settings.parts,settings.count,settings.triangles,gpu.currentAllocatedSize/1048576.);
    return 0;
}
static void build(id<MTLCommandBuffer> buf,id<MTLAccelerationStructure> tree,MTLAccelerationStructureDescriptor *desc) {
    id<MTLAccelerationStructureCommandEncoder> enc=[buf accelerationStructureCommandEncoder];
    if (built) [enc refitAccelerationStructure:tree descriptor:desc destination:nil scratchBuffer:scratch scratchBufferOffset:0];
    else [enc buildAccelerationStructure:tree descriptor:desc scratchBuffer:scratch scratchBufferOffset:0];
    [enc endEncoding];
}
int walk_pose(const float *xforms,const float *coefficients,const float *lights) {
    @autoreleasepool {
        transform(xforms);
        if(settings.weights)memcpy(weights.contents,coefficients,settings.weights*4UL);
        if(settings.lamps)memcpy(emitters.contents,lights,settings.lamps*64UL);
        id<MTLCommandBuffer> buf=[queue commandBuffer];
        if(settings.weights){
            id<MTLComputeCommandEncoder> enc=[buf computeCommandEncoder];
            [enc setComputePipelineState:flex];
            [enc setBuffer:bindMesh offset:0 atIndex:0];
            [enc setBuffer:positions offset:0 atIndex:1];
            [enc setBuffer:shapes offset:0 atIndex:2];
            [enc setBuffer:weights offset:0 atIndex:3];
            for (U i=0;i<settings.parts;i++)if(groups[i].keys){
                [enc setBytes:&groups[i] length:sizeof(Piece) atIndex:4];
                [enc dispatchThreads:MTLSizeMake(groups[i].vertices,1,1) threadsPerThreadgroup:MTLSizeMake(64,1,1)];
            }
            [enc endEncoding];
        }
        for (U i=0;i<settings.parts;i++)if(!built||groups[i].keys)build(buf,accels[i],descriptors[i]);
        build(buf,world,stage);
        int code=commit(buf);
        if (!code)built=YES;
        return code;
    }
}
int walk_open(const char *program,Layout *size,void **data) {
    @autoreleasepool {
        settings=*size;
        int code=walk_compile(program);if(code)return code;
        built=NO;
        groups=malloc(sizeof(Piece)*size->parts);
        memcpy(groups,data[0],size->parts*sizeof(Piece));
        bindMesh=load(data[1],12UL*size->points);
        positions=size->weights?load(data[1],12UL*size->points):bindMesh;
        polygons=load(data[2],12UL*size->triangles);
        attributes=load(data[3],72UL*size->triangles);
        shapes=load(data[4],12UL*size->deltas);
        materials=load(data[5],80UL*size->shaders);
        nodes=[gpu newBufferWithLength:80UL*size->count options:MTLResourceStorageModeShared];
        instances=[gpu newBufferWithLength:sizeof(MTLAccelerationStructureInstanceDescriptor)*size->count options:MTLResourceStorageModeShared];
        weights=[gpu newBufferWithLength:MAX(16UL,4UL*size->weights) options:MTLResourceStorageModeShared];
        emitters=[gpu newBufferWithLength:MAX(64UL,64UL*size->lamps) options:MTLResourceStorageModeShared];
        if (!positions||!polygons||!attributes||!materials||!shapes||!weights||!emitters||!nodes||!instances)return 15;
        paint=sampleMaps(data[6],size->side,size->layers,MTLPixelFormatRGBA8Unorm_sRGB);
        relief=sampleMaps(data[7],size->side,size->layers,MTLPixelFormatRGBA8Unorm);
        MTLTextureDescriptor *hdr=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA16Float width:size->skyWidth height:size->skyHeight mipmapped:YES];
        hdr.storageMode=MTLStorageModeShared;
        hdr.usage=MTLTextureUsageShaderRead;
        dome=[gpu newTextureWithDescriptor:hdr];
        if(!dome || !paint || !relief)return 16;
        [dome replaceRegion:MTLRegionMake2D(0,0,size->skyWidth,size->skyHeight) mipmapLevel:0 withBytes:data[8] bytesPerRow:8*size->skyWidth];
        id<MTLCommandBuffer> buf=[queue commandBuffer];
        id<MTLBlitCommandEncoder> enc=[buf blitCommandEncoder];
        [enc generateMipmapsForTexture:paint];
        [enc generateMipmapsForTexture:relief];
        [enc generateMipmapsForTexture:dome];
        [enc endEncoding];
        if(commit(buf))return 17;
        return indexScene();
    }
}
int walk_expose(const float *constants,U width,U height,float *out,U batch) {
    @autoreleasepool {
        NSUInteger bytes=16UL*width*batch;
        if(bytes>footprint){
            film=[gpu newBufferWithLength:bytes options:MTLResourceStorageModeShared];
            if(!film)return 19;
            footprint=bytes;
        }
        for(U y=0;y<height;y+=batch){
            @autoreleasepool {
                U h=MIN(batch,height-y);
                id<MTLCommandBuffer> buf=[queue commandBuffer];
                id<MTLComputeCommandEncoder> enc=[buf computeCommandEncoder];
                [enc setComputePipelineState:walk];
                [enc setAccelerationStructure:world atBufferIndex:0];
                for(id<MTLAccelerationStructure> accel in accels)[enc useResource:accel usage:MTLResourceUsageRead];
                [enc setBuffer:positions offset:0 atIndex:1];
                [enc setBuffer:polygons offset:0 atIndex:2];
                [enc setBuffer:attributes offset:0 atIndex:3];
                [enc setBuffer:nodes offset:0 atIndex:4];
                [enc setBuffer:materials offset:0 atIndex:5];
                [enc setBuffer:emitters offset:0 atIndex:6];
                [enc setBuffer:film offset:0 atIndex:7];
                [enc setBytes:constants length:256 atIndex:8];
                [enc setBytes:&y length:4 atIndex:9];
                [enc setTexture:paint atIndex:0];
                [enc setTexture:relief atIndex:1];
                [enc setTexture:dome atIndex:2];
                [enc dispatchThreads:MTLSizeMake(width,h,1) threadsPerThreadgroup:MTLSizeMake(8,8,1)];
                [enc endEncoding];
                if (commit(buf))return 20;
                memcpy(out+4UL*y*width,film.contents,16UL*width*h);
            }
        }
    }
    return 0;
}
void walk_close(void) {
    bindMesh=nil;positions=nil;polygons=nil;attributes=nil;shapes=nil;nodes=nil;instances=nil;weights=nil;materials=nil;emitters=nil;
    paint=nil;relief=nil;dome=nil;world=nil;stage=nil;accels=nil;descriptors=nil;scratch=nil;film=nil;
    footprint=0;free(groups);groups=NULL;
    walk=nil;flex=nil;queue=nil;gpu=nil;
}
