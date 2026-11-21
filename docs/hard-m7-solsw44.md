# m7-solsw44 r1: bounded FUNCTIONAL-to-MATCHING retries

0 promoted / 5 fresh misses / 12 untried beyond scoring and history screening (17 pool functions).
Every production body, guard, fixture, symbol and compiler setting remains identical to
`6b31b34032b59a3e7bab76ccc7247f6f6418111e`. No permuter, farm test or local PC test ran.
Main's assigned file uses its configured -G32; the overlays use -G0, all at -O2.
The two D1 measure-first exceptions named in the brief are outside this pool and were not exercised.

## Measurement and scope

All 17 functions were scored with `tools/diff.py FUNC --unit UNIT --nonmatching` after `make expected`.
The first attempts had missing expected objects. After building those, the sandboxed legacy compiler
produced no assembly, causing MASPSX to treat -G32/-G0 as an input filename. These failed runs supply
no scores. The same configured pipeline succeeded through the approved external execution path.
No build tool or compiler configuration was changed.

Candidate probes compile only the selected guarded body as ordinary C in /tmp, leaving surrounding
FUNCTIONAL functions as assembly. They use `configure.cc_stages` through `gprobe.compile_c` and
`tools/diff.py`'s comparison against the expected object and current linked ELF; none is by-name.
These isolated figures are distinct from whole-unit NON_MATCHING census figures.
No candidate source or scratch header was copied into production. No promotion or fixture retirement.

## Fresh misses

### StgFx_spray

Prior: hard-m7-mainbig2, hard-m7-mainretry3, hard-m7-mainrule1, prior solsw9/solsw15.
The old count clamp, decrementing count, type-row pointer and const-odds probes were not replayed.
Isolated baseline: 4 differing lines / score 46, 764/764 B; whole-unit NM: 25 / 151.
The remaining substantive difference is the s5/s7 argument save/copy order in the prologue.

- Declare the existing initialized odds snapshot before the other real locals: 4 / 46, 764/764 B.
- Use an ordinary allocation-success block instead of the failure continue: 4 / 46, 764/764 B.
- A const loop step declared at its actual read after the clamps fails the legacy C89 mixed-declaration
  grammar; no measurement. No empty block or scheduling boundary was added to rescue it.

Ordinary declaration order and equivalent structured control flow need no new ruling. No exact result.
Approximately 2 focused minutes; unchanged FUNCTIONAL, original spray fixture retained.

### Stage_effect_pickup_test

Prior: hard-m7-swfix24, hard-m7-mainnineteenth1, hard-m7-mainold1, hard-m7-mainrule1,
prior solsw9/solsw15. The prior PS1_A/PS1_P address rewrite is not a new trial here:
the 11-03 refused-forms sheet excludes integer round trips used only to exchange add operands.
These probes retain native table pointers, remove the assigned-in-argument row16 local, and use
a word-sized reach loaded from the halfword. The first two rows are controls for the new combined
entry-index/row representations, rather than claimed new techniques.

| Isolated form | Lines | Score | C / target B |
| --- | ---: | ---: | --- |
| Word reach, native table pointers | 10 | 610 | 296/296 |
| Word reach, inline doubled bounds, native pointers | 8 | 550 | 296/296 |
| Four-halfword reach row, logical entry index, native byte rewards | 4 | 320 | 296/296 |
| Logical entry index at both native byte lookups | 4 | 320 | 296/296 |
| Halfword reward cursor with the logical entry index | 28 | 1555 | 300/296 |
| Same cursor with a reward-row snapshot | 28 | 1555 | 300/296 |
| Eight-halfword reward row with separate row/entry indices | 4 | 320 | 296/296 |

The four-line forms still materialize the zenny-table address and zero argument in a different order.
No pointer/array retyping, negative-index policy or compiler change was retained. These ordinary table
expressions supply no exact candidate, so no promotion or new layout ruling is claimed.
Approximately 3 focused minutes; unchanged FUNCTIONAL, existing fixture retained.

### st1a func_80116874

Prior: hard-m7-stagefam2, hard-m7-stageasm18/42/52, hard-m7-walkstops1,
hard-m7-stagerule1, prior solsw4/solsw17. The previously logged one-pass early pointer was not restored.
Whole-unit NM: 21 / 1234, 304/316 B.

A fresh, real 0x14-byte chase/result view contains `u8 chase[0x10]` and `s32 hit`.
The callee func_8003648C delegates to func_800364B0, whose actual byte/halfword accesses stay within
that 0x10-byte chase object. The caller stores the result in the following word at +0x4F0.
Passing `sub->chase` uses a real array field with no cast at the pass; storing `sub->hit` uses a second
field. This follows the 10-26 real sub-record/two-distinct-field ruling and has the same pattern as
existing StgChase348 in st0e func_80104F10. No callee prototype or outside-pool source was changed.

| Isolated form | Lines | Score | C / target B |
| --- | ---: | ---: | --- |
| Two-field view, original conditional expression | 13 | 865 | 320/316 |
| Two-field view, inverted conditional expression | 13 | 865 | 320/316 |
| Complete then/else stores through the view | 16 | 364 | 304/316 |
| If/else into a result local, one joined field store | 1 | 10 | 316/316 |
| Conditional-expression view initialized before snapshots | 13 | 865 | 320/316 |
| Conditional-expression view initialized before setup call | 13 | 865 | 320/316 |
| Joined result, view initialized before setup call | 1 | 10 | 316/316 |
| Joined result, base from the actual f4E0 array member | 1 | 10 | 316/316 |
| Joined result, const pointer initialized from f4E0 | 1 | 10 | 316/316 |
| Complete enclosing record layout, same chase/result member | 19 | 388 | 328/316 |

The final layout probe copies the full StgRec layout into scratch, replacing only its 0x14-byte
f4E0 array with the chase/result member; actual record fields are used through that complete type.
It adds a saved register and is rejected. The strongest form's sole difference is the result store:
C uses sub+0x10, the original uses record+0x4F0. Replacing that real field use with the old direct
record store would leave the saved sub-pointer with only its call use, restoring D7; not done.
No exact result and no source improvement committed. Approximately 5 focused minutes;
unchanged FUNCTIONAL, independent st1a_func_80116874 fixture retained.

### func_800441CC

Prior: hard-m7-mainsecond2, hard-m7-mainretry4/5, hard-m7-mainrule1, prior solsw9/solsw15.
The open Player_work-field hypothesis in mainsecond2 was tested using a scratch copy of plwork.h:
replace its padding at +0x188 with an actual u32 f188 and shorten the following padding by four.
Size and later offsets are preserved. Production plwork.h is untouched.

- Update the real player field f188 rather than D_800B5338[0]: 88 / 3414, 580/592 B.
- Also read the existing player position and f74 gate through PL_WORK: same 88 / 3414, 580/592 B.
- Combine the real field with a switch on the effect kind: 87 / 3564, 568/592 B.

These honest field accesses do not resolve the original direct-symbol/pointer addressing split,
branch structure and rendering tails. No scalar extern, fabricated player view or D1 cut was added.
Whole-unit NM baseline remains 65 / 2925, 572/592 B. Approximately 2 focused minutes;
unchanged FUNCTIONAL and fixture retained.

### st11 func_801007CC

Prior: hard-m7-stagerule1 r2/r3, hard-m7-retry2a, prior solsw2/solsw22.
Prior direct y temporaries, shadow-pointer and memcpy probes were not replayed.
New real local aggregate snapshots preserve the final lowered position without moving a subtraction
onto the old shadow value. Existing record-field typing and callee's two-word array are preserved.

- Lower a local StgPos snapshot, then publish the aggregate: 26 / 1203, 672/644 B.
- Copy a local snapshot, then adjust destination y from that snapshot: 24 / 1323, 672/644 B.
- Ordinary compound subtraction on destination y: 7 / 285, 640/644 B (same as baseline).

No dependent-store reversal, duplicate flag test or empty wrapper is introduced. The remaining
argument setup/nop gap persists. Approximately 1 focused minute; unchanged FUNCTIONAL and fixture retained.

## Complete entry census and screened exclusions

Untried means no fresh source-form compilation, not unmeasured. These zeroes are device-bearing,
not promotions. Every row retains the source revision 6b31b34032b59a3e7bab76ccc7247f6f6418111e.

| File / function | Whole-unit NM baseline | Result and reason |
| --- | --- | --- |
| `src/ovl/st06/text_8010D2E8.c: func_8010DD70` | MATCH | untried; word/halfword overlap device; independent-store ruling does not cover it (stagefam6/retry2a, prior solsw22) |
| `src/ovl/st06/text_8010D2E8.c: func_8010E234` | MATCH | untried; same refused overlap device as its family copy |
| `src/ovl/st1a/text_80113460.c: func_80116C10` | 1 differing line (score 5) | untried; early +0x4E0 pointer reaches only one flags field (stagefam1/stagerule1, prior solsw4/solsw17) |
| `src/main/game_80043F34.c: func_80045FE4` | 2 differing lines (score 260) | untried; dead result copy/return delay slot; exact old form requires redundant branch (mainbig4/mainrule1/retry3a) |
| `src/main/game_80043F34.c: func_80046008` | 2 differing lines (score 260) | untried; same refused redundant-branch form as its exact twin |
| `src/ovl/st11/text.c: func_80101218` | 3 differing lines (score 15) | untried; F388 one masked halfword is one field; splitting it into byte tests explicitly refused (11-03 solsw34 ruling, stagefam3) |
| `src/ovl/st11/text.c: func_8010011C` | 6 differing lines (score 460) | untried; F354 early table-address form explicitly refused 11-03 (stagerule1, prior solsw22) |
| `src/ovl/st11/text.c: func_801007CC` | 7 differing lines, size 640 vs 644 bytes (score 285) | miss; real local snapshot probes above |
| `src/ovl/st1a/text_80113460.c: func_80116874` | 21 differing lines, size 304 vs 316 bytes (score 1234) | miss; real chase/result view above, best 1 / 10 |
| `src/main/game_80043F34.c: Stage_effect_pickup_test` | 22 differing lines (score 810) | miss; native table indexing probes above |
| `src/ovl/st1e/text.c: func_80100D84` | 23 differing lines, size 204 vs 220 bytes (score 512) | untried; original writes an unused local vector; neither 11-03 mask ruling nor a frame gap justifies those writes (stageasm21/retry10b, prior solsw17) |
| `src/main/game_80043F34.c: StgFx_spray` | 25 differing lines (score 151) | miss; real declaration/success-arm probes above |
| `src/ovl/st05/text_8012B314.c: func_8012B788` | 60 differing lines, size 368 vs 372 bytes (score 1810) | untried; shared hit gate already retained; index/counter/control-flow variants exhausted (stagesingle1 r6/retry4a, prior solsw22) |
| `src/main/game_80043F34.c: func_800441CC` | 65 differing lines, size 572 vs 592 bytes (score 2925) | miss; new PL_WORK-field probes above |
| `src/main/game_80043F34.c: func_80046B34` | 65 differing lines, size 1032 vs 1028 bytes (score 1875) | untried; product/loop register allocation; typed and store forms exhausted (maintwentyfirst1/mainbig5/mainrule1); >1,000 B |
| `src/main/game_80043F34.c: func_8004441C` | 115 differing lines, size 1308 vs 1296 bytes (score 1360) | untried; typed motion pair already tried (prior solsw9), plus mainfifteenth1/mainbig5 register-allocation residual; >1,000 B |
| `src/main/game_80043F34.c: StgFx_refill_spray_entries` | 131 differing lines, size 208 vs 528 bytes (score 12525) | untried; unrolled/table-cursor/real-index-array forms already tried (mainseventh1, ptrorder, prior solsw9); private leaf frame remains unresolved |

## Families

`tools/families.py` was rerun. No form was ported because no promotion was found.
Other copies listed below are outside this pool and untouched; no other pool family was reported.

| B | Pool members | Other members |
| ---: | --- | --- |
| 644 | `st11:func_801007CC` | `st05:func_8010A9EC`, `st06:Stg_actor_shadow_step`, `st0a:Stg_actor_shadow_step`, `st0c:func_80101E90`, `st10:Stg_actor_shadow_step` |
| 388 | `st11:Stg_hopper_chase_player` | `st05:Stg_hopper_chase_player`, `st06:Stg_hopper_chase_player`, `st0a:Stg_hopper_chase_player`, `st0c:Stg_hopper_chase_player`, `st10:Stg_hopper_chase_player` |
| 360 | `st11:func_8010011C` | `st0a:Stg_entry_setup`, `st17:Stg_entry_setup`, `st1d:Stg_entry_setup` |
| 280 | `st06:func_8010DD70`, `st06:func_8010E234` | `st06:func_8010C0F4`, `st06:func_80112F34` |
| 316 | `st1a:func_80116874` | `st13:func_80100CA0` |
| 248 | `st1a:func_80116C10` | `st13:func_8010103C` |
| 36 | `main:func_80045FE4`, `main:func_80046008` | none |

## Questions and retained state

None: no exact candidate requiring a new exception is proposed. No unsupported source form is promoted.
The best new chase form is a documented one-instruction miss, not a MATCHING claim.
Naming: no newly finished function, so no new symbol name, names-table row or [sym] commit.
Final check results and tested tip are recorded in .team/m7-solsw44-report.md.
