const key='sao.gm.animationAutoplay';
function read(){try{return localStorage.getItem(key)==='on'}catch{return false}}
let enabled=read();
export const autoplayEnabled=()=>enabled;
const dialog=document.createElement('dialog');
dialog.id='webSettings';
dialog.setAttribute('aria-labelledby','settingsTitle');
dialog.innerHTML='<div class="panelbar"><h2 id="settingsTitle">网页设置</h2><button type="button" class="iconBtn" aria-label="关闭网页设置">×</button></div><div class="inner"><label class="preference"><span><strong>动画自动播放</strong><small>选中动作或视频后循环预览。素材墙可移入卡片预览。</small></span><input type="checkbox" role="switch" aria-label="动画自动播放"><i aria-hidden="true"></i></label></div>';
document.body.append(dialog);
const checkbox=dialog.querySelector('input');
function update(value){
  enabled=value;checkbox.checked=value;
  window.dispatchEvent(new CustomEvent('gm-autoplay',{detail:value}));
}
document.getElementById('settingsButton').onclick=()=>{checkbox.checked=enabled;dialog.showModal()};
dialog.querySelector('button').onclick=()=>dialog.close();
checkbox.onchange=()=>{
  try{localStorage.setItem(key,checkbox.checked?'on':'off')}catch{}
  update(checkbox.checked);
};
window.addEventListener('storage',e=>{if(e.key===key||e.key===null)update(read())});
