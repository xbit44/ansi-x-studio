ANSI-X Studio | Public Preview 2.1 | @PLATFORM@
==================================================

Extract the entire tar.gz into a dedicated directory. From a graphical
desktop, open a terminal in that directory and run ./ansi-x or pass an
image filename to ./ansi-x. This is a desktop application and needs a
display. You can move the directory. No installer is included.

@RUNTIME@
The program uses the desktop's GTK 3 and GdkPixbuf image loaders.
PNG and JPEG were tested. Other formats depend on the installed loaders.
Drag a file onto the canvas or use Ctrl+V to paste a bitmap. This
preview opens the static image supplied by the installed loader.
The desktop theme controls the Open and Export dialogs. The workspace
stays dark. Studio saves color mode, panel width and Smart Preview to
ansi-x.ini beside the application if the folder is writable.
File > Exit or Ctrl+Q closes Studio, including without a title bar.
Press F1 for shortcuts. Tab hides or shows settings. Drag the left
edge of the settings panel to resize it. F11 toggles full screen.

Open a picture, choose ANSI-16 or ANSI-256 and pick a size. Auto rows
use 8 x 16 cells. For Custom, enter the column count and row count.
Zero rows selects Auto. Maximum 320 columns, 1000 rows or 100000 cells.
Use images up to 48 megapixels. Use Fit to keep the entire picture,
Fill to crop to fixed dimensions or Stretch to change its proportions.
Click the crop icon, press C or select Manual crop under Framing.
Drag a box on the original. Move it by dragging inside, resize it
by dragging a corner, or draw a new box outside the old one.
Check the live preview. Click Apply crop or press Enter to keep it.
Cancel or Esc discards the edit. Select Fit under Framing to start over.

Drag the canvas to pan. The wheel zooms. Ctrl+0 fits the view.
Ctrl+1 shows actual pixels. Hold Space to see the original.
Edit > Smart Preview uses a quick draft while dragging. Releasing
the mouse renders at full quality. Exports always use full quality.
In Split, drag the dividing line to compare. Ctrl+G toggles the grid.
Try Adaptive for texture or Solid Edge for clean shapes.

Drag any adjustment slider or click its label to give it focus.
Left or Right moves one step. Shift+Left or Shift+Right moves ten.
The wheel over a slider moves one step per notch. Double-click the
slider to reset it. Click a number to enter -100 through +100.
Enter applies it. Esc cancels. Leaving the field accepts a valid value.
Ctrl+Z and Ctrl+Y undo and redo conversion settings.

Ctrl+O opens a picture. Ctrl+E exports ANSI to ansi-x.ans or
ansi-x-256.ans by default. Change the filename as needed. Ctrl+Shift+E
exports both. Choose the 16-color filename, for example welcome.ans.
The second file is welcome-256.ans. Existing files require confirmation.
The source picture is unchanged.

The output contains CP437 blocks and ANSI color codes, no screen clear,
initial cursor move or SAUCE record. Start at column one. For 80 columns
or wider, use a matching terminal width with wrapping on. At full width
and 25 or more rows the final cell uses an autowrap guard. Try 79 x Auto
for BBS filters and terminals that handle wrapping differently.

https://github.com/xbit44/ansi-x-studio
Developed by xbit with assistance from OpenAI Codex. See LICENSE.txt.
