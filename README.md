# ANSI-X Studio

Turn a picture into a BBS welcome screen, bulletin or menu background. Crop the part you want, drag the cyan divider to compare it with the original, then export a CP437 `.ans` file in 16 colors, 256 colors or both. You can also open classic ANSI artwork and Spitfire `.CLR` displays directly.

**[Download Public Preview 3.1](https://github.com/xbit44/ansi-x-studio/releases/tag/v0.1-preview.3.1)** · [Build from source](BUILDING.md) · [Report a problem](https://github.com/xbit44/ansi-x-studio/issues)

![ANSI-X Studio in Split view showing a castle and knight converted to 80 × 49 ANSI-256 artwork](docs/workspace.png)

**Try the Nightwave sample in your terminal.** Download [Nightwave in ANSI-16](https://raw.githubusercontent.com/xbit44/ansi-x-studio/v0.1-preview.3.1/docs/nightwave.ans) or [Nightwave in ANSI-256](https://raw.githubusercontent.com/xbit44/ansi-x-studio/v0.1-preview.3.1/docs/nightwave-256.ans). Both are 80 × 25. Use an ANSI viewer with CP437 and an 80-column display. To try Split view yourself, open the [Nightwave PNG](docs/nightwave.png), select **ANSI-256**, keep **80 × Auto** and **Adaptive**, then click **Split**.

## Get started

Extract the archive into its own writable folder. Studio runs from that folder and keeps its settings beside the executable. No installer is needed.

| Download | How to start |
| --- | --- |
| [Windows x64](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.3.1/ANSI-X-Studio-Preview3.1-Windows-x64.zip) | Open `ANSI-X.exe` on Windows 10 or 11. |
| [Windows x86](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.3.1/ANSI-X-Studio-Preview3.1-Windows-x86.zip) | Use `ANSI-X.exe` for 32-bit Windows 10. |
| [Linux x64](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.3.1/ANSI-X-Studio-Preview3.1-Linux-x64.tar.gz) | Run `./ansi-x` from a graphical session. Built on Ubuntu 22.04 with GTK 3 and glibc 2.35. |
| [FreeBSD amd64](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.3.1/ANSI-X-Studio-Preview3.1-FreeBSD-x64.tar.gz) | Run `./ansi-x` from a graphical session with GTK 3. Built and tested on GhostBSD with FreeBSD 15.1. |

[SHA-256 checksums](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.3.1/SHA256SUMS.txt) cover the four desktop packages and the source ZIP.

## Make your first display

1. **Open** a PNG or JPEG. For a small screen, crop closely around the subject. Crop is ready as soon as the picture opens. Drag a box and press **Enter** to apply it, or press **Esc** to switch to the hand.
2. Choose **80 × Auto** to keep the proportions or **80 × 24** to leave room for a prompt on a 25-line screen. Try **79 × Auto** if your BBS wraps the last column unexpectedly.
3. Try the **Photograph** preset for shading or **Logo** for clean edges. Click **16 vs 256** to compare the two color modes. Click an adjustment label and use the arrow keys for small changes. Hold **Shift** to move by ten or type a value directly.
4. Use **Ctrl+E** to export the selected format or **Ctrl+Shift+E** for both. If you choose `welcome.ans`, Studio also writes `welcome-256.ans` for indexed-color terminals.

The default **BBS Display** profile starts at the current cursor position and leaves screen clearing to your BBS. Start in column one. At 80 columns or wider, match your terminal width to the artwork and enable line wrapping. Use **File > Export settings** (Ctrl+Shift+S) to add SAUCE metadata, customize the paired filenames or choose iCE, ASCII, BIN, PNG or Spitfire ANSI.

## Open a classic BBS screen

Open or drop a `.ans`, `.clr`, `.ice`, `.asc` or `.bin` file. Check the column count. Studio reads a usable SAUCE width or suggests 80 columns. Leave **Attributes** on **Auto** for most files. If a vintage display shows bright backgrounds where you expected blinking, reopen it and choose **Classic ANSI**. Choose **iCE** for artwork that uses the blink bit for bright backgrounds.

Use **ANSI** view to see blinking and **Ctrl+1** to inspect the VGA glyphs at actual size. **View** offers Blocky and Smooth scaling. To keep the character cells and blink attributes, keep the original dimensions and default conversion settings. Cropping and image effects turn the visible frame into new blocks. Save to a new filename.

For the original Spitfire BBS, choose **ANSI-16** and **Spitfire ANSI (.clr)** in Export settings. Check the result on your board. A BBS can interpret control characters differently from a raw ANSI viewer.

## About this preview

Studio handles static artwork up to 48 megapixels. Windows includes additional decoders and can step through frames. On Linux and FreeBSD, available formats depend on the desktop's GdkPixbuf loaders. Press **F1** for shortcuts. See the [Windows guide](README.txt) or [Linux and FreeBSD guide](README-Unix.txt) for details. **Help > Check for Updates** checks GitHub on request. On Linux and FreeBSD this optional command needs curl.

Export before opening another picture or closing Studio. This preview has no project saving, autosave, cell editor or batch conversion.

Developed by **xbit** with assistance from **OpenAI Codex**. Free and open source under the [MIT license](LICENSE.txt). Windows packages include the [libwebp decoder notices](docs/libwebp.txt).
