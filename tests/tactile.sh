#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p obj
python3 tests/mock_windows.py --capture
g++ -O2 -fshort-wchar -std=c++17 tests/tactile.cpp -l:libcairo.so.2 -o obj/touch
if [ "$#" -gt 0 ]; then exec obj/touch "$@"; fi
for h in 160 386 579 960; do obj/touch "$h"; done
obj/touch | ffmpeg -y -v error -f rawvideo -pix_fmt bgra -s 960x1200 -framerate 60 -i - -c:v libx264 -threads 5 -preset veryfast -crf 15 -pix_fmt yuv420p -movflags +faststart obj/Bai-Touch.mp4
