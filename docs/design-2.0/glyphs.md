# 2.0 design study 5: button pictures in text boxes

Study only: a census, options and a recommendation, no code. It fills the three gaps the controls study left
([controls.md](controls.md), "Text-box glyphs" and "Button pictures in text boxes"). Read at `mml1-2.0` `3b9515cf69`; the
cited files are identical there and on the lane tree they were read from, so the line numbers are that tree's. Feature
definitions and the user's fixed answers: [README](README.md). No image, game byte or game text is in this note: it
holds codes, counts and places only.

## Summary

1. **Eight glyph codes are button pictures:** `0x54` Circle, `0x55` Triangle, `0x56` Cross, `0x57` Square, `0x58` L1,
   `0x59` L2, `0x5A` R1, `0x5B` R2. Each is one full 12x12 cell with a pen advance of 12. There is no picture for Start,
   Select, the d-pad or a stick: the texts spell those in words.
2. **They are rare in the texts inspected:** 39 uses in 25 texts (32 in the 7,398 texts of the 55 text banks on disc, 7
   in the 237 texts of the executable's text tables; US version). L2 is never used there; L1 and R1 only on the options
   screen. Every one of those uses is a "press this button" prompt. Texts stored inside overlay code units and pictures
   painted into other textures were not searched.
3. **In what was inspected, no text picks a button picture at run time**, and the game's own button-layout option changes
   no glyph: this holds for the text banks, the executable's tables and the command handlers read in full (the other
   handlers were taken by name and length only). Among the 1,982 upload rectangles of the 205 archives only the two font
   files touch the font page, and the game code never reads the page back, moves it or clears it. Still open: requests
   for the second font file through tables, and drawing into the page. So changing the cells looks safe, subject to the
   checks under "Prerequisites before implementation".
4. **Recommended:** swap the eight cells in the font page from the PC layer (controls option G1, here option A): no line of
   game C changes, the text layout stays the game's, and the PlayStation pictures need no art of ours. Keyboard keys show
   as short key caps. Full-width key names (option B) are a later, optional step. About 5 to 7 coder-days plus the art.
5. **Art:** about 28 cells of 12x12 plus a tiny key-cap font, all drawn for this project. `docs/legal.md` is silent on
   platform marks, so that is an open question (recommended: letters and plain shapes only, no vendor logo).

## How it works today

"C" = read in the decompiled C; "data" = decoded from the built executable or the local disc extract by a throwaway script
(the facts are kept, the bytes are not); "seen" = looked at on a local rendering that was deleted afterwards; "doc" =
taken from a project document. Each row says **proven** or **hypothesis**.

### The font page and its upload

| Claim | Where | Read as |
|---|---|---|
| A text byte below `0x84` is drawn as one 12x12 sprite from the font page: cell column = byte % 21, row = byte / 21, colour set through `D_80097F30[colour]`, then the pen moves by `D_8008AE7C[byte]`. All glyphs of a window share one draw mode: texture page (0x3C0, 0x100), 4 bits per texel. | `src/main/game_800485E4.c:4923` to `:4940`, `:4970` | C; proven |
| The font page comes from the disc file `KAIFONT.BIN` (file 30 of the file table): one record of type 3, uploaded to VRAM x 960, y 256 as 2 x 8 blocks of 32x32 words (64 x 256 words = 256 x 256 texels), one `LoadImage` per block. | `docs/boot-flow.md:262`; the archive's manifest (`tools/mmlarc.py`); `src/main/game_80017618.c:2655`, `:2784` to `:2796` | doc + data + C; proven |
| The request is made by `Moji_work_reset` (`Cd_enqueue_6(0x1E)`), which the game reset calls: the page is uploaded again at every reset, not only at boot. | `src/main/game_800485E4.c:4684` to `:4688`; `src/main/game.c:815` | C; proven |
| The page holds 126 non-empty glyph cells in rows 0 to 6 (codes 0 to 0x83). **Rows 7 to 19 (texel y 84 to 239, x below 240) are empty**: 260 free cells. | local decode of the file | data + seen; proven for the US file |
| Texel columns 240 to 255 hold a second, 8x8 font in two columns; the debug text drawer uses it (`u0 = 240 or 248`, draw mode `0x1F`, its own copy of the same CLUT ids, `Debug_text_cluts`). Column 20 of each glyph row overlaps it; those six codes (`0x14`, `0x29`, `0x3E`, `0x53`, `0x68`, `0x7D`) have width 1 and no text uses them. | `src/main/game_800203A8.c:53`, `:165` to `:180`; width table and census | C + data; proven |
| The 16 colour sets are CLUTs inside the page itself: VRAM x 960 to 1023, y 508 to 511 (the last four texel rows of the upload). Glyph cells use only texel values 0 to 3. | `D_80097F30` decoded; value histogram of the glyph area | data; proven |
| A second file, `FONT.BIN` (file 24), targets the same rectangle with a different font (416 non-empty cells). No request for file 24 was found in the C with a constant argument; requests through tables were not traced. | manifests; `grep` for the enqueue calls | data; "unused on US" is a **hypothesis** |

### Which codes are button pictures

| Claim | Where | Read as |
|---|---|---|
| Row 4 of the page starts with the eight button pictures: codes `0x54` Circle, `0x55` Triangle, `0x56` Cross, `0x57` Square, `0x58` L1, `0x59` L2, `0x5A` R1, `0x5B` R2. Their width-table entries are all 12 (21 of the 132 codes have width 12). | local rendering; `D_8008AE7C` decoded | seen + data; proven |
| No cell shows Start, Select, a d-pad direction or a stick. Code `0x60` is the menu cursor (a pointer), code `0x61` a plus sign used in ordinary text (81 uses). | local rendering; census | seen + data; proven |
| The text engine has no multi-byte or escape form that draws a picture: every byte from `0x84` to `0xED` is a command, and the only sprites a text draws are the single-byte glyphs. (Commands that draw other things, such as window frames, draw untextured shapes.) | the two command tables `D_8008A91C` / `D_8008AAC4` decoded by handler name; `src/main/game_800485E4.c:8194` | data + C; proven for the handlers read (listed under Evidence); the others were taken by their names and lengths only (hypothesis for those) |

### Where they appear

A throwaway walker followed every text in draw order, using the length of each command from its draw handler. It ended
exactly on the next text's start for all 7,398 texts of the 55 distinct banks and all 237 texts of the executable's
tables, so the counts below are counts of real glyphs, not of bytes that happen to equal a button code (a plain byte
count gives 200 in the banks, mostly command parameters).

| Text bank (distinct) | Carried by archives | Texts | Uses |
|---|---|---|---|
| `ST00_01.MSG` | 1 | 2 | Circle 1, Square 1, R2 1 |
| `ST00_02.MSG` | 1 | 3 | Triangle 1, Cross 1, R2 1 |
| `ST04_00.MSG` | 2 | 2 | Circle 1, R2 1 |
| `ST05_00.MSG`, `ST05_FE.MSG` | 3, 1 | 1 each | Triangle 1, Cross 1 each |
| `ST05_02.MSG` | 1 | 1 | Cross 1 |
| `ST06_01.MSG`, `ST06_04.MSG` | 2, 1 | 1 each | Triangle 1, Cross 1 each |
| `ST08_03.MSG` | 2 | 3 | Circle 1, Triangle 3, Cross 2, Square 1 |
| `ST0B_02.MSG`, `ST0D_00.MSG`, `ST11_00.MSG` | 3 each | 1 each | R2 1 each |
| `STFF_FD.MSG` (the SUPPORT screens) | 2 | 3 | Circle 2, Triangle 2, R2 1 |
| **Banks, total** | 13 of 55 banks | **21** | **32**: Circle 5, Triangle 10, Cross 8, Square 2, R2 7 |
| Executable: the options screen (`D_8008CACC` entry 0x26) and its two help texts | | 3 | L1 3, R1 3 |
| Executable: the lock-on notice | | 1 | R2 1 |
| **All** | | **25** | **39**; L2 0 |

| Claim | Where | Read as |
|---|---|---|
| Every one of the 39 uses is a button prompt (tutorial "Instructions" boxes, the name-entry and amount-entry help, the mini-game rules, the options screen's Turn line and the lock-on notice). None uses Circle or Cross as a right/wrong mark. | the 25 texts read locally | seen; proven |
| The texts also name controls **in words**: "Directional button" 18 times, and Start and Select by name. A glyph swap cannot change those. | word count over the decoded banks | data; proven (the count is of letter sequences, so it includes other uses of "start" and "select") |
| **No button glyph is chosen at run time.** The text commands that write into a text at run time write only the cursor `0x60`, the blank advance `0xED`, the filler `0xC6`, digits and name characters; the name-entry character set and the weapon-text templates hold no button code. | `src/main/game_800485E4.c:5375`, `:5927`, `:6328`, `:7262`, `:7423`, `:6940`; `D_8008D0AC` and the `0xD1` templates decoded | C + data; proven for the handlers read; the ones not read in full (Evidence) are a hypothesis |
| **The game's button-layout option changes no glyph.** The option is Game_work +0x54 (text variable 2 of `D_8008D0D4`). The options screen shows both choices of the Turn line at all times and only shades the inactive one by that variable (`0xAE` commands); the two help texts are picked by the cursor, not built. So the L1 and R1 pictures there are fixed labels of the two choices. No bank text tests variable 2. | options text decoded (commands only); `src/main/game_800485E4.c:5944`, `:5850`; `src/main/game_8005ECE0.c:1008` to `:1019` | data + C; proven |
| The START menu's pad-layout screen draws its buttons through that same text. The one texture it loads with it (`SUB_KEY.BIN`: item icons) has no button picture. | `src/main/game_8005ECE0.c:1013` to `:1019`; local rendering | C + seen; proven |
| Button pictures painted into other textures (title art, HUD, shop or map graphics) and texts stored inside overlay code units were **not searched** (1,851 texture records). | | gap; an implementation task checks it by playing with the swap on |

### Read-back and rewrites

| Claim | Where | Read as |
|---|---|---|
| Of 1,982 upload rectangles in all 205 archives (every image and CLUT record type), only the two font files touch the font page's rectangle. | manifest census | data; proven |
| The game code calls only `LoadImage`, and only from the archive reader and the LOGO program. It never calls `StoreImage`, `MoveImage`, `ClearImage`, `LoadClut` or `LoadTPage` (C and the remaining assembly). So the font page is never read back, moved or cleared. | `grep` over `src/` and the local disassembly | C + asm; proven |
| Coloured glyphs do not swap palettes: the colour picks one of the 16 fixed CLUTs inside the page. Nothing writes those CLUT rows after the upload. | `src/main/game_800485E4.c:4936`; rows above | C + data; proven |
| Drawing into the page with a draw area set over it was not searched for; the game's draw areas seen are the screen and window rectangles. | `src/main/game_800485E4.c:4906` to `:4955` | hypothesis |
| On PC, `LoadImage` sends the rectangle and the words to the software GPU's port (`gpu_soft_gp0`), which keeps the one 1024x512 VRAM; sprites sample that VRAM when drawn. `gpu_soft_vram_hash()` hashes it for comparisons. | `src/pc/psyq/libgpu.c:211` to `:240`; `src/pc/gpu/gpu_soft.h:62` to `:68` | C; proven |

## Options

In all of them the picture shown for a glyph is decided by the binding layer of [controls.md](controls.md): the glyph
names a PS1 button (Cross, R2, ...); the layer says which host input that PS1 button is bound to on the device in use;
the picture is that input's picture in the chosen scheme. With default bindings the PlayStation scheme therefore shows
exactly today's pictures, the Xbox scheme shows A where the text has Cross (the same position on the pad), and Switch
shows B. If the player rebinds, the picture follows the binding.

### A. Swap the eight cells in the font page (the controls study's G1)

- **What the player sees:** the same text boxes with the eight button cells redrawn for the scheme: letters in circles
  for Xbox and Switch face buttons, two-letter caps (LB, RT, ZL, ...) for shoulders in the style of today's L1/R2 cells,
  and for the keyboard a 12x12 key cap with one or two characters (Z, 7, Sp, En, an arrow, M1 for a mouse button).
  Pictures take the text's colour and shade, as letters do.
- **Width:** unchanged. Every button cell already advances the pen by 12, so no line moves, no box grows, and the
  authored line breaks stay right. A key name longer than two characters is abbreviated; that is this option's limit.
- **What it touches:** `src/pc/` only. The PC layer notices an upload that covers the font page (by rectangle, so
  `FONT.BIN` is covered too), keeps a copy of the eight original cells, and writes the cells for the current scheme into
  VRAM. It writes again when the scheme, a binding or the device in use changes. **No line of game C and no `PC_HOOK`.**
  For the PlayStation scheme it only moves the game's own cells (already in VRAM from the player's disc) to the bound
  positions, so that scheme ships no face or shoulder art.
- **PS1-side effect:** none; nothing outside `src/pc/` changes (`make check`).
- **1.0-mode guarantee:** with the option off the layer writes nothing; VRAM is byte-equal to today's
  (`gpu_soft_vram_hash`). With the option on, game memory is still untouched: only 8 x 12 x 12 texels of VRAM differ.
- **Size:** 4 to 5 coder-days (the upload watch, the cell writer, the scheme and binding lookup, tests: VRAM equal when
  off, only the eight cells differ when on, a picture test of one tutorial box per scheme) plus the art.
- **Risks:** low. Short key labels may be unclear for unusual keys. The glyph art is 12x12 in three shades even under a
  high-resolution renderer ([renderer.md](renderer.md)), like the rest of the font. A renderer that caches textures must
  refresh the page after a swap.

### B. Wide pictures in the free part of the font page, through one hook at the glyph draw

- **What the player sees:** as A, but a keyboard key can show its full name (Space, Enter, LShift) in a wider cap.
- **How:** the PC layer composes the wide pictures into the empty rows 7 to 19 of the font page (260 free cells; a name
  can be built from the game's own letter cells, so it matches the font). A `PC_HOOK` in the glyph branch
  (`src/main/game_800485E4.c:4923`) changes the game's own sprite for a button code: its `u0`, `v0` and `w`, and the pen
  advance. It stays one sprite in the same place of the same ordering table with the game's colour and shade, so fades,
  layers and window order behave as for any glyph. The picture must stay in this page because all glyphs of a window
  share one draw mode.
- **Width:** the pen advance becomes the picture's width, so the rest of the line moves right. Line breaks are authored
  in the text, and glyphs are not clipped to the window, so a long name can run past the box edge. With only 25 texts a
  tool measures the free width of each of the 39 places once; the layer falls back to the short cap of option A where the
  name does not fit. The box size never changes.
- **What it touches:** `src/pc/` and one `PC_HOOK` line in `Moji_run_windows` (on `mml1-2.0` only, plan part 5a).
- **PS1-side effect:** none: `PC_HOOK` is PC-only, and that function's C body is not in the PS1 build at all today (it
  is behind `NON_MATCHING`; the PS1 build uses the assembly). `make check` proves it.
- **1.0-mode guarantee:** option off: the hook returns at once and nothing is written to VRAM. Option on: the window
  record's pen position can differ within a line (game memory), so state comparisons run with the option off.
- **Size:** A plus 4 to 5 coder-days (hook, composer, fit tool and its table, tests).
- **Risks:** medium: layout drift where a name is wide; a later text using a button glyph inside a counted field.

### C. Draw the pictures in the overlay layer

- **What the player sees:** sharp pictures of any size and colour over the text box ([renderer.md](renderer.md), "O. The
  overlay layer").
- **How:** a hook at the glyph draw records position, colour and window; the overlay draws the picture after the frame.
- **Width:** as B (the pen advance must change for wide names), with the same fit problem.
- **PS1-side effect:** none. **1.0-mode guarantee:** overlay off, hook returns at once.
- **Size:** 6 to 8 coder-days. **Risks:** high for text boxes: the overlay is drawn last, so a picture stays visible over
  a fade, a closing window or anything the game draws above the text, and it does not scroll or clip with the box.
- **Where C is right:** the hold-to-skip prompt ([cutscene-skip.md](cutscene-skip.md), decided: bottom right, above the
  timer). That prompt is already an overlay element, so its OK picture is drawn there, from the same binding lookup
  (the input bound to OK), in a larger size inside the ring. This is part of the prompt's own task, not of A or B.

## Art

- **Font-page cells (A and B), 12x12, three shades, ours:** shared by all schemes: four d-pad directions and two stick
  clicks (6). PlayStation: Start and Select (2); its face and shoulder pictures are the game's own cells, moved, never
  shipped. Xbox: A, B, X, Y, LB, LT, RB, RT, Menu, View (10). Switch: A, B, X, Y, L, ZL, R, ZR, Plus, Minus (10).
  **About 28 cells.** Inputs outside the set show a neutral cap with a number.
- **Keyboard and mouse:** not one picture per key. One key-cap frame and a tiny font of our own (about 45 characters of
  4x6: letters, digits, a few signs and arrows) composed at run time, with a table of abbreviations for named keys.
  Option B instead builds full names from the game's own letter cells in VRAM and needs no key art.
- **Overlay size (the skip prompt):** the same shapes drawn by code at the output resolution (a ring or rounded box and
  one or two characters from the overlay's text module): no bitmap set.
- **Ownership:** every shipped pixel is drawn for this project (README: "new glyph art must be our own"). Nothing is
  copied from the game's font page, from a console maker's button art or from a third-party icon pack; the art lives as
  small arrays in `src/pc/`. The game's own cells are only moved inside the player's VRAM.
- **Platform marks:** `docs/legal.md` says nothing about trademarks or platform marks (its lists cover game data, SDK
  files, BIOS images and third-party code). Letters such as A/B/X/Y and LB/RT are plain descriptions of buttons; the
  PlayStation shapes on screen are the game's own. Console logos, the Xbox sphere, the PlayStation and Nintendo
  home-button marks and vendor colour schemes are assumed **not** allowed and are not in the set. See question 3.

## Recommendation

**Option A first, as its own task after the binding layer of the controls study; the skip prompt's OK picture in the
overlay (C) as part of the prompt task; option B only if the user wants full key names.**

Why A: within what it inspected, the census answers the risks the controls study listed; it does not remove them until
the prerequisites below are checked. In the inspected text banks and executable tables the pictures are only these eight
single cells, all already 12 wide, used 39 times; nothing in the command handlers read in full picks them at run time;
among the archive uploads the page has two sources (the two font files), is uploaded at known moments, and the game code
never reads it back. A needs no game-code line at all, cannot move text and is trivially off in 1.0 mode. Its one
weakness, short key labels, affects only keyboard players in the 25 texts found, and B can be added later on the same
lookup and art.

Order: (1) binding layer and the OK binding (controls study); (2) option A with the PlayStation moves and the Xbox and
Switch cells; (3) key caps; (4) optionally B. About 5 to 7 coder-days for 2 and 3 with the art, 4 to 5 more for B.

What would change it: a button picture found painted in another texture (the unsearched gap, prerequisite 4) would need
its own cell or texture patch; a wish for coloured buttons cannot be met in the font page (its colours are the text's)
and would need C.

## Prerequisites before implementation

The census has limits, each stated in "How it works today". The implementation task for option A checks these first;
until then each is an open risk, not a settled one.

1. **Is `FONT.BIN` ever requested?** Check: every request to the disc queue whose file number is not a constant (file
   numbers read from tables, in the main program and the overlays) for file 24, and what the second font holds at codes
   `0x54` to `0x5B`. Where: the callers of the `Cd_enqueue_*` functions in `src/` and the remaining assembly, and the
   file-number tables they read. Why: "unused on US" is a hypothesis. The cell swap watches the rectangle, so it would
   see that upload too, but the second font differs in 126 of the 132 glyph cells: the eight codes may be other glyphs
   there, and the swap would then overwrite real letters and the PlayStation scheme would move the wrong cells.
2. **The text command handlers not read in full.** Check: each handler of the two command tables (`D_8008A91C`,
   `D_8008AAC4`) that the Evidence section does not name as read: that it draws no textured sprite of its own and writes
   no byte `0x54` to `0x5B` into a text at run time. Where: `src/main/game_800485E4.c`; six `Moji` functions there are
   FUNCTIONAL, so those are read against the assembly as well. Why: a button code chosen at run time may already follow
   a game setting, which the binding lookup would then map a second time, and a picture drawn outside the eight cells
   would not be swapped at all.
3. **Texts stored inside overlay code units.** Check: run the census walker over the text data of each overlay (stage
   overlays, LOGO, SUPPORT), not only the `.MSG` banks and the executable's tables. Where: the overlays' data sections
   in the local build. Why: the swap changes the eight cells for every text that draws them. A use that is not a button
   prompt (a mark, a decoration) would change wrongly, and the counts of 39 uses in 25 texts, which size the tests and
   option B's fit table, would be too low.
4. **Button pictures painted into other textures.** Check: the texture records of the title, HUD, menu, shop and map
   graphics (1,851 records, not searched), by viewing them locally or by playing with the swap on. Where: the local
   extract. Why: the cell swap cannot reach a picture outside the font page; each one found needs its own texture patch,
   or stays a PlayStation picture beside swapped text.
5. **Drawing into the font page.** Check: every draw-environment and draw-area set-up for a rectangle that meets VRAM
   x 960 to 1023, y 256 to 511. Where: `src/` outside `src/pc/` (the callers of `PutDrawEnv` and `SetDefDrawEnv`, any
   draw-area primitive) and the remaining assembly. Why: only uploads were counted; a primitive drawn into the page
   would change cells with no upload for the PC layer to notice, so swapped cells could be overwritten or the saved
   originals be stale.

## Open questions for the user

1. **Keyboard labels:** short key caps in a fixed 12x12 cell (recommended, option A), or full key names that may shift
   the rest of the line (option B, about a week more)?
2. **Which device's pictures show:** recommended: the scheme option has PlayStation, Xbox, Switch and Auto (Auto follows
   the connected pad's type), and the text switches to key caps when the last input came from the keyboard or mouse.
   Alternative: a fixed choice that never switches by itself.
3. **Platform marks:** recommended: letters and plain shapes only, no vendor logo or colour scheme, and one sentence in
   `docs/legal.md` saying so (button letters describe the player's controller; no console maker's artwork or logo is
   shipped). Is that the wanted rule?
4. **Controls named in words** ("Directional button", Start, Select): recommended: leave the sentences as they are in
   2.0's first version; a later text-patch table could reword them for keyboard players.
5. **The 2.0 control scheme changes what some buttons do** (mouse turning, run-and-shoot), but the tutorial sentences
   still describe the 1.0 actions. Recommended: accept for now, list the affected texts when the scheme is
   built, and decide then.
6. **The game's PlayStation pictures after a rebind:** recommended: show the picture of the button actually bound (so a
   swapped Cross and Circle show swapped); alternative: the PlayStation scheme never changes a picture.

## Evidence

Run read-only in the lane tree `swfix` at `dcf1500097`; `git diff --stat mml1-2.0 HEAD -- <the cited files>` printed
nothing. Scratch scripts and renderings lived under `~/.cache/mml-tmp/design2glyph1` and were deleted; nothing from the
disc is committed.

- `tools/bootflow.py --files`: `KAIFONT.BIN` is file 30, `FONT.BIN` file 24, `SUB_KEY.BIN` file 204.
- The manifests of the local extract (`tools/mmlarc.py unpack` output): `KAIFONT.BIN` is one type-3 record at x 960,
  y 256, 2 x 8 blocks, 32,768 bytes. A script rebuilt the page from the 32x32 blocks and rendered it for viewing; the
  button row, the empty rows 7 to 19, the 8x8 strip and the CLUT rows were read off that rendering.
- A script decoded from `build/us/ROCK_NEO.EXE`: the width table (the eight button codes: 12 each), the two command
  tables by handler name (106 codes, `0x84` to `0xED`), the 16 CLUT ids of `D_80097F30` (and their second copy,
  `Debug_text_cluts`), the text variable table `D_8008D0D4` (entry 2 = Game_work +0x54), the text pointer tables
  `0x8008CAC8` to `0x8008CE90` (241 pointers, 237 distinct texts), the name-entry character set.
- The walker: per-command lengths from the draw handlers read in C (`Moji_draw_skip*` and 38 named handlers). Result:
  129 bank chunks, 55 distinct banks, 7,398 texts, 0 walks ending off a text boundary, 32 button glyphs in 21 texts;
  executable: 237 texts, 0 off-boundary, 7 button glyphs in 4 texts; raw byte count of the eight codes in the banks 200.
- The 25 texts were decoded and read locally to classify each use; word counts over all banks: "directional" 18,
  "button" 51, "start" 45, "select" 13.
- Upload census over all 205 manifests: 1,982 rectangles (record types 1, 3, 4, 9, 10, images and CLUTs); two overlap
  the font page, both font files. The two font payloads differ in 126 of the 132 glyph cells and not in the strip or the
  CLUT rows.
- `grep` for `StoreImage`, `MoveImage`, `LoadImage`, `ClearImage`, `LoadClut`, `LoadTPage` in `src/` (outside `src/pc/`)
  and the local disassembly: `LoadImage` only, in `Cd_state_read_chunks`, the LOGO program and the library itself.
- Read in C: the glyph branch and the end of `Moji_run_windows`, `Moji_work_reset`, the type-3 path of
  `Cd_state_read_chunks`, `Debug_draw_text`'s glyph branch, `Start_pad_layout_step`, the choice-cursor and number draw
  handlers, `Moji_draw_AE_var_shade`, `Moji_cmd_BF_jump`, `Moji_cmd_93_sub`, the PC `LoadImage` / `StoreImage` /
  `MoveImage`, the VRAM part of `src/pc/gpu/gpu_soft.h`. `docs/legal.md` was read whole for marks: none mentioned.
- Not done: no build, test or MJS job (nothing here is measured at run time); no search of the other textures for
  painted button pictures; of the 106 text commands only the handlers named above were read in full (the rest by name and length; six of the
  file's `Moji` functions are FUNCTIONAL, so their C is not yet byte-matching).
