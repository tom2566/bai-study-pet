#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p obj docs
python3 tests/mock_windows.py --capture
g++ -O2 -fshort-wchar -std=c++17 tests/banner.cpp -l:libcairo.so.2 -o obj/banner
obj/banner
ffmpeg -v error -hide_banner -y -i obj/Bai-Preview.mp4 -filter_complex "[0:v]fps=9,scale=416:520:flags=lanczos,split[a][b];[a]palettegen=max_colors=240:stats_mode=full[p];[b][p]paletteuse=dither=bayer:bayer_scale=3:diff_mode=rectangle" -loop 0 docs/tour.gif
g++ -O2 -fshort-wchar -std=c++17 tests/loops.cpp -l:libcairo.so.2 -o obj/loops
for style in wink wings; do
 args=()
 if [ "$style" = wings ]; then args+=(fly); fi
 obj/loops "${args[@]}" | ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 320x320 -framerate 20 -i - -vcodec libwebp_anim -quality 84 -loop 0 "docs/p5-$style.webp"
done
g++ -O2 -fshort-wchar -std=c++17 tests/tactile.cpp -l:libcairo.so.2 -o obj/touch
obj/touch 768 clean
ffmpeg -v error -y -i obj/tap-768-017.png -i obj/tap-768-224.png -i obj/tap-768-329.png -filter_complex "[0:v]crop=472:386:218:386[a];[1:v]crop=472:386:218:386[b];[2:v]crop=472:386:218:386[c];[a][b][c]hstack=inputs=3" -frames:v 1 -vcodec libwebp -quality 94 docs/p6-faces.webp
g++ -O2 -fshort-wchar -std=c++17 tests/cover.cpp -l:libcairo.so.2 -o obj/cover
obj/cover | ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 1120x524 -framerate 24 -i - -c:v libwebp_anim -quality 84 -loop 0 docs/p11.webp
