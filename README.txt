ANSI-X Studio | v1.0 | Windows
==========================================

Extract the ZIP into a dedicated writable folder and open ANSI-X.exe.
The gray and green X-Bit icon is built into ANSI-X.exe. For a desktop
shortcut, point it to the new EXE. If it keeps the old icon, use
Properties > Shortcut > Change Icon and select the new ANSI-X.exe.
No installer or administrator access is required. The program stores
color mode, Smart Preview, panel width and window placement in ANSI-X.ini
beside the EXE. Close Studio on your preferred monitor to remember it.
Studio restores the normal size and position or reopens maximized.
F11 and minimized windows return to their previous windowed state.
If the display is missing, Studio opens on the primary display.
https://github.com/xbit44/ansi-x-studio

First run and upgrades
----------------------
Keep the old folder and save any work before upgrading. Extract this
version into a separate folder. Reopen a copy of your project, save
under a new name and check the result. Keep linked sources available.

Open Help > ANSI-X Studio Wiki for the offline guide. Press / to search.
Try docs/wiki/tutorials.html with the supplied examples. See the board
checks in docs/wiki/boards.html before replacing a live display.

Help > Control guide explains all conversion settings. Point at Backdrop
and press F1. Black, Gray and White fill transparent pixels and empty
margins. An opaque picture that fills the whole screen looks the same.
Try nightwave-source.png at 80 x 50 with Framing set to Fit to see it.
The Fit button above the canvas controls zoom only.

New in v1.0
-----------
Open a photo and click 24-Bit beside ANSI-256, or use Format in the
Conversion panel. Press Ctrl+D to compare all three at once. Export
saves the selected format. Use a TrueColor terminal for the RGB file.

Open a static CP437 ANSI screen with RGB colors and Studio selects
24-Bit automatically. Switch formats and back to compare. In Edit,
select FG or BG, then choose RGB / HEX to enter an exact color.
Use Terminal Preview to check how a smaller palette affects the art.

Batch > Export All makes welcome.ans, welcome-256.ans and
welcome-24bit.ans from welcome.png. Choose 16 + 256 for the indexed pair.
RGB files can be larger and take longer
to display at low speeds. Test a copy on your board first.

New in v1.0 - SyncTERM mixed 24-Bit colors
Press Ctrl+Shift+S, check SyncTERM mixed 24-Bit colors and click Apply.
Classic ANSI colors and RGB can share one file. Studio writes SyncTERM
t codes for RGB. Leave it off for standard TrueColor output. Studio
reads both kinds automatically. This local setting also applies to
24-Bit files in Export All and Batch. Save a separate ANSI-16 copy
for older terminals. Thanks to Digital Man for suggesting this option.

Keep older projects and presets. Save v1.0 copies under new names.
Earlier previews cannot read AXP6.00 or AXPRESET3.

Terminal Preview
----------------
Press Ctrl+T for Terminal Preview. Choose a caller screen size, then
try Prompt and Compatibility check. Play 9600 shows the screen arriving
over a simulated line. F11 hides the controls. Esc returns to the window.
Press F1 there for playback, scrolling and PNG capture help.

Work on copies of your BBS screens.
Use a dedicated writable folder for this version.

Convert turns pictures into ANSI. Enhance previews new colors on ANSI
screens. Edit changes cells by hand. Try Ctrl+N for a blank screen.
Use Box to draw a border and Text to type inside it. Check column 80
with 79 / 80. Look under Advanced for artwork layers. Save an embedded
project to keep the layers. An ANSI export contains the visible result.

Output Format chooses a palette. A 12-color menu may still use only
12 colors in ANSI-256. Compare Formats (Ctrl+D) shows all three counts.
To add shades choose Enhance (Ctrl+M). Ctrl+J opens keyboard profiles.
Classic ANSI shows the F-key strip. Use Ctrl+F1 for Edit help
in Classic ANSI or Custom.
Read docs/wiki/workbench.html for text, fills, canvas and layer tools.

Try File > Open Example and choose switchboard.ans. Select 80 columns.
Click Enhance and try Neon. Drag a corner or maximize the window.
Use the wheel to zoom and Fit to reset the preview. Compare ANSI-16, ANSI-256 and 24-Bit.
Choose Apply to update this tab or Cancel to leave it alone.
Ctrl+H opens Replace Colors. Batch also offers ANSI Enhancement.
The first enhanced save suggests a copy. Use a project to retain
regional effects and variations. Keep older projects and presets.
Save upgrades under new names. Older releases cannot read AXP6.00.
Enhancement preferences live in preferences.ax5 beside the program.

Read Help > ANSI-X Studio Wiki or open docs/wiki/index.html offline.
Press F1 to jump to a topic. Open docs/wiki/changes.html for What's New.
Keep docs, examples and licenses with the application.

Open two files to see the tab bar. Click a tab, drag it to reorder or use
Ctrl+Tab to switch. Ctrl+W and middle-click close a tab. An asterisk marks
unsaved changes. Each tab keeps its own view, conversion and undo history.
Opening a menu at 80 x 22 keeps that size in its own tab. Your next picture
uses your last picture settings, starting at 80 x Auto.

Edit a screen
-------------
Click Edit on the toolbar. Use Pencil, Line or Box on the canvas.
Click FG or BG and choose a color. Click the arrows under CP437 to browse
characters. Blocks returns to the block characters. Some control bytes
cannot be used in ANSI. Choose Text, click the canvas and type plain ASCII.
Use the CP437 picker and Pencil for special characters. Picker samples a
cell. Use middle-drag to pan, the wheel to zoom and Ctrl+G for a grid.

The four highlighted Apply Changes buttons are enabled at first. To change
only the text color, leave Foreground on and turn the other three off.
Blink sets the value to paint. The Blink button under Apply Changes decides
whether that value is applied. iCE uses bright backgrounds instead of blink.

Select a rectangle and press Ctrl+C. In an Edit tab press Ctrl+V. Click
or drag to position the preview, then use arrows for fine adjustments.
Standard includes spaces. Transparent skips them. Enter applies, Esc cancels.
Stay inside the destination. Cells outside its edges are clipped.

Eraser defaults to Restore, which reveals the original. Clear puts a space
in the current background color. Select a rectangle and click Erase or
press Delete. Ctrl+Z and Ctrl+Y undo and redo. A stroke counts as one edit.
Toggle Touch-ups to compare. Hidden touch-ups are also hidden in exports.
If the framing changes, edits wait for the same size and crop to return.
Save a project to keep the original and all sets of edits.

In Edit, Advanced offers Auto, DOS, Cube, Grays, In use and Favorites.
Choose a color and click Add / remove current favorite to customize the
list. The available ink and paper colors follow the current color mode.
Use File > Save preset and Load preset to share .axpreset conversion
settings without the image, crop coordinates, edits or file paths.

Save and recover
----------------
Ctrl+S saves ordinary edits in place with one backup, for example
WELCOME.CLR.bak. Each save replaces the previous backup. If backup fails,
use File > Save As. A saved screen represents the visible cells and can
lose original escape sequences or comments. Keep a separate original.
For a new picture, Ctrl+S asks for an output file. Ctrl+E exports a copy
and leaves the editable project open. You can export without a project.

File > Save embedded project stores a portable .axp with full-resolution
decoded pixels, original cells, conversion and export settings, touch-ups
and view. A large photo can produce a large project. Save linked project
keeps the original path instead. Use Locate Missing File if the source
moves. Choose the same original. Open the .axp like a picture and use
Ctrl+S to update it. Undo history stays in the open tab only.

Every five minutes Studio saves changed tabs under recovery beside the
program. After a crash, reopen Studio and choose which tabs to restore.
Save recovered work to a new file. The File menu can pause recovery for
this session. Closing and discarding changes removes that recovery copy.

Batch
-----
Click Batch. Choose Pictures, a Destination, color mode, dimensions and a
preset. Review the list before selecting Convert. Existing files are skipped.
Export All is the default. Cancel keeps files already written.
Batch works independently of open tabs and reports saved, skipped and
failed counts. Check the destination before using the results on a board.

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
Picture filters and cropping can flatten cells. iCE and BIN
export use bright backgrounds and cannot retain classic blinking.

Use CP437 rather than UTF-8. True color, music, custom fonts and some
control sequences are unsupported. BIN control glyphs are best kept in
BIN. Studio uses CP437 bitmap fonts. View offers Blocky scaling
(default) or Smooth scaling. This changes the display only. Use Ctrl+1
for a direct comparison at actual size.

At the original dimensions and default conversion settings the importer
keeps the character cells. Converting to a different color mode maps the
colors. Cropping, resizing or using picture filters converts the rendered
image back to blocks. Re-exporting writes a new static display. It does
not preserve original control codes, comments or timing. Use a new name.

Export settings
---------------
Click Settings beside Export All, use File > Export settings or press
Ctrl+Shift+S. Choose Output and Profile, then Apply. Ctrl+E exports that
format. Settings apply to this session. Opening static artwork resets
Output to ANSI or iCE and reads the title, author and group.

  ANSI    Use the ANSI-16, ANSI-256 or 24-Bit toolbar button, then save .ans.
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

Picture exports use the source name. For 8086.png the suggestions
are 8086.ans, 8086-256.ans and 8086-24bit.ans. Edit the name as needed.
To change future suggestions, open Settings > Picture exports. Choose
Source filename, ANSI-X filename (ansi-x) or Custom filename. Enter
just the custom name, without a folder or extension, then click Apply.
Studio remembers this choice locally. Unnamed sources use ansi-x in
Source filename mode. PNG previews add -preview. Enhanced artwork
and batch exports have separate naming rules.

Export All (Ctrl+Shift+E) suggests the picture name. Choose a folder
and accept the name or change it once. By default, welcome.png gives
you welcome.ans, welcome-256.ans and welcome-24bit.ans. Settings lets
you change the picture name and the 256 suffix. All three versions
use ANSI, even if Ctrl+E is set to another file type.
Studio lists existing outputs together. Choose No to cancel the set
or Yes to replace those files with a verified .bak for each one.
To save the editable project, use Ctrl+S.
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
on the right. Compare Formats shows ANSI-16 on the left, ANSI-256 in
the middle and 24-Bit on the right. View also lists these choices. Format still controls which
file you export. Neither view combines the pictures in the .ans.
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
2. Pick ANSI-16, ANSI-256 or 24-Bit. Try 80 x Auto for a tall display or 80 x 24
   if you want room for a prompt on a 25-line terminal.
3. Choose Adaptive for texture or Solid Edge for cleaner shapes.
4. Wait for Ready, then use Ctrl+E to save a real .ans file. Use
   Ctrl+Shift+E to export all three. For welcome.png, accept welcome.ans
   to get welcome.ans, welcome-256.ans and welcome-24bit.ans.

Fit keeps the whole image. Fill crops from the center. Stretch fits the
selected dimensions exactly. Auto rows use 8 x 16 cell proportions.
Click the crop icon or press C.
Drag a box. Drag inside to move it or outside to draw a new box.
Drag either side to change only the width, the top or bottom for
height, or a corner for both. The cyan handles mark the edges.
Watch the size in source pixels while dragging.
The Navigator previews your selection. Enter applies it and
Esc cancels. Choose Fit to remove a crop. Manual crop preserves the
selection's shape and pads it as needed on fixed screens.

Controls
--------
File > Exit or Ctrl+Q closes Studio. F1 opens contextual help.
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
at full quality. Drafts cannot be exported. F1 opens the offline Wiki.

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

Developed by xbit with assistance from OpenAI Codex.
Source license and decoder notices are in LICENSE.txt.
