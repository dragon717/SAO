'use strict';
const $=id=>document.getElementById(id);
const make=(tag,label,cls='')=>{const el=document.createElement(tag);if(label)el.textContent=label;if(cls)el.className=cls;return el};
const v=$('v'), stage=$('stage'), ctx=$('compare').getContext('2d'), wipe=$('wipe'), bar=wipe.querySelector('input');
let current,visible=[],group,segment='全部',replay=false,wantPlay=false,busy=false,frameRequest=0;
const clip=id=>scenes.find(s=>s.id===id);
const fmt=t=>{
 const hundredths=Math.max(0,Math.round(t*100)),p=x=>String(x).padStart(2,'0');
 return p(Math.floor(hundredths/6000))+':'+p(Math.floor(hundredths/100)%60)+'.'+p(hundredths%100);
};
const pic=key=>{const img=make('img');img.src=imageOf(key);img.alt='';img.loading='lazy';return img};
function href(label,url){
 const a=make('a',label);a.href=url;a.target='_blank';a.rel='noopener';return a;
}
function navigate(id){
 const s=clip(id);
 if(!s)return;
 if(s.group==='source'&&group!=='source'){segment='全部';$('search').value=''}
 if(location.hash!=='#'+id) location.hash=id;
 else open(s);
}
for(const [key,label] of categories){
 const b=make('button',label);
 b.dataset.id=key;
 b.onclick=()=>navigate(scenes.find(k=>k.group===key).id);
 $('nav').append(b);
}
for(const item of ['全部','人物','剑招','水系','其他魔法','VR 交互','场景','声音','界面','反例','整片']){
 const b=make('button',item);
 b.onclick=()=>{segment=item;buildList();if(visible.length&&!visible.includes(current))navigate(visible[0].id)};
 $('filters').append(b);
}
function buildList(){
 const query=$('search').value.trim().toLowerCase();
 $('find').hidden=group!=='source';
 $('section').textContent=group==='source'?'取材与时间码':categories.get(group);
 for(const el of $('nav').children)el.setAttribute('aria-current',el.dataset.id===group?'page':'false');
 for(const el of $('filters').children)el.setAttribute('aria-pressed',el.textContent===segment);
 visible=scenes.filter(s=>s.group===group&&(!s.original||((segment==='全部'||s.cat===segment)&&(s.name+s.detail+s.cat).toLowerCase().includes(query))));
 $('count').textContent=group==='source'?visible.length+' 项':String(visible.indexOf(current)+1).padStart(2,'0')+'  /  '+String(visible.length).padStart(2,'0');
 const list=$('list');
 const offset=list.scrollTop;
 list.replaceChildren();
 visible.forEach((s,i)=>{
  const row=make('button','','entry');
  row.dataset.id=s.id;
  row.setAttribute('aria-current',s===current);
  if(s.poster)row.append(pic(s.poster));else row.append(make('span',String(i+1).padStart(2,'0'),'number'));
  const card=make('span');
  card.append(make('strong',s.name));
  const summary=s.original?s.cat+'　'+fmt(s.start).slice(0,5)+' – '+fmt(s.start+s.seconds).slice(0,5):Math.round(s.seconds*100)/100+' 秒   ·   '+(s.orbit?'360°':s.fps+' 帧/秒');
  card.append(make('small',summary));
  row.append(card);row.onclick=()=>navigate(s.id);list.append(row);
 });
 if(!visible.length)list.append(make('p','没有符合条件的片段。'));
 if(list.scrollHeight>list.clientHeight){
  list.scrollTop=offset;
  const el=list.querySelector('[aria-current="true"]');
  if(el){
   const a=el.getBoundingClientRect(),b=list.getBoundingClientRect();
   if(a.top<b.top||a.bottom>b.bottom)list.scrollTop+=(a.top-b.top)-12;
  }
 }
}
$('search').oninput=buildList;
function transport(){
 $('bigPlay').hidden=!v.paused||v.currentTime>current.start+.075||!$('warning').hidden;
 $('play').firstElementChild.firstElementChild.setAttribute('d',v.paused?'M6 3l15 9-15 9z':'M5 4h5v16H5zm9 0h5v16h-5z');
 $('loop').setAttribute('aria-pressed',replay);
 $('sound').setAttribute('aria-pressed',!v.muted);
 $('sound').textContent=v.muted?'静音':current.score?'配乐':'原声';
}
function draw(){
 if(!current)return;
 if(window.gmTick)window.gmTick();
 const t=Math.min(current.seconds,Math.max(.0,v.currentTime-current.start));
 $('seek').value=t;
 $('seek').style.setProperty('--progress',100*t/current.seconds+'%');
 $('now').textContent=fmt(t);
 $('angle').textContent=current.orbit?Math.round(360*t/current.seconds)+'°':'';
 if(current.pair&&v.readyState>=2&&v.videoWidth){
  const x=Number(bar.value)/100;
  ctx.drawImage(v,0,0,1280,720,0,0,1280,720);
  if(x<1)ctx.drawImage(v,1280*x,720,1280*(1-x),720,1280*x,0,1280*(1-x),720);
  wipe.style.setProperty('--cut',bar.value+'%');
 }
}
function jump(t){
 if(!v.readyState||!current)return;
 const f=1/current.fps;
 v.currentTime=current.start+Math.min(current.seconds-f*.6,Math.max(0,t));
 draw();
}
function loopFrame(){
 draw();
 if(!busy&&!v.paused&&v.currentTime>=current.start+current.seconds-.001){
  if(replay)jump(0);else {v.pause();jump(current.seconds)}
 }
 frameRequest=v.paused?0:requestAnimationFrame(loopFrame);
}
function play(){
 if(!v.readyState){wantPlay=true;v.play().catch(()=>transport());return}
 if(v.currentTime>=current.start+current.seconds-.61/current.fps||v.currentTime<current.start)jump(0);
 v.play().catch(()=>transport());
}
function toggle(){if(v.paused)play();else v.pause()}
function step(by){
 v.pause();
 jump((Math.round((v.currentTime-current.start)*current.fps)+by)/current.fps);
}
function fail(){
 const msg=current.original?'未能读取本地原片。请保留原始文件名及项目中的「参考」目录。':'浏览器无法播放这条录像。请点下方的原文件链接，用本机播放器观看。';
 $('warning').textContent=msg;
 $('warning').hidden=false;transport();
}
function open(s){
 v.pause();wantPlay=false;busy=true;
 const changed=group!==s.group;
 current=s;group=s.group;
 if(changed)$('list').scrollTop=0;
 replay=!!s.loop;
 $('warning').hidden=true;
 $('loop').setAttribute('aria-pressed',replay);
 $('title').textContent=s.name;
 const desc=s.original?'本机原片　'+s.quality+'　'+fmt(s.start)+' – '+fmt(s.start+s.seconds):s.orbit?'实机环绕　 /　360°':'游戏实录　/　'+Math.round(s.seconds*100)/100+' 秒';
 $('meta').textContent=desc+'　/　'+s.fps+' FPS';
 $('note').textContent=s.detail;
 $('total').textContent=fmt(s.seconds);
 $('plates').replaceChildren();
 if(s.plate){
  const a=href('',imageOf(s.plate));a.append(pic(s.plate),make('span','看原图 ↗'));$('plates').append(a);
 }
 $('links').replaceChildren(href((s.original?'打开原片':'打开录像')+' ↗',s.file+(s.start?'#t='+s.start+','+(s.start+s.seconds):'')));
 if(s.poster)$('links').append(href('实机图',imageOf(s.poster)));
 for(const [text,url] of s.links)$('links').append(href(text,url));
 if(s.group==='actor'&&s.assets?.includes('art/characters/field_swordsman.glb')){
  const viewer=(location.protocol==='file:'?'http://127.0.0.1:46173':'')+'/?asset=art%2Fcharacters%2Ffield_swordsman.glb';
  $('links').append(href('侧脸灰模 ↗',viewer+'&view=side&surface=clay'),href('旋转看脸 ↗',viewer+'&view=face'));
 }else if(s.pairedGuests){
  const model=s.assets.find(asset=>asset.endsWith('_guest.glb'));
  const host=location.protocol==='file:'?'http://127.0.0.1:46173':'';
  if(model)$('links').append(href('旋转模型 ↗',host+'/?asset='+encodeURIComponent(model)));
 }
 $('seek').max=s.seconds;
 wipe.hidden=!s.pair;
 $('compare').hidden=!s.pair;
 v.style.opacity=s.pair?"0":"1";
 v.removeAttribute('poster');
 if(s.poster)v.poster=imageOf(s.poster);
 $('screen').style.aspectRatio=s.pairedGuests?'2/1':s.id==='powers'?'1920/452':s.id==='doorway'?'1712/720':s.group==='coat'?'1472/704':'16/9';
 if(s.pair){
  ctx.fillStyle='#122529';ctx.fillRect(0,0,1280,720);
  const poster=pic(s.poster);poster.loading='eager';
  poster.onload=()=>{if(current===s&&v.readyState<2)ctx.drawImage(poster,0,0,1280,720)};
 }
 buildList();v.src=s.file;v.load();transport();draw();
 if(window.gmOpen)window.gmOpen(s);
 document.title=s.name+' · 风见原野';
}
v.addEventListener('loadedmetadata',()=>{
 if(current.start)v.currentTime=current.start;
 if(window.gmSeek!==undefined){v.currentTime=current.start+window.gmSeek;delete window.gmSeek}
 v.playbackRate=Number($('rate').value);
 busy=false;
 if(wantPlay){wantPlay=false;play()}
 draw();transport();
});
v.addEventListener('loadeddata',draw);
v.addEventListener('seeked',()=>{draw();transport()});
v.addEventListener('playing',()=>{transport();if(!frameRequest)loopFrame()});
v.addEventListener('pause',()=>{transport();draw()});
v.addEventListener('ended',()=>{if(replay){jump(0);play()}});
v.addEventListener('error',fail);
$('play').onclick=toggle;$('bigPlay').onclick=toggle;v.onclick=toggle;
$('prev').onclick=()=>step(-1);$('next').onclick=()=>step(1);
$('seek').oninput=e=>jump(Number(e.target.value));
bar.oninput=draw;
$('loop').onclick=()=>{replay=!replay;transport()};
$('sound').onclick=()=>{v.muted=!v.muted;transport()};
$('rate').onchange=()=>{v.playbackRate=Number($('rate').value)};
$('fs').onclick=async()=>{
 try{
  if(document.fullscreenElement||document.webkitFullscreenElement)await (document.exitFullscreen||document.webkitExitFullscreen).call(document);
  else if(stage.requestFullscreen||stage.webkitRequestFullscreen)await (stage.requestFullscreen||stage.webkitRequestFullscreen).call(stage);
  else if(v.webkitEnterFullscreen)v.webkitEnterFullscreen();
  else window.open(current.file);
 }catch{window.open(current.file)}
};
document.addEventListener('keydown',e=>{
 if(['INPUT','SELECT','TEXTAREA'].includes(e.target.tagName)||e.target.isContentEditable||e.ctrlKey||e.metaKey||e.altKey)return;
 const key=e.key;
 if(key===' '&&e.target.tagName==='BUTTON')return;
 if(key===' ')toggle();
 else if(key===','||key==='，')step(-1);
 else if(key==='.'||key==='。')step(1);
 else if(['ArrowLeft','ArrowRight'].includes(key)&&visible.length){
  const delta=key==='ArrowLeft'?-1:1;
  navigate(visible[(visible.indexOf(current)+delta+visible.length)%visible.length].id);
 }else return;
 e.preventDefault();
});
const interpret=()=>open(clip(location.hash.slice(1))||scenes[0]);
window.addEventListener('hashchange',interpret);
interpret();
