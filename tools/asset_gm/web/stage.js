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
  // The SAO rig stores all facial expressions enabled in its source GLB.
  // Frame the neutral face used for inspecting the body and its bone animations.
  if (key === 'art/characters/field_swordsman.glb') {
    gltf.scene.updateMatrixWorld(true);
    gltf.scene.traverse(node => {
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
  const paint = () => renderer.render(scene, camera);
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
    disposeModel(gltf.scene);
    renderer.dispose();
    renderer.forceContextLoss();
    renderer.domElement.remove();
  }
  signal.addEventListener('abort', dispose, {once:true});
  return {
    dispose, rotate, reset:() => controls.reset(),
    view:() => ({eye:camera.position.toArray(), target:controls.target.toArray()}),
    restore(view) { camera.position.fromArray(view.eye); controls.target.fromArray(view.target); controls.update(); paint(); },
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
