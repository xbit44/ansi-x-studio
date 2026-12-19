ANSI-X Studio | Public Preview 2.1 | Windows
==========================================

Extract the ZIP into a dedicated writable folder and open ANSI-X.exe.
No installer or administrator access is required. The program stores
color mode, Smart Preview and panel width in ANSI-X.ini beside the EXE.
There is no network or telemetry component.
https://github.com/xbit44/ansi-x-studio

Your first picture
------------------
1. Drop a picture on the canvas or click Open. Ctrl+V pastes a bitmap.
2. Pick ANSI-16 or ANSI-256. Try 80 x Auto for a tall display or 80 x 24
   if you want room for a prompt on a 25-line terminal.
3. Choose Adaptive for texture or Solid Edge for cleaner shapes.
4. Wait for Ready, then use Ctrl+E to save a real .ans file. Use
   Ctrl+Shift+E to export both from the same image. Name the 16-color
   version, e.g. welcome.ans. The other file is welcome-256.ans.
   Default names are ansi-x.ans and ansi-x-256.ans.

Fit keeps the whole image. Fill crops from the center. Stretch fits the
selected dimensions exactly. Auto rows use 8 x 16 cell proportions.
Click the crop icon or press C. Drag a box, move it or resize from its
corners. The Navigator previews your selection. Enter applies it and
Esc cancels. Choose Fit to remove a crop. Manual crop preserves the
selection's shape and pads it as needed on fixed screens.

Controls
--------
File > Exit or Ctrl+Q closes Studio. F1 lists the keyboard shortcuts.
Wheel over the canvas to zoom. Drag to pan. Ctrl+0 fits the artwork.
Ctrl+1 shows actual pixels. Ctrl+G shows the grid. F11 toggles full
screen. Tab hides or restores the settings panel. Use the wheel over
the panel to reach hidden controls. Drag its left edge to resize it.

Try Split and drag the cyan divider to compare the original to the ANSI.
Hold Space on the ANSI canvas for the source. Drag a slider or click its label
to focus it. Left and Right adjust by 1, Shift+Left or Right by 10.
Wheel over a slider to move by 1. Double-click the slider to reset it.
Click a number and type -100 through +100. Enter applies, Esc cancels.
Leaving the box accepts a valid value. Ctrl+Z and Ctrl+Y undo and redo
conversion settings. Edit lets you switch off Smart Preview. During
adjustment, Smart Preview samples a quick draft. On release it renders
at full quality. Drafts cannot be exported. F1 opens a quick guide.

What Preview 2.1 supports
-----------------------
PNG, JPEG, BMP, GIF frames, TIFF, static WebP, 8-bit indexed or 24-bit PCX
and truecolor 24/32-bit TGA. For multi-frame files, the arrows step
through decoded frames. Delta GIF frames can be partial. Transparency
can be flattened against black, gray or white. The source is unchanged.
Use a single image of up to 48 megapixels. Input files decoded by the
built-in WebP, PCX and TGA readers are limited to 192 MiB. Custom output
supports 1-320 columns, 1-1000 rows or Auto, and up to 100,000 cells.

BBS display files
-----------------
Exports contain CP437 blocks and ANSI color codes. Choose a compatible
terminal and start at column one. There is no SAUCE, screen clear or
initial cursor move. Rows narrower than 80 use CR/LF. For 80 and wider,
use a terminal set to the same column count with wrapping on. Full-width
pictures of 25 rows or more disable autowrap for the final cell, then
turn it back on. Some BBS display filters may remove these codes.
Use 79 x Auto for clients with troublesome wrapping. Use ANSI-16 where
the caller's terminal does not support indexed ANSI-256 colors.

Preview 2.1 concentrates on loading, framing, conversion and .ANS export.
Projects, touch-up tools, batch work, other export formats and the full
offline Wiki are later milestones. This build has no project autosave.
Export before closing or opening another picture.

Developed by xbit with assistance from OpenAI Codex.
Source license and decoder notices are in LICENSE.txt.
