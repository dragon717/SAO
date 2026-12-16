"""A small working view camera. The observer becomes the sitter.
Three geared movements: bed swivel, bellows rack, bladed shutter.
"""
from studio import *
from props import place,setprop,props
LAB='13 第四面墙 · 客人'
TABLE=V((1.48,.18,.926))
CENTER=V((1.516,.184,.927))
def vertical(name,x,y,low,high,r,m,n=28,parent=None):
 return rod(name,(x,y,low),(x,y,high),r,m,n,.0016,parent,LAB)
def book(p,w,d,h,color,tilt):
 root=obj('皮面 · 书脊',p=p,r=(0,0,tilt),group=LAB)
 bind=aged('书 · '+color,color,.03,.53,'brown_leather',3.,.83,.002,.41,.14)
 page=aged('夹页 · 棉纸','ecd59e',0,.754,'clay_plaster',3.28,.26,.0011,.19,.12)
 gold=mat('线圈 · 黄铜','aa7946',.7,.425)
 for z in [.003,h-.003]:
  box('硬封面',(0,0,z),(w,d,.006),bind,.002,parent=root,group=LAB)
 for s in range(20):
  box('书页 · 切口',(U(-.001,.001),.001+U(-.0006,.0006),.006+(h-.012)*(s+.5)/20),(w-.013+U(-.002,.002),d-.017,(h-.012)/20),page,.00027,parent=root,group=LAB)
 box('书背',(0,-d/2+.007,h*.5),(w,.018,h-.002),bind,.005,parent=root,group=LAB)
 for scale in [-.45,-.415,.34,.38,.427]:
  box('压金线',(scale*w,-d/2-.002,h/2),(.002,.003,h-.006),gold,.0006,parent=root,group=LAB)
def bottle(p,r,h,shade,liquid,label=True,name='玻璃 · 凝露'):
 mount=obj(name,p=p,r=(0,0,U(-.316,.213)),group=LAB)
 glass=mat('料器 · '+shade,shade,.04,.123,.336,.76)
 cork=aged('木塞 · 胡桃','79502d',0,.65,'medieval_wood',4.5,.67,.0012,.56)
 wax=aged('封蜡 · 暗朱','751c13',0,.302,'brown_leather',6.1,.28,.0004,.24,coat=.242)
 liquid_m=mat('药液 · '+liquid,liquid,.085,.167,.42,.271,.078)
 twine=aged('麻绳 · 细捻','aa7b46',0,.73,'denim_fabric',4.3,.6,.0006,.54)
 gold=mat('药瓶 · 铜片','b88639',.78,.33)
 parchment=aged('药签 · 亚麻纸','d6b585',0,.827,'clay_plaster',6.1,.487,.00071,.36)
 ink=mat('铁胆墨','483423',0,.61)
 tall=U(.5,.626);neck=U(.306,.485)
 profile=[(.78,0),(.94,.016),(1,.063),(1,.162),(.989,tall-.085),(.965,tall),(.874,tall+.056),(.611,.715),(neck,.772),(neck*.96,.879),(neck*1.19,.895),(neck*1.22,.927),(neck*1.14,.952),(.94*neck,.955),(.89*neck,.918),(.866*neck,.772),(.56,.69),(.76,tall+.052),(.9,tall),(.926,tall-.096),(.927,.12),(.877,.077),(.05,.055)]
 turn('药瓶 · 厚底',(0,0,0),[(a*r,z*h)for a,z in profile],glass,48,parent=mount,group=LAB)
 level=U(.365,tall-.034)
 turn('药液弯月面',(0,0,0),[(.84*r,.077*h),(.91*r,.114*h),(.904*r,level*h),(.856*r,level*h-.001),(.05*r,level*h-.0014)],liquid_m,44,parent=mount,group=LAB)
 turn('手削软木塞',(0,0,0),[(neck*.819*r,.863*h),(neck*.99*r,.984*h),(neck*.915*r,h)],cork,20,parent=mount,group=LAB)
 if label:
  # Cloth band hugs the curved glass, with a six-line handwritten inventory.
  vs=[];fs=[]
  for z in [.164,.426]:
   for j in range(19):
    a=(j-9)*1.16/9;vs.append((1.012*r*sin(a),-1.012*r*cos(a),z*h+.00251*sin(a*2.+1.31)))
  for j in range(18):fs.append((j,j+1,j+20,j+19))
  mesh('草药签',vs,fs,parchment,parent=mount,group=LAB,smooth=True)
  for line in range(5):
   x=-.73+U(-.024,.057)
   while x<.56:
    wid=U(.094,.32);pts=[]
    for j in range(6):
     a=x+wid*j/5.
     pts.append((r*1.025*sin(a),-r*1.025*cos(a),h*(.224+.035*line)+.00251*sin(2.*a+1.31)+U(-.00089,.00095)))
    pipe('炮制手记',pts,.00052,ink,mount,LAB,False,False,0);x+=wid+U(.043,.177)
  orb('封蜡',(.68*r,-.789*r,.41*h),(.199*r,.118*r,.225*r),wax,mount,LAB,16,r=(0,0,.653))
 for j in range(4):
  ring('颈线',(0,0,h*.796+j*.0038),r*neck+.00064,.00194,twine,(0,U(-.085,.085),0),mount,LAB,n=25,k=5)
 if label:
  pipe('挂绳',[(0,-neck*r,h*.811),(.006,-r*.838,h*.703),(.019,-1.027*r,h*.517)],.00119,twine,mount,LAB)
  ring('黄铜药标',(.019,-1.04*r,h*.509),.0084,.00178,gold,(pi*.5,0,0),mount,LAB,n=24)
 return mount
def atelier():
 walnut=aged('作台 · 漆木','9b6535',.017,.418,'wood_table_worn',(.813,1.111,2.),.813,.0038,.655,.207,.117)
 oak=aged('导轨 · 橡木','704125',.01,.457,'medieval_wood',1.025,.862,.004,.543,.171)
 edge=aged('包铜 · 带扣','bd8646',.914,.31,'rusty_metal_02',3.65,.616,.000714,.371,.18)
 legs=aged('铁 · 台架','44392f',.751,.44,'rusty_metal_02',1.54,.758,.0026,.36,.196)
 top=obj('活的桌面',p=TABLE,group=LAB)
 for j in range(6):box('厚板 · 护木',(0,(j-2.5)*.161,-.034),(2.041,.1604,.068),walnut,.0022,parent=top,group=LAB)
 for end in [-1,1]:
  box('纵梁',(0,end*.426,-.127),(1.936,.045,.132),oak,.007,parent=top,group=LAB)
  box('门梃 · 黄铜角',(0,end*.481,-.063),(2.04,.012,.013),edge,.002,parent=top,group=LAB)
  for s in [-1,1]:
   vertical('立脚',s*.905,end*.386,-.926,-.053,.052,legs,20,top)
   for z in [-.87,-.72,-.2,-.132]:ring('铸铁圈',(s*.905,end*.386,z),.056,.007,edge,parent=top,group=LAB)
   box('角包',(s*.963,end*.47,-.036),(.124,.034,.062),legs,.004,parent=top,group=LAB)
   for j in [-.044,.044]:orb('六角钉',(s*.963+j,end*.488,-.036),.0046,edge,top,LAB,10)
 # Measured footprints leave a 0.6 m free circle for the camera bed.
 for i,(x,y,h,r,colr,acid,label) in enumerate([
  (.655,.43,.364,.086,'d6b992','663916',1),(.853,.51,.281,.073,'72b3a1','163e2e',0),
  (.743,.136,.218,.066,'95bbb2','1a4e54',1),(.967,.229,.331,.083,'7e856a','691e15',1),
  (1.067,.047,.143,.039,'c4daee','342747',0),(.873,-.028,.162,.048,'aa7145','5a210c',1),
  (2.286,.388,.304,.085,'768c74','314337',1),(2.386,.177,.168,.061,'b1c4c1','423318',1),
  (2.269,.061,.21,.051,'a49bc3','48223c',0),(2.354,-.153,.14,.047,'d2cdb2','73261b',1),
  (2.106,.558,.224,.052,'83bfb2','174639',0),(2.401,.531,.241,.051,'bc9c76','653617',0)]):
  bottle((x,y,.927),r,h,colr,acid,label)
 book((2.04,-.078,.928),.349,.231,.046,'523022',.109)
 book((2.017,-.071,.974),.328,.224,.037,'2d4a41',-.065)
 place('pocket_watch',(2.02,-.114,1.027),.132,(-pi*.5,0,.51),LAB)
 place('antique_ceramic_vase_01',(.555,-.043,.927),.255,-.42,LAB)
 place('brass_vase_03',(1.067,.544,.927),.249,.42,LAB)
 place('brass_candleholders',(2.09,.321,.927),.319,-.57,LAB,index=0)
 place('vintage_oil_lamp',(.544,.238,.927),.386,.15,LAB)
 place('brass_pot_01',(2.388,.62,.006),.497,-.784,LAB)
 place('wooden_spoon',(1.13,-.176,.932),.24,1.22,LAB)
 place('wicker_basket_01',(.723,.085,.009),.523,.029,LAB)
 place('magnifying_glass_01',(.593,-.175,.937),.218,(-pi*.5,0,-1.318),LAB)
 camera_box()
def camera_box():
 teak=aged('机身 · 桃花芯','854326',.033,.346,'wood_table_worn',(2.89,1.5,4.21),.735,.00084,.349,.171,.096)
 black=aged('折叠皮腔 · 棕黑','251c1d',.02,.491,'brown_leather',7.51,.728,.00084,.533,.138)
 brass=aged('镜筒 · 黄铜','c38b48',.918,.296,'rusty_metal_02',3.72,.615,.00064,.382,.244)
 gold=aged('黄铜 · 细牙','e4bc72',.94,.216,'rusty_metal_02',6.3,.292,.00028,.224,.115)
 tin=aged('发蓝钢 · 遮光叶','222026',.83,.336,'rusty_metal_02',5.13,.462,.00064,.319,.147)
 cherry=aged('片匣 · 旧樱桃木','50271b',0,.513,'medieval_wood',3.1,.53,.00124,.393,.194)
 steel=aged('螺纹 · 钼钢','ab9a87',.87,.385,'rusty_metal_02',7.14,.4,.00039,.303,.152)
 red=mat('标点 · 朱砂','c24b28',.21,.323)
 cream=mat('刻度 · 骨白','ecd3a4',.16,.431)
 flat=mat('遮光 · 黑绒','070608',0,.883)
 base=obj('黄铜摄影机 · 座',p=CENTER,group=LAB)
 head=obj('自行回望 · 水平轴',parent=base,group=LAB)
 def sq(n,p,size,m,b=.0022,root=head,r=(0,0,0)):
  return box(n,p,size,m,b,r,root,LAB)
 for r,z,d,m in [(.171,.002,.011,tin),(.164,.011,.029,brass),(.135,.027,.042,tin),(.144,.042,.052,gold)]:
  vertical('分度盘',0,0,z,d,r,m,64,base)
 for i in range(56):
  a=i*tau/56
  sq('驱动齿',(.167*cos(a),.167*sin(a),.021),(.018,.009,.012),brass if i%4 else tin,.0013,base,(0,0,a))
 sq('床板',(0,0,.069),(.338,.432,.035),teak,.004)
 for side in (-1,1):
  sq('底座包角',(side*.157,.0,.086),(.019,.429,.014),brass,.0025)
  sq('光轨',(side*.102,-.024,.101),(.019,.337,.021),tin,.0016)
  sq('蜗杆',(side*.103,-.029,.111),(.007,.338,.006),gold,.001)
  for i in range(17):
   sq('尺标',(side*.157,.011*i-.2,.0934),(.011 if i%4==0 else .006,.00097,.000674),tin,0)
  sq('机背 · 楔角',(side*.142,.14,.248),(.017,.101,.311),brass,.001)
 sq('暗箱 · 机背',(0,.14,.251),(.302,.095,.31),teak,.006)
 sq('片匣包皮',(0,.194,.266),(.275,.031,.304),black,.004)
 sq('片匣 · 提手',(0,.164,.433),(.185,.028,.019),cherry,.005)
 for side in (-1,1):sq('底脚',(side*.083,.164,.413),(.019,.026,.043),brass,.003)
 board=obj('合焦滑台',parent=head,group=LAB)
 sq('镜板 · 桃木',(0,0,.251),(.288,.041,.278),teak,.0051,board)
 sq('镜前 · 皮板',(0,-.024,.252),(.254,.011,.248),black,.0023,board)
 for i in (-1,1):
  for x,z,w,h in [(.129*i,.251,.008,.263),(0,.251+.129*i,.264,.008)]:
   sq('板边 · 包铜',(x,-.025,z),(w,.011,h),brass,.0016,board)
  sq('锁扣',(i*.142,0,.146),(.018,.061,.113),brass,.003,board)
  rod('旋钮轴',(i*.14,0,.141),(i*.175,0,.141),.018,tin,22,.001,board,LAB)
  rod('齿纹旋钮',(i*.165,0,.141),(i*.18,0,.141),.024,brass,32,.001,board,LAB)
  for z in (.132,.37):
   for x in (.116,.088):
    orb('沉头 · 一字',(i*x,-.032,z),(.0048,.003,.0048),gold,board,LAB,14)
    sq('凹槽',(i*x,-.035,z),(.007,.00055,.0014),tin,0,board,(0,U(-2,2),0))
 # Folded leather boot. Every rib moves with the fixed rear and the live rail.
 bellows=obj('调焦 · 牛皮风箱',p=(0,.094,.251),parent=head,group=LAB)
 vs=[];fs=[]
 for i in range(29):
  t=i/28;h=.139-.021*t-(i%2)*.011
  for x,z in [(-1,-1),(1,-1),(1,1),(-1,1)]:vs.append((x*h,-t,z*h))
  if i:
   k=i*4
   for j in range(4):fs.append((k-4+j,k-4+(j+1)%4,k+(j+1)%4,k+j))
 mesh('褶页 · 皮腔',vs,fs,black,parent=bellows,group=LAB)
 lens=obj('访客 · 快门',p=(0,-.025,.251),r=(pi*.5,0,0),parent=board,group=LAB)
 def cyl(n,r,a,b,m,owner=lens):
  return bevel(turn(n,(0,0,0),[(r,a),(r,b)],m,78,parent=owner,group=LAB),.0012,2)
 cyl('镜根',.111,.002,.019,brass);cyl('螺纹',.096,.014,.058,tin)
 for i in range(12):
  a=i*tau/12;orb('卡口 · 镍铆',(.101*cos(a),.101*sin(a),.02),.003,steel,lens,LAB,14)
 for q in [.021,.027,.032,.039]:
  ring('调焦螺纹',(0,0,q),.096,.0014,brass,parent=lens,group=LAB,n=74,k=7)
 turn('镜筒',(0,0,0),[(.094,.048),(.098,.054),(.098,.071),(.091,.075),(.09,.101),(.098,.11),(.099,.126),(.098,.131),(.091,.134),(.080,.134),(.076,.13),(.076,.087),(.051,.05)],brass,128,parent=lens,group=LAB,caps=False)
 for q in [.055,.073,.106,.128]:ring('镜线',(0,0,q),.097,.0023,gold,parent=lens,group=LAB,n=94)
 ring('镜头内 · 油封',(0,0,.131),.0791,.0031,tin,parent=lens,group=LAB,n=128)
 dial=obj('镜头 · 对焦环',parent=lens,group=LAB)
 for j in range(96):
  a=tau*j/96;l=.009 if j%8==0 else .005 if j%4==0 else .0029
  rr=.0905-l*.5
  sq('光圈刻度',(rr*cos(a),rr*sin(a),.134),(l,.00092,.00038),tin,.00008,dial,(0,0,a))
  if j in (0,24,48,72):orb('靛蓝与朱砂',(.094*cos(a),.094*sin(a),.133),.0023,red if not j else cream,dial,LAB,n=10)
 cyl('暗室',.078,.05,.061,flat)
 # Ten metal blades close about individual pivots behind a meniscus lens.
 blades=[]
 for j in range(10):
  a=tau*j/10
  pivot=obj('虹膜 · '+str(j+1),p=(.061*cos(a),.061*sin(a),.067+j*.00039),parent=lens,group=LAB)
  leaf=[(-.063,-.009,0),(-.058,-.027,0),(-.035,-.055,0),(-.015,-.065,0),(.008,-.057,0),(.012,-.033,0),(.008,.004,0),(-.057,.005,0)]
  mesh('蓝钢 · 叶片',leaf,[tuple(range(len(leaf)))],mat('虹膜边缘 · 铅灰','4d4436',.68,.42,0,0,.19),parent=pivot,group=LAB)
  pipe('虹膜 · 亮边',[(-.063,-.008,.0001),(-.058,-.026,.0001),(-.035,-.054,.0001)],.00039,steel,pivot,LAB,False,False,0)
  blades.append((pivot,a))
 optics=mat('冠玻璃 · 镀膜','bfdae1',.0,.038,.23,.972)
 sh=optics.node_tree.nodes.get('Principled BSDF');sh.inputs['IOR'].default_value=1.486;sh.inputs['Coat Roughness'].default_value=.082
 turn('物镜 · 凸透镜',(0,0,0),[(.001,.079),(.039,.077),(.062,.079),(.075,.083),(.075,.1),(.069,.109),(.052,.12),(.033,.126),(.017,.129),(.001,.13)],optics,100,parent=lens,group=LAB)
 for i in (-1,1):
  ring('镜内反射',(0,0,.083+i*.006),.067,.0012,steel,parent=lens,group=LAB,n=72)
 # Spring release with a mirrored reflector and a magnesium pearl.
 vertical('闪光架',.141,.135,.31,.494,.008,steel,16,head)
 dish=obj('闪光盘',p=(.141,.135,.458),r=(pi*.5,0,0),parent=head,group=LAB)
 turn('银碗',(0,0,0),[(.008,0),(.031,.006),(.053,.023),(.066,.044),(.071,.062),(.068,.063),(.06,.042),(.049,.026),(.026,.011),(.006,.004)],steel,68,parent=dish,group=LAB,caps=False)
 ring('盘边',(0,0,.063),.069,.003,brass,parent=dish,group=LAB)
 flashmat=glow('镁光 · 一瞬','ffebcb',.64)
 orb('闪光泡',(0,0,.048),(.019,.019,.029),flashmat,dish,LAB,24)
 lightbulb=light('曝光 · 镁光',(0,0,.084),None,0.,'ffebd7',.041,'POINT',parent=dish)
 value=next(n for n in flashmat.node_tree.nodes if n.type=='EMISSION').inputs['Strength']
 for fr,v in [(1,0),(457,0),(458,.78),(459,1.),(460,.43),(462,.118),(464,0)]:
  lightbulb.data.energy=157.*v;lightbulb.data.keyframe_insert('energy',frame=fr)
  value.default_value=.54+174.*v;value.keyframe_insert('default_value',frame=fr)
 cable=pipe('气囊线',[(.137,.123,.29),(.216,.104,.241),(.219,.078,.104),(.206,.02,.052),(.213,-.088,.031),(.204,-.153,-.031)],.004,black,head,LAB)
 orb('快门 · 手捏球',(.203,-.173,-.045),(.026,.047,.021),black,head,LAB,22)
 ruby=mat('测光 · 红宝石','89241a',.12,.178,.73)
 lamp=ruby.node_tree.nodes.get('Principled BSDF')
 lamp.inputs['Emission Color'].default_value=col('ff3013')
 for fr,v in [(1,.0),(343,.0),(356,3.3),(362,.25),(394,1.56),(410,1.81),(446,3.71),(455,0.)]:
  lamp.inputs['Emission Strength'].default_value=v;lamp.inputs['Emission Strength'].keyframe_insert('default_value',frame=fr)
 ring('测光表',(0.104,-.032,.147),.0091,.0028,gold,(pi*.5,0,0),board,LAB,n=32)
 orb('测光珠',(.104,-.034,.147),(.0078,.005,.0078),ruby,board,LAB,n=24)
 for fr in range(278,473):
  t=(fr-1)/24
  recoil=max(0.,t-16.85)
  look=-.813+.845*smooth(15.11,16.88,t)+.065*sin(recoil*22)*exp(-4.1*recoil)-.032*smooth(16.97,17.36,t)
  pose(head,fr,r=(0,0,look))
  push=.041*smooth(16.64,17.513,t)-.013*smooth(17.545,17.88,t)+.0021*sin(recoil*32.)*exp(-recoil*3)
  pose(board,fr,p=(0,-.098-push,0))
  pose(bellows,fr,s=(1,.184+push,1))
  pose(dial,fr,r=(0,0,push*23.82))
  stop=smooth(18.73,18.88,t)*(1-smooth(18.915,19.08,t))
  iris=.284+.267*smooth(15.31,16.84,t)+.219*smooth(16.87,17.89,t)-.762*stop
  for blade,a in blades:pose(blade,fr,r=(0,0,a+iris))

