# Opus form pass 5 (m7-opusform5): F143 and F064 from cc1 dumps

BASE `fb698ead0f` (the merge of master). Coder: Claude Opus 5.5, 2026-12-03, about 06:15 to 10:50. "Lines off" is the
`tools/diff.py --nonmatching --by-name` count of a trial body in its unit (by name: the trial compiles one scratch object, so
relocations are compared by symbol; "address-only" lines differ only in the symbol a `%hi/%lo` names, at the same address).
Trials ran as MJS jobs on a scratch branch that was never merged; cc1 was run with `-da` for the RTL dumps (`.sched`, `.lreg`,
`.greg`, `.sched2`), and gcc 2.7.2's `sched.c` was read (behaviour only, nothing copied) to name the causes below.
F143 is plain MATCHING. F064 stays FUNCTIONAL with a byte-identical body that needs a ruling (OF5-Q1). It was committed as MATCHING
in `58b0c5aa85` and taken back in the same task, when the rules on parameter copies were checked. Minutes are estimates.

| Row | Function | Lines off before -> best | Minutes | Forms | Result |
|---|---|---|---|---|---|
| F064 | `main/game_80043F34:StgFx_spray` | 12 (4 real: prologue order) -> 0 | ~80 | 18 | **FUNCTIONAL**, body byte-identical in a form that needs a ruling (OF5-Q1) |
| F143 | `st04/text_801061D8:St04_step_face_player_message` | 70 (astra best 59) -> 0 | ~130 | 32 | **MATCHING** (`233e3cfefb`, its locals and casts removed afterwards; type move `2b67b2d9c3`; formlint follow-ups `572300ef87`; naming `dc140a0133`, `b863c68f94`) |

## F064 `StgFx_spray`

The only gap was the prologue: the target saves the parameters as `move s5,a2; move s0,a3; move s7,a1` (odds, row, count),
the FUNCTIONAL body gave `a1, a3, a2`.

Cause (sched.c, block 0 before reload): the first scheduling pass freezes the leading run of `hard reg -> pseudo` parameter
moves in the order they come; the run ends at the first insn that is not an INSN, for example the `NOTE_INSN_DELETED` that combine
leaves where it folded a parameter move away. A move into a pseudo set only once also gets `adjust_priority`'s birthing boost
(`max_priority`), which decides the order of moves outside the frozen run. With `pos` and `count` read through local copies
declared first (`void *from = pos; u32 n = count;`), combine deletes the moves of `pos` and `count`, the run left is `odds, row`,
and the count copy follows: exactly the target. `odds` is then used directly (the FUNCTIONAL body's `odds_v` copy reordered it).

| Form | Lines | Note |
|---|---:|---|
| base (FUNCTIONAL) | 12 | order a1, a3, a2 (8 of the 12 are jump-table addresses) |
| no `odds_v` | 14 | a1, a2, a3 |
| ternary clamp | 18 | 772 vs 764 B |
| count copy, four placements | 14 each | a3, a1, a2 |
| pos + count copies after the other locals (both orders) | 12 | |
| pos copy only | 18 | |
| **pos + count copies first** | 8, all address-only | byte-identical modulo layout |
| the same with the typed slot `StgFxSpray` | 8, all address-only | MATCH in the linked unit at `58b0c5aa85` |
| the typed slot without the `pos` copy, without the `n` copy, or with a struct copy (five forms) | 14 each | the prologue order is lost |
| `StgFxSprayAt *from = pos` with a struct copy, and the `n` copy | 8, all address-only | |

The raw `/* PS1-layout */` byte stores became `StgFxSpray`, a typed view of the 0x48-byte pool slot as this function fills it
(the sibling handlers read the same offsets as velocity, acceleration, position and scale); the in-struct stores kept the match.

## F143 `St04_step_face_player_message`

Gap at the start: case 0's stores were reordered (`0x100 -> f30` moved up, the `D_80111D60/64` saves moved down) and case 3's player
load was hoisted; the size was 740 vs 744 B.

Cause, inferred from gcc 2.7.2's `sched.c` and consistent with every measured form (the dumps were not read pair by pair): the FUNCTIONAL
body addressed the camera block as twelve separate scalar globals and two player bytes as `D_800B5334` / `D_800B526D`. `true_dependence` and
`anti_dependence` hold that a varying-address reference inside a struct (`obj->f180[0].vy`, `player->f00`) never conflicts with a scalar at a
fixed address, so the scheduler could move those loads across the global stores. Written as fields of `Camera_work` and of `PL_WORK`
the stores are struct references too, the exemption no longer applies, and the order of the original is kept. What was left was
statement order: `f30 = 0x100` comes after the third target word.

| Form | Lines | Size |
|---|---:|---|
| base (FUNCTIONAL) | 70 | 740 |
| astra best | 59 | 740 |
| direct `obj->sub` (both bodies) | 70 / 59 | 740 |
| camera block as a struct view, all globals + astra tweaks | 55 | 740 |
| struct view on the base body; words-only views | 67, 75, 81 | 740 |
| inline player casts (three forms), plain bytes | 75 to 101 | 740 / 748 |
| case 3 player store first; no flag temp | 55, 61 | 740 |
| player fields as `PL_WORK` fields (two spellings) | 32 | 744 |
| camera bytes as one struct; the target as a VECTOR; both | 38, 30, 38 | 744 |
| `f30` as a scalar again; no flag temp | 37, 38 | 740 / 744 |
| **`f30 = 0x100` after the third target word** | 24, all address-only | 744 |
| the same with the real `CameraWork`, `player` fields, `&obj->sub` (four combinations) | 24 each, all address-only | landed |

`CameraWork` moved from `src/main/game_80037534.c` to `include/camerawork.h` (type move, own commit) so st04 can use it.

The first landed body carried devices: `player_flags`, read before a store and used after it (a carry temp, refused by [P13]), two more
saved-byte locals, and `0u - (u32)` / `(u32)turn` casts. None is needed: with `player->f00 &= 0xFD` between the two camera bytes and the
bytes stored straight to `D_80111D60` / `D_80111D64`, the body matches with no such local and no cast.

## Question for the user

- **OF5-Q1: `StgFx_spray`, the parameter copies.** The body is byte-identical with `void *from = pos; u32 n = count;` declared first. They
  change nothing but the order in which the prologue saves the parameters. `from` could be the typed `StgFxSprayAt *from = pos`;
  `n` has no other reason. Is a full-width copy of a parameter (a) plain MATCHING, (b) a FAKEMATCH class of its own, or (c) refused?
  Remaining gap without the copies: 14 lines by name, the prologue order. The permuter was not run.
