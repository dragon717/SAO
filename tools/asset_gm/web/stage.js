import * as T from './vendor/three.js';

function disposeModel(scene) {
  const resources = new Set();
  scene.traverse(node => {
    if (node.geometry) resources.add(node.geometry);
    for (const material of [].concat(node.material || [])) {
      resources.add(material);
      for (const value of Object.values(material)) if (value?.isTexture) resources.add(value);
    }
    if (node.skeleton) resources.add(node.skeleton);
  });
  resources.forEach(resource => resource.dispose());
}

function studio() {
  const scene = new T.Scene();
  scene.add(new T.HemisphereLight(0xf0f8ff, 0xb2c9ca, 2.3));
  const key = new T.DirectionalLight(0xffebcd, 3.0);
  key.position.set(3, 5, 4);
  scene.add(key);
  return scene;
}

async function load(asset) {
  const key = asset.model || asset.id;
  const gltf = await new T.GLTFLoader().loadAsync('/api/media?id=' + encodeURIComponent(key) + '&v=' + asset.revision);
  // Start the model card and its thumbnail in the same neutral pose. Clip
  // cards keep their own timeline and the GLB retains its rest skeleton.
  if (asset.portrait || key === 'art/characters/field_swordsman.glb') {
    const idle=gltf.animations.find(clip=>clip.name==='Idle');
    if (asset.kind==='model' && idle) {
      const mixer=new T.AnimationMixer(gltf.scene);
      mixer.clipAction(idle).play();
      mixer.setTime(.375);
    }
    gltf.scene.updateMatrixWorld(true);
    const lit=new Set();
    gltf.scene.traverse(node => {
      // The inspection booth has no light probes. Add the warm diffuse
      // return of the skin so the underside of the nose stays readable.
      if (node.material?.name==='Skin'&&!lit.has(node.material)) {
        const mat=node.material;
        lit.add(mat);
        mat.color.multiplyScalar(.76);
        mat.emissive.setRGB(.226,.126,.096);
        mat.roughness=.92;
      }
      if (!node.morphTargetInfluences) return;
      node.morphTargetInfluences.fill(0);
      if (node.isSkinnedMesh) { node.computeBoundingBox(); node.computeBoundingSphere(); }
    });
  }
  return gltf;
}

function frame(camera, scene) {
  const box = new T.Box3().setFromObject(scene);
  const center = box.getCenter(new T.Vector3());
  const extent = box.getSize(new T.Vector3());
  const radius = Math.max(.12, extent.x, extent.y, extent.z);
  camera.near = radius / 180;
  camera.far = radius * 40;
  camera.position.copy(center).add(new T.Vector3(.47, .18, 1.85).multiplyScalar(radius));
  camera.lookAt(center);
  camera.updateProjectionMatrix();
  return {center, radius};
}

export async function modelStage(host, asset, signal) {
  const gltf = await load(asset);
  if (signal.aborted) { disposeModel(gltf.scene); throw new DOMException('Aborted', 'AbortError'); }
  let renderer;
  try { renderer = new T.WebGLRenderer({antialias:true, alpha:true}); }
  catch (error) { disposeModel(gltf.scene); throw error; }
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  const scene = studio();
  scene.add(gltf.scene);
  const camera = new T.PerspectiveCamera(35, 1, .01, 500);
  const {center, radius} = frame(camera, gltf.scene);
  const controls = new T.OrbitControls(camera, renderer.domElement);
  controls.target.copy(center);
  controls.minDistance = radius * .12;
  controls.maxDistance = radius * 12;
  controls.update();
  controls.saveState();
  let mixer, action;
  if (asset.kind === 'motion' && gltf.animations[asset.clip]) {
    mixer = new T.AnimationMixer(gltf.scene);
    action = mixer.clipAction(gltf.animations[asset.clip]);
    action.setLoop(T.LoopOnce, 1);
    action.clampWhenFinished = true;
    action.play();
  }
  host.replaceChildren(renderer.domElement);
  // Both inspection passes draw the skinned GLB, including any active
  // morphs. Never write to an authored material or change the camera.
  let template;
  gltf.scene.traverse(node=>{
    if(node.isMesh && node.material?.isMeshStandardMaterial && !template)template=node.material;
  });
  let clay,wire,surface='material';
  if (template) {
    clay=template.clone();
    for (const key of Object.keys(clay)) if(clay[key]?.isTexture)clay[key]=null;
    clay.color.set(0xcac5bc);
    clay.emissive.set(0);
    clay.metalness=0;
    clay.roughness=.84;
    clay.transparent=false;
    clay.opacity=1;
    clay.alphaTest=0;
    clay.vertexColors=false;
    clay.side=T.DoubleSide;
    clay.polygonOffset=true;
    clay.polygonOffsetFactor=1;
    clay.polygonOffsetUnits=1;
    wire=clay.clone();
    wire.color.set(0x223340);
    wire.polygonOffset=false;
    wire.wireframe=true;
  }
  const paint = () => {
    scene.overrideMaterial=surface==='material'?null:clay;
    renderer.render(scene,camera);
    if (surface==='wire'){
      // Keep the first pass depth buffer so rear triangles stay hidden.
      renderer.autoClear=false;
      scene.overrideMaterial=wire;
      renderer.render(scene,camera);
      renderer.autoClear=true;
    }
  };
  function resize() {
    const width = Math.max(1, host.clientWidth), height = Math.max(1, host.clientHeight);
    renderer.setSize(width, height, false);
    camera.aspect = width / height;
    camera.updateProjectionMatrix();
    paint();
  }
  const observer = new ResizeObserver(resize);
  observer.observe(host);
  controls.addEventListener('change', paint);
  resize();
  let raf, disposed = false;
  function rotate(on) {
    cancelAnimationFrame(raf);
    controls.autoRotate = on;
    let prev = performance.now();
    function tick(now) { controls.update((now - prev) / 1000); prev = now; raf = requestAnimationFrame(tick); }
    if (on) raf = requestAnimationFrame(tick);
  }
  function dispose() {
    if (disposed) return;
    disposed = true;
    cancelAnimationFrame(raf);
    observer.disconnect();
    controls.dispose();
    mixer?.stopAllAction();
    scene.overrideMaterial=null;
    clay?.dispose();
    wire?.dispose();
    disposeModel(gltf.scene);
    renderer.dispose();
    renderer.forceContextLoss();
    renderer.domElement.remove();
  }
  signal.addEventListener('abort', dispose, {once:true});
  return {
    dispose, rotate, reset:() => controls.reset(),
    supportsClay:!!clay,
    inspect(mode) { surface=clay&&['clay','wire'].includes(mode)?mode:'material'; paint(); },
    portrait:(angle) => {
      const offset=camera.position.clone().sub(controls.target).normalize();
      if(angle==='side')offset.set(1,0,0);
      if(angle==='front')offset.set(0,0,1);
      controls.target.set(0,1.605,0);
      camera.position.copy(controls.target).addScaledVector(offset,.9);
      controls.update();
      paint();
    },
    view:() => ({eye:camera.position.toArray(), target:controls.target.toArray(), surface}),
    restore(view) { camera.position.fromArray(view.eye); controls.target.fromArray(view.target); controls.update(); this.inspect(view.surface); },
    seek(time) { if (action) { action.paused = false; mixer.setTime(time); paint(); } },
    capture() { paint(); return renderer.domElement; }
  };
}

const thumbs = new Map();
let thumbnailRenderer, queue = Promise.resolve();
async function renderThumbnail(asset) {
  thumbnailRenderer ||= new T.WebGLRenderer({antialias:true, alpha:true});
  thumbnailRenderer.setSize(180, 135, false);
  const gltf = await load(asset);
  try {
    const scene = studio();
    scene.add(gltf.scene);
    const animation = gltf.animations[asset.clip];
    if (animation) {
      const mixer = new T.AnimationMixer(gltf.scene);
      mixer.clipAction(animation).play();
      mixer.setTime(asset.duration * .4);
    }
    const camera = new T.PerspectiveCamera(35, 4/3, .01, 500);
    frame(camera, gltf.scene);
    thumbnailRenderer.render(scene, camera);
    return thumbnailRenderer.domElement.toDataURL();
  } finally { disposeModel(gltf.scene); }
}
export function thumbnail(asset) {
  const key = asset.id + asset.revision;
  if (!thumbs.has(key)) {
    const task = queue.then(() => renderThumbnail(asset));
    queue = task.catch(() => {});
    thumbs.set(key, task.catch(error => { thumbs.delete(key); throw error; }));
  }
  return thumbs.get(key);
}
