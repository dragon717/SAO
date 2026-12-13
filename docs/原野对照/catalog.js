'use strict';
const imageOf = name => 'fig/'+name+(name.endsWith('.jpg')?'':'.png');
const scenes=[...window.REELS];
const categories = new Map([
 ['actor','角色'],['cloud','云海归一'],['blade','剑招'],['coast','海上列车'],['coat','毛发'],['orbit','环绕对照'],['source','原片分镜']
]);
const archive=[];
for(const [index,take] of window.TAKES.entries()){
 if(take.absent)continue;
 const type='source';
 const file='../../参考/'+encodeURIComponent(take.name);
 const base={fps:take.fps,group:type,file,original:true,links:[['整段原片',file]],quality:take.w+' × '+take.h,poster:'',start:0};
 const whole={...base,cat:'整片',name:take.title,detail:take.name,seconds:take.duration,id:'source'+index};
 archive.push(whole);
 for(const [id,[cat,t0,t1,name,comment]] of take.src.entries()){
  archive.push({...base,cat,name,detail:take.title+'。'+comment,start:t0,seconds:t1-t0,id:'source'+index+'-'+id,loop:true});
 }
}
scenes.push(...archive);
