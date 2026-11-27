# m7-stageasm1 r1: st1a `INCLUDE_ASM` give-ups (lane 4, 2026-10-28)

Twelve smallest st1a functions. Two landed MATCHING (each with its naming pass); the rest stay `INCLUDE_ASM`, with the best device-free form below.
Lines off = `tools/diff.py` differing lines (`--unit st1a/<file>`); size = our object vs the expected symbol size; score = permuter score.

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_801289F4` | `text_80127AE4` | 308 / 308 | 0 | MATCHING from st13 `func_80104B68` (identical asm, family of 2); name `Stg_fx_spark_init` proposed |
| `func_8012A118` | `text_80127AE4` | 344 / 344 | 0 | MATCHING, plain C; the range test `t >= 7 \|\| t < 4` must be a `switch (t) { case 4: case 5: case 6: break; default: ... }` (gcc folds the `\|\|` into one unsigned compare, the target has two tests); `StgFxA118` local typedef; name `Stg_fx_init_sprite` proposed |
| `func_80117B0C` | | 76 | 1 (score 5) | the target does `move a0, s0` then reads `f08` through `a0`; ours reads through `s0`. 121k permuter iterations in earlier sessions found nothing. Stays ASM |
| `func_80118270` | | 108 | 9 (score 53) | target has `s1 = rec`, `s0 = owner`; ours is swapped. Score 0 needs three scheduling devices. Stays ASM |
| `func_8010E470` | `text_8010C530` | 124 / 128 | 7 (score 180) | cc1 hoists `lbu 0xa(s0)` above `li 0x20; sh f4E`. The farm permuter's score-0 output needs `do {} while (0)` (device). Family of 3 (st09 `func_8010E248`, st14 `func_8010C39C`), all ASM |
| `func_80102DD8` | `text` (st1a) | 180 / 180 | 3 (score 120) | `move a3, zero` is hoisted above `lw v1, 0x28(s0)` instead of sitting in the `j` delay slot. Score 0 only with `do {} while (0)` (device) |
| `func_801254E8` | `text_80124060` | 228 / 228 | 5 (score 80) at best, only with the store order 1,2,4,7,9,3,5,6,8 | the order is a statement-order device; the farm permuter stayed at score 20 "partial". Stays ASM |
| `func_801292AC` | `text_80127AE4` | 256 / 248 | 43 (score 3163) | family of 3 (st0e `func_8010E2D4`, st14 `func_80105D28`). Plain and K&R forms alike: gcc keeps the arguments in `s1`-`s6`, the target spills `a0`-`a3` to home slots and uses `s0`-`s2` |
| `func_80129714` | `text_80127AE4` | | | needs a punned read `*(u32 *)&q.x` (UB), a partly initialised local struct and parked-constant registers: device and UB. Stays ASM |
| `func_80121ED4` | | 292 / 300 | 34 (score 2049) | needs a held base `s1 = arg0 + 0x88` (D7 device); `f6E -= 0x200` is done as lhu/addiu/sh |
| `func_80129BD8` | `text_80127AE4` | 336 | 11 (score 905) | with `s32 X[]` globals. The target stores `f22`, reloads `f0B`, builds `f18`, then loads the `f23` table byte; every C order hoists the `f0B` load |
| `func_80122A24` | `text_8011C870` | 424 / 420 | 23 (score 334) | the body is instruction-identical to the target (`D_80133160[i]` 2-byte stride, `o->pos = arg0->pos` as lwl/lwr/swl/swr). Left: the target frame is 0x48, ours 0x38, an unused 0x10 with no `sp` reference in the code (an unused frame local = device; no sibling frame shares it), and the tail `or` order/registers (target `lbu a0; lui v1,0x200; sll a1,a0,3; sll v0,a0,0xb; or v0,v0,v1; or a1,a1,v0; sll a0,a0,0x13; or a1,a1,a0; sw a1,0xb4`). A `u32 a` local scores the same (334); `(a*8) \| ((a<<0xB)\|0x02000000\|(a<<0x13))` is worse (22 lines, 464). Same figures as sw29/sweep94 |
