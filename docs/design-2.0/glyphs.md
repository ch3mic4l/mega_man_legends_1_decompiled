# 2.0 design study 5: button pictures in text boxes

The original US study used `3b9515cf69`. The prerequisite audit uses `9997f8d6fb` and the names in docs/naming.
The controls.button_pictures row applies immediately (auto for a player, shapes in a developer run; ybax and xaby).
The developer switch `--glyphs off|auto|YBAX|XABY|△○×□` overrides startup for comparisons.
With no input the page stays original. Scripted presses count as pad input.
See [controls.md](controls.md) for bindings. Auto uses shapes for an unknown or absent pad. Keyboard and
mouse activity select written names in every enabled layout. Mouse actions without a mouse binding
use their keyboard binding.

## Decision of 24 December 2026

The original caps were hard to read in the instructions. We adopted option B. The overlay font
supplies the game's letters and extra punctuation. The eight names occupy eight 12-pixel rows
of the watched font page at u = 0..239, v = 84..179. Five more rows through v = 239 hold narrow
letters. Changing device or binding rebuilds the strips. Returning to a pad clears them.

| Width available per strip | Text used by key_names.c |
| --- | --- |
| 116 pixels | SDL key name (Enter for Return), Left click, Middle click, Right click, Side 1/2, Mouse 6..32 or Wheel up/down |
| 76 pixels | Brief names (`pc_bind_names` in input/input.c, which the Key bindings page shows too), including L Shift, KP Enter, PgDn, R-click and Whl up/down. Unlisted names retain their spelling. |
| 48 pixels | Tight names such as LShft, KPEnt, RMB, M10 or Whl up/dn |

Each width includes a pixel on either side. An overlong legend leaves its strip empty.
Try the next shorter spelling before narrowing any ordinary letters. Only the fourth
layout uses two-thirds width for prose, retaining the brightest ink where columns meet.
Key names always use the original glyph widths.
All three forms use the same 12-pixel height. The first form that fits the line wins. At the Turn
choice the first five cells are reserved for the cursor and label. The Options heading can put
long names above the title. When one click presses both shoulders the heading gives separate
page controls because the menu ignores simultaneous presses.

The hook measures ahead from the first sprite in each line, including letters that
the game has yet to reveal. It applies the layout to just the visible sprites and
flushes the last line at the end of the window.
This keeps script coordinates, colour changes, command timing and packet counts intact.
The US fixture decodes the 25 messages with buttons and tests their 35 rows against the font.

## Sharp pictures (1 January 2027)

The user with an Xbox-style gamepad at 4x: "the xbox buttons in the text boxes are still hard to read". The cells were a light ring with a dark
letter of 4 x 6 pixels inside it on a dark box: page texel 3, which the letters used, is the shadow colour of every colour set, 1 the bright one.

**High resolution renderer, drawn larger than the game's size.** Where the game draws one of our cells, the renderer draws our own picture of the
same place and size from `src/pc/features/glyph_art.c`, made at the scale in use. `glyphs.c` tells the renderer which cells of the font page have
one (`vkback_pictures`), each time the page's pictures change and when they leave it. `gpu_vk.c` (`sharp_sprite`) takes a textured rectangle for a
picture only if it is the whole cell, opaque, unflipped, 4-bit, from that page and in one of its sixteen colour sets. It is drawn in the cell's
place in the command order, so what the game draws later covers it, and its brightness is multiplied by the sprite's colour as a letter's is.
The pass at the game's own size still draws the cell. VRAM, what the game reads back and the packets are therefore as before.

| Picture | Look |
| --- | --- |
| A, B, X, Y | A filled disc, A green, B red, X blue, Y yellow, with a bold letter and a dark rim. The colour follows the letter in both layouts. |
| Circle, Triangle, Cross, Square | The shape in red, green, blue or pink on a dark disc with a light rim. |
| Shoulders, stick buttons, arrows, menu buttons | A light cap with dark letters and a dark rim. |
| Names of keys and mouse buttons | The name on a light cap as wide as the strip the line was laid out with. |

**The window's own layer.** The heading of the Options screen (LT, RT), its Button pictures row, the shapes on the Key bindings page and the
button of the Skip prompt are drawn by `src/pc/features/overlay/` in the window's pixels, with both renderers. They take the same pictures, made at
eight pixels to one of the game's and averaged down. `--glyphs off` leaves them the font page's cells.

**Original renderer, and High at 1x.** The cells themselves are a bright disc or cap without a ring, and the letter is cut out of it in the
shadow colour: 6 x 8 pixels, two wide in the stroke, for the four round buttons; 4 x 8 for each letter of a pair. The console's four shapes
and the names of keys stay the game's own pixels there.

`--glyphs off` draws exactly the game's cells. Tests: `tests/pc_glyph_draw.c` (the card, each scale), `tests/test_pc_glyph_pictures.py`
(the art), `tests/pc_glyphs.c` (the cells and what the renderer is told). Pictures of the game's own boxes: `tools/pc/glyph_shots.py`.

## Summary

1. **Eight glyph codes are button pictures:** `0x54` Circle, `0x55` Triangle, `0x56` Cross, `0x57` Square, `0x58` L1,
   `0x59` L2, `0x5A` R1, `0x5B` R2. Each is one full 12x12 cell with a pen advance of 12. There is no picture for Start,
   Select, the d-pad or a stick: the texts spell those in words.
2. **They are rare in the texts inspected:** 39 uses in 25 texts (32 in the 7,398 texts of the 55 text banks on disc, 7
   in the 238 texts of the executable's text tables; US version). L2 is never used there; L1 and R1 only on the options
   screen. Each use is a button prompt. These counts are for distinct stored texts, independent of call frequency.
3. **Only two font files overlap the page** in 1,982 uploads from 205 archives. Restrict swaps to the known
   KAIFONT page. The prerequisite audit below separates what we can prove from the remaining coverage gaps.
4. **Initially recommended:** swap the eight cells in the font page from the PC layer (controls option G1, here option A): no line of
   game C changes, the text layout stays the game's, and the △○×□ pictures need no art of ours. Keyboard keys showed
   as short key caps; **superseded on 2026-12-24** by option B (written key names, "Decision of 24 December 2026" above).
5. **Art** uses original plain shapes and letters without vendor logos. Since 1 January 2027 the sharp pictures have the buttons' usual colours, as the
   user asked ("Sharp pictures" above).

## How it works today

"C" = read in the decompiled C; "data" = decoded from the built executable or the local disc extract by a throwaway script
(the facts are kept, the bytes are not); "seen" = looked at on a local rendering that was deleted afterwards; "doc" =
taken from a project document. The audit below qualifies the earlier evidence.

### The font page and its upload

| Claim | Where | Read as |
|---|---|---|
| A text byte below `0x84` is drawn as one 12x12 sprite from the font page: cell column = byte % 21, row = byte / 21, colour set through `Moji_colour_cluts[colour]`, then the pen moves by `Moji_glyph_advances[byte]`. All glyphs of a window share one draw mode: texture page (0x3C0, 0x100), 4 bits per texel. | `src/main/collide_moji_hud.c:4734` to `:4754`, `:4780` | C; proven |
| The font page comes from the disc file `KAIFONT.BIN` (file 30 of the file table): one record of type 3, uploaded to VRAM x 960, y 256 as 2 x 8 blocks of 32x32 words (64 x 256 words = 256 x 256 texels), one `LoadImage` per block. | `docs/boot-flow.md:262`; the archive's manifest (`tools/mmlarc.py`); `src/main/cd_loader.c:2634`, `:2802` to `:2813` | doc + data + C; proven |
| The request is made by `Moji_work_reset` (`Cd_enqueue_6(0x1E)`), which the game reset calls: the page is uploaded again at every reset, not only at boot. | `src/main/collide_moji_hud.c:4502` to `:4506`; `src/main/game.c:836` | C; proven |
| The page holds 126 non-empty glyph cells in rows 0 to 6 (codes 0 to 0x83). **Rows 7 to 19 (texel y 84 to 239, x below 240) are empty**: 260 free cells. | local decode of the file | data + seen; proven for the US file |
| Texel columns 240 to 255 hold a second, 8x8 font in two columns; the debug text drawer uses it (`u0 = 240 or 248`, draw mode `0x1F`, its own copy of the same CLUT ids, `Debug_text_cluts`). Column 20 of each glyph row overlaps it; those six codes (`0x14`, `0x29`, `0x3E`, `0x53`, `0x68`, `0x7D`) have width 1 and no text uses them. | `src/main/world_draw.c:57`, `:165` to `:180`; width table and census | C + data; proven |
| The 16 colour sets are CLUTs inside the page itself: VRAM x 960 to 1023, y 508 to 511 (the last four texel rows of the upload). Glyph cells use only texel values 0 to 3. | `Moji_colour_cluts` decoded; value histogram of the glyph area | data; proven |
| A second file, `FONT.BIN` (file 24), targets the same rectangle with a different font (416 non-empty cells). | See prerequisite 1. | data |

### Which codes are button pictures

| Claim | Where | Read as |
|---|---|---|
| Row 4 of the page starts with the eight button pictures: codes `0x54` Circle, `0x55` Triangle, `0x56` Cross, `0x57` Square, `0x58` L1, `0x59` L2, `0x5A` R1, `0x5B` R2. Their width-table entries are all 12 (21 of the 132 codes have width 12). | local rendering; `Moji_glyph_advances` decoded | seen + data; proven |
| No cell shows Start, Select, a d-pad direction or a stick. Code `0x60` is the menu cursor (a pointer), code `0x61` a plus sign used in ordinary text (81 uses). | local rendering; census | seen + data; proven |
| The ordinary sprite path consumes one byte. Values 0x84 through 0xED dispatch commands. | `Moji_run_windows` and prerequisite 2 | C |

### Where they appear

`tools/glyph_census.py` walks each bounded text in draw order, using the length of each command from its draw handler. It ends
exactly on the next text's start for all 7,398 texts of the 55 distinct banks and all 238 texts of the executable's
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
| Executable: the options screen (`Moji_script_table` entry 0x26) and its two help texts | | 3 | L1 3, R1 3 |
| Executable: the lock-on notice | | 1 | R2 1 |
| **All** | | **25** | **39**; L2 0 |

| Claim | Where | Read as |
|---|---|---|
| Every one of the 39 uses is a button prompt (tutorial "Instructions" boxes, the name-entry and amount-entry help, the mini-game rules, the options screen's Turn line and the lock-on notice). None uses Circle or Cross as a right/wrong mark. | the 25 texts read locally | seen; proven |
| The texts also name controls **in words**: "Directional button" 18 times, and Start and Select by name. A glyph swap cannot change those. | word count over the decoded banks | data; proven (the count is of letter sequences, so it includes other uses of "start" and "select") |
| No binding-dependent button writer was found. Score names are copied without validating glyph values. | See prerequisite 2. | C |
| **The game's button-layout option changes no glyph.** The option is Game_work +0x54 (text variable 2 of `Moji_variable_addresses`). The options screen shows both choices of the Turn line at all times and only shades the inactive one by that variable (`0xAE` commands); the two help texts are picked by the cursor, not built. So the L1 and R1 pictures there are fixed labels of the two choices. No bank text tests variable 2. | options text decoded (commands only); `src/main/collide_moji_hud.c:5761`, `:5680`; `src/main/start_menu.c:1008` to `:1019` | data + C; proven |
| The START menu's pad-layout screen draws its buttons through that same text. The one texture it loads with it (`SUB_KEY.BIN`: item icons) has no button picture. | `src/main/start_menu.c:1013` to `:1019`; local rendering | C + seen; proven |

### Read-back and rewrites

| Claim | Where | Read as |
|---|---|---|
| Of 1,982 upload rectangles in all 205 archives (every image and CLUT record type), only the two font files touch the font page's rectangle. | manifest census | data; proven |
| The game code calls only `LoadImage`, and only from the archive reader and the LOGO program. It never calls `StoreImage`, `MoveImage`, `ClearImage`, `LoadClut` or `LoadTPage` (C and the remaining assembly). So the font page is never read back, moved or cleared. | `grep` over `src/` and the local disassembly | C + asm; proven |
| Coloured glyphs do not swap palettes: the colour picks one of the 16 fixed CLUTs inside the page. Nothing writes those CLUT rows after the upload. | `src/main/collide_moji_hud.c:4746`; rows above | C + data; proven |
| On PC, `LoadImage` sends the rectangle and the words to the software GPU's port (`gpu_soft_gp0`), which keeps the one 1024x512 VRAM; sprites sample that VRAM when drawn. `gpu_soft_vram_hash()` hashes it for comparisons. | `src/pc/psyq/libgpu.c:211` to `:240`; `src/pc/gpu/gpu_soft.h:62` to `:68` | C; proven |

## Options

In all of them the picture shown for a glyph is decided by the binding layer of [controls.md](controls.md): the glyph
names a PS1 button (Cross, R2, ...); the layer says which host input that PS1 button is bound to on the device in use;
the picture is that input's picture in the chosen scheme. With default bindings the △○×□ scheme therefore shows
exactly today's pictures, the YBAX scheme shows A where the text has Cross (the same position on the pad), and XABY
shows B. If the player rebinds, the picture follows the binding.

### A. Swap the eight cells in the font page (the controls study's G1)

- **What the player sees:** the same text boxes with the eight button cells redrawn for the scheme: letters in circles
  for YBAX and XABY face buttons, two-letter caps (LB, RT, ZL, ...) for shoulders in the style of today's L1/R2 cells,
  and for the keyboard a 12x12 key cap with one or two characters (Z, 7, Sp, En, an arrow, M1 for a mouse button).
  Pictures take the text's colour and shade, as letters do.
- **Width:** unchanged. Every button cell already advances the pen by 12, so no line moves, no box grows, and the
  authored line breaks stay right. A key name longer than two characters is abbreviated; that is this option's limit.
- **What it touches** is confined to the PC layer. Save originals after a complete KAIFONT upload. Invalidate
  on any overlapping write, including FONT. Only reapply on a recognized page. Write the replacement cells into
  VRAM. It writes again when the scheme, a binding or the device in use changes. **No line of game C and no `PC_HOOK`.**
  For the △○×□ scheme it only moves the game's own cells (already in VRAM from the player's disc) to the bound
  positions, so that scheme ships no face or shoulder art.
- **PS1-side effect:** none; nothing outside `src/pc/` changes (`make check`).
- **When disabled:** with the option off the layer writes nothing; VRAM is byte-equal to today's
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
  (`src/main/collide_moji_hud.c:4734`) changes the game's own sprite for a button code: its `u0`, `v0` and `w`, and the pen
  advance. It stays one sprite in the same place of the same ordering table with the game's colour and shade, so fades,
  layers and window order behave as for any glyph. The picture must stay in this page because all glyphs of a window
  share one draw mode.
- **Width:** the pen advance becomes the picture's width, so the rest of the line moves right. Line breaks are authored
  in the text, and glyphs are not clipped to the window, so a long name can run past the box edge. With only 25 texts a
  tool measures the free width of each of the 39 places once; the layer falls back to the short cap of option A where the
  name does not fit. The box size never changes.
- **What it touches:** `src/pc/` and one `PC_HOOK` line in `Moji_run_windows` (on `mml1-2.0` only, plan part 5a).
- **PS1-side effect** is expected to be zero. Use only a PC-only hook and verify with `make check`.
- **When disabled:** option off: the hook returns at once and nothing is written to VRAM. Option on: the window
  record's pen position can differ within a line (game memory), so state comparisons run with the option off.
- **Size:** A plus 4 to 5 coder-days (hook, composer, fit tool and its table, tests).
- **Risks:** medium: layout drift where a name is wide; a later text using a button glyph inside a counted field.

### C. Draw the pictures in the overlay layer

- **What the player sees:** sharp pictures of any size and colour over the text box ([renderer.md](renderer.md), "O. The
  overlay layer").
- **How:** a hook at the glyph draw records position, colour and window; the overlay draws the picture after the frame.
- **Width:** as B (the pen advance must change for wide names), with the same fit problem.
- **PS1-side effect:** none. **When disabled:** overlay off, hook returns at once.
- **Size:** 6 to 8 coder-days. **Risks:** high for text boxes: the overlay is drawn last, so a picture stays visible over
  a fade, a closing window or anything the game draws above the text, and it does not scroll or clip with the box.
- **Where C is right:** the hold-to-skip prompt ([cutscene-skip.md](cutscene-skip.md), decided: bottom right, above the
  timer). That prompt is already an overlay element, so its OK picture is drawn there, from the same binding lookup
  (the input bound to OK), in a larger size inside the ring. This is part of the prompt's own task, not of A or B.

## Art

- **Font-page cells (A and B), 12x12, three shades, ours:** shared by all schemes: four d-pad directions and two stick
  clicks (6). △○×□: Start and Select (2); its face and shoulder pictures are the game's own cells, moved, never
  shipped. YBAX: A, B, X, Y, LB, LT, RB, RT, Menu, View (10). XABY: A, B, X, Y, L, ZL, R, ZR, Plus, Minus (10).
  **About 28 cells.** Inputs outside the set show a neutral cap with a number.
- **Keyboard and mouse:** not one picture per key. One key-cap frame and a tiny font of our own (about 45 characters of
  4x6: letters, digits, a few signs and arrows) composed at run time, with a table of abbreviations for named keys.
  Option B instead builds full names from the game's own letter cells in VRAM and needs no key art.
- **Overlay size (the skip prompt):** the same shapes drawn by code at the output resolution (a ring or rounded box and
  one or two characters from the overlay's text module): no bitmap set.
- **Ownership:** every shipped pixel is drawn for this project (README: "new glyph art must be our own"). Nothing is
  copied from the game's font page, from a console maker's button art or from a third-party icon pack; the art lives as
  small arrays in `src/pc/features/`. The game's own cells are only moved inside the player's VRAM.
- Use letters and plain shapes only. Exclude vendor marks and colour schemes.

## Recommendation

**Option A first, as its own task after the binding layer of the controls study; the skip prompt's OK picture in the
overlay (C) as part of the prompt task; option B only if the user wants full key names.**

All eight cells already advance 12 pixels. Option A preserves line breaks and can be disabled without changing
game C. Build the binding layer first, then the shape and letter layouts and key caps. Allow 5 to 7 coder-days
including the art, and 4 to 5 more for optional wide names.

What would change it: a button picture found painted in another texture (prerequisite 4) would need
its own cell or texture patch; a wish for coloured buttons cannot be met in the font page (its colours are the text's)
and would need C.

## Original evidence with corrected executable counts

Run read-only in the lane tree `swfix` at `dcf1500097`; `git diff --stat mml1-2.0 HEAD -- <the cited files>` printed
nothing. Scratch scripts and renderings lived under `~/.cache/mml-tmp/design2glyph1` and were deleted; nothing from the
disc is committed.

- `tools/bootflow.py --files`: `KAIFONT.BIN` is file 30, `FONT.BIN` file 24, `SUB_KEY.BIN` file 204.
- The manifests of the local extract (`tools/mmlarc.py unpack` output): `KAIFONT.BIN` is one type-3 record at x 960,
  y 256, 2 x 8 blocks, 32,768 bytes. A script rebuilt the page from the 32x32 blocks and rendered it for viewing; the
  button row, the empty rows 7 to 19, the 8x8 strip and the CLUT rows were read off that rendering.
- A script decoded from `build/us/ROCK_NEO.EXE`: the width table (the eight button codes: 12 each), the two command
  tables by handler name (106 codes, `0x84` to `0xED`), the 16 CLUT ids of `Moji_colour_cluts` (and their second copy,
  `Debug_text_cluts`), the text variable table `Moji_variable_addresses` (entry 2 = Game_work +0x54), the text pointer tables
  `0x8008CAC8` to `0x8008CE90` (242 pointers, 238 distinct texts, corrected below), the name-entry character set.
- The walker: per-command lengths from the draw handlers read in C (`Moji_draw_skip*` and 38 named handlers). Result:
  129 bank chunks, 55 distinct banks, 7,398 texts, 0 walks ending off a text boundary, 32 button glyphs in 21 texts;
  executable: 238 texts, 0 off-boundary, 7 button glyphs in 4 texts; raw byte count of the eight codes in the banks 200.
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

## Decisions for the first release of this option

The user's answers are CTL-Q6 (2026-12-06: the entries are the layouts themselves, no console maker's name in anything the
player sees, key caps for keys, our own art) and the six glyph questions of 2026-12-02 (the study's recommendations).

The layout entries are **YBAX**, **XABY**, **△○×□** and **Auto**, in the row `Button pictures` on the Controls page of the
game's own Options screen. Read each four-symbol label clockwise
from the top button. Auto follows the connected pad type. After a rebind show the actual bound input.
The first implementation used 12×12 key caps, superseded by the December decision above.
Keep Start, Select and directional wording unchanged. The default for players is **Auto** (changed from △○×□ on 2026-12-24; developer runs keep △○×□, `src/pc/features/options/option_table.c:79-80`).

## Prerequisites before implementation

### 1. Is FONT.BIN requested? Open

No literal request for file 24 turned up. In `src/main/game_states.c` the local file selection is CE/CF
(hex) and the conditional load is 21/23. Five direct `Stage_queue_sound_entry` calls pass
60, B6, BC, BD and C0. `title_sequence.c` requests BF directly. In contrast, the 8F
message operand and chunk requests (e.g. st04, st06 and st0d) pass **chunk ids**. In `cd_loader.c`,
`Cd_enqueue_4_id` uses bits 28–29 to select a `Cd_chunk_file_tables` row and bits 16–27 as its index.
A low halfword of 24 would select a record within that file. Kind 7 positions the drive.
The three selectors 0, 1 and 2 point to 0x80088F04, 0x80088F94 and 0x80088F94.
Selector 3 would read into `Scene_idle_stage_hooks`. Do not infer a fourth list from the mask.

The other variable file sources are `Stage_sound_banks` (first halfword and entry + 1, updated by
`Stage_refresh_entry_tables`), the three player sound arrays in `stage_sounds.c`, the two- and three-page
lists in `island_map_debug.c`, and `St00_disc_cue_cd_requests` indexed by the signed track byte in
`st00/ruin_objects.c`. The 18 halfwords starting at 0x80089200 exclude 24, as do the five
at 0x8008DB28 (33–37 decimal) and the nine cue words at st00 offset 0x1CCC0 (0–12).
All 38 words from the start of the chunk lists to the selector table exclude 24. So do the
31 source ranges of `Stage_halfword_copies` (including stage 26's copy to 0x80099B58) and the
setup overrides in `stage_sounds.c`. The initial `Stage_sound_banks` lists and bounds on
dynamic indices remain unverified.

At codes 54 through 5B hex, FONT has 102, 94, 87, 100, 96, 98, 94 and 91 nonzero texels
respectively. None equals **any** KAIFONT button. Their character identities are still open.
Any FONT upload must invalidate the saved cells. Never patch it on rectangle alone.

### 2. Can a command draw or select another button? No separate drawer found, writes partly open

The labels in `docs/naming/main-80080000.md` are biased bases. `Moji_run_windows` indexes by the
whole byte, so the 106 parse slots start at 0x8008AB2C and the 106 draw slots at 0x8008ACD4.
The executable resolves to 81 distinct parse and 46 distinct draw functions. Both tables
have null slots 85/88/92/9E/AA/AB, with A3/B1/CF also null on the parse side.
The nine low 93 draw subcommands skip three bytes each.
In `src/main/collide_moji_hud.c` the texture sprite is in the below-0x84 branch (4740–4760).
The frame callbacks used by 84, 93 and A8 change draw mode but build flat or shaded quads
(`Moji_sub_0A_frame_flash`, `Moji_build_window_prims`, codes 28/38 hex). No separate button sprite
was found. Requests, calls, branches and returns select scripts or restore positions. Colour, motion,
wait, audio, payment, flag and camera operations do not emit glyphs.

The writes that matter are the choice markers (96/AD/B7/D7/DD, cursor or blank), number, timer and
price fields (including BA/C0/C5/CD/E7/E9 and the shared price drawer), CE name entry, CC copying three
score initials, and D1 copying an eight-byte weapon template after patching its value glyph. AC and AD
also write through the variable table. None implements a second binding lookup. CC truncates stored
halfwords without a glyph-range guard. A low byte of 0x54 there would draw Circle. Also,
`Moji_write_two_digits` relies on values below 100 and D1 indexes by a signed selection.
To rule out all runtime insertions, validate those producers and the score records on load.
There are zero button bytes among the ten digits at 0x8008D028, the 37 name characters
at 0x8008D0AC, the three eight-byte weapon templates at 0x80097FDC or the first eight
bytes at 0x8008AF3C containing the blank digits. E1 writes 0 or 3 before its command.
9F's wait indicator goes to `Debug_text_append` and the separate 8×8 font strip.

The old six-FUNCTIONAL warning predates the PS1-exact work. The message range has no remaining
INCLUDE_ASM. Compare the two bodies of `Moji_cmd_call_selected` to the original at 0x80057A24:
advance stack depth, save the next byte position, set the scene flag, reload the selection and
replace the parse pointer. CE now has one PS1-exact body. Its name and blink stores and B8's list
builder are distinct from sprite submission. A matching PS1 body alone says nothing about unchecked
input on PC.

### 3. Do overlays add texts? None confirmed, incomplete coverage

`Moji_start_stage_message` selects an entry at STAGE_MSG_DATA (0x80153000). SUPPORT uses
SUPPORT_TEXT (0x801E4000), outside its 0x801D8000–0x801DC7FF payload. Both refer to separately
loaded banks. `Moji_start_row_message` selects through the main script table. The direct slot calls
in st00, st03, st05, st08, st09, st0e, st10, st13, st14, st15, st19, st1a, st1b and st1d pass
main pointers or table entries.
A call in overlay code therefore need not add a text.

`tools/glyph_census.py` searches the complete overlay payloads including data, plus LOGO, for
adjacent u16 bank offsets and adjacent local absolute pointers bounding a window command. It walks
each candidate by command lengths, counting only glyph positions. Standalone scripts, windowless
subroutines and final entries without a following bound require separate call-site evidence. Treat
unparsed spans as unresolved. The signature requires x high byte 0 or 1, y high byte 0,
width 1–27 and height 1–20. This is a search filter and cannot establish a clip bound.

Across 31 stages, 12 SHL units, SUPPORT and LOGO, all 12 signatures lie in compiled
code at offset 3 modulo 4 (the high byte of an instruction). None lies in data.
Compare the file offsets below with the C and data starts in `config/splat.us.ovl.*.yaml`.
The 432 overlapping table hypotheses are **not** 432 texts. Of them, 430 fail the
walk. The two that parse (st1a offsets 15D40 and 16114) yield zero windows and zero buttons.

| Unit | Code interval, end excluded (hex) | Signature offsets (hex) | Bounded spans |
|---|---|---|---:|
| st06 | 4B4–21AD0 | D4B7, E5E3 | 134 |
| st07 | 48–52DC | 12B3, 1337, 1CF3, 1D3F | 20 |
| st19 | 55C–161D0 | 3A4F, 1284F | 116 |
| st1a | 6F8–2C358 | 117B3, 1535F, 15D53, 16127 | 162 |

The control walks 129 MSG chunks deduplicated to 55 payloads. In the executable, include
the word **at** 0x8008CE90. The 243 words from 0x8008CAC8 contain one scalar, 242 pointers
and 238 distinct starts (previously 237). Bound the last text at the table itself.
All 7,636 spans walk to their ends. The additional text adds no button. Retain the
39 uses in 25 texts as a tested minimum.

### 4. Are button cells painted elsewhere? No exact copies

The same tool reconstructs sector tiles in the order used by `Cd_state_read_chunks` cases 2 and 4.
It searches every pixel alignment at 4 and 8 bits per pixel, including across sector boundaries.
Exact matches require all twelve rows. Across 205 archives and 1,851 type-1 records there
were zero matches for the eight KAIFONT cells. Redrawn, scaled or palette-reindexed art
can escape this test. Check those visually before promising full coverage.

### 5. Can a primitive overwrite the page? No for the verified rectangles

The fixed environments cannot. `src/main/game.c` installs and submits two 320×240 buffers at
x = 0 and y = 0 or 256. `src/logo/main.c` uses the same origins with widths 320 or 640.
The four `SetDrawArea` sites in `collide_moji_hud.c` are the two restore rectangles
(`Moji_clip_rects`, `Map_view_draw_areas`), the message window and the map frame.
Both rectangle pairs at 0x80097F50 and 0x80098050 decode as 320×240 at (0,0) and (0,256).
The full map
has width 320. The sliding map starts at marker x + 6 with width 54, marker x at most 8.
Negative slide coordinates clamp to zero in `src/pc/psyq/libgpu.c` (area_tl/area_br).
The message rectangle comes from opcode 8C, with exclusive right edge x + 12 × width in cells.
It must be checked independently of the framebuffer because the GPU draw area replaces the prior
clip. The 3,467 bank windows end at or before x = 302 and the 79 executable windows at
or before x = 374, both below 960. No other draw-area setup turned up in the game C or
remaining assembly. This bound covers stored windows in the two controls. It leaves
unrecognized scripts and runtime changes to window operands open.

Reproduce after US extraction with `.venv/bin/python tools/glyph_census.py` in an MJS
game-data job. `tests/test_glyph_census.py` uses invented pointer and offset tables,
operand bytes that resemble buttons, short commands and a match straddling four tiles.
