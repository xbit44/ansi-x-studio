# ANSI-X Studio

Turn a picture into a BBS welcome screen, bulletin or menu background. Crop the part you want, drag the cyan divider to compare it with the original, then export a CP437 `.ans` file in 16 colors, 256 colors or both.

**[Download Public Preview 2.1](https://github.com/xbit44/ansi-x-studio/releases/tag/v0.1-preview.2.1)** · [Build from source](BUILDING.md) · [Report a problem](https://github.com/xbit44/ansi-x-studio/issues)

![ANSI-X Studio in Split view showing a castle and knight converted to 80 × 49 ANSI-256 artwork](docs/workspace.png)

**Try the Nightwave sample in your terminal.** Download [Nightwave in ANSI-16](https://raw.githubusercontent.com/xbit44/ansi-x-studio/v0.1-preview.2.1/docs/nightwave.ans) or [Nightwave in ANSI-256](https://raw.githubusercontent.com/xbit44/ansi-x-studio/v0.1-preview.2.1/docs/nightwave-256.ans). Both are 80 × 25. Use an ANSI viewer with CP437 and an 80-column display. To try Split view yourself, open the [Nightwave PNG](docs/nightwave.png), select **ANSI-256**, keep **80 × Auto** and **Adaptive**, then click **Split**.

## Get started

Extract the archive into its own writable folder. Studio runs from that folder and keeps its settings beside the executable. No installer is needed.

| Download | How to start |
| --- | --- |
| [Windows x64](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.2.1/ANSI-X-Studio-Preview2.1-Windows-x64.zip) | Open `ANSI-X.exe` on Windows 10 or 11. |
| [Windows x86](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.2.1/ANSI-X-Studio-Preview2.1-Windows-x86.zip) | Use `ANSI-X.exe` for 32-bit Windows 10. |
| [Linux x64](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.2.1/ANSI-X-Studio-Preview2.1-Linux-x64.tar.gz) | Run `./ansi-x` from a graphical session. Built on Ubuntu 22.04 with GTK 3 and glibc 2.35. |
| [FreeBSD amd64](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.2.1/ANSI-X-Studio-Preview2.1-FreeBSD-x64.tar.gz) | Run `./ansi-x` from a graphical session with GTK 3. Built and tested on GhostBSD with FreeBSD 15.1. |

[SHA-256 checksums](https://github.com/xbit44/ansi-x-studio/releases/download/v0.1-preview.2.1/SHA256SUMS.txt) cover the four desktop packages and the source ZIP.

## Make your first display

1. **Open** a PNG or JPEG. For a small screen, crop closely around the subject. Press **C**, drag a box and press **Enter** to apply it.
2. Choose **80 × Auto** to keep the proportions or **80 × 24** to leave room for a prompt on a 25-line screen. Try **79 × Auto** if your BBS wraps the last column unexpectedly.
3. Use **Adaptive** for texture or **Solid Edge** for flat shapes and logos. Click an adjustment label and use the arrow keys for small changes. Hold **Shift** to move by ten or type a value directly.
4. Use **Ctrl+E** to export the selected format or **Ctrl+Shift+E** for both. If you choose `welcome.ans`, Studio also writes `welcome-256.ans` for indexed-color terminals.

Exports start at the current cursor position and leave screen clearing to your BBS. Start in column one. At 80 columns or wider, match your terminal width to the artwork and enable line wrapping. Studio omits SAUCE metadata.

## About this preview

Studio handles static artwork up to 48 megapixels. Windows includes additional decoders and can step through frames. On Linux and FreeBSD, available formats depend on the desktop's GdkPixbuf loaders. Press **F1** for shortcuts or see the included `README.txt` for platform details.

Export before opening another picture or closing Studio. This preview has no project saving, autosave, cell editor or batch conversion.

Developed by **xbit** with assistance from **OpenAI Codex**. Free and open source under the [MIT license](LICENSE.txt). Windows packages include the [libwebp decoder notices](docs/libwebp.txt).
