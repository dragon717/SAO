set -eo pipefail
here="${0:A:h}"
root="${here:h:h:h:h}"
cd "${1:?Pass a completed Forms review directory}"
hdr="/Users/Shared/Epic Games/UE_5.9/Engine/Source/ThirdParty/MaterialX/Deploy/MaterialX-1.39.4/include/MaterialXRender/External/Cgltf"
clang++ -std=c++17 -O3 -I"$root/Source/Aincrad" -I"$root/Source/Aincrad/Play" -isystem "$hdr" -I"$here/.." "$here/Act.cpp" neutral/Render.o -Wl,-dead_strip -framework Foundation -framework Metal -framework CoreText -framework CoreGraphics -framework ImageIO -lz -o neutral/readback/Act
cd neutral/readback
./Act "$root/Art/People/Motion.bin" 36 2>frames/act.log|ffmpeg -y -hide_banner -loglevel error -f rawvideo -pixel_format gray -video_size 1280x720 -framerate 20 -i - -c:v libx264 -threads 4 -preset ultrafast -crf 17 -pix_fmt yuv420p -movflags +faststart frames/actions.mp4
