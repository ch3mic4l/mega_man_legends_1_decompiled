# m7-mainuntried2: main FUNCTIONALs tried at most once, game_800485E4 / 80037534 / 800203A8 (decomp lane, r1)

Figures are in-place measurements: the `#ifdef NON_MATCHING` guard dropped, the body swapped, `ninja`, `tools/diff.py FUNC --nonmatching`,
then the source restored. "Lines" are differing lines, "score" is the diff score. Size cells are the expected object's symbol size
(`nm -S build/us/main.elf` of the ASM build). Range base `e1dac1309`.

Matched this task: `func_80025874` (140 B; the first entry's offset computed before the head word's variable is reused as the counter).
Improved and kept FUNCTIONAL: `Light_fixed_models` (34 -> 23 lines).

| Function | Unit | Size | Best form | Lines | Score |
|---|---|---|---|---|---|
| `func_8005AB78` | game_800485E4.c | 304 | committed FUNCTIONAL | 46 | 1515 |
| `func_80027678` | game_800203A8.c | 500 | OT expressions inlined, `Draw_timer_last` read at each use | 41 | 229 |
| `func_8004AC8C` | game_800485E4.c | 508 | committed FUNCTIONAL | 31 | 1645 |
| `Light_stage_models` | game_80037534.c | 524 | `+ 4 +` item address first (needs a literal address) | 21 | 240 |
| `Light_fixed_models` | game_80037534.c | 468 | `+ 4 +` item address, declaration-initialised counter | 23 | 256 |
| `func_8003A918` | game_80037534.c | 780 | two-bit flag test, fields re-read at each use | 120 | 7579 |
| `func_800414F0` | game_8003BE40.c | 604 | `X, Z, Y` read order | 39 | 1536 |
| `func_80051BE4` | game_800485E4.c | 804 | committed FUNCTIONAL | 145 | 12834 |
| `func_800238B4` | game_800203A8.c | 852 | committed FUNCTIONAL | 125 | 7545 |

## `func_8005AB78` (`game_800485E4.c`, 304 B): 46 -> 24 lines in the best variant, not applied

The target reloads `lbu 0x7d` and `lw 0x6c` after a store, and hoists an `andi` / `addiu`. cc1 never reloads in any variant, since
it knows the store does not alias. Built 300 B in the committed form. Variants: `if / else` 51 lines (296 B, 2265);
`switch` with `hB4 = hB6 = m` 26 (2030); `b7D += 2` after `w6C += 3` 24 (1635, the best, 4 bytes short); `w6C = w6C + 3`,
`switch (arg0->b7D)`, `b7D = b7D + 2` and `arg0->b7D += 2`: 26 each. The earlier farm permuter best (705) read an uninitialised local (UB).

## `func_80027678` (`game_800203A8.c`, 500 B): 59 -> 41 lines, not applied

The ordering-table expressions inlined with no locals: 43 lines (434); plus the timing counter written `*(s32 *)0x800D9BE4`
at each use: 41 (229). What is left is the frame: the target has 0x28 (ra 0x24, s2 0x20, s1 0x1c, s0 0x18), the build 0x20 (the
inlined-function frame lesson of m7-swfix27 does not fit: there is no repeated block). A hoisted pointer local: 63 lines (508 B);
an inner-block pointer 47; a `static inline Pl_draw_step` helper 70 (2555). A match would need a `memmap.h` constant for
`0x800D9BE4` (C5) and, for the frame, a local used only to shape the stack (a device).

## `func_8004AC8C` (`game_800485E4.c`, 508 B): 31 lines, unchanged

500 B built. The target's four diagonal leaves jump into the z-only block's store `sh v0,4(a2)`; the C duplicates the load / abs
sequences and re-tests `!(mask & 0x300)`. The earlier rows (`hard-m7-swfix21.md`: conditional abs, folded stores 39, `x = x < 0 ? -x : x` 63)
are not repeated; goto and the permuter were tried there.

## `Light_stage_models` / `Light_fixed_models` / `func_8003A918` (`game_80037534.c`)

The three packet builders, tried together.

- `Light_stage_models` (524 B): the committed FUNCTIONAL form is far from the target. The `for` with a guard test gets a redundant
  second test (58 lines, 516 B); an `if` guard with a `do / while`: 26 (520 B, 675); declaration order of `j` and `item` swapped: 26;
  the item address written `+ 4 +` first: **21 lines (240)**. Left: the mask and pointer in `s6` / `s5` where the target has them swapped,
  the counter and item registers swapped, `addu a0,a0,v0; move s0,a0` (4 bytes), and `lw v0,0(s3); and a0,v0,mask` ordering.
  The 21-line form needs the literal `0x8013A004` (a C5 failure; no `memmap.h` constant yet), so it was not applied.
- `Light_fixed_models` (468 B): the earlier committed form 34 lines (464 B, 552). Data-order stores 35; plus a declaration-initialised
  counter and pointer 30 (291); plus the `+ 4 +` item address **23 (256), now the committed FUNCTIONAL form (7436f5893)**. No change:
  swapped increments or declarations. `header` advanced in place then copied: 291; a single `item` variable: 296; an integer address: 460 B, worse.
  Left: the same four things as `Light_stage_models`.
- `func_8003A918` (780 B): committed form 136 lines (724 B, 12027). A two-bit flag test with `prim[0]` re-read at the store: 116
  (708 B, 10146); plus the `PS1_KUSEG_P` prim pointer (drops `lui 0x8000; or`): 115 (700 B); without `in.cd = 0` (a never-assigned
  field, a device): 114; plus `prim[1..3]` repeated at each use: 120 (692 B, 7579; cc1 narrows them to `lbu` / `lhu`). Structural differences,
  not a near miss: the target frame is 0x88 with s0..s2; the loop is `while (cnt--)` with the decrement in the delay slot and `s1` = prim + 0xc
  (`lw -8/-4/0(s1)`); the flags test is two separate bit tests (bit 26 set and bit 24 clear skips); each data word is loaded once and the
  `sh` stores interleave with the sign extractions in an order none of the C forms reproduced.

## `func_800414F0` (`game_8003BE40.c`, 604 B): 39 lines, not applied

596 B built. The loop is `for (; t < 3; t++)` with `w` (from 0xC) and `t0` (from 0x50, +0x30 per step). Baseline 39 lines (1742); chained
`v2.vx = X = ...` 39 (1746); compares reading `v2` halfwords directly 42 (620 B, 2994), with `v1` fields as well 42 (2994); `y = rec->pos[1]`
first 39 (1544); declaration order `w, t0, t` or `Z, Y, X`: 39 (1544); read order `X, Z, Y`: 39 (1536, the best). Left: the target keeps `w` in
`a3` and `t0` in `t0` (the build `a2` / `t1`); `sh a0,0x10(sp)` sits in the `bgez` delay slot; the `lhu` loads of `rec->pos[1]` /
`[2]` come before the `v1` / `v2` stores; X / Y / Z are loaded early into `a1` / `t1` / `a2` with late `move a1,a2` / `move a0,t1`
copies for a shared compare register. The target is 8 bytes larger.

## `func_80051BE4` (`game_800485E4.c`, 804 B): 145 lines, measured only

700 B built (score 12834). The jump table `jtbl_800111C4[7]` sits at the wrong `.rodata` offset (`.text+0x5218` built against `.text+0x97c0` expected);
its comment says the table is at 4 mod 8 of the file's `.rodata` (`docs/rodata.md`), so no body can match before that is resolved.
`hard-m7-mainmid1.md` has it at 163 lines. Not a near miss; no variants tried.

## `func_800238B4` (`game_800203A8.c`, 852 B): 125 lines, measured only

872 B built (score 7545). The target frame is 0x38 with ra / s1 / s0; ours 0x40 with s3..s0. The target's `LOAD_GTE_CTRL` loads word pairs
(t4 / t5 / t6) before the `ctc2` stores without nops and forms the scratchpad base (`lui t0,0x1f80; ori 0x8`) later; ours loads one word
at a time with nops. This is the original's handwritten matrix-load routine; per-word C cannot give that schedule.
`hard-m7-mainmid1.md` has it at 148 lines. Not a near miss; no variants tried.

## Not reached

None; the last two were measured only, since their gaps are not near misses.
