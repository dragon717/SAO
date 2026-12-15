// Adapt the user-supplied 风起，城行 5b24c87 sources to Godot. The originals
// live in 参考. Nothing is written in that directory and no browser is opened.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto')
const {pathToFileURL}=require('node:url')
const {createCanvas,Path2D}=require('@napi-rs/canvas')
const root=path.resolve('参考/howls-moving-castle-5b24c87f77dd37b742ebe461973a603a3bc25540')
const work=process.env.HOME_STAGE
const write=(name,data)=>fs.writeFileSync(path.join(work,name),data)
const hashes={
 'src/castle.js':'09a64c17908a8045cb94b5c1598ddd2355a645f939eb402b8eb0e9e839ff4e67',
 'src/interior.js':'71e03d14b62f3f2607ae5c79e6e3d5278b57bb2dc62811d3ea8313478b7ef038',
 'src/calcifer.js':'a5398427f6f8b3f347aa5e26cd7c0adecce34c799658d08f1b20ebc010760bbd',
 'src/companions.js':'3d873c3b1c5fcfd0d00eabbc457efd931ccf100e52a72a8cf5b691680dbdf7ef',
 'vendor/three.module.js':'ce1fa418de16a19495a9f72495580e3015d7745c296d3ce0485897f902ddedfb'
}
function read(name){
 const data=fs.readFileSync(path.join(root,name))
 if(crypto.createHash('sha256').update(data).digest('hex')!==hashes[name])throw new Error('Unexpected source revision '+name)
 return data.toString('utf8')
}
async function build(){
 for(const key of Object.keys(hashes))read(key)
 globalThis.document={createElement(tag){if(tag!=='canvas')throw new Error(tag);return createCanvas(1,1)}}
 globalThis.Path2D=Path2D
 const T=await import(pathToFileURL(path.join(root,'vendor/three.module.js')))
 // Use the castle builder's own weathered metal/wood sampler for moving fittings.
 const shell=read('src/castle.js')
 const textureModule=shell.split('\n')[0].replace('../vendor/three.module.js',pathToFileURL(path.join(root,'vendor/three.module.js')).href)
   +shell.slice(shell.indexOf('const TAU'),shell.indexOf('const select ='))
   +shell.slice(shell.indexOf('function texture(kind)'),shell.indexOf('function materials()'))+'export {texture}'
 const {texture}=await import('data:text/javascript;base64,'+Buffer.from(textureModule).toString('base64'))
 for(const kind of ['metal','wood'])write(kind+'.png',texture(kind).image.toBuffer('image/png'))
 const {createInterior}=await import(pathToFileURL(path.join(root,'src/interior.js')))
 const src=createInterior()
 const [kitchen,,actor]=src.scene.children
 if(kitchen.children.length!==38 || actor!==src.anchors.calcifer)throw new Error('Wrong interior')
 const body=actor.children[0],volume=body.children[0],face=body.children[1]
 for(const label of ['densityMap','turbulenceMap']){
  const img=volume.material.uniforms[label].value.image
  write(label+'.bin',img.data)
 }
 write('spirit.json',JSON.stringify([volume,face].map(o=>({pos:Array.from(o.geometry.attributes.position.array),indices:Array.from(o.geometry.index.array)}))))
 for(const [name,i] of Object.entries({oak:2,stone:7,plaster:3,ash:14,char:15,end:16}))write(name+'.png',kitchen.children[i].material.map.image.toBuffer('image/png'))
 write('cracks.png',kitchen.children[15].material.emissiveMap.image.toBuffer('image/png'))
 console.log('Extracted the original volume, face geometry and surface maps into',work)
}
build().catch(e=>{console.error(e.message);process.exitCode=1})
