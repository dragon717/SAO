#!/bin/zsh
# Combine the existing project score and air bed with the two die contacts
# in the 8 x 2.8 s market reel. No audio is taken from a reference clip.
set -euo pipefail
cd "${0:A:h:h}"
file="${1:-LocalProof/Reel/neighbors.mp4}"
dest="${2:-LocalProof/Reel/neighbors-score.mp4}"
frames="$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$file")"
[[ "$frames" == 672 ]] || { print -u2 "需要每人 84 帧的居民镜头"; exit 2; }
ffmpeg -nostdin -v error -y -i "$file" -i Art/Score/clock-music.wav -i Art/Score/clock-air.wav -i Art/Audio/edge.wav \
    -filter_complex '[1:a]atrim=duration=22.4,volume=1.37,afade=in:st=0:d=0.55,afade=out:st=20.85:d=1.54[m];
        [2:a]atrim=duration=22.4,volume=0.62,afade=in:st=0:d=0.25,afade=out:st=21.56:d=0.8[air];
        [3:a]asplit=2[h0][h1];
        [h0]adelay=12255:all=1,volume=0.25[die0];
        [h1]adelay=13728:all=1,volume=0.20[die1];
        [m][air][die0][die1]amix=inputs=4:normalize=0:duration=first,alimiter=limit=0.88:latency=true[stereo]' \
    -map 0:v -map '[stereo]' -c:v copy -c:a aac -b:a 192k -t 22.4 -movflags faststart "$dest"
ffprobe -v error -show_entries stream=codec_name,duration,nb_frames,r_frame_rate,width,height -of csv=p=0 "$dest"
