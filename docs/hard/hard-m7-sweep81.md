# m7-sweep81 (decomp lane, r1): hard log

Range base `4f672347` (the merge of master at `b3a3bc8e`, `make check` green; conflicts in `docs/claims.md`, `docs/naming.md`, `docs/pc-port.md` and
`src/pc/functest/cardscreen.h` resolved: both claims rows kept, master's lane6 renames with their `docs/pc-card.md` pointers turned into `docs/pc-card.md`,
where this branch's split holds the T8 section). The five stops sweep80 logged were all functions the device audit (`docs/hard-dwaudit.md`) had sent
back to `INCLUDE_ASM`; each now matches as plain C. No FUNCTIONAL conversion was needed and no functest was written.

## The conversions

| function | size | commit | what the device stood for |
|---|---|---|---|
| `main:Actor_action_step_ledge` | 864 B | `c93ccdf0` | the `do { } while (0)` around the pad test (9 differing lines without it) |
| `main:func_80046438`, `func_800465C8` | 400 / 388 B | `d95c0d97` | the same wrapper around the tail of the falling-height step (12 / 13 lines without it) |
| `st19:Stg_entry_setup` | 436 B | `5fca609f` | an empty `do { } while (0)` after case 0's `break;` (15 lines, 440 B without it) |
| `st07:Title_step_intro_load` | 556 B | `d7cab9c9` | the wrapper around the halfword copy in the title records' copy loop (20 lines without it) |

What each wrapper was imitating, and the plain form that does it (the farm permuter had only ever offered the wrapper itself; the plain forms below came from reading what the target keeps in order):

- **`Actor_action_step_ledge`: a basic-block boundary between two stores and a load.** cc1's first scheduling pass works one basic block at a time and
  hoists a load above independent stores. In the target the `lhu` of the pad word at `+0x124` stays *after* the stores to `+0x16` and `+0x20`, and `sll v0,v1,16` sits in the
  delay slot of both legs of the `abs(gap) < 0x20` test. That is the shape of the stores being written **in both arms** of the sign test (`if (gap >= 0) { if (gap < 0x20) { stores } else { Actor_fall_start; break; } } else { if (floor - height < 0x20) { stores } else { Actor_fall_start; break; } }`
  and the pad test after the join): at scheduling time the stores are in the arms and the load in the block after the join; cross-jumping and jump threading
  merge the two copies afterwards (the `j` to the shared `Actor_fall_start` tail in the first leg, the inverted `beqz` in the second). The single-copy forms (the ternary, bail-out `if`s,
  the stores after a plain `if`) all compile to the same 9-line near-match: gcc 2.7.2 normalises them. The `+ 0x98` and `height - floor` temporaries are unchanged.
- **`func_80046438` / `func_800465C8`: where a subtraction is computed.** `room = floor - lim;` written **before** the 8-byte position copy
  (`old = *(StgPos *)(rec + 0x38)`) instead of inside the `if`: the scheduler then has the subtraction ahead of the `swl`/`swr` stack stores and the
  load of the height halfword `+0x3A` no longer moves above `lim + 1`. A local permuter run (`tools/permute.sh`, the farm queue being full) offered this very statement among its score-0 outputs (`new_var = floor - lim;` before the copy), next to
  the do-while ones. `speed` became `s32` and the
  `& 0xFF` on the byte counter went (formlint); the byte counter `count` stays `u8` (12 lines otherwise), commented.
- **`st19:Stg_entry_setup`: entry 3 falls through into `default:`.** The two arms both end with `pl->f44E = 0` and the asm has the byte store once, at
  the end of case 3's code, with the dispatch's `default` jump landing on it (the delay slot of that jump holds a copy of the `sb`). That is
  `case 3: func_8001DA8C(0x31D); /* falls through */ default: pl->f44E = 0; break;` in one piece. Written as two stores (what the earlier form did) the
  use of `pl` after the call came out as a `lui at` constant address and the pointer in `a0` instead of `s0` (not traced further).
- **`st07:Title_step_intro_load`: the title records are one array, addressed with offsets.** `D_800BBA90[i]`, `*(u16 *)&D_800BBA90[i + 0x20]`,
  `*(u16 *)&D_800BBA90[i + 0x22]` with the source row `D_80106124[j]`, `[j + 4]`, `[j + 6]`: with it the asm's strict load/store interleave comes out, while the scalar
  `*(&D_800BBA90 + i)` forms let cc1 hoist the halfword loads (cause not traced; presumably the scheduler's memory-dependence test treats the array references differently). The three separate scalars `D_800BBA90`, `D_800BBAB0`, `D_800BBAB2` of the old form were really one record array.
  `D_800BBA90` is now declared `u8 D_800BBA90[]` in the unit (its other uses became `D_800BBA90[0]`, and `rec0 = D_800BBA90`).

Method note for the audit's remaining `INCLUDE_ASM` functions: when the wrapper is the only thing that matches, look for what it separates
(a store/load pair the target keeps in order, a value computed late): the plain cause has been a **block boundary** (duplicate the code into the arms),
a **value computed earlier**, a **fall-through**, or **one array instead of several scalars**, in the four cases here.

## The walks (`tools/pc/swalk.sh N SEED 60000 1500`, 5 at a time under nice)

The twelve walks sweep80 logged as stopped, at the new tip:

| stage | seed | stopped at (sweep80) | now |
|---|---|---|---|
| 19 | 10 | `main:Actor_action_step_ledge` | 60,000 frames reached |
| 29 | 6, 10 | `main:Actor_action_step_ledge` | 60,000 frames reached |
| 29 | 5, 11, 12 | `st07:Title_step_intro_load` | 60,000 frames reached |
| 29 | 7, 8 | `main:func_80046438` | 60,000 frames reached |
| 25 | 9, 10, 11, 12 | `st19:Stg_entry_setup` | 60,000 frames reached |

12 of 12 reach 60,000 frames (with sweep80's stage 29 seed 9: all of seeds 5-12 of stage 29). No new stop turned up, so there was nothing further to take.

## Checks

`make check`: byte-identical (the five conversions and the merge). `make pc-check`: 221 files compile clean, lint: 22 sites acknowledged. `make hygiene`: clean.
`tools/formlint.py --range 4f672347`: clean (NEEDED sites commented: `Actor_action_step_ledge` `pad` / the position halfwords, `func_800465C8` `count`). `tools/extentlint.py --range 4f672347 HEAD`: 0 hits.
`tools/xdeclcheck.py --range 4f672347 HEAD`: no finding. `git diff --check`: clean.
