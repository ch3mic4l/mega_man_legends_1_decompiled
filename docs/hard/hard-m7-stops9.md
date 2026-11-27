# m7-stops9 (lane 3, r1): hard log

Range base `ff5c0050` (the merge of master into lane3, `git merge --no-ff`; `make check` green; the families6/7/8 commits untouched). `swalk.sh` and `walkgen.py` are on `decomp`, not on master:
the walks used untracked copies (never committed; stage 9 needs no `--save-entry`).

## The walks (`tools/pc/swalk.sh 9 SEED 60000 1500`, seeds 1-4, nice, four at a time)

| tip | seed 1 | seed 2 | seed 3 | seed 4 |
|---|---|---|---|---|
| master + FUNCTIONAL `func_80105870`, `func_801088B0` | `st09:func_80107334` (968 B) | same | `main:func_80046438` (400 B) | `st09:func_80107334` |
| + `func_80107334`, `func_80046438` as plain C **only for the walk** (the first from `decomp`'s tip, mml-coder2's sweep79 conversion, not merged; the second my draft below; both taken out again before every commit) | `st09:func_80116C14` (656 B) | same | same | same |
| + `func_80116C14` FUNCTIONAL (MATCHING later, below) | `main:func_80031F84` (308 B) | **60,000 frames reached** | `main:func_80031F84` | `main:func_80031E60` (144 B) |
| + `func_80031E60`, `func_80031F84` FUNCTIONAL | `main:func_800465C8` (388 B) | **60,000 frames reached** | `main:func_800465C8` | `st09:func_80102F30` (576 B) |
| + `func_80102F30` MATCHING, with the draft `func_80046438` and `func_800465C8` (plain C, not in the tree; saved by the coder) and `func_80107334` in | `st07:Title_step_intro_load` (556 B) | not re-run (60,000 frames above) | `main:Actor_action_leap_sideways` (644 B) | **60,000 frames reached** |

On a clean tree of this branch (master's `func_80107334` and `func_80046438` still asm) seeds 1, 2, 4 stop at `func_80107334` (decomp lane's) and seed 3 at `func_80046438`.

## Conversions (FUNCTIONAL with a functest, except where marked MATCHING; `make check` byte-identical, `make pc-check` clean)

| function | size | differing lines | functest (checks) | commit |
|---|---|---|---|---|
| `st09:func_80105870` | 356 B | 9-11 | `st09_func_80105870.c`: 3,004 cases, 15,076 checks, 23 flawed models rejected, 4 literal rows | `8a2456ae` |
| `st09:func_801088B0` | 476 B | 4 | `st09_func_801088B0.c`: 3,006 cases, 15,105 checks, 25 flawed models rejected | `cfcdaed5` |
| `st09:func_80116C14` | 656 B | 9, then **0 (MATCHING)** | `st09_func_80116C14.c`: 2,014 cases (14 literal rows), 2,071 checks, 15 flawed models (kept after the match) | `a4b524d2`, MATCHING `89541ea9` |
| `main:func_80031E60` | 144 B | 10 | `func_80031E60.c`: 48,003 calls, 336,081 checks, 8 flawed models (the test of its twin `func_80031DCC`, adapted) | `b0a6ef5b` |
| `main:func_80031F84` | 308 B | 6 | `func_80031F84.c`: 718,154 calls, 3,590,807 checks, 10 flawed models, 25 literal rows | `b0a6ef5b` |

Hand mutants of each C fail its test: `func_80105870` (+0x32 -> +0x33, +0x38C -> -0x31, `|= 2` -> `|= 4`), `func_801088B0` (three), `func_80116C14` (+0x26 0x808 -> 0x809, the `|= 0x20` of kind 3 removed, +0x24 0x28 -> 0x29),
`func_80031E60` (`+ 0x800` added to base2, `<=` -> `<`, `>> 0xF` -> `>> 0x10`), `func_80031F84` (0x30000 -> 0x20000, `flag` tested whole, 0x600 -> 0x5FF). Naming: `[sym]` `7edef832`, `8c893583` (rows in `docs/naming.md`, proposed names).

What the near-matches need (all four plain-C forms were tried by hand first):
- `func_80116C14`: the two three-byte tables are read as structs (`lb`/`sb` copy to the stack) and the stack bytes are read unsigned (`lbu`); that took it from 103 lines to 9. Left: in kind 2 the first constant is built before the second (cc1 builds `0x2E000080` first), in kind 1 the signed `+0xC` load comes before the `ori`.
- `func_80031E60`: the twin of `func_80031DCC`; the same 10 lines (the asm keeps the bearing in `v1` and the result in `v0`; cc1 the other way round).
- `func_80031F84`: the branch-local `bearing` copies (`s32 bearing = (s16)t;` in each arm) bring it from 28 lines to 6; left: the order of the callee-saved stores in the prologue and the place of `result = 0`. The local permuter's best (score 25 of 61, 12 minutes) was an `if (t)` around the `pad` test with two identical arms (`t` uninitialised there): a device, not used.

## The farm permuter (`permute_farm.py`, 8 cores each)

| function | run | result |
|---|---|---|
| `func_80116C14` | 40 min, queued 1h45 and cancelled by its deadline (the farm was full) | never ran |
| `func_80116C14` | 2nd run, 30 min (`--deadline 5400`) | best score 80 (a reorder of kind 2's `f18` store: 9 -> 5 lines), applied |
| `func_80116C14` | 3rd run, 30 min, on that base | **score 0**: kind 1's `f24 = 1` store before `f14` -> MATCHING, `make check` green, `89541ea9` |
| `func_80105870` | 150 min | best 90 (not 0); the outputs are a `new_var` temporary and statement moves, none brings the 9-11 lines to 0; not applied |
| `func_801088B0` | 150 min | best 60 (not 0); the best output is `new_var = arg0` plus a hoisted `h = D_80098844`, a device; not applied |
| `func_80046438` | 40 min | never ran (queued 1h39, cancelled); the twin `func_800465C8` ran locally 15 min: best 480 (base 500) |

The lesson of `func_80116C14`: a second and third run on the improved base found what the first could not; the other two could get the same, one run each on their best plain reorder.

### MATCHING: `st09:func_80102F30` (576 B, `[st09]` `7cd432be`)
Modelled on its sibling `func_80102B4C` (the group at +0x328, the snap-back goto; a new group struct `Stg09Grp328D`, +0x58 the player's address, +0x5C the bounce mask). The one non-obvious form: the abs of the turn limit is a ternary
in the call (`lim < 0 ? -lim : lim`); an `if (lim < 0) lim = -lim;` before the call put the argument set-up after it (12 lines). Naming pass not done (comment in the code; no proposed name beyond "slot handler").

## Not converted (next stops)

| function | size | state |
|---|---|---|
| `main:func_80046438` | 400 B | best no-device form 13 differing lines, 396 B against 400 (`rec[0xB]--`, the `pos` temp, `margin` read before the `StgPos` copy; the second `addiu s1` is merged and the `lh` of +0x3A comes before the `subu` in the original). `docs/hard-dwaudit.md` records the earlier form (0 lines) that needed a `do { } while (0)` around the tail: a device, back to asm. A functest needs doubles for `func_8004B5CC`, `func_80048EA4`, `rand` and the two callees of its own unit (`Stage_effect_pickup_test`, `func_800469A4`: not wrappable); not written. |
| `main:func_800465C8` | 388 B | the twin of `func_80046438` (the countdown with the blink instead of `rand()`). Best plain-C form (the `func_80046438` draft with `rec[0] ^= 2` and no `rand`): 19 differing lines, size equal. All that is left is a register choice: the target keeps `margin + 1` in `v1` (so the following `lh` of +0x3A, also `v1`, cannot be scheduled above the `subu`, the nop after it stays) while cc1 puts it in `a0` and the struct-copy temp in `v1`. Tried: `margin` with the `+ 1` folded in, `s16 margin`, the two locals in the other order, the sp10 copy before the margin load (31 lines), `floor - margin > y`; the local permuter (15 min, -j16) best 480 (base 500), no hit. The FUNCTIONAL way is shut: its callees `Stage_effect_pickup_test`, `func_800469A4` are in the same unit (no wrap), a model would have to carry both. |
| `st07:Title_step_intro_load` | 556 B | seed 1 of the last walk (the stage 9 walk is in stage 7's overlay there). Not started. |
| `main:Actor_action_leap_sideways` | 644 B | seed 3 of the last walk. Not started. |
| `st09:func_80107334` | 968 B | converted MATCHING on `decomp` (mml-coder2); arrives with that merge. |
