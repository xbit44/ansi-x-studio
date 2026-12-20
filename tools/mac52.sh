#!/bin/bash
# Run from the root of the Preview 5.2 source tree with a fresh build folder.
set -euo pipefail
export MACOSX_DEPLOYMENT_TARGET=15.0
archive=ANSI-X-Studio-Preview5.2-macOS-arm64.tar.gz
root=$PWD
unpacked="$root/build/Extracted Studio"
case "$1" in
package)
    test "$(uname -s)" = Darwin
    test "$(uname -m)" = arm64
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
    cmake --build build >build/build.log 2>&1 || { tail -100 build/build.log; exit 1; }
    python3 tools/wiki_index.py --check
    mkdir build/dist "$unpacked"
    cp -R docs examples licenses LICENSE.txt src/ansi-x.png build/dist/
    install -m 755 build/ansi-x build/dist/
    codesign --verify --verbose build/dist/ansi-x
    test "$(lipo -archs build/dist/ansi-x)" = arm64
    otool -L build/dist/ansi-x | tee build/libraries.log
    if grep -E '/Cellar/|/Users/|/opt/homebrew/opt/[^ /]+/[0-9]+\.' build/libraries.log; then
        echo "Review nonportable library references"
        exit 1
    fi
    python3 - <<'PY'
from pathlib import Path
stage = Path('build/dist')
readme = Path('README-Unix.txt').read_text().replace('@PLATFORM@', 'macOS arm64')
readme = readme.replace('@RUNTIME@', Path('tools/mac52.txt').read_text().strip())
(stage/'README.txt').write_text(readme)
lines = Path('FILE_ID.DIZ').read_text('ascii').splitlines()
lines[0] = 'ANSI-X Studio Preview 5.2 macOS arm64'
lines[1] = 'Apple Silicon. Requires Homebrew GTK 3.'
assert len(lines) <= 10 and all(0 < len(line) <= 45 for line in lines)
(stage/'FILE_ID.DIZ').write_text('\n'.join(lines)+'\n', encoding='ascii')
PY
    (cd build/dist && COPYFILE_DISABLE=1 tar -czf "../$archive" FILE_ID.DIZ ansi-x ansi-x.png README.txt LICENSE.txt docs examples licenses)
    tar -xzf "build/$archive" -C "$unpacked"
    diff -qr build/dist "$unpacked"
    test -x "$unpacked/ansi-x"
    shasum -a 256 "build/$archive"
    ;;
test)
    test -x "$unpacked/ansi-x"
    codesign --verify --verbose "$unpacked/ansi-x"
    mkdir build/checks build/samples
    diff -qr docs "$unpacked/docs"
    diff -qr examples "$unpacked/examples"
    diff -qr licenses "$unpacked/licenses"
    cp "$unpacked"/examples/*.ans build/samples/
    # Generate the two optional test inputs without distributing private BBS screens.
    python3 - <<'PY'
from pathlib import Path
samples = Path('build/samples')
rows = [b'.'] * 22
rows[0] = b'\x1b[5m' + b'A'*60 + b'\x1b[0m'
rows[1] = b'\x1b[5m' + b'B'*55 + b'\x1b[0m'
rows[18] = b'     \x1b[5m\xfa\x1b[0m\xfe'
(samples/'welcome.ans').write_bytes(b'\r\n'.join(rows))
(samples/'MAIN999.CLR.ans').write_bytes((samples/'switchboard.ans').read_bytes())
PY
    cd "$unpacked"
    ./ansi-x examples/nightwave-source.png >../launch.log 2>&1 &
    pid=$!
    trap 'kill "$pid" 2>/dev/null || :' EXIT
    sleep 6
    kill -0 "$pid" || { cat ../launch.log; exit 1; }
    kill "$pid"
    wait "$pid" || :
    trap - EXIT
    cat ../launch.log
    cd "$root"
    c++ -std=c++17 -O2 -ffp-contract=off -pthread -Itests -DAX_GUI_TEST \
        src/unix.cpp src/engine.cpp $(pkg-config --cflags --libs gtk+-3.0) \
        -o build/check >build/compile-tests.log 2>&1 || { tail -100 build/compile-tests.log; exit 1; }
    cd build/checks
    AX_TEST_HELP="$unpacked" AX_SAMPLES="$root/build/samples" ../check --test "$unpacked/examples/nightwave-source.png" 2>&1 | tee ../gui.log
    swift - "$unpacked/docs/wiki/index.html" <<'SWIFT'
import AppKit
let page = URL(fileURLWithPath: CommandLine.arguments[1])
guard let handler = NSWorkspace.shared.urlForApplication(toOpen: page),
      let id = Bundle(url: handler)?.bundleIdentifier else { fatalError("No HTML handler") }
for _ in 0..<20 {
    if !NSRunningApplication.runningApplications(withBundleIdentifier: id).isEmpty {
        print("PASS default HTML handler running", id)
        exit(0)
    }
    Thread.sleep(forTimeInterval: 0.5)
}
fatalError("Browser did not start")
SWIFT
    test -s preview.png
    test "$(find gallery -name '*.ans' | wc -l)" -eq 180
    test "$(find examples -name '*.ans' | wc -l)" -eq 24
    for f in examples/*.ans; do cmp "$f" "$unpacked/$f"; done
    ;;
*) exit 2 ;;
esac
