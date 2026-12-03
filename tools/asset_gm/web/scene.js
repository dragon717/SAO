import './settings.js';
const $=id=>document.getElementById(id);
const groups = {house:['木构建筑','#e2b776'], stone:['石构建筑','#89cdd7']};
const NS='http://www.w3.org/2000/svg';
let instances={},selected='',drag=null,busy=false;
const drafts=new Map();
const xyz=id=>drafts.get(id)||instances[id].position;
function svg(name,attrs){
  const element=document.createElementNS(NS,name);
  for(const [key,value] of Object.entries(attrs))element.setAttribute(key,value);
  return element;
}
function mark(id){
  const p=xyz(id),a=instances[id],g=svg('g',{class:'pin'+(id===selected?' on':''),transform:'translate('+((p[0]+20)*20)+' '+((p[2]+28)*20)+')','data-id':id});
  g.style.setProperty('--group',groups[a.kind][1]);
  const title=svg('title',{});title.textContent=a.name;g.append(title);
  g.append(svg('circle',{class:'hit',r:24}),svg('circle',{class:'halo',r:20}),
           svg('rect',{class:'body',x:-9,y:-9,width:18,height:18,rx:a.kind==='house'?1:6}));
  const label=svg('text',{x:16,y:-12});label.textContent=a.name;g.append(label);
  return g;
}
function pins(){const ids=Object.keys(instances).filter(id=>id!==selected);if(selected)ids.push(selected);$('pins').replaceChildren(...ids.map(mark))}
function controls(){
  const points=Object.keys(instances).map(id=>xyz(id));
  const xs=points.map(p=>(p[0]+20)*20), zs=points.map(p=>(p[2]+28)*20);
  const left=Math.min(0,...xs.map(v=>v-45)), top=Math.min(0,...zs.map(v=>v-45));
  const width=Math.max(900,...xs.map(v=>v+45))-left, height=Math.max(700,...zs.map(v=>v+45))-top;
  $('plan').setAttribute('viewBox',[left,top,width,height].join(' '));
  $('amount').textContent=Object.keys(instances).length+' 个';
  const list=$('instances');list.replaceChildren();
  for(const [kind,[label,color]] of Object.entries(groups)){
    const h=document.createElement('h3');h.className='instanceGroup';h.textContent=label;list.append(h);
    for(const [id,a] of Object.entries(instances).filter(([,a])=>a.kind===kind)){
      const b=document.createElement('button');b.className='instanceBtn'+(drafts.has(id)?' dirty':'');b.dataset.id=id;
      b.setAttribute('aria-pressed',String(id===selected));b.style.setProperty('--group',color);
      b.append(document.createElement('i'),document.createTextNode(a.name));list.append(b);
    }
  }
  $('name').textContent=instances[selected].name;$('instanceId').textContent=selected;
  $('coordinates').replaceChildren(...['左右 X','高低 Y','前后 Z'].map((label,i)=>{
    const wrap=document.createElement('label'),input=document.createElement('input');wrap.append(label,input);
    input.type='number';input.step='.05';input.min='-10000';input.max='10000';input.value=xyz(selected)[i];input.dataset.i=i;return wrap;
  }));
  buttons();pins();
}
function buttons(){
  $('save').disabled=!drafts.size||busy;$('undo').disabled=!drafts.size||busy;
  $('status').textContent=busy?'正在保存…':drafts.size?drafts.size+' 个实例有未保存的修改':'所有位置已保存';
}
function change(p){
  if(p.every((v,i)=>v===instances[selected].position[i]))drafts.delete(selected);else drafts.set(selected,p);
  $('instances').querySelector('[data-id="'+selected+'"]').classList.toggle('dirty',drafts.has(selected));
  buttons();pins();
}
$('instances').onclick=e=>{const b=e.target.closest('[data-id]');if(!busy&&b){selected=b.dataset.id;controls()}};
$('coordinates').onchange=()=>controls();
$('coordinates').oninput=e=>{if(busy||e.target.type!=='number'||!Number.isFinite(e.target.valueAsNumber)||Math.abs(e.target.valueAsNumber)>10000)return;
  const p=xyz(selected).slice();p[Number(e.target.dataset.i)]=e.target.valueAsNumber;change(p)};
function world(e){
  const pt=new DOMPoint(e.clientX,e.clientY).matrixTransform($('plan').getScreenCTM().inverse());
  return [pt.x/20-20,pt.y/20-28];
}
$('plan').onpointerdown=e=>{
  const pin=e.target.closest('[data-id]');if(!pin||busy||e.button!==0)return;
  selected=pin.dataset.id;drag={pointer:e.pointerId,start:world(e),point:xyz(selected).slice()};$('plan').setPointerCapture(e.pointerId);controls();e.preventDefault();
};
$('plan').onpointermove=e=>{
  if(!drag||drag.pointer!==e.pointerId)return;const at=world(e),p=drag.point.slice();
  p[0]=Math.round((p[0]+at[0]-drag.start[0])*100)/100;p[2]=Math.round((p[2]+at[1]-drag.start[1])*100)/100;
  change(p);$('coordinates').querySelectorAll('input').forEach((v,i)=>v.value=p[i]);
};
$('plan').onlostpointercapture=()=>{drag=null};
$('plan').onpointerup=e=>{if($('plan').hasPointerCapture(e.pointerId))$('plan').releasePointerCapture(e.pointerId)};
$('undo').onclick=()=>{drafts.clear();controls()};
$('save').onclick=async()=>{
  if(busy||!drafts.size)return;
  busy=true;buttons();const changes={};
  for(const [id,position] of drafts)changes[id]={previous:instances[id].position,position};
  try{
    const r=await fetch('/api/scene',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({changes})});
    const data=await r.json();if(!r.ok)throw Error(data.error);
    instances=data;drafts.clear();busy=false;controls();
  }catch(err){busy=false;buttons();$('status').textContent=err.message}
};
window.addEventListener('beforeunload',e=>{if(drafts.size){e.preventDefault();e.returnValue=''}});
// Project world coordinates onto the same scale as the draggable building pins.
const terrain = $('terrain');
function trace(points, color, width) {
  terrain.append(svg('polyline', {points:points.map(([x,z]) => ((x+20)*20)+','+((z+28)*20)).join(' '),
    fill:'none', stroke:color, 'stroke-width':width, 'stroke-linecap':'round'}));
}
const river = [], pathNorth = [], pathEast = [];
for (let z=-28; z<=7; z+=.25) {
  river.push([13+2.8*Math.sin(z*.13),z]);
  pathNorth.push([1.8*Math.sin(z*.14),z]);
}
for (let x=-20; x<=25; x+=.25) pathEast.push([x,-4-1.35*Math.sin(x*.26)]);
trace(pathNorth,'#45534d',25);trace(pathEast,'#45534d',25);trace(river,'#375e71',75);
const bridgeZ=-4.8, bridgeX=13+2.8*Math.sin(bridgeZ*.13);
trace([[bridgeX-3.6,bridgeZ],[bridgeX+3.6,bridgeZ]],'#9c8d75',32);
try{const r=await fetch('/api/scene');instances=await r.json();if(!r.ok)throw Error(instances.error);
  selected=Object.keys(instances)[0];controls();
}catch(err){$('status').textContent=err.message}
