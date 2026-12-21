# Plain forms for Stg_near_mode2_pick and Stg_intro_step, m7-plainfam1 r1

No device-free form found for either family. The FAKEMATCH bodies are unchanged. "Lines" are the `+`/`-` lines of a unified diff of
cc1's normalised assembly for the function against the marked body's (a changed line counts twice; assembler directives count too), so they do not compare with the
`tools/diff.py` figures in older logs. Every form was compiled in st12 through the unit's cpp and cc1 flags, in MJS. Dumps: `cc1 -da`.

## Stg_near_mode2_pick (st12 `near_actor_modes.c`)

| Form | Device-free | Lines |
|---|---|---:|
| row number set in each case, `D_80109288[row][rand() & 0xF]` at the end | yes | 17 |
| same, second draw in a local first | yes | 17 |
| row offset 0/16/32 in an integer, `D_80109288[0][row + (rand() & 0xF)]` | yes (index past the inner bound, [P13]) | 12 |
| the draw written out in every case and a default | yes | 53 |
| `D_80109288[action]` | yes (wrong for an action over 2) | 39 |
| row number or row address chosen by `?:` at the final read | yes | 60, 62 |
| one table record (choices, then delays) through a pointer | no | 47 |
| row pointer set once in each arm, default included | no, crosses the second `rand()` | 27 to 30 |
| row pointer defaulted after the first `rand()` | no, crosses the second `rand()` | 6 |
| row pointer defaulted before `switch (D_80109278[rand() & 0xF])` | no, formed before both draws | **0** |

**First pass that differs: `.rtl` (expand).** The marked body's first block sets a pseudo to `symbol_ref D_80109288` ahead of the first
call; the row-number forms set it to 0 there, and the table address appears only after the second call.
The target needs the table address in `$s1` before the first `rand()` and adds 16 or 32 to it in two cases. I found no form without a
pointer local that gives that. The function has no loop, so the loop pass has nothing to hoist.

With the pointer defaulted after the first draw, the 6 lines are the place of its `la`. In `.sched` the `la` and the call both have
priority 1, and the tie goes to source order. The zero-line form only moves the first draw into the `switch`, so the default again comes
first. It reads more naturally than the marked body but is the same refused device (2026-11-07, [M30]), so nothing was changed.

## Stg_intro_step (st12 `walker_route_actor.c`)

| Form | Device-free | Lines |
|---|---|---:|
| no turn: `f56 &= 0xFFF`, `func_8003A13C() == 0` | yes | 20 |
| heading read into a local first | yes | 20 |
| busy test as an early `break` | yes | 20 |
| `s16` local holding the `func_8003A13C` result | yes | 21 |
| `switch (rec->f09)` with no mode local | yes | 20 |
| heading masked with `% 0x1000` | yes | 20 |
| heading masked after the busy test | yes (changes the behaviour) | 28 |
| `const s16 turn = 0`; `static const s16 turn = 0` | named constant, no loop | 20, 20 |
| inline helper called with a turn of 0 | no | 20 |
| `turn = 0` inside state 1 | no | 20 |
| `s32 turn = 0` | no | 8 |
| `turn = 0` after the mode read | no | 6 |

**First pass that differs: `.rtl` (expand).** The marked body has `(set (reg/v:HI 74) (const_int 0))` in the first block and reads that
register in state 1. The plain body has neither. The target adds the zero to `f56` and tests it as a halfword, so the zero has to be a
variable set in another block; a constant visible in state 1's own block is folded away. Other functions do the same add and test with a real turn
(st1b `npcs_and_scene_anims.c`: `turn = func_80031BEC(...)`), so this zero may be what is left of such a call. That is a guess.

## Permuter

One 28-minute search per function from the plain body (8 cores, MJS), revision `a1d7264a3a` (scratch, never merged).

| Function | Start | Best | Best form |
|---|---:|---:|---|
| `Stg_near_mode2_pick` (row number) | 1621 | 1152 | a row pointer set in dead code and read unset: not valid C |
| `Stg_intro_step` (no turn) | 896 | 574 | a zero parked in a local for another store, and a `volatile` parameter |

## Time

09:33 to 10:15 on 2026-12-04, both families side by side, including the 28 minutes of permuter time; three more `Stg_intro_step` forms at 10:52. The 3 h box was not used up:
both differences are already in expand's output.
