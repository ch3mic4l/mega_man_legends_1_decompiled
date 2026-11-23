# m7-sweep78 (decomp lane, r1): hard log

Range base `515dd689` (the sweep77 tip). The seeded random walk (`tools/pc/swalk.sh N SEED 30000 TIMEOUT`, `walkgen.py`: movement chords held 30 to 600
passes, fire / jump / menu taps, menu bursts; the seed replays the walk, `docs/commands.md`), 27 stages (not 14, 20, 26) x seeds 1 to 4, 30,000 frames,
5 jobs at a time under nice, after `make pc`.

## The first sweep (108 walks)

| stage | seeds 1-4 | stop function (size, tier) |
|---|---|---|
| 1-8, 10-13, 15-19, 21-25, 27-30 | **30,000 frames reached** in all four seeds (exit 0) | |
| 9 | seed 1 stopped | `st09:St09_step_ground_offset_actor` (536 B asm) -> MATCHING (`e9e99528`) |
| 9 | seed 4 stopped | `st09:func_80107334` (968 B asm) -> MATCHING (`d483a0b0`.. `a87e61bb`) |
| 9 | seeds 2, 3 | 30,000 frames reached |

So 106 of the 108 walks reach 30,000 frames; the fixed-input sweeps never reached the two functions (an actor of the stage that is hit and set up).

## The re-walk of stage 9 at the tip (after the two conversions)

| stage | seed | result |
|---|---|---|
| 9 | 1 | stopped at `st09:func_80105870` (356 B asm) |
| 9 | 2 | 30,000 frames reached |
| 9 | 3 | stopped at `st09:func_80105870` |
| 9 | 4 | stopped at `st09:func_801088B0` (476 B asm) |

## Conversions

- `st09:St09_step_ground_offset_actor` (536 B, MATCHING): an actor slot's per-frame wrapper, the `func_801062EC` shape (st00) with three matrices; master's own conversion
  of the same function (the `ObjHdr *` version, the table's call type) replaced it in the merge with master (Addendum 2).
- `st09:func_80107334` (968 B, MATCHING): an actor's set-up: four child records and a table-filled fifth, the hit points from the per-kind record.
  Needed the permuter (`farm` job timed out in the queue, the local permuter found: the hit-point byte read into a local before the `f78` store, the `o` local split
  in two uses, the P8 copy pair through a local while the remaining accesses repeat the slot expression) and `s16 i` (an `s32` counter: 912 B).
  No family copy.

## Not converted (logged)

Both are set-up functions of the same shape as `func_80107334` (the `func_8002F9C4` shape set-up, then `func_80036478` with the per-kind record `D_80098844[f02]`).
The best forms are 4 and 9 differing lines; the near-match drafts are in `/home/chris/MML1/.team/m7-sweep78-drafts/two-stops-near-matches.patch` (local, not game data).

| function | size | best form | what differs | tried |
|---|---|---|---|---|
| `st09:func_801088B0` | 476 B | **4 differing lines** (permuter score 120), size equal | the two zero stores to +0x35C / +0x360 come before the `lui`/`lw` of `D_80098844` in my object, after it in the original (the stores to +0x34C / +0x350 and the early `lbu f02` already match) | a local for the table byte (5 lines), a local for the table pointer (13), 20 min of the local permuter (best = the draft: no gain) |
| `st09:func_80105870` | 356 B | **9 differing lines** (score 195; the permuter reached 100) | the same two stores (+0x35C / +0x360) after the table load in the original, and the `lbu f02` hoisted above the `li 0x1000` / `sw +0x37C` stores | a table-byte local before the stores (10), the permuter's alias pointer `new_var = (u8 *)arg0` for the later `+0x384 / +0x34C / +0x350 / +0x36C / +0x38C` views and a split `0xA` offset (not reproduced by hand-written forms: 9 lines), 30 min of the permuter in all |

The two share the quirk (a load of a global that gcc 2.7.2 will not move above a store through `arg0`, so in the original the +0x35C / +0x360 stores must follow the
table load in the *source*, while the +0x34C / +0x350 stores precede it); a statement form that puts exactly those two stores after the `D_80098844` read without a
local was not found. Neither is a FUNCTIONAL candidate yet: a function test is 500 to 800 lines of hand-derived expectations (`src/pc/functest/st00_func_*.c`), more than the rest
of this session's time box allowed. They are the next two stops of stage 9 (seed 1 and 3 reach `func_80105870`, seed 4 `func_801088B0`).
