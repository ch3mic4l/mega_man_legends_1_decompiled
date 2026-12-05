# m7-solsw56 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`, branch `solsw56`.
Result: **0 promoted / 4 fresh misses / 12 untried conversion forms**.
All sixteen pool functions were scored and history-screened. Every production
source file, FUNCTIONAL guard, declaration, compiler setting, fixture and symbol
remains identical to the base. No permuter, farm test or local pc-test ran.

## Measurement conditions

The pool uses the configured GCC 2.7.2-psx `-O2 -G0` pipeline: the main loader
has its existing file override, and the overlays use the overlay default.
`make expected` supplied missing expected objects. The sandbox blocked the
legacy compiler before it produced assembly; successful measurements used the
approved execution path outside that restriction, in this worktree.
`func_800D8854` and `func_80100BAC` were disambiguated with their pool units.
Neither measure-first D1 exception in the brief applies to this pool.

Initial census figures are whole-unit `tools/diff.py FUNC --nonmatching`
measurements against current linked ELFs. Fresh forms compile only the selected
guarded function as C in a scratch copy, using `gprobe.compile_c`, the original
file's compiler configuration and `diff.diff_function`. Surrounding FUNCTIONAL
bodies stay assembly. Compare candidates only with the selected-function control;
smaller relocation/section-offset differences are not a source-form improvement.
Scratch sources, objects and listings remain outside the repository.

An early scratch selector found st10's earlier prototype instead of its
definition and enabled the wrong guarded block. Its apparent zero/relocation-only
scores still measured the target's assembly and were discarded. The normal
plain-C typed-coordinate build failed byte identity, exposing the error. The
selector was corrected to require a function definition, every packet trial was
rerun, and the restored source was rebuilt. Tables below contain corrected scores
only. Initial mixer replacement/compile failures likewise supplied no scores;
the bounded mixer variants were rerun with replacements confined to that body.

## Fresh misses

### st10 func_8010A584 (about 7 active minutes)

Prior: `hard-m7-stagefam6.md`, `hard-m7-families15.md`,
`hard-m7-famport1.md`, `hard-m7-solsw13.md`, `hard-m7-solsw35.md`,
and prior solsw21/47. Earlier texture cursors, packed-v reuse, index
initialization/update placements and cancelling-index search forms were not
selected as fresh leads.

The new retry loop uses a real backward `goto`, permitted by the 11-01 loop
ruling. The other fresh form consumes u's original value in packet[7], then
reuses u for the right edge in packet[9] (11-02 fully consumed local reuse).
No call, memory load or packet-store order changes.

| Selected-function plain form | Lines | Score | C / original B |
| --- | ---: | ---: | ---: |
| Original control | 8 | 50 | 224 / 224 |
| Goto packet loop | 18 | 885 | 232 / 224 |
| Goto loop, count advanced before final packet store | 18 | 885 | 232 / 224 |
| Reuse u after its left-edge uses | 8 | 50 | 224 / 224 |
| Goto loop plus u reuse | 18 | 885 | 232 / 224 |

The previously tried honest four-pair coordinate-array view was also used as a
normal-build confirmation after the bad selector result. Both indexed view
spellings remain 8 / 50, 224 B with the corrected control; the actual plain-C
build is also 8 / 50 and fails `make check`. That normalization is not claimed as
a new technique. The saved index/source registers still differ. Original restored.

### main func_80019210 (about 1 active minute)

Prior: `hard-m7-mainninth2.md`, `hard-ptrorder.md`, `hard-m7-retry3a.md`,
`hard-m7-solsw23.md`, and prior solsw8/15/40. Do not repeat the old row-pointer,
typed inner cursor or band-counter-as-edge trials.

Remove the redundant initialization alias and dead tail assignment as a control,
then use one band pointer for both upper and lower bands. A further form reuses
the display-buffer index in the disjoint initialization state, after which the
animation state assigns its own display index. These are ordinary pointer
simplification and the 11-02 consumed-local rule; no lifetime is extended.

| Selected-function plain form | Lines | Score | C / original B |
| --- | ---: | ---: | ---: |
| Original control | 15 | 90 | 692 / 692 |
| Remove initialization alias and dead tail assignment | 15 | 90 | 692 / 692 |
| One pointer for both bands | 25 | 625 | 692 / 692 |
| Also reuse display index for initialization | 59 | 1125 | 692 / 692 |

No MATCH. Display-buffer/ring-offset allocation remains; original retained.

### main func_8001AEF0 (about 3 active minutes)

Prior: `hard-m7-lane6.md`, `hard-m7-mainfourteenth1.md`,
`hard-m7-mainrule1.md`, `hard-m7-solsw26.md`, and prior solsw8/15/40.
The already measured reverb-address load snapshot is only a combination control:
11-03 permits this memory load before the opaque reverb calls, preserving the raw
loaded word for the final store without a PS1_A/PS1_P round trip.

Fresh complete arms calculate volume within each existing sequence/SEP arm
(11-02 arm duplication and independent field-load order). Another pair combines
the snapshot with a character cursor over the complete 32-byte slot array,
reading mode at +2 and sequence at +4 of each eight-byte slot. The root is the
truthful block-scope `s16 Sound_player_slots[16]` array; the final source cursor is at
the legal one-past byte +32. It never forms the historical +36 pointer.

| Selected-function plain form | Lines | Score | C / original B |
| --- | ---: | ---: | ---: |
| Original control | 19 | 235 | 1028 / 1024 |
| Earlier reverb snapshot, combination control | 13 | 110 | 1024 / 1024 |
| Snapshot plus complete volume arms | 90 | 2988 | 1084 / 1024 |
| Same, separate volume locals for the two arms | 92 | 3003 | 1084 / 1024 |
| Snapshot plus complete-array byte cursor and SepSlot access cursor | 51 | 508 | 1024 / 1024 |
| Same byte cursor, access-number s16 array cursor | 51 | 508 | 1024 / 1024 |

No MATCH. The whole-array forms remain defined but do not reproduce the slot-loop
register/address choices. No oversized object, out-of-object cursor or round trip
was introduced. Original retained.

### main func_8001B33C (about 2 active minutes)

Prior: `hard-m7-retry3a.md`, `hard-m7-mainrule1.md`,
`hard-m7-swfix21.md`, `hard-m7-mainsixteenth1.md`, and prior solsw8/15/26/40.
The historical sequence cursor ending at +36 stays refused. The fresh form walks
the complete 32-byte array by character representation, initially at its base,
with mode at +2 and sequence at +4. An s16 access cursor advances four halfwords
per slot. Both source cursors finish exactly one past their real array object.

The additional forms combine this bounded representation with a named empty
sentinel (already tried separately), a real retry goto, or a complete mode-zero
arm that advances the byte cursor before the call and continues. Each path
advances the cursor exactly once per slot; no next-slot field is read early.

| Selected-function plain form | Lines | Score | C / original B |
| --- | ---: | ---: | ---: |
| Original control | 20 | 682 | 152 / 168 |
| Two bounded complete-array cursors | 16 | 504 | 168 / 168 |
| Same plus named const empty sentinel | 16 | 504 | 168 / 168 |
| Same plus goto loop | 24 | 947 | 152 / 168 |
| Same plus mode-zero arm advance/continue | 18 | 484 | 164 / 168 |

These miss and do not improve on the older whole-record attempts. The compiler
still derives the second address from the first and changes saved registers and
increments. Original retained.

## Complete initial census and screened exclusions

All entries remain FUNCTIONAL at the base revision. Untried means measured and
history-screened without a fresh conversion form; screening took under one active
minute per row, excluding shared setup/history reads. A zero is not a promotion.

| Function | Lines / score | C / original B | Result and boundary |
| --- | ---: | ---: | --- |
| st0e func_80100BAC | 0 / 0 | 252 / 252 | Untried: one +0x500 address survives calls for one typed argument pass; D7. Prior solsw11/21/51 and stagefam7. |
| main Cd_enqueue_4_id | 11 / 55 | 188 / 188 | Untried: refused raw-word request view. Typed node/current/range forms already tried in devsweep2, mainsecond4, retry3a and solsw15. |
| main func_8001A6DC | 11 / 549 | 96 / 104 | Untried: saved argument/result lifetime; early empty-do hit remains refused. swfix21, mainleast1, mainold1, prior solsw23/40 already cover interpolation, rounding and consumed-value reuse. |
| st10 func_8010A584 | 12 / 70 | 224 / 224 | Fresh miss above. |
| main func_8001AA8C | 13 / 455 | 460 / 460 | Untried: one-use sound-state address across SsSeqPlay; maintenth1, mainbig4, mainretry3 and prior solsw8. Loads-only ruling does not permit address arithmetic. |
| main func_8001B33C | 20 / 682 | 152 / 168 | Fresh bounded-array miss above. |
| main Cd_supervise | 28 / 835 | 340 / 336 | Untried: array-address CSE/call scheduling; scalar-for-array and D1 workaround stay closed. maineighth1, mainrule1, d1lane1, prior solsw15. |
| main func_8001A968 | 35 / 1135 | 288 / 292 | Untried: voice/count saved registers. swfix20, mainsecond4, mainretry3 and solsw40 already cover narrow voice, typed command/tone cursor, rotated loop and consumed bank-index reuse. |
| main func_80019210 | 36 / 205 | 692 / 692 | Fresh pointer/local simplification miss above. |
| main func_80019DE0 | 39 / 955 | 436 / 436 | Untried: volume/clear scheduling. mainthird1, retry3a and prior solsw8 already combine named default volume and empty-slot constants; no repeated constant probe. |
| main func_8001AEF0 | 41 / 350 | 1028 / 1024 | Fresh complete-arm and bounded-array misses above. |
| st10 Stg_intro_step | 50 / 1073 | 440 / 472 | Untried: exact form needs always-zero turn arithmetic; devsweep2, stagefam5, retry10b and prior solsw13/47. This is not the reused-mask exception. |
| shl_06 func_800D8854 | 50 / 2836 | 544 / 536 | Untried: scalar aim versus original 0x60 frame; no single meaningful covering sibling. leftover1, stageasm54, prior solsw14/28/51. |
| main func_8001B89C | 93 / 4534 | 676 / 688 | Untried: CD argument-address CSE; no D1 approval. maineleventh1, lane6gap1, mainrule1 and prior solsw26/40. |
| main func_80018BB8 | 170 / 2455 | 1620 / 1624 | Untried: large ring-draw register residual; lane6/lane4i/mainbig5/d1lane1, summarized in mainrule1 and prior solsw8/40. |
| main func_8001BB4C | 271 / 3990 | 3232 / 3236 | Untried: large CD state-machine register/scheduling residual; mainbig5, lane6, d1lane1, mainrule1 and prior solsw26/40. |

## Families and questions

Fresh `tools/families.py --json` found only these pool-related exact-copy families.
None supplied a promotion; no outside-pool file was touched.

- st10 func_8010A584, 224 B: st06 func_8011C0CC, st0b func_8010F3B8,
  st17 func_801105F8, st19 func_80109A38.
- st10 Stg_intro_step, 472 B: st03 Stg_intro_step, st08 func_80108D18,
  st12 func_80105DA0, st13 func_80110E1C, st1b Stg_intro_step.
- st0e func_80100BAC, 252 B: st14 func_8010E0B0.

No promotion question remains. No uncertain form is committed as MATCHING.
The measure-first exceptions for func_80018534 / func_8001246C are outside this
pool and were not measured or edited. Existing fixtures remain registered and
unchanged; no test-execution claim is made. Final check output and the exact
review/tested SHA are in `.team/m7-solsw56-report.md`.
