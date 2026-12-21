# m7-pitchfm1: `Stg_track_player_pitch` (st0a, st0c, st10) to FAKEMATCH(D7, edited body)

PITCH-Q1 (a) (user 2026-12-07 11:5x): the three copies with identical asm (F175 `src/ovl/st0a/woods_boss.c`, F187
`src/ovl/st0c/turning_and_leashed_actors.c`, F195 `src/ovl/st10/npcs_and_shooters.c`, 456 B each) land as FAKEMATCH(D7, edited body), like the st11
sibling F197. BASE `422f504316` (the mml1-1.0 merge), lane `swfix`. Every figure below is from an MJS job.

## Landed

| Copy | Form | Linked `tools/diff.py Stg_track_player_pitch --unit` | Tier |
|---|---|---|---|
| st0a (F175) | A | MATCH | FUNCTIONAL -> FAKEMATCH(D7, edited body) |
| st0c (F187) | A | MATCH | FUNCTIONAL -> FAKEMATCH(D7, edited body) |
| st10 (F195) | A | MATCH | FUNCTIONAL -> FAKEMATCH(D7, edited body) |

Body commit `29117f1192` (one `[stage]` family commit): `make check` byte-identical and the three MATCH lines in MJS
261208-021916-4488bd. No copy was left behind, so there is no "not landed" row.

Form A is m7-pitchtail1's body (`docs/hard/hard-m7-pitchtail1.md`, forms table), recovered per file from `87619a0f61^`:
`StgShooter308 *shooter = &((StgShooterRec *)r)->shooter;` and the four fields `prev_f80`, `f368`, `f328`, `f366` through it. No
type, field, prototype or registry row was added (`include/ovl/stgrec.h` already has the record; `src/pc/functest/main.c` already
has the three rows). The NON_MATCHING / INCLUDE_ASM pair is gone in each file; the function's own comment is kept.

## The device

The asm forms the +0x308 address once at entry (`addiu s4,s0,0x308`) and uses that register only for the last store
(`sw v0,0x40(s4)`, prev_f80 = f80) after the step calls; every other access folds back to the record base. A pointer whose one
surviving use is after the calls is D7. m7-pitchtail1fix1 (2026-12-05) found no reader of `prev_f80` (+0x348) outside this function,
so the typed pointer is not accepted as plain MATCHING; the user's ruling makes it FAKEMATCH. Form B (only prev_f80 through the
pointer) also matched in m7-pitchtail1 but is the poorer source and was not used. st11's `old`/`u16` form has other asm and was
not copied.

The marker stands on one line: devicelint D17 and `tools/fakematch.py --check` refuse a marker comment that continues on a second
line ("FAKEMATCH marker must be on one line", MJS 261208-021916-4488bd at `29117f1192`); the next commit joins it, comment only.

## Functest

`st0a_Stg_track_player_pitch` (it runs the st0a, st0c, st10 and st11 copies) is kept and runs the promoted C: PASS, 6913 checks at
`29117f1192` (MJS 261208-022038-fb99d9). Negative control, same job: one hand mutant per promoted copy, made in the job's scratch
clone only (`shooter->prev_f80 = r->f80 + 1;`, one line changed, checked by `git diff --numstat`), each `FAIL (864 of 6913
checks)`, the copy's 864 record comparisons; the file is restored before the next. No control code is on the branch.

## Lever left

MATCHING for the four copies needs a reader of `prev_f80` outside the function (levers L4 of the fburn prep note: main-EXE generic
record walkers, shooter handlers that reach +0x348 through a +0x308 base), or a ruling that a field one function reads and writes
of an existing type is honest under [M4].
