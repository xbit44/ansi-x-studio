ANSI-X Studio | Public Preview 3.1 | @PLATFORM@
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

Public Preview 3.1
-------------------
Extract this preview into its own writable folder. Keep earlier
versions in separate folders. Your existing files can stay where they are.

Pictures open with Crop ready. Drag to select an area and press Enter.
Esc switches to the hand. To use the full picture right away, click
ANSI for the preview or press Ctrl+E to export without dragging.

Open static artwork
-------------------
Open or drop a CP437 .ans, .clr, .ice, .asc or .bin file. Check the suggested
width before opening. Studio reads SAUCE, then falls back to 80 columns
if there is no usable width. Override it for 79-column or wider art.
BIN uses character and DOS attribute pairs. It needs complete rows.
Limit artwork to 16 MB, 320 columns, 1,000 rows and 100,000 cells.

Studio reads static SGR colors, common cursor moves, erase commands,
saved positions and repeated characters. It does not play animation
or run terminal commands.

Leave Attributes on Auto to use classic blinking in .ans and .clr.
Auto honors the SAUCE background flag and explicit iCE mode codes.
It assumes bright backgrounds for .ice and untagged BIN. If an older
file looks wrong, reopen it and choose Classic ANSI or iCE yourself.
In ANSI view, only the blinking foreground disappears. The original
image and PNG show the steady, visible phase. Keep the original size
and default conversion settings to preserve blink in ANSI or CLR.
Effects and cropping convert cells to a still image. iCE and BIN
export use bright backgrounds and cannot retain classic blinking.

Use CP437 rather than UTF-8. True color, music, custom fonts and some
control sequences are unsupported. BIN control glyphs are best kept in
BIN. Studio uses CP437 bitmap fonts. View offers Blocky scaling
(default) or Smooth scaling. This changes the display only. Use Ctrl+1
for a direct comparison at actual size.

At the original dimensions and default conversion settings the importer
keeps the character cells. Converting to a different color mode maps the
colors. Cropping, resizing or applying effects converts the rendered
image back to blocks. Re-exporting writes a new static display. It does
not preserve original control codes, comments or timing. Use a new name.

Export settings
---------------
Click Settings beside Export Both, use File > Export settings or press
Ctrl+Shift+S. Choose Output and Profile, then Apply. Ctrl+E exports that
format. Settings apply to this session. Opening static artwork resets
Output to ANSI or iCE and reads the title, author and group.

  ANSI    Use the ANSI-16 or ANSI-256 toolbar button, then save .ans.
  CLR     Choose Spitfire ANSI to save a .clr display. For original
          Spitfire, choose ANSI-16 first.
  iCE     Use bright backgrounds on a compatible viewer. Save .ans
          or .ice. Other viewers may blink. Studio restores blink mode
          after the display. Use normal ANSI for older BBS clients.
  ASCII   Save plain text as .asc. Images use a brightness ramp.
  BIN     Save raw CP437 and 16-color attributes as .bin.
  PNG     Save a lossless indexed image at the current cell size.
          Only the artwork is saved, without rulers or split views.

BBS Display optimizes ANSI color changes and leaves screen clearing,
cursor movement and SAUCE off. Art Pack adds a SAUCE record to text
and BIN files. Custom lets you choose. The clear and home options
only affect ANSI, CLR and iCE. PNG never includes SAUCE. SAUCE fields use
printable ASCII. Title allows 35 characters, author and group 20 each.
BIN with SAUCE needs an even width. For 79 columns use BIN without
SAUCE or choose ANSI. Open headerless BIN at its original width.

Export Both (Ctrl+Shift+E) always produces two .ans files. Studio
renders the two color modes independently. The first filename is for
ANSI-16. The default second file uses -256 in the same folder. Change
the suffix or choose a separate path to get a second Save dialog.
Cancel either dialog before writing to leave both files untouched.
Keep the source and output files separate. Export before closing.

Choosing a preset resets tone, blocks and dithering. It keeps your crop,
backdrop, dimensions, font and color format. Ctrl+Z undoes the change.
Auto starts with the same Adaptive conversion as Preview 2.1. Photograph
uses Soft Shade. Logo and Cartoon use Solid Edge. Pixel Art uses horizontal
half blocks. Classic ANSI uses Retro Blend. High Detail sharpens edges.
Try Small Screen at 80 x 24 or 80 x 25 for stronger local contrast. Crop
around the subject before converting a portrait to a wide display.

Blocks chooses the characters available to the converter. Adaptive and
Solid Edge retain the original rendering choices. Soft Shade favors
intermediate tones. Retro Blend allows more contrast in textured cells.
Half Block uses horizontal splits. Full Block uses solid colors. Custom
lets you restrict the direction of splits and the use of shade characters.

Compare
-------
Side by side shows the framed original on the left and the current ANSI
on the right. The 16 vs 256 view shows ANSI-16 on the left and ANSI-256
on the right. View also lists these choices. Format still controls which
file you export. Neither view combines the two pictures in the .ans.
Return to ANSI or Split for the cell grid and numbered rulers.

Advanced
--------
Click Advanced below Backdrop. Scroll at the margin to see more controls.
Font simulates the block and shade characters at five terminal cell sizes.
VGA 8x16 is the default. These are drawn by Studio with no font files.
Font affects the preview and PNG. Auto rows use the 8x16 ratio.

Dithering adds texture to help approximate intermediate colors. Auto uses
Floyd-Steinberg for Soft Shade, Ordered 4x4 for Retro Blend and Sierra Lite
for High Detail with Adaptive. Auto keeps Solid Edge and standard Adaptive
clean. You can force None or select any of six patterns. Ordered patterns
repeat at 2x2, 4x4 or 8x8. Floyd-Steinberg, Atkinson and Sierra Lite carry
color errors to neighboring cells. Try them with gradients or photographs.

Strength, Edge guard and Flat guard accept 0 to 100. These three sliders
affect active dithering only. Strength at zero turns it off. Raise Edge
guard to protect outlines or Flat guard to reduce noise in solid areas.
Other adjustments accept -100 through +100. Positive Detail sharpens and
negative Detail softens. Gamma shifts midtones. Warmth shifts red and
blue. Shadows and Highlights adjust darker or brighter tones separately.
Reset adjustments restores the sliders. Reapply a preset for its values.

Help > Check for Updates checks GitHub only on request. Studio never
downloads or installs an update automatically. There is no telemetry.
The optional check uses curl in /usr/bin on Linux or /usr/local/bin on
FreeBSD. An offline machine can still convert and export normally.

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
slider to reset it. Click a number to type within its range.
Enter applies it. Esc cancels. Leaving the field accepts a valid value.
Ctrl+Z and Ctrl+Y undo and redo conversion settings.

Ctrl+O opens a picture. Ctrl+E initially exports ANSI to ansi-x.ans or
ansi-x-256.ans by default. Change the filename as needed. Ctrl+Shift+E
exports both. Choose the 16-color filename, for example welcome.ans.
The second file is welcome-256.ans. Existing files require confirmation.
The source picture is unchanged.

Default output contains CP437 blocks and ANSI color codes, no screen clear,
initial cursor move or SAUCE record. Start at column one. For 80 columns
or wider, use a matching terminal width with wrapping on. At full width
and 25 or more rows the final cell uses an autowrap guard. Try 79 x Auto
for BBS filters and terminals that handle wrapping differently.

https://github.com/xbit44/ansi-x-studio
Developed by xbit with assistance from OpenAI Codex. See LICENSE.txt.
