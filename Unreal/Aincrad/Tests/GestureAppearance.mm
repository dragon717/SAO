#include "Play/GlassStatusInk.h"
#import <ImageIO/ImageIO.h>
#include <cassert>
#include <cstdio>
int main(int argc,char** argv){
    @autoreleasepool {
        using namespace ain::display;
        int baseline=0;
        for(int phase=0;phase<3;phase++){
            GlassStatus status;
            status.left.tracked=status.right.tracked=true;
            status.left.reading.valid=status.right.reading.valid=true;
            status.left.reading.probabilities[1]=.92f;status.left.stable=ain::hands::Shape::Palm;
            status.right.reading.probabilities[4]=.96f;status.right.stable=ain::hands::Shape::Fist;
            status.right.staff=true;status.right.weapon=3;status.right.upright=true;
            status.hovered=phase==1;status.dragging=phase==2;
            std::vector<uint8_t> pixels;glass::render(status,pixels,true,1);
            int w=GestureGlassWidth,h=GestureGlassHeight;
            int width=0;
            for(int x=150;x<w-150;++x){
                const auto* p=&pixels[4*(22*w+x)];
                if(p[0]>209 && p[3]>188){
                    ++width;
                    assert(std::abs(int(p[0])-int(p[1]))<=1 && std::abs(int(p[2])-int(p[0]))<=1);
                }
            }
            if(!phase)baseline=width;
            assert(baseline>173 && width>=baseline && width<=baseline*1.15+1);
            if(phase)assert(width>baseline);
            std::printf("PASS handle %d, %d px, %.3fx, neutral RGB\n",phase,width,width/double(baseline));
            if(argc>1){
                NSString* file=[[NSString stringWithUTF8String:argv[1]] stringByAppendingFormat:@"-%d.png",phase];
                CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();
                CGDataProviderRef provider=CGDataProviderCreateWithData(nullptr,pixels.data(),pixels.size(),nullptr);
                CGImageRef img=CGImageCreate(w,h,8,32,w*4,cs,uint32_t(kCGBitmapByteOrder32Little)|uint32_t(kCGImageAlphaFirst),provider,nullptr,false,kCGRenderingIntentDefault);
                CGImageDestinationRef out=CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:file],CFSTR("public.png"),1,nullptr);
                CGImageDestinationAddImage(out,img,nullptr);assert(CGImageDestinationFinalize(out));
                CFRelease(out);CGImageRelease(img);CGDataProviderRelease(provider);CGColorSpaceRelease(cs);
            }
        }
    }
}
