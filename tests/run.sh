#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p obj
g++ -std=c++17 -O1 -g -ffunction-sections -fdata-sections -fshort-wchar -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all tests/core_test.cpp -Wl,--gc-sections -o obj/test-core
ASAN_OPTIONS=detect_leaks=0 ./obj/test-core
python3 tests/mock_windows.py
g++ -std=c++17 -O1 -g -ffunction-sections -fdata-sections -fshort-wchar -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all tests/flow_test.cpp -Wl,--gc-sections -o obj/test-flow
ASAN_OPTIONS=detect_leaks=0 ./obj/test-flow
