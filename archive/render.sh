set -eu
frames=${FRAMES:-$(mktemp -d)}
mkdir -p site
cp index.html site/
if [ -z "${FRAMES:-}" ]; then
  FRAMES="$frames" blender -b --factory-startup --python-exit-code 1 -P film.py > "$frames/log" || { tail -40 "$frames/log"; exit 1; }
fi
python3 score.py "$frames/music.wav"
test "$(find "$frames" -name '*.png' | wc -l)" -eq 576
ffmpeg -y -v error -framerate 24 -i "$frames/%04d.png" -i "$frames/music.wav" \
  -c:a aac -c:v libx264 -vf "fade=in:st=0:d=0.35,fade=out:st=23.4:d=0.6" -crf 16 -pix_fmt yuv420p -movflags +faststart site/film.mp4
cp "$frames/0548.png" site/poster.png
ffprobe -v error -show_entries stream=codec_name,duration site/film.mp4
