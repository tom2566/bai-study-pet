#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p obj
python3 tests/mock_windows.py --capture
g++ -O2 -std=c++17 -fshort-wchar tests/short.cpp -l:libcairo.so.2 -o obj/short
obj/short | ffmpeg -hide_banner -v error -y -f rawvideo -pix_fmt bgra -s 960x1200 -framerate 60 -i - -c:v libx264 -threads 4 -preset fast -crf 16 -pix_fmt yuv420p -movflags +faststart obj/Short.mp4
