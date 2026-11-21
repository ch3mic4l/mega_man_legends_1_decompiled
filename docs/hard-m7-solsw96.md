# m7-solsw96 r1: FUNCTIONAL-to-MATCHING retries

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`, branch `solsw96`.
Final result: **1 promoted / 17 fresh misses / 5 untried with fixed exclusions**.
All 23 entries were scored. Every non-excluded entry received new hand-written
source forms. Only `Camera_reverse_transition` was promoted;
the other 22 bodies and all existing fixtures remain unchanged. No compiler
setting, declaration in another unit, actual symbol name or claim changed.

The initial closure at 20:49 was premature. The orchestrator clarified the
cutoff as Thursday 2026-11-05 02:00, report by 02:30. Work resumed at 21:10
on 2026-11-04 and finished conversion at 2026-11-04 22:13 PST, after all non-excluded
entries received bounded retries. The two earlier documentation commits are
retained. No permuter, farm test or local pc-test ran.

## Promotion: Camera_reverse_transition

- Conversion: `1e780f0c15b3128fd94690181afc3fa9ee44a2d2`.
- Separate naming pass: `e3ed9bb14dd04c36c4957c6c8fb00c71246a76de`.
- Normal address-resolved `tools/diff.py Camera_reverse_transition --unit main/game_80037534`:
  **MATCH, 316/316 B**. `make check` verifies all 251 files and the disc image.
- Initial whole-NON_MATCHING: 67 lines / score 5665. Isolated old control:
  59 / 5200, 316 B. Coherent cache-free CameraWork: 13 / 630, 316 B.
  Completing the target-height assignment before clearing the independent
  state byte gives zero. Moving both completion bytes last also gives zero;
  the smaller target/state reorder was retained.

The existing CameraWork definition was moved unchanged above its new user.
Its PS1_LAYOUT remains 0xE4, and its real Vec16 members retain their four-word
arrays. No new overlapping view, scalar array alias, field width, ABI, frame
slot, word cast or scheduling operation is introduced. The two old input
carry temporaries were removed. The complete target-height output assignment
now precedes the distinct state-byte clear, under the 2026-11-01 independent
store and 2026-11-02 independent field-read/store rulings. No moved statement
reads the field another moved statement writes; no call or volatile access
lies between them. The target-vector copy still precedes its overlapping Y
edit. There is no separately hoisted input read.

Formlint simplifications were applied before the conversion commit: remove
the optional unsigned-byte cast and cache the repeated heading in a NEW s32
local at its first use, directly before its two dependent stores. The home
vector remains read twice with the required comment: caching it gives
48 differing lines and grows 316 to 360 B. Final per-function formlint:
`1 variants, 0 PLAIN MATCHES, 0 NEEDED without a comment`; the one NEEDED
home finding has `comment: yes`. The normal linked comparison still MATCHes.

The independent assembly-derived fixture remains registered and unchanged;
its execution is left to the orchestrator, as the brief requires. The short
human comment and readable `camera`/`heading` locals are in the naming commit.
`Camera_reverse_transition`, `Camera_work` and `Player_pos_y` are proposal
rows only: actual renames reach callers/data users/fixture consumers outside
the pool. No other function body or shared type layout changed.

## Method and prior history

`make expected` supplied initially absent expected objects. Every pool entry
was measured with `tools/diff.py FUNC --nonmatching` and a current linked ELF.
The configured -O2 pipelines are unchanged: game_800155A4.c and
game_80031618.c use their existing -G0 cuts; game_80037534.c uses -G32.
Initial sandbox MASPSX `FileNotFoundError: '-G0'` failures supplied no scores;
the authorized outside-sandbox compiler path produced the measurements.

Every symbol was searched in prior hard logs. The relevant retry, ptrorder,
mainrule1, original coder logs and solsw2/10/15/21/24/37/41/49/52/57/66/67
sections were screened before new forms. Logged refusals and old controls
were not represented as fresh techniques. Earlier controls used again for
context are explicitly labelled control below. The resumed raw/cached-read
experiments are diagnostic misses, not unruled promotions.

Fresh probes activate only the selected guarded body in a temporary TU,
leaving other FUNCTIONAL groups as assembly and already MATCHING functions
as C. They use the real source path's configured gprobe.compile_c pipeline,
diff.diff_function, original symbols and a current linked ELF. Whole-unit
NON_MATCHING counts and isolated counts are kept separate. Temporary sources,
objects and listings remain under `/tmp/m7-solsw96`. Setup/parse failures are
excluded from the figures. No automated mutation search was used.

## Forms and remaining misses

### func_80037CD8

Prior mainrule1, maineighth1, mainfix1, solsw15/24/41/57 and retry14b.
Removed the per-iteration invariant product; tried real goto/do loops,
branch-local invariant offsets, a real destructive-path exit and reuse of the
fully consumed packed-cell parameter. The retained old zero is refused because
of its invariant recomputation. Correction to the first checkpoint: original
Moji_cmd_87_wait_color ALONE has a 0x20 frame with only s0/ra at +0x18/+0x1C and no
formed stack address, covering the complete +0x10..+0x17 slot. It is already
named in mainrule1 Q4. This does not excuse the separate recomputation device.
Best fresh score 350 (29 lines, 640/648 B); no match.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| control | 0 / 0 | 648 / 648 |
| goto-neighbors | 87 / 2716 | 612 / 648 |
| do-neighbors | 33 / 376 | 640 / 648 |
| resume-cell-reuse | 30 / 355 | 640 / 648 |
| resume-cell-reuse-no-slot | 34 / 381 | 640 / 648 |
| resume-destructive-return | 29 / 350 | 640 / 648 |
| resume-return-unscoped | 29 / 350 | 640 / 648 |
| resume-do-fallback-offset | 32 / 470 | 644 / 648 |
| resume-do-low-before-high | 32 / 470 | 644 / 648 |
| resume-do-cell-reuse | 40 / 510 | 644 / 648 |
| resume-do-unsigned-offset | 40 / 510 | 644 / 648 |

### func_80039B80

Prior mainsecond1, retry10a, solsw24/57 and retry14b.
A new shared switch exit misses at 7 / 240, 36 B. Returning the false input
status was question-only if exact (a manufactured use must not steer the
allocation); it also misses at 3 / 20, so no ruling request is submitted.
The parked one-without-loop device was never restored.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-shared-switch-return | 7 / 240 | 36 / 36 |
| resume-question-inactive-status-value | 3 / 20 | 36 / 36 |

### Camera_move_start_scene_hold

Prior devsweep1, mainsecond1, lastasm2, retry10a, solsw15/41/57 and
retry14b. Removed parked zero/mark locals; used word-sized saved values,
unsigned-character sentinel writes, a read-only byte view and save-before-
replace ordering. Best fresh 7 / 235, 80 B. The separate state-byte address
formation still misses. No constant-without-loop form was retained.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-unsigned-sentinel-store | 7 / 235 | 80 / 80 |
| resume-read-only-phase-view | 7 / 235 | 80 / 80 |
| resume-unsigned-save-before-replace | 7 / 235 | 80 / 80 |

### Stage_choice_increment

Prior lane4b/g/h, mainfifteenth1, mainrule1 and solsw2/37/49/66.
Reused consumed group/record/stage values for the shift or decoded choice.
The best fresh group-to-choice form ties the 1-line/score-10 control at 132 B.
The address add's operand order remains. Neither cancelling negation nor the
refused PS1_A/PS1_P operand-order round trip was replayed.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 1 / 10 | 132 / 132 |
| resume-group-to-shift | 4 / 25 | 132 / 132 |
| resume-record-to-shift | 7 / 45 | 132 / 132 |
| resume-group-to-choice | 1 / 10 | 132 / 132 |
| resume-stage-to-choice | 15 / 475 | 140 / 132 |

### func_80031D5C

Prior ptrorder, retry3a/11b, mainold1, mainseventeenth1 and solsw2.
Tried defined modular arithmetic with consumed target/current/difference
parameters, complete wrapping/backward arms and a real shared clamp join.
The best new wrap/join forms tie 8 lines / score 105 at 112 B. No narrowed ABI,
empty wrapper or unassigned value was introduced.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| control | 8 / 105 | 112 / 112 |
| reuse-difference-as-limit | 18 / 495 | 112 / 112 |
| reuse-angle-as-backward-distance | 16 / 730 | 112 / 112 |
| resume-target-to-result | 12 / 120 | 112 / 112 |
| resume-current-to-result | 12 / 125 | 112 / 112 |
| resume-explicit-clamp-join | 8 / 105 | 112 / 112 |
| resume-complete-wrap-arms | 8 / 105 | 112 / 112 |
| resume-complete-backward-arms | 22 / 1100 | 104 / 112 |

### Stage_choice_set

Same packed-choice history and boundary as B4BC. Reused consumed
record or stage values for the shift. Neither improves the 5-line/score-35,
116-byte isolated control. No state masking or address device was introduced.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 5 / 35 | 116 / 116 |
| resume-record-to-shift | 27 / 1085 | 120 / 116 |
| resume-stage-to-shift | 29 / 1315 | 116 / 116 |

### func_80031F84

Prior retry10d, farmhits12, functd7, lane4i, retry11b and solsw2.
Tried complete mode/position arms, consumed mode/result reuse and full-word
low-halfword normalization/predicates after the call. A named full-word mode
predicate ties the 5-line/score-25, 308-byte control. The saved angle/flag
register swap remains. The word-compatible s32 flag parameter is unchanged;
no refused u16 parameter or unset-local hit was used.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| control | 5 / 25 | 308 / 308 |
| mode-arms | 30 / 2068 | 348 / 308 |
| position-arms | 58 / 4488 | 476 / 308 |
| resume-mode-to-bearing | 24 / 523 | 300 / 308 |
| resume-result-to-bearing | 28 / 1210 | 292 / 308 |
| resume-branch-result-reuse | 23 / 615 | 300 / 308 |
| resume-default-in-four-window-arm | 30 / 806 | 300 / 308 |
| resume-normalize-mode-word | 12 / 336 | 308 / 308 |
| resume-mode-predicate-word | 15 / 343 | 308 / 308 |
| resume-named-mode-predicate | 5 / 25 | 308 / 308 |

### func_80015DB4

Prior mainninth1, mainretry3, mainrule1, swfix18 and solsw21/52/67.
Derived the table head from the real last element, advanced a real cursor to
the last element, and named the actual small-table tag at immediate use.
The small-tag form ties 8 lines / 250 at 308 B. Endpoints stay in the true
4096-word row, all addresses are formed after the final opaque call, and
libgpu addPrims is unchanged. No new early pointer or OT mask was used.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 8 / 250 | 308 / 308 |
| resume-tail-derived-head | 34 / 450 | 300 / 308 |
| resume-db-before-tail | 34 / 450 | 300 / 308 |
| resume-cursor-to-tail | 32 / 780 | 300 / 308 |
| resume-small-tag-pointer | 8 / 250 | 308 / 308 |

### func_80039E50

Prior card-t9zy, retry10d, mainrule1 and solsw24/41/57.
Tried a real nested three-word current/start record copy, copied-yaw
normalization, complete independent player-flag placement groups and standard
position object copies. Flag and position-copy variants tie 8 / 140 at 348 B.
No manually hoisted plain read, loop-free constant local or reload barrier
was introduced. The source load/0x200 store schedule remains.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 8 / 140 | 348 / 348 |
| resume-copy-start-triplet | 49 / 3160 | 360 / 348 |
| resume-copy-after-transition | 49 / 2960 | 360 / 348 |
| resume-normalize-copied-yaw | 48 / 2915 | 360 / 348 |
| resume-existing-arc-control | 8 / 140 | 348 / 348 |
| resume-player-flag-before-init | 8 / 140 | 348 / 348 |
| resume-player-flag-after-copy | 8 / 140 | 348 / 348 |
| resume-player-flag-after-geometry | 8 / 140 | 348 / 348 |
| resume-standard-position-copy | 8 / 140 | 348 / 348 |
| resume-copy-with-coherent-input-fields | 8 / 140 | 348 / 348 |

### func_800316BC

Prior mainretry1, mainold1, mainseventeenth1, retry11b and solsw2.
A full layout-checked slot uses actual word fields and character access to
its flag byte. Tried hit-only record selection, the original bitmap snapshot,
independent initialization groups and reuse of the consumed bitmap value.
Best fresh score 470 (8 lines, 120 B); the global bitmap store still schedules
among the header clears differently. No scalar array alias, duplicate slot
pointer or dummy label was used.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-header-words-char-mask | 7 / 610 | 120 / 120 |
| resume-mark-before-clear | 7 / 610 | 120 / 120 |
| resume-header-state-before-tail | 8 / 470 | 120 / 120 |
| resume-used-to-new-bitmap | 18 / 830 | 120 / 120 |
| resume-ascending-zero-fields | 9 / 615 | 120 / 120 |

### func_80031734

Same allocator forms as 316BC, applied only to this in-pool sibling at
its own 0x50 stride and 32-slot bound. Best fresh 8 / 470, 120 B. No matching
family form exists to port. The shared native prototype and flag semantics
are unchanged.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-header-words-char-mask | 7 / 610 | 120 / 120 |
| resume-mark-before-clear | 7 / 610 | 120 / 120 |
| resume-header-state-before-tail | 8 / 470 | 120 / 120 |
| resume-used-to-new-bitmap | 18 / 830 | 120 / 120 |
| resume-ascending-zero-fields | 9 / 615 | 120 / 120 |

### func_8003A264

Prior mainretry4/5 and solsw24/41/57. The documented explicit strict
shorter-arc form is a control, not a new technique. New independent player-
flag placements and standard position copies tie 5 / 75, 336 B. The canonical
saved-vector/parameter externs hidden by disabled neighboring groups were
provided only in scratch copies; failed preparation supplies no score.
The no-call source-load/store obstacle remains; no new read carry or barrier.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-explicit-arc-control | 5 / 75 | 336 / 336 |
| resume-player-flag-before-init | 5 / 75 | 336 / 336 |
| resume-player-flag-after-copy | 5 / 75 | 336 / 336 |
| resume-player-flag-after-geometry | 5 / 75 | 336 / 336 |
| resume-standard-position-copy | 5 / 75 | 336 / 336 |
| resume-copy-with-coherent-input-fields | 5 / 75 | 336 / 336 |

### func_8003AD14

Prior lane6, mainfifth1, mainbig5 and solsw2/37/49/66.
Tried actual IDX-record cursors using distinct node/count fields, a bounded
16-record block pointer and the new cursor with the documented immutable
stage context. The best remains the old 16 / 107, 1068-byte isolated control.
Fresh cursors lose size/allocation. No key cursor crosses an inner array,
no logged counter-pair sweep was repeated, and no invariant was recomputed.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 16 / 107 | 1068 / 1068 |
| resume-record-cursor | 109 / 5477 | 956 / 1068 |
| resume-block-record-index | 96 / 5162 | 960 / 1068 |
| resume-record-cursor-stage-snapshot | 109 / 5445 | 956 / 1068 |

### Camera_reverse_transition

Promoted as described above. The table below includes the old control,
cache-free record control and independent state/angle groups that led to the
match. Only the verified target-before-state form and required formlint
simplifications are retained.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 59 / 5200 | 316 / 316 |
| resume-remove-carried-input-loads | 66 / 5155 | 316 / 316 |
| resume-coherent-cache-free-camera | 13 / 630 | 316 / 316 |
| resume-heading-through-goal | 13 / 630 | 316 / 316 |
| resume-angles-before-height | 13 / 630 | 316 / 316 |
| resume-angles-after-height | 13 / 630 | 316 / 316 |
| resume-state-completion-last | 0 / 0 | 316 / 316 |
| resume-target-uses-height-field | 13 / 630 | 316 / 316 |
| resume-target-before-state-clear | 0 / 0 | 316 / 316 |

### func_80016E90

Prior ptrorder, mainsecond1, mainleast1, mainold1 and solsw10/21/52.
Tried independent color/blend/geometry initialization groups, keeping each
primitive's real fields, two original AddPrim calls, all height reads and the
integer cursor (including the end-of-RAM contract). Horizontal edges together
score 3784 (74 lines, 328/324 B); no match. Previously logged geometry locals
without a loop were not revived under the newer refusal.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 74 / 3919 | 328 / 324 |
| resume-color-before-geometry | 73 / 5411 | 328 / 324 |
| resume-color-after-blend-mode | 71 / 4804 | 328 / 324 |
| resume-blend-with-command | 73 / 4844 | 304 / 324 |
| resume-horizontal-edges-together | 74 / 3784 | 328 / 324 |

### func_80038648

Prior mainuntried1, lane6gap1, mainfix1, mainrule1 and solsw24/57.
Measured the real four-word saved-vector and 0xE4 camera extents. A new real
16-word array begins 15 words before the original last-word table symbol;
its reverse integer indices all remain within the array. Only a scratch ELF
copy gained the encoded absolute anchor D_8009A55C at that derived address;
its code was unchanged. This is diagnostic relocation evidence, never normal
promotion proof, and no source/config symbol was installed.

With original post-clear player loads, the existing raw-word form reaches
14 / 580, 600/588 B. The coherent typed-field/real-word-array variants are
27 / 624, 600 B. The signed tick byte and integer table bounds were also
modeled honestly. Parameter-load addressing and late tuning constants remain;
no source form or array-extent change was retained.

| Isolated control/form | Lines / score | Generated / original bytes |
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

### func_80037FB4

Prior mainuntried3, mainretry4/5, mainmid1 and solsw24/57.
Tried explicit trig sequencing with consumed word locals, post-matrix/per-use
shift loads, direct standard MATRIX copies, an aligned MATRIX/byte-array
storage union covering exactly 32 bytes, an overlap-safe local XYZ snapshot
and a nonoverlapping backup-vector object copy. Padding bytes are preserved;
no integer address reconstruction or cast word field access was added.
Best fresh score 3843 (86 lines, 884/880 B); frame/input-copy/shift/trig and
backup-vector allocation still differ. Original FUNCTIONAL source retained.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| control | 106 / 6176 | 908 / 880 |
| sequence-first | 123 / 6564 | 908 / 880 |
| sequence-second | 108 / 6206 | 908 / 880 |
| sequence-both | 125 / 6604 | 908 / 880 |
| resume-direct-matrix-object-copy | 132 / 10191 | 940 / 880 |
| resume-post-matrix-shift-load | 125 / 9046 | 936 / 880 |
| resume-original-shift-call-order | 142 / 8872 | 948 / 880 |
| resume-byte-backed-matrix-image | 97 / 5371 | 876 / 880 |
| resume-matrix-image-storage | 97 / 5371 | 876 / 880 |
| resume-overlap-safe-xyz-snapshot | 125 / 4601 | 896 / 880 |
| resume-backup-vector-object-copy | 97 / 5371 | 876 / 880 |
| resume-matrix-image-per-use-shifts | 86 / 3843 | 884 / 880 |

### func_8003A918

Prior mainuntried2, mainretry4/5, mainmid1 and solsw24/57.
Tried signed-largest-component selection, a real three-word corner array,
a defined colour object copy, original flag reload timing and real
postdecrement loop control. None beats the old 122 / 8694, 808/780 B control.
The input colour code byte remains initialized: the previously refused
unwritten-field form was not used. No cast word colour read, inner-array
overrun or new frame slot was used.

| Isolated control/form | Lines / score | Generated / original bytes |
| --- | ---: | ---: |
| resume-control | 122 / 8694 | 808 / 780 |
| resume-signed-largest-component | 163 / 11944 | 964 / 780 |
| resume-real-corner-array | 163 / 11944 | 964 / 780 |
| resume-colour-object-copy | 162 / 10832 | 948 / 780 |
| resume-colour-copy-postdecrement | 162 / 11582 | 960 / 780 |

## Five untried exclusions

All were measured and screened; none received a new source-form trial.

- func_800175D8 and func_800175FC: machine stack save/switch and restore;
  native no-ops cannot express the original stack register state as plain C.
- func_80031AA4: the only documented exact extern form treats array objects
  as scalars and indexes their addresses; expressly refused on 2026-10-28.
  Array/record forms are already logged. No scalar alias was revived.
- Camera_run_queued_command: original jump table starts at 4 mod 8; the unchanged pipeline's
  switch/copy-loop and rodata alignment do not match. No D1 setting change or
  artificial data/padding is authorized.
- func_80038894: the original blend passes an unwritten fourth vector word;
  defined C explicitly initializes it. The stack-residue device is refused.

## Complete initial census and final disposition

The figures are the immutable whole-unit NON_MATCHING entry measurements.
They are not isolated-trial gains; a zero containing devices is not promotion.

| Function | Entry lines / score | Entry generated / original bytes | Final result |
| --- | ---: | ---: | --- |
| `func_80037CD8` | 0 / 0 | 648 / 648 | unchanged FUNCTIONAL; fresh miss |
| `func_80039B80` | 4 / 20 | 36 / 36 | unchanged FUNCTIONAL; fresh miss |
| `func_800175FC` | 4 / 400 | 8 / 24 | unchanged FUNCTIONAL; excluded, untried |
| `Camera_move_start_scene_hold` | 6 / 30 | 80 / 80 | unchanged FUNCTIONAL; fresh miss |
| `Stage_choice_increment` | 6 / 35 | 132 / 132 | unchanged FUNCTIONAL; fresh miss |
| `func_800175D8` | 6 / 600 | 8 / 32 | unchanged FUNCTIONAL; excluded, untried |
| `func_80031D5C` | 9 / 110 | 112 / 112 | unchanged FUNCTIONAL; fresh miss |
| `Stage_choice_set` | 10 / 60 | 116 / 116 | unchanged FUNCTIONAL; fresh miss |
| `func_80031F84` | 12 / 60 | 308 / 308 | unchanged FUNCTIONAL; fresh miss |
| `func_80015DB4` | 18 / 300 | 308 / 308 | unchanged FUNCTIONAL; fresh miss |
| `func_80039E50` | 25 / 505 | 348 / 348 | unchanged FUNCTIONAL; fresh miss |
| `func_800316BC` | 26 / 1440 | 124 / 120 | unchanged FUNCTIONAL; fresh miss |
| `func_80031734` | 27 / 1445 | 124 / 120 | unchanged FUNCTIONAL; fresh miss |
| `func_8003A264` | 28 / 590 | 336 / 336 | unchanged FUNCTIONAL; fresh miss |
| `func_8003AD14` | 50 / 277 | 1068 / 1068 | unchanged FUNCTIONAL; fresh miss |
| `func_80031AA4` | 53 / 1565 | 328 / 328 | unchanged FUNCTIONAL; excluded, untried |
| `Camera_reverse_transition` | 67 / 5665 | 316 / 316 | MATCHING; 1e780f0c1 |
| `Camera_run_queued_command` | 68 / 5615 | 256 / 288 | unchanged FUNCTIONAL; excluded, untried |
| `func_80016E90` | 74 / 3919 | 328 / 324 | unchanged FUNCTIONAL; fresh miss |
| `func_80038648` | 86 / 3778 | 628 / 588 | unchanged FUNCTIONAL; fresh miss |
| `func_80037FB4` | 106 / 6176 | 908 / 880 | unchanged FUNCTIONAL; fresh miss |
| `func_8003A918` | 122 / 8694 | 808 / 780 | unchanged FUNCTIONAL; fresh miss |
| `func_80038894` | 209 / 2185 | 2628 / 2616 | unchanged FUNCTIONAL; excluded, untried |

## Families, checks and questions

The fresh families census contains 1,102 families and none includes any of
these exact 23 main symbols. No copy exists to port; no foreign file was
changed. The final function lints/checks, exact tested SHA and review range
are recorded in `.team/m7-solsw96-report.md`. The existing fixture and native
registrations are preserved for the orchestrator's tests. The task's naming
section remains at the end of naming-log.md, with proposal rows in naming.md.
No unruled MATCHING form or pending ruling question remains.
