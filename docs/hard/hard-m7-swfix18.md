# hard.md continued: m7-swfix18

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues it, as
`docs/hard/hard-m7-swfix15.md` does.)

## m7-swfix18 (swfix lane, r1): main FUNCTIONAL -> MATCHING, the ones that did not match

Twelve main functions went from FUNCTIONAL to MATCHING in this task: `func_80052528`, `Fog_second_setup`, `Fog_third_setup` (plain under the
m7-swfix17 `[]` ruling), `func_8001F5E4`, `Stage_idx_hed_init`, `func_8003B140`, `Map_clear_near_bits`, `Stage_main_step` (new C), and
`Load_screen_begin_step0`, `func_80042238`, `func_80048E6C` (plain, found by measuring every main block of 40 lines or fewer) and
`func_8005DC10` (from the near-miss list below, with the permuter). The codegen
notes are at each definition and in each commit; the names are in `docs/naming.md`, "The m7-swfix18 conversions". The functions below were
tried and stay FUNCTIONAL, each with its functest where it had one. Every figure is the plain `tools/diff.py FUNC` on the built tree; "in place"
means a temporary edit of the source (the `#ifdef NON_MATCHING` dropped and the body swapped), `ninja`, then `tools/diff.py FUNC` (without
`--nonmatching`), then the source restored. None of the figures below comes from a committed form.

### `func_8005DE28` (`game_800485E4.c`, 276 B): 6 differing lines (score 130), in place

The stage marker on the map overlay. The committed FUNCTIONAL C, in place: 40 differing lines, same size (score 2095). With the four rectangles
`func_8005E144` takes as four `RectU16` locals (position, size, offset, frame), the row read as `Map_stage_origin_x[idx]` / `Map_stage_origin_y[idx]` with
`idx = D_80098794 * 6`, and the `Map_view_cell_size = 6` store between the row reads and the rectangle fills: **6 differing lines** (score 130). What is
left is one store: the asm schedules `li v0,6; sw v0,Map_view_cell_size` after `lw v1,Map_marker_x`, ours after `lw a1,Map_marker_y`.

- The position, size, offset and frame locals in four declaration orders: all 6 lines.
- The `Map_view_cell_size` store at every statement position between the row reads and the call: all 6 lines (or more).
- Permuter, 30 minutes from the 6-line form (`tools/permute.sh func_8005DE28`, run with `-j 8 --best-only`): best scores 100, 110, 150,
  170, 805, 2050, none 0 (the permuter weighs lines differently); its two best outputs, in place, are 12 differing lines (score 104) and 14
  (score 114), so the 6-line form stays the best measured.

### `func_800137D4` (`game.c`, 188 B) and `func_80015DB4` (`game_800155A4.c`, 308 B): 8 differing lines each, in place (item 4)

The two title / stage per-frame set-ups that end in `addPrims(&db->ot[4], end, start)` of the current big ordering table
(`Main_ordering_tables + buffer * 0x4000`). These are the main entries of the item-4 family (an `addu` on a fixed RAM buffer); the overlay twin is
support `func_801D8490` (`docs/hard/hard-m7-swfix13.md`, `docs/hard/hard-m7-swfix15.md`), not run again this time.

| Form (in place, `tools/diff.py func_800137D4`) | Result |
|---|---|
| committed C (`(u8 *)Main_ordering_tables + (b << 14)`) | 25 differing lines, 184 vs 188 B |
| 2-D array view `&((u32 (*)[0x1000])Main_ordering_tables)[b][0xFFF]` and `[b]` | **8 differing lines** (score 250): only `a0`/`a1` swapped for the two ends |
| the same with the buffer byte in a local, `s32` / `u32` / `u8`, read first or last, the two ends in either order (12 variants) | 8 lines each |
| five index sums (`b * 0x1000 + 0xFFF`, a row pointer then `+ 0xFFF`, ...) | 8 lines each |
| literal-address form `((u32 (*)[0x1000])0x800A4D40)[b]` (through `MEMMAP_PTR`) | 15 differing lines, 192 B (worse) |
| literal-address form as `u8 *` with the shift | 27 differing lines, 196 B (worse) |

The literal-address form gives the index-first `addu` on a gp-less symbol, but here the original adds the buffer offset to the symbol's `lui`/
`addiu` pair, which the `[]` symbol already does; the leftover is the register choice of the two `addPrims` arguments, not the operand order.
`func_80015DB4`, in place: committed C 37 differing lines, 312 vs 308 B; the same 2-D view with a `FrameBuf` local, 8 lines, the same `a0`/`a1`
swap. Permuter on the 2-D form of `func_800137D4`: 25 minutes, 172,774 iterations, nothing below the base score 120.

### Item 4: the literal-address form on the `addu`-order entries

The task's item 4 asked for the literal-address form on `docs/hard.md` entries (main or overlay) that stop at an `addu` operand order on a fixed
RAM buffer. Scanned in `docs/hard*.md`:

- Already MATCHING before this task (no work): st01 / st07 `Stg_entry_setup`, st00 `func_8010038C`, st05 `func_801008F4`, `Logo_strip_get`,
  `Stage_idx_damage`, `func_8003AC9C`, st00 `func_80115B64`.
- Not this lane's: st03 `func_80100524` (coder3's card task); st02 `func_80100524` is still `INCLUDE_ASM` (no hard entry).
- Tried: `func_800137D4` / `func_80015DB4` above (the literal form is worse), and the IDX / HED record walks, where the literal form matched:
  `Stage_idx_hed_init` (the byte-offset C 24 differing lines, 196 vs 204 B; MATCH with `((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i]` and the HED twin) and `func_8003B140`
  (MATCH with the same form and `PS1_KUSEG_P`).

No overlay file was touched.

### Main FUNCTIONALs of 40 lines or fewer: the near misses (for the next round)

Measured in place, the `#ifdef` dropped and the C unchanged (`tools/diff.py FUNC`):

| Function | File | Result |
|---|---|---|
| `func_80067E18` | `game_80064060.c` | **MATCH** (not converted: the 12-function cap and coder3's card file this round; the next round's first) |
| `func_8005DC10` | `game_800485E4.c` | 2 lines (score 60); **MATCHING since this task** (one temporary for the zero test and the row offset, from a 20-minute permuter run; four hand forms first, 2 lines each, and three loop shapes 2 or 3 lines) |
| `Stage_choice_set` | `game_80037534.c` | 5 lines (35) |
| `func_8001FB24` | `game_8001F23C.c` | 6 lines (30) |
| `func_8001E4C4` | `game_8001DDE4.c` | 6 lines (38) |
| `func_800323FC` | `actor_anim.c` | 7 lines (45) |
| `Moji_draw_D6_text_request` | `game_800485E4.c` | 7 lines (55) |
| `Actor_turn_by_buttons` | `game_8003BE40.c` | 7 lines, 184 vs 188 B |
| `func_8001782C` | `game_80017618.c` | 8 lines (75) |
| `Bearing_step_toward_angle` | `game_80031618.c` | 8 lines (105) |
| `func_80039E50` | `game_80037534.c` | 8 lines (140) |
| `Moji_cmd_A4_wait_frames` | `game_800485E4.c` | 7 lines (380) |

Not measured by the bulk script (it needs a fresh `ninja` between them, or the body did not parse): `Frame_vsync_cb`, `Load_screen_task`,
`func_8002C8CC`, `func_8005B5D8`, `Save_image_check`, `func_80012E10`, `func_800318D8`, `Pool_defer_classC0_free`.
