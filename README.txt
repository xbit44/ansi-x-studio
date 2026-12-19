ANSI-X Studio | Public Preview 3.1 | Windows
==========================================

Extract the ZIP into a dedicated writable folder and open ANSI-X.exe.
No installer or administrator access is required. The program stores
color mode, Smart Preview and panel width in ANSI-X.ini beside the EXE.
https://github.com/xbit44/ansi-x-studio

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
Click a number to type within its range. Enter applies, Esc cancels.
Leaving the box accepts a valid value. Ctrl+Z and Ctrl+Y undo and redo
conversion settings. Edit lets you switch off Smart Preview. During
adjustment, Smart Preview samples a quick draft. On release it renders
at full quality. Drafts cannot be exported. F1 opens a quick guide.

Supported image formats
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
terminal and start at column one. By default there is no SAUCE, screen clear or
initial cursor move. Rows narrower than 80 use CR/LF. For 80 and wider,
use a terminal set to the same column count with wrapping on. Full-width
pictures of 25 rows or more disable autowrap for the final cell, then
turn it back on. Some BBS display filters may remove these codes.
Use 79 x Auto for clients with troublesome wrapping. Use ANSI-16 where
the caller's terminal does not support indexed ANSI-256 colors.

Projects, touch-up tools, batch work and the full
offline Wiki are later milestones. This build has no project autosave.
Export before closing or opening another picture.

Developed by xbit with assistance from OpenAI Codex.
Source license and decoder notices are in LICENSE.txt.
