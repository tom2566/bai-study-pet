#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p obj
python3 tests/mock_windows.py --capture
g++ -std=c++17 -fshort-wchar -O1 -g -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all tests/gesture_test.cpp -l:libcairo.so.2 -o obj/test-gesture
ASAN_OPTIONS=detect_leaks=0 ./obj/test-gesture
