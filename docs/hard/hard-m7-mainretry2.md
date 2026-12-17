# m7-mainretry2 (lane 3, r1, 2026-10-28): seven small main FUNCTIONALs, device-free MATCHING retry

Range base: the master merge `206a22c12`. Each function's earlier rows (`docs/hard*.md`) were read first. Result: **`Camera_init_scene_motion` matched device-free** (MATCHING, `34d494271`); the other six stay
FUNCTIONAL, one row each. Size cells are the symbol sizes of the expected object (`func_800176A4` 56, `func_80017734` 152, `func_80036C50` 240, `func_80062028` 240, `func_80037440` 244, `func_800433FC` 244).
Superseded: the `Camera_init_scene_motion` rows in `docs/hard/hard-m7-mainsmall1.md` and `docs/hard/hard-m7-devsweep2.md` (the parked x/y/a/ang2 reads are not needed; the natural source order matches).

Tool note: `tools/diff.py --nonmatching` compiles the whole file with `NON_MATCHING` into a scratch object; FUNCTIONAL neighbours in the file shift the function's offset, `reloc_resolve.rewrite_dump` then keys the
expected side's relocs to the wrong offsets and prints literal immediates where ours prints `%lo(sym)`. Those show as spurious `i` lines (a false negative: `Camera_init_scene_motion` showed 7 lines and matched in the real build).
For a function in a file with FUNCTIONAL neighbours, make it plain C and diff the real build before judging an `i`-only diff.

| Function | Size (expected / ours) | Best device-free form | Notes |
|---|---|---|---|
| `func_800176A4` (`game_80017618.c`, -G0) | 56 / 80 B | 18 lines, score 930 | The committed form. Direct `u32 *` params: same; `*s++` temporaries 19 lines / 88 B; `for (;;)` + break 30 lines / 128 B; `while (count-- > 0)` 24 lines / 100 B; `u32 count` clashes with the declared type at -G0. The target is a bare two-pointer copy loop with the exit test folded into the delay slot; cc1 spends extra moves in every shape. |
| `func_80017734` (`game_80017618.c`, -G0) | 152 / 120 B | 38 lines, score 4320 | The target saves only `ra`, uses t-registers and has the 8-word copy inlined: leaf-style hand asm that cc1 does not produce from any form tried. Not worth the time box. |
| `func_80036C50` (`game_800358F0.c`) | 240 / 240 B (plain form) | the plain if/else with literals `f[0] = 0` / `f[0] = 1` (no parked constant): 4 differing lines, 240 B, score 70 | `li t1,1` lands after the `addiu a2,a3,9; move v1,a3; move a3,zero` setup instead of right after `move t0,zero`. Ternary `f[0] = f[0] != 0 ? 0 : 1` and `f[0] = !f[0]`: 7 lines, 224 B, score 610 (r2 remeasure; the r1 "385 B" was not a size, it was a score, and the r1 ternary figures 25 lines / 735 are superseded by these). The committed form parks the constant in `s8 one` (devicelint D4): 8 lines, score 40, the permuter's score-0 form is the same device. Stays FUNCTIONAL. |
| `func_80062028` (`game_8005ECE0.c`, -G0) | 240 / 244-252 B | 58 lines / 244 B (score 4300); C form 60 lines / 252 B (3495) | Every `for`/`do`/`while` form hoists the five loop-body constants into registers and spends an `s0` frame; the target keeps only 0x66666667 and the two masks in registers. Only a `goto` loop reproduces it, and the asm's branch is a loop back edge that `goto` would defeat hoisting on: a device. |
| `func_80037440` (`game_800358F0.c`) | 244 / 240 B | the committed form: 14 lines | The `u32[4]` words + `u8 *cnt` cast form is 40 lines / 224 B. The real blocker is `.sbss` ownership: the target does `$gp`-relative word stores to `Actor_effect_counts_by_class`, and maspsx gives `%gp_rel` only for a symbol **defined in the unit**. A structural cut (D1-style: own the `.sbss` word in this file) was tried in m7-sbss856c-r1 and **failed**: see the section below. |
| `func_800433FC` (`game_800426F8.c`) | 244 / 244 B only with `s32 pad[6]` | none | Matches only with `s32 pad[6]` (frame 0x38 = 0x10 args + 24 locals + s0/s1/ra), an unused-pad device. No device-free form found. |

## m7-sbss856c-r1 (lane 3, 2026-10-28): `Actor_effect_counts_by_class` defined in `game_800358F0.c` (user-approved D1 cut), measured and reverted

Definition tried: `u8 Actor_effect_counts_by_class[16];` in the `NON_MATCHING` block of the unit (`[]` kept, removed from the extern list). Effect: the four zeroing stores become `sw zero,%gp_rel(Actor_effect_counts_by_class..)(gp)`, as the target has them,
but nothing else closes. `tools/diff.py func_80037440 --nonmatching` on the unit (committed extern form for reference: 39 lines, 240 / 244 B):

| Form (symbol defined) | Lines | Size |
|---|---|---|
| committed body (`u8 *p` walk) | 43 | 240 |
| byte offset `Pool_child_effect_records[off]`, `off += 0x10C` (i/off either declaration order) | 41 | 252 |
| same + `lim = Actor_effect_limits[..]; return cnt < lim` | 40 | 252 |
| `p = Pool_child_effect_records + i * 0x10C` per iteration + `lim` | 42 | 240 |

Remaining differences in every form: `i` and `off` land in a0/a1 swapped against the target; `a` sits in v1 where the target keeps it in a0; the target builds the `Actor_effect_limits` base with `lui`+`addiu` first and loads the
counter after the limit (`sltu v0,v0,v1`), ours the reverse; the counting accesses use `Actor_effect_counts_by_class.sbss` `%hi/%lo`. Best is 40 lines, far above the 8-line bar for a farm permuter run, so none was started.

Second blocker, independent of the C: `make nonmatching` stops in the shift link with `section .sbss (0x10 bytes) is not placed by splat's link script ... and the matching build's object does not have it`
(`tools/shift.py` places RODATA/TEXT/DATA/SDATA/BSS only). A definition inside `NON_MATCHING` therefore breaks the non-matching tree until `config/splat.us.main.yaml` and `shift.py` learn an `.sbss`
split at 0x8009856C, and the FUNCTIONAL fallback would no longer link. Cut reverted; `func_80037440` stays FUNCTIONAL on the extern form.
