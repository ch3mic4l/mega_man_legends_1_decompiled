# m7-solsw1 r1: bounded main retries (2026-11-03)

Pool: 50 FUNCTIONAL functions in `src/main/game_800485E4.c`, base
`a945233aad0779534440ffa7ab14b4fd7b55d6a1`. Result: **1 promoted (464 B),
2 retry misses, 47 measured/history-reviewed without a new retry**. Compiler
settings remain the configured `-G32`; no permuter, farm or local PC test ran.

## Promotion: Contact_carry_position

Conversion `f593cc5a68f7b93e9bab985e4fbed2827ee562d4`; separate naming pass
`d2bafe825b808eaa02d6214f58c7bf074fdcef62`. The old zero-index local was a
refused parked constant even though its scratch comparison was MATCH.
The new `VECTOR *carried` names the complete four-word position vector that
both callers supply and uses three distinct coordinate fields before and
after the rotation calls. This is the typed-record-pointer ruling, not a
one-use early address or a fabricated view. The ABI is unchanged.

Fresh isolated probes, after removing the zero-index local:

| Form | Lines | Score | C / original B |
|---|---:|---:|---:|
| carried vector fields | 0 | 0 | 464 / 464 |
| current vector fields only | 11 | 384 | 464 / 464 |
| reference vector fields only | 15 | 814 | 468 / 464 |
| current and carried vector fields | 0 | 0 | 464 / 464 |
| all four vectors as fields | 8 | 210 | 468 / 464 |
| carried vector fields, unsigned low-word updates (retained) | 0 | 0 | 464 / 464 |
| carried four-word array pointer control | 11 | 384 | 464 / 464 |

The retained updates use unsigned additions/subtractions to preserve the
PS1 low word without signed overflow. The normal linked diff is MATCH and
`make check` proves all 251 files and the full disc byte-identical. The
naming pass changes comments and local/parameter names only (reverse-map,
comment-stripped token identity passed). No standalone fixture existed;
existing caller fixtures and recording-double hooks remain registered.
`Contact_carry_position` is proposed only: renaming the PC hooks requires
`src/pc/functest/` edits outside this pool.

## Miss: func_80057A24

Initial full NON_MATCHING measurement: 11 lines, score 520, 120 / 112 B.
New probe snapshots the selector memory load before the stack stores and
opaque flag call, as in the original, while retaining the post-call reload
of the selector. The depth is a full-word local loaded from the halfword.
This tests the 2026-11-03 early-memory-load ruling without an early address.
It gives 4 lines, score 170, 116 / 112 B. Returning the final assignment
through a comma expression also gives 4 / 170 / 116 B. The remaining
`v0`/`v1` table-result and return-delay allocation does not match. Neither
form is retained. Prior parked constants, one-use pointers across calls,
empty wrappers and false prototypes were not retried.

## Miss: Moji_cmd_87_wait_color

Initial full NON_MATCHING measurement: 20 lines, score 130, 204 / 204 B.
New constant-mask probes name the wait-start flag, the draw-active flag,
and both together as `const u32`, under the named-constant ruling. Each
isolated probe gives 18 lines, score 120, 204 / 204 B. The unchanged
isolated control also gives 18 / 120 / 204 B: no improvement is claimed.
The register allocation in the finish arm remains different. No form is
retained; prior flag-value, branch, complement/XOR and permuter forms were
not repeated.

## Ranked initial measurements and unchanged boundaries

Every pool function was scored with `tools/diff.py FUNC --nonmatching`
before source edits. Full-file scratch relocation context can contribute
lines; the promotion uses the normal linked proof above. Values below are
the initial base measurements. The prior boundary column is the recorded
history in `docs/hard/hard-m7-retry11b.md`, not a claim of a new failed probe.
`untried` means no new C form was measured this round; all 47 remain
byte-for-byte unchanged FUNCTIONAL bodies.

| Function | Initial lines / score | C / original B | This round / prior boundary |
|---|---:|---:|---|
| `Contact_carry_position` | 0 / 0 | 464 / 464 | MATCHING; device-free carried-vector form above |
| `func_8005B5D8` | 7 / 325 | 648 / 644 | untried; prior: display pointer loaded once for two reads; excluded: two reads of one field, no R9/R10 fit. |
| `func_80057A24` | 11 / 520 | 120 / 112 | miss; selector snapshot above; original body retained |
| `Moji_cmd_EC_swap_answers` | 14 / 75 | 548 / 548 | untried; prior: needs do{}while(0)/new_var wrapper; excluded: device: do-while(0) wrapper. |
| `func_80049C54` | 17 / 330 | 1028 / 1036 | untried; prior: s4/v1 allocation differs; excluded: regalloc dead end. |
| `Moji_cmd_87_wait_color` | 20 / 130 | 204 / 204 | miss; named-mask probes above; original body retained |
| `Moji_start_slot_message` | 22 / 118 | 476 / 476 | untried; prior: new named-constant probes above do not match; earlier device forms remain refused. |
| `func_80050400` | 22 / 685 | 1016 / 1032 | untried; prior: baseline best, no form helps; excluded: regalloc dead end. |
| `Moji_cmd_A5_aim_camera` | 24 / 120 | 528 / 528 | untried; prior: stack-residue word needed (PS1_RESIDUE); excluded: UB: stack residue. |
| `func_8004B414` | 24 / 1635 | 408 / 440 | untried; prior: volatile first read steers order; excluded: device (volatile). |
| `func_8005B85C` | 24 / 2130 | 296 / 304 | untried; prior: slot kept in a1; b7D/w6C read twice; excluded: same field twice, D7 still applies. |
| `func_80058F18` | 25 / 630 | 988 / 996 | untried; prior: sll/sra operand placed in delay slot; excluded: scheduling, no ruling. |
| `func_800598C8` | 30 / 542 | 628 / 636 | untried; prior: s3/s0 slot and frame 0x38 vs 0x30; excluded: regalloc dead end (r2: 22 lines in place, pad[4] 26). |
| `func_8004AC8C` | 31 / 1645 | 500 / 508 | untried; prior: tail and branch shape; excluded: tail/branch shape, no ruling. |
| `Hud_draw_life_gauge` | 34 / 220 | 824 / 824 | untried; prior: move s5,zero solely for a delay slot; excluded: device: unset local / early reset. |
| `func_800514FC` | 44 / 900 | 1144 / 1140 | untried; prior: original passes a0 only, callee reads a1: R2 not allowed; excluded: callee reads missing param, R2 fails. |
| `func_8005DE28` | 45 / 2120 | 276 / 276 | untried; prior: Map_view_cell_size store scheduled after wrong load; excluded: scheduling, 13 store orders tried. |
| `func_8005AB78` | 46 / 1515 | 300 / 304 | untried; prior: repeated state/cursor loads (same field twice); excluded: same field twice, D7 still applies. |
| `func_8005BFC0` | 48 / 1530 | 296 / 292 | untried; prior: quotient order and registers; excluded: regalloc dead end. |
| `func_8005D6E8` | 48 / 4530 | 124 / 216 | untried; prior: unused frame, byte-offset induction, cross-object index; in (Q4): r2 48 lines (124 vs 216 B); Q4 covers only the frame, the byte-offset induction, D_800BBD98 cross-object index and 8 stores for memset remain; stays FUNCTIONAL. |
| `func_8005BCE4` | 51 / 2970 | 552 / 556 | untried; prior: gradient base scheduling and registers (pp++ form tried 10-31); excluded: regalloc/scheduling, R5 form already tried. |
| `Moji_cmd_CE_name_entry` | 55 / 1513 | 1320 / 1316 | untried; prior: register roles differ; excluded: regalloc dead end. |
| `func_8004F44C` | 57 / 888 | 1136 / 1136 | untried; prior: tail sharing and store scheduling; excluded: scheduling, no ruling. |
| `func_8004920C` | 58 / 1977 | 592 / 572 | untried; prior: copy/loop registers and frame; excluded: regalloc. |
| `func_80051F08` | 66 / 939 | 1568 / 1568 | untried; prior: no single original sibling found for full +0xC0..0xCF gap. |
| `func_80048EA4` | 66 / 1207 | 904 / 872 | untried; prior: copy/loop registers and frame; excluded: regalloc. |
| `func_8004E490` | 67 / 2150 | 704 / 704 | untried; prior: clip-edge registers; excluded: regalloc dead end. |
| `func_8004AF28` | 69 / 1701 | 720 / 696 | untried; prior: loop, callee and coordinate registers; excluded: regalloc dead end. |
| `Moji_cmd_B8_answer_list_build` | 69 / 2518 | 928 / 928 | untried; prior: extra callee-saved register s6; excluded: regalloc dead end. |
| `func_8004E750` | 71 / 2195 | 704 / 704 | untried; prior: clip-edge registers; excluded: regalloc dead end. |
| `func_8005CCF4` | 73 / 1890 | 504 / 520 | untried; prior: frame 0x38 vs 0x30, division and packet-store scheduling; in (Q4): r2 50 lines (score 1708) with the pad, frame 0x38 matches, 504 vs 520 B (x kept in s6 + copy s3); searched before; stays FUNCTIONAL. |
| `func_8004ECD0` | 77 / 2360 | 704 / 704 | untried; prior: clip-edge registers; excluded: regalloc dead end. |
| `func_8005ACA8` | 78 / 1635 | 1964 / 1964 | untried; prior: absolute scalar vs gp-relative; excluded: D1 gp-relative gap. |
| `func_80052B04` | 79 / 1126 | 1620 / 1620 | untried; prior mainbig5 typed box/part/tail/scratch probes left allocation and scheduling differences |
| `func_800497CC` | 87 / 1097 | 1120 / 1112 | untried; prior: register roles differ; excluded: regalloc dead end. |
| `func_8004EF90` | 87 / 4895 | 428 / 448 | untried; prior: offsets hoisted up front (not R7), registers; excluded: scheduling/regalloc, not R7. |
| `func_800501E8` | 88 / 3209 | 532 / 536 | untried; prior: block layout and register rotation; excluded: regalloc dead end. |
| `func_8005C2B8` | 106 / 2175 | 1132 / 1128 | untried; prior: gp-relative scalar vs absolute array; excluded: D1 gp-relative gap. |
| `func_80053B40` | 106 / 2769 | 1976 / 1980 | untried; prior: new single-sibling gap probe 67 lines/2510/1976 B, restored; scheduling remains. |
| `func_80049470` | 106 / 3627 | 768 / 764 | untried; prior: callback and result registers; excluded: regalloc dead end. |
| `func_8004FF14` | 114 / 5161 | 744 / 724 | untried; prior: multiply order and registers; excluded: scheduling, no ruling. |
| `func_8004EA10` | 134 / 6250 | 660 / 704 | untried; prior: clip-edge registers; excluded: regalloc dead end. |
| `func_8005E144` | 135 / 985 | 2228 / 2228 | untried; prior: register choice only; excluded: regalloc dead end (12 forms retried). |
| `func_8004F150` | 138 / 5965 | 700 / 764 | untried; prior: regalloc and hoisting; excluded: regalloc dead end. |
| `func_80051BE4` | 147 / 12694 | 704 / 804 | untried; prior: dispatch and retry registers; excluded: regalloc dead end. |
| `func_8004B6AC` | 168 / 5278 | 1824 / 1820 | untried; prior: cc1 keeps addresses of 0xC2/0xD2/0xC4 in registers; excluded: regalloc dead end. |
| `Moji_cmd_E9_number_entry` | 178 / 5963 | 1832 / 1828 | untried; prior: frame 0x80 vs 0x90; excluded: regalloc dead end. |
| `func_80050C2C` | 199 / 1000 | 2256 / 2256 | untried; prior: regalloc; permuter hit only inside do-while(0); excluded: regalloc/device (do-while(0)). |
| `func_8004A060` | 343 / 2170 | 3112 / 3116 | untried; prior: 3116 B, regalloc, tails; excluded: regalloc, size. |
| `func_8004BDC8` | 1707 / 96888 | 9064 / 9532 | untried; prior: giant rewrite and allocation; excluded: regalloc dead end (9.5 KB). |

## Family and scope

`tools/families.py --json` found only the 304 B pair `func_8005AB78` /
`func_8005B85C` among pool members. Both are in this pool, unchanged; no
out-of-pool member or promoted copy is omitted. `Contact_carry_position` has no family
copy in that inventory. No compiler configuration, shared declaration,
fixture, claim row, protected function or other source file changed.
The normal and sanitizer farm suites belong to the orchestrator per brief.
