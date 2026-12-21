# m7-nearobj1 r1: F117 `Nearobj_pick_screen_centre` (`src/main/nearobj_collide.c`, 1444 B)

Unit `src/main/nearobj_collide.c` (gcc 2.7.2-psx, `-O2 -G32`), 2026-12-15, lane `lane4`, BASE `d4d0c9d39c` (`mml1-1.0` merge).
Time-boxed experiment from tailtriage2 B8 (recipe item 4): seeded searches from opusswarm2 w2 (`261205-170545-f17915`, 108 differing lines, 1416/1444 B).
All figures are `tools/diff.py Nearobj_pick_screen_centre --nonmatching --by-name` differing lines (exact size 1444 B unless noted), measured in portable MJS jobs.

**Outcome: stays FUNCTIONAL (body unchanged).**
We found a **0-real-diff (byte-identical) form** (`16_for_u32_plarr` in batch 4: 36 symbol-name/jump-offset lines under `--nonmatching --by-name`, score 180, exact 1444/1444 B), and a **4-real-diff form** without `__asm__` (`04_w2_pad_idxA_ps1ops`: 40 lines, score 390, exact 1444/1444 B), but the 0-real-diff form requires `extern PL_WORK Player_work_arr[] __asm__("D_800B51B0");` (refused under FM8-R R1 / [P5] / [M27]) as well as `frame-pad` (32 B + 8 B) and `u16 *fp` (D7 one-use pointer). Every rule-clean way to write the `for (i = 0; i < 1; i++)` outer loop over `extern u8 D_800B51B0[]` regresses to 43–83 differing lines.

## Progression across 5 trial batches (MJS)

| Batch | MJS ID | Forms | Best form | Lines (`--by-name`) | Score | Size | Key finding |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 (setup) | `261215-092508-03d09d` | 19 | (failed: missing `expected/*.o`) | — | — | — | Code-portable job needed `ninja expected/.../game_8003450C.c.o` first |
| 1 | `261215-103100-9363df` | 36 | `11_w2_init_after_mode_struct` / `12_w2_init_after_mode_arr2d` | 99 (BASE 167) | 1180 (BASE 7361) | 1444/1444 | `typedef struct { s16 zmax, xmin, xmax, ymin, ymax, pad; } NearobjWindow; extern NearobjWindow Nearobj_pick_windows[];` fixes the window-row hoisting (`mode * 12` in `t1` + `lui/addu/lh` per field) |
| 2 | `261215-112306-22ab15` | 24 | `05_zgt_both` | 86 | 1069 | 1444/1444 | Explicit `if (D_800B5320[0] == 8) mode = Player_mode8_pick_window[0]; else mode = 0;` (99 -> 91) and `zcur > zbase` in both window checks (91 -> 86) |
| 3 | `261215-120445-2f42ef` | 20 | `07_flp_off` / `09_ps1ops_u32idx` | 48 | 448 | 1444/1444 | Extra 8 B pad (`s32 pad_after[2]` or `SVECTOR`) shifts stack slots (86 -> 74); `sxy[0] > ...` / `bestB` before `bestA` init (74 -> 64); `flp` initialized before `off` (64 -> 48). `PS1_GET_BYTES_SVECTOR` + `PS1_KUSEG_P(u32, ...)[1]` identical to raw casts (48/448) |
| 4 | `261215-124330-915cd0` | 23 | `16_for_u32_plarr` (**0 real diffs**); `04_w2_pad_idxA_ps1ops` (**4 real diffs**) | **36** / **40** | **180** / **390** | 1444/1444 | Block-scope `s32 pad_after[2]` inside `if (idxA >= 0)` fixes `zbase`/`zcur` offsets `0x58`/`0x5c` (`04_w2_pad_idxA_ps1ops`: 48 -> 40, only 4 real diffs). `extern PL_WORK Player_work_arr[] __asm__("D_800B51B0");` with `for (i = 0; i < 1; i++)` fixes the last 4 diffs (outer-loop hoist order `s6/s7/s3` before `s1/s0`) -> **0 real diffs** (36 symbol/jump lines only) |
| 5 | `261215-131043-661415` | 10 | `01_cast_idx_fp_ps1ops` (`05_pl_local_fp_ps1ops` 82) | 83 (82) | 3122 (3490) | 1400/1444 (1376) | Rule-clean `for (i = 0; i < 1; i++)` over `extern u8 D_800B51B0[]` (`((PL_WORK *)D_800B51B0)[i]` or `PL_WORK *pl = ...; pl[i]`) breaks biv/giv formation (82–83 lines); removing `u16 *fp` drops to 121–124 lines; `PS1_GET_BYTES_SVECTOR` and `PS1_KUSEG_P(u32, ...)[1]` match the raw casts byte-for-byte (83/3122 across `01`, `06`, `07`, `08`) |

## Exact mechanism of the 0-real-diff form (`16_for_u32_plarr`)

Five ingredients together eliminate every real instruction diff against the 1444-byte original:
1. **Typed window table (`NearobjWindow`)**: `typedef struct { s16 zmax, xmin, xmax, ymin, ymax, pad; } NearobjWindow; extern NearobjWindow Nearobj_pick_windows[];` with `Nearobj_pick_windows[mode].zmax` / `.xmin` / `.xmax` / `.ymin` / `.ymax`. This keeps `mode * 12` in `t1` and reloads each field via `lui/addu/lh` without hoisting row pointers.
2. **Comparison/init order**: `if (D_800B5320[0] == 8) mode = Player_mode8_pick_window[0]; else mode = 0;`, `bestB` initialized before `bestA`, `zcur > zbase` and `sxy[0] > xmin` / `sxy[1] > ymin` (matching operand order), `ABS(0xA0 - bestA) > ABS(0xA0 - sxy[0])`, and `cls` branch in the `beq` sense (`if (i != 0) cls = mode1; else cls = mode0;`).
3. **Frame padding (`frame-pad`, [P3])**: function-scope `SVECTOR unused[4];` (32 B at `0x18..0x37`) plus block-scope `s32 pad_after[2];` (8 B) inside `if (idxA >= 0)` so `zbase`/`zcur` land at `0x58(sp)`/`0x5c(sp)` instead of `0x60`/`0x64`.
4. **Inner-loop flags pointer (D7 one-use pointer, [P13])**: `u16 *fp = &Nearobj_table[j].flags;` used once in `((cls << (*fp >> 13)) & 0x80) != 0` while the pair test still reads `Nearobj_table[j].flags & 0x600`. This makes cc1 hoist `s6 = &Nearobj_table[0].flags` and `s7 = s6 - 6`. Removing `fp` regresses by +38 lines (`02_cast_idx_nofp_ps1ops`: 83 -> 121); using `*fp` for both tests regresses by +6 lines (`03_cast_idx_fpboth_ps1ops`: 83 -> 89).
5. **Typed `PL_WORK[]` array extern**: `extern PL_WORK Player_work_arr[] __asm__("D_800B51B0");` with `for (i = 0; i < 1; i++)`. Because `Player_work_arr` is a `SYMBOL_REF` of element type `PL_WORK`, cc1's `loop.c` eliminates the biv `i` into `s1 = &D_800B51B0 + 0x174` and `s0 = 0` *after* hoisting `s6/s7/s3` (`&Nearobj_table[0].flags`, `&Nearobj_table[0]`, `0xA0`), matching the prologue hoist order to the last instruction.

`PS1_GET_BYTES_SVECTOR((u8 *)&Nearobj_table[j])` and `PS1_KUSEG_P(u32, Nearobj_table[j].link & 0x7FFFFF)[1]` are confirmed codegen-neutral against the raw casts in batches 3, 4 and 5 (`04_w2_pad_idxA_ps1ops` = `01_w2_pad_idxA` at 40 lines / 390; batch 5 `01` = `06` = `07` at 83 lines / 3122).

## Why it stops here

- **Primary blocker (FM8-R R1 / [P5] / [M27]):** `extern PL_WORK Player_work_arr[] __asm__("D_800B51B0");` is an asm-label alias extern view, refused under FM8-R R1. `include/plwork.h:229` declares `extern u8 D_800B51B0[];` globally (noting that an aggregate declaration affects `-G0` and small-extern addressing across main and overlays), and retyping a shared global extern is out of scope ([M7]).
- **Best rule-clean `D_800B51B0` forms:**
  - `04_w2_pad_idxA_ps1ops` (explicit `flp`/`off` do-while): **40 differing lines** (4 real diffs: `s1/s0` initialized before `s6/s7/s3`), score 390, 1444/1444 B (still uses `frame-pad` + D7 `u16 *fp` + `ps1-split`).
  - `18_for_u32_off_biv` (`for (off = 0; off < sizeof(PL_WORK); off += sizeof(PL_WORK))`): **43 differing lines**, score 1145, 1432/1444 B.
  - `01_cast_idx_fp_ps1ops` (`for (i = 0; i < 1; i++)` over `((PL_WORK *)D_800B51B0)[i]`): **83 differing lines**, score 3122, 1400/1444 B.
- **Carried lever:** if `D_800B51B0` is ever retyped globally to `extern PL_WORK D_800B51B0[];` (in its own struct-work task verifying `make check` across main and all overlays), `Nearobj_pick_screen_centre` immediately becomes byte-identical as `FAKEMATCH(D7, frame-pad, ps1-split, edited body)` with `NearobjWindow`, `PS1_GET_BYTES_SVECTOR`, and `PS1_KUSEG_P(u32, ...)[1]`.
