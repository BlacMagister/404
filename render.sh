#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
case "$1" in
  render)
    if [[ "$2" == 0 ]]; then
      g++ -std=c++17 -O2 love/motion_test.cpp -o "$tmp/motion-test"
      "$tmp/motion-test"
    fi
    python3 love/assets.py "$tmp"
    g++ -std=c++17 -O3 -ffast-math love/film.cpp -o "$tmp/film"
    start=$((276*$2))
    "$tmp/film" "$tmp" 3840 "$start" "$((start+276))" |
      ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -video_size 3840x2160 -framerate 24 -i - \
        -an -pix_fmt yuv420p -c:v libx264 -preset veryfast -crf 16 -maxrate 36M -bufsize 60M -g 48 "part$2.mp4"
    ;;
  publish)
    mkdir -p site
    python3 love/music.py "$tmp/music.wav"
    for n in {0..7}; do echo "file '$PWD/part$n.mp4'"; done > "$tmp/sequence"
    ffmpeg -v error -y -f concat -safe 0 -i "$tmp/sequence" -i "$tmp/music.wav" -c:v copy -c:a aac -b:a 192k -movflags +faststart site/pita-4k.mp4
    ffmpeg -v error -y -i site/pita-4k.mp4 -vf scale=1920:1080:flags=lanczos -c:v libx264 -crf 16 -preset veryfast -maxrate 7M -bufsize 12M -g 48 -c:a copy -movflags +faststart site/pita.mp4
    for film in site/pita*.mp4; do
      test "$(ffprobe -v error -select_streams v -show_entries stream=nb_frames -of csv=p=0 "$film")" = 2208
    done
    ffmpeg -v error -y -ss 11 -i site/pita.mp4 -frames:v 1 -q:v 2 site/pita.jpg
    cp index.html site/
    ;;
esac
