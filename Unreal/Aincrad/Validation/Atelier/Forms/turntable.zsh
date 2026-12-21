set -euo pipefail
cd neutral/readback
frames="${1:-300}"
ss="${2:-2}"
./Show - "$frames" "$ss" 2>frames/turntable.log | ffmpeg -nostdin -hide_banner -loglevel error -y -f rawvideo -pix_fmt gray -s 1920x1080 -framerate 30 -i pipe:0 -an -c:v libx264 -threads 4 -preset fast -crf 16 -pix_fmt yuv420p -movflags +faststart -color_range tv -color_primaries bt709 -color_trc bt709 -colorspace bt709 frames/turntable.mp4
ffprobe -v error -select_streams v:0 -show_entries stream=width,height,nb_frames,duration,r_frame_rate -of default=nw=1 frames/turntable.mp4
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of default=nw=1:nk=1 frames/turntable.mp4)" = "$((frames*2))"
