#!/bin/zsh
set -euo pipefail
here="${0:A:h}"
root="${here:h:h:h:h}"
src="$root/Source/Aincrad"
batch="$root/LocalProof/Atelier/Field-$(date +%Y%m%d-%H%M%S)-$$"
mkdir -p "$batch"
cd "$batch"
cp "$here/Woven.metal" .
flags=(-std=c++17 -O3 -ffp-contract=off -Wall -Wextra -Werror -DAINCRAD_VISIONOS=1
    -I"$src" -I"$src/Play" -I"${here:h}" -I"$here/src")
clang++ "${flags[@]}" -fobjc-arc -c "$here/src/Colour.mm" -o Colour.o
clang++ "${flags[@]}" -c "$src/Spatial/Space.cpp" -o Space.o
clang++ "${flags[@]}" -c "$src/Play/Draw.cpp" -o Draw.o
for tool in TravelerProof EyesProof ArmoryProof HandProof ResidentsProof GazeFilm;do
    clang++ "${flags[@]}" "$here/src/$tool.cpp" Colour.o Draw.o Space.o -Wl,-dead_strip \
        -framework Foundation -framework Metal -framework CoreText -framework CoreGraphics -framework ImageIO -o "$tool"
    if [[ "$tool" != GazeFilm ]];then "./$tool" "$root/Art/People" "$tool";fi
done
print "Proof $batch"
[[ "${1:-}" == film ]] || exit 0
encode_film(){
    ffmpeg -v error -f rawvideo -pix_fmt rgba -s "$1" -r 60 -i pipe:0 -an -c:v libx264 -threads 5 \
        -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart "$2"
}
./GazeFilm "$root/Art/People" | encode_film 1728x960 eyes.mp4
./ArmoryProof "$root/Art/People" film | encode_film 1728x972 gear.mp4
cd "$root"
ffmpeg -v error -y -i "$batch/gear.mp4" -ss 2 -i Art/Score/clock-air.wav -i Art/Audio/grip.wav -i Art/Audio/swipe_light.wav -i Art/Audio/ice.wav -i Art/Audio/edge.wav -i Art/Audio/ignition.wav -i Art/Audio/charge.wav -i Art/Audio/arc.wav -filter_complex '[1:a]atrim=duration=15.5,afade=in:st=0:d=0.46,afade=out:st=14.75:d=0.74,volume=0.24[bed];[2:a]adelay=130:all=1,volume=0.26[g];[3:a]asplit=2[a0][a1];[a0]adelay=2900:all=1,volume=.32[sw1];[a1]adelay=9950:all=1,volume=.28[sw2];[4:a]adelay=3550:all=1,volume=.18[ice];[5:a]adelay=7040:all=1,volume=.26[edge];[6:a]adelay=10510:all=1,volume=.10[mag];[7:a]adelay=12550:all=1,volume=.37[charge];[8:a]adelay=14800:all=1,volume=.24[out];[bed][g][sw1][sw2][ice][edge][mag][charge][out]amix=inputs=9:normalize=0:duration=first,alimiter=level_in=1.4:limit=.88:latency=true,afade=out:st=15.28:d=0.21[a]' -map 0:v -map '[a]' -c:v copy -c:a aac -b:a 192k -t 15.5 -movflags faststart "$batch/armory-sound.mp4"
ffprobe -v error -show_entries stream=codec_name,duration,nb_frames,r_frame_rate,width,height -of csv=p=0 "$batch/armory-sound.mp4"
