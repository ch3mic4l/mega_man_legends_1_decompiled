# m7-mainuntried3: seven main FUNCTIONALs, device-free MATCHING attempts (decomp lane, r1)

Figures are in-place measurements: the `#ifdef NON_MATCHING` guard dropped, the body swapped, `ninja`, `tools/diff.py FUNC --nonmatching`,
then the source restored. "Lines" are differing lines, "score" is the diff score. Size cells are the expected object's symbol size
(`nm -S build/us/main.elf` of the ASM build). Range base `d14a3b498`.

Matched this task: none.
Improved and kept FUNCTIONAL: `func_8004F44C` (92 -> 57 lines), `func_80027F78` (176 -> 118 lines).

| Function | Unit | Size | Best form | Lines | Score |
|---|---|---|---|---|---|
| `Title_draw_lower_quads` | game_80014394.c | 472 | MATCHING at `-G0` with a scalar extern (D1 amendment 2026-10-28, sixteenth); device-free at `-G32`: 27 lines | 0 | 0 |
| `func_80037FB4` | game_80037534.c | 880 | scalar `Blk16` extern (does not link); linkable `CamBlk` form: 40 | 8 | 190 |
| `func_80027F78` | game_800203A8.c | 932 | `gte_ctc2_rt` / `_tr`, `gte_ldv0`, `gte_mfc2_sz3q(&z)` (committed FUNCTIONAL) | 118 | 5205 |
| `func_80050400` | game_800485E4.c | 1032 | variant C | 21 | 495 |
| `func_8004F44C` | game_800485E4.c | 1136 | committed FUNCTIONAL (b1 head) | 57 | 933 |
| `func_80052B04` | game_800485E4.c | 1620 | committed FUNCTIONAL | 79 | 1126 |
| `Save_image_seal` | game_80064060.c | 1828 | `i = 0;` before `hi <<= 16` (a dead-assignment device, not applied) | 19 | 145 |

## `Title_draw_lower_quads` (`game_80014394.c`, 472 B): MATCHING at `-G0` (D1 amendment 2026-10-28, sixteenth)

The only form that matches is a `-G0` one: a scalar `extern u32 D_80098934;` addressed with `lui` / `addiu` and a plain literal 0. At the unit's
`-G32` every device-free form addresses the scalar through `$gp`, giving 27 differing lines (480 B against 472). The user approved the `-G0` cut
(m7-cut80014394-r1): the whole file moved to `-G0`, no split. `Title_menu_tabs_draw` (FUNCTIONAL, same file) is closer there too: 25 differing lines,
score 1115 (1360 B against 1364), against 51 lines, score 2550 at `-G32`; a `[]` extern at `-G0` gave 38 lines, score 2485.

## `func_80037FB4` (`game_80037534.c`, 880 B): 148 -> 40 lines linkable, 8 lines not linkable, not applied

The non-gp `CamBlk` form is 40 lines. A scalar `Blk16` form is 8 lines (score 190, 876 B against 880) but fails to link (`R_MIPS_GPREL16`
truncation: the extern sits outside the `$gp` window). The remaining 8 lines are a gp-relative `Camera_position_block.w[0]` store where the target has the
absolute `lui at; sw`, and the placement of `negu v1`. A `-G0` cut or an address change in the linker script would unblock it; neither is mine to decide.

## `func_80027F78` (`game_800203A8.c`, 932 B): 176 -> 118 lines, kept FUNCTIONAL

The original's inline sequences are the fixed macros `gte_ctc2_rt(m)`, `gte_ctc2_tr(m)`, `gte_ldv0(v)`, `gte_ld_wait()` and
`gte_mfc2_sz3q(&z)`; the eight single `gte_ctc2(n, m[n])` calls and the `gte_mfc2(19)` produced nop-padded code. With them the head matches
(frame, matrix loads, RTPS, the `sw` of z at `sp+0x18`): 118 lines, 864 B, score 5205. Left: the target spills `t0` to `sp+0x18` and reloads it
in the loop; it stores `Draw_ot_bias` before the first `bltz`; it recomputes the big-table address (`lbu` of scratchpad byte 0, `sll 14`) per access
with `lui a3,0xff` / `ori 0xffff` constants; the colour word's registers are swapped. A `s32` return type for `func_8005EBC4` gives `move s0,v0`
like the target (116 lines) but contradicts the definition (`s16`) and fails the functest; not applied. Writing `t2` before `z -= 0x100`: 120.

## `func_80050400` (`game_800485E4.c`, 1032 B): baseline 22 lines, not applied

Variants: A 44, B 50, C 21 (score 495), D 35. C is within noise of the committed form and has no structural gain.

## `func_8004F44C` (`game_800485E4.c`, 1136 B): 92 -> 57 lines, kept FUNCTIONAL

The b1 head computes e[0] (the 0xD0 branch: 0xF0 / 0xF8 minus 0xC0), then e[2] (0xD4), then e[1] (0xD2 >= 0 or `arg2 & 2`), then the probes and the
s2 / s0 decision tree, with the declaration order `s32 s2, s0, w;`: 57 lines, 1156 B against 1136, score 933. Other heads: b2 67, b3 73. A shared `m`
local and other declaration orders: no change. Left: `arg0` and the first probe result sit in `s2` / `s1` where the target has them swapped,
and the first x and z moves keep their own tails where the target jumps into the shared ones (the stores to 0x10C and 0x110,
`func_80050B74` / `func_80050BB4`, 0).

## `func_80052B04` (`game_800485E4.c`, 1620 B): baseline 79 lines, not applied

`volatile` on the record reads to force the reloads (see `hard-ptrorder.md`): v1 112 lines (score 2641), v2 128 (4743), v3 163 (9763). All worse.

## `Save_image_seal` (`game_80064060.c`, 1828 B): 21 lines, not applied

The committed form is 21 lines (score 205). Variants: E2 (`i = 0;` before `hi <<= 16`) 19 lines (145), a dead assignment and so a device;
E3 23, E4 21, E5 21. The only real difference left is the placement of the last seed's `sll` / `or`.
