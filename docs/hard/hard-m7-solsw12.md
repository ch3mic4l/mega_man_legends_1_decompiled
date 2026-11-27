# m7-solsw12 r1: bounded FUNCTIONAL to MATCHING retries

Base: `b056cb15b667d0ba5f2f517f49cdfecf55a4fe3e`, branch `solsw12`.
Result: **0 promotions, 11 misses, 4 not retried after the prior-attempt screen** (the one promotion,
`func_80118DC0`, went back to FUNCTIONAL in review r1, see below).
Conversion work ended before the revised 22:20 PST cutoff on 2026-11-03.
Only the listed pool files were used for source trials; all misses were restored.
No compiler setting, claim row, fixture, foreign copy, farm job or permuter changed.

## Measurements

All 15 initial measurements used `tools/diff.py FUNC --unit UNIT --nonmatching`
with the configured overlay pipeline, **-G0**. Expected objects were generated
locally first. The sandbox kills the legacy compiler with SIGSYS; compiler runs
therefore used approved execution outside the sandbox, with no pipeline change.

| Unit | Function | Initial differing lines / score | Initial generated / target B | Result |
|---|---|---:|---:|---|
| support | `func_801D9388` | 0 / 0, device body | 380 / 380 | unchanged, miss |
| st0a | `func_801029CC` | 3 / 15 | 388 / 388 | unchanged, not retried |
| st09 | `func_80118DC0` | 6 / 30 | 512 / 512 | miss: typed flag pair matches 0/0, but the asm uses `$s1` once after calls (D7, 11-02 stagebig1 refusal); stays FUNCTIONAL |
| st0a | `func_8010B444` | 7 / 35 | 260 / 260 | unchanged, miss |
| st0a | `Stg_actor_shadow_step` | 7 / 285 | 640 / 644 | unchanged, not retried |
| support | `func_801D8490` | 8 / 250 | 148 / 148 | unchanged, not retried |
| st09 | `func_80118704` | 32 / 1322 | 376 / 372 | unchanged, not retried |
| st0a | `func_8010AC9C` | 38 / 3595 | 368 / 316 | unchanged, miss |
| st0a | `func_8010B548` | 101 / 4669 | 492 / 456 | unchanged, miss |
| st09 | `func_801179AC` | 105 / 3746 | 1216 / 1216 | unchanged, miss |
| st0a | `func_8010B0A8` | 141 / 9750 | 832 / 716 | unchanged, miss |
| st09 | `func_8011A09C` | 151 / 6557 | 892 / 932 | unchanged, miss |
| st09 | `func_801196C0` | 180 / 8777 | 880 / 924 | unchanged, miss |
| support | `func_801DA7DC` | 196 / 11631 | 856 / 892 | unchanged, miss |
| support | `func_801D9C74` | 574 / 20384 | 2864 / 2920 | unchanged, miss |

Reversible trials used `--nonmatching --by-name`, because changing a source makes
the linked ELF stale. By-name controls were also measured; do not compare their
line/score totals directly with the address-resolved initial table. In particular,
st09 watch is 103 / 3731, spawn 932 is 140 / 6502, spawn 924 is 173 / 8722,
st0a initializer is 34 / 3575, shooter is 144 / 9760 and steering is 2 / 10.
The (later reverted) promotion's verdict comes from the **normal matching build**, not
from the whole-unit NON_MATCHING compile's relocation differences.

## Reverted promotion (review r1)

`st09 func_80118DC0`: a file-local `Stg09Flags2C` (two u16 at +0x2C) with a
pointer local `flags` used for an `f00` clear in setup and an `f02` read at release
matched 0 / 0 in the normal-link build (commits `4cea470ba`, `127e65d7c`). Review r1
refused it: the asm holds `rec + 0x2C` in `$s1` from the prologue and uses `$s1` once,
for the `f02` read after the calls to `func_80031A4C` / `func_8001DA8C`; the `f00`
clear goes through `$s0`, and the two uses lie on exclusive paths. That is the D7
one-use pointer that survives a call (11-02 stagebig1 refusal), and the view is not
a member of `StgRec` (0x2C is the `u32 f2C` word). The function is FUNCTIONAL again
(fix round commit `[st09] func_80118DC0: back to FUNCTIONAL`): the PC body is the
359cd9866 pointer form with the [sym] renames (`hit_kind`, `effect`, `scale`), the
short comment and the defined 32-bit wrapping addition (`aa3a46a9a`); `Stg09Flags2C`
is dropped. Equivalence evidence stays the byte identity of that C at 359cd9866
(no functest). Typing 0x2C honestly (a `StgRec` union) would be struct work with its
own measurement; other users in the file read it as a word.

## Fresh misses

All drafts below were scratch-only, measured with by-name controls, then restored.
They are not new FUNCTIONAL implementations or PC validation claims.

- **support 9388:** set the named scale once at declaration, const and non-const,
  instead of assigning it in the loop. Const gives 26 lines / 392 B / score 1015
  while retaining the refused selection carry and cross-global indexing. Moving
  selection to its use and naming the real direction scalar gives 31 / 388 / 1440;
  non-const gives 36 / 400 / 1771. No match. The 11-03 load-before-opaque-call
  ruling does not license this load across unrelated stores with no intervening call.
- **st0a B444:** genuine fixed-position and motion subobject pointers retain
  7 / 260 / 35. Complete SVECTOR/StgPos union copies, avoiding the baseline's
  incompatible vector pointer view, give 37 / 324 / 1757, with or without the
  fixed-position pointer. No repeat of historical store permutations or searches.
- **st0a AC9C:** an actual array-backed +0x308 control group, anchored by the
  neighboring wrapper's eight-word call, gives 8 / 320 / 380. A scale-word pair
  gives 6 / 316 / 80; splitting the independent byte/height stores into target
  order gives **2 / 316 / 60**. A complete flag-union copy ties it. The remaining
  flag store precedes the table-base load instead of following it; the old early
  table-load carry remains refused. No such load was introduced or retained.
- **st0a B548:** the same real control group's watched word, heading and target
  give 101 / 496 / 4112 versus control 101 / 492 / 4669. Real local array arguments
  and the true callee prototype stay intact. No match; restored.
- **st09 179AC:** a three-field typed watch state (list, current encoded address,
  signed key) exactly ties its control, 103 / 1216 / 3731. Raw PS1 address aliases
  remain preserved; no PS1_A reconstruction or edge-order permutation was tried.
- **st0a B0A8:** a genuine multi-field actor control record gives 127 / 840 / 8911.
  Its actual SVECTOR probe and VECTOR result members passed directly to the real
  callee give 109 / 760 / 6603. Still not 716 B; restored without changing helpers,
  declarations, player storage or other family members.
- **st09 1A09C:** a typed IdxRecord pointer with node and all three coordinate
  accesses gives 151 / 872 / 7237, worse than control 140 / 892 / 6502. A genuine
  matrix/word union for identity initialization ties that draft. No dead position
  copy, parked row initializer or one-use early base pointer was added.
- **st09 196C0:** the same multi-field IDX/rotation forms give 173 / 844 / 10149,
  versus control 173 / 880 / 8722. Stored node addresses and per-access loads remain;
  no fake frame local or invariant recomputation was introduced. Restored.
- **support A7DC:** named color, primitive-tag and CLUT locals at the two-bar scope,
  with the allocator expanded only there, give 217 / 844 / 12315 for both const
  and non-const. These correspond to the original s0..s2 constants under the
  11-01/11-02 named-constant ruling, but do not match. A multi-field SupScreen
  pointer gives 214 / 876 / 7446. Ordering barriers and all alias-sensitive loads
  stay intact; neither draft retained.
- **support 9C74:** a multi-field SupScreen pointer gives 588 / 2708 / 23576 versus
  control 574 / 2864 / 20384. Kept every accessor, callback and primitive store;
  no repeated whole primitive rewrite. Restored.

The first pitch/watch/spawn probes selected forward declarations and were no-ops.
The scratch selector was corrected to require a definition, and all three probes
were rerun; only the corrected figures above are trial evidence.

## Not retried after prior-attempt screen

- **st0a 029CC:** hard-m7-retry2a and stagefam3 document the same one-field StgSub
  pointer across calls. Three initial differences are relocation/jump context;
  there is no second semantic field use to satisfy D7. The new load ruling covers
  loads, not this early address. Existing FUNCTIONAL body remains.
- **st0a 01F80:** hard-m7-stagerule1 and retry2a already tried compound/cast shadow-y
  updates. The remaining argument setup/load-delay gap closes only through a
  dependent copy/subtraction reorder or empty/duplicated scheduling blocks.
  Independent-store permission does not apply to that dependency.
- **support 8490:** hard-m7-leftover1, swfix13/15/18 and ptrorder already cover
  natural base/head/tail, table-index and operand forms. No newly covered form;
  its eight-line register/allocation miss was not searched again.
- **st09 18704:** hard-m7-stagefam4, stagerule1, stageasm53 and ptrorder record
  scalar-array extern, original uninitialized stack-data and frame-pad dead ends.
  No new single-sibling frame evidence exists in this attempt. No repeat.

## Family boundaries

`tools/families.py --json` confirms the following copies outside the pool; none
was edited or ported, since the only matching family has no second in-pool member.

- 512 B, 18DC0: st00 14170.
- 372 B, 18704: st00 12568.
- 1216 B, 179AC: st00 11810; st0e 0918C; st13 05088; st14 012CC; st1a 24158; st1d 109A4.
- 644 B, 01F80: st05 0A9EC; st06 08520; st0c 01E90; st10 01510; st11 007CC.
- 388 B, 029CC: st05 0B438; st06 08F6C; st0c 028DC; st10 01F5C; st11 01218.
- 932 B, 1A09C: st0e 0D448; st13 08B70; st14 04B38; st1a 25E80.
- 716 B, B0A8: st0c 08028; st10 07D4C; st11 06964.
- 456 B, B548: st0c 084C8; st10 081EC; st11 06E04.
- 316 B, AC9C: st0c 07C1C; st10 07940; st11 06558.
- 260 B, B444: st0c 083C4; st10 080E8; st11 06D00.

Abbreviated addresses in this list expand to `func_801xxxxx` in the named overlay.
196C0 and the four SUPPORT functions have no exact family in the survey.
No new ruling question. Exact final revision and validation results are in
`.team/m7-solsw12-report.md`; no farm or local PC test suite was run, as instructed.
