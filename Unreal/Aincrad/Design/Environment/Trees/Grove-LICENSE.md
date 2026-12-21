# Grove • source and integration

Poly Haven assets are CC0 1.0. See https://polyhaven.com/license and https://creativecommons.org/publicdomain/zero/1.0/ .

- https://polyhaven.com/a/tree_small_02 — Rico Cilliers. Branch, leaf and trunk geometry and diffuse textures, leaves alpha.
- https://polyhaven.com/a/fir_sapling_medium — Rob Tuytel (photography), Rico Cilliers (modeling). First sapling, branches and twigs, diffuse and twig alpha.
- https://polyhaven.com/a/grass_bermuda_01 — Rico Cilliers. Six medium grass meshes with diffuse and alpha.

Downloaded from Poly Haven's official file links for 1k glTF and separate 1k PNG alpha textures. Source binary and texture checksums verified against https://api.polyhaven.com/files/{asset_id}. The 1k glTF descriptions reference shared geometry hosted under the 8k folder. No web previews or third-party models are included.

Grove.bin contains normalized metre-height prototypes. Trees use clustered wood and six depth-fitted foliage surfaces made by rasterizing the real mesh in spatial slices. Distant trees use three crossed projections. Grove.png packs the rendered foliage, bark and grass in a 4096² RGBA atlas with edge color dilation. Use sRGB, two-sided masked material, alpha threshold 0.35, mip alpha coverage preservation. The foliage surfaces use smoothed crown normals for light response. No separate normal map is required. Keep physics and terrain unchanged.

Meadow.cpp NorthFields.Windbreak uses add(mesh,0,p,6.9+10.*noise(j*6+27),noise(114+j*49)*2*pi,true). Bracken retains existing exclusions, trail height, flowers, and noise. Use add(mesh,2,p,size,i*7.18,true) every third eligible clump. Context.cpp retains each exact tree origin, including p-up*1.4, and height. Use species 1 when spruce is true and 0 otherwise, yaw=seed*2.4 and detailed=false in the distance. Keep the old geometry only as fallback on load failure. Do not use vegetation triangles for collision.
