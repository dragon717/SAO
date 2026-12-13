import {autoplayEnabled} from './settings.js';
const $=id=>document.getElementById(id);
const glyphs={stack:'M3 7l9-4 9 4-9 4z M3 12l9 4 9-4 M3 17l9 4 9-4',frame:'M8 3H3v5m13-5h5v5M3 16v5h5m8 0h5v-5 M7 7h10v10H7z',expand:'M8 3H3v5m18 8v5h-5M3 3l6 6m12 12-6-6',sliders:'M3 6h8m4 0h6M3 12h3m5 0h10M3 18h10m5 0h3 M11 3v6M7 9v6m7 0v6',note:'M4 4h16v12l-5 5H4z M14 21v-6h6 M8 8h8m-8 4h5',history:'M3 11a9 9 0 1 1 2 7 M3 4v7h7 M12 7v5l3 2',search:'M16 10a6 6 0 1 1-12 0 6 6 0 0 1 12 0m-2 5 6 6',refresh:'M20 10a8 8 0 0 0-14-4L3 9m0-6v6h6 M4 14a8 8 0 0 0 14 4l3-3m0 6v-6h-6',upload:'M12 16V3m-5 5 5-5 5 5 M4 15v5h16v-5',plus:'M12 5v14M5 12h14',image:'M3 4h18v16H3z M4 17l5-5 3 3 3-5 5 7 M7 8h.1',model:'M12 2l9 5v10l-9 5-9-5V7z M3 7l9 5 9-5m-9 5v10',motion:'M14 3h.1 M10 7l4-1 2 4 4 1 M4 10l5-3 3 4-3 4-5 1m8-5 3 4 1 6',audio:'M3 10v4m4-8v12m5-15v18m5-15v12m4-8v4',music:'M8 17V6l12-3v12m-12 2a3 2 0 1 1-6 0 3 2 0 0 1 6 0m12-2a3 2 0 1 1-6 0 3 2 0 0 1 6 0',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',play:'M7 4l13 8-13 8z',pause:'M8 5v14m8-14v14',pin:'M5 4h14v16l-7-4-7 4z',clock:'M21 12a9 9 0 1 1-18 0 9 9 0 0 1 18 0 M12 6v6l4 2'};
function icon(name){return '<svg class="ico" aria-hidden="true" viewBox="0 0 24 24"><path d="'+(glyphs[name]||glyphs.image)+'"/></svg>'}
document.querySelectorAll('[data-icon]').forEach(i=>i.outerHTML=icon(i.dataset.icon));
const groups={all:['全部资产','stack'],film:['实机演出','motion'],source:['原片分镜','frame'],script:['脚本','sliders'],art:['美术','image'],ui:['界面','frame'],world:['场景','model'],shader:['着色器','sliders'],reference:['实机参考','frame'],motion:['动作动画','motion'],sound:['音效','audio'],music:['音乐','music']};
const kinds={image:'图像',text:'资源源码',scene:'场景布景',font:'字体',icon:'按键图示',hdr:'环境贴图',motion:'动作动画',model:'三维模型',audio:'音频',video:'动画片段'};
const contextFields=['build','scene','device','steps','moment','expected'];
const contextLabels=['构建版本','场景 / 机位','设备','操作步骤','观察时刻','预期结果'];
let buildLabel='';
const batch=new Map();
const size=32, drafts=new Map(), pending=new Set();
let assets=[],category='all',selected,entries=[],allEntries=[],page=0,version=0,controller,model,media,raf=0,
    running=false,t=0,duration=0,globalView=false,webAudio;
const esc=v=>String(v??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const mediaURL=id=>'/api/media?id='+encodeURIComponent(id);
const seconds=v=>(Number(v)||0).toFixed(2)+' s';
const fmt=v=>new Date(v).toLocaleString('zh-CN',{hour12:false});
const tag=a=>a.kind==='audio'?groups[a.group][0]:kinds[a.kind];
const playable=a=>a.kind==='audio'||a.kind==='video';

const typeIcon=a=>a.group==='music'?'music':glyphs[a.kind]?a.kind:'image';
async function api(path,data){const r=await fetch(path,data?{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)}:{});const v=await r.json();if(!r.ok)throw Error(v.error||'请求失败');return v}
let toastTimer;
function notify(msg){$('toast').textContent=msg;$('toast').hidden=false;clearTimeout(toastTimer);toastTimer=setTimeout(()=>$('toast').hidden=true,4200)}
const safe=fn=>async(...args)=>{try{await fn(...args)}catch(e){if(e.name!=='AbortError')notify(e.message)}};
function blank(title,detail='',symbol='history'){return '<div class="empty"><span class="emptyIcon">'+icon(symbol)+'</span><div><strong>'+esc(title)+'</strong><p>'+esc(detail)+'</p></div></div>'}
function listItems(){const query=$('query').value.toLowerCase().trim().replace(/\s+/g,' ');return assets.filter(a=>(category==='all'||a.group===category)&&(!query||[a.name,a.path,a.original,groups[a.family]?.[0]||a.family,a.role,a.status,a.id].join(' ').toLowerCase().replace(/\s+/g,' ').includes(query)))}
function filters(){
  $('filters').innerHTML=Object.entries(groups).map(([id,[label,i]])=>'<button type="button" data-group="'+id+'" aria-pressed="'+(category===id)+'" class="'+(category===id?'active':'')+'">'+icon(i)+label+'<span class="count">'+(id==='all'?assets.length:assets.filter(a=>a.group===id).length)+'</span></button>').join('');
}
let wallView=false, spinning=false, readyStage=false, stopWall=()=>{};
const assetsById=new Map();
const tiles=new IntersectionObserver(changes=>{for(const {target,isIntersecting} of changes){
  if(!target.isConnected||!isIntersecting)continue;tiles.unobserve(target);
  const asset=assetsById.get(target.dataset.thumb);
  if(asset)import('./stage.js').then(m=>m.thumbnail(asset,assetsById)).then(src=>{if(src&&target.isConnected&&target.dataset.thumb===asset.id){const img=new Image();img.alt='';img.src=src;target.replaceChildren(img)}}).catch(()=>{});
}});
function watchTiles(container){container.querySelectorAll('[data-thumb]').forEach(node=>tiles.observe(node))}
function thumbnailContent(a){
  if(a.reference)return '<img loading="lazy" alt="" src="'+mediaURL(a.reference)+'">';
  if(a.poster)return '<img loading="lazy" alt="" src="'+mediaURL(a.poster)+'">';
  if(a.group==='source')return icon('motion');
  return ['image','icon','hdr'].includes(a.kind)?'<img loading="lazy" alt="" src="'+mediaURL(a.id)+'">':a.kind==='video'?'<video muted preload="metadata" src="'+mediaURL(a.id)+'#t=0.1"></video>':icon(typeIcon(a));
}
function thumbAttr(a){return ['motion','model'].includes(a.kind)?' data-thumb="'+esc(a.id)+'"':''}
function renderList(){
  const rows=listItems();page=Math.max(0,Math.min(page,Math.ceil(rows.length/size)-1));
  $('listCount').textContent=rows.length+' 项';
  $('list').innerHTML=rows.slice(page*size,(page+1)*size).map(a=>{
    const sub=a.kind==='motion'?a.family+' · '+seconds(a.duration):a.path.split('/').pop();
    return '<button class="assetrow '+(selected?.id===a.id?'sel':'')+'" data-id="'+esc(a.id)+'" title="'+esc(a.name+' · '+sub)+'" aria-pressed="'+(selected?.id===a.id)+'"><span class="thumb '+esc(a.kind)+'"'+thumbAttr(a)+'>'+thumbnailContent(a)+'</span><span class="rowtext"><strong>'+esc(a.name)+'</strong></span></button>';
  }).join('')||blank(category==='music'?'音乐库暂无曲目':'没有匹配资产',category==='music'?'可从右上角导入音乐。':'试试其他名称或分类。','search');
  watchTiles($('list'));
  $('pages').innerHTML='<button aria-label="上一页" data-step="-1" '+(!page?'disabled':'')+'>'+icon('left')+'</button><span>'+ (rows.length?page+1:0)+' / '+Math.ceil(rows.length/size)+' 页</span><button aria-label="下一页" data-step="1" '+((page+1)*size>=rows.length?'disabled':'')+'>'+icon('right')+'</button>';
}
const animated=a=>a?.kind==='motion'||a?.kind==='video';
let playRequest=0;
function stop(){++playRequest;running=false;cancelAnimationFrame(raf);media?.pause();playIcon()}
function playIcon(){$('play').innerHTML=icon(running?'pause':'play');$('play').setAttribute('aria-label',running?'暂停':'播放')}
function clock(){
  $('time').max=duration||0;$('time').value=t;
  $('clock').textContent=t.toFixed(2)+' / '+seconds(duration);
  $('anchor').innerHTML=icon(duration?'clock':'pin')+(duration?'记录预览时间 '+seconds(t):'关联当前素材');
}
function seek(value){t=Math.max(0,Math.min(duration,Number(value)||0));if(media&&Number.isFinite(media.duration))media.currentTime=t;model?.seek(t);clock()}
function animate(n){
  if(!running)return;
  t=media?media.currentTime:t+(n-animate.last)/1000;
  animate.last=n;
  if(t>=duration){
    if(autoplayEnabled()&&animated(selected))t%=duration;
    else{t=duration;model?.seek(t);clock();stop();return}
  }
  model?.seek(t);clock();raf=requestAnimationFrame(animate);
}
async function startPlayback(automatic=false){
  if(running||!duration||globalView||wallView)return;
  if(t>=duration-.001)seek(0);
  const token=++playRequest,player=media;
  if(player){
    if(selected.kind==='video'){player.loop=autoplayEnabled();player.muted=automatic}
    await player.play();
  }
  if(token!==playRequest)return;
  running=true;playIcon();animate.last=performance.now();raf=requestAnimationFrame(animate);
}
$('play').onclick=safe(()=>running?stop():startPlayback());
$('time').oninput=e=>{stop();seek(e.target.value)};
function clearStage(){stop();readyStage=false;$('snapLabel').hidden=true;spinning=false;$('spin').setAttribute('aria-pressed','false');
  for (const id of ['resetView','faceView','profileView','inspectModel','spin']) $(id).hidden=true;
  controller?.abort();model?.dispose();model=null;if(media){media.removeAttribute('src');media.load();media=null}controller=new AbortController();duration=0;t=0;$('surface').replaceChildren();$('transport').hidden=true;$('stageTag').textContent=''}
function meta(extra=[]){const a=selected;if(!a)return;$('meta').innerHTML=[a.path.split('.').pop().toUpperCase(),...extra,groups[a.family]?.[0]||a.family].filter(Boolean).map(s=>'<span>'+esc(s)+'</span>').join('')}
async function waveform(a,signal){
  const host=$('surface'), wrap=document.createElement('div');wrap.className='soundWave';
  wrap.innerHTML='<strong>'+esc(a.name)+'</strong><div>正在读取波形…</div>';host.replaceChildren(wrap);
  try{
    const data=await fetch(mediaURL(a.id),{signal}).then(r=>r.arrayBuffer());
    if(signal.aborted)return;
    webAudio ||= new (window.AudioContext||window.webkitAudioContext)();
    const buffer=await webAudio.decodeAudioData(data);if(signal.aborted)return;
    const samples=buffer.getChannelData(0), n=110, stride=Math.max(1,Math.floor(samples.length/n)), peaks=[];
    for(let i=0;i<n;i++){let v=0;for(let j=i*stride;j<Math.min(samples.length,(i+1)*stride);j+=Math.max(1,Math.floor(stride/200)))v=Math.max(v,Math.abs(samples[j]));peaks.push(v)}
    const max=Math.max(...peaks,.001);
    wrap.lastElementChild.innerHTML='<svg viewBox="0 0 660 100" preserveAspectRatio="none" aria-label="音频波形">'+peaks.map((v,i)=>{const h=Math.max(2,88*v/max);return '<rect x="'+(i*6)+'" y="'+((100-h)/2)+'" width="3.5" height="'+h+'" rx="1.5" fill="#bda87c"/>'}).join('')+'</svg>';
  }catch(e){if(!signal.aborted)wrap.lastElementChild.textContent='可使用时间轴试听'}
}
function assetCard(a) {
  const panel=$('assetCard');
  if (!a) { panel.replaceChildren(); return; }
  const related = assets.filter(item => item.target===a.id && !item.model);
  const link = (id, label) => '<button type="button" class="assetLink" data-piece="'+esc(id)+'">'+esc(label)+'</button>';
  const field = (label,value) => '<dt>'+label+'</dt><dd>'+esc(value)+'</dd>';
  const target = assetsById.get(a.target), choice = assetsById.get(a.choice);
  const actions = ['通过','退修'];
  if (target && !a.model && !a.chosen) actions.push('选用');
  panel.innerHTML = '<div class="panelbar"><h2>资产卡</h2><small>'+esc(a.status)+'</small></div><div class="inner">'+
    '<dl>'+(a.id===a.path?'':field('编号',a.id))+field(a.role==='候选稿'?'候选版本':'当前版本',a.revision)+
    field('文件',a.path)+field('来源',a.source)+field('授权',a.license)+
    field('项目引用',a.uses.length?a.uses.join('、'):a.role==='候选稿'?'等待接入':'未发现直接文件引用')+'</dl>'+
    (a.screening?'<p><a class="assetLink" href="/screening/#'+encodeURIComponent(a.screening)+'">在实机放映室逐帧审看 ↗</a></p>':'')+
    (a.alternate && !a.model && assetsById.has(a.alternate)?'<p><button type="button" class="assetLink" data-compare>同机位换成'+(a.portrait && a.role==='建模对照'?'游戏版':'曲面版')+' ↗</button></p>':'')+
    (a.reels?.length?'<p>查看实机 '+a.reels.map(id=>'<a class="assetLink" href="/screening/#'+encodeURIComponent(id)+'">'+esc(assetsById.get('reel/'+id)?.name||id)+'</a>').join('　')+'</p>':'')+
    (target?'<p>对应资源 '+link(target.id,target.name)+'</p>':'')+
    (choice?'<p>已选用 '+link(choice.id,choice.name)+'</p>':'')+
    (a.chosen?'<p>已选作替换稿，当前游戏仍读取对应资源。</p>':'')+
    (related.length?'<p>候选稿 '+related.map(row=>link(row.id,row.name)).join(' ')+'</p>':'')+
    '<div class="eventActions">'+actions.map(label=>'<button type="button" data-decision="'+label+'">'+label+'</button>').join('')+'<button type="button" data-locate>复制定位</button></div></div>';
}
function openAsset(a,jump){
  if(!a)return;
  switchView(false);category=a.group;$('query').value='';
  page=Math.max(0,Math.floor(listItems().indexOf(a)/size));filters();return select(a,jump);
}
$('assetCard').onclick=safe(async e=>{
  if(e.target.closest('[data-compare]')&&selected?.alternate&&model){
    return openAsset(assetsById.get(selected.alternate),{view:model.view()});
  }
  const piece=e.target.closest('[data-piece]');
  if(piece) return openAsset(assetsById.get(piece.dataset.piece));
  if (e.target.closest('[data-locate]') && selected) {
    const a=selected;await navigator.clipboard.writeText([a.name,a.path,a.id,a.revision,
      location.origin+'/?asset='+encodeURIComponent(a.id)].join('\n'));notify('已复制文件位置、版本和本地链接');return;
  }
  const decision=e.target.closest('[data-decision]');
  if(decision && selected) {
    const asset=selected;
    await api('/api/decision',{items:{[asset.id]:asset.revision},status:decision.dataset.decision});
    await load();notify('审稿记录已保存');
  }
});
function saveDraft(){
  if(!selected)return;
  const fields=Object.fromEntries(contextFields.map(key=>[key,$(key).value]));
  drafts.set(selected.id,{text:$('note').value, fields, open:$('repro').open, file:$('evidence').files[0]});
}
function restoreDraft(asset){
  const draft=drafts.get(asset?.id);
  $('note').value=draft?.text||'';
  $('repro').open=!!draft?.open;
  for(const key of contextFields) $(key).value=draft?.fields[key]??(key==='build'?buildLabel:key==='device'?'桌面':'');
  $('evidence').value='';
  if(draft?.file){const transfer=new DataTransfer();transfer.items.add(draft.file);$('evidence').files=transfer.files}
}
async function select(a, jump){
  const id=++version;clearStage();const signal=controller.signal;
  saveDraft();selected=a;assetCard(a);$('stage').dataset.kind=a?.kind||'';$('stageTitle').textContent=a?.name||'';$('viewName').textContent=a?tag(a)+'预览':'预览';entries=[];renderList();restoreDraft(a);
  document.querySelector('.inspector').hidden=!a;
  if(!a){$('viewName').textContent='暂无素材';$('surface').innerHTML=blank(category==='music'?'音乐库暂无曲目':'请选择素材',category==='music'?'导入音乐后可在此试听。':'','stack');$('assetName').textContent='未选择资产';$('assetType').textContent='';$('assetPath').textContent='';$('meta').innerHTML='';$('full').disabled=true;$('trail').innerHTML=blank('暂无资产记录');$('trailCount').textContent='';return}
  $('full').disabled=false;$('assetName').textContent=a.name;$('assetPath').textContent=a.path+(a.kind==='motion'?'  ·  '+a.id:'')+'  ·  版本 '+a.revision;
  $('assetType').textContent=a.role+' / '+tag(a);meta();$('stageTag').textContent=a.kind==='model'||a.kind==='motion'?'拖动旋转 · 滚轮缩放':'原始素材';
  $('trail').innerHTML='';$('trailCount').textContent='';clock();
  const hist=await api('/api/history?id='+encodeURIComponent(a.id));if(id!==version)return;
  entries=hist;renderTrail();
  try{
    if(['image','scene'].includes(a.kind)){
      const img=new Image();img.alt=a.name;img.src=mediaURL(a.reference||a.id)+'&v='+a.revision;await img.decode();if(id!==version)return;
      $('surface').replaceChildren(img);meta([img.naturalWidth+' × '+img.naturalHeight]);
      if(a.reference)$('stageTag').textContent='场景实机参考图';
    }else if(a.kind==='text'){
      const response=await fetch(mediaURL(a.id),{signal});
      if(!response.ok)throw Error('读取资源失败');
      const source=await response.text();if(id!==version)return;
      const pre=document.createElement('pre');pre.className='sourcePreview';pre.textContent=source;$('surface').replaceChildren(pre);
    }else if(a.kind==='font'){
      const font=new FontFace('SaoPreview'+id,'url("'+mediaURL(a.id)+'")');
      await font.load();if(id!==version)return;
      document.fonts.add(font);signal.addEventListener('abort',()=>document.fonts.delete(font),{once:true});
      const sample=document.createElement('div');sample.className='fontSample';sample.style.fontFamily=font.family;
      sample.textContent='艾恩葛朗特'+String.fromCharCode(10)+'风见原野 · 单手剑'+String.fromCharCode(10)+'Sword Art Online 0123456789';$('surface').replaceChildren(sample);
    }else if(playable(a)){
      const player=a.kind==='video'?document.createElement('video'):new Audio();media=player;player.preload='auto';
      player.addEventListener('ended',()=>{if(id===version){t=duration;stop();clock()}});
      const ready=new Promise((resolve,reject)=>{player.onloadedmetadata=resolve;player.onerror=()=>reject(Error('浏览器无法解码此媒体'));signal.addEventListener('abort',()=>reject(new DOMException('Aborted','AbortError')),{once:true})});
      if(a.kind==='video'){player.playsInline=true;$('surface').replaceChildren(player)}else void waveform(a,signal);
      player.src=mediaURL(a.id);
      await ready;if(id!==version)return;duration=player.duration;meta([seconds(duration)]);$('transport').hidden=false;seek(jump?.time??a.clip_start??0);
    }else{
      $('surface').textContent='正在载入三维预览…';const {modelStage}=await import('./stage.js');if(id!==version)return;
      const loaded=await modelStage($('surface'),a,signal,assetsById);if(id!==version){loaded.dispose();return}model=loaded;
      if(jump?.view){model.restore(jump.view)}
      if(a.kind==='motion'){duration=Math.max(.001,a.duration);$('transport').hidden=false;seek(jump?.time||0);meta([seconds(duration)])}
      else meta(['可旋转预览']);
      $('resetView').hidden=false;$('spin').hidden=false;
      const params=new URLSearchParams(location.search);
      const directLink=params.get('asset')===a.id;
      if(!jump?.view&&directLink)model.inspect(params.get('surface'));
      $('inspectModel').hidden=!model.supportsClay;
      $('inspectModel').value=model.view().surface;
      $('faceView').hidden=$('profileView').hidden=!a.portrait&&(a.model||a.id)!=='art/characters/field_swordsman.glb';
      if(!$('faceView').hidden && a.kind==='model'){
        $('stageTag').textContent='待机姿势 · 拖动看侧面';
        const angle=params.get('view');
        if(!jump?.view&&directLink&&['face','front','side'].includes(angle))model.portrait(angle);
      }
    }
    readyStage=true;
    $('snapLabel').hidden=['text','font'].includes(a.kind);
    if(jump?.id){
      const event=$('trail').querySelector('[data-event="'+CSS.escape(jump.id)+'"]')?.closest('.event');
      event?.classList.add('located');
      const details=event?.querySelector('.context');if(details)details.open=true;
    }
    if(jump?.revision && jump.revision!==a.revision)notify('文件版本已变化，可在资产历史查看原记录');
    if(!jump&&animated(a)&&autoplayEnabled()&&document.activeElement!==$('note'))await startPlayback(true);
  }catch(e){if(id===version&&e.name!=='AbortError')$('surface').innerHTML='<span class="noPreview">'+esc('预览未能载入 · '+e.message)+'</span>'}
}
function filtered(){page=0;filters();if(wallView){renderWall();return}if(globalView){switchView(false)}const rows=listItems();return select(rows.find(a=>a.id===selected?.id)||rows[0])}
$('filters').onclick=safe(async e=>{const b=e.target.closest('[data-group]');if(b){category=b.dataset.group;$('query').value='';$('wallQuery').value='';await filtered()}});
$('query').oninput=safe(filtered);
$('pages').onclick=e=>{const b=e.target.closest('[data-step]');if(b){page+=Number(b.dataset.step);renderList();$('list').scrollTop=0}};
$('list').onclick=safe(async e=>{const row=e.target.closest('[data-id]');if(row)await select(assets.find(a=>a.id===row.dataset.id))});

function fixedAngle(angle){
  spinning=false;model?.rotate(false);$('spin').setAttribute('aria-pressed','false');
  model?.portrait(angle);
}
$('faceView').onclick=()=>fixedAngle('front');
$('profileView').onclick=()=>fixedAngle('side');
$('inspectModel').onchange=e=>model?.inspect(e.target.value);
$('resetView').onclick=()=>{model?.reset();spinning=false;model?.rotate(false);$('spin').setAttribute('aria-pressed','false')};
$('spin').onclick=()=>{spinning=!spinning;model?.rotate(spinning);$('spin').setAttribute('aria-pressed',String(spinning))};
$('full').onclick=safe(async()=>{const s=$('stage');if(s.requestFullscreen)await s.requestFullscreen();else s.classList.toggle('zoom')});
$('stage').onclick=()=>{if($('stage').classList.contains('zoom'))$('stage').classList.remove('zoom')};
document.addEventListener('keydown',e=>{if(e.key==='Escape')$('stage').classList.remove('zoom')});
$('note').onfocus=()=>{stop();if(spinning)$('spin').click()};
async function evidenceImage(file){
  const url=URL.createObjectURL(file);
  try{
    const img=new Image();img.src=url;await img.decode();
    const canvas=document.createElement('canvas'),scale=Math.min(1,1200/img.naturalWidth,900/img.naturalHeight);
    canvas.width=Math.max(1,Math.round(img.naturalWidth*scale));canvas.height=Math.max(1,Math.round(img.naturalHeight*scale));
    const ctx=canvas.getContext('2d');ctx.drawImage(img,0,0,canvas.width,canvas.height);
    for(const quality of [.82,.65,.48,.32]){
      const raw=canvas.toDataURL('image/jpeg',quality).split(',')[1];
      if(raw.length<=320000)return raw;
    }
    throw Error('截图过大，请裁剪后重试');
  }finally{URL.revokeObjectURL(url)}
}
$('noteForm').onsubmit=safe(async e=>{
  e.preventDefault();
  const a=selected,text=$('note').value.trim(),button=e.submitter;
  if(!a||!text||button.disabled)return;
  button.disabled=true;
  try{
    const at=duration?t:null,view=model?.view()||null;
    const context=Object.fromEntries(contextFields.map(key=>[key,$(key).value.trim()]));
    const file=$('evidence').files[0];
    const attachPreview=!$('snapLabel').hidden && $('attachSnap').checked && readyStage;
    const snapshot=file?await evidenceImage(file):attachPreview?await capturePreview():null;
    if(attachPreview&&!snapshot)throw Error('当前帧尚未就绪，可稍后再试或取消附截图');
    await api('/api/note',{asset:a.id,revision:a.revision,text,time:at,view,context,snapshot});
    drafts.delete(a.id);
    if(a===selected){restoreDraft(a);await history()}
    notify('反馈已存入资产历史');
  }finally{button.disabled=false}
});
function action(label,cmd,id){return '<button type="button" data-cmd="'+cmd+'" data-event="'+esc(id)+'">'+label+'</button>'}
const titles={decision:'审稿决定',position:'初始位置',note:'修改注释',review:'AI 评审建议',result:'AI 处理结果 · 回填',error:'AI 评审未完成'};
function attachment(e){return e.snapshot?'<img class="snapshot" data-cmd="snapshot" data-event="'+esc(e.id)+'" loading="lazy" alt="'+(e.kind==='result'?'修改后截图':'反馈时的预览截图')+'" src="/api/snapshot?id='+esc(e.id)+'">':'';}
function eventHTML(e,rows,all){
  const a=assets.find(a=>a.id===e.asset), replies=rows.filter(r=>r.note===e.id).reverse();

  const loc=e.text;
  const details=contextFields.map((key,i)=>e.context?.[key]?contextLabels[i]+'　'+e.context[key]:'').filter(Boolean);
  const jumps=(e.kind==='position'||e.kind==='note')&&a?action(e.time!=null?'定位 '+seconds(e.time) :'回看素材','jump',e.id):'';
  const pendingReview=pending.has(e.id);
  return '<article class="event"><div class="eventHead"><strong>'+esc((all?e.name+' · ':'')+titles[e.kind])+'</strong><time>'+esc(fmt(e.at))+'</time></div><p>'+esc(loc)+'</p>'+(details.length?'<details class="context"><summary>复现条件</summary><p>'+details.map(esc).join('<br>')+'</p></details>':'')+attachment(e)+'<div class="eventActions">'+jumps+(e.kind==='note'&&a?action('复制给 AI','copy',e.id)+(pendingReview?'<small>AI 评审中…</small>':action('AI 评审','ai',e.id))+action('回填处理结果','result',e.id):'')+'</div>'+replies.map(r=>'<div class="reply"><strong>'+esc(r.source==='Codex'?'Codex 处理结果':titles[r.kind])+'</strong><time>'+esc(fmt(r.at))+'</time><p>'+esc(r.text)+'</p>'+attachment(r)+'</div>').join('')+'</article>';
}
function timeline(rows,all){
  const originals=rows.filter(e=>!e.note);
  if(!originals.length)return blank('暂无修改记录','添加注释后，可在此回看反馈及处理结果。');
  // Keep the most recently updated discussion visible in the full ledger.
  if(all){const latest=new Map();for(const r of rows){const k=r.note||r.id;if(!latest.has(k))latest.set(k,r.at)}originals.sort((a,b)=>latest.get(b.id).localeCompare(latest.get(a.id)))}
  return originals.map(e=>eventHTML(e,rows,all)).join('');
}
function renderTrail(){if(globalView){$('allHistory').innerHTML='<div class="panelbar"><h2>'+icon('history')+'全部资产的协作记录</h2><small>'+allEntries.length+' 条</small></div>'+timeline(allEntries,true)}else{$('trailCount').textContent=entries.length+' 条';$('trail').innerHTML=timeline(entries,false)}}
async function history(){const all=globalView,a=selected;const rows=await api('/api/history'+(all?'':'?id='+encodeURIComponent(a?.id||'')));if(all===globalView&&(all||a===selected)){if(all)allEntries=rows;else entries=rows;renderTrail()}}
function switchView(all,wall=false){stopWall();globalView=all;wallView=wall;$('wall').hidden=!wall;$('work').hidden=all||wall;$('wallNav').classList.toggle('active',wall);$('allHistory').hidden=!all;$('workNav').classList.toggle('active',!all&&!wall);$('historyNav').classList.toggle('active',all);$('pageTitle').textContent=all?'协作历史':wall?'素材墙':'素材库';if(all||wall)stop();if(wall){$('wallQuery').value=$('query').value;renderWall()}}
$('workNav').onclick=safe(async()=>{switchView(false);await filtered()});
$('wallNav').onclick=()=>{page=0;switchView(false,true)};
$('historyNav').onclick=safe(async()=>{switchView(true);await history()});
function modal(title,html,label,fn){
  const d=$('modal');$('modalTitle').textContent=title;$('modalBody').innerHTML=html;$('modalSubmit').textContent=label;$('modalSubmit').disabled=false;
  $('modalForm').onsubmit=safe(async e=>{e.preventDefault();$('modalSubmit').disabled=true;try{await fn();d.close()}finally{$('modalSubmit').disabled=false}});
  d.showModal();
}
$('closeModal').onclick=()=>$('modal').close();
async function act(e){
  const btn=e.target.closest('[data-cmd]');if(!btn)return;
  const row=(globalView?allEntries:entries).find(r=>r.id===btn.dataset.event),a=assets.find(a=>a.id===row.asset);
  if(btn.dataset.cmd==='snapshot'){
    modal('反馈截图','<img class="fullSnapshot" alt="反馈截图" src="/api/snapshot?id='+esc(row.id)+'"><p class="helper">'+esc(fmt(row.at))+(row.time==null?'':' · '+seconds(row.time))+'</p>','关闭',async()=>{});return;
  }
  if(!a)throw Error('资产已移出目录');
  switch(btn.dataset.cmd){
    case 'jump':
      if(row.shot){location.href='/screening/?note='+encodeURIComponent(row.id)+'#'+encodeURIComponent(row.shot.clip);return}
      switchView(false);category=a.group;$('query').value='';page=Math.floor(listItems().findIndex(v=>v.id===a.id)/size);filters();await select(a,row);$('stage').scrollIntoView({block:'nearest'});break;
    case 'copy':{
      const task=['资产修改请求',a.name,a.path,'资产 ID  '+a.id,'版本  '+row.revision,'注释 ID  '+row.id,'复现链接  '+location.origin+'/?note='+encodeURIComponent(row.id),'记录时间  '+fmt(row.at),row.time!=null?'预览时间  '+seconds(row.time):'静态素材',...contextFields.map((key,i)=>row.context?.[key]?contextLabels[i]+'  '+row.context[key]:'').filter(Boolean),row.view?'预览视角  '+JSON.stringify(row.view):'',row.snapshot?'反馈截图  '+location.origin+'/api/snapshot?id='+encodeURIComponent(row.id):'',a.target?'对应正式资源  '+a.target:'','修改意见  '+row.text,'处理后请说明实际改动和验收结果。'].join('\n');
      await navigator.clipboard.writeText(task);notify('已复制资产、时间点和修改意见');break}
    case 'result':
      modal('回填 AI 处理结果','<p class="helper">'+esc(row.text)+'</p><label class="smallLabel" for="resultText">处理结果与验收情况</label><textarea maxlength="5000" id="resultText" required></textarea>','保存结果',async()=>{await api('/api/result',{asset:a.id,note:row.id,text:$('resultText').value});await history();notify('处理结果已关联原注释')});break;
    case 'ai':
      modal('交给本机 Codex 评审','<p>将这条注释和资产信息交给已登录的 Codex。图片会随请求发送。建议将写回本条历史，素材修改可另行回填。</p><p class="helper">'+esc(row.text)+'</p>','开始评审',async()=>{pending.add(row.id);renderTrail();void api('/api/review',{asset:a.id,note:row.id}).then(r=>notify(r.kind==='error'?r.text:'AI 评审已写回')).catch(e=>notify(e.message)).finally(()=>{pending.delete(row.id);safe(history)()})});break;
  }
}
$('allHistory').onclick=safe(act);$('trail').onclick=safe(act);
const formats={art:'.jpg,.jpeg,.png,.webp,.glb',motion:'.glb,.mp4,.webm',sound:'.mp3,.wav,.ogg',music:'.mp3,.wav,.ogg'};
$('import').onclick=()=>{
  modal('导入候选稿','<label class="smallLabel" for="targetAsset">对应项目资源</label><select id="targetAsset"><option value="">独立素材</option>'+assets.filter(a=>a.role==='项目资源'&&!a.model).map(a=>'<option value="'+esc(a.id)+'">'+esc(a.name)+'</option>').join('')+'</select><label class="smallLabel" for="origin">来源</label><input id="origin" maxlength="250" required placeholder="作者、生成工具或素材来源"><label class="smallLabel" for="license">授权说明</label><input id="license" maxlength="250" required value="授权待核实"><label class="smallLabel" for="importGroup">资产分类</label><select id="importGroup">'+Object.keys(formats).map(k=>'<option value="'+k+'">'+groups[k][0]+'</option>').join('')+'</select><label class="smallLabel" for="file">选择文件</label><input type="file" id="file" required><p class="helper" id="formatHint"></p>','保存候选稿',async()=>{
    const file=$('file').files[0],group=$('importGroup').value;if(file.size>64*1024*1024)throw Error('文件超过 64 MB');
    const params=new URLSearchParams({group,name:file.name,target:$('targetAsset').value,source:$('origin').value,license:$('license').value});
    const r=await fetch('/api/import?'+params,{method:'POST',headers:{'Content-Type':'application/octet-stream'},body:file}),v=await r.json();if(!r.ok)throw Error(v.error);
    assets=await api('/api/catalog');assetsById.clear();for(const a of assets)assetsById.set(a.id,a);switchView(false);category=group;$('query').value='';page=Math.floor(listItems().findIndex(a=>a.id===v.id)/size);filters();await select(assets.find(a=>a.id===v.id));notify('候选稿已保存');
  });
  const pick=$('importGroup');pick.value=formats[category]?category:'art';
  $('targetAsset').value=selected?.target||(selected?.role==='项目资源'&&!selected.model?selected.id:'');
  const update=()=>{$('file').value='';$('file').accept=formats[pick.value];$('formatHint').textContent=formats[pick.value].replaceAll('.','').replaceAll(',',' / ').toUpperCase()+' · 单个文件最多 64 MB'};
  pick.onchange=update;update();
};
$('pack').onclick=()=>{
  modal('导入素材包','<p class="helper">先在本机读取清单。勾选的 GLB 和内嵌动作只存入候选库，原件和正式模型保持不动。</p><label class="smallLabel" for="packFile">素材包 · 64 MB 以内</label><input id="packFile" required type="file" accept=".zip,.tar,.tar.gz,.tgz,.tar.xz,.7z"><p id="packTip" class="helper">Mac 可读 ZIP、TAR 和 7z。其他系统使用 ZIP。</p><div id="inventory"></div><label for="packSource" class="smallLabel">作者与来源</label><input id="packSource" maxlength="250" required><label for="packLicense" class="smallLabel">授权说明</label><input id="packLicense" maxlength="250" required placeholder="例如：本项目原创">','导入所选',async()=>{
    const selection=Array.from($('inventory').querySelectorAll('input:checked'),x=>x.value);
    if(!selection.length)throw Error('请勾选要保留的模型');
    const params=new URLSearchParams({source:$('packSource').value,license:$('packLicense').value});
    for(const hash of selection)params.append('select',hash);
    const file=$('packFile').files[0];
    const r=await fetch('/api/packs/import?'+params,{method:'POST',headers:{'Content-Type':'application/octet-stream'},body:file}),result=await r.json();
    if(!r.ok)throw Error(result.error);
    assets=await api('/api/catalog');assetsById.clear();for(const entry of assets)assetsById.set(entry.id,entry);
    await openAsset(assetsById.get(result.assets[0]));notify('已登记 '+result.assets.length+' 个候选模型及其动作');
  });
  const field=$('packFile'),inv=$('inventory'),tip=$('packTip'),submit=$('modalSubmit');
  submit.disabled=true;
  inv.onchange=()=>{submit.disabled=!inv.querySelector('input:checked')};
  field.onchange=safe(async()=>{
    inv.replaceChildren();submit.disabled=true;const file=field.files[0];if(!file)return;
    if(file.size>64*1024*1024){tip.textContent='文件超过 64 MB';return}
    tip.textContent='正在读取包内目录…';
    const response=await fetch('/api/packs/scan',{method:'POST',headers:{'Content-Type':'application/octet-stream'},body:file}),info=await response.json();
    if(!field.isConnected||file!==field.files[0])return;
    if(!response.ok){tip.textContent=info.error;return}
    tip.textContent=info.reader+' · '+info.files.length+' 个独立模型';
    for(const part of info.files){
      const card=document.createElement('label'),box=document.createElement('input'),description=document.createElement('span');
      box.type='checkbox';box.value=part.hash;
      const actionNames=part.clips.map(key=>({Idle:'待机',Walk:'行走',Sword:'挥剑',Invoke:'咏唱'})[key]||key);
      description.textContent=part.path+'\n'+part.meshes+' 网格  ·  '+part.skeleton+' 骨骼  ·  '+part.clips.length+' 动作'+(actionNames.length?'\n'+actionNames.join('  /  '):'');
      card.append(box,description);inv.append(card);
    }
  });
};

async function capturePreview(){
  const host=$('surface'), bounds=host.getBoundingClientRect();
  if(!bounds.width||!bounds.height)return null;
  const scale=Math.min(1,640/bounds.width,450/bounds.height),canvas=document.createElement('canvas');
  canvas.width=Math.round(bounds.width*scale);canvas.height=Math.round(bounds.height*scale);
  const c=canvas.getContext('2d');c.scale(scale,scale);c.fillStyle=model?'#476172':'#172630';c.fillRect(0,0,bounds.width,bounds.height);
  const wave=host.querySelector('.soundWave svg');
  let image=model?.capture()||host.querySelector('img,video'),box=image?.getBoundingClientRect();
  if(wave){box=wave.getBoundingClientRect();image=new Image();image.src='data:image/svg+xml;charset=utf-8,'+encodeURIComponent(wave.outerHTML.replace('<svg ','<svg xmlns="http://www.w3.org/2000/svg" '));await image.decode()}
  if(!image||!box)return null;
  const width=image.videoWidth||image.naturalWidth||image.width;
  const height=image.videoHeight||image.naturalHeight||image.height;
  const fit=Math.min(box.width/width,box.height/height);
  c.drawImage(image,box.left-bounds.left+(box.width-width*fit)/2,
    box.top-bounds.top+(box.height-height*fit)/2,width*fit,height*fit);
  return canvas.toDataURL('image/jpeg',.78).split(',')[1];
}
$('note').addEventListener('keydown',e=>{if((e.ctrlKey||e.metaKey)&&e.key==='Enter'){e.preventDefault();$('noteForm').requestSubmit($('noteForm').querySelector('button'))}});
async function load(){assets=await api('/api/catalog');assetsById.clear();for(const a of assets)assetsById.set(a.id,a);if(globalView){filters();await history()}else await filtered()}
$('refresh').onclick=safe(async()=>{await load();notify('资产索引已刷新')});
let wallSession=null;
function updateBatch(){
  for(const id of ['batchPass','batchRedo']) $(id).disabled=!batch.size;
  $('batchPass').textContent='批量通过'+(batch.size?' ('+batch.size+')':'');
}
$('wallGrid').addEventListener('change', e=>{
  if(!e.target.matches('[data-check]'))return;
  const a=assetsById.get(e.target.dataset.check);
  if(e.target.checked)batch.set(a.id,a.revision);else batch.delete(a.id);
  updateBatch();
});
for(const [id,status] of [['batchPass','通过'],['batchRedo','退修']]){
  $(id).onclick=safe(async()=>{
    await api('/api/decision',{items:Object.fromEntries(batch),status});batch.clear();
    await load();notify('批量审稿已保存');
  });
}
function renderWall(){
  updateBatch();
  stopWall();const rows=listItems();page=Math.max(0,Math.min(page,Math.ceil(rows.length/size)-1));
  $('wallCount').textContent=rows.length+' 项';
  $('wallGrid').innerHTML=rows.slice(page*size,(page+1)*size).map(a=>{
    const timed=playable(a)||a.kind==='motion';
    return '<article class="wallCard" data-id="'+esc(a.id)+'"><label class="wallCheck"><input type="checkbox" data-check="'+esc(a.id)+'" '+(batch.has(a.id)?'checked':'')+' aria-label="选择'+esc(a.name)+'">'+esc(a.status)+' · '+esc(a.role)+'</label><div class="wallMedia"  data-open title="打开资产"'+thumbAttr(a)+'>'+thumbnailContent(a)+'</div><button class="wallName" data-open>'+esc(a.name)+icon('right')+'</button><code>'+esc(a.original||a.path.split('/').pop())+'</code>'+(timed?'<div class="wallControls"><button class="wallPlay" aria-label="卡片播放">'+icon('play')+'</button><input type="range" aria-label="卡片时间轴" min="0" max="'+(a.duration||0)+'" step=".001" value="0"><output>'+seconds(a.duration)+'</output></div>':'')+'</article>';
  }).join('')||blank('暂无匹配素材','可导入项目素材或切换分类。','stack');
  watchTiles($('wallGrid'));
  $('wallPages').innerHTML='<button data-step="-1" aria-label="上一页" '+(!page?'disabled':'')+'>'+icon('left')+'</button><span>'+(rows.length?page+1:0)+' / '+Math.ceil(rows.length/size)+'</span><button data-step="1" aria-label="下一页" '+((page+1)*size>=rows.length?'disabled':'')+'>'+icon('right')+'</button>';
}
$('wallPages').onclick=e=>{const b=e.target.closest('[data-step]');if(b){page+=Number(b.dataset.step);renderWall();scrollTo(0,0)}};
$('wallQuery').oninput=()=>{$('query').value=$('wallQuery').value;page=0;renderWall()};
async function wallPlayer(card,a){
  if(wallSession?.card===card)return wallSession.ready;
  stopWall();
  const host=card.querySelector('.wallMedia'),range=card.querySelector('input'),out=card.querySelector('output'),btn=card.querySelector('.wallPlay');
  const local=new AbortController();let video,rig,playing=false,value=+range.value,length=a.duration||0,frame=0,last=0;
  const state={card};wallSession=state;host.removeAttribute('data-thumb');tiles.unobserve(host);
  function paint(){range.max=length;range.value=value;out.textContent=value.toFixed(2)+' / '+seconds(length);btn.innerHTML=icon(playing?'pause':'play')}
  let playToken=0;
  function pause(){++playToken;playing=false;video?.pause();cancelAnimationFrame(frame);paint()}
  function tick(n){if(!playing)return;value=video?video.currentTime:Math.min(length,value+(n-last)/1000);last=n;
    if(value>=length&&autoplayEnabled()&&animated(a))value=0;
    rig?.seek(value);paint();if(value>=length)pause();else frame=requestAnimationFrame(tick)}
  function move(v){value=Math.max(0,Math.min(v,length));if(video)video.currentTime=value;rig?.seek(value);paint()}
  async function start(automatic=false){if(playing)return;const token=++playToken;if(value>=length)move(0);
    if(video){if(a.kind==='video'){video.loop=autoplayEnabled();video.muted=automatic}await video.play()}
    if(local.signal.aborted||token!==playToken)return;playing=true;last=performance.now();paint();frame=requestAnimationFrame(tick)}
  async function toggle(){if(playing)pause();else await start()}
  stopWall=()=>{stopWall=()=>{};wallSession=null;pause();local.abort();rig?.dispose();if(video){video.removeAttribute('src');video.load()}host.innerHTML=thumbnailContent(a);if(thumbAttr(a)){host.dataset.thumb=a.id;watchTiles(card)}};
  state.ready=(async()=>{
    if(playable(a)){
      video=a.kind==='audio'?new Audio():document.createElement('video');
      if(a.kind==='video'){video.playsInline=true;host.replaceChildren(video)}
      await new Promise((resolve,reject)=>{video.onloadedmetadata=resolve;video.onerror=()=>reject(Error('媒体加载失败'));local.signal.addEventListener('abort',()=>reject(new DOMException('Aborted','AbortError')),{once:true});video.src=mediaURL(a.id)});
      length=video.duration;video.onended=()=>{value=length;pause()};
    }else{
      const {modelStage}=await import('./stage.js');if(local.signal.aborted)throw new DOMException('Aborted','AbortError');
      rig=await modelStage(host,a,local.signal,assetsById);
    }
    if(local.signal.aborted)throw new DOMException('Aborted','AbortError');
    move(value);return {toggle,start,pause,move(v){pause();move(v)}};
  })();
  try{return await state.ready}catch(e){if(wallSession===state)stopWall();throw e}
}
$('wallGrid').onclick=safe(async e=>{
  const card=e.target.closest('.wallCard');if(!card)return;
  const a=assetsById.get(card.dataset.id);
  if(e.target.closest('.wallPlay')){const player=await wallPlayer(card,a);await player.toggle()}
  else if(e.target.closest('[data-open]')){switchView(false);await select(a);scrollTo(0,0)}
});
$('wallGrid').oninput=safe(async e=>{if(!e.target.matches('input[type=range]'))return;const value=+e.target.value,card=e.target.closest('.wallCard');const player=await wallPlayer(card,assetsById.get(card.dataset.id));player.move(value)});
let hoverTimer=0;
function hoverPreview(card){
  clearTimeout(hoverTimer);
  if(!card||!wallView||!autoplayEnabled()||wallSession?.card===card)return;
  const a=assetsById.get(card.dataset.id);if(!animated(a))return;
  hoverTimer=setTimeout(safe(async()=>{
    if(!card.isConnected||!wallView||!autoplayEnabled())return;
    const player=await wallPlayer(card,a);
    if(wallSession?.card===card&&wallView&&autoplayEnabled())await player.start(true);
  }),180);
}
$('wallGrid').addEventListener('pointerover',e=>{if(e.pointerType!=='touch')hoverPreview(e.target.closest('.wallCard'))});
$('wallGrid').addEventListener('pointerleave',()=>clearTimeout(hoverTimer));
$('wallGrid').addEventListener('focusin',e=>hoverPreview(e.target.closest('.wallCard')));
window.addEventListener('gm-autoplay',safe(async e=>{
  if(wallView){
    if(!e.detail){clearTimeout(hoverTimer);if(animated(assetsById.get(wallSession?.card.dataset.id)))stopWall()}
    return;
  }
  if(globalView||!animated(selected)||!readyStage)return;
  if(e.detail)await startPlayback(true);else{stop();if(media)media.loop=false}
}));
safe(async()=>{
  buildLabel=(await api('/api/identity')).build;
  const noteId=new URLSearchParams(location.search).get('note');
  if(!noteId){const requested=new URLSearchParams(location.search).get('asset');if(requested){assets=await api('/api/catalog');for(const a of assets)assetsById.set(a.id,a);if(assetsById.has(requested)){await openAsset(assetsById.get(requested));return}}await load();const tab=new URLSearchParams(location.search).get('tab');if(tab==='wall')switchView(false,true);if(tab==='history'){switchView(true);await history()}return}
  assets=await api('/api/catalog');for(const a of assets)assetsById.set(a.id,a);
  const note=await api('/api/note?id='+encodeURIComponent(noteId)).catch(()=>null),a=assetsById.get(note?.asset);
  if(note?.shot){location.replace('/screening/?note='+encodeURIComponent(note.id)+'#'+encodeURIComponent(note.shot.clip));return}
  if(!a){await filtered();notify('此记录或素材不在当前项目中');return}
  category=a.group;page=Math.floor(listItems().indexOf(a)/size);filters();await select(a,note);
})();
