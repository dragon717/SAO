#pragma once
#include "../Source/Aincrad/Play/HudInk.h"
#import <CoreText/CoreText.h>
#include "../Source/Aincrad/Play/Interface.h"
#include <simd/simd.h>
namespace tour {
struct GLane {simd_float4 rect,shape;};
struct GMenu {simd_float4 values,appearance;GLane cells[28];};
struct Etching : ain::display::InkMap {
    GMenu menu{};
    id<MTLTexture> ink=nil;
    id<MTLTexture> result=nil;
    void create(id<MTLDevice> gpu,int w,int h){
        prepare(width,height);
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                   width:width height:height mipmapped:NO];desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageShaderRead;
        ink=[gpu newTextureWithDescriptor:desc];
        desc.width=w;desc.height=h;desc.usage=MTLTextureUsageShaderWrite;
        result=[gpu newTextureWithDescriptor:desc];
    }
    void paint(id<MTLDevice> gpu,int w,int h,const field::Interface& ui,const field::Session& s){
        if(!ink)create(gpu,w,h);
        std::fill(rgba.begin(),rgba.end(),0);
        menu.values={float(s.elapsed),float(ui.count),float(s.mode==field::Entry::Idle||s.mode==field::Entry::Paused),0};
        auto choice=s.kept.glass;
        menu.appearance={float(choice.mode),float(choice.hue),float(choice.strength),0.f};
        CGContextSetLineCap(c,kCGLineCapRound);
        for(int k=0;k<ui.count;k++){
            auto b=ui.panels[k];
            double x=b.x,y=b.y;
            menu.cells[k]={{float(x),float(y),float(b.w*.5),float(b.h*.5)},
                   {float(b.radius),float(b.opacity),float(b.hot),float(b.press)}};
        }
        typeset(ui,s,false);
        [ink replaceRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0 withBytes:rgba.data() bytesPerRow:width*4];
    }
};
} // namespace tour
