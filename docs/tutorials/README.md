# Try ANSI-X Studio

Open the examples with **File > Open Example**. Keep your work in a separate folder. Each download includes the full offline walkthrough in `docs/wiki/tutorials.html`.

## Turn a picture into a welcome screen

1. Open [nightwave-source.png](../../examples/nightwave-source.png). Drag the right edge to change width. Check that the pixel height stays the same. Drag the top to change height, then press Esc to keep the whole picture.
2. Choose **ANSI-16**, **80 × Auto**, **Fit** under Framing and **Auto** under Preset. Choose **Split** and slide the cyan divider across the sunset.
3. Press Ctrl+D to compare colors. For a one-line prompt on an 80 × 25 board, try **80 × 24**.
4. Press Ctrl+Shift+E and choose `sunset.ans`. Look for `sunset-256.ans` and `sunset-24bit.ans` in the same folder.

**New in v1.0 — SyncTERM mixed 24-Bit colors.** Keep classic ANSI colors and exact RGB in the same file using SyncTERM `t` codes. Press **Ctrl+Shift+S**, check **SyncTERM mixed 24-Bit colors** and click **Apply**. The option starts off. Studio recognizes both kinds of RGB when opening static artwork. Thanks to Digital Man for suggesting this feature.

![Enable mixed colors in Export settings](../screenshots/settings.png)

![Nightwave in Split](../screenshots/workspace.png)

**Try Backdrop.** Choose 80 × 50 with Fit under Framing. Switch Black to White. The empty space above and below the picture changes because Backdrop fills margins and transparency. Return to Black and 80 × Auto.

## Add new colors to a menu

1. Open [switchboard.ans](../../examples/switchboard.ans) at 80 columns.
2. Press Ctrl+M for **Enhance**. Choose ANSI-256, Neon and Strength 50. Drag the divider across the stripes. Hold Space to check the original.
3. To recolor just the sign, cancel, choose Edit and use Select around the sign. Open Enhance again and check the area before Apply.
4. Save an embedded project under a new name. Export All to a writable test directory.

![Switchboard in the gallery](../screenshots/gallery.png)

## Make a bulletin

Press Ctrl+N and choose Create. Select Box and drag a rectangle inside the screen. Choose Text, click inside it and type your heading. To recolor the letters, enable only Foreground under Apply Changes. Choose Pencil, set FG and draw over a word.

![A box and heading in Edit](../screenshots/editor51.png)

## Leave a row for the prompt

Reopen the original Switchboard menu and press Ctrl+T. Set 80 × 25 and turn on Prompt. Open Check issues. The 25 rows of art plus one prompt put the top line out of sight. Turn Prompt off and check again. Leave a free row on a copy before trying it on your board.

![Switchboard with one row scrolled out of sight](../screenshots/checker.png)

[All guides](../README.md) · [Practice files](../../examples/)
