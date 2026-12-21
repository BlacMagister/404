#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
case "$1" in
  render)
    python3 love/assets.py "$tmp"
    g++ -std=c++17 -O3 -ffast-math love/film.cpp -o "$tmp/film"
    start=$((246*$2))
    "$tmp/film" "$tmp" 3840 "$start" "$((start+246))" |
      ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -video_size 3840x2160 -framerate 24 -i - \
        -an -pix_fmt yuv420p -c:v libx264 -preset veryfast -crf 18 -maxrate 28M -bufsize 48M -g 48 "part$2.mp4"
    ;;
  publish)
    mkdir -p site
    python3 love/music.py "$tmp/music.wav"
    for n in {0..7}; do echo "file '$PWD/part$n.mp4'"; done > "$tmp/sequence"
    ffmpeg -v error -y -f concat -safe 0 -i "$tmp/sequence" -i "$tmp/music.wav" -c:v copy -c:a aac -b:a 192k -movflags +faststart site/kedip-4k.mp4
    ffmpeg -v error -y -i site/kedip-4k.mp4 -vf scale=1920:1080:flags=lanczos -c:v libx264 -crf 18 -preset veryfast -maxrate 7M -bufsize 12M -g 48 -c:a copy -movflags +faststart site/kedip.mp4
    for film in site/kedip*.mp4; do
      test "$(ffprobe -v error -select_streams v -show_entries stream=nb_frames -of csv=p=0 "$film")" = 1968
    done
    ffmpeg -v error -y -ss 11 -i site/kedip.mp4 -frames:v 1 -q:v 2 site/kedip.jpg
    cp index.html site/
    ;;
esac
