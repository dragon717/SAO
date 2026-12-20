#pragma once
#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>
#import <Metal/Metal.h>
#include "../Source/Aincrad/Spatial/Finish.h"
#include <array>
#include <stdexcept>

// All layers are decoded once, in source order. Only the diffuse RGB is
// subsequently interpreted as sRGB. AO, roughness and normals are linear.
static id<MTLTexture> tileSet(id<MTLDevice> gpu,id<MTLCommandQueue> queue){
    const std::array<std::string,8> keys={"cobblestone_floor_08","sandstone_blocks_05","rusty_metal_02",
        "rock_pitted_mossy","aerial_grass_rock","medieval_wall_02","weathered_brown_planks","gravelly_sand"};
    auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:1024 height:1024 mipmapped:YES];
    desc.textureType=MTLTextureType2DArray;
    desc.arrayLength=keys.size()*3;
    desc.storageMode=MTLStorageModeShared;
    desc.usage=MTLTextureUsageShaderRead;
    auto texture=[gpu newTextureWithDescriptor:desc];
    if(!texture)throw std::runtime_error("texture array allocation failed");
    std::vector<unsigned char> buffer(1024*1024*4);
    int layer=0;
    for(const auto& key:keys) for(auto suffix:{"_base.jpg","_normal.jpg","_arm.jpg"}){
        @autoreleasepool{
            std::string path="Art/Surfaces/"+key+suffix;
            NSURL* url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
            CGImageSourceRef source=CGImageSourceCreateWithURL((__bridge CFURLRef)url,nullptr);
            if(!source)throw std::runtime_error("Missing "+path);
            CGImageRef image=CGImageSourceCreateImageAtIndex(source,0,nullptr);
            if(!image || CGImageGetWidth(image)!=1024 || CGImageGetHeight(image)!=1024)
                throw std::runtime_error("Texture size error "+path);
            CGColorSpaceRef color=CGColorSpaceCreateDeviceRGB();
            auto bitmap=CGBitmapContextCreate(buffer.data(),1024,1024,8,4096,color,
                         static_cast<uint32_t>(kCGImageAlphaPremultipliedLast)|static_cast<uint32_t>(kCGBitmapByteOrder32Big));
            CGContextDrawImage(bitmap,CGRectMake(0,0,1024,1024),image);
            [texture replaceRegion:MTLRegionMake2D(0,0,1024,1024) mipmapLevel:0 slice:layer++
                         withBytes:buffer.data() bytesPerRow:4096 bytesPerImage:4194304];
            CGContextRelease(bitmap);CGColorSpaceRelease(color);CGImageRelease(image);CFRelease(source);
        }
    }
    auto cb=[queue commandBuffer];auto enc=[cb blitCommandEncoder];
    [enc generateMipmapsForTexture:texture];[enc endEncoding];[cb commit];
    return texture;
}
