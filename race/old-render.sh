set -euo pipefail
temp=$(mktemp -d)
mkdir -p site
g++ -O3 -std=c++17 race/race.cpp -l:libcairo.so.2 -o "$temp/race"
python3 race/music.py "$temp/score.wav"
"$temp/race" 0 3600 | ffmpeg -y -loglevel error -f rawvideo -pixel_format bgr0 -video_size 1280x720 -framerate 24 -i - \
    -i "$temp/score.wav" -c:a aac -b:a 192k -c:v libx264 -preset veryfast -crf 17 -pix_fmt yuv420p -movflags +faststart site/nadi.mp4
test "$(ffprobe -v error -select_streams v -show_entries stream=nb_frames -of csv=p=0 site/nadi.mp4)" = 3600
ffmpeg -y -loglevel error -ss 2 -i site/nadi.mp4 -frames:v 1 site/nadi.jpg
cp index.html site/
