# m7-solsw95 r1: FUNCTIONAL-to-MATCHING retries

Outcome: **0 promoted, 9 fresh conversion misses, 11 untried**.
All pool source remains at `897f4a11d801ea639da51f2c7fd929d30d2514c4`.

The orchestrator clarified at 21:10 PST on 2026-11-04 that the cutoff is
**02:00 PST on Thursday 2026-11-05**, report by 02:30. Conversion work resumed
immediately. The earlier cutoff interpretation in commit `1488f1876` is
superseded; that commit is preserved. Baseline measurements below remain valid.

## Measurement and prior work

`make expected` completed before scoring every pool member with
`.venv/bin/python tools/diff.py FUNC --nonmatching`. The file-specific compiler
setting in `config/compilers.yaml` is `-G0` for
`src/main/game_80017618.c`. The sandboxed first score failed because the legacy
compiler supplied no input to MASPSX (`FileNotFoundError: '-G0'`); all final
measurements use the approved execution outside the sandbox, with settings
unchanged. Every completed census comparison exited 1 for a measured mismatch;
exit-2 setup failures supplied no scores and are excluded.

Earlier forms and barriers are summarized in `hard-m7-solsw55.md` (the first
eight pool entries), `hard-m7-solsw56.md` (sound/CD and ring functions),
`hard-m7-solsw58.md` (`func_8001DA8C`) and `hard-m7-solsw15.md` (full pool).
Fresh forms are listed below; earlier logged forms were screened before each
retry. Combination controls are labeled separately. No ambiguous form is promoted.

`tools/families.py --json` found 1,102 families; none contains a main-unit
member of this pool. There are no family copies to port or list.

## Fresh baseline measurements

The table below is ordered by differing lines, then score. Every result is
**unchanged FUNCTIONAL**. Baseline figures are separate from the fresh forms
below; conversion minutes in this initial table describe the first audit only.

| Function | Differing lines | Score | Conversion minutes |
|---|---:|---:|---:|
| `func_800177CC` | 2 | 105 | 0 |
| `func_800177F8` | 3 | 210 | 0 |
| `func_800177E0` | 4 | 115 | 0 |
| `func_8001782C` | 7 | 65 | 0 |
| `Cd_enqueue_4_id` | 11 | 55 | 0 |
| `func_8001A6DC` | 11 | 549 | 0 |
| `func_8001AA8C` | 13 | 455 | 0 |
| `func_800176A4` | 18 | 930 | 0 |
| `func_8001B33C` | 20 | 682 | 0 |
| `func_80017B24` | 27 | 325 | 0 |
| `Cd_supervise` | 28 | 835 | 0 |
| `func_800176DC` | 28 | 1150 | 0 |
| `func_8001A968` | 35 | 1135 | 0 |
| `func_80019210` | 36 | 205 | 0 |
| `func_80017734` | 38 | 4320 | 0 |
| `func_80019DE0` | 39 | 955 | 0 |
| `func_8001AEF0` | 41 | 350 | 0 |
| `func_8001DA8C` | 50 | 1546 | 0 |
| `func_80018BB8` | 170 | 2455 | 0 |
| `func_8001BB4C` | 271 | 3990 | 0 |

## Fresh conversion attempts after the cutoff clarification

### func_80017B24: unchanged FUNCTIONAL (about 6 minutes)

Earlier attempts: `hard-m7-swfix24.md`, `hard-m7-mainretry1.md`,
`hard-m7-mainrule1.md` (r2), and `hard-m7-solsw15.md`.
The direct/widened buffer and OT-pointer forms were already measured there.
This retry uses hand-written packet-link forms; no permuter runs.

The original `Game_over_draw` alone has a 0x18-byte frame: outgoing argument
area sp+0..0xF, s0 at sp+0x10 and ra at sp+0x14. It is a same-main draw helper,
and covers the whole proposed sp+0..0x17 slot. The approved 11-02/11-03
single-sibling frame ruling supplies only that frame, not the remaining
register swap. Every retained comparison uses existing GPU link macros (C6).

Selected-function C was enabled in a scratch source, compiled with
`gprobe.compile_c` at the unchanged file settings, and compared by
`diff.diff_function` against the current linked ELF and original-symbol map.
Other FUNCTIONAL bodies remained ASM. Scratch relocation differences are not
promotion evidence. Normal linked byte proof would still be required.

| Selected-function form | Lines | Score | C / expected B |
|---|---:|---:|---:|
| Unchanged C control, no frame slot | 23 | 305 | 260 / 268 |
| Typed TILE and DR_MODE link locals plus sibling frame | 24 | 1400 | 268 / 268 |
| Split setaddr/catPrim statements plus sibling frame (combination control) | 9 | 45 | 268 / 268 |
| Scope the mode packet local after the tile link | 22 | 1195 | 268 / 268 |
| OT-entry local plus typed packet locals | 24 | 1400 | 268 / 268 |
| Read each OT head immediately before its packet link | 9 | 45 | 268 / 268 |
| Immediate head loads with typed packet locals | 24 | 1400 | 268 / 268 |
| Reuse the fully consumed word-sized buffer index as the final link | 23 | 1345 | 268 / 268 |

Best fresh/combined figure is 9 lines / score 45, 268/268 B, tying the older
single-sibling-frame result. The immediate head load has no intervening store
or call before its use; the consumed-index form follows the 11-02 fully
consumed local rule. Neither removes the buffer/mask a2/a3 swap. No source,
frame local, macro change or fixture change is retained. No new ruling question.

### func_8001A968: unchanged FUNCTIONAL (about 6 minutes)

Earlier: `hard-m7-swfix20.md`, `hard-m7-mainsecond4.md`,
`hard-m7-mainretry3.md`, and `hard-m7-solsw40.md`.
Do not repeat the narrowed-voice, typed command/tone, rotated loop, or
consumed-bank-index trials. This retry preserves the word parameters, bank
halfword load, voice limit, call order and original 0x20-byte tone stride.

The new real backward goto is covered by the 11-01 retry-loop ruling. A
forward skip label shares its actual next-voice block; another form gives
both callback-result arms their complete cursor/count updates (11-02 arm
duplication). Bounded follow-ups spell the bank and tone offsets as scalar
calculations consumed by the pointer translation; there is no invariant
recomputation inside the loop and no artificial narrow copy.

| Selected-function form | Lines | Score | C / expected B |
|---|---:|---:|---:|
| Unchanged control | 30 | 1110 | 288 / 292 |
| Real retry goto with tone/count/voice updates | 37 | 1345 | 288 / 292 |
| Same loop with a forward skip-to-next label | 37 | 1345 | 288 / 292 |
| Complete callback-result arms with their own retry tail | 34 | 1325 | 288 / 292 |
| Staged bank/tone offsets plus retry goto | 40 | 1760 | 288 / 292 |
| Staged bank/tone offsets plus structured for loop | 28 | 1480 | 288 / 292 |

The 28-line / score 1480 follow-up does not improve the control's score 1110;
all forms remain 288/292 B. Prefix arithmetic, command-byte load scheduling
and a missing initial instruction remain. No source or fixture is retained,
no permuter was run, and no new ruling question is raised.

### func_80019DE0: unchanged FUNCTIONAL (about 4 minutes)

Earlier: `hard-m7-mainthird1.md`, `hard-m7-retry3a.md`,
`hard-m7-solsw8.md` and the complete census in `hard-m7-solsw56.md`.
The old default-volume/empty-slot constant combinations and independent
zero-store reorderings were not repeated. The no-loop parked-constant
refusal still applies to the early 0x7F/0xF setup.

Fresh typed alternatives follow the 10-26/11-02 honest record-pointer rule.
The full 0x24-byte control record has exactly the mixer's SndCtl fields,
PS1_LAYOUT and u32 stored addresses; it is used for thirteen distinct fields.
The smaller 0x10-byte volume sub-record contains the four levels and four
fades at the established offsets +4..+0x13, with eight distinct field writes.
There is no extra read, changed store order or opaque-call order, game-variable
memmap constant, overlapping view, or compiler-setting change.

| Selected-function form | Lines | Score | C / expected B |
|---|---:|---:|---:|
| Unchanged control | 25 | 885 | 436 / 436 |
| Typed full control pointer set after SsSetTickMode | 25 | 885 | 436 / 436 |
| Full control fields with direct typed expressions | 25 | 885 | 436 / 436 |
| Typed eight-field level/fade sub-record | 25 | 885 | 436 / 436 |

All three forms compile to the same instructions as the selected control;
none closes the constant-load/store scheduling gap. Fresh best equals control:
25 lines / score 885, 436/436 B (includes relocation-rendering differences).
No source, type or fixture change is retained and no new ruling is requested.

### func_8001DA8C: unchanged FUNCTIONAL (about 6 minutes)

Earlier: `hard-m7-swfix21.md`, `hard-m7-mainretry3.md`,
`hard-m7-solsw26.md`, `hard-m7-solsw58.md` and the mainrule1 census.
The old indexed/base-first mask variants, parked 0x80 combination and call-tail
forms were not repeated alone. The uninitialized-local search hit stays refused.

Fresh lead: the existing PL_WORK object at D_800B51B0 already contains both
actual accesses: the 32-byte list `f454` (Moji_scenario_list), and the byte at
`pad16C[0]` (D_800B531C), read signed as in the original. One typed whole-player
pointer serves both distinct fields, covering the 10-26/11-02 honest typed
record rule. No manufactured sub-record, new layout, scalar-for-array, or
early one-use mode pointer is introduced. This replaces the old `sum` pointer.

The bounded combinations add the older base-first flag expression, then
explicitly sequence the three actual Sce_flag_test calls before the sum store.
The latter preserves the assembly's call order without a saved address local.

| Selected-function form | Lines | Score | C / expected B |
|---|---:|---:|---:|
| Unchanged control | 29 | 1441 | 584 / 580 |
| Existing whole-player pointer for list and mode | 37 | 2625 | 568 / 580 |
| Whole player plus base-first flag expression | 30 | 1870 | 560 / 580 |
| Same plus explicit ordered flag-test results | 30 | 1870 | 560 / 580 |

The truthful model misses by 12--20 bytes and worsens the control score;
no fresh form improves on 29 lines / score 1441, 584/580 B. The target's
address/register lifetime and branch-delay choices remain. No source or
fixture is retained; no new ruling question. The first draft used the
undeclared descriptive name Player_work; that compile supplied no score and
was corrected to the actual D_800B51B0 symbol before these measurements.

### func_800177F8: unchanged FUNCTIONAL (about 3 minutes)

Earlier: `hard-m7-swfix8.md`, `hard-m7-mainretry3.md`,
`hard-m7-retry3a.md`, `hard-m7-solsw8.md`, and `hard-m7-solsw55.md`.
The old const/unsigned, retry-label and shared-return controls were not replayed.
The fresh comparison-result form returns the negative Boolean failure value;
the cached-word form returns the negative final comparison, never the loaded
word itself. The final-element tail scans preceding words and tests the last
word separately. All three preserve the inclusive range and exact 0/-1 result.

The named const sentinel is used by a real loop, as allowed by the 11-01
named-constant rule. Any cursor increment at the last word reaches only the
legal one-past end. No stale pointer, changed failure value or dummy read is
introduced.

| Selected-function form | Lines | Score | C / expected B |
|---|---:|---:|---:|
| Unchanged control | 3 | 210 | 40 / 40 |
| Boolean failure local and postincrement termination | 8 | 815 | 48 / 40 |
| Cached current word and negative Boolean return | 11 | 1220 | 60 / 40 |
| Separate final-element return after the prefix loop | 14 | 1285 | 72 / 40 |

All fresh forms worsen the 3-line / score-210, 40/40 B control. The original
constant/load register placement and return-delay slot remain unresolved.
No source, fixture or unsupported form is retained. No new ruling question.

### func_8001B33C: unchanged FUNCTIONAL (about 4 minutes)

Earlier: `hard-m7-retry3a.md`, `hard-m7-mainsixteenth1.md`,
`hard-m7-solsw26.md`, and `hard-m7-solsw56.md`.
The sequence cursor ending at +36 remains excluded. Fresh alternatives use a
truthful block-scope completion `s16 Sound_player_slots[16]`: exactly 32 bytes for four
slots. Character indexing starts from the complete array's address, and an
access-number cursor advances within the sixteen-element s16 array. No source
pointer is formed beyond +32, and every mode/sequence read is at a live slot.

The array-walk and honest-view rulings cover the live byte cursor and access
cursor. The indexed forms compute valid field addresses only for indices 0..3;
a cached mode is read after the nonempty-access test and before any call.
They preserve call arguments, order, mode signedness and all four slots.

| Selected-function form | Lines | Score | C / expected B |
|---|---:|---:|---:|
| Unchanged control | 20 | 682 | 152 / 168 |
| Single cursor over the complete byte representation | 27 | 520 | 164 / 168 |
| Byte-offset loop and indexed character fields | 36 | 2095 | 180 / 168 |
| Indexed fields with a mode snapshot and continue | 27 | 1840 | 180 / 168 |
| Access-number cursor and indexed character fields | 28 | 963 | 168 / 168 |

The lowest fresh score is 520 (27 lines, 164/168 B), while the exact-size
hybrid remains 28 lines / score 963. Neither beats the older honest bounded
forms or matches the target's independent sequence-address lifetime. The
unchanged control is 20 lines / score 682, 152/168 B. No source retained.
One hybrid measurement collided with build.ninja regeneration (`unexpected
EOF`); it supplied no score and was rerun successfully after make check ended.
Subsequent probes and builds were serialized. No new ruling question.

### func_8001AEF0: unchanged FUNCTIONAL (about 4 minutes)

Earlier: `hard-m7-lane6.md`, `hard-m7-mainfourteenth1.md`,
`hard-m7-solsw26.md`, `hard-m7-solsw40.md`, and `hard-m7-solsw56.md`.
The reverb-address snapshot is a combination control, already allowed by the
11-03 load-before-opaque-call ruling. It preserves the loaded u32 word for
translation, comparison and the final store, without a PS1_A/PS1_P round trip.

Fresh slot forms combine that snapshot with one whole-array byte cursor,
indexed character fields, or indexed fields and a live mode snapshot. The
truthful s16[16] completion covers all 32 bytes. No +36 field cursor,
oversized table, pre-array address, packed-word read or new call is used.
The character cursor reaches at most the legal +32 endpoint. Only the actual
s16 access field is read through an aligned s16 pointer.

| Selected-function form | Lines | Score | C / expected B |
|---|---:|---:|---:|
| Unchanged control with original flag extern visible | 19 | 235 | 1028 / 1024 |
| Previously logged reverb snapshot (combination control) | 13 | 110 | 1024 / 1024 |
| Snapshot plus complete-array byte cursor | 71 | 741 | 1020 / 1024 |
| Snapshot plus indexed character fields | 39 | 1381 | 1020 / 1024 |
| Snapshot plus indexed fields and mode snapshot | 23 | 1065 | 1020 / 1024 |

The previously measured snapshot control remains best: 13 lines / score 110,
1024/1024 B, with its reverb tail matching. Fresh forms are 1020 B and worsen
the score; the slot-loop addresses/registers remain wrong. The scratch-only
D_80098788 declaration exposes the existing u8 extern hidden by another inactive
guard; no declaration or source change is retained. No new ruling question.

### func_80019210: unchanged FUNCTIONAL (about 4 minutes)

Earlier: `hard-m7-mainninth2.md`, `hard-ptrorder.md`,
`hard-m7-retry3a.md`, `hard-m7-solsw40.md`, and `hard-m7-solsw56.md`.
The normalized control removes the old initialization alias and dead tail
assignment; that normalization was already measured and is not a fresh gain.

The new local BandPacket view has the actual nine-word GPU packet layout:
tag and four colour/command words, with four distinct x/y halfword pairs.
PS1_LAYOUT proves 0x24 bytes and offset assertions prove rgb1=0xC, x3=0x20.
The array shape remains [][32], so buffer strides are the original 0x480.
Colour stores now use real u32 fields; tag initialization uses PSX_TAG_WORD.
There is no word/halfword overlap at one data field and no raw cast-word
colour store, fake frame, changed shared header, or altered array bound.

Fresh variants use a typed array root or direct typed field expressions.
Bounded combinations read each OT head immediately before its link use,
share one live packet local for the two bands, or write the state dispatch
as an if/else chain. Existing GPU macros perform all links. The original
initialization loops and per-frame store/call order are preserved.

| Selected-function form | Lines | Score | C / expected B |
|---|---:|---:|---:|
| Unchanged control | 15 | 90 | 692 / 692 |
| Remove old alias and dead tail assignment (control) | 15 | 90 | 692 / 692 |
| Named typed array root with actual packet word fields | 106 | 5365 | 676 / 692 |
| Direct typed packet word fields | 15 | 90 | 692 / 692 |
| Direct word fields plus immediate link-head loads | 15 | 90 | 692 / 692 |
| Direct word fields plus one live packet local | 25 | 625 | 692 / 692 |
| Direct word fields plus if/else state dispatch | 46 | 925 | 684 / 692 |

Direct typed fields and immediate head loads tie the 15-line / score-90,
692/692 B control. The named root, shared packet and dispatch alternatives
worsen it. The display-buffer/row-offset register swap remains; no source,
layout, field-type or fixture change is retained. No new ruling question.

### func_8001A6DC: unchanged FUNCTIONAL (about 3 minutes)

Earlier: `hard-m7-swfix21.md`, `hard-m7-mainleast1.md`,
`hard-m7-solsw23.md`, and `hard-m7-solsw40.md`.
The old expression, postincrement and empty-do attempts were not replayed as
fresh forms. A consumed-index version is measured only as a combination control.

Fresh combinations reuse n after its pitch-index value has been consumed,
then spell division by 128 as the real negative-product correction (+127)
and arithmetic shift, or use complete signed-return arms. A separate form
reuses frac for its consumed product. These combine the 11-02 fully-consumed
local rule with previously measured signed-rounding arithmetic. They preserve
both pitch calls, their order, and rounding toward zero. No opaque boundary,
extra memory read, parked constant or artificial block is introduced.

| Selected-function form | Lines | Score | C / expected B |
|---|---:|---:|---:|
| Unchanged control | 9 | 539 | 96 / 104 |
| Previously logged consumed-index form (control) | 8 | 303 | 104 / 104 |
| Consumed n plus explicit signed correction and shift | 13 | 338 | 104 / 104 |
| Consumed fraction product plus signed correction | 14 | 584 | 96 / 104 |
| Consumed n plus complete signed-return arms | 12 | 523 | 104 / 104 |

Fresh explicit correction gives 13 lines / score 338, 104/104 B; complete
arms give 12 / 523, 104 B, and fraction reuse is 14 / 584, 96 B. None improves
the 8-line / score-303, 104/104 B combination control or matches the original
argument/result lifetimes and multiply operand order. No source or fixture is
retained; the empty-do scheduling device stays refused. No new ruling question.

## History-screened exclusions (11 without a fresh source form)

These entries were scored in the initial census. They are excluded for the
specific established blockers below, rather than the earlier cutoff mistake.
No forbidden form or logged exhaustive search was rerun.

| Function | Established blocker and evidence |
|---|---|
| func_800177CC | Extra inclusive-loop pointer copy. Direct, goto, recursive, postincrement and one-past forms exhausted; `hard-m7-swfix16.md`, `hard-m7-farmperm3.md`, `hard-m7-mainretry3.md`. The low search hits change the program or read an unset pointer. |
| func_800177E0 | Same inclusive-loop copy plus constant register; four device-free forms and two invalid search hits already closed in `hard.md` and `hard-m7-mainretry3.md`. No new ruling applies. |
| func_8001782C | Register-allocation dead end in mainrule1; complement, cursor and index forms exhausted in `hard-m7-mainfn1.md` / `hard-m7-swfix21.md`. The redundant-algebra search output remains refused. |
| Cd_enqueue_4_id | Raw word-node MATCH is a refused view. Typed node, current-request and range forms miss; `hard-m7-mainsecond4.md`, `hard-m7-retry3a.md`, `hard-m7-solsw15.md`. No cast-word view is reopened. |
| func_8001AA8C | The only known match holds a one-use sound-state address across SsSeqPlay. This remains D7; the 11-03 exception covers loads, not address arithmetic. `hard-m7-maintenth1.md`, `hard-m7-mainretry3.md`, `hard-m7-solsw40.md`. |
| func_800176A4 | Whole-block load-before-store order is required for partial overlaps; explicit, aggregate and postincrement forms exhausted. `hard-m7-mainretry2.md`, `hard-m7-farmperm4.md`, `hard-m7-solsw55.md`. No new ruling covers the copy-loop moves. |
| Cd_supervise | Result-array address CSE and call scheduling; scalar-for-array alias and compiler workaround remain closed. `hard-m7-d1lane1.md`, `hard-m7-mainrule1.md`, `hard-m7-solsw15.md`. |
| func_800176DC | Eight-word whole-block load/store scheduling dead end, with overlap snapshots preserved; mainrule1 exclusion and `hard-m7-mainretry3.md`, `hard-m7-solsw55.md`. |
| func_80017734 | Original inlined copy and t-register/ra-only calling shape were audited as hand assembly in `hard-m7-mainretry2.md` and mainrule1. No ABI or callee rewrite is authorized. |
| func_80018BB8 | Large ring-draw register dead end: 32 typed sin/cos, angle/quad cursor and state-chain alternatives already failed; `hard-m7-mainbig5.md:46`, mainrule1, `hard-m7-solsw56.md`. |
| func_8001BB4C | D1 record-pointer/register obstacle; four typed chunk-header/state forms already failed. `hard-m7-mainbig5.md:58`, `hard-m7-mainrule1.md:194`, `hard-m7-solsw56.md`. No compiler-setting approval exists for this pool. |

## Completion

Conversion work ended at approximately 21:36 PST on 2026-11-04, before the
clarified 02:00 cutoff on 2026-11-05. Nine functions received fresh bounded
alternatives, with 48 successful selected-function measurements including
controls; none reached a zero diff. Each retry ended below its 45-minute cap
when the tested ruling path and bounded follow-ups missed. The other eleven
have the exclusions above. No permuter, farm suite or local pc-test was run.

Production source, headers, compiler configuration, symbols and fixtures are
identical to the base. No new name or naming pass is due. Final check results,
per-function audit commits and the exact Tested SHA are in the task report.
