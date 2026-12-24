#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p obj docs
python3 tests/mock_windows.py --capture
g++ -O2 -fshort-wchar -std=c++17 tests/banner.cpp -l:libcairo.so.2 -o obj/banner
obj/banner
ffmpeg -v error -hide_banner -y -i obj/Bai-Preview.mp4 -filter_complex "[0:v]fps=9,scale=416:520:flags=lanczos,split[a][b];[a]palettegen=max_colors=240:stats_mode=full[p];[b][p]paletteuse=dither=bayer:bayer_scale=3:diff_mode=rectangle" -loop 0 docs/tour.gif
