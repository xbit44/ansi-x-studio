#!/bin/sh
# Linux and FreeBSD, in a fresh checkout on an isolated runner.
set -eu
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
c++ -std=c++17 -O2 -ffp-contract=off -pthread -Isrc -Itests -DAX_GUI_TEST \
    src/unix.cpp src/engine.cpp $(pkg-config --cflags --libs gtk+-3.0) -o build/check
python3 tools/ci/samples.py
export AX_SAMPLES="$PWD/build/samples"
export DISPLAY=:91 GDK_BACKEND=x11 GSETTINGS_BACKEND=memory
Xvfb "$DISPLAY" -screen 0 1920x1080x24 -nolisten tcp &
display_pid=$!
trap 'kill "$display_pid" 2>/dev/null || true' EXIT
sleep 2
kill -0 "$display_pid"
cd build/checks
../ansi-x ../../examples/nightwave-source.png &
pid=$!
sleep 5
kill -0 "$pid"
kill "$pid"
wait "$pid" || :
../check --test ../../examples/nightwave-source.png
test -s preview.png
