# m7-retry7c r1: st03 small-file retries

Base: `e394f4b37def1447db7ad6598bf13305743395fd`. No master merge: the brief explicitly keeps the lane backlog. Figures below are fresh `tools/diff.py --nonmatching` measurements (differing lines, score, built/target bytes), unless marked normal build. Scratch trials used the configured compiler and -G0; no compiler option changed. Scratch output and compiler inputs live only in `/tmp/m7-retry7c-*`.

## Pool and prior exclusions

| st03 function | Baseline | Result and reason |
|---|---|---|
| `func_8010D3E4` | 1, 100, 32/28 | Unchanged FUNCTIONAL. `hard-ptrorder.md`: the next entry owns this function's final delay slot. Changing C spelling cannot resolve the overlapping-entry contract. |
| `func_8010D400` | 16, 494, 176/192 | Unchanged FUNCTIONAL. Same entry issue, including the handler entry at +4; no new ABI/split decision attempted. |
| `func_8010885C` | 23, 459, 352/364 | MATCHING, normal-build 0/0 at 364/364. New three-distinct-field tail view, described below. |
| `func_8011137C` | 28, 1473, 420/424 | Unchanged FUNCTIONAL. Revisited dead-local reuse under the 11-02 mainrule1 ruling; no closer result. |
| `func_80113DB8` | 31, 1530, 196/236 | Unchanged FUNCTIONAL. The 11-02 stagerule1 ruling explicitly refuses the carried table load across the unrelated counter store. |
| `func_8010641C` | 39, 2545, 276/236 | Unchanged FUNCTIONAL. The logged exact form keeps a one-field tail pointer across a call (`hard-m7-functd7.md`, `hard-m7-devsweep2.md`); no newly permitted form identified. |
| `func_80108EC0` | 43, 1163, 532/552 | Unchanged FUNCTIONAL. The matched family form avoids the refused extra narrow z-copy, but still holds the one-use countdown-table address across opaque calls. Ruling question below. |
| `Stg_intro_step` | 50, 1073, 440/472 | Unchanged FUNCTIONAL. `hard-m7-stagefam5.md` / `hard-m7-walkstops1.md`: the old match uses an always-zero turn local. No new permitted angle. |
| `func_801125F8` | 75, 4176, 728/772 | Unchanged FUNCTIONAL. `hard-m7-stagefam5.md` / `hard-m7-families4.md`: the recorded paths need a frame-shaping local; no one original sibling covering the gap was established. |
| `func_801134F4` | 86, 6141, 600/500 | Unchanged FUNCTIONAL. `hard-m7-devsweep2.md`: the former exact form stores one colour twice; the current defined table-address form respects separately named data objects. Logged one-store and pad-only trials were not repeated. |

## 364-byte random-action family

The refused old form used `StgSubTail *` only for the final f350 store. The new `StgChoiceTail` is an honest PS1-layout view of three distinct fields: f350 (countdown), f35E (the case-0 condition), and f364 (the case-2 opposite heading). It is assigned after the first random selection and before the switch. The compiler folds two accesses back to the record base, while retaining the tail base for the final store. This is the allowed 10-26 D7 multiple-field case, not a redundant access or fake view.

The required source-form audit found that widening the action selector to `s32` also matches; all 16 copies now use it and omit the redundant f0D cast. The initially tested `u32` alternative differed by 19 lines (340/364 B), but the matching signed plain form makes a narrow-local justification unnecessary.

Both declaration-time and pre-switch pointer assignment matched in scratch. The pre-switch form was retained. Every free copy matched independently in a normal build with other FUNCTIONAL bodies left as assembly; compiling every FUNCTIONAL body in the unit initially produced relocation-only noise (16 lines, score 80), which was not treated as a mismatch or as proof of a match. `make check` then proved the complete linked images byte-identical.

| Overlay | Function | Before | Final |
|---|---|---|---|
| st03 | `func_8010885C` | FUNCTIONAL | MATCHING |
| st04 | `func_80102E34` | FUNCTIONAL | MATCHING |
| st05 | `func_8010E0D8` | FUNCTIONAL | MATCHING |
| st06 | `func_8010A020` | MATCHING, one-field pointer | MATCHING, three-field view |
| st08 | `func_8010386C` | FUNCTIONAL | MATCHING |
| st0a | `func_801056F0` | FUNCTIONAL | MATCHING |
| st0b | `func_80107F78` | FUNCTIONAL | MATCHING |
| st0c | `func_80103990` | MATCHING, one-field pointer | MATCHING, three-field view |
| st0f | `func_80101C4C` | FUNCTIONAL | MATCHING |
| st10 | `func_80103010` | FUNCTIONAL | MATCHING |
| st11 | `func_801022CC` | FUNCTIONAL | MATCHING |
| st12 | `func_801027E0` | FUNCTIONAL | MATCHING |
| st19 | `func_80101B4C` | FUNCTIONAL | MATCHING |
| st1a | `func_8010A218` | MATCHING, one-field pointer | MATCHING, three-field view |
| st1b | `func_801031BC` | MATCHING, one-field pointer | MATCHING, three-field view |
| st1c | `func_801010C0` | FUNCTIONAL | MATCHING |

Busy copies skipped: st0d `func_801060A4` (`src/ovl/st0d/near_actors_and_awards.c`) and st13 `func_80109BEC` (`src/ovl/st13/objects_and_actors.c`). The existing independently derived equivalence fixtures remain registered and unchanged. This is a byte-identical promotion, so no new FUNCTIONAL fixture or mutant was introduced.

## Other scratch trials

- Route family: a neutral `value` local reused after its final turn-difference use is allowed by the 11-02 ruling. Loading f44 before the route comparison regressed to 58 lines / score 3213 / 408 B in the NON_MATCHING scratch build. Assigning each movement expression to the now-dead local within its original branch, then storing once, measured 39 / 2858 / 424 B in the normal scratch build. Neither was retained. Busy route copies: st08 `func_8010B0A0`, st0c `func_80109974`, st19 `func_8010B64C`; other copies were not rewritten after this miss.
- Idle chooser: porting st10 `func_80103674` with its genuine multi-field `StgSubBox`, one u16 distance local per axis, and the identical wait-table assignment in both kind arms produced a normal-build MATCH (552 B). The table address is still set before opaque calls and used only at the final countdown draw; the current explicit no-call global-pointer exception does not cover it. No source change was retained. The st0d/st13 family files are busy.
- Invalid preliminary scratch declarations (missing file-local `StgSubBox`, and a tail view with no f1C field) were corrected before measurement; they produced compiler errors, not candidate results.

Question for the orchestrator: does the 11-02 complete-if/else-arm ruling permit the idle chooser's identical `wait = D_80116FFC` assignments in both kind arms when that one-use table address then survives opaque calls? Until explicitly covered, st03 `func_80108EC0` stays FUNCTIONAL.

No farm permuter was launched: the permitted chooser form matched directly, the remaining admitted route forms were outside the 8-line near-miss threshold, and the idle chooser's unresolved form must not enter a score search.

Merge note (orchestrator, 2026-11-03): master already held st05 `func_8010E0D8`, st06 `func_8010A020`, st08 `func_8010386C`, st0c `func_80103990`, st0f `func_80101C4C` and st1c `func_801010C0` as MATCHING in the two-field `StgSubTail` form (farmhits 57bbd89db / 7219fd79e). The merge keeps master's form for those six, so ten copies use `StgChoiceTail`. The st03 `func_80108EC0` question is answered in `docs/lane-rules.md`: it stays FUNCTIONAL.
