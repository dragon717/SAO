// Member functions of FSAOReel. Only this offline camera owns authored cuts.
// They never change the orientation of a headset on the player.
bool IsFloor1Panorama()const{
    return Scene==TEXT("f1_bird_to_eye")||Scene==TEXT("f1_long_to_close")||Scene==TEXT("f1_closeup_360");
}
bool IsDreamTake()const{
    return Scene==TEXT("dream_dawn")||Scene==TEXT("dream_water")||Scene==TEXT("dream_mountain")||
        Scene==TEXT("dream_twilight")||Scene==TEXT("dream_panoramic")||Scene==TEXT("dream_materialize")||
        Scene==TEXT("dream_godrays")||Scene==TEXT("dream_vine_arch")||Scene==TEXT("dream_river_falls")||
        Scene==TEXT("dream_maple_ginkgo")||Scene==TEXT("dream_magic_play")||IsFloor1Panorama();
}
bool IsGameplay()const{
    return SpellTake(Scene)!=ain::visit::Action::Recall || Scene==TEXT("roll") || Scene==TEXT("tether") || Scene==TEXT("fight") ||
        Scene==TEXT("cut") || Scene==TEXT("meteor") || Scene==TEXT("storm") ||
        Scene==TEXT("loot") || Scene==TEXT("recall")||Scene==TEXT("forge")||
        Scene==TEXT("mug") || Scene==TEXT("stills") || Scene==TEXT("market")||
        Scene==TEXT("saber")||Scene==TEXT("wrist")||Scene==TEXT("neighbors")||Scene==TEXT("clock")||Scene==TEXT("ascent")||Scene==TEXT("bristle")||
        Scene==TEXT("biome_road")||Scene==TEXT("biome_cliff")||Scene==TEXT("biome_forest")||Scene==TEXT("biome_glide")||
        IsDreamTake();
}
#if !AINCRAD_VISIONOS
EDreamMood DreamMoodFor(const FString& id)const{
    // 按 R6 120 分 8 支电影分镜映射对应大气光照时段（保留 R5 旧镜头名兼容）：
    // dream_materialize 切换为 GoldenDawn，令暖金晨光与电光青/鎏金双色扫波形成更震撼的视觉对比；
    // dream_magic_play 采用 GoldenDawn，斜照晨曦凸显年轮凹凸、藤蔓蜡质高光与焦土弹坑土垄层次。
    if(id==TEXT("dream_dawn")||id==TEXT("dream_panoramic")||id==TEXT("dream_materialize")||
       id==TEXT("dream_godrays")||id==TEXT("dream_maple_ginkgo")||id==TEXT("dream_magic_play")||
       IsFloor1Panorama())return EDreamMood::GoldenDawn;
    if(id==TEXT("dream_water")||id==TEXT("dream_mountain")||id==TEXT("dream_vine_arch")||
       id==TEXT("dream_river_falls"))return EDreamMood::EmeraldNoon;
    if(id==TEXT("dream_twilight"))return EDreamMood::VioletTwilight;
    return EDreamMood::Standard;
}
#endif
ain::visit::Action SpellTake(const FString& id)const{
    using A=ain::visit::Action;
    if(id==TEXT("fire"))return A::Fire;
    if(id==TEXT("frost"))return A::Frost;
    if(id==TEXT("gale"))return A::Gale;
    if(id==TEXT("bloom"))return A::Bloom;
    if(id==TEXT("vortex"))return A::Vortex;
    if(id==TEXT("tornado"))return A::Tornado;
    if(id==TEXT("time"))return A::Time;
    if(id==TEXT("water"))return A::Water;
    return A::Recall;
}
void Shoot(FFieldRuntime& L,field::Model& live,ain::V& eye,ain::V& target,double& fov,int frame){
    using namespace ain::play;
    using ain::V;
    using A=ain::visit::Action;
    using Move=ain::people::Motion;
    auto& people=*L.People;
    auto& s=L.Game;
    const bool probe=Scene==TEXT("stills");
    FString shot=Scene;
    int n=frame;
    if(probe){
        static const TCHAR* slots[]={TEXT("mug"),TEXT("saber"),TEXT("wrist"),TEXT("roll"),TEXT("roll"),
            TEXT("tether"),TEXT("fight"),TEXT("fight"),TEXT("meteor"),TEXT("meteor"),TEXT("cut"),
            TEXT("loot"),TEXT("recall"),TEXT("market"),TEXT("forge"),TEXT("clock")};
        static const int marks[]={32,16,23,36,45,26,67,115,78,96,31,51,27,68,39,16};
        int id=frame%16;shot=slots[id];n=marks[id];
        if(LastStudy!=id){
            people.HideAll();Play={};s=Session{};s.mode=Entry::Field;s.page=Page::Hidden;
            LastStudy=id;LastSound=0;
        }
    }
    const double t=n/30.;
    auto& hero=people.Figures[0];
    // Offline first-person shots retain the upper arm as it crosses the
    // lower edge of the lens. The headset renders the user's physical arm.
    auto sleeve=[&](V wrist,int hand){
        const V forward=unit(flat(target-eye));
        const V side=cross(forward,Z)*(hand?1.:-1.);
        const V shoulder=eye+side*.204-forward*.115-Z*.246;
        const V reach=wrist-shoulder;
        const double span=length(reach);
        const V axis=unit(reach),pole=side*.59-Z;
        const V out=unit(pole-axis*dot(pole,axis));
        const double depth=std::clamp(span*.5+.012,.04,span*.64);
        const double bend=std::sqrt(std::max(.001,.317*.317-depth*depth));
        const V elbow=shoulder+axis*depth+out*bend;
        const V back=unit(elbow-wrist);
        const V u=unit(cross(back,std::abs(back.z)>.9?Y:Z)),v=cross(back,u);
        const double cuff=shade(dye::Leather,.46),seam=shade(dye::Leather,.31);
        const double edge=shade(dye::Brass,.47),blue=shade(dye::Deep,.67),iron=shade(dye::Iron,.59);
        const double end=length(elbow-wrist);
        live.line(elbow,shoulder,.067,.086,blue,20);
        live.ball(elbow,{.072,.073,.075},blue,17,9);
        turnedFitting(live,wrist,u,v,24,{
            {.026,.037,seam},{.033,.045,edge},{.036,.048,cuff},{.046,.048,edge},
            {.049,.047,seam},{.052,.046,cuff},{.122,.056,cuff},{.178,.06,seam},
            {.181,.062,edge},{.185,.062,cuff},{.193,.062,edge},{.196,.061,iron},
            {.215,.064,blue},{std::max(.218,end),.067,0}});
        for(int i=0;i<8;i++){
            V d=u*std::cos(i*ain::pi/4)+v*std::sin(i*ain::pi/4);
            live.line(wrist+back*.056+d*.047,wrist+back*.175+d*.06,.00125,.0018,seam,5);
            live.ball(wrist+back*.185+d*.061,{.0028,.0028,.0028},edge,6,4);
        }
        return elbow;
    };
    auto showGrip=[&](const Weapon& w,bool reached){
        const V front=unit(cross(w.axis,w.across));
        const V normal=-w.across;
        const V originPoint=reached?w.center:s.head()+V{.223,.47,-.37};
        auto& rig=people.Cast.arms[1];using Source=ain::people::Cast;
        auto fingers=rig.script(w.tool==Tool::Sword?renhands::Pose::Sword:renhands::Pose::Staff,
            Source::source(originPoint),Source::source(front),Source::source(normal),reached?.99f:float(.17+.63*smooth((n-16.)/9.)));
        Finger actual;actual.valid=actual.hasJoints=true;
        for(int i=0;i<21;i++)actual.joints[i]=Source::game(fingers[i]);
        Weapon::Contact grip;
        if(!Weapon::palm(actual,1,grip))return;
        V delta=originPoint-grip.p;
        for(auto& pt:fingers)pt=pt+Source::source(delta);
        const V wrist=Source::game(fingers[0]);
        const V elbow=sleeve(wrist,1);
        hero.State.clear();
        people.Cast.palmMesh(hero.State.parts[ain::people::Hands],1,fingers,elbow);
        people.Show(0,0);
    };
    if(shot==TEXT("bristle")){
        // A quiet grazing beat before the fight, using the live animal rig.
        s.elapsed=s.sim.now=t+8.82;
        auto at=s.sim.boar.p;
        double angle=1.16-.469*smooth(t/3.3);
        eye=at+V{2.39*std::sin(angle),-2.39*std::cos(angle),.684+.073*smooth(t/3.2)};
        target=at+V{0.,-.238,.58};fov=56.;
        objects(live,s);boar(live,s);return;
    }
    if(shot==TEXT("ascent")){
        const double u=smooth(t/6.44);
        const V ring=V{0,ain::stairEnd+22.,ain::levelRise+4.14}-origin;
        eye=ring+V{3.49-6.27*u,-13.86+5.63*u,-2.31+1.53*u};
        target=ring+Z*(.73-.31*u);fov=66.-10.*u;
        s.elapsed=s.sim.now=t;
        s.player.foot=V{eye.x+origin.x,eye.y+origin.y,ain::levelRise};
        s.player.eyeZ=eye.z+origin.z;
        return;
    }
    if(IsDreamTake()){
        // 梦幻国度 5 支电影级 1080p 分镜：全部基于 Geography.h 单一真值高度场与七大地标冻结坐标，
        // 严格保证相机高于地表/水面零穿模，且全程 Z <= 86m 防止触发 94m 二层底板封顶遮挡云海。
        const double dur=std::max(1.,double(std::max(1,Total-1))/double(std::max(1,Rate)));
        const double p=sat(t/dur);
        const double u=smooth(p);
        // 星落溪流与碧潭水面高于河床（碧潭水面 8.2m、河床仅 4.2m），只取 field() 会让贴水机位沉入水下，
        // 因此在河道半宽内取水面高度作为安全地表。
        auto surfaceZ=[](double wx,double wy){
            double z=std::max(ain::land::field(wx,wy),3.10);
            const auto rq=ain::land::riverQuery(wx,wy);
            if(rq.dist<rq.halfWidth+2.)z=std::max(z,rq.waterZ);
            // R6.5 修复 dream_twilight f198 贴地穿帮：跨过 L2 石拱桥时必须叠加 bridgeDeckZ 标高（7.8m），
            // 否则 surfaceZ 只取水面 4.3m 会导致镜头紧贴桥面青石板仅 30cm。
            if(std::abs(wx-ain::land::bridgeCenterX)<ain::land::bridgeHalfW+1.5 &&
               std::abs(wy-ain::land::bridgeCenterY)<=ain::land::bridgeHalfSpan+1.5){
                z=std::max(z,ain::land::bridgeDeckZ(wy));
            }
            return z;
        };
        // 分段平滑路径插值器，用于长曲线低空滑翔/俯冲，消除折角顿挫并维持 TSR 历史帧稳定。
        auto spline4=[](double s,V p0,V p1,V p2,V p3){
            const double q=sat(s);
            const double o=1.-q;
            return p0*(o*o*o)+p1*(3.*o*o*q)+p2*(3.*o*q*q)+p3*(q*q*q);
        };
        V worldEye{},worldLook{};
        if(shot==TEXT("f1_bird_to_eye")){
            // 一层全景第一步（20s / 600f）：鸟瞰图顺滑俯冲转为玩家平视镜头。
            // 起点 (-128,-2958,84) 严格低于 94m 二层底板，横览三段瀑布→大 S 弯星落溪→全 R8 彩林→三孔拱桥→翡翠湖与湖心塔；
            // 终点落至湖畔开阔草坪 (246,-2715) 眼高 1.85m，平视东北侧逆光下的 R8 英雄红枫/密银杏/绕背藤灯组与湖心塔倒影。
            const double hz=ain::land::field(265.,-2700.);
            worldEye=spline4(u,
                V{-128.,-2958.,84.0},
                V{ 18.,-2892.,56.0},
                V{164.,-2790.,24.0},
                V{246.,-2715.,surfaceZ(246.,-2715.)+1.85});
            worldEye.z=std::clamp(std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+1.70),4.6,86.0);
            worldLook=spline4(u,
                V{168.,-2805.,10.0},
                V{245.,-2720.,8.0},
                V{264.,-2702.,hz+4.0},
                V{266.5,-2699.,hz+2.95});
            fov=66.-10.*u;
        }else if(shot==TEXT("f1_long_to_close")){
            // 一层全景第二步（20s / 600f）：长远镜头指数等速推进至 R8 英雄红枫微距特写。
            // 起点在开阔翡翠湖面上空 (382,-2608,16.5) 距英雄组 148.8m 零树障，背湖望岸串联整片一层 R8 彩林与远山；
            // 采用指数距离插值 r(u)=r0*(r1/r0)^u 避免线性推进前慢后猛，终帧精确落在半径 3.85m 衔接第三步 360° 环绕。
            const V heroPos{265.,-2700.,ain::land::field(265.,-2700.)};
            const V focus{heroPos.x,heroPos.y,heroPos.z+3.25};
            const V dirStart=ain::unit(V{382.-heroPos.x,-2608.-heroPos.y,0.});
            const double r0=std::hypot(382.-heroPos.x,-2608.-heroPos.y);
            const double r1=3.85;
            const double r=r0*std::pow(r1/r0,u);
            const double lift=13.1*(1.-u)*(1.-u)+0.25;
            worldEye=V{heroPos.x+dirStart.x*r,heroPos.y+dirStart.y*r,heroPos.z+3.25+lift};
            worldEye.z=std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+1.50);
            worldLook=focus+V{0.,0.,2.2*(1.-u)*(1.-u)};
            fov=54.-8.*u;
        }else if(shot==TEXT("f1_closeup_360")){
            // 一层全景第三步（20s / 600f）：以 R8 英雄红枫树冠与叶柄为圆心平滑 360° 特写环绕。
            // 起始角与第二步终帧严格一致零跳切；环绕至西南侧时东北朝阳逆透五裂叶脉，
            // 同时在四周背景完整转动呈现翡翠湖、湖心塔、全 R8 彩林、加密银杏与绕背藤灯。
            const V heroPos{265.,-2700.,ain::land::field(265.,-2700.)};
            const V focus{heroPos.x,heroPos.y,heroPos.z+3.25};
            const double a0=std::atan2(-2608.-heroPos.y,382.-heroPos.x);
            const double ang=a0+2.*ain::pi*p;
            const double r=3.85-0.30*std::sin(p*2.*ain::pi);
            const double dz=0.25+0.42*std::sin(p*2.*ain::pi);
            worldEye=V{focus.x+std::cos(ang)*r,focus.y+std::sin(ang)*r,focus.z+dz};
            worldEye.z=std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+1.35);
            worldLook=focus;
            fov=46.;
        }else if(shot==TEXT("dream_godrays")){
            // R7 镜头 2（GoldenDawn，180f，toSun=(+0.669,+0.693,+0.267) 东北 44°）：
            // 略微靠古道西侧推进并微右眺，利用左侧红枫暗树干形成非对称暗框前景，
            // 让东北晨曦在右前 30.8°~35.8°（3D 33.5°~37.5°）黄金侧逆光锥内斜穿银杏/樱花林窗，
            // 把真实 Froxel 体积光柱、光斑池、灯柱爬山虎与磨损青石板及远方三孔拱桥一次收尽（Plants.bin 实测 worstClear=7.78m、los=0）。
            const double wy=-2976.+138.*u;
            const double wx=ain::land::axis(wy)-1.85+2.5*smooth((p-.22)/.65);
            const double lift=1.66+0.42*smooth((p-.48)/.52);
            worldEye={wx,wy,surfaceZ(wx,wy)+lift};
            const double ly=wy+34.+18.*smooth((p-.30)/.70);
            const double lx=ain::land::axis(ly)+1.85+0.9*std::sin(p*ain::pi);
            const double lookLift=1.60+1.90*smooth((p-.22)/.58);
            worldLook={lx,ly,surfaceZ(lx,ly)+lookLift};
            fov=58.+3.*u;
        }else if(shot==TEXT("dream_vine_arch")){
            // R7 镜头 3（EmeraldNoon，180f，toSun=(-0.679,+0.611,+0.407) 西北 48°）：
            // 站位较 R6.5 适度向东偏南外收，将视线与太阳夹角精准扩至左前 31.2°~37.3°（3D 36.7°~43.6°），
            // 避免拱门正面全背光死黑，令西北阳光斜穿 L5 巨石拱门洞口打亮大片爬山虎藤帘边缘与真实体积光柱，
            // 并保持主副浮空岛群完整同框（Plants.bin 实测 worstClear=24.34m、los=0）。
            worldEye=spline4(u,
                V{-116.,372.,47.0},
                V{-122.,396.,48.2},
                V{-129.,422.,49.2},
                V{-134.,442.,49.8});
            worldEye.z=std::clamp(std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+12.0),24.0,85.0);
            worldLook=spline4(u,
                V{-144.,520.,46.0},
                V{-150.,530.,48.5},
                V{-162.,556.,53.5},
                V{-184.,608.,59.0});
            fov=60.-4.*u;
        }else if(shot==TEXT("dream_river_falls")){
            // R7 镜头 4（EmeraldNoon，210f，toSun=(-0.679,+0.611,+0.407) 西北 48°）：
            // 彻底根治 R6.5 后半段偏离至 71°/87° 侧光及终点被河岸树顶遮挡的两大硬伤：
            // 全程保持在溪谷南偏东向西北俯瞰，将太阳锁在右前 24.5°~29.7°（3D 35.6°~59.1°）通透逆侧光锥内；
            // 起帧低悬碧潭仰拍上瀑/中瀑双叠、爬山虎分水礁与迎光闪耀水雾，后段平滑拔高至 41.5m 俯收大 S 弯侵蚀河岸与下瀑跌水（worstClear=7.90m）。
            worldEye=spline4(u,
                V{-22.,-2864.,15.2},
                V{16.,-2876.,34.5},
                V{72.,-2874.,41.0},
                V{112.,-2864.,41.5});
            worldEye.z=std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+6.0);
            worldLook=spline4(u,
                V{-66.,-2854.,17.0},
                V{-40.,-2857.,12.5},
                V{12.,-2853.,8.2},
                V{48.,-2850.,7.0});
            fov=62.-2.*u;
        }else if(shot==TEXT("dream_maple_ginkgo")){
            // R7 镜头 5（GoldenDawn，180f，toSun=(+0.669,+0.693,+0.267) 东北 44°）：
            // 彻底修正 R6.5 水平仅 0.3°~25.6° 正对太阳造成的发灰背阴死闷感：
            // 航线沿彩林西南上空稳健向北偏东滑翔，令东北晨曦从右前 34.5°~37.2°（3D 45.2°~45.8°）黄金侧逆光锥斜切树海，
            // 彻底打透银杏纯金扇叶与鸡爪槭红枫的 MSM_TwoSidedFoliage 次表面散射（Plants.bin 实测 worstClear=7.06m）。
            worldEye=spline4(u,
                V{108.,-2972.,31.5},
                V{92.,-2946.,32.5},
                V{72.,-2920.,33.5},
                V{52.,-2896.,34.5});
            worldEye.z=std::clamp(std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+14.0),24.0,85.0);
            worldLook=spline4(u,
                V{118.,-2888.,14.5},
                V{102.,-2862.,14.0},
                V{84.,-2836.,13.5},
                V{66.,-2812.,13.0});
            fov=58.+2.*u;
        }else if(shot==TEXT("dream_magic_play")){
            // R6 镜头 8（GoldenDawn，240f / 8.0s）：直接委派 MagicPlayShow.inl 驱动实机互动闭环：
            // 0..2s 雷闪断树与 36 轮偏心年轮特写 → 2..4.2s 生长藤蔓与时间催生参天银杏/红枫 →
            // 4.2..6s 炎爆弹坑与翻滚碎岩 → 6..8s 真 8 键时溯完美复原。
#if !AINCRAD_VISIONOS
            if(L.MagicShow && L.MagicShow->StepMagicShowcase(s,t,dur,eye,target,fov))return;
#endif
            // 兜底机位同步迁至 R7 受光草坪舞台 (178, -2858) 的东偏南清晰受光侧
            worldEye=V{189.4,-2860.6,11.8};
            worldLook=V{177.8,-2856.8,8.9};
            fov=58.;
        }else if(shot==TEXT("dream_dawn")){
            // 镜头 1（黄金晨曦）：沿 L1 樱金林冠青石古道（y: -2985 -> -2830）推进至 L2 三孔拱桥中央，
            // R5 盲审发现旧 lift 在 f165..169 提前抬升至 4.69m 扎进桥头下垂樱花冠（MAD=39.58），
            // 现改为拱廊内贴 1.55m 优雅低轨穿过花瀑穹顶，仅在驶出树冠进入开阔桥面（p>0.74）后再缓缓抬升亮出晨雾湖景。
            const double wy=-2985.+155.*u;
            const double wx=ain::land::axis(wy)-1.8+3.2*smooth((p-.20)/.62);
            const double lift=1.55+1.65*smooth((p-.74)/.26);
            worldEye={wx,wy,surfaceZ(wx,wy)+lift};
            const double ly=wy+46.+16.*smooth((p-.35)/.65);
            const double lx=ain::land::axis(ly)+1.2*std::sin(p*ain::pi);
            const double lookLift=3.8-0.9*smooth((p-.70)/.30);
            worldLook={lx,ly,surfaceZ(lx,ly)+lookLift};
            fov=58.+4.*u;
        }else if(shot==TEXT("dream_water")){
            // 镜头 2（翡翠正午）：全程严格保持在星落溪河道内部无树净空航线滑行（实测 maxRivD/hw<=0.67、距高大乔木>=11.7m），
            // R5 盲审发现旧 worldLook 由西向东直线穿过机位正下方导致 f090 低头直盯岸边泥石（MAD=46.75）；
            // 现将中间控制点向北侧外弧展开（f090 水平视距>=42m、柔和俯角 -11°），丝滑衔接飞瀑→樱金河谷→三孔拱桥→翡翠湖湾。
            worldEye=spline4(u,
                V{-14.,-2860.,14.8},
                V{38.,-2846.,18.5},
                V{126.,-2824.,20.5},
                V{256.,-2802.,19.0});
            worldEye.z=std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+3.2);
            worldLook=spline4(u,
                V{-58.,-2860.,18.5},
                V{42.,-2772.,12.5},
                V{196.,-2796.,8.0},
                V{345.,-2690.,5.2});
            fov=59.+4.*u;
        }else if(shot==TEXT("dream_mountain")){
            // 镜头 3（雄奇山川）：沿中部山谷东侧高台恢弘横移推升，
            // 同框呈现构造山脊、苔藓绝壁、L5 天穹巨石拱门（{-145,520,48}）、
            // L6 浮空晶石群岛（主岛 {-240,660,74} 与副岛）以及翻涌银边多重散射体积云海。
            worldEye=spline4(u,
                V{54.,305.,52.0},
                V{44.,435.,61.0},
                V{18.,560.,68.0},
                V{-32.,652.,74.0});
            worldEye.z=std::clamp(std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+12.0),16.0,85.0);
            worldLook=spline4(u,
                V{-145.,515.,46.0},
                V{-158.,548.,54.0},
                V{-195.,612.,63.0},
                V{-228.,658.,68.0});
            fov=62.-6.*u;
        }else if(shot==TEXT("dream_twilight")){
            // 镜头 4（紫罗兰星辉黄昏）：紫金落霞 + 幽蓝巨月双天体！
            // 沿 L1/L7 秘境低轨滑行至开阔 L2 星落青石拱桥（y: -2945 -> -2832），
            // R5 盲审发现 f046 附近右侧下垂樱枝轻掠镜头；现微降拱廊内 lift 至 1.50m 并更居中滑行，
            // 仅在出拱廊（p>0.72）后平稳抬升至 3.3m 收束于暖金石桥与紫罗兰晚霞。
            // R6 镜头 6（VioletTwilight，210f）：极致冷暖多重打光 + 暖金桥灯湿润石砖倒影 +
            // 爬山虎拱桥 + 荧光蕈与 3D 萤火虫。提高低轨基准至 1.66m 避免前景樱枝擦镜，收束于拱桥暖金倒影。
            const double wy=-2938.+112.*u;
            const double wx=ain::land::axis(wy)-0.9+2.0*smooth((p-.26)/.62);
            const double lift=1.66+1.84*smooth((p-.68)/.32);
            worldEye={wx,wy,surfaceZ(wx,wy)+lift};
            const double ly=wy+34.+18.*u;
            const double lx=ain::land::axis(ly)+1.2*std::sin(p*ain::pi);
            const double lookLift=2.0+1.8*smooth((p-.52)/.48);
            worldLook={lx,ly,surfaceZ(lx,ly)+lookLift};
            fov=56.;
        }else if(shot==TEXT("dream_materialize")){
            // R6 镜头 1（dream_materialize，GoldenDawn，240f / 8.0s）：
            // 开阔高台俯瞰机位（完全高于林冠零树叶糊脸），晨光金辉斜映远方三孔拱桥、
            // 蜿蜒星落溪流、彩林与翡翠湖湾，由青蓝全息网格经双色光带指数缓出推扫 52->4800m 后锁死稳态。
            worldEye=spline4(u,
                V{122.,-2928.,34.0},
                V{132.,-2910.,36.0},
                V{146.,-2888.,37.5},
                V{160.,-2866.,39.0});
            worldEye.z=std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+14.0);
            worldLook=spline4(u,
                V{162.,-2818.,8.5},
                V{178.,-2798.,7.5},
                V{205.,-2765.,6.0},
                V{240.,-2725.,5.0});
            fov=62.;
        }else{
            // R7 镜头 7（dream_panoramic 云海俯冲全览，GoldenDawn，240f / 8.0s 一镜到底）：
            // 彻底修正 R6.5 水平仅 0.3°~10.5° 直怼太阳造成的白屏致盲与湖面死耀斑：
            // 将俯冲弧线偏东展开并收束于湖湾北岸斜望湖心塔 (674,-2503)，使东北晨曦稳定落于左前 27.7°~33.8°（3D 32.7°~54.1°）侧逆光锥，
            // 同时完整串联 3 段瀑布、爬山虎三孔拱桥、翡翠湖金波与清晰塔身倒影（Plants.bin 实测 worstClear=14.73m）。
            worldEye=spline4(u,
                V{-182.,-2886.,82.0},
                V{-40.,-2878.,60.0},
                V{140.,-2796.,40.0},
                V{314.,-2620.,36.0});
            worldEye.z=std::clamp(std::max(worldEye.z,surfaceZ(worldEye.x,worldEye.y)+8.5),12.0,86.0);
            worldLook=spline4(u,
                V{-62.,-2860.,18.0},
                V{82.,-2834.,10.0},
                V{246.,-2760.,7.0},
                V{674.,-2503.,24.0});
            fov=66.-5.*u;
        }
        eye=worldEye-origin;
        target=worldLook-origin;
        s.elapsed=s.sim.now=t;
        // 同步玩家足底与视角朝向，驱动 Regions 地块流送与 Dressing 植被高模按当前机位实时加载。
        s.player.foot=V{worldEye.x,worldEye.y,ain::land::field(worldEye.x,worldEye.y)};
        s.player.eyeZ=worldEye.z;
        const V dir=worldLook-worldEye;
        s.player.yaw=std::atan2(dir.x,dir.y);
        s.player.pitch=std::atan2(dir.z,std::max(1e-4,ain::length(flat(dir))));
        return;
    }
    if(shot==TEXT("biome_road")||shot==TEXT("biome_cliff")||shot==TEXT("biome_forest")||shot==TEXT("biome_glide")){
        // 生态地编 1080p 专项验收镜头：直接采样 Geography.h 单真值高度场与主路轴线，
        // 保证相机始终位于地表与湖面之上且零穿模，同时同步 player.foot 驱动分页流送。
        const double dur=std::max(1.,double(std::max(1,Total-1))/double(std::max(1,Rate)));
        const double p=sat(t/dur);
        const double u=smooth(p);
        auto surfaceZ=[](double wx,double wy){return std::max(ain::land::field(wx,wy),3.05);};
        V worldEye{},worldLook{};
        if(shot==TEXT("biome_road")){
            // 镜头一：主干道与岔路 0（林间猎径，路口 (45.65,-3350) 向东延伸）交汇段，
            // 前半段贴近东侧路肩看车辙/碎石/坡坎/路缘野草，中后段抬升并转向东侧俯视 Y 型路口汇入。
            const double wy=-3405.+115.*u;
            const double wx=ain::land::axis(wy)-2.2+6.4*smooth((p-.28)/.58);
            const double lift=1.55+3.15*smooth((p-.46)/.50);
            const double gz=surfaceZ(wx,wy);
            worldEye={wx,wy,gz+lift};
            const double ly=wy+32.+10.*smooth((p-.35)/.55);
            const double spurSwing=18.5*smooth((p-.24)/.46)*(1.-.38*smooth((p-.76)/.24));
            const double lx=ain::land::axis(ly)+spurSwing;
            worldLook={lx,ly,surfaceZ(lx,ly)+1.15-.35*smooth((p-.55)/.45)};
            fov=62.+6.*u;
        }else if(shot==TEXT("biome_cliff")){
            // 镜头二：中部山谷高峰与 3D 陡坡崖岩段（y≈280→820），高台侧移环扫西侧构造脊线、
            // 侵蚀沟谷与露岩分层，后段兼顾东侧背风干坡雨影分带。
            const double wy=290.+490.*u;
            const double wx=ain::land::axis(wy)+34.-56.*smooth((p-.12)/.82);
            const double gz=surfaceZ(wx,wy);
            const double aheadZ=surfaceZ(wx-24.,wy+45.);
            const double camZ=std::max(gz+17.+7.5*u,aheadZ+7.5);
            worldEye={wx,wy,camZ};
            const double ly=wy+120.-35.*smooth((p-.55)/.45);
            const double lx=ain::land::axis(ly)-135.+210.*smooth((p-.58)/.42);
            worldLook={lx,ly,surfaceZ(lx,ly)+6.5};
            fov=64.-5.*u;
        }else if(shot==TEXT("biome_forest")){
            // 镜头三：湖湾南侧岔路 1 周边（y≈-2672→-2560，x≈196→234），抬升至 2.4m→4.2m 越过岸边巨石，
            // 同框呈现前景湿地芦苇与野花草甸、左侧阔叶/混交林冠与林下灌木苔石、以及右前方开阔湖面，
            // 后 2.5s 近稳镜凝视以清晰检验分级风动与草甸风浪。
            const double moveU=smooth(sat(t/4.5));
            const double holdU=sat((t-4.5)/2.5);
            const double wy=-2672.+108.*moveU+2.5*holdU;
            const double wx=196.+36.*moveU+0.8*holdU;
            const double gz=surfaceZ(wx,wy);
            const double lift=2.35+1.85*moveU+0.10*std::sin(holdU*ain::pi);
            worldEye={wx,wy,gz+lift};
            const double ly=wy+38.+10.*moveU;
            const double lx=wx-18.+40.*smooth(sat((t-1.2)/3.5));
            worldLook={lx,ly,surfaceZ(lx,ly)+1.9+0.4*moveU};
            fov=62.;
        }else{
            // 镜头四（biome_glide）：高空航拍湖湾栈桥与林带，中段俯冲切入中部山谷主干道，
            // 后段眼高巡游检验双尺度抗平铺、远中近植被 LOD 过渡与道路连续性。
            const double wy=-2650.+3070.*u;
            const double dive=smooth((p-.36)/.34);
            const double wx=ain::land::axis(wy)+175.*(1.-dive)+3.5*std::sin(p*ain::pi*2.)*dive;
            const double gz=surfaceZ(wx,wy);
            const double safeCrest=std::max(gz,surfaceZ(wx,wy+35.));
            const double alt=56.*(1.-dive)+2.7*dive;
            worldEye={wx,wy,std::max(gz+alt,safeCrest+2.2)};
            const double ly=wy+150.*(1.-dive)+42.*dive;
            const double lx=ain::land::axis(ly)+24.*(1.-dive);
            worldLook={lx,ly,surfaceZ(lx,ly)+2.0*(1.-dive)+1.5*dive};
            fov=70.-6.*dive;
        }
        eye=worldEye-origin;
        target=worldLook-origin;
        s.elapsed=s.sim.now=t;
        // 同步玩家足底与朝向到当前世界坐标，让 Regions 与 Dressing 按实时机位分页流送。
        s.player.foot=V{worldEye.x,worldEye.y,ain::land::field(worldEye.x,worldEye.y)};
        s.player.eyeZ=worldEye.z;
        const V dir=worldLook-worldEye;
        s.player.yaw=std::atan2(dir.x,dir.y);
        s.player.pitch=std::atan2(dir.z,std::max(1e-4,ain::length(flat(dir))));
        return;
    }
    if(shot==TEXT("neighbors")){
        // Visit each real actor at their world mark. Segment boundaries get a
        // warm frame budget before capture so temporal history cannot leak.
        const int order[]={1,7,2,0,5,3,4,6};
        double offset=8.*frame/std::max(8,Total);
        int cut=std::clamp(int(offset),0,7);
        int which=order[cut];
        if(LastStudy!=cut){
            people.HideAll();LastStudy=cut;Warmup=std::max(Warmup,10);
        }
        const double q=Total<=8?.44:offset-cut;
        const double sceneTime=(cut*4.83+q*2.8+.277);
        const auto actor=ain::people::town::castOrder[which];
        V mark=ain::people::town::mark(s,which);
        const double yaw=which==7?-2.433:which==0?1.15:which%2?-.5*ain::pi:.5*ain::pi;
        auto heading0=heading(yaw),side=unit(cross(heading0,Z));
        auto center=mark+Z*(1.422*ain::people::town::height(actor));
        double distance=(cut==4||cut==7?2.14:cut==6?2.06:1.88)-(cut==4?.14:.33)*smooth(q);
        double around=(.55-1.09*smooth(q))*(cut%2?1.:-1.);
        if(cut==0||cut==5){around*=.51;distance-=.101;}
        if(cut==3)around=-.69-.14*smooth(q);
        if(cut==4)around=-.75+.46*smooth(q);
        eye=center+heading0*distance+side*around+Z*(cut==4?.31:.154);
        target=center+heading0*.103+Z*(cut==4?-.147:cut==6?-.103:-.022);
        s.elapsed=s.sim.now=sceneTime;
        s.player.foot=eye+origin-Z*1.65;s.player.eyeZ=eye.z+origin.z;
        V ray=target-eye;
        s.player.yaw=std::atan2(ray.x,ray.y);s.player.pitch=std::atan2(ray.z,ain::length(flat(ray)));
        fov=56.;
        people.Populate(s);
        return;
    }
    if(shot==TEXT("market")||shot==TEXT("forge")||shot==TEXT("clock")){
        const bool smith=shot==TEXT("forge");
        const bool clock=shot==TEXT("clock");
        const V marker=(clock?V{.12,-4847.6,1.65}:smith?V{72.1,-4754.,1.33}:V{72.94,-4789.,1.28})-origin;
        const double u=smooth(t/5.);
        eye=clock?marker+V{.32*u,6.02*u,.26*u}:marker+V{-3.18+.86*u,-1.33+2.01*u,.19};
        target=clock?marker+V{.12,42.,6.-2.8*u}:marker+V{0.,0.,.0};
        if(shot==TEXT("market")){
            eye={70.64-origin.x,-4787.61-origin.y-.32*t,1.74-origin.z};
            target={72.62-origin.x,-4789.-origin.y,1.41-origin.z};
        }
        if(smith){
            eye={69.92-origin.x,-4754.85-origin.y+.25*t,1.65-origin.z};
            target={71.88-origin.x,-4754.-origin.y,1.26-origin.z};
        }
        fov=clock?76.:smith?55.:56.;
        if(smith){eye.y+=.035;target.z+=.118;fov=61.;}
        s.elapsed=s.sim.now=t;
        s.player.foot=eye+origin-Z*1.65;s.player.eyeZ=eye.z+origin.z;
        V dir=target-eye;s.player.yaw=std::atan2(dir.x,dir.y);s.player.pitch=std::atan2(dir.z,ain::length(flat(dir)));
        people.Populate(s);
        return;
    }
    if(shot==TEXT("mug")||shot==TEXT("saber")||shot==TEXT("wrist")){
        s.elapsed=s.sim.now=t;
        V foot{1.61,1.59,0.};
        const bool facial=shot==TEXT("mug"),hilt=shot==TEXT("wrist");
        const double phase=facial?std::fmod(t/2.5,1.):hilt?std::fmod(t/1.61,1.):sat(t/1.84);
        const V focus=foot+V{-.13,-2.,1.64};
        people.Cast.evaluate(hero.State,facial?Move::Idle:hilt?Move::Ready:Move::Slash,phase,
            foot,ain::pi,0,t+18.42,true,facial?Tool::Palm:Tool::Sword,1,.09,-1.,&focus);
        people.Show(0,0);
        const auto& pose=hero.State.pose;
        drawWeapon(live,hero.State.prop);
        if(facial){
            auto a=-.61+.92*smooth(t/4.4);
            eye=foot+V{std::sin(a)*1.54,-std::cos(a)*1.54,1.61};
            target=pose.eyes-Z*.093;fov=39.;
        }else if(hilt){
            target=hero.State.prop.center+hero.State.prop.axis*.076;
            eye=target+V{-.72,-.31+.18*t,.123};
            fov=47.;
        }else{
            eye=foot+V{2.36-1.47*t,-3.26,1.12};
            target=pose.hip+Z*.22;fov=60.;
        }
        objects(live,s);boar(live,s);
        return;
    }
    A kind=shot==TEXT("roll")?A::Roll:shot==TEXT("tether")?A::Pull:shot==TEXT("fight")?A::Skirmish:
        shot==TEXT("cut")?A::Cut:shot==TEXT("meteor")?A::Meteor:shot==TEXT("storm")?A::Storm:
        shot==TEXT("loot")?A::Loot:SpellTake(shot);
    Play.to(s,L.Base,kind,n);
    auto& pig=s.sim.boar;
    const V animal=pig.p+Z*.66;
    eye=s.head();target=animal;
    fov=72.;
    if(kind==A::Roll){
        const V base=s.feet();
        const double q=sat((t-27./30.)/1.18);
        const double along=smooth((t-.15)/2.89);
        target=base+Z*(.91-.36*std::sin(q*ain::pi));
        eye=V{5.43-1.31*along,-.83+1.97*along,1.09};
        fov=55.;
        Move move=q>0&&q<1?Move::Roll:Move::Ready;
        if(move==Move::Roll)people.Cast.evaluateRoll(hero.State,q,base,0.,0.,0,s.sim.now,true,Tool::Sword,1);
        else people.Cast.evaluate(hero.State,move,0.,base,0.,0,s.sim.now,true,Tool::Sword);
        people.Show(0,0);drawWeapon(live,hero.State.prop);
    }else if(kind==A::Pull||kind==A::Skirmish){
        const double approach=smooth((t-.25)/.93);
        const double hit1=smooth((t-2.067)/.16)*(1.-smooth((t-2.231)/.126));
        const double hit2=smooth((t-2.667)/.16)*(1.-smooth((t-2.831)/.126));
        const double attack=hit1+hit2;
        const double prize=kind==A::Skirmish?smooth((t-4.61)/1.14):0.;
        const double nearFace=smooth((2.36-length(flat(pig.p-s.feet())))/1.21);
        eye=s.head()+V{.088,-.071,-.027};
        V look=animal+pig.facing*(.331*nearFace)-Z*(.057*nearFace);
        // A punch moves the head of the animal relative to a steady lens.
        // Looking directly at the displaced centre would erase the recoil.
        const double stable=smooth((n-33.)/11.)*(1.-smooth((n-108.)/21.));
        look=look*(1-stable)+(s.feet()+V{.045,.89,.632})*stable;
        target=look*(1-prize)+(s.kept.chest.p+Z*.49)*prize;
        fov=81.+7.*nearFace-28.*prize;

        if(kind==A::Skirmish&&t>3.12&&t<4.9){
            const double u=smooth((t-3.51)/.36);
            auto& w=Play.held;w.tool=Tool::Sword;w.state=Weapon::State::Gripped;
            double recovery=smooth((t-3.91)/.73),lower=smooth((t-4.34)/.49);
            w.center=eye+V{.29-.52*u+.43*recovery,.47-.26*lower,-.143-.294*u-.16*recovery-.61*lower};
            w.axis=unit(V{.57-1.16*u+.91*recovery,.78-.31*lower,.72-1.22*u+.36*recovery});
            const auto across=V{-.78,0,-.62};
            w.across=unit(across-w.axis*dot(w.axis,across));
            drawWeapon(live,w);
            showGrip(w,true);
        }
        if(kind==A::Pull||n<94){
            int j=(kind==A::Pull || n<60)?0:1;
            const double leave=kind==A::Skirmish?smooth((n-51.)/9.):0.;
            const double arrive=1.-smooth((n-60.)/5.);
            const double retract=smooth((n-87.)/7.);
            const V point=j?s.head()+V{.259-.214*attack+.058*hit2,.219+.218*attack-.12*retract,
                -.429-.249*attack-.31*arrive-.44*retract}:
                s.head()+V{-.245,.61-.177*approach-.13*leave,-.161-.258*approach-.44*leave};
            auto& h=people.Cast.arms[j];using Source=ain::people::Cast;
            const V f=j?unit(Y-Z*.68):unit(Y-Z*.23);
            auto marks=h.script(renhands::Pose::Sword,Source::source(point),Source::source(f),Source::source(j?-X:X),
                float(j?.93:smooth((t-.33)/.27)));
            hero.State.clear();
            V elbow=sleeve(point,j);
            people.Cast.palmMesh(hero.State.parts[ain::people::Hands],j,marks,elbow);
            people.Show(0,0);
            if(!j && n<60){
                auto link=Play.input;
                link.pullPoint=Source::game((marks[5]+marks[17])*.5f);
                Play.tether.draw(live,s,link);
            }
        }else if(t<=3.12 || t>=4.9)hero.Hide();
    }else if(ain::visit::spellFor(kind)>=0){
        constexpr int hue[]={dye::Orange,dye::Ice,dye::Dew,dye::Green,dye::Heat,dye::Indigo,dye::Glacier,dye::Gold,dye::Flare,dye::Blue};
        eye=s.head();target=Play.viewAt;fov=Play.lens;
        showGrip(Play.held,true);
        drawWeapon(live,Play.held,hue[s.magic],ChargeState::read(s).fill);
    }else if(kind==A::Recall){
        target=s.head()+V{.014,.93,-.882+.39*smooth((n-24.)/27.)};fov=83.;
        drawWeapon(live,Play.held);
        if(Play.held.held())showGrip(Play.held,true);
        else{
            Weapon targetHand;targetHand.axis=Z;targetHand.across=X;targetHand.tool=Tool::Sword;
            showGrip(targetHand,false);
        }
    }else if(kind==A::Loot){
        V centre=s.kept.chest.p;
        eye=centre+V{.34-.13*smooth(t/3.5),-1.29+.19*smooth(t/3.),1.38};
        target=centre+Z*.541;fov=53.;
    }else{
        double arc=smooth((t-1.)/1.53)*(1.-smooth((t-2.65)/.83));
        eye=V{-2.71,1.,1.65};
        target=V{.62,11.4,2.07};
        if(kind==A::Meteor)target=V{2.1,12.,3.46+5.95*arc};
        if(kind==A::Storm){eye={.02,.57,1.58};target=V{.2,13.,6.41+5.06*std::sin(4.*smooth(t/34.))};}
        fov=kind==A::Meteor?88.:77.;
        const V forward=unit(target-eye),side=unit(cross(forward,Z)),up=unit(cross(side,forward));
        auto& staff=Play.held;staff.tool=Tool::Spell;staff.state=Weapon::State::Gripped;staff.clock=t;
        const double slash=kind==A::Cut?smooth((n-26.)/9.):0.;
        const double windup=kind==A::Meteor?smooth((t-.34)/1.46)*(1.-smooth((t-2.41)/.24)):0.;
        const double release=kind==A::Meteor?smooth((t-2.44)/.23)*(1.-smooth((t-2.75)/.69)):0.;
        double kick=0;
        for(auto it=s.events.rbegin();it!=s.events.rend();++it){
            double dt=s.elapsed-it->time;
            if(dt>1.)break;
            if(it->cue==Sound::Thunder && it->element==Element::Water)
                kick+=.42*std::sin(sat(dt/.34)*ain::pi)*std::exp(-dt*1.7);
            if(it->cue==Sound::Rumble && it->element==Element::Meteor)
                kick+=std::sin(sat(dt/.46)*ain::pi)*std::exp(-dt*1.9)*(it->pos.z<1.05?1.:.56);
        }
        const double settle=kind==A::Storm?smooth((t-3.)/4.)*(1.-smooth((t-53.4)/3.8)):0.;
        const double rest=smooth((t-1.15)/.94)*slash;
        const double breath=.006*std::sin(t*2.57);
        staff.center=eye+forward*(.69-.057*windup+.09*release-.044*kick)+side*(.345-.62*slash+.49*rest)
                         -up*(.31+.052*arc+.13*slash-.091*windup+.035*release+.142*kick+breath+.196*settle);
        staff.axis=unit(up+forward*(.53-.37*windup+.98*release+.53*kick)-side*(.32+slash-.77*rest+.18*windup));
        staff.across=unit(cross(forward,staff.axis));
        showGrip(staff,true);
        drawWeapon(live,staff,kind==A::Meteor?dye::Orange:dye::Ice,ChargeState::read(s).fill);
    }
    objects(live,s);boar(live,s);
    drawArts(live,s);drawWeather(live,s);
}
