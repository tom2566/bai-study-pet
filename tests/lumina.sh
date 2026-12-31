#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p obj
python3 tests/mock_windows.py --capture
g++ -O2 -g -fshort-wchar -std=c++17 -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all tests/lumina.cpp -l:libcairo.so.2 -o obj/lumina
ASAN_OPTIONS=detect_leaks=0 obj/lumina
