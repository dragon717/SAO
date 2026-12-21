#!/bin/zsh
# Runs only the standalone garment workshop. No signing or device operations.
set -euo pipefail
here="${0:A:h}"
root="${here:h:h:h:h}"
app="$root/Source/Aincrad"
samples="$root/LocalProof/Atelier/Forms/Fitting"
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
headers="$engine/Source/ThirdParty/MaterialX/Deploy/MaterialX-1.39.4/include/MaterialXRender/External/Cgltf"
source="$here/src"
mode="${1:-boards}"
test -f "$root/Aincrad.uproject"
work="${FIT_OUTPUT:-$samples/Run-$(date +%Y%m%d-%H%M%S)-$$}"
work="${work:A}"
mkdir -p "$work"/{build,glb,clips,frames,films,logs,analysis,view/geom,cuts}
cd "$work"
cp "$here"/cuts/*.cut cuts/
cp "$here/Woven.metal" "${here:h}/Proof.metal" view/
cp "$root/Art/People/Motion.bin" clips/Roll.bin
flags=(-std=c++17 -O3 -ffp-contract=off -Wall -Wextra -Wshadow -Werror -I"$app" -I"$app/Animation" -I"$app/Play" -I"${here:h}" -I"$source" -isystem "$headers")
compile(){
    local main=$1
    clang++ "${flags[@]}" -c "$source/$main.cpp" -o "build/$main.o"
    clang++ "build/$main.o" build/Render.o build/Colour.o -Wl,-dead_strip -framework Foundation -framework Metal -framework CoreText -framework CoreGraphics -framework ImageIO -lz -o "build/$main"
}
print "输出目录 $work"
clang++ "${flags[@]}" -fobjc-arc -c "${here:h}/Render.mm" -o build/Render.o
clang++ "${flags[@]}" -fobjc-arc -c "$source/Colour.mm" -o build/Colour.o
if [[ "$mode" == source ]];then
    fb="$engine/Binaries/ThirdParty/FBX/2020.2/Mac"
    clang++ -std=c++17 -O2 -Wno-deprecated-declarations -isystem "$engine/Source/ThirdParty/FBX/2020.2/include" \
        "$source/ReadFbx.cpp" "$fb/libfbxsdk.dylib" -Wl,-rpath,"$fb" -o build/ReadFbx
    original="${FIT_ORIGINALS:-$HOME/Downloads}"
    typeset -a keys=(cast combo guard rise draw sheathe power)
    typeset -a names=('Great Sword Casting' 'Great Sword Slash' 'Great Sword Blocking' 'Great Sword Crouching' 'Withdrawing Sword' 'Sheathing Sword' 'Sword And Shield Slash')
    for ((i=1;i<=7;i++));do
        build/ReadFbx "$original/$names[$i].fbx" "clips/$keys[$i].bin" >"logs/$keys[$i].txt"
        grep -q '^fps=60 ' "logs/$keys[$i].txt"
    done
    compile CompileClips
    build/CompileClips clips/Source.acm "${keys[@]}" |tee analysis/source.txt
    exit
fi
if [[ "$mode" == bodies ]];then
    compile FinishBody
    mkdir -p frozen
    cp "$root/LocalProof/Atelier/Forms/Mia/模型/桐人.glb" frozen/Kirito.glb
    cp "$root/LocalProof/Atelier/Forms/Mia/模型/亚丝娜.glb" frozen/Asuna.glb
    cp frozen/*.glb glb/
    (cd view;for key in Kirito Asuna;do ../build/FinishBody "$key";done)
    python3 "$source/swap_body.py" Kirito Asuna
    exit
fi
cp "${FIT_MODELS:-$samples/glb}"/{Kirito,Asuna}.glb glb/
if [[ "$mode" != models && "$mode" != actions && "$mode" != sheets ]]; then cp "${FIT_BANK:-$samples/clips/Source.acm}" clips/Source.acm; fi
case "$mode" in
  cook)
    compile CookSolved
    (cd view;../build/CookSolved | tee ../analysis/codec.txt) ;;
  models|audit|sheets|actions)
    cp "$samples"/clips/{Kirito,Asuna}-61.acm clips/
    if [[ "$mode" == models ]];then
        compile GarmentModel
        (cd view;../build/GarmentModel ../models)
    elif [[ "$mode" == audit ]];then
        compile CheckPose
        compile SupportProof
        compile CheckBoot
        (cd view;LOCKS=1 ../build/CheckPose {1..61} >../analysis/skeleton.csv
         ../build/SupportProof >../analysis/contact.txt
         ../build/CheckBoot 41 42 48 >../analysis/footwear.txt)
    elif [[ "$mode" == sheets ]];then
        compile AuditSheets
        (cd view;../build/AuditSheets {1..61})
    else
        compile ActionMovie
        (cd view;../build/ActionMovie 2>../logs/actions.log) | ffmpeg -nostdin -y -loglevel error \
          -f rawvideo -pix_fmt rgba -video_size 1920x1080 -framerate 60 -i - -an -c:v libx264 \
          -threads 5 -crf 16 -preset fast -vf scale=out_color_matrix=bt709 -pix_fmt yuv420p \
          -colorspace bt709 -color_trc bt709 -color_primaries bt709 -movflags +faststart films/actions.mp4
        python3 "$here/movies.py" films/actions.mp4 logs/actions.log films/chaptered.mp4
    fi ;;
  cut)
    compile Cutting
    for key in Kirito Asuna;do
        if [[ -n "${2:-}" && "$key" != "$2" ]];then continue;fi
        paper="${3:-$work/cuts/$key-scout.cut}"
        (cd view;../build/Cutting "$paper" "$key" "../frames/$key")
    done ;;
  boards)
    compile Spread
    (cd view
    ../build/Spread 1 16 ../frames/01.png .091
    ../build/Spread 1 163 ../frames/02.png .090
    ../build/Spread 32 16 ../frames/03.png .532
    ../build/Spread 34 52 ../frames/04.png .51) ;;
  cloth)
    compile TestCloth
    (cd view;../build/TestCloth 1 4 5 7 11 13 32 33 34 35 39 51 52 >../analysis/garments.csv) ;;
  film)
    compile WearFilm
    (cd view;../build/WearFilm 2>../logs/film.log) | ffmpeg -nostdin -y -loglevel error \
        -f rawvideo -pix_fmt rgba -video_size 1920x1080 -framerate 60 -i - -an -c:v libx264 \
        -threads 5 -crf 15 -preset fast -vf scale=out_color_matrix=bt709 -pix_fmt yuv420p \
        -colorspace bt709 -color_trc bt709 -color_primaries bt709 -movflags +faststart films/garments.mp4
    grep '^CHAPTER' logs/film.log ;;
  *) print -u2 "usage: zsh run.zsh boards|cut|cloth|film|bodies|source|models|audit|sheets|cook|actions";exit 2 ;;
esac
