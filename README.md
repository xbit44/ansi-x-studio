# ANSI-X Studio

[![ANSI-X Studio CI](https://github.com/xbit44/ansi-x-studio/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/xbit44/ansi-x-studio/actions/workflows/ci.yml)

## New in v1.0 — 24-Bit TrueColor ANSI

Convert, edit and export 24-Bit ANSI. Press **Ctrl+D** to compare ANSI-16, ANSI-256 and 24-Bit side by side. **Export All** (Ctrl+Shift+E) saves all three with one name.

**New SyncTERM `t` code support** lets you mix classic ANSI text with 24-Bit artwork in one file. Press **Ctrl+Shift+S**, check **SyncTERM mixed 24-Bit colors** and click **Apply**. The option starts off. Studio recognizes both 24-Bit formats when opening static artwork. Thanks to Digital Man for suggesting this feature.

Turn a picture into a BBS welcome screen, touch up a classic ANSI menu or draw a new one. Check what a caller will see before you put it on your board.

[Public downloads](https://github.com/xbit44/ansi-x-studio/releases/latest) · [Walkthroughs](docs/tutorials/README.md) · [Guide](docs/README.md) · [Build from source](BUILDING.md) · [Report a problem](https://github.com/xbit44/ansi-x-studio/issues)

![Nightwave in ANSI-16, ANSI-256 and 24-Bit](docs/screenshots/compare.png)

## Start here

Extract the whole download into a new, writable program folder. Open **ANSI-X.exe** on Windows x64 or x86. From a Linux x64 or FreeBSD amd64 graphical desktop, run **`./ansi-x`** in that folder. The Unix versions use GTK 3. See the [Windows instructions](README.txt) or [Unix instructions](README-Unix.txt).

**Preview 5.2 download for macOS 15+ — Apple Silicon** · Use the macOS arm64 archive on macOS 15 or later. Install native Homebrew GTK 3 with `brew install gtk+3`, then run `./ansi-x` from the extracted folder in Terminal. This portable build has no Developer ID signature or notarization, so macOS may block it. See the [Mac quick start](https://github.com/xbit44/ansi-x-studio/releases/tag/v0.1-preview.5.2#mac-quick-start) or [build from source](BUILDING.md#apple-silicon-macs).

Keep your current version and your projects when upgrading. Save upgraded projects under new names. Open **Help > ANSI-X Studio Wiki** or `docs/wiki/index.html` for the searchable offline guide. **Help > Check for Updates** checks GitHub on request. This optional check needs curl on Unix.

## Try a picture or a menu

- **Convert** the [Nightwave picture](examples/nightwave-source.png). Start with **80 × Auto** and **Adaptive**. Drag the cyan handle in Split. Press Ctrl+D to compare palettes and Ctrl+Shift+E to export all three formats.
- **Enhance** an existing [ANSI menu](examples/switchboard.ans). Open at 80 columns and press Ctrl+M. Choose ANSI-256 and try Neon. Output Format alone can leave the menu looking the same. Enhance adds new shades.
- **Edit** the characters and colors. Press Ctrl+N to start blank. Keep an embedded `.axp` for your layers and export a separate display for callers.
- **Terminal Preview** (Ctrl+T) lets you try a slower line speed, check blink and see whether the board prompt pushes the first row offscreen.

![Switchboard in the Neon gallery with a draggable comparison](docs/screenshots/gallery.png)

## What’s new since Preview 3.1

Studio has gained a cell editor, tabs, projects, recovery, batch tools, color enhancement, layers, keyboard profiles and Terminal Preview. The gray and green X uses the colors of X-Bit BBS. Preview 5.2 added a control guide, local search shortcuts and practical examples for sysops. [Drag any crop edge](docs/wiki/convert.html) to adjust one dimension. [Export All](docs/wiki/output.html) now suggests names based on the picture. For example, 8086.png becomes 8086.ans, 8086-256.ans and 8086-24bit.ans. See the [release notes](https://github.com/xbit44/ansi-x-studio/releases/latest) for downloads and checksums.

Studio edits **static CP437 screens**. A saved copy can lose board commands and timing. Preserve the original file and try each export on a test board. Browse [eight practice screens](examples/) or try Nightwave in [ANSI-16](examples/nightwave.ans) and [ANSI-256](examples/nightwave-256.ans).

Developed by **xbit** with assistance from **OpenAI Codex**. Free and open source under the [MIT license](LICENSE.txt). Windows packages include the [libwebp decoder notices](licenses/libwebp.txt).
