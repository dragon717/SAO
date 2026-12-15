// Run in the staging copy containing src/, public/ and the locked three@0.180.0.
// Invoke the reference project's binders; do not remodel, decimate or weld.
import * as T from 'three'
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js'
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js'
import { readFileSync, writeFileSync } from 'node:fs'
import { Walker } from './src/walk.ts'
import { rig } from './src/metal.ts'
import { bindWings } from './src/wings.ts'
import { unit, joints, mount } from './src/chassis.ts'
const raw=readFileSync('public/hull.glb')
const gltf=await new GLTFLoader().setMeshoptDecoder(MeshoptDecoder).parseAsync(raw.buffer.slice(raw.byteOffset,raw.byteOffset+raw.byteLength),'')
const load=name=>gltf.scenes.find(s=>s.name===name).children[0]
const hull=new T.Group(), walker=new Walker()
const legs=new T.SkinnedMesh(load('Legs').geometry)
const body=new T.SkinnedMesh(load('Detail').geometry)
const far=load('Distant').geometry
for (const m of [body,legs]) {
  m.position.copy(mount(0,0,0))
  m.scale.setScalar(unit*8)
  hull.add(m)
}
const flap=bindWings(body,far,hull)
const motion=rig(legs,hull,walker)
const wheel=hull.children.find(m=>m.isMesh && !m.isSkinnedMesh)
console.log('material',load('Detail').material.roughness,load('Detail').material.metalness)
function output(name,geo,metal=false) {
  const {position:p,normal:n,uv,color,skinIndex,skinWeight}=geo.attributes
  const count=p.count, indices=geo.index?.count??count
  const positions=new Float32Array(count*3), normals=new Float32Array(count*3)
  const channels=new Float32Array(count*(metal?4:2))
  for (let i=0;i<count;++i) {
    const v=new T.Vector3().fromBufferAttribute(p,i)
    if(!metal) v.multiplyScalar(8*unit).add(mount(0,0,0))
    v.toArray(positions,i*3)
    new T.Vector3().fromBufferAttribute(n,i).normalize().toArray(normals,i*3)
    if(metal) channels.set([color.getX(i),color.getY(i),color.getZ(i),1],i*4)
    else channels.set([uv.getX(i),uv.getY(i)],i*2)
  }
  const tris=new Int32Array(indices)
  for(let i=0;i<indices;i+=3)for(let j=0;j<3;++j){
    const src=i+[0,2,1][j] // Godot clockwise front faces
    tris[i+j]=geo.index?geo.index.getX(src):src
  }
  const data=[new Int32Array([count,indices]),positions,normals,channels,tris]
  if(!metal)data.push(new Int32Array(skinIndex.array),skinWeight.array)
  writeFileSync(name+'.bin',Buffer.concat(data.map(a=>Buffer.from(a.buffer))))
  console.log(name,count,indices/3)
}
output('near',body.geometry)
output('far',far)
output('legs',legs.geometry)
output('wheel',wheel.geometry,true)
// Keep the author's exact projected window centres and normals.
const windows=[]
for(const match of readFileSync('src/effects.ts','utf8').matchAll(/place\((-?\d), (-?\d), (\[[\s\S]*?\n  \])\)/g)){
 const points=JSON.parse(match[3].replace(/,\s*\]/g,']'))
 for(const p of points)windows.push([...mount(...p).toArray(),+match[1],+match[2]])
}
if(windows.length!==36)throw Error('Check window anchors: '+windows.length)
writeFileSync('anchors.json',JSON.stringify({windows,joints:joints.map(([a,b,c,h])=>[a.toArray(),b.toArray(),c.toArray(),h*unit-1])}))
