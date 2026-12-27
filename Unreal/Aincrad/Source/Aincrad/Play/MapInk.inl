// In InkMap. Only the map face and its distance label can be invalidated by
// a moving resident. Neither the UI layout nor the player's pose is edited.
NSString* mapText(NSString* cn,NSString* tc,NSString* en)const{return english?en:traditional?tc:cn;}
void paintTone(unsigned rgb,double a=1.){
    CGContextSetRGBFillColor(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,a);
}
void mapDot(double x,double y,double r,int rgb,double a=1.){
    paintTone(rgb,a);CGContextFillEllipseInRect(c,CGRectMake(x-r,y-r,2*r,2*r));
}
void mapBox(double x,double y,double w,double h,double r,int rgb,double a){
    auto path=CGPathCreateWithRoundedRect(CGRectMake(x,y,w,h),r,r,nullptr);
    CGContextAddPath(c,path);paintTone(rgb,a);CGContextFillPath(c);CGPathRelease(path);
}
NSString* landmark(int i)const{
    static NSString* const cn[]={@"你",@"苹果",@"山野猪",@"宝箱",@"巡林人",@"陶匠",@"药师",@"果商",@"守卫",@"铁匠",@"乐师",@"信使",@"北门原野",@"起始广场",@"黑铁宫",@"市集",@"青石桥",@"翡翠湖",@"迷宫塔",@"楼梯"};
    static NSString* const tc[]={@"你",@"蘋果",@"山野豬",@"寶箱",@"巡林人",@"陶匠",@"藥師",@"果商",@"守衛",@"鐵匠",@"樂師",@"信使",@"北門原野",@"起始廣場",@"黑鐵宮",@"市集",@"青石橋",@"翡翠湖",@"迷宮塔",@"樓梯"};
    static NSString* const en[]={@"You",@"Apple",@"Boar",@"Chest",@"Scout",@"Potter",@"Herbalist",@"Orchard",@"Warden",@"Smith",@"Bard",@"Courier",@"North field",@"Plaza",@"Palace",@"Market",@"Stone bridge",@"Lake",@"Labyrinth",@"Stairs"};
    static_assert(sizeof(cn)/sizeof(*cn)==ain::play::LiveMap::MarkCount);
    return english?en[i]:traditional?tc[i]:cn[i];
}
static NSString* metres(double v){
    return v>=1000.?[NSString stringWithFormat:@"%.1f km",v*.001]:
        v>=10.?[NSString stringWithFormat:@"%.0f m",v]:[NSString stringWithFormat:@"%.1f m",v];
}
static CGImageRef reliefImage(){
    static CGImageRef image=[]()->CGImageRef{
        NSString* file=[NSBundle.mainBundle pathForResource:@"Floor1" ofType:@"heights"];
#if !defined(PLATFORM_VISIONOS) || !PLATFORM_VISIONOS
        if(!file){
            NSString* base=NSProcessInfo.processInfo.environment[@"AINCRAD_LOCALIZATION_DIR"];
            file=base?[base stringByAppendingPathComponent:@"../../../Art/Map/Floor1.heights"]:@"Art/Map/Floor1.heights";
        }
#endif
        if(!file)return nullptr;
        NSData* buffer=[NSData dataWithContentsOfFile:file];constexpr int n=640;
        if(buffer.length!=n*n)return nullptr;
        const auto* h=static_cast<const uint8_t*>(buffer.bytes);
        std::vector<uint8_t> pixels(n*n*4);
        for(int j=1;j<n-1;j++)for(int i=1;i<n-1;i++){
            const int k=j*n+i;auto* p=pixels.data()+4*k;
            if(!h[k])continue;
            const int slope=std::clamp((h[k+1]-h[k-1]+h[k+n]-h[k-n])/2,-26,28);
            const int line=h[k]/36!=h[k-1]/36 || h[k]/36!=h[k-n]/36?14:0;
            p[0]=uint8_t(36+h[k]/5+slope+line);p[1]=uint8_t(76+h[k]/5+slope+line);
            p[2]=uint8_t(79+h[k]/7+slope+line);p[3]=255;
            if(h[k]==255){p[0]=22;p[1]=109;p[2]=139;}
        }
        auto bytes=CFDataCreate(nullptr,pixels.data(),pixels.size());
        auto provider=CGDataProviderCreateWithCFData(bytes);CFRelease(bytes);
        auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto result=CGImageCreate(n,n,8,32,n*4,space,kCGImageAlphaPremultipliedLast,provider,nullptr,true,kCGRenderingIntentDefault);
        CGColorSpaceRelease(space);CGDataProviderRelease(provider);return result;
    }();
    return image;
}
void mapBoard(const ain::play::LiveMap& m,const ain::play::Session& s){
    using namespace ain::play;
    using M=LiveMap;
    CGContextSaveGState(c);
    auto clip=CGPathCreateWithRoundedRect(CGRectMake(-278,-178,556,356),32,32,nullptr);
    CGContextAddPath(c,clip);CGContextClip(c);CGPathRelease(clip);
    paintTone(0x0b2331,.87);CGContextFillRect(c,CGRectMake(-280,-180,560,360));
    const double scale=m.pixels();
    auto project=[&](ain::V p){return m.project(p);};
    if(m.span>=220. && m.level==1){
        auto mid=project({});
        if(auto image=reliefImage()){
            CGContextSaveGState(c);CGContextTranslateCTM(c,mid.x,mid.y);CGContextScaleCTM(c,1,-1);
            const double edge=5000.*scale;
            CGContextDrawImage(c,CGRectMake(-edge,-edge,2*edge,2*edge),image);CGContextRestoreGState(c);
        }
        inkLine(0xb2dac9,.65);circle(mid.x,mid.y,5000.*scale,1.5);
    }
    const auto grid=std::pow(10.,std::floor(std::log10(m.span*.22)));
    const double interval=grid*(m.span/grid>18.?2.:1.);
    const double step=interval*scale;
    const auto off=project({});
    inkLine(0xb9ead8,.14);
    for(double x=std::remainder(off.x,step)-std::ceil(280/step)*step;x<279;x+=step)stroke(x,-178,x,178,.68);
    for(double y=std::remainder(off.y,step)-std::ceil(180/step)*step;y<179;y+=step)stroke(-278,y,278,y,.68);
    if(m.level==1){
        auto path=[&](const auto& nodes,int count,double w,int rgb,double alpha){
            CGContextBeginPath(c);inkLine(rgb,alpha);CGContextSetLineWidth(c,w);
            for(int i=0;i<count;i++){
                auto p=project({nodes[i].x,nodes[i].y,0});
                if(!i)CGContextMoveToPoint(c,p.x,p.y);else CGContextAddLineToPoint(c,p.x,p.y);
            }
            CGContextStrokePath(c);
        };
        CGContextSetLineJoin(c,kCGLineJoinRound);
        path(ain::land::riverNodes,ain::land::riverNodeCount,std::clamp(13.*scale,2.,320.),0x549eb9,.86);
        for(auto& spur:ain::land::spurs)path(spur.pts,spur.count,std::max(1.,spur.halfWidth*scale),0xf2d49b,.55);
        path(ain::land::route,int(std::size(ain::land::route)),std::max(1.8,10.*scale),0xe4c890,.66);
        if(m.span<600. && length(flat(m.centre-origin))<m.span*1.5+32.){
            auto pool=project(origin+ain::V{-5.54,3.9,0});
            auto water=CGRectMake(pool.x-2.61*scale,pool.y-5.28*scale,5.22*scale,10.56*scale);
            paintTone(0x2d859b,.75);CGContextFillEllipseInRect(c,water);
            inkLine(0x92deea,.78);CGContextSetLineWidth(c,1.4);CGContextStrokeEllipseInRect(c,water);
            auto disc=[&](ain::V v,double r,unsigned tint){
                auto p=project(origin+v);mapDot(p.x,p.y,std::max(2.,r*scale),tint,.78);
            };
            disc(tray,.623,0xc69f73);disc(firewood,.609,0xb29269);
            for(const auto& block:s.sim.blocks){
                auto p=project(origin+block.position);
                if(std::abs(p.x)>290 || std::abs(p.y)>200)continue;
                CGContextSaveGState(c);CGContextTranslateCTM(c,p.x,p.y);CGContextRotateCTM(c,block.angle.z);
                const double w=block.half.x*scale,h=block.half.y*scale;
                paintTone(block.material==Material::Oak?0xad906b:0x84a1a0,.65);
                CGContextFillRect(c,CGRectMake(-w,-h,2*w,2*h));CGContextRestoreGState(c);
            }
        }
    }
    // North remains fixed. Only the arrow rotates with the player.
    auto arrow=[&](double x,double y,double r,double yaw,unsigned ink){
        CGContextSaveGState(c);CGContextTranslateCTM(c,x,y);CGContextRotateCTM(c,yaw);
        CGContextBeginPath(c);CGContextMoveToPoint(c,0,-r);
        CGContextAddLineToPoint(c,r*.71,r*.76);CGContextAddLineToPoint(c,0,r*.41);
        CGContextAddLineToPoint(c,-r*.71,r*.76);CGContextClosePath(c);paintTone(ink);
        inkLine(0x0d2533);CGContextSetLineWidth(c,1.65);CGContextDrawPath(c,kCGPathFillStroke);CGContextRestoreGState(c);
    };
    const auto here=project(m.player);
    const auto marks=m.pins();
    if(m.span<100.){inkLine(0xffefbc,.17);circle(here.x,here.y,5.*scale,1);circle(here.x,here.y,10.*scale,.85);}
    std::array<CGRect,2*M::MarkCount+4> occupiedBoxes{};int count=0;
    occupiedBoxes[count++]=CGRectMake(207,-176,80,91);
    occupiedBoxes[count++]=CGRectMake(-282,122,559,62);
    occupiedBoxes[count++]=CGRectMake(here.x-17.,here.y-17.,34.,34.);
    for(int i=1;i<M::MarkCount;i++)if(m.shown(i)){
        auto p=marks[i];
        occupiedBoxes[count++]=CGRectMake(p.x-8,p.y-8,16,16);
    }
    auto mark=[&](int i){
        if(!m.shown(i))return;
        auto p=marks[i];double x=p.x,y=p.y;
        const bool chosen=m.selected==i,actor=i>=M::Scout && i<=M::Courier;
        if(!M::inside(p)){
            if(chosen){
                double factor=std::max(std::abs(x)/251.,std::abs(y)/117.);
                arrow(x/factor,y/factor,11,std::atan2(x,-y),0xffdf96);
            }
            return;
        }
        const unsigned tone=i==M::Beast?0xff806c:i==M::Fruit || i==M::Cache?0xffce78:
            actor?0x8deacc:0xd4e9fb;
        const auto anchor=project(m.points[i].world);
        if(length(p-anchor)>.5){inkLine(tone,.85);stroke(anchor.x,anchor.y,x,y,1.5);}
        if(chosen){inkLine(0xffe9a5,.96);circle(x,y,13,1.75);}
        mapDot(x,y,actor?6.:7.,0x081e28);
        if(actor || i==M::Beast){
            mapDot(x,y,actor?3.8:5.,tone);
            if(i==M::Beast && m.threat){inkLine(0xff7958);circle(x,y,10,2.6);}
        }else if(i==M::Fruit){
            mapDot(x,y+1.,4.5,tone);inkLine(0xc7ffe0);stroke(x,y-3.,x+3.1,y-6.5,2.);
        }else{
            CGContextSaveGState(c);CGContextTranslateCTM(c,x,y);CGContextRotateCTM(c,ain::pi/4.);
            paintTone(tone);CGContextFillRect(c,CGRectMake(-3.6,-3.6,7.2,7.2));CGContextRestoreGState(c);
        }
        NSString* title=landmark(i);
        const double w=std::max(46.,title.length*(english?8.2:15.)+16.);
        for(int side:{1,-1,-2,2,3,-3,4,-4}){
            const int a=std::abs(side);
            const double dx=a==2?0.:(side>0?1.:-1.)*(w*.5+(a==1?15.:10.));
            const double dy=a==1?0.:a==2?side*14.:a==3?-25.:25.;
            auto box=CGRectMake(x+dx-w*.5,y+dy-11.5,w,23.);
            if(!CGRectContainsRect(CGRectMake(-264,-157,528,314),box))continue;
            bool fits=true;
            for(int j=0;j<count;j++)if(CGRectIntersectsRect(CGRectInset(box,-2,-1.5),occupiedBoxes[j]))fits=false;
            if(!fits)continue;
            occupiedBoxes[count++]=box;
            if(a>=3){inkLine(tone,.77);stroke(x+(side>0?5:-5),y+dy*.23,x+(side>0?14:-14),y+dy*.74,1.35);}
            mapBox(box.origin.x,box.origin.y,w,23,8,0x071820,.8);
            text(title,x+dx,y+dy,english?13:14,true,chosen);break;
        }
    };
    if(m.selected>0)mark(m.selected);
    for(int i=1;i<M::MarkCount;i++)if(i!=m.selected)mark(i);
    if(M::inside(here)){
        mapDot(here.x,here.y,13.,0x15293c,.84);arrow(here.x,here.y,13.5,m.headingRad,0xffecb5);
    }else{
        const auto f=std::max(std::abs(here.x)/251.,std::abs(here.y)/117.);
        arrow(here.x/f,here.y/f,11.,std::atan2(here.x,-here.y),0xffecb5);
    }
    mapDot(235,-137,25,0x0c2534,.83);inkLine(0xb4dacc,.6);circle(235,-137,25,1.);
    arrow(235,-131,10,0,0xffdf97);text(@"N",235,-151,11,true,true);
    mapBox(-269,134,538,35,17.5,0x071b26,.85);
    const double bar=step<28.?step*2:step;
    const double unit=step<28.?2.*interval:interval;
    inkLine(0xf5deb4);stroke(-242,151,-242+bar,151,1.5);stroke(-242,147,-242,155,1.5);stroke(-242+bar,147,-242+bar,155,1.5);
    text(metres(unit),-233+bar,151,13,false,true);
    int palette[]={0x8deacc,0xff806c,0xffce78};
    NSString* names[]={mapText(@"居民",@"居民",@"People"),mapText(@"敌人",@"敵人",@"Foes"),mapText(@"物品",@"物品",@"Items")};
    for(int i=0;i<3;i++){const double x=1+i*86.;mapDot(x,151,4.4,palette[i]);text(names[i],x+11,151,14,false);}
    CGContextRestoreGState(c);
}
void utilityFace(const ain::play::Pane& b,const ain::play::Interface& ui){
    using namespace ain::play;
    const int id=b.id;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,b.x,b.y);
    if(ArmWindows::shell(id)){
        const bool rail=ArmWindows::toolbar(id);
        const double x=-b.w*.5,y=-b.h*.5;
        const auto rect=CGRectMake(x,y,b.w,b.h);
        auto path=CGPathCreateWithRoundedRect(rect,b.radius,b.radius,nullptr);
        CGContextAddPath(c,path);CGContextClip(c);
        paintTone(rail?0x102734:0x102334,rail?.79:.74);
        CGContextFillRect(c,rect);
        auto space=CGColorSpaceCreateDeviceRGB();
        const CGFloat stops[]={0.,.16,.65,1.};
        const CGFloat color[]={.94,.98,1.,.17, .77,.89,.98,.052, .17,.28,.41,.045, .03,.08,.12,.15};
        auto gradient=CGGradientCreateWithColorComponents(space,color,stops,4);
        CGContextDrawLinearGradient(c,gradient,{x,y},{0,-y},0);
        CGGradientRelease(gradient);CGColorSpaceRelease(space);
        inkLine(0xe0f4fc,.82);CGContextSetLineWidth(c,2.7);
        CGContextAddPath(c,path);CGContextStrokePath(c);
        CGPathRelease(path);
        if(!rail){
            inkLine(0xc1dbea,.34);stroke(x+23,-194,-x-23,-194,1.);
            if(id==58){inkLine(0xc1dbea,.3);stroke(x+26,199,-x-26,199,1.);}
        }
    }else{
        const bool tab=ArmWindows::toolbar(id);
        const bool selected=id==33?ui.chart.following:id==34?ui.chart.span==LiveMap::farSpan:
            id==35?ui.chart.selected>=0:id==49?ui.gmTab==3:
            id>=103 && id<=105 && ui.gmTab==id-103;
        if(tab && selected)mapBox(-b.w*.5+3,-26,b.w-6,52,26,0xc9eafa,.23);
        if(id==92 || id==93){
            inkLine(0xbee0f2,.45);stroke(-b.w*.5,-14,-b.w*.5,14,1.25);
        }
        if(id==54 || id==56)mapDot(0,0,21,0xf2f8fe,.14);
        if(id==52 || id==120 || id==82 || id==84)mapBox(-b.w*.5+10,-25,b.w-20,50,18,0x9bded2,.13);
        if(!mask && (b.hot>.001 || b.press>.001)){
            mapBox(-b.w*.5+2,-b.h*.5+2,b.w-4,b.h-4,std::max(1.,b.radius-2.),0xc9ebfb,.16*b.hot+.06*b.press);
        }
    }
    CGContextRestoreGState(c);
}
bool surveyFace(const ain::play::Pane& b,const ain::play::Interface& ui,const ain::play::Session& s){
    using namespace ain::play;
    const int id=b.id;
    if(id==92 || id==93){
        inkLine(0xb2eced,.91);CGContextSetLineWidth(c,1.7);
        auto pageMark=CGPathCreateWithRoundedRect(CGRectMake(-52,-9,16,13),3,3,nullptr);
        CGContextAddPath(c,pageMark);CGContextStrokePath(c);CGPathRelease(pageMark);
        stroke(-56,-4,-56,8,1.7);stroke(-56,8,-41,8,1.7);
        text(id==92?mapText(@"GM 面板",@"GM 面板",@"GM panel"):mapText(@"活点地图",@"活點地圖",@"Live map"),13,0,17,true,true,.92);
        return true;
    }
    if(!((id>=30 && id<=39) || id==49 || id==50 || id==51 || id==52 || id==53 || id==54 || id==55 || id==56))return false;
    const auto& m=ui.chart;
    auto tr=[&](NSString* a,NSString* d,NSString* e){return mapText(a,d,e);};
    if(id==54 || id==56){
        inkLine(0xf1f8ff,.94);stroke(-9,-9,9,9,2.6);stroke(-9,9,9,-9,2.6);
        return true;
    }
    if(id==36 || id==53){
        // The whole title moves its own window. The paired short strokes
        // show where to grab without covering the title or the map legend.
        inkLine(0xc9e9f0,.87);
        const double x=-b.w*.5+20.;
        for(int i:{-1,1})stroke(x-9,i*3.5,x+9,i*3.5,2.6);
    }
    if(id==30 || id==31){
        const bool map=id==30;
        const double x=english?-68:-64;
        inkLine(map?0xa5f8ed:0xffd180);
        if(map){
            circle(x,0,12,1.8);
            CGContextBeginPath(c);CGContextMoveToPoint(c,x+6,-9);CGContextAddLineToPoint(c,x+1.5,2.5);
            CGContextAddLineToPoint(c,x-6,9);CGContextAddLineToPoint(c,x-1.5,-2.5);CGContextClosePath(c);
            paintTone(0xffe5a1);CGContextFillPath(c);
        }else{
            for(int i=-1;i<=1;i++){
                const double y=i*8.;
                stroke(x-11,y,x+11,y,1.9);mapDot(x+(i==0?5.:-5.),y,3.6,0xffd180);
            }
        }
        text(map?tr(@"活点地图",@"活點地圖",@"Live map"):tr(@"GM 面板",@"GM 面板",@"GM panel"),13,0,19,true,true);
    }else if(id==32)mapBoard(m,s);
    else if(id==36){
        const double start=-b.w*.5+45.;
        text(tr(@"活点地图",@"活點地圖",@"Live map"),start,-7,23,false,true);
        text([NSString stringWithFormat:@"F%02d",m.level],start+123,-7,14,true,false,.75,1.4);
        text(tr(@"拖动标题移动窗口",@"拖動標題移動視窗",@"Drag title to move"),start,17,13,false,false,.78);
        if(m.selected>0){
            const auto d=flat(m.points[m.selected].world-m.player);
            if(ui.windows.stacked){
                text(landmark(m.selected),b.w*.5-60,-9,english?13:16,true,true);
                text(metres(length(d)),b.w*.5-60,13,14,true,false,.94);
            }else{
                auto label=[NSString stringWithFormat:@"%@  ·  %@",landmark(m.selected),metres(length(d))];
                text(label,120,0,17,true,true);
            }
        }else if(!ui.windows.stacked)
            text(m.following?tr(@"点图标看距离",@"點圖示看距離",@"Tap for distance"):
                tr(@"拖动地图查看",@"拖動地圖查看",@"Drag to pan"),120,0,16,true,false,.84);
    }else if(id>=33 && id<=35){
        NSString* a[]={tr(@"回到我",@"回到我",@"Find me"),tr(@"全层",@"全層",@"Whole floor"),tr(@"下一目标",@"下一目標",@"Next point")};
        text(a[id-33],0,0,18,true,true);
    }else if(id==37 || id==38){
        stroke(-9,0,9,0,2.4);if(id==38)stroke(0,-9,0,9,2.4);
    }else if(id==39){
        text(tr(@"地图缩放",@"地圖縮放",@"Map zoom"),-b.rail.half,-13,16,false,true);
        text(metres(m.span),b.rail.half-39,-13,16,true,true);railFace(b.rail);
    }else if(id==49)text(tr(@"物品",@"物品",@"Items"),0,0,19,true,true);
    else if(id==50){
        const bool on=ui.inspectItems();
        text(tr(@"交互与碰撞显示",@"互動與碰撞顯示",@"Show contact & collision"),-218,0,20,false,true);
        mapBox(134,-16,80,32,16,on?0x217d68:0x101e29,.95);
        mapDot(on?198.:150.,0.,11.5,on?0xc5ffea:0xd3dfe8);
        text(on?tr(@"开",@"開",@"On"):tr(@"关",@"關",@"Off"),on?160:185,0,14,true,true);
    }else if(id==52){
        text(s.kept.fruit.stowed?tr(@"打开背包 · 苹果已收纳",@"開啟背包 · 蘋果已收納",@"Open satchel · Apple stored"):
             ui.fruitHeld?tr(@"打开背包 · 苹果在手中",@"打開背包 · 蘋果在手中",@"Open satchel · Apple in hand"):
             tr(@"在地图上定位苹果",@"在地圖上定位蘋果",@"Locate apple on map"),0,0,18,true,true);
    }else if(id==53){
        NSString* title=tr(@"GM · 游戏调试",@"GM · 遊戲調試",@"GM · Game tools");
        text(title,-b.w*.5+45.,-7,22,false,true);
        text(tr(@"拖动标题移动窗口",@"拖動標題移動視窗",@"Drag title to move"),-b.w*.5+45.,17,13,false,false,.78);
    }
    else{
        const auto& probe=s.contactReport;
        const auto& apple=s.kept.fruit;
        const auto stage=apple.hand>=0?ContactStage::Held:apple.stowed?ContactStage::Stowed:probe.stage;
        NSString* name=@"";
        int tint=0x82dfff;
        switch(stage){
        case ContactStage::Held:
            name=tr(@"已入手",@"已入手",@"Held");tint=0x74f2a5;break;
        case ContactStage::Touch:
            name=tr(@"已接触 · 捏合拿起",@"已接觸 · 捏合拿起",@"Touching · Pinch to lift");tint=0xffd274;break;
        case ContactStage::Untracked:
            name=tr(@"等待手部追踪",@"等待手部追蹤",@"Waiting for tracking");break;
        case ContactStage::Occupied:
            name=tr(@"手已占用 · 先松开",@"手已佔用 · 先鬆開",@"Hand busy · Release first");tint=0xff8a79;break;
        case ContactStage::Unarmed:
            name=tr(@"先张手 · 再捏合",@"先張手 · 再捏合",@"Open hand, then pinch");tint=0xff8a79;break;
        case ContactStage::Blocked:
            name=tr(@"抓取受阻",@"抓取受阻",@"Grab blocked");tint=0xff8a79;break;
        case ContactStage::Stowed:
            name=tr(@"已收进背包",@"已收進背包",@"In satchel");break;
        case ContactStage::Reach:
            name=tr(@"靠近中 · 尚未接触",@"靠近中 · 尚未接觸",@"In reach · No contact");break;
        default:name=tr(@"手未碰到苹果",@"手未碰到蘋果",@"No hand contact");break;
        }
        const int side=apple.hand>=0?apple.hand:probe.side;
        NSString* hand=side==left?tr(@"左手",@"左手",@"L"):side==right?tr(@"右手",@"右手",@"R"):@"";
        NSString* status=[NSString stringWithFormat:@"%@   %@   %@",landmark(LiveMap::Fruit),hand,name];
        NSString* physics=nil;
        if(apple.stowed)physics=tr(@"物品在背包中 · 碰撞关闭",@"物品在背包中 · 碰撞關閉",@"In bag · Collision off");
        else if(probe.obstructed){
            physics=tr(@"碰撞生效 · 移动被挡住",@"碰撞生效 · 移動被擋住",@"Collision · Movement blocked");tint=0xff8a79;
        }else switch(s.fruitSupport()){
        case FruitSupport::Tray:physics=tr(@"碰撞生效 · 托盘托住苹果",@"碰撞生效 · 托盤托住蘋果",@"Collision · Resting on tray");break;
        case FruitSupport::Ground:physics=tr(@"碰撞生效 · 接触地面",@"碰撞生效 · 接觸地面",@"Collision · On ground");break;
        case FruitSupport::Stump:physics=tr(@"碰撞生效 · 接触树桩",@"碰撞生效 · 接觸樹樁",@"Collision · On stump");break;
        case FruitSupport::Block:physics=tr(@"碰撞生效 · 接触物块",@"碰撞生效 · 接觸物塊",@"Collision · On block");break;
        case FruitSupport::None:physics=tr(@"碰撞开启 · 未碰到支撑面",@"碰撞開啟 · 未碰到支撐面",@"Collision on · Clear of surfaces");break;
        }
        if(id==55){
            mapDot(-196,-13,6.5,tint);text(status,-178,-14,18,false,true);
            text(physics,-178,14,15,false,false,.9);
        }else{
            mapBox(-246,-101,492,202,20,0x071925,.27);
            mapDot(-214,-65,6.5,tint);text(status,-197,-65,18,false,true);
            if(!apple.stowed)text(metres(length(flat(apple.pose.p-s.feet()))),193,-65,16,true,true);
            text(physics,-219,-27,16,false,true,.92);
            inkLine(0xa8e5ea,.29);stroke(-219,1,219,1,1.);
            int colors[]={0x82dfff,0xffd274,0x74f2a5,0xff8a79};
            NSString* keys[]={tr(@"碰撞面",@"碰撞面",@"Surface"),tr(@"接触",@"接觸",@"Touch"),tr(@"入手",@"入手",@"Held"),tr(@"受阻",@"受阻",@"Blocked")};
            for(int j=0;j<4;j++){
                const double x=-211.+110.*j;
                mapDot(x,33,5.,colors[j]);text(keys[j],x+13,33,15,false,true);
            }
            text(tr(@"实线是会挡住物品的表面，虚线是能抓取的范围",@"實線是會擋住物品的表面，虛線是能抓取的範圍",@"Solid lines show collision. Dashes show reach."),0,71,15,true,false,.84);
        }
    }
    return true;
}
