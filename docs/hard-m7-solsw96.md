# m7-solsw96 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`, branch `solsw96`.
Initial checkpoint: **0 promoted / 4 fresh misses / 19 untried beyond measurement and history screening**.
Conversion work resumed at 21:10 PST on 2026-11-04; the resumed phase below is in progress.
All 23 pool entries remain unchanged FUNCTIONAL. No production source, guard,
declaration, compiler setting, symbol, fixture or claim changed. No permuter,
farm test or local PC test ran. The first batch ended at 20:49 PST on
2026-11-04. The orchestrator clarified that conversions stop at 02:00 on
Thursday 2026-11-05, with the report due at 02:30 that night.

## Method

`make expected` supplied the initially absent expected objects. Every pool entry
was measured with `.venv/bin/python tools/diff.py FUNC --nonmatching`, using
the current linked ELF. The configured -O2 pipelines are unchanged:
`game_800155A4.c` and `game_80031618.c` use their existing -G0 cuts;
`game_80037534.c` uses -G32. The sandboxed legacy compiler failed before
producing assembly (`MASPSX FileNotFoundError: '-G0'`); successful measurements
used authorized execution outside that restriction. Setup failures are not scores.

History was searched for every pool symbol before selecting new forms. The
closest entries were screened first, including their refused devices. Fresh
probes compiled an isolated temporary translation unit with only the selected
FUNCTIONAL group enabled as plain C; neighboring groups stayed assembly.
`gprobe.compile_c` used the real source path's compiler configuration, and
`diff.diff_function` used the current linked ELF and original-symbol resolver.
Whole-unit NON_MATCHING and isolated scores are listed separately because
unrelated guarded bodies change section offsets and relocation renderings.
All temporary sources, objects and listings stayed under `/tmp/m7-solsw96`.

## Fresh misses

### func_80031F84 (about two focused minutes)

Prior: `hard-m7-retry10d.md`, `hard-m7-mainretry3.md`,
`hard-m7-farmhits12.md`, `hard-m7-functd7.md`, `hard-m7-lane4i.md`,
`hard-m7-retry11b.md` and `hard-m7-solsw2.md`.
The full-word `s32 flag` parameter and existing `s16 angle` remain unchanged.
Neither the refused narrower flag parameter nor the unset-local match was used.

Two complete-arm rewrites apply the 2026-11-02 arm-duplication ruling. One
selects the two/four-window mode first and places the full bearing calculation
in each arm. The other places the full mode computation after the bearing call
in each position-selection arm. Both retain the original opaque call and its
arguments on every path. C90 declaration scopes were corrected after an initial
scratch parse error; that failed preparation supplies no score.

| Isolated form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| Control | 5 / 25 | 308 / 308 |
| Complete mode arms | 30 / 2068 | 348 / 308 |
| Complete position-selection arms | 58 / 4488 | 476 / 308 |

Neither matches. The control still swaps the angle/flag saved registers.

### func_80037CD8 (about one focused minute)

Prior: `hard-m7-mainrule1.md`, `hard-m7-maineighth1.md`,
`hard-m7-mainfix1.md`, `hard-m7-solsw15.md`, `hard-m7-solsw24.md`,
`hard-m7-solsw41.md`, `hard-m7-solsw57.md` and `hard-m7-retry14b.md`.
The original control's zero retains both the frame pad and expressly refused
per-iteration invariant recomputation; it is not promotion evidence.

Both new forms remove the pad and compute the record offset once after reading
the record number. Each keeps the real indexed direction arrays, range gates,
map reloads and stack operations. The first uses genuine goto back edges
(2026-11-01 goto-loop ruling); the second uses nonempty do loops over the
eight/four neighbors. Earlier typed-record and direction-cursor forms were not
replayed. No frame slot or additional sibling claim was introduced.

| Isolated form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| Original control, refused devices | 0 / 0 | 648 / 648 |
| Goto neighbor loops, no pad, invariant offset | 87 / 2716 | 612 / 648 |
| Do neighbor loops, no pad, invariant offset | 33 / 376 | 640 / 648 |

The do-loop form retains a smaller frame and different register allocation.
No source change was retained.

### func_80031D5C (about one focused minute)

Prior: `hard-ptrorder.md` (the function's section),
`hard-m7-mainold1.md`, `hard-m7-mainseventeenth1.md`,
`hard-m7-retry3a.md`, `hard-m7-retry11b.md` and `hard-m7-solsw2.md`.
Earlier unsigned arithmetic, result-as-limit, ternary and early-return attempts
were screened. New forms instead reuse a fully consumed parameter in the
backward arm (2026-11-02 consumed-local reuse): the difference parameter becomes
the narrowed comparison limit after the result is computed, or the normalized
angle parameter becomes the backward distance before its comparison.
The shared prototype, result narrowing and all branch inequalities stay intact.

| Isolated form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| Control | 8 / 105 | 112 / 112 |
| Consumed difference parameter becomes limit | 18 / 495 | 112 / 112 |
| Consumed angle parameter becomes backward distance | 16 / 730 | 112 / 112 |

Both worsen allocation/scheduling; unchanged FUNCTIONAL retained.

### func_80037FB4 (about one focused minute)

Prior: `hard-m7-mainuntried3.md`, `hard-m7-mainretry4.md`,
`hard-m7-mainretry5.md`, `hard-m7-mainmid1.md`, `hard-m7-solsw24.md`
and `hard-m7-solsw57.md`. Earlier vector/matrix snapshots, per-use shift
reloads and alternate global declarations were not replayed.

Fresh forms sequence the original sine/cosine calls explicitly through two
word-sized locals, fully consuming each result before assigning its next value.
The original calls have sine(yaw)/cosine(pitch), sine(pitch), then
cosine(yaw)/cosine(pitch) order for each vector. The first form does this for
the scaled vector, the second for the unscaled vector, and the third for both.
Vector component loads remain after their trigonometric calls. This applies
ordinary call sequencing and the 2026-11-02 consumed-local reuse rule; no
constant, narrow copy, fake pointer, barrier or new frame slot was added.

| Isolated form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| Control | 106 / 6176 | 908 / 880 |
| Sequence scaled-vector calls | 123 / 6564 | 908 / 880 |
| Sequence unscaled-vector calls | 108 / 6206 | 908 / 880 |
| Sequence both | 125 / 6604 | 908 / 880 |

No match or retained score-only change. The existing assembly-derived fixture
and explicit matrix-padding preservation remain unchanged.

## Initial pool census

Figures below are whole-unit NON_MATCHING baselines, sorted by differing-line
count. Every entry is unchanged at the base. Untried means no fresh source-form
trial, rather than no measurement or screening. Fresh-miss details are above;
other entries received less than one focused minute each, excluding shared
expected-object setup, scoring and history search.

| Function | NM lines / score | Generated / original bytes | Disposition / prior evidence |
| --- | ---: | ---: | --- |
| `func_80037CD8` | 0 / 0 | 648 / 648 | Fresh miss above: device-free neighbor loops; old zero retains devices. |
| `func_80039B80` | 4 / 20 | 36 / 36 | Untried: parked one without loop; plain if/switch/while/reuse forms already miss (solsw24/57, retry14b). |
| `func_800175FC` | 4 / 400 | 8 / 24 | Untried: machine stack restore; same boundary and history as 175D8. |
| `Camera_move_start_scene_hold` | 6 / 30 | 80 / 80 | Untried: parked zero/mark; real two-byte view and reordered saves already miss (solsw41/57, retry14b). |
| `func_8003B4BC` | 6 / 35 | 132 / 132 | Untried: address-add operands; negated index and PS1_A/PS1_P round trip refused (lane4g/4h, solsw2/37/49). |
| `func_800175D8` | 6 / 600 | 8 / 32 | Untried: machine stack save/switch; native no-op, not plain C (solsw21/52, mainsmall1). |
| `func_80031D5C` | 9 / 110 | 112 / 112 | Fresh miss above: consumed-parameter reuse. |
| `func_8003B540` | 10 / 60 | 116 / 116 | Untried: same address-order device; rows, snapshots and positive guards already miss (solsw37/49/66). |
| `func_80031F84` | 12 / 60 | 308 / 308 | Fresh miss above: complete arms; narrower flag parameter remains refused. |
| `func_80015DB4` | 18 / 300 | 308 / 308 | Untried: OT row/head/tail and read/declaration-order forms already miss (solsw21/52/67). |
| `func_80039E50` | 25 / 505 | 348 / 348 | Untried: early load has no intervening call; grouping/reuse forms exhausted (retry10d, solsw41/57). |
| `func_800316BC` | 26 / 1440 | 124 / 120 | Untried: loop/global reload and slot-copy scheduling; typed-slot/snapshot forms exhausted (solsw2, mainretry1, mainold1). |
| `func_80031734` | 27 / 1445 | 124 / 120 | Untried: same allocator gap; typed slots/snapshots and hit-branch indices already logged (solsw2, mainseventeenth1). |
| `func_8003A264` | 28 / 590 | 336 / 336 | Untried: source-load/store scheduling; arc, independent stores and arms already miss (solsw24/41/57, mainretry4/5). |
| `func_8003AD14` | 50 / 277 | 1068 / 1068 | Untried: table/walk registers and spills; constants, snapshots and bounded row cursors already miss (solsw37/49/66). |
| `func_80031AA4` | 53 / 1565 | 328 / 328 | Untried: exact scalar-for-array extern form is refused UB (mainretry1, retry11b, solsw2). |
| `func_800394AC` | 67 / 5665 | 316 / 316 | Untried: copies and initial loads/stores; typed/snapshot/half-copy forms already miss (mainretry4/5, solsw24/57). |
| `func_80039A60` | 68 / 5615 | 256 / 288 | Untried: switch/copy-loop and original jump-table alignment; no padding workaround (mainsecond1, solsw24/57). |
| `func_80016E90` | 74 / 3919 | 328 / 324 | Untried: display address lifetime and scheduling; cursor/constants already tried (solsw21/52, mainleast1). |
| `func_80038648` | 86 / 3778 | 628 / 588 | Untried: array/scalar aliases and negative-base obstacles; argument scheduling (solsw24/57, mainuntried1, lane6gap1). |
| `func_80037FB4` | 106 / 6176 | 908 / 880 | Fresh miss above: explicit trig sequencing and consumed results. |
| `func_8003A918` | 122 / 8694 | 808 / 780 | Untried: normal/scaling allocation and size; consumed-max and vertex forms already miss (solsw24, mainretry4/5). |
| `func_80038894` | 209 / 2185 | 2628 / 2616 | Untried: original unwritten vector word versus defined zero; call/allocation gaps (solsw24/57, mainbig5, lane6). |

## Families, naming and questions

`tools/families.py --json` reported 1,102 families; none contains any of these
23 exact main symbols. There is no family form to port or foreign copy to list.
No promotion means no fixture retirement or new naming pass. The task's note
is appended to `docs/naming-log.md`; no names-table row or `[sym]` commit is
justified. No new ruling question or unruled MATCHING form is submitted.


## Resumed conversion phase: progress checkpoint

The 20:49 closure was premature. Work resumed at 21:10 under the explicit
orchestrator clarification. The existing commit is retained; this checkpoint
records additional hand-written probes, not final closure. No source form has
been retained and no new test or farm run has been launched. The original
configured compilers, current linked ELF and isolated-probe method still apply.

The original-frame audit corrects the earlier blanket description of CD8's pad:
`func_800545C8` alone has a 0x20 frame with only s0/ra at +0x18/+0x1C and
no stack address formation; it covers the whole +0x10..+0x17 gap. It was
already named in mainrule1 Q4. That evidence does not legalize the separately
refused per-iteration invariant recomputation, which every resumed CD8 trial
removes. No second sibling or cross-overlay frame was combined.

New work covers consumed input reuse, real loop back edges, true corner/record
arrays, complete arms, independent initialization orders and coherent typed
camera fields. The geometry constants without a loop, narrower ABI, scalar
array alias, empty wrapper, integer pointer round trip and unset-local hits
remain excluded. No permuter or automatic mutation search was used.

The camera-reset table study adds a scratch absolute anchor `D_8009A55C` at
the original last-word address minus 15 words. A real 16-word array then
contains every reverse-loop index, eliminating the before-array pointer.
The scratch ELF is a copy of the current ELF with only that extra symbol;
its code is unchanged. These rows are scratch evidence only: any promotion
would require a real symbol declaration and a normal linked MATCH. The two
real extents tested are the four-word saved position and 0xE4-byte camera.
The typed reset/turnaround records have exact PS1_LAYOUT assertions.

All numbers below are isolated control/trial lines and scores; sizes are
generated/original when they differ, otherwise the original function size.

### func_80037CD8 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-cell-reuse | 30 / 355 | 640 / 648 |
| resume-cell-reuse-no-slot | 34 / 381 | 640 / 648 |
| resume-destructive-return | 29 / 350 | 640 / 648 |
| resume-return-unscoped | 29 / 350 | 640 / 648 |
| resume-do-fallback-offset | 32 / 470 | 644 / 648 |
| resume-do-low-before-high | 32 / 470 | 644 / 648 |
| resume-do-cell-reuse | 40 / 510 | 644 / 648 |
| resume-do-unsigned-offset | 40 / 510 | 644 / 648 |

### func_8003B4BC resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 1 / 10 | unchanged |
| resume-group-to-shift | 4 / 25 | unchanged |
| resume-record-to-shift | 7 / 45 | unchanged |
| resume-group-to-choice | 1 / 10 | unchanged |
| resume-stage-to-choice | 15 / 475 | 140 / 132 |

### func_8003B540 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 5 / 35 | unchanged |
| resume-record-to-shift | 27 / 1085 | 120 / 116 |
| resume-stage-to-shift | 29 / 1315 | unchanged |

### func_80031D5C resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-target-to-result | 12 / 120 | unchanged |
| resume-current-to-result | 12 / 125 | unchanged |
| resume-explicit-clamp-join | 8 / 105 | unchanged |
| resume-complete-wrap-arms | 8 / 105 | unchanged |
| resume-complete-backward-arms | 22 / 1100 | 104 / 112 |

### func_80031F84 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-mode-to-bearing | 24 / 523 | 300 / 308 |
| resume-result-to-bearing | 28 / 1210 | 292 / 308 |
| resume-branch-result-reuse | 23 / 615 | 300 / 308 |
| resume-default-in-four-window-arm | 30 / 806 | 300 / 308 |

### func_80015DB4 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 8 / 250 | unchanged |
| resume-tail-derived-head | 34 / 450 | 300 / 308 |
| resume-db-before-tail | 34 / 450 | 300 / 308 |
| resume-cursor-to-tail | 32 / 780 | 300 / 308 |
| resume-small-tag-pointer | 8 / 250 | unchanged |

### Camera_move_start_scene_hold resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-unsigned-sentinel-store | 7 / 235 | unchanged |
| resume-read-only-phase-view | 7 / 235 | unchanged |
| resume-unsigned-save-before-replace | 7 / 235 | unchanged |

### func_800316BC resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-header-words-char-mask | 7 / 610 | unchanged |
| resume-mark-before-clear | 7 / 610 | unchanged |
| resume-header-state-before-tail | 8 / 470 | unchanged |
| resume-used-to-new-bitmap | 18 / 830 | unchanged |
| resume-ascending-zero-fields | 9 / 615 | unchanged |

### func_80031734 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-header-words-char-mask | 7 / 610 | unchanged |
| resume-mark-before-clear | 7 / 610 | unchanged |
| resume-header-state-before-tail | 8 / 470 | unchanged |
| resume-used-to-new-bitmap | 18 / 830 | unchanged |
| resume-ascending-zero-fields | 9 / 615 | unchanged |

### func_80039E50 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 8 / 140 | unchanged |
| resume-copy-start-triplet | 49 / 3160 | 360 / 348 |
| resume-copy-after-transition | 49 / 2960 | 360 / 348 |
| resume-normalize-copied-yaw | 48 / 2915 | 360 / 348 |

### func_80016E90 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 74 / 3919 | 328 / 324 |
| resume-color-before-geometry | 73 / 5411 | 328 / 324 |
| resume-color-after-blend-mode | 71 / 4804 | 328 / 324 |
| resume-blend-with-command | 73 / 4844 | 304 / 324 |
| resume-horizontal-edges-together | 74 / 3784 | 328 / 324 |

### func_8003AD14 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 16 / 107 | unchanged |
| resume-record-cursor | 109 / 5477 | 956 / 1068 |
| resume-block-record-index | 96 / 5162 | 960 / 1068 |
| resume-record-cursor-stage-snapshot | 109 / 5445 | 956 / 1068 |

### func_80038648 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 82 / 3758 | 628 / 588 |
| resume-real-history-vector-extent | 81 / 3653 | 624 / 588 |
| resume-real-camera-and-history-extents | 81 / 3653 | 624 / 588 |
| resume-encompassing-reverse-table | 81 / 3653 | 624 / 588 |
| resume-bounded-table-post-clear-loads | 14 / 580 | 600 / 588 |
| resume-real-reset-fields | 27 / 624 | 600 / 588 |
| resume-coherent-reset-fields | 27 / 624 | 600 / 588 |
| resume-reset-flag-before-tuning | 27 / 624 | 600 / 588 |
| resume-array-word-parameters | 27 / 624 | 600 / 588 |
| resume-real-word-array | 27 / 624 | 600 / 588 |
| resume-real-word-array-unsized-context | 27 / 624 | 600 / 588 |

### func_8003A918 resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 122 / 8694 | 808 / 780 |
| resume-signed-largest-component | 163 / 11944 | 964 / 780 |
| resume-real-corner-array | 163 / 11944 | 964 / 780 |
| resume-colour-object-copy | 162 / 10832 | 948 / 780 |
| resume-colour-copy-postdecrement | 162 / 11582 | 960 / 780 |

### func_800394AC resumed probes

| Form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 59 / 5200 | unchanged |
| resume-remove-carried-input-loads | 66 / 5155 | unchanged |
| resume-coherent-cache-free-camera | 13 / 630 | unchanged |
| resume-heading-through-goal | 13 / 630 | unchanged |
| resume-angles-before-height | 13 / 630 | unchanged |
| resume-angles-after-height | 13 / 630 | unchanged |
| resume-state-completion-last | 0 / 0 | unchanged |
| resume-target-uses-height-field | 13 / 630 | unchanged |
| resume-target-before-state-clear | 0 / 0 | unchanged |

Conversion remains active. Final counts, per-function minutes, checks and report will supersede this checkpoint.
