set -eu
frames=$(mktemp -d)
mkdir -p site
cp index.html site/
FRAMES="$frames" blender -b --factory-startup --python-exit-code 1 -P film.py > "$frames/log" || { tail -40 "$frames/log"; exit 1; }
ffmpeg -y -v error -framerate 24 -i "$frames/%04d.png" -f lavfi \
  -i 'aevalsrc=0.12*sin(2*PI*110*t)+0.08*sin(2*PI*165*t)+0.04*sin(2*PI*222*t):d=6' \
  -af 'afade=in:d=1,afade=out:st=4:d=2' -c:a aac -c:v libx264 -crf 18 \
  -pix_fmt yuv420p -movflags +faststart site/film.mp4
cp "$frames/0072.png" site/poster.png
ffprobe -v error -show_entries stream=codec_name,duration site/film.mp4
