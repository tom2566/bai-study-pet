#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p obj
python3 tests/mock_windows.py --capture
fps=${BAI_PREVIEW_FPS:-30}
[[ "$fps" == 30 || "$fps" == 60 ]] || exit 2
g++ -DBAI_PREVIEW_FPS="$fps" -O2 -fshort-wchar -std=c++17 tests/preview.cpp -l:libcairo.so.2 -o obj/preview
if [ "$#" -gt 0 ]; then exec obj/preview "$@"; fi
obj/preview 160
obj/preview 386
obj/preview 579
obj/preview 960
obj/preview | ffmpeg -y -hide_banner -loglevel error -f rawvideo -pix_fmt bgra -s 960x1200 -framerate "$fps" -i - -c:v libx264 -threads 5 -preset fast -crf 17 -pix_fmt yuv420p -movflags +faststart obj/Bai-Preview.mp4
