void crystal(double x,double y){
    CGContextSaveGState(c);CGContextTranslateCTM(c,x,y);
    auto facet=[&](CGPoint a,CGPoint b,CGPoint d,int color){
        CGPoint pts[]={a,b,d};
        CGContextSetRGBFillColor(c,(color>>16)/255.,((color>>8)&255)/255.,(color&255)/255.,.96);
        CGContextBeginPath(c);CGContextAddLines(c,pts,3);CGContextClosePath(c);
        inkLine(0xd5fbff,.65);CGContextSetLineWidth(c,.8);CGContextDrawPath(c,kCGPathFillStroke);
    };
    const CGPoint t={0,-30},b={0,30},l={-18,-6},m={-4,1},r={18,-6};
    facet(t,l,m,0xc1f4ff);facet(t,m,r,0x70cadd);facet(b,l,m,0x6cabc7);facet(b,m,r,0x36698e);
    facet(t,{-9,-6},m,0xf4ffff);facet(m,{10,-1},b,0x97ebed);
    inkLine(0xffffff,.96);stroke(-17,-6,-4,1,1.65);stroke(-4,1,17,-6,1.35);
    CGContextRestoreGState(c);
}
bool activeRow(int id,const ain::play::Interface& ui,const ain::play::Session& s){
    using namespace ain::play;
    if(id==10 || id==11 || id==12)return ui.page==(id==10?Page::Spells:id==11?Page::Arts:Page::Satchel);
    if(id==33)return ui.chart.following;
    if(id==34)return ui.chart.span==LiveMap::farSpan;
    if(id==35)return ui.chart.selected>=0;
    if(id==49)return ui.gmTab==3;
    if(id==50)return ui.inspectItems();
    if(id==95)return ui.lockedTarget;
    if(id==98)return ui.inspection;
    if(id>=103 && id<=105)return id==103+ui.gmTab;
    if(id==116)return ui.settings.bones;
    if(id==117)return ui.settings.diagnostics;
    if(id==118)return ui.settings.guide;
    if(id==119)return ui.settings.direct;
    if(id==85)return ui.reduced();
    if(id>=61 && id<=63)return id-61==int(s.kept.glass.mode);
    return (s.equipped==Tool::Sword && id==40+s.technique) ||
           (s.equipped==Tool::Spell && id==20+s.magic);
}
void fieldRow(const ain::play::Pane& b,const ain::play::Interface& ui,const ain::play::Session& s){
    using namespace ain::play;
    const bool current=activeRow(b.id,ui,s);
    const double x=b.x-b.w*.5,y=b.y-b.h*.5;
    CGContextSaveGState(c);
    CGContextSetAlpha(c,b.opacity);
    if(b.id==5){crystal(b.x,b.y);CGContextRestoreGState(c);return;}
    if(b.id==90){
        const double size=!mask && b.hot>.1?62.:51.;
        inkLine(0x132436,.43);stroke(b.x-size,b.y+2,b.x+size,b.y+2,7.);
        inkLine(0xfafcff,.88);stroke(b.x-size,b.y,b.x+size,b.y,5.2);
        CGContextRestoreGState(c);return;
    }
    const auto& choice=s.kept.glass;
    const double tint=!mask && choice.mode==GlassMode::Tint?.83*choice.amount():0.;
    auto path=[&](double pad){
        const double r=std::max(0.,b.radius-pad);
        auto rounded=CGPathCreateWithRoundedRect(CGRectMake(x+pad,y+pad,b.w-2*pad,b.h-2*pad),r,r,nullptr);
        CGContextAddPath(c,rounded);CGPathRelease(rounded);
    };
    path(.1);CGContextClip(c);
    const double baseAlpha=choice.mode==GlassMode::Adaptive?.485:.365;
    CGContextSetRGBFillColor(c,.071+tint*.52*hue(choice.hue,0),.123+tint*.52*hue(choice.hue,2./3),
        .162+tint*.52*hue(choice.hue,1./3),baseAlpha+(mask?0.:.08*b.press));
    CGContextFillRect(c,CGRectMake(x,y,b.w,b.h));
    if(current || (!mask && b.hot>.01)){
        CGContextSetRGBFillColor(c,current?.98:.62,current?.79:.90,current?.42:1.,current?.23:.11);
        CGContextFillRect(c,CGRectMake(x,y,b.w,b.h));
    }
    auto space=CGColorSpaceCreateDeviceRGB();
    const CGFloat stops[]={0,.042,.113,.29,.52,.77,.895,.962,1.};
    const CGFloat colors[]={
        .95,1.,1.,.69, .84,.96,1.,.23, .81,.93,.99,.094, .72,.86,.94,.035, .20,.34,.43,.018,
        .02,.06,.12,.088, .02,.05,.10,.21, .57,.81,.89,.17, .94,1.,1.,.52};
    auto lens=CGGradientCreateWithColorComponents(space,colors,stops,9);
    CGContextDrawLinearGradient(c,lens,{b.x,y},{b.x,y+b.h},0);
    CGGradientRelease(lens);
    const CGFloat wash[]={.92,.99,1.,.20, .92,.99,1.,.0};
    auto gleam=CGGradientCreateWithColorComponents(space,wash,nullptr,2);
    CGContextDrawRadialGradient(c,gleam,{x+b.w*.16,y-b.h*.12},0,{x+b.w*.16,y},b.h*.83,0);
    CGGradientRelease(gleam);CGColorSpaceRelease(space);
    path(3.7);inkLine(0x081623,.22);CGContextSetLineWidth(c,1.9);CGContextStrokePath(c);
    path(1.1);inkLine(current?0xffde91:0xe2faff,current?.91:.58);CGContextSetLineWidth(c,current?2.:1.28);CGContextStrokePath(c);
    // Reflected light is strongest along opposite quadrants of the rolled lip.
    CGContextSaveGState(c);
    CGContextClipToRect(c,CGRectMake(x,y,b.w*.40,b.h*.50));
    path(1.45);inkLine(0xffffff,.68);CGContextSetLineWidth(c,1.64);CGContextStrokePath(c);
    CGContextRestoreGState(c);
    CGContextSaveGState(c);
    CGContextClipToRect(c,CGRectMake(b.x+b.w*.12,b.y,b.w*.38,b.h*.5));
    path(1.75);inkLine(0xd4ffff,.58);CGContextSetLineWidth(c,1.3);CGContextStrokePath(c);
    CGContextRestoreGState(c);
    CGContextRestoreGState(c);
}
void gripPrompt(const ain::play::GripGuide& g,bool left){
    using Cue=ain::play::GripGuide::Cue;
    auto tr=[&](NSString* cn,NSString* tc,NSString* en){return english?en:traditional?tc:cn;};
    NSString* hand=left?tr(@"左手",@"左手",@"Left hand"):tr(@"右手",@"右手",@"Right hand");
    NSString* step[]={@"",tr(@"识别",@"識別",@"Track"),tr(@"虚握",@"虛握",@"Loose grip"),
                      tr(@"校准",@"校準",@"Calibrate"),tr(@"移动",@"移動",@"Walk")};
    NSString* hint=@"";
    switch(g.cue){
        case Cue::FindHand:hint=tr(@"让五指进入视野，手放在舒服的位置",@"讓五指進入視野，手放在舒服的位置",@"Keep your fingers in view at a comfortable height");break;
        case Cue::Recognised:hint=tr(@"已识别，放松手指",@"已識別，放鬆手指",@"Hand tracked. Relax your fingers");break;
        case Cue::LooseGrip:hint=tr(@"五指虚握，像握住操作柄，不用捏合",@"五指虛握，像握住操作柄，不用捏合",@"Hold an imaginary stick. No pinch needed");break;
        case Cue::Gripped:hint=tr(@"已虚握，保持片刻",@"已虛握，保持片刻",@"Grip recognised. Hold briefly");break;
        case Cue::Occupied:hint=tr(@"先松开手里的物品，再虚握",@"先鬆開手裡的物品，再虛握",@"Release the item, then hold the stick");break;
        case Cue::Calibrating:hint=tr(@"保持虚握，正在设定零点",@"保持虛握，正在設定零點",@"Keep holding to set the centre");break;
        case Cue::Calibrated:hint=tr(@"零点已设，保持虚握",@"零點已設，保持虛握",@"Centre set. Keep a loose grip");break;
        case Cue::Push:hint=tr(@"前推前进，后拉后退，左右同向转身",@"前推前進，後拉後退，左右同向轉身",@"Push to walk, pull to back up, left or right to turn");break;
        case Cue::Blocked:hint=tr(@"前面过不去，试试往旁边推",@"前面過不去，試試往旁邊推",@"Path blocked. Try pushing sideways");break;
        case Cue::Moved:hint=tr(@"移动成功　回中或松手即可停下",@"移動成功　回中或鬆手即可停下",@"Moving! Centre or open your hand to stop");break;
        default:return;
    }
    text([NSString stringWithFormat:@"%@   %d/4",hand,g.step()],-246,-18,english?15:18,false,true);
    for(int i=0;i<4;i++){
        const double x=-86+i*94.;
        const bool active=i+1==g.step();
        text(step[i+1],x,-20,english?15:17,true,active,active?1.:i<g.step()?.83:.52);
        inkLine(0xf4fbff,.25);stroke(x-32,-5,x+32,-5,3.);
        double f=i+1<g.step()?1.:active?.14+.86*g.progress/12.:0.;
        if(f>0){inkLine(g.done?0x9fffcf:0xffdb93,.97);stroke(x-32,-5,x-32+64*f,-5,3.);}
    }
    text(hint,0,18,english?18:20,true,true);
}
void gmRow(int id,const ain::play::Interface& ui){
    const auto& s=ui.settings;
    auto tr=[&](NSString* cn,NSString* tc,NSString* en){return english?en:traditional?tc:cn;};
    if(id==85){
        text(tr(@"减少动态效果",@"減少動態效果",@"Reduce motion"),-205,0,19,false,true);
        text(ui.systemReduce?tr(@"跟随系统",@"跟隨系統",@"System"):
            s.reduceMotion?tr(@"开",@"開",@"On"):tr(@"关",@"關",@"Off"),166,0,17,true,true);return;
    }
    if(id==100){text(tr(@"GM 面板",@"GM 面板",@"GM"),0,0,18,true,true);return;}
    if(id==101){text(tr(@"打开设置",@"打開設定",@"Open settings"),0,0,20,true,true);return;}
    if(id==102){text(tr(@"恢复本页默认值",@"恢復本頁預設值",@"Reset this page"),0,0,17);return;}
    if(id>=103 && id<=105){
        NSString* title[]={tr(@"玻璃",@"玻璃",@"Glass"),tr(@"双手",@"雙手",@"Hands"),tr(@"入场",@"入場",@"Entry")};
        text(title[id-103],0,0,20,true,true);return;
    }
    if(id>=106 && id<=115){
        stroke(-10,0,10,0,2.7);if(id%2)stroke(0,-10,0,10,2.7);
        return;
    }
    if(id>=116 && id<=119){
        const bool flags[]={s.bones,s.diagnostics,s.guide,s.direct};
        NSString* names[]={tr(@"双手骨骼",@"雙手骨骼",@"Hand skeletons"),tr(@"手势诊断",@"手勢診斷",@"Hand diagnostics"),
            tr(@"四步移动引导",@"四步移動引導",@"Walking guide"),tr(@"食指直接触碰",@"食指直接觸碰",@"Direct touch")};
        const bool enabled=flags[id-116];
        text(names[id-116],-205,0,19,false,true);text(enabled?tr(@"开",@"開",@"On"):tr(@"关",@"關",@"Off"),179,0,17,true,true);
        inkLine(enabled?0xabffdc:0xc9d5dd);stroke(141,-4,141,4,8.);return;
    }
    if(id==120){text(tr(@"重新入场",@"重新入場",@"Enter again"),0,0,20,true,true);return;}
    if(id==126){text(tr(@"更改会在下次入场时生效",@"變更會在下次入場時生效",@"Applies on the next entry"),0,0,18);return;}
}
void sliderFace(const ain::play::Pane& b,const ain::play::Interface& ui){
    using ain::play::Interface;
    const auto& s=ui.settings;
    auto tr=[&](NSString* cn,NSString* tc,NSString* en){return english?en:traditional?tc:cn;};
    const int id=b.id;
    const int row=id-121;
    NSString* label=@"",*value=@"";
    auto percent=[](double amount){return [NSString stringWithFormat:@"%.0f%%",amount*100.];};
    if(id==74){
        label=tr(@"色彩浓度",@"色彩濃度",@"Tint");value=percent(ui.thumb);
    }else if(id==76 || (ui.gmTab==1 && row==1)){
        label=tr(@"操作柄灵敏度",@"操作柄靈敏度",@"Stick sensitivity");value=percent(s.sensitivity);
    }else if(ui.gmTab==0){
        NSString* names[]={tr(@"字下高斯模糊",@"字下高斯模糊",@"Blur under text"),tr(@"模糊强度",@"模糊強度",@"Blur mix"),
            tr(@"折射强度",@"折射強度",@"Refraction"),tr(@"凸面厚度",@"凸面厚度",@"Lens depth"),tr(@"按压与回弹",@"按壓與回彈",@"Press & spring")};
        label=names[row];
        value=row?percent(s.*(ui.range(id).member)):
            s.blur<.01?tr(@"关",@"關",@"Off"):[NSString stringWithFormat:@"%.1f px",s.blur];
    }else if(ui.gmTab==1){
        label=tr(@"触达距离",@"觸達距離",@"Menu reach");value=[NSString stringWithFormat:@"%.0f cm",100.*s.reach];
    }else{
        label=tr(@"网格展开时间",@"網格展開時間",@"Grid duration");value=[NSString stringWithFormat:@"%.2f s",s.duration];
    }
    const double r=Interface::lengthToEnd(b);
    const double labelY=id==74?-17.:-10.;
    text(label,-r,labelY,17,false,true);
    text(value,r-29,labelY,16,true,true);
    // Native Metal shades the rail and the crown in the same fragment.
    // The non-compositor fallback uses this identical face-space layout.
    railFace(b.rail);
}
