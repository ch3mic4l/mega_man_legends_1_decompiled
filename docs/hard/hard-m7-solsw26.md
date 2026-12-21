# m7-solsw26 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`, branch `solsw26`, 2026-11-03.
Result: **0 promoted, 6 fresh misses, 11 without a fresh conversion probe** (17 measured and history-screened).
All production source, guards, fixtures, symbols and compiler settings remain unchanged.
No permuter, farm activity or local pc-test was run. The clear ruling paths were exhausted before the 00:30 cutoff.

## Measurement method

The entry census uses `tools/diff.py FUNC --nonmatching` at each file's configured settings.
Both main files are explicit -G0 cuts; all owned overlays also use -G0.
The st05 address needs `--unit st05/paprika_and_talkers` because st17 has a different function with the same name.
`make expected` generated the initially missing comparison objects. The legacy cc1 fails with a sandbox
system-call restriction; successful compiler measurements used the authorized external execution path.
The initial empty-compiler-output/MASPSX errors and isolated-source missing declarations supplied no scores.

Fresh probes compile just the selected existing NON_MATCHING block as plain C in a scratch translation unit,
with other FUNCTIONAL blocks left as assembly. Existing declarations for D_80098788 and D_800AD14E were
provided where those declarations otherwise sit inside inactive blocks. No type or compiler flag was changed.
Comparisons use the current linked ELF and original symbols. Plain and whole-unit NON_MATCHING figures
are kept separate: removing relocation differences from other FUNCTIONAL functions is not a source-form gain.
Scratch files are outside the repository; no candidate was installed in production source.

## Priority retries, in increasing initial distance

### func_8001B33C (about 1 active minute)

Prior: `hard-m7-retry3a.md`, `hard-m7-mainrule1.md`, `hard-m7-swfix21.md`,
`hard-m7-mainsixteenth1.md`, and the solsw8/15 logs in `.team/prior/`.
Plain baseline: 20 lines, score 682, 152/168 B.
New combination: walk whole SepSlot records, with a named `const s32 empty_access = -1` set once
and used for both access and mode tests. This combines the typed-array cursor and named-constant rulings;
the source cursor advances only to the four-slot table's one-past end, not past a sequence-byte subobject.
Result: 15 lines, score 233, 164/168 B. The second pointer is derived from the first and the saved
registers/increments differ. The earlier whole-record/+4 form was already logged at 13 lines; this is not
claimed as a new best. No out-of-object sequence cursor, oversized view, or empty-do wrapper was replayed.

### func_8001AEF0 (about 3 active minutes)

Prior: `hard-m7-lane6.md`, `hard-m7-mainfourteenth1.md`, `hard-m7-mainrule1.md`,
`hard-m7-mainretry3.md`, and the solsw8/15 logs. Plain baseline: 19 lines, score 235, 1028/1024 B.
New form: load the raw reverb-address word once before the reverb calls, translate that word for reads,
compare it with reverbCur, then store the original loaded word into reverbCur. This follows the asm's
load-before-opaque-call order (11-03 ruling) and preserves the raw address without a PS1_A/PS1_P round trip.
Result: **13 lines, score 110, 1024/1024 B**. The reverb tail is exact; the voice-loop pointers/counter
still occupy different registers. No score-only FUNCTIONAL edit is retained in this MATCHING retry lane.

Combining that snapshot with honest voice-slot forms gives:

| Form | Lines | Score | Built/target B |
| --- | ---: | ---: | ---: |
| Mode and sequence through the record cursor | 56 | 433 | 1020/1024 |
| All fields through record indexing | 44 | 1220 | 1000/1024 |
| Separate in-bounds access-number cursor and indexed mode/sequence | 51 | 673 | 1024/1024 |

These combinations test the new snapshot together with older slot strategies; they are not presented as
first attempts at those individual slot strategies. No invalid sequence cursor or integer address round trip was used.

### func_8001DA8C (about 1 active minute)

Prior: `hard-m7-mainretry3.md`, `hard-m7-mainrule1.md`, `hard-m7-swfix21.md`,
`hard-m7-functd7.md`, and solsw8/15. Plain baseline: 29 lines, score 1441, 584/580 B.
New named-constant combination: a const flag_top (0x80), followed by the computed per-flag mask and the
existing indexed byte OR. Result: 26 lines, score 1534, 584/580 B. Fewer differing lines do not improve
the score or close the size gap. The earlier base-first cursor/mask permutations were not replayed;
the uninitialized-local search form remains rejected. Source unchanged.

### func_8001B89C (about 1 active minute)

Prior: `hard-m7-maineleventh1.md`, `hard-m7-lane6gap1.md`, `hard-m7-mainrule1.md`,
`hard-m7-mainretry4.md`, and solsw8/15. Plain baseline: 88 lines, score 4514, 676/688 B.
New form: a named const low-24-bit sector mask and separate start/end file-table loads in the order the
asm performs them; the start-sector value is consumed by CdIntToPos. Result: 84 lines, score 3750,
676/688 B. The known result-array-address CSE across the CD calls remains. No volatile pointer,
scalar-for-array declaration or compiler-setting change was tried. Source unchanged.

### func_8001BB4C (about 1 active minute)

Prior: `hard-m7-lane6.md` (lane6big14), `hard-m7-mainbig5.md`, `hard-m7-mainrule1.md`,
`hard-m7-d1lane1.md`, and solsw8/15. Plain baseline: 183 lines, score 3400, 3232/3236 B.
New independent-store form: reverse the adjacent zero stores to the distinct chunk-counter words
q[11] and q[10] (11-01 independent-store ruling). Result: 187 lines, score 3420, 3232/3236 B.
A preliminary header load/store-order experiment gave 185/3420 at the same size; it was discarded
because independence under possible header/work aliasing was not established. It is not a recommended
or approved form. The parser's record/index register and header scheduling residuals remain; source unchanged.

## Closest remaining fresh retry

### st05 func_801188C0 (about 1 active minute)

Prior: `hard-m7-stagesingle1.md`, `hard-m7-stageasm30.md`, `hard-m7-stageasm53.md`,
`hard-m7-sweep97.md`, and solsw3/21. Plain baseline: 24 lines, score 1500, 788/784 B.
New form: a real SVECTOR velocity view at +0x44, used for its three distinct velocity fields and the
correctly typed func_8004AC8C argument (10-26 typed-subrecord and 11-02 typed-pass rulings).
Result: 70 lines, score 3132, 800/784 B; an extra saved register enlarges the frame.
A late view confined to the two immediate x/z shifts, consumed before the allocator call, ties the
baseline at 24/1500, 788/784 B. No view is retained. The original already has the target's 0x28 frame
in this tree; older logs' claim of a remaining frame mismatch does not describe this measured baseline.
Case-0 table-load order, the duplicated count increment and signed-halfword shift forms still differ.

## Entry census and history-screened entries

All rows are unchanged FUNCTIONAL. A zero score here is not a promotion.
"Untried" below means measured and history-screened, without a fresh conversion probe in this attempt.

| Function | NM lines | Score | Built/target B | Result / blocker |
| --- | ---: | ---: | ---: | --- |
| func_8001AEF0 | 41 | 350 | 1028/1024 | Fresh miss above. |
| func_8001B33C | 20 | 682 | 152/168 | Fresh miss above. |
| func_8001B89C | 93 | 4534 | 676/688 | Fresh miss above. |
| func_8001BB4C | 271 | 3990 | 3232/3236 | Fresh miss above. |
| func_8001DA8C | 50 | 1546 | 584/580 | Fresh miss above. |
| Cd_supervise | 28 | 835 | 340/336 | Untried: result-array address hoist; scalar alias/compiler workaround remains refused/out of scope. Prior mainrule1, d1lane1, solsw15. |
| Cd_enqueue_4_id | 11 | 55 | 188/188 | Untried: raw-word request view is the recorded device; typed request/current-range and range-array forms already tried. Prior retry3a, solsw15. |
| func_800177F8 | 3 | 210 | 40/40 | Untried: const sentinel, result reuse and retry-loop forms already tried; loaded-word return changes semantics. Prior swfix8, retry3a, solsw8/15. |
| func_80017B24 | 27 | 325 | 260/268 | Untried: approved sibling-frame form and buffer types already retried; buffer/mask register exchange remains. Prior mainrule1, swfix24, solsw15. |
| func_8002C794 | 64 | 2170 | 304/312 | Untried: typed queue/cursor and packed shifts already tried; count/actor/queue alias order must remain. Prior mainretry3, retry4a, solsw20. |
| func_8002C8CC | 47 | 1858 | 320/324 | Untried: typed queue/byte-offset forms already tried; index and offset allocation persists. Prior mainretry3, retry4a, solsw20. |
| Shadow_draw_queued_quad | 7 | 433 | 984/968 | Untried: four initialized SVECTOR pads account for the size excess; removing them reads unset bytes. Prior retry4a, solsw20. |
| st02 func_8010469C | 7 | 580 | 468/468 | Untried: early OT/tag loads across clut/tpage stores are still the carry-temp device; no opaque call makes 11-03 applicable. Prior stageasm19, retry10b, solsw20. |
| st02 func_80105AB8 | 0 | 0 | 368/368 | Untried: unused private frame pads; no single original sibling covers the gap. Prior devsweep2, retry10b, solsw20. |
| st1d Stg_chase_player_timed_b | 0 | 0 | 268/268 | Untried: early +0x348 pointer has only f382 as a distinct field use. Prior stagerule1, devsweep2, solsw16. |
| st1e Stg_reset_linked_records | 23 | 512 | 204/220 | Untried: missing write-only vector/frame stores; a non-const mask cannot justify those locals. Prior sw29, retry10b, solsw17. |
| st05 func_801188C0 | 24 | 1500 | 788/784 | Fresh miss above; explicit st05 unit selection. |

## Family boundaries and questions

`tools/families.py` finds one family containing an owned function: st1d Stg_chase_player_timed_b (268 B).
Other copies: st09 func_8010BED8, st0e func_80103710, st14 func_8010A02C, st1d func_8010E278.
None is in the pool and none was edited. Matching an address-like name in a different overlay is not
family evidence: the unrelated st1d func_8010469C is not the owned st02 function.
No promotion, naming pass or fixture retirement follows from these misses. No new ruling question is pending.
