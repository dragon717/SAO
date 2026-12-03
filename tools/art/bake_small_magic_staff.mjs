// Run with a v2.2.1 Small Magic checkout containing its npm dependencies.
// Use the author's generator, retaining its wood grain coordinates in the two glTF UV channels.
import { writeFile } from 'node:fs/promises';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const source = pathToFileURL(resolve(process.argv[2]) + '/');
const load = (path) => import(new URL(path, source));
const { createHeld } = await load('src/staff.js');
const { createAir } = await load('src/air.js');
const THREE = await load('node_modules/three/build/three.module.js');
const { GLTFExporter } = await load('node_modules/three/examples/jsm/exporters/GLTFExporter.js');
const { mergeVertices } = await load('node_modules/three/examples/jsm/utils/BufferGeometryUtils.js');

class BinaryReader {
  async readAsArrayBuffer(blob) {
    this.result = await blob.arrayBuffer();
    this.onloadend?.();
  }
}
globalThis.FileReader = BinaryReader;
const { group } = createHeld({ air: createAir(), atlas: null });
group.name = 'Staff';
const names = ['Wood', 'Runes', 'Chip0', 'Chip1', 'Chip2', 'Charm', 'Heart', 'Halo'];
for (const [i, child] of group.children.entries()) child.name = names[i] ?? 'Mote' + (i - 8);
group.getObjectByName('Charm').children.forEach((node, i) => { node.name = i ? 'Pendant' : 'Thread'; });
const surfaces = new Map();
group.traverse(node => {
  if (!node.isMesh) return;
  const geometry = node.geometry;
  const { tint, coil, kind } = geometry.attributes;
  if (tint) {
    geometry.setAttribute('color', tint);
    const uv = [], uv1 = [];
    for (let i = 0; i < coil.count; i++) {
      uv.push(coil.getX(i), coil.getY(i));
      uv1.push(coil.getZ(i), kind.getX(i));
    }
    geometry.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2));
    geometry.setAttribute('uv1', new THREE.Float32BufferAttribute(uv1, 2));
    for (const attribute of ['tint','coil','kind']) geometry.deleteAttribute(attribute);
  }
  node.geometry = mergeVertices(geometry, 0.000001);
  const role = tint ? 'Wood' : node.name === 'Runes' ? 'Runes' : node.name === 'Halo' || node.name.startsWith('Mote') ? 'Glow' : 'Crystal';
  if (!surfaces.has(role)) {
    const material = new THREE.MeshStandardMaterial({vertexColors: !!tint, color: role === 'Crystal' ? 0x67dbff : 0xffffff});
    material.name = role;
    surfaces.set(role, material);
  }
  node.material = surfaces.get(role);
});
const binary = await new GLTFExporter().parseAsync(group, {binary: true});
await writeFile(new URL('../../art/effects/small_magic/staff.glb', import.meta.url), new Uint8Array(binary));
