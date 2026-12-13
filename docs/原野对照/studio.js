'use strict';
(()=>{
 const online=['http:','https:'].includes(location.protocol)&&location.pathname.startsWith('/screening/');
 if(!online){
  $('gmGo').onclick=e=>{
   e.preventDefault();
   const q=new URL('http://127.0.0.1:46173/screening/');
   q.searchParams.set('frame',Math.max(0,Math.round((v.currentTime-current.start)*current.fps)));
   q.hash=current.id;
   window.open(q,'_blank','noopener');
  };
  $('gmGo').title='先双击项目目录里的启动资产GM，再把此帧交给本机工作台';
  return;
 }
 document.documentElement.classList.add('online');
 for(const id of ['inspector','experiences','versions','beats','beatRail','frameId','pins'])$(id).hidden=false;
 let info=null,version=null,catalog=new Map(),loaded=0,toast,notes=[],build='',request=null;
 let fields={},inputs={},drafts=new Map(),point=null,pointFrame=-1,remember=new Map(),pendingOpen=null;
 let inspecting=false,ticket='',firstQuery=new URLSearchParams(location.search),latestFrame=-1;
 const alt=document.createElement('video');
 alt.muted=true;alt.playsInline=true;alt.preload='auto';
 alt.style.cssText='position:absolute;width:2px;height:2px;opacity:0;pointer-events:none';
 $('screen').prepend(alt);
 const roundFrame=()=>Math.max(0,Math.min(Math.ceil(current.fps*current.seconds)-1,Math.round((v.currentTime-current.start)*current.fps)));
 const key=()=> 'reel/'+current.id;
 const equal=(a,b)=>!!a&&!!b&&Object.keys(a).length===Object.keys(b).length&&Object.keys(a).every(k=>a[k]===b[k]);
 const url=t=>'/api/studio/take?id='+encodeURIComponent(t);
 const say=msg=>{clearTimeout(toast);$('notice').textContent=msg;$('notice').hidden=false;toast=setTimeout(()=>$('notice').hidden=true,4800)};
 const guarded=func=>async(...args)=>{try{await func(...args)}catch(e){say(e.message)}};
 async function api(path,body){
  const r=await fetch('/api/'+path,body?{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)}:{cache:'no-store'});
  const data=await r.json();if(!r.ok)throw Error(data.error||'操作未完成');
  return data;
 }
 function button(text,fn){
  const b=make('button',text);b.type='button';b.onclick=guarded(fn);return b;
 }
 function panel(id){
  for(const el of $('gmTabs').children)el.setAttribute('aria-pressed',el.dataset.panel===id);
  for(const el of document.querySelectorAll('.gmPanel'))el.hidden=el.id!==id;
 }
 $('gmTabs').onclick=e=>{if(e.target.dataset.panel)panel(e.target.dataset.panel)};
 const activeBeats=()=>version?.marks||info?.marks||[];
 const beat=f=>activeBeats().filter(k=>k.frame<=f).pop()?.name||'准备';
 function clearPin(){
  point=null;pointFrame=-1;$('dot').hidden=true;$('pins').classList.remove('arming');$('pin').setAttribute('aria-pressed','false');
 }
 function showPoint(p,f){
  point=p;pointFrame=f;
  $('dot').hidden=!p||f!==roundFrame();
  if(p){$('dot').style.left=p[0]*100+'%';$('dot').style.top=p[1]*100+'%'}
 }
 $('pin').onclick=()=>{
  v.pause();
  if($('pins').classList.contains('arming')||point){clearPin();latestFrame=-1;draw();return}
  $('pins').classList.add('arming');$('pin').setAttribute('aria-pressed','true');
  say('在画面上点一下标记位置，按 Esc 撤销');
 };
 $('pins').onclick=e=>{
  if(!$('pins').classList.contains('arming'))return;
  const b=$('screen').getBoundingClientRect();
  showPoint([(e.clientX-b.left)/b.width,(e.clientY-b.top)/b.height],roundFrame());
  $('pins').classList.remove('arming');panel('comments');latestFrame=-1;draw();$('feedback').focus();
 };
 document.addEventListener('keydown',e=>{
  if(e.key==='Escape'){clearPin();latestFrame=-1;draw()}
  if(e.target===$('feedback')&&e.key==='Enter'&&(e.metaKey||e.ctrlKey))$('issue').requestSubmit();
 });
 function syncAlt(){
  if(!inspecting||!alt.readyState||!v.readyState)return;
  const d=v.currentTime-alt.currentTime;
  if(Math.abs(d)>(v.paused?.39/current.fps:.085)&&!alt.seeking)alt.currentTime=v.currentTime;
  if(!v.paused&&alt.paused)alt.play().catch(()=>{});
  if(v.paused&&!alt.paused)alt.pause();
  alt.playbackRate=v.playbackRate;
  if(alt.readyState<2||v.readyState<2)return;
  const cut=Number(bar.value)/100;
  ctx.drawImage(alt,0,0,1280,720);
  if(cut<1)ctx.drawImage(v,v.videoWidth*cut,0,v.videoWidth*(1-cut),v.videoHeight,1280*cut,0,1280*(1-cut),720);
  wipe.style.setProperty('--cut',bar.value+'%');
 }
 for(const name of ['loadeddata','seeked'])alt.addEventListener(name,syncAlt);
 v.addEventListener('pause',syncAlt);
 function overlay(on){
  inspecting=on;
  $('overlay').setAttribute('aria-pressed',on);
  $('compare').hidden=!(on||current.pair);wipe.hidden=$('compare').hidden;
  v.style.opacity=on||current.pair?'0':'1';
  const labels=wipe.querySelectorAll('span');
  labels[0].textContent=on?'对照版':'改造前';labels[1].textContent=on?'所选版本':'改造后';
  alt.pause();alt.removeAttribute('src');
  if(on){
   const base=info.takes.find(t=>t.token!==ticket&&t.build===info.build&&equal(t.values,info.base));
   alt.src=base?url(base.token):current.file;
   labels[0].textContent=base?'当前参数实拍':'交付原片';
  }
  alt.load();syncAlt();
 }
 $('overlay').onclick=()=>overlay(!inspecting);
 window.gmTick=()=>{
  const f=roundFrame();
  if(f!==latestFrame){
   latestFrame=f;
   $('frameId').textContent='F'+String(f).padStart(3,'0');
   $('dot').hidden=!point||pointFrame!==f;
   $('moment').textContent=beat(f)+'　·　F'+f+'　·　'+fmt(current.start+f/current.fps)+(point&&pointFrame===f?'　已标记':'');
   for(const el of $('beats').children)el.setAttribute('aria-pressed',el.textContent===beat(f));
  }
  syncAlt();
 };
 function showBeats(){
  $('beats').replaceChildren();$('beatRail').replaceChildren();
  const frames=Math.ceil(current.fps*current.seconds);
  activeBeats().forEach(mark=>{
   const b=button(mark.name,()=>{v.pause();jump(mark.frame/current.fps)});
   b.title='F'+mark.frame;
   $('beats').append(b);
   const tick=make('i');tick.style.left=mark.frame/frames*100+'%';$('beatRail').append(tick);
  });
  for(const n of notes){
   if(n.shot?.token!==ticket||n.kind!=='note')continue;
   const spot=make('i','','note');spot.style.left=n.shot.frame/frames*100+'%';spot.title=n.text;
   spot.onclick=()=>seekNote(n);$('beatRail').append(spot);
  }
  latestFrame=-1;draw();
 }
 function selectTake(token,frame=roundFrame()){
  if(!info)return;
  const target=info.takes.find(t=>t.token===token);
  if(token&&!target){say('本机没有这一次采集，已保留原批注和截图');return}
  v.pause();clearPin();overlay(false);
  const changed=token!==ticket;
  ticket=token;version=target||null;
  $('ver').value=token;
  $('overlay').hidden=!version;
  const src=version?url(token):current.file;
  if(changed||!v.readyState){
   window.gmSeek=frame/current.fps;v.src=src;v.load();
  }else jump(frame/current.fps);
  if(version&&info.profile){setControls(version.values);drafts.set(info.profile,{...version.values})}
  $('takeStatus').textContent=version?(version.kind==='draft'?'试拍':'实采'):current.original?'取材':'交付';
  showBeats();validate();
 }
 function versions(){
  const box=$('ver');box.replaceChildren(new Option(current.original?'本机参考':'交付原片',''));
  info.takes.forEach(t=>{
   const stamp=new Date(t.at).toLocaleString('zh-CN',{month:'numeric',day:'numeric',hour:'2-digit',minute:'2-digit',second:'2-digit'});
   const role=t.token===info.active?'当前参数':t.kind==='current'?'实采':'试拍';
   box.append(new Option(role+' · '+stamp,t.token));
  });
  $('swap').hidden=!info.takes.length;
  $('overlay').hidden=!ticket;
  box.value=ticket;
 }
 $('ver').onchange=()=>selectTake($('ver').value);
 $('swap').onclick=()=>selectTake(ticket?'':info.takes[0].token);
 function validate(){
  const applicable=!!info?.profile;
  if(!applicable)return;
  const unchanged=equal(fields,info.base);
  const stale=version&&(!equal(version.base,info.base)||version.build!==info.build);
  const match=version?.kind==='draft'&&equal(fields,version?.values);
  $('reset').disabled=unchanged;
  $('older').disabled=!info.previous;
  $('baseline').disabled=!!request||!info.captureReady;
  $('trial').disabled=$('baseline').disabled||unchanged;
  $('accept').disabled=!!request||unchanged||!match||stale||v.readyState<2;
  if(!request)$('verMessage').textContent=!info.captureReady?'试拍需本机 Godot 和 FFmpeg。':unchanged?'已载入游戏当前参数。':stale?'当前版本已变，请重新试拍。':match?'声画校验通过，可以保存到游戏。':'草稿未写入游戏。调好后点试拍演出。';
 }
 v.addEventListener('loadeddata',validate);
 function setControls(data){
  fields={...data};
  for(const name in fields){
   if(!inputs[name])continue;
   const [range,entry,scale]=inputs[name];
   range.value=fields[name];entry.value=fields[name]/scale;
  }
  validate();
 }
 function controls(){
  fields={};inputs={};$('sliders').replaceChildren();
  $('pilotKeys').hidden=!info.profile;
  const scope=$('scope');scope.replaceChildren();
  if(!info.profile){
   scope.textContent='这里可以逐帧审片和关联资产。选择清云单档或单个新剑招，可以调参数、试拍并保存。';
   const jump=make('div','','two');jump.append(button('清云试拍',()=>navigate('power100')),button('剑招试拍',()=>navigate('sword2')));
   scope.append(jump);return;
  }
  scope.textContent=info.profile==='cloud'?'三档魔力共用这组镜头、披风和声画参数。试拍取当前所选档。':'只调整这一招的呈现。命中时刻和伤害保持不变。';
  for(const [k,[title,lo,hi,scale,unit]] of Object.entries(info.fields)){
   const group=make('div','','slider'),label=make('label',title),range=make('input'),value=make('input'),row=make('div');
   label.htmlFor='f-'+k;range.type='range';range.min=lo;range.max=hi;range.step=1;range.id='f-'+k;range.title=k;
   value.type='number';value.min=lo/scale;value.max=hi/scale;value.step=1/scale;value.setAttribute('aria-label',title+'数值');
   inputs[k]=[range,value,scale];
   const update=val=>{
    fields[k]=Math.min(hi,Math.max(lo,Math.round(val)));
    drafts.set(info.profile,{...fields});setControls(fields);
   };
   range.oninput=()=>update(+range.value);
   value.onchange=()=>update(value.value!==''&&Number.isFinite(+value.value)?value.value*scale:fields[k]);
   value.oninput=()=>{$('accept').disabled=true};
   row.append(range,value,make('small',unit));group.append(label,row);$('sliders').append(group);
  }
  setControls(drafts.get(info.profile)||info.base);
 }
 $('reset').onclick=()=>{drafts.delete(info.profile);setControls(info.base)};
 $('older').onclick=()=>{drafts.set(info.profile,info.previous);setControls(info.previous)};
 $('copyValues').onclick=guarded(async()=>{await navigator.clipboard.writeText(JSON.stringify(fields));say('已复制参数')});
 $('importValues').onclick=guarded(()=>{
  const data=JSON.parse($('suggested').value);
  if(!data||Array.isArray(data)||typeof data!=='object'||!Object.keys(data).length)throw Error('请输入参数对象');
  for(const [k,val] of Object.entries(data)){
   const spec=info.fields[k];
   if(!Array.isArray(spec)||!Number.isInteger(val)||val<spec[1]||val>spec[2])throw Error('未知或超出范围的参数 · '+k);
  }
  setControls({...fields,...data});drafts.set(info.profile,{...fields});say('已带入草稿，尚未保存');
 });
 async function render(kind){
  if(request||!info?.profile)return;
  const id=current.id;
  const data={kind,clip:id,base:info.base,values:kind==='draft'?{...fields}:info.base};
  request=id;validate();
  try{
   const job=await api('studio/render',data);
   let state;
   do{
    await new Promise(done=>setTimeout(done,680));
    state=await api('studio/job?id='+job.id);
    if(current.id===id)$('verMessage').textContent=state.message;
   }while(state.status==='running');
   if(state.status!=='complete')throw Error(state.message);
   if(current.id===id){
    const fresh=await api('studio/info?id='+id);
    if(current.id===id){
     const changed=kind==='draft'&&!equal(data.values,fields);
     const draft={...fields};
     info=fresh;versions();selectTake(state.take.token);
     if(changed||kind==='current'){setControls(draft);drafts.set(info.profile,draft)}
    }
   }
   say(clip(id).name+' · 录制和声画校验通过');
  }finally{request=null;validate()}
 }
 $('trial').onclick=guarded(()=>render('draft'));
 $('baseline').onclick=guarded(()=>render('current'));
 $('accept').onclick=guarded(async()=>{
  if($('accept').disabled)return;
  if(!window.confirm('保存已试拍的这组参数？上版可载回草稿，重新启动源码游戏后生效。'))return;
  const id=current.id;
  const data=await api('studio/apply',{clip:id,base:info.base,token:ticket,values:fields});
  drafts.delete(data.profile);
  const fresh=await api('studio/info?id='+id);
  if(id===current.id){info=fresh;controls();versions();validate()}
  say('已保存，重启平面游戏后生效。');
 });
 function renderAssets(){
  const a=catalog.get(key());
  $('nameplate').textContent=current.name;
  $('status').textContent=a.status;$('status').dataset.status=a.status;
  for(const b of $('decide').children)b.setAttribute('aria-pressed',b.textContent===a.status);
  const before=$('target').value;
  $('target').replaceChildren();$('bindings').replaceChildren(make('p','将意见关联到演出本身，或指定对应的模型、动作、材质和声音。'));
  [a.id,...a.related].forEach(k=>{
   const entry=catalog.get(k);if(!entry)return;
   $('target').append(new Option((entry===a?'整段 · ':'')+entry.name,k));
   const aLink=href(entry.name+' ↗','/?asset='+encodeURIComponent(k));
   aLink.append(make('small',entry.path),make('small',entry.status+'  ·  '+entry.revision));
   $('bindings').append(aLink);
  });
  if(a.related.includes(before))$('target').value=before;
 }
 $('decide').onclick=guarded(async e=>{
  if(e.target.tagName!=='BUTTON'||!info)return;
  const a=catalog.get(key()),choice=e.target.textContent;
  if(ticket){say('审稿状态对应交付原片，请先切回交付原片。试拍可单独批注。');return}
  await api('decision',{items:{[a.id]:a.revision},status:choice});
  a.status=choice;
  if(key()===a.id){renderAssets();say('已记录 · '+choice)}
 });
 const format=t=>new Date(t).toLocaleString('zh-CN',{month:'numeric',day:'numeric',hour:'2-digit',minute:'2-digit'});
 function seekNote(n){
  if(!n.shot)return;
  const s=n.shot;
  if(current.id!==s.clip){pendingOpen=n;navigate(s.clip);return}
  if(s.token&&!info.takes.some(t=>t.token===s.token)){say('试拍版本已移走，请查看原批注截图');return}
  selectTake(s.token,s.frame);showPoint(s.pin,s.frame);
  if(!s.token&&catalog.get(key()).revision!==s.version)say('交付录像已更新，截图保留了当时的画面。');
  panel('comments');latestFrame=-1;
  if(s.pin)$('pin').setAttribute('aria-pressed',true);
  if(catalog.has(n.asset))$('target').value=n.asset;
  if(s.cut!=null){bar.value=s.cut;if(!current.pair&&s.token)overlay(true)}
  draw();
 }
 async function copyIssue(n){
  const s=n.shot;
  const msg=['风见原野 · 演出反馈',s.title+'  '+s.role+'  '+s.version,s.beat+'  F'+s.frame+'  '+fmt(s.sourceTime),
   n.path+'  '+n.revision,n.text,JSON.stringify(n.context),s.pin?'画面归一化坐标 '+JSON.stringify(s.pin):'',
   Object.keys(s.parameters).length?'试拍参数 '+JSON.stringify(s.parameters):'',
   location.origin+'/screening/?note='+n.id+'#'+s.clip].filter(Boolean).join('\n');
  await navigator.clipboard.writeText(msg);say('已复制修改意见与复现链接');
 }
 async function result(n){
  const text=window.prompt('回填这次修改做了什么、如何验证。','');
  if(!text?.trim())return;
  await api('result',{asset:n.asset,note:n.id,text:text.trim(),source:'人工回填'});
  await historyFor(current.id);say('已回填结果');
 }
 const showHistory=()=>{
  const thread=$('thread');
  thread.replaceChildren();
  const records=notes.filter(n=>n.kind==='note');
  $('notesCount').textContent=records.length+' 条';
  if(!records.length)thread.append(make('p','暂停后可直接记录。需要标位置时，点「标记画面」再点视频。'));
  for(const n of records){
   const item=make('div','','record'),s=n.shot;
   item.append(make('strong',s.beat+'  ·  F'+s.frame+'    '+n.name),make('p',n.text));
   if(n.snapshot){
    const photo=href('','/api/snapshot?id='+n.id);
    const img=make('img');img.src=photo.href;img.alt='批注时的截图';img.loading='lazy';photo.append(img);item.append(photo);
   }
   item.append(make('time',format(n.at)+' · '+s.role+' · '+s.version.slice(0,8)));
   const actions=make('div','','replies');
   actions.append(button('到原帧',()=>seekNote(n)),button('复制给 AI',()=>copyIssue(n)),button('回填',()=>result(n)));
   actions.append(button('AI 评审',async e=>{
    if(!confirm('将这条批注、资产信息和所附截图发给本机已登录的 Codex 做只读评审？建议不会写入游戏。'))return;
    const btn=e.currentTarget;btn.disabled=true;
    try{await api('review',{asset:n.asset,note:n.id});await historyFor(current.id)}
    finally{btn.disabled=false}
   }));
   item.append(actions);
   for(const child of notes.filter(x=>x.note===n.id).reverse()){
    item.append(make('div',(child.source||'评审')+'　'+child.text,'reply'));
   }
   thread.append(item);
  }
 };
 async function historyFor(id){
  const list=await api('history');
  if(current.id!==id)return;
  const linked=new Set(list.filter(n=>n.shot?.clip===id).map(n=>n.id));
  notes=list.filter(n=>linked.has(n.id)||linked.has(n.note));
  showHistory();showBeats();
 }
 function snap(){
  const input=current.pair||inspecting?$('compare'):v;
  if(v.readyState<2||v.seeking)throw Error('请等当前帧定位完成后再保存');
  if(inspecting&&(alt.readyState<2||alt.seeking||Math.abs(v.currentTime-alt.currentTime)>1/current.fps))throw Error('对照画面还在定位，请稍候');
  const c=make('canvas');c.width=Math.min(944,input.videoWidth||input.width);c.height=Math.round(c.width*(input.videoHeight||input.height)/(input.videoWidth||input.width));
  const pen=c.getContext('2d');pen.drawImage(input,0,0,c.width,c.height);
  if(point&&pointFrame===roundFrame()){
   for(const [width,tone] of [[5,'#151d26'],[2.5,'#ffd373']]){
    pen.beginPath();pen.strokeStyle=tone;pen.lineWidth=width;pen.arc(c.width*point[0],c.height*point[1],15,0,Math.PI*2);pen.stroke();
   }
  }
  for(const q of [.84,.71,.55,.4]){
   const raw=c.toDataURL('image/jpeg',q).split(',')[1];if(raw&&raw.length<301000)return raw;
  }
  throw Error('截图超出容量，请取消附图后再试');
 }
 const keepDraft=()=>{
  const token=$('feedback').dataset.id;
  if(!token)return;
  remember.set(token,[$('feedback').value,$('steps').value,$('expected').value,$('target').value]);
 };
 $('issue').onsubmit=guarded(async e=>{
  e.preventDefault();v.pause();
  if(!info)return;
  const a=catalog.get($('target').value),s=catalog.get(key()),f=roundFrame(),id=current.id;
  if(!a||!s)throw Error('关联素材不在当前目录');
  if(point&&pointFrame!==f)throw Error('标记在 F'+pointFrame+'。请回到该帧或取消标记。');
  if(!$('feedback').value.trim())throw Error('请填写批注意见');
  $('saveNote').disabled=true;
  try{
   const shot={clip:id,token:ticket,frame:f,pin:point,revision:s.revision,cut:current.pair||inspecting?Number(bar.value):null};
   const saved=await api('note',{asset:a.id,revision:a.revision,shot,text:$('feedback').value.trim(),
    context:{device:$('device').value,build,steps:$('steps').value,expected:$('expected').value},
    snapshot:$('snap').checked?snap():null});
   if(id!==current.id)return;
   $('feedback').value='';$('steps').value='';$('expected').value='';
   remember.delete(id);clearPin();say('已保存 '+saved.shot.beat+' · F'+saved.shot.frame);
   await historyFor(id);
  }finally{$('saveNote').disabled=false}
 });
 $('feedback').onfocus=()=>v.pause();
 $('launch').onclick=guarded(async()=>{
   const name=$('jumpGame').value;
   $('launch').disabled=true;
   try{await api('studio/play',{name});say('已请求打开 · '+$('jumpGame').selectedOptions[0].text)}
   finally{$('launch').disabled=false}
 });
 function ready(){
  const ready=api('identity').then(data=>{build=data.build});
  return Promise.all([ready,api('catalog')]).then(([,assets])=>{catalog=new Map(assets.map(a=>[a.id,a]))});
 }
 const prepared=ready();
 window.gmOpen=guarded(async s=>{
  const seq=++loaded;
  keepDraft();clearPin();version=null;ticket='';info=null;notes=[];overlay(false);latestFrame=-1;
  $('issue').reset();$('feedback').dataset.id=s.id;$('target').replaceChildren();$('thread').replaceChildren();
  $('ver').replaceChildren();$('beats').replaceChildren();$('beatRail').replaceChildren();$('pilotKeys').hidden=true;
  $('sliders').replaceChildren();$('bindings').replaceChildren();$('nameplate').textContent=s.name;$('status').textContent='读取中';
  $('inspector').scrollTop=0;
  $('jumpGame').value=s.group==='blade'?'swords':s.id==='reef'?'reef':s.id==='train'?'train':s.id==='meadow'?'meadow':s.group==='cloud'?'ritual':'base';
  const [,data]=await Promise.all([prepared,api('studio/info?id='+encodeURIComponent(s.id))]);
  if(s.segments)data.marks=s.segments.map(([name,t])=>({name,frame:Math.round(t*s.fps)}));
  if(seq!==loaded)return;
  if(!catalog.has(key()))throw Error('这份录像尚未载入素材库，刷新索引后再试。');
  info=data;renderAssets();versions();controls();showBeats();
  const draft=remember.get(s.id);
  if(draft){
   [$('feedback').value,$('steps').value,$('expected').value]=draft;
   if(catalog.has(draft[3]))$('target').value=draft[3];
  }
  await historyFor(s.id);
  if(seq!==loaded)return;
  const note=firstQuery.get('note'),f=firstQuery.get('frame'),token=firstQuery.get('take');
  firstQuery=new URLSearchParams();
  if(note){
   const n=notes.find(n=>n.id===note)||await api('note?id='+encodeURIComponent(note));
   if(n.shot)seekNote(n);
  }else if(pendingOpen){
   const n=pendingOpen;pendingOpen=null;seekNote(n);
  }else if(token||f!==null)selectTake(token||'',Math.max(0,Math.min(s.seconds*s.fps-1,Number(f)||0)));
 });
 window.gmOpen(current);
})();
