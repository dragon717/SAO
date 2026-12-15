// Reproducible surface paintings for the cabin, drawn at twice their final
// resolution. Same offline Canvas2D pipeline as the supplied interior.js.
const {createCanvas,Path2D}=require('@napi-rs/canvas')
const fs=require('node:fs'),path=require('node:path')
const output=process.env.HOME_STAGE
const tau=Math.PI*2, {sin,cos,abs}=Math
let seed=73321,art,ctx,index=0
const dice=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296)
const between=(a,b)=>a+(b-a)*dice()
const pick=s=>s[Math.floor(dice()*s.length)]
function begin(base){
 art=createCanvas(1024,1024);ctx=art.getContext('2d');ctx.scale(2,2)
 ctx.lineJoin='round';ctx.lineCap='round'
 fill(base,0,0,512,512)
}
function finish(label,texture=1){
 ctx.save();ctx.resetTransform()
 let im=ctx.getImageData(0,0,1024,1024)
 // Dye variations at three scales, including offset warp and weft.
 let rowNoise=Array.from({length:1024},()=>between(-.036,.036))
 let colNoise=Array.from({length:1024},()=>between(-.042,.042))
 for(let y=0;y<1024;y++)for(let x=0;x<1024;x++){
  const p=(y*1024+x)*4
  const thread=colNoise[x]+rowNoise[y]+.021*sin((x+y*.09)*tau/5)+.029*sin((y-x*.11)*tau/6)
  const tone=1+between(-.053,.054)+.019*sin(x*.051+y*.023)+.017*cos(y*.139-x*.012)+thread*texture
  for(let k=0;k<3;k++)im.data[p+k]=im.data[p+k]*tone
 }
 ctx.putImageData(im,0,0);ctx.restore()
 fs.writeFileSync(path.join(output,'ornament_'+index+'.png'),art.toBuffer('image/png'))
 console.log(32+index++,label)
}
function fill(c,x,y,w,h){ctx.fillStyle=c;ctx.fillRect(x,y,w,h)}
function near(x,y,angle,fn,size=1){
 ctx.save();ctx.translate(x,y);ctx.rotate(angle);ctx.scale(size,size);fn();ctx.restore()
}
function paint(f,s,w=1){
 if(f){ctx.fillStyle=f;ctx.fill()}
 if(s){ctx.lineWidth=w;ctx.strokeStyle=s;ctx.stroke()}
}
function dot(x,y,r,c,outline=null,w=1){
 ctx.beginPath();ctx.arc(x,y,r,0,tau);paint(c,outline,w)
}
function oval(x,y,a,b,th,c,s=null,w=1){
 ctx.beginPath();ctx.ellipse(x,y,a,b,th,0,tau);paint(c,s,w)
}
function path0(arr,c,s,w=1){
 ctx.beginPath()
 for(let a of arr){
  if(a.length===4)ctx.quadraticCurveTo(...a)
  else if(a.length===6)ctx.bezierCurveTo(...a)
  else ctx.lineTo(...a)
 }
 if(c)ctx.closePath()
 paint(c,s,w)
}
const line=(arr,c,w=1)=>path0(arr,null,c,w)
const wine='#873e3f',dark='#50302c',jet='#452726',coffee='#57342e',ochre='#c09250',pale='#f0dcaf',peach='#d8b787',fir='#214847',tide='#41615d',gold='#d5ab60',blue='#244259',bluegray='#456875',chalk='#f5eace',pine='#506339',moss='#899251'
function sprig(x,y,r,theta,c,vein){
 near(x,y,theta,()=>{
  path0([[0,0],[.2*r,-.41*r,.84*r,-.3*r,r,0],[.53*r,.41*r,.13*r,.31*r,0,0]],c,vein,r*.039)
  line([[0,0],[r*.45,.061*r,.85*r,0]],vein,r*.048)
 })
}
function bloom(x,y,s,n,col,hub,stroke){
 for(let j=0;j<n;j++){
  let a=tau*j/n+.1
  near(x,y,a,()=>{
   path0([[0,0],[s*.2,-s*.18,.68*s,-s*.37,s*.89,-.193*s],[1.05*s,.016*s,.83*s,s*.233],[.56*s,s*.32,.18*s,.10*s,0,0]],col,stroke,s*.045)
   if(s>6)line([[.27*s,.01*s],[s*.63,.042*s]],hub,.052*s)
  })
 }
 dot(x,y,s*.22,hub,stroke,.45)
}
function compass(x,y,r,c,ink,points=8){
 near(x,y,0,()=>{
  for(let i=0;i<points;i++)
   near(0,0,tau*i/points,()=>{
    let t=r*(i%2===0?1:.60)
    path0([[0,0],[.122*r,-.18*r],[0,-t],[-.115*r,-.18*r]],c,ink,r*.013)
    path0([[0,0],[0,-t],[-.115*r,-.18*r]],ink)
   })
 })
}
function crossgrain(w,h,c,step){
 for(let y=0;y<h;y+=step)for(let x=0;x<w;x+=step)dot(x,y,.67,c)
}
const ring=(r,c,w)=>dot(256,256,r,null,c,w)
function diamond(x,y,r,h,c,s,w=1){
 path0([[x,y-h],[x+r,y],[x,y+h],[x-r,y]],c,s,w)
}
function border(w,c,size){
 for(let j=0;j<4;j++)near(256,256,j*tau/4,()=>fill(c,-256+w,-256+w,512-2*w,size))
}
// 32. Woven medallion. Small repeated shapes change polarity between rings.
begin('#652e31')
ring(237,jet,32);ring(196,fir,36);ring(242,pale,2);ring(248,ochre,5)
for(let [r,w,c] of [[170,3,ochre],[174,2,peach],[177,2,wine],[215,3,pale],[220,4,ochre],[225,2,gold],[231,3,tide],[253,1,pale]])ring(r,c,w)
near(256,256,0,()=>{
 for(let j=0;j<48;j++)near(0,0,j*tau/48,()=>{
  diamond(0,-196,12.7,15.5,j%2?pale:ochre,wine,1.6)
  diamond(0,-196,6,9,j%2?fir:wine,gold,1)
  path0([[0,-240],[4,-235],[0,-233],[-4,-235]],gold)
  for(let s of [-1,1])dot(11*s,-186,1.7,peach)
 })
 for(let j=0;j<24;j++)near(0,0,j*tau/24,()=>{
  path0([[0,-164],[-20,-128],[0,-113],[20,-128]],j%2?wine:coffee,ochre,2)
  sprig(0,-116,34,-Math.PI*.5,gold,coffee)
  dot(0,-153,2.8,fir)
  bloom(0,-100,6,4,pale,ochre,dark)
 })
})
ring(80,'#243f40',33);ring(96,peach,3);ring(59,gold,3)
for(let i=0;i<20;i++)near(256,256,i*tau/20,()=>bloom(0,-76,10,4,peach,wine,jet))
compass(256,256,52,gold,jet,16);bloom(256,256,29,8,pale,wine,coffee)
finish('dining rug')
// 33. Kilim with framed corner pieces and tiny flower stars.
begin('#833b3b')
for(let [n,c,w] of [[0,dark,4],[5,peach,6],[12,fir,29],[41,ochre,2],[45,coffee,3],[49,pale,3],[56,ochre,1]])border(n,c,w)
for(let i=0;i<4;i++)near(256,256,i*tau/4,()=>{
 for(let j=0;j<16;j++){
  let x=j*30-226
  sprig(x-14,-228,14,-.38,moss,ochre);bloom(x,-230,10,j%2?6:5,j%2?gold:peach,wine,jet)
 }
 for(let j=0;j<31;j++)diamond(-194+j*13,-199,4,4,gold)
})
for(let y=0;y<7;y++)for(let x=0;x<7;x++){
 let u=85+57*x,v=85+57*y
 if((x+y)%2===0)compass(u,v,17,ochre,coffee)
 else bloom(u,v,6,5,'#b76e4c',pale,coffee)
}
finish('corridor runner')
// 34. The tea towel's selvage has alternating stitched dashes.
begin('#e8d0a0')
for(let s of [1,-1]){
 ctx.save();if(s<0){ctx.translate(512,0);ctx.scale(-1,1)}
 for(let [x,w,c] of [[8,3,dark],[15,6,tide],[25,2,wine],[34,4,ochre],[45,16,tide],[68,3,wine],[77,4,tide],[85,2,coffee]])fill(c,x,0,w,512)
 for(let j=0;j<24;j++)diamond(54,j*512/24,12,11,j%2===0?coffee:wine,pale,2)
 ctx.restore()
}
for(let y=0;y<12;y++)for(let x=0;x<5;x++){
 let u=117+x*68+y%2*23,v=y*512/12
 diamond(u,v,4,2.33,coffee);dot(u,v,1,pale)
}
finish('breakfast linen',1.43)
// 35. Curled rosebuds with three tones of petal and a wandering stem.
function rose(x,y,r,turn,col,shade,hi){
 near(x,y,turn,()=>{
  for(let k=0;k<3;k++)for(let j=0;j<(7-k);j++){
   near(0,0,(j+.38*k)*tau/(7-k),()=>{
    let a=(1-.24*k)*r
    path0([[-a*.48,.24*a],[-a*.43,a*.65,-a*.77,a*.97,-a*.22,a],[a*.12,a*.94,.69,a*.81,.48*a,.46*a],[.22*a,.12*a,0,0]],k===2?hi:col,shade,.051*r)
    line([[-a*.38,a*.80],[-a*.32,a*.96,.157*a,a*.88]],hi,.055*r)
   })
  }
  oval(0,.035*r,.17*r,.15*r,.65,shade)
  line([[.098*r,.095*r],[-.13*r,.022*r,.07*r,-.081*r]],hi,.043*r)
 })
}
begin('#ead2a5')
for(let s of [7,24,477,498])fill(coffee,0,s,512,2)
for(let j=0;j<29;j++){
 let x=j*18.28
 for(let y of [17,490]){
  sprig(x,y,11,-.7,pine,dark)
  dot(x+9,y,3,wine)
 }
}
for(let row=0;row<3;row++)for(let i=-1;i<4;i++){
 let x=74+169*i+(row%2)*78,y=93+row*146
 near(x,y,.47*sin(row*5.+i),()=>{
  line([[-43,43],[-12,17,-13,-45,41,-61]],pine,2.2)
  for(let k=0;k<11;k++){
   let q=k*tau/11
   let a=between(37,76)
   let u=a*cos(q),v=a*.706*sin(q)
   line([[0,0],[.62*u,.26*v,u*.8,v*.84]],coffee,1.15)
   sprig(u*.48,v*.47,a*.56,q+(k%2?.42:-.352),pick([pine,moss,'#7a7e49','#948553']),dark)
   if(k%3===1)bloom(u*.9,v*.76,9,5,peach,wine,dark)
  }
  rose(0,-7,25,dice(),wine,'#58272b','#cd7b65')
  rose(-26,12,17,dice(),'#c0745e',wine,'#efba95')
  rose(19,13,13,-.36,'#b85848',wine,'#e69578')
 })
}
for(let row=0;row<4;row++)for(let i=0;i<13;i++)bloom(i*47+10,row*141+51,3.6,4,wine,ochre,pine)
finish('rose coverlet',1.25)
begin('#bc7477')
for(let j=-1;j<8;j++)for(let k=-1;k<8;k++){
 let x=j*80+(k%2)*40,y=k*73
 diamond(x,y,40,73,null,'#874e58',1.7)
 for(let i=0;i<3;i++)sprig(x,y,23,i*tau/3,pale,coffee)
 dot(x,y,3,ochre,wine)
}
finish('quilted pink silk')
begin('#a34b4c')
for(let y=0;y<5;y++)for(let x=0;x<8;x++){
 let u=x*64,v=y*102.4
 for(let s of [-1,1])sprig(u,v,14,s*.5-1.4,ochre,wine)
 dot(u,v,3,pale)
}
for(let x of [128,384]){
 bloom(x+2,252,49,6,'#ffc977',coffee,wine)
 bloom(x,256,44,6,pale,ochre,dark)
 dot(x,256,10,blue,ochre,2)
}
finish('tapestry cushion',1.87)
begin('#cee0bf')
for(let j=0;j<8;j++)for(let k=0;k<12;k++){
 let x=j*64+32,y=k*512/12+21
 let a=dice()*tau
 sprig(x,y,9,a,'#7e9871','#496753')
 if((j+k)%2===0)bloom(x+7,y-5,6,5,pale,wine,tide)
}
for(let y of [12,47,455,491])fill(tide,0,y,512,4)
for(let j=0;j<15;j++)for(let y of [30,475])diamond(j*35,y,16,11,bluegray,pale,3)
finish('bath sheet',1.35)
begin('#e2cda1')
for(let j=0;j<4;j++)near(256,256,tau*j/4,()=>{
 for(let i=0;i<6;i++)near((i-2.5)*84,-193,0,()=>{
  diamond(0,0,46,55,i%2?fir:wine,dark,3)
  diamond(0,0,39,46,ochre,pale,4)
  diamond(0,0,29,36,i%2?wine:fir,dark,3)
  compass(0,0,22,pale,ochre)
 })
})
for(let y=0;y<3;y++)for(let x=0;x<3;x++){
 let u=149+x*107,v=149+y*107
 diamond(u,v,53,53,wine,coffee,2)
 diamond(u,v,46,46,fir,ochre,2)
 bloom(u,v,32,8,ochre,wine,dark)
}
finish('stair tapestry')
begin('#ead8ab')
for(let i=10;i<206;i+=4.27)ring(i,between(0,1)>.5?'#d4b987':'#f4e4ba',1.3)
for(let i=0;i<130;i++)near(256,256,tau*i/130,()=>{
 fill(i%3===0?wine:tide,-1.51,-241,3,16)
 dot(0,-215,1.7,coffee)
})
for(let r of [204,208,243,246,250])ring(r,coffee,2)
finish('tea mat')
// 41–43. Three hand-painted glazes, UV projected over the rim and well.
for(let j=0;j<3;j++){
 begin(pick([chalk,'#f0e7cf','#efe6ce']))
 let c=[fir,bluegray,'#9a4140'][j]
 for(let [r,w,col] of [[165,2,c],[172,1,gold],[185,2,c],[233,2,c],[247,3,ochre],[252,2,c]])ring(r,col,w)
 let repeats=[22,15,12][j]
 for(let i=0;i<repeats;i++)near(256,256,tau*i/repeats+.022,()=>{
   bloom(0,-209,14,5,c,gold,c)
   dot(0,-209,3.3,ochre,pale)
   if(j!==0){
    line([[14,-208],[25,-201,42,-211,72,-195]],moss,2)
    sprig(17,-207,19,-.537,tide,c)
    sprig(33,-205,16,.75,moss,c)
   }
   else {diamond(29,-207,3,4,ochre);dot(14,-176,1.9,c)}
 })
 if(j!==0){
  for(let i=0;i<8;i++)near(256,256,tau*i/8,()=>{
    line([[0,0],[33,-34,16,-78,0,-138]],c,3)
    for(let k=0;k<4;k++){
     sprig(16,-38-k*16,35,-1.+(k%2)*3-1,c,tide)
     sprig(14,-32-k*16,33,-.71-(k%2)*1.71,moss,c)
    }
    bloom(0,-111,24,6,c,ochre,c)
    dot(0,-141,6,c)
  })
  bloom(256,256,39,7,c,peach,c)
 }
 finish('porcelain '+j,.0)
}
// 44. Green panels with a fine foliate inlay at the edge of the door.
begin('#315b47')
for(let [n,c,w] of [[4,'#183f32',24],[22,ochre,5],[32,'#59806a',4],[49,peach,2]])border(n,c,w)
for(let s of [1,-1]){
 ctx.save();if(s<0){ctx.translate(512,0);ctx.scale(-1,1)}
 line([[241,425],[169,385,226,258,162,177],[147,161,110,111,150,89],[175,75,187,114,163,116]],gold,3)
 for(let i=0;i<7;i++){
  let y=393-i*40,x=207-(i/7)**2*61
  sprig(x,y,40,i%2===0?-2.36:-.78,i%2?gold:'#a3ae69',pale)
 }
 bloom(147,110,26,5,'#b67c4b',gold,pale)
 ctx.restore()
}
compass(256,248,56,pale,ochre,8)
for(let i=0;i<6;i++)line([[6,70+i*60],[174,73+i*60,502,67+i*60]],'#40825e42',3)
finish('foliate panel',0)
// 45. Orbital chart. A hand-ruled moon and planetary rings.
begin('#223846')
for(let r of [38,62,82,97,132,148,188,207,227,249])ring(r,r>190?gold:'#8f8b6e',r>190?2.6:1)
for(let i=0;i<129;i++){
 let x=between(0,512),y=between(0,512)
 if(i%7===0)compass(x,y,8,pale,gold)
 else dot(x,y,between(.54,2.23),pale)
}
for(let i=0;i<72;i++)near(256,256,tau*i/72,()=>{
 line([[0,-246],[0,i%3===0?-230:-238]],pale,i%6===0?2:1)
 if(i%6===0){line([[0,-204],[0,-41]],'#bc915450',1);bloom(0,-216,7,4,pale,ochre,coffee)}
 if(i%13===0)dot(0,-148,6,pale,coffee,2)
})
for(let i=0;i<16;i++)near(256,256,i*tau/16,()=>path0([[-7,-28],[0,-59],[7,-28]],ochre,peach,1))
dot(256,256,33,gold,peach,3)
dot(340,181,24,pale);dot(350,176,23,'#233843')
finish('star chart',0)
// 46. Worn illustrated field notebook. No text is rasterised from the video.
begin('#ebd5a4')
border(22,coffee,2);border(31,ochre,1)
for(let i=0;i<14;i++){
 let len=12+Math.floor(13*dice())
 for(let j=0;j<len;j++){
  let x=50+j*16,y=i*28+74
  if(i>3&&i<11&&x>221)break
  if(dice()>.16)line([[x,y],[x+9,y-26*dice(),x+3,y+21*dice(),x+12,y-4*dice()],[x+13,y+5*dice(),x+17,y-2]],coffee,1.53)
 }
}
line([[263,366],[294,312,280,207,336,161]],pine,4)
for(let j=0;j<8;j++)sprig(295,322-j*19,between(32,61),j%2?-.61:-2.22,pine,coffee)
for(let j=0;j<4;j++)bloom(331+sin(5*j)*47,195+61*sin(4*j),23,6,peach,wine,coffee)
dot(413,426,22,wine,'#923f2c',3);compass(413,426,18,ochre,coffee)
finish('field notebook',.4)
// 47. Enamel label with a gold lip.
begin('#e7cc93')
for(let n of [7,22,39,48])border(n,n===22?wine:coffee,n===22?10:4)
for(let i=0;i<4;i++)near(256,256,tau*i/4,()=>{
 bloom(0,-171,24,5,wine,gold,coffee)
 for(let s of [-1,1])for(let j=0;j<4;j++)sprig(s*(35+37*j),-169,33,j%2?.65:-.59,tide,pine)
})
rose(252,243,94,.31,wine,coffee,peach)
finish('pantry label',0)
// 48. Clock face with hand-set numerals. Artwork UV origin is at the bottom.
begin('#ebd2a1')
ring(244,coffee,8);ring(222,ochre,2);ring(155,coffee,3);ring(147,ochre,3)
for(let i=0;i<60;i++)near(256,256,tau*i/60,()=>{
 fill(dark,-1.4,-237,i%5===0?6:3,i%5===0?16:9)
 if(i%5===0){
  const text=['XII','I','II','III','IV','V','VI','VII','VIII','IX','X','XI'][i/5]
  ctx.fillStyle=coffee;ctx.textAlign='center';ctx.font='bold 42px Georgia, serif';ctx.fillText(text,0,-173)
 }
})
compass(256,256,134,ochre,coffee,16)
finish('dial',.07)
// 49. Luminous lamp glass painted in leaded segments.
begin('#f0bb6c')
for(let j=0;j<12;j++){
 const x=j*512/12
 fill('#715033',x,0,3.2,512);fill(ochre,x+3.2,0,2,512)
 for(let s of [-1,1]){
  let y=s===-1?58:392
  diamond(x+22,y,21,57,j%3===0?'#a34d3c':'#407066',coffee,3)
  bloom(x+22,y,12,6,gold,wine,dark)
  for(let i=1;i<4;i++)diamond(x+22,y-30*i*s,5,12,j%3===1?'#60866c':wine,coffee,2)
 }
}
for(let y of [12,114,401,454,498])fill(coffee,0,y,512,5)
finish('stained lampshade',0)
// 50. Painted mountain study for the stairwell, postcards and the desk.
begin('#8bbac2')
let grad=ctx.createLinearGradient(0,0,0,379)
grad.addColorStop(0,'#408595');grad.addColorStop(.55,'#b0d6ce');grad.addColorStop(1,'#f3d4a1')
fill(grad,0,0,512,512)
dot(390,132,42,'#f8e5ad')
for(let i=0;i<140;i++){
 let x=between(0,512),y=between(94,236)+22*cos(x*.032)
 oval(x,y,between(9,52),between(5,24),.026,'#fbf4cf45')
}
for(let [r,c] of ['#93a9a5','#748f8a','#457574','#31615e','#214644'].entries()){
 let x=0,y0=278+r*43
 for(let x=0;x<512;x+=2){
  let h=y0+41*cos(x*.014+r*2.)+19*cos(x*.029+.52*r)+6*sin(x*.17)+dice()*6
  fill(c,x,h,2.5,512-h)
  if(r===0)fill('#f5e6c4',x,h,2.5,abs(19*sin(x*.068)))
  if(r>=2&&dice()>.68){
   let top=h-dice()*53
   for(let z=top;z<h;z+=6)path0([[x,z-10],[x-(z-top)*.29,z+9],[x+(z-top)*.29,z+9]],c)
  }
 }
}
for(let k=0;k<11;k++){
 let x=between(17,292),y=between(35,143)
 line([[x-9,y],[x-3,y-2,x,y+6],[x+4,y-2,x+10,y]],fir,1.68)
}
border(0,'#eddbb6',19);border(18,coffee,2)
finish('mountain postcard',.5)
