# PC port: game ordering tables and primitive buffers (M6 task 7)

Moved out of `docs/pc-port.md` (size cap, m7-pcsplit); the text below is unchanged.

## Game ordering tables and primitive buffers

Where the game's own ordering tables (OT) and primitive buffers live, how big they are and when they are live (M6 task 7,
rounds `pcot r1` and `r2`). Tags: **[M]** measured: PCSX-Redux through `tools/pc/redux_otmap.py` (below), or a read of the built
ELF's data; **[S]** read from the code statically (objdump of the built ELFs, or the C source for LOGO; no execution);
**[A]** inferred, not decided by evidence (the assumption is stated where it is used). A base address read from a table is [M]; a
capacity or an end address derived from it is [A] unless a bound in the code gives it. Only addresses, sizes, counts and names
appear here.

**Scope of every measured claim.** One run: the boot smoke plays the first stage by itself (no input after the title and New Game
menu taps), `--frames 1200` (and `--frames 1800` where said). It says what happened in those frames, not what the game can do:
the other 30 stages, the SHL arm-weapon overlays and the SUPPORT overlay (pause menu) were not reached.

**Answer.** Every OT and primitive buffer the game uses today sits at a fixed PS1 address inside `ps1ram` (`.data`/`.bss`, or the
stage/support RAM window above the stage data), so `.psxprim` needs **nothing** today. The extents are small (below). Two earlier
pointers were wrong: `0x801F2000` and `0x8015BC00` are **not** OT or primitive buffers (below).

### The measurement tool

`.venv/bin/python tools/pc/redux_otmap.py [--frames N] [--timeout S] [--out DIR]` (needs `make disc` and `make redux`; `docs/commands.md`
has the command row): the boot smoke (`redux/boot_smoke.lua`: title, New Game menu, first stage, `--frames` live frames, headless,
interpreter, `nice -n 10`, own process group, timeout) with `redux/otmap_probe.lua` loaded through `MML_SMOKE_PROBE`. The probe is
passive: Exec breakpoints on `ClearOTag`, `ClearOTagR`, `AddPrim`, `DrawOTag`, `PutDrawEnv`, `PutDispEnv` (addresses from the ELF,
never literals), and at each `DrawOTag` it walks the 24-bit chain the GPU would walk. It records per phase (smoke state / word at
`0x80100000` / `Game_stage`) the distinct argument tuples, the 4 KiB pages the OT entries and primitives lie in, the address and length
of every primitive linked from below `0x80100000` (main's own data), tags, primitives and primitive bytes per frame, which OT each
of the eight small-OT slots links to, and the primitive write pointer (scratchpad `0x1F800070`) per buffer mode and double-buffer
index. Memory contents are never logged. The raw log goes to `build/pc/otmap/otmap.log`; a run counts only if the probe finished
cleanly (`docs/emulator.md`, "OT map probe").

The numbers in this section are two runs of the committed command, nothing else (no hand-driven input):

- `redux_otmap.py --frames 1200` (default, ~60 s): smoke PASS, title f1805, menu f2316, stage f2368. 4 phases carry frames: LOGO 141
  drawn frames, MENU 255, STAGE 23, LIVE 594 (a drawn frame is a `DrawOTag`; the game draws about every other vsync).
- `redux_otmap.py --frames 1800 --out build/pc/otmap-1800` (~70 s): the same, 894 LIVE frames; quoted only where it differs.

Pure-Python parts: `tests/test_redux_otmap.py`.

### Entry points and per-call-site buffers ([S] unless noted)

| Library function | Main call sites | Overlays | LOGO |
|---|---|---|---|
| `AddPrim` | 18, in 7 functions | none (open-coded) | none (open-coded `addPrim`) |
| `ClearOTagR` | 7, in 3 functions | none | none |
| `ClearOTag` | 0 | none | 2 |
| `DrawOTag` | 2, both in the frame loops | none | 1 |
| `PutDrawEnv` / `PutDispEnv` | 2 / 2 | none | 1 / 2 |
| `DrawSync` | 3 | none | 3 |
| `AddPrims`, `DrawPrim` | 0 | none | none |

**`AddPrim`, all 18 sites.** The primitive (`a1`) is the bump pointer in scratchpad `0x1F800070` in every one (loaded at the top of the
function, stored back at the end). The OT entry (`a0`) is a literal-based address, never an argument of the caller:

| Function | Sites | `a0` derived as | Target OT |
|---|---|---|---|
| `Title_draw_backdrop` | 1 | `0x800A4F50` + (scratch byte `0x1F800000` << 14) | **big OT**, entry 132 (byte `0x210`) of the current buffer |
| `Title_draw_backdrop` | 3 | `D_80098934` (the display-state pointer) + `0x8C` | small OT entry 7 (the head) |
| `Title_draw_backdrop` | 2 | `D_80098934` + `0x88` | small OT entry 6 |
| `Title_draw_lower_quads` | 2 | `D_80098934` + `0x78` | small OT entry 2 |
| `Title_menu_tabs_draw` | 5 | `D_80098934` + `0x78` | small OT entry 2 |
| `Game_over_draw` | 1 | `D_80098934` + `0x78` | small OT entry 2 |
| `Screen_curtain_draw` | 2 | `D_80098934` + `0x74` | small OT entry 1 |
| `func_800627D8`, `Island_map_marker_draw` | 1 + 1 | `D_80098934` + `0x78` | small OT entry 2 |

(Small-OT entry *i* is at display state + `0x70` + 4*i*.) Measured: the library `AddPrim` was met only in the MENU and STAGE phases
(48 + 10 and 170 calls), none in LIVE: the stage code links with open-coded math. **`ClearOTagR`, all 7 sites:** `Game_run_frame_loop`
(the frame loop) clears the small OT (`D_80098934` + `0x70`, n = 8), the big OT (`0x800A4D40` + (scratch byte << 14), n = 4096) and both
512-entry tables (`0x8009BF88` and `0x8009AE48` + (scratch byte << 11), n = 512); `Debug_draw_crash_screen` (the alternate loop) the small and
big OT; `Game_buf_reset` a small OT passed in `a0` (+ `0x70`, n = 8). **`DrawOTag`:** `Game_run_frame_loop` and `Debug_draw_crash_screen`, both
`D_80098934` + `0x8C`. Alternate loop `Debug_draw_crash_screen` has no direct `jal` caller and was never entered in the measured run.

**The 44 overlays never call the library**: they link primitives into the display state's small OT by open-coded link math (mask
`0x00FFFFFF` / `0xFF000000`), taking the primitive pointer from scratchpad `0x70` and the display state from `D_80098934`.
Library functions are linked objects, not game code; every game function named here is still `INCLUDE_ASM` except `Map_draw_marker_frame` (C).

### Ordering tables

| OT | Base | Entries | Order | Buffering | Cleared by | Drawn / linked by | Tag |
|---|---|---|---|---|---|---|---|
| **Small OT** in the display state | `D_80098934` + `0x70` (`0x800C0CB8`, `0x800C0D48`) | 8 | reverse | double (two states of `0x90` bytes at `0x800C0C48`, `0x800C0CD8`; index = scratch byte `0x1F800000`) | `Game_run_frame_loop` each frame | `DrawOTag(db + 0x8C)` (the head, entry 7: `0x800C0D64`, `0x800C0CD4`); `AddPrim` links into entries 1, 2, 6, 7 (table above), open-coded math into every entry but 5 | [M][S] |
| **Big OT** | `0x800A4D40` + idx x `0x4000` (to `0x800ACD40`, `.bss`) | 4096 | reverse | double | `Game_run_frame_loop` (`ClearOTagR(base, 4096)`), base also kept in scratch `0x1F80003C` | never drawn directly: its head is linked into small-OT entry 4 by open-coded math (`Title_update_scene_frame`, `func_80015DB4`); `AddPrim` also links into its entry 132 (`Title_draw_backdrop`); other tables are spliced into it (next row) | [M][S] |
| **512-entry OTs** (4) | `0x8009BF88` and `0x8009AE48` (idx 0), `0x8009C788` and `0x8009B648` (idx 1), `0x800` bytes each | 512 | reverse | double | `Game_run_frame_loop` | spliced into the big OT by `Player_draw_prepare`, filled by `Mesh_draw_gouraud_tris`/`Mesh_draw_gouraud_quads` (flow below) | [S]; **absent from the drawn chain in the measured run** [M] |
| Small OT 8 entries, LOGO | `D_8005B5A8` (`.bss`, two states of `0x90` = `0x120`) | 8 | forward (`ClearOTag(buf + 0x70, 8)`) | double | `Logo_main`, `Logo_buf_reset` | `DrawOTag(buf + 0x70)`; LOGO links its polygons into entry 0 | [S] |

**Consumer flow of the 512-entry OTs ([S]).** `Actor_draw_all` (a per-frame routine that also reads `VSync` around five other
routines, apparently a timing harness) does nothing if `Frame_skip_scene_draw` (a four-byte word of main's data) is non-zero. Otherwise, for two work records (`Player_work`,
`0x800B51B0`, and the record at `0x800B57A4`, `0x5F4` bytes after it), when `(byte +0) & (byte +6) & 2` it calls
`Player_draw_prepare(record, table)` with table = `0x8009BF88` (record 1) or `0x8009AE48` (record 2) + (scratch byte << 11), and if that
returns non-zero `Player_draw_mesh_parts(record, table)`.

- `Player_draw_prepare` runs the record's position through the GTE with the scratchpad matrix (`0x1F800008`), derives a depth, and returns 0
  if it is beyond the limit in scratch `0x1F800006`. Otherwise it stores the depth base in the gp-relative word at gp + `0xCEC`
  (`3308(gp)`) and **splices the table into the big OT**: for a run of entries it re-points big-OT entry (`0x800A4D40` + (scratch byte
  << 14) + 4k) at the table's entry and gives the table entry the big-OT entry's old link (open-coded `0x00FFFFFF`/`0xFF000000` math).
- `Player_draw_mesh_parts(record, table)` walks the record's model lists and, per list, calls `Mesh_draw_gouraud_tris` (tag length 7; a count byte at
  +0 and the block pointer at +4 of the list entry) and `Mesh_draw_gouraud_quads` (tag length 9; count at +1, pointer at +8) with `a1 = table`.
  Each polygon is one record of the block: `0x44` bytes (two `0x20`-byte primitive slots, one per double-buffer index, and a 4-byte
  vertex-index word) or `0x54` bytes (two `0x28` slots and the word). The function builds the primitive in the slot of the current
  index and links it into **table entry (depth - 3308(gp))** by open-coded math. So these primitives live in the object's own data,
  **not in the bump-pointer buffers**.

Conditional linkage: the splice and the fills happen only when the guard on the record's flag bytes holds and the depth is in range.
In the measured run no OT tag lay in the four tables and no primitive lay in a model block: they are **absent from the drawn
chains** [M, this run only]. Whether the `Frame_skip_scene_draw` guard held, whether `Actor_draw_all` and its callees ran at all, and whether
`Player_draw_prepare` rejected the object on depth after the guard passed is **unknown**: the probe samples neither the guard word nor
these function entries. Whether any stage or state uses the path is open. A native replacement must keep
the four tables (`0x2000` bytes) and the model-block primitives `ps1ram`-backed while this path exists.

**Measured chain per frame (maximum over the run, `--frames 1200`):** LOGO 10 tags (8 OT entries, 2 primitives); MENU 4812 tags
(4104 OT entries, 708 primitives, 27,960 primitive bytes); STAGE (23 frames) 4817 tags, 713 primitives, 28,156 bytes; LIVE (594
frames) 4817 tags, 713 primitives, 27,348 bytes. The 1800-frame run: LIVE (894 frames) 4825 tags, 721 primitives, 27,620 bytes.
4104 = 4096 + 8 is the walk of the whole big OT **in the frames that link it**: small-OT slot 4 pointed at the big OT in 466 of the
594 LIVE frames, 103 of 255 MENU frames and 16 of 23 STAGE frames (766 of 894 LIVE frames in the 1800-frame run); in the other
frames the big OT was not linked and the chain is shorter.

Small-OT slot census (LIVE, 594 frames): slot 0 -> the library's terminator; slot 1 -> primitive buffer 390 / small OT 55 / other 149;
slot 2 -> small OT 526 / other 56 / prim buffer 12; slot 3 -> primitive buffer 537 / small OT 57; slot 4 -> big OT 466 / small OT 128;
slots 5 to 7 -> small OT. Which subsystem owns which slot is open; the reverse OT draws entry 7 first.

### Primitive buffers

Frame buffers (bump allocator). **Bases** come from `Buf_table` (`Frame_prim_starts`, 3 rows x 2 words, `Buf_mode` = `Frame_prim_bank` picks the
row, the scratch byte `0x1F800000` the column) and are [M] data. A **capacity** is an **[A]** unless said otherwise: the table holds
only bases, and no bounds check was found [S] (no comparison against any `0x801Cxxxx`..`0x801Fxxxx` limit in main). The endpoints
below are the next base in the same row, or base + `0x20000` for the last column (the assumption: the table's spans are the
intended capacities).

| Buffer | Base [M] | Endpoint / capacity [A] | Observed [M] |
|---|---|---|---|
| Mode 0, index 0 | `0x801B8000` (row 0) | `0x801D8000` / `0x20000` (= the next base) | write pointer up to `0x801BEE1C`: 28,188 bytes (STAGE; 27,692 in the 1800-frame LIVE) |
| Mode 0, index 1 | `0x801D8000` (row 0) | `0x801F8000` / `0x20000` (= base + the index-0 span) | up to `0x801DEDF4`: 28,148 bytes |
| Mode 1, index 0 | `0x801B8000` (row 1) | `0x801C5000` / `0xD000` (= the next base) | pointer never moved: 0 bytes in the 64 mode-1 frames (57 LIVE, 7 STAGE) |
| Mode 1, index 1 | `0x801C5000` (row 1) | `0x801D8000` / `0x13000` (the assumption: the buffer ends where the SUPPORT code is loaded, which is also where the table's first row puts index 1) | 0 bytes in the same frames |
| Mode 2 (row 2) | `0x801B8000`, `0x801C8000` | `0x801C8000` / `0x10000` for index 0 (the next base) | unreachable: all 7 static stores to `Buf_mode` write 0 or 1 [S] |
| Debug loop `Debug_draw_crash_screen` | `0x801B8000` + idx x `0x20000` (as mode 0) | | not entered |

Use is about 22% of a `0x20000` buffer at most (28 KB); no frame came near an assumed end.

Static and per-object primitives (not in the frame buffers). The probe's `static` lines list every primitive linked from below
`0x80100000`, exactly; all of it is main's `.data`/`.bss`, `ps1ram`-backed:

| Object (ELF extent) | Primitives (length words after the tag) | Seen | Producers [S] | Tag |
|---|---|---|---|---|
| `D_800977D4` (`0x14`, `.data`) | one, 4 words: the library's `ClearOTagR` terminator | every phase | `ClearOTag`/`ClearOTagR` (library) | [M][S] |
| `D_80098160` (`0x18`, first object of `.bss`) | two, 2 words at +0 and +`0xC` (draw-mode packets, one per buffer index [A]) | STAGE (7 frames), LIVE (56 of 594 frames): the two packets `0x80098160`/`0x8009816C` are met 28 times each in LIVE (one per buffer slot, so 56 frames together) | linked by open-coded math in `Load_screen_expand_ring`, `Load_screen_close_ring`, `func_80019210` (into small-OT entry 2) and `Load_screen_step_grey_overlay` | [M][S] |
| `Load_screen_grey_tiles` (`0x20`) | two, 3 words at +0 and +`0x10` (16-byte rectangles [A]) | same frames as `D_80098160` (`0x80098178`/`0x80098188`: 28 each in LIVE, 56 frames together) | `Load_screen_step_grey_overlay` only (the only function that names its address) | [M][S] |
| `D_80098A10` (`0x18`) and `D_80098A28` (`0x20` by use; the ELF symbol is 4 bytes) | two draw-mode packets (+0, +`0xC`) and two 3-word primitives (+0, +`0x10`) | MENU (150 of 255 frames), STAGE (9 of 23), LIVE (149 of 594): per buffer slot 76/74, 4/5 and 75/74 (`0x80098A10`/`0x80098A1C`; `0x80098A28`/`0x80098A38` the same) | `Boot_init_task`, `Fade_draw_overlay`, `Fade_start_task` | [M][S] |
| `Load_screen_ring_quads` (`0x900`, ELF extent) | two banks of 32 records of `0x24` bytes (tag length 8), bank stride `0x480`, bank = the scratch byte `0x1F800000` | **not seen**: no primitive of it in any drawn chain of the measured run | `Load_screen_expand_ring` and `Load_screen_close_ring` (initialise the 2 x 32 records and link the selected bank into small-OT entry 2); `func_80019210` (the first two records of each bank) | [S]; not-drawn [M] |
| model polygon blocks (512-OT path) | 2 slots per record: `0x20` bytes (tag length 7) or `0x28` (length 9), record stride `0x44` / `0x54` | **not seen** in the measured run | `Mesh_draw_gouraud_tris`, `Mesh_draw_gouraud_quads` | [S] |

The counts above are *chain encounters* (the probe's `static` lines: one per primitive per chain walk), so a packet pair that is
selected by the buffer index is met in disjoint frames and its two addresses add up; each frame is counted once. The remaining
stage-code primitives (all 44 overlays link open-coded) were seen only through the chain's page ranges: none lay outside
the frame buffers and the objects above in the measured run.

LOGO (LOGO.EXE only; skipped on the PC, so never part of a native allocation; read from `src/logo/main.c` and `src/logo/main_80011A64.c` [S]):

| Object | Layout | Extent | Linked into |
|---|---|---|---|
| `D_80059C78` (LOGO's data) | 2 banks (selected by scratch byte `0x1F800000`) of 80 `LogoPoly` (`0x14` bytes), stride `0x640` | `0xC80` | OT entry 0 of the current state, by `func_80011F88` |
| `D_8005A8F8` | 2 banks of five 12-byte packets, stride `0x3C` | `0x78` | the same |
| `D_8005A970` | `LogoPoly[2]` | `0x28` | `func_80012300`'s `addPrim` (`src/logo/main_80011A64.c:341`, entry 0) |
| `D_80059B40` | `LogoDrMode[2]` (12 bytes each) | `0x18` | the same (`:807`) |
| `D_8005B5A8` | two `LogoBuf` states (DISPENV, DRAWENV, 8-entry forward OT at +0x70) | `0x120` | `ClearOTag`/`DrawOTag` |

All of LOGO's buffers are at fixed addresses of LOGO's own image and bss; none would be natively defined (LOGO is not ported).

The **allocator** is a bump pointer: scratchpad `0x1F800070` is set at the top of the frame to `Buf_table[mode * 2 + idx]` and each
primitive writer reads it, stores its primitive there and advances it (the 48 main functions and 27 overlay functions that name
scratch `0x70`). Because the capacities are [A], the extents above are table spans, not enforced limits.

Mode 1 is entered for some frames of a stage (set by `Load_screen_begin_step0` / `Load_screen_begin_step`, cleared by `Load_screen_end_step1` [S]; 57 of the 594
LIVE frames here [M]) and the pointer does not move in it, which fits a fade or transition where no primitive is added; that is an
interpretation [A].

### Reconciliation with the disc chunks

The only disc chunks that load into `0x801B8000`..`0x801F8000` belong to the SUPPORT-state archives and `SUB_KEY`/`SUB_WPN` [M, a
walk of all 205 archives with `tools/mmlarc.py`]; every stage-range chunk ends at or below `0x801B5000`. "Header size" is the chunk
header's own size field (the bytes loaded); "span" is the sector-rounded distance to the next chunk (`sectors - 1` sectors of
`0x800`), which is only padding beyond the header size.

| Load address | Header size [M] | Span | Kind | Archives |
|---|---|---|---|---|
| `0x801D8000` | `0x42AC` | `0x4800` | BIN (the SUPPORT overlay code) | `SUPPORT.BIN`, `SUPPORT2.BIN` |
| `0x801E4000` | `0x66D3` | `0x6800` | MSG | `SUPPORT.BIN`, `SUPPORT2.BIN` |
| `0x801F2000` | `0x3480` | `0x3800` | EBD | `SUPPORT.BIN`, `SUPPORT2.BIN` |
| `0x801F2000` | `0x38C7` | `0x4000` | MSG | `SUB_KEY.BIN`, `SUB_WPN.BIN` |
| `0x801F6000` | `0x0EF4` | `0x1000` | STG | `SUPPORT.BIN`, `SUPPORT2.BIN` |

The loaded bytes of the SUPPORT set end at `0x801F6EF4`. Mode 0, index 1 starts at `0x801D8000`, the SUPPORT code's load address, so
**if SUPPORT is resident, the first `0x42AC` bytes of every mode-0 index-1 buffer overlap its code** [M bases, S]: the measured
index-1 pointer reached 28 KB, so a frame in that mode would overwrite the code, the MSG (from `0x801E4000`, `0x66D3` bytes) is
reached only above 49 KB (an [A] extrapolation: there is no bound). Mode 1 puts index 1 at `0x801C5000`, below the SUPPORT code, and
the span `0x801C5000`..`0x801D8000` (`0x13000`) fits exactly under it. That is the likely purpose of mode 1 [A]: switch the prim buffers
out of SUPPORT's way. Whether SUPPORT was resident during the 64 mode-1 frames seen was **not measured**: nothing sampled RAM at
`0x801D8000`, and the driver does not open the pause menu (it gives no input in the stage). So mode 1 may also be a fade state;
neither reading is decided.

**Corrections.** `0x801F2000` is a *chunk load address* (SUPPORT's EBD, `SUB_KEY`/`SUB_WPN`'s MSG), passed as a data pointer
(`a1`) to the sound/sequence starter `Moji_start_slot_message` by the `Start_choice_list_step` family and to `Table_lookup_entry` by `Table_lookup_entry_support`;
no primitive of any chain walk lay there [M]. `0x8015BC00` and `0x8015BD00` are flag bitmaps just below the IDX chunk at
`0x8015C000` (`Memory_range_zero` zero-fills `0x8015BC00`..`0x8015BFFC`; `Memory_clear_mask_bits` clears bits in `0x8015BD00`), not OT or primitive
buffers [S]. A cluster of constants `0x801F8000`..`0x801FFF80` in main (`Thread_init_slots`, `Thread_slots_run`, `Thread_open_slot` and
`Thread_yield_with_value` to `Thread_clear_slot_tail`) is another work area at the top of RAM; no chain touched it [M]; its identity is open.
`0x801FFF00` in LOGO is the stack hint passed to `LoadExec` (`docs/boot-flow.md`).

### `.psxprim` proposal

1. **Nothing goes into `.psxprim` now.** All of the above is `ps1ram`-backed: a link to any of it is its PS1 physical
   address, which equals the byte offset into the arena (`ps1ram` at offset 0). `D_80098934`, the scratch words and `Buf_table`
   hold fixed addresses in `ps1ram`; the PC build reads them through `PS1_P`/`ps1_to_host` like any other main data.
2. **What must stay `ps1ram`-backed (the data model):** the display states (`0x800C0C48`, 2 x `0x90`), the big OT (2 x `0x4000`), the
   512-entry OTs (4 x `0x800`) and the model primitive blocks they are filled from, both prim buffers, the static packets above
   (`D_800977D4`, `D_80098160`, `Load_screen_grey_tiles`, `D_80098A10`, `D_80098A28`: `0x14 + 0x18 + 0x20 + 0x18 + 0x20` bytes of main data, and
   `Load_screen_ring_quads`, `0x900` bytes, which no measured chain drew but three functions link),
   `Buf_table`/`Buf_mode` and the scratchpad words, as long as any `INCLUDE_ASM` function or overlay reaches them by a literal address
   (all overlays do).
3. **If a later native definition replaces some of them** (when the writers become C and `BUF_PTR()` exists), the sizes of the items
   that this section knows are:

| Item | Size |
|---|---|
| big OT, 2 buffers | `0x8000` |
| 512-entry OTs, 4 | `0x2000` |
| display states, 2 (small OT inside) | `0x120` |
| prim buffers, 2 x `0x20000` (covers modes 0 and 1; the capacity is [A]) | `0x40000` |
| **subtotal of the items listed** | **`0x4A120` (296.3 KiB)** |

   This is **not** an exhaustive migration inventory: it leaves out the static packets above (`0x70` bytes plus the `0x14` terminator, and `Load_screen_ring_quads`'s `0x900`),
   the model primitive blocks (inside object data, size unknown), the scratchpad words, and every primitive the 44 overlays and
   unreached states could add. It is the size of the buffers whose extents the code and the measurement agree on.
4. **Arena budget (R7).** `ps1ram` is `0x200000` (2 MiB); the tag's 24 bits allow 16 MiB: headroom 14 MiB. A native `.psxprim` of
   296.3 KiB (even doubled, or at the 28 KB use level) is far inside it, and the items left out are small next to the headroom. Nothing
   is near the limit; the `ps1ram`-based buffers and any later native one can coexist.
5. **One constraint for later:** because mode 0 overlaps SUPPORT's chunks on the PS1, a native layout must keep the buffer-mode
   switch (or give each state its own buffers), or the PC must not load SUPPORT chunks into `ps1ram` over live prims.

### Open-coded link math in `INCLUDE_ASM` functions (for R3; nothing converted)

Static scan (linear dataflow over objdump, heuristic: it finds the mask constants and the scratch/display-state words, not every
site). Functions with the `0x00FFFFFF` and `0xFF000000` masks together: main 39 (33 game functions, the rest library: `AddPrim`,
`AddPrims`, `CatPrim`, `ClearOTag`, `DrawOTagEnv`, `trapIntrDMA`), overlays 26 in 14 units, LOGO 8 (2 game functions: `func_80011F88`, `func_80012300`;
the rest library). Of main's 33 game functions 32 are `INCLUDE_ASM`; `Map_draw_marker_frame` is C (already `addPrim`).

- **Main, linking into the small OT through `D_80098934`:** `Title_update_scene_frame`, `func_80015DB4` (the big OT's head into entry 4),
  `Fade_draw_overlay`, `Load_screen_spin_step`, `Load_screen_expand_ring`, `Load_screen_close_ring`, `Debug_draw_text`, `Backdrop_draw_layers`, `Effect_draw_radial_mesh`,
  `Moji_run_windows`, `Moji_draw_window_background`, `Moji_sub_0A_frame_flash`, `func_8005D298`, `Hud_draw_sprite_coloured`, `Map_view_draw_cells`, `Map_backdrop_draw`,
  `Start_bar_draw`, `Start_buster_bar_draw`, `Start_status_strip_draw`, `Start_weapon_charge_draw`, `func_80062368`, `func_800640F0`, `Fx_grid_draw`, `Scene_draw_color_overlay`.
- **Main, 512-entry-OT path:** `Player_draw_prepare` (the splice into the big OT: GTE with the scratch matrix, no `0x3C`/`0x70`),
  `Mesh_draw_gouraud_tris`, `Mesh_draw_gouraud_quads` (per-polygon link into the table passed in `a1`); `Player_draw_mesh_parts` and `Actor_draw_all` call
  them (flow above).
- **Main, static packets:** `func_80019210`, `Load_screen_step_grey_overlay` (consumers of `D_80098160`; `Load_screen_step_grey_overlay` also of `Load_screen_grey_tiles`; with
  `Load_screen_expand_ring` and `Load_screen_close_ring` above; all three of those also use `Load_screen_ring_quads`).
- **Main, link math plus scratch `0x3C`:** `Model_draw_entry_mode1`, `Mesh_draw_indexed_colours`. **Functions that only name scratch `0x3C` / `0x70` without both masks in the scan** (they may link by another form): `Tile_draw`, `Tile_draw_subdivided`,
  `Model_draw_entry_mode0`, `Model_draw_entry_mode2`, `Model_draw_entry_mode3`, `Model_draw_block_bounded`, `Model_draw_jointed_block`, `Model_draw_billboard`, `Mesh_draw_textured`, `Mesh_draw_colour_attributes`,
  `Mesh_draw_sequential_colours`, `Shadow_draw_queued_quad`, `Effect_draw_queued_sprites`, `Effect_draw_queued_squares`, `Model_block_draw`, `Effect_take_sprite_primitive`, `Effect_take_line_primitive`, `Moji_build_window_prims`.
- **Main, link math through scratch `0x70` only, or with no recognised buffer word:** `Tile_split_quad`, `Model_split_quad`, `Model_split_quad_copy`
  (scratch `0x70`), `Light_bake_item_faces`, `StgFx_step_effect` (none).
- **Overlays (all `INCLUDE_ASM`):** st00 `80100614`; st01 `80100A70`; st02 `8010032C`, `8010469C`, `8010592C`; st05 `80102944`; st09
  `801174E0`; st0a `80101BB4`; st0b `80101110`, `80101E90`, `80117F30`; st0e `8010E424`; st11 `801090A8`; st14 `80112868`; st17
  `80114250`, `801189F0`, `80119A78`; st1a `801022DC`, `801025F4`, `80103B9C`, `80107110`, `8012AE60`; st1e `8010320C`; support
  `801D8490`, `801D9C74`, `801DA7DC` (all `func_` + that address).
- **Library calls:** the 18 `AddPrim` sites (table above), 7 `ClearOTagR`, 2 `DrawOTag` already go through the library; on the PC they are
  the HLE.
- Wider scans (not the same functions): mask `0x00FFFFFF` in 88 main functions, 162 overlay functions in 23 units, 21 LOGO functions (mostly
  address masking unrelated to OTs: disc and file offsets, SPU/CD code); `lui 0xFF00`: 48 / 43 in 18 units / 8; scratch `0x70`: 48 / 27 in 14
  units; `D_80098934`: 37 / 26 in 14 units.

### Open questions

1. Prim use in mode 1 and with SUPPORT resident (the pause menu was not reached), other stages, and SHL states: [A] only.
2. Whether the 512-entry-OT path (`Actor_draw_all`) is ever taken: its guard (`Frame_skip_scene_draw`, flag bits of the two records), the
   states that set it, and the depth test in `Player_draw_prepare`; its tables and blocks are absent from the drawn chains of the
   measured frames, but nothing sampled the guard or these functions, so whether it ran is unknown.
3. Which subsystem owns which small-OT slot; why slot 0 always links to the library terminator and slots 1/2 sometimes to the prim buffer.
4. The `0x801F8000`..`0x801FFF80` work area at the top of RAM.
5. `Debug_draw_crash_screen` (alternate loop; nothing calls it): debug only, or a mode the smoke does not reach.
6. The real capacity of the frame buffers (no bounds check; the endpoints are [A]) and the size of the model primitive blocks.
