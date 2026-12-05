# m7-fp6sa1: the [M27] exception FP6S-Q1 (a), `PS1_DRAW_TIMER_LAST()`

User ruling FP6S-Q1 = (a) (2026-12-03 09:3x; the question is in `hard-m7-fablepass6.md`). BASE `39684ec9b4`. The rule text is under
[M27] in `docs/lane-rules-promotion.md` (history: `docs/lane-rules-history.md`, M27).

## The macro

| Macro | PS1 arm (also PERMUTER, M2CTX) | PC arm |
|---|---|---|
| `PS1_DRAW_TIMER_LAST()` (`include/ps1ops.h`, registered in its own `ps1-split macros:` comment) | `(*(s32 *)MEMMAP_PTR(DRAW_TIMER_LAST))`, `DRAW_TIMER_LAST` = the word's address in `include/memmap.h` | `(D_800D9BE4[0])`, the extern (declared in the header's PC arm) |

One lvalue shape serves reads and stores: no second macro was needed. No lint needed an allow-list entry: `tools/fakematch.py` takes
the name from the registration comment and proves the two arms differ; [M27] itself is a review rule, no tool enforces it.

## Outcome

Each form was first linked as a trial in an MJS job's own clone (never committed), then committed and checked with `make check` at
its commit (MJS 261205-042425-110829: byte-identical at each of the four code commits `4717aa443f`, `de68b53b45`, `80bbf812de`,
`88054c4d4f`).

| Row | Function | Size | Before | Result | Form |
|---|---|---|---|---|---|
| F033 | `main/game_800203A8:Scene_draw_step` | 852 B | 8 lines (the extern) | FAKEMATCH(ps1-split), `de68b53b45` | The third timing's store and read through the macro, written in place: `PS1_DRAW_TIMER_LAST() = VSync(1); ... - (u32)PS1_DRAW_TIMER_LAST()`. The first two timings keep the extern, as the target uses the symbol there. No pointer local: the trial with `last = &PS1_DRAW_TIMER_LAST();` before the second block copy links MATCH too (MJS 261205-041922-793ec7, both forms), so the plainer form is kept. |
| F043 | `main/game_800203A8:Actor_draw_all` | 500 B | 2 lines (1 real: the address) | FAKEMATCH(ps1-split, frame-pad), `80bbf812de` and `05a3f76d16` | All ten accesses through the macro (the target holds the address in `$s0` for all of them). `devicelint` then refused two things in the promoted body (MJS 261205-042425-110829): the hand casts `(PL_WORK *)D_800B51B0` / `(PL_WORK *)D_800B57A4` (D17) and the pad (D5: the same-file sibling `Model_draw_block_mode1` has no unused slot in its C). `05a3f76d16`: the two records as `u8 *` (bytes +0 and +6, `(s8)pl[0] & pl[6]`), no cast, linked MATCH (trial MJS 261205-050304-32d773); the pad is named as the `frame-pad` class in the marker. |
| F048 | `main/game_800203A8:Model_draw_jointed_pools` | 432 B | 4 words (the seed of `hard-m7-astrapass9.md`) | FAKEMATCH(ps1-split), `88054c4d4f` | The recorded seed (a count and a byte offset both stepped down per pool, the flag byte read signed in each stage arm) with the first timing's read and the second store through the macro; the first store and the last read keep the extern, as the target uses the symbol there. |

Functests (kept, unchanged): `Scene_draw_step`, `Actor_draw_all`, `Model_draw_jointed_pools` pass; one hand mutant per function at
a macro site (the store through the macro dropped, the `VSync` call kept) fails each (215 of 1396, 2052 of 21701 and 640 of 4960
checks; MJS 261205-042425-110829, the mutants made in the job's clone only).

The first trial job (MJS 261205-041708-5488b4) took all three guards off at once and its build did not link; its figures are not
used.

## Further rows that hold the address by number

Searched: every `lui` / `ori` of `0x800D9BE4` in `asm/us` (the assembly of the functions that are still `INCLUDE_ASM` or
FUNCTIONAL; a function already in C would fail `make check` if it differed).

| Function | Size | Where | State |
|---|---|---|---|
| `main/game_8003450C:Nearobj_collide_pairs` | 416 B | `$s1` at the top: the first store and the first timing's read go through it; the last read uses the symbol | FUNCTIONAL, not touched here (not in this task's brief or claim). Its body also holds hand casts over the 12-byte records (`*(u16 *)(D_800A2F4E + i * 12)`), which a ps1-split body may not, and was 45 lines off at its last measure (m7-mainfix1); the macro would remove the address lines only. |

No other function: the three promoted here were the only other hits.
