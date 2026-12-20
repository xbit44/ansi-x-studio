# Building ANSI-X Studio Preview 5.2

Use CMake 3.22 or later and a C++17 compiler. Run the commands from the root of a checkout or a source ZIP extracted into its own folder.

## Application icon

The checked-in artwork is ready to build. To update the X, edit the palette or pixel pattern in `src/icon.py` and run `python src/icon.py` from the repository root. Keep the generated Windows resource `src/ax.ico`, GTK pixel table `src/logo.h` and Unix launcher icon `src/ansi-x.png` together. Include `ansi-x.png` next to `ansi-x` in the Linux and FreeBSD archives.

## Windows

Use a Visual Studio developer PowerShell with the Desktop development with C++ tools, a Windows SDK and CMake. Download and extract the [libwebp 1.6.0 source archive](https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.6.0.tar.gz) beside the checkout. Set `WEBP_SRC` to the extracted folder containing its CMakeLists.txt.

```powershell
$webp = (Resolve-Path ..\libwebp-1.6.0).Path
cmake -S . -B build-x64 -A x64 "-DWEBP_SRC:PATH=$webp"
cmake --build build-x64 --config Release
.\build-x64\Release\ANSI-X.exe
```

For 32-bit Windows, use `-A Win32` and a separate `build-x86` folder. If you distribute the executable, include the MIT license and the [libwebp notices](licenses/libwebp.txt).

To run the conversion checks, put one or more supported pictures in a dedicated input folder. Use a new output folder. The test writes ANSI files and matching cell grids for each image.

```powershell
.\build-x64\Release\checks.exe input-pictures check-output
```

## Linux and FreeBSD

Install a C++17 toolchain, CMake, Ninja, pkg-config or pkgconf, and the development files for GTK 3. Use a graphical session to run Studio. The desktop supplies the image loaders.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/ansi-x examples/nightwave-source.png
```

For the optional GTK checks, compile a separate test executable. Run it from an empty scratch directory because it writes test exports and a PNG there.

```sh
c++ -std=c++17 -O2 -ffp-contract=off -pthread -Itests -DAX_GUI_TEST \
  src/unix.cpp src/engine.cpp $(pkg-config --cflags --libs gtk+-3.0) -o build/check
mkdir build/test-output
(cd build/test-output && ../check --test ../../examples/nightwave-source.png)
```

## Apple Silicon Macs

Preview 5.2 uses the same CMake and GTK 3 path on macOS. Install the Xcode Command Line Tools and native [Homebrew](https://brew.sh/) under `/opt/homebrew` on an Apple Silicon Mac. Run the following from the source root in Terminal.

```sh
brew install gtk+3 cmake ninja pkgconf
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
cp -R docs examples licenses build/
./build/ansi-x build/examples/nightwave-source.png
```

Use a dedicated writable folder for this portable executable. The GUI needs an active desktop session. To reproduce the Mac archive from a clean checkout of this revision on macOS 15, run `bash tools/mac52.sh package` followed by `bash tools/mac52.sh test`. The test uses the public examples and synthesized blink data. It opens the extracted Wiki in your default browser to check the Help menu and keyboard shortcuts. It writes its output under `build/`. The downloadable executable depends on Homebrew GTK 3 and has no Developer ID signature or notarization.

## Offline help

For a local test, copy the complete `docs` and `examples` directories beside the executable. Include `licenses`, the platform README and the license in a portable package. The Wiki works from local files. Python is needed only to refresh or check the index during development.

After changing the HTML guides, run these commands from the checkout with Python 3.9 or later.

```sh
python3 tools/wiki_index.py
python3 tools/wiki_index.py --check
```

On Windows use `py -3` in place of `python3`. Include the resulting `docs/wiki/topics.js` with the guides. Check offline search, the Help menu and contextual help in each extracted package.

## Automated smoke tests

[ANSI-X Studio CI](https://github.com/xbit44/ansi-x-studio/actions/workflows/ci.yml) runs on pull requests and pushes to main. To test a branch manually, open that workflow, choose **Run workflow** and select the branch. The README badge tracks main.

- Windows x86 and x64 build separately, open Nightwave in Studio and run `checks.exe`.
- Linux x64 and FreeBSD amd64 launch Studio and run the GTK controls under Xvfb. FreeBSD runs in a guest VM on a Linux runner.
- macOS arm64 uses the portable copy and GTK tests described above.

Each job checks the offline Wiki, converts Nightwave, tests editing, enhancement and Terminal Preview, and verifies 24 ANSI files against the checked-in examples. The final job compares SHA-256 hashes for 180 ANSI exports, 180 cell grids and 72 image conversions across the five builds. If the comparison fails, look for the differing filenames in the job log. The output lists are available as workflow artifacts for seven days.

CI does not publish releases. Keep the separate in-house tests, including visual checks and testing the final downloads.

## Manual check

Choose **Split** and drag the divider. Crop a region, apply it, undo it and check the preview. Use **Export Both**, then display the two files in a CP437 ANSI viewer with the same number of columns as the artwork.
