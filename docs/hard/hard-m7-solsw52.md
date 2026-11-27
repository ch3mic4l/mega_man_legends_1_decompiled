# m7-solsw52 r1: bounded MATCHING retries

Base: `6b31b3403`, branch `solsw52`, 2026-11-04. **0 promoted / 3 fresh misses /
13 untried beyond measurement and history screening.** All 16 pool functions remain
FUNCTIONAL with their original source, guards, fixtures and names. No compiler setting,
ABI, claims row or non-pool source changed. No permuter, farm test or local pc-test ran.

## Measurement conventions

Every pool entry was measured with `tools/diff.py FUNC --nonmatching` and its explicit
unit where ambiguous. `main/game_800155A4` and every overlay use the configured -G0;
`main/game_8003450C` uses -G32. Missing expected objects were generated with
`make expected`. Initial sandbox compiler failures supplied no scores; the same
legacy compiler succeeded outside that restriction.

Fresh probes compile only the selected guarded function as plain C in a temporary
copy of its translation unit, with every other guard unchanged. The unit's configured
pipeline and current linked ELF supply the comparison. This avoids the unrelated
FUNCTIONAL bodies' section-offset drift in the whole-unit NON_MATCHING survey.
Normal scratch and whole-unit figures below are deliberately separate. Every probe
was written by hand; no search or permuter was used. No candidate was installed.

## Fresh misses

### main `func_80015DB4` (about 1 minute focused work)

Prior records: `hard-m7-mainninth1.md`, `hard-m7-mainretry3.md`,
`hard-m7-mainrule1.md`, prior solsw10 and solsw21 reports. The last attempt's
selected-row pointer misses, and the older byte/word head-pointer forms are controls,
not new successes. The fresh distinction is a named const pointer to the true
4096-word-row table, initialized after the final opaque call, before the selector
load. No address survives a call, no integer address round trip changes operand order,
and no OT macro or extern type changes.

| Normal scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Unchanged baseline | 8 | 250 | 308 / 308 |
| Named const table base and selector | 8 | 250 | 308 / 308 |
| Non-const table base and selector control | 35 | 530 | 304 / 308 |
| Byte/word head-plus-tail controls | 35 | 530 | 304 / 308 |
| Non-const table base with inline selectors | 35 | 530 | 304 / 308 |

The 11-02 named-address-with-no-call exception permits the const-base candidate;
it does not close the base/index register swap or tail-address addition order.
Best remains the unchanged baseline. No family copy was reported.

### st19 `func_80106238` (about 1 minute focused work)

Prior records: `hard-m7-stageasm41.md`, `hard-m7-stageasm47.md`,
`hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`, `hard-m7-stagesingle3.md`,
`hard-m7-singlerule1.md`, prior solsw15. The explicitly refused signed-halfword
selector was not tried. All new forms retain the honest `u8` selector, the real byte
table and the existing multi-field work view.

| Normal scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Unchanged baseline | 2 | 400 | 616 / 616 |
| Complete duplicated state/store tails in the existing arms | 13 | 1215 | 648 / 616 |
| Direct-choice arm completes and returns early | 17 | 1330 | 652 / 616 |
| Goto retry search with found/exhausted termination | 16 | 1600 | 612 / 616 |

The 11-02 complete-arm and 11-01 goto-loop rulings cover these plain control-flow
forms. None closes the byte zero-extension placement differences. No new width,
dummy read or fabricated branch was introduced. Original retained; no family copy.

### st19 `St19_fire_muzzle` (about 1 minute focused work)

Prior records: `hard-m7-stageasm4.md`, `hard-m7-stageasm39.md`,
`hard-m7-stageasm41.md`, `hard-m7-stageasm47.md`, `hard-m7-stageasm48.md`,
`hard-m7-singlerule1.md`, prior solsw15. The old always-true array-address branch,
mixed access paths and typed-tail/player-order probes were not restored.
Fresh forms use the 11-02 fully-consumed-local reuse ruling: reuse the exhausted
shot-count local for the muzzle point index, or reuse the piece pointer for its
low-RAM fallback origin after the piece-update block has finished. The fallback
still uses `PS1_P_LOW`; calls, selector reloads and field stores retain their order.

| Normal scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Unchanged baseline | 23 | 128 | 540 / 540 |
| Count local reused for point index | 26 | 143 | 540 / 540 |
| Piece pointer reused for fallback origin | 23 | 128 | 540 / 540 |
| Both local reuses | 26 | 143 | 540 / 540 |

The player/work saved-register swap remains. Original retained; no family copy.

## Complete pool survey

These are the initial **whole-unit NON_MATCHING** measurements, closest first by
differing lines. A zero is not a promotion. "Untried" means no fresh source form,
after measurement and the cited earlier report/hard-log screening.

| Function / unit | Initial lines / score | C / expected bytes | Disposition and controlling history |
| --- | ---: | ---: | --- |
| `func_80105AB8` / st02 | 0 / 0 | 368 / 368 | Untried: isolated unused frame pads, no covering original sibling; retry10b, devsweep2, prior solsw20. |
| `func_800175FC` / main | 4 / 400 | 8 / 24 | Untried: machine-state stack restore has a native no-op; register-pinning devices refused; mainretry3, mainrule1, prior solsw10/21. |
| `func_800175D8` / main | 6 / 600 | 8 / 32 | Untried: machine-state stack save/switch has a native no-op; same history and refusal. |
| `func_80106238` / st19 | 12 / 450 | 616 / 616 | Fresh miss above; byte selector stays, signed-halfword hit remains refused. |
| `func_80015DB4` / main | 18 / 300 | 308 / 308 | Fresh miss above; OT address registers and tail addition remain. |
| `func_8010AB8C` / st03 | 18 / 839 | 364 / 368 | Untried: explicitly refused one-use pointer across calls; stagesingle1, retry11b, plain11, prior solsw5/22. |
| `func_801019EC` / st12 | 23 / 313 | 284 / 284 | Untried: private sp+0x10..0x1F gap, no original covering sibling; stagesingle2 r4/r5, prior solsw2/22. |
| `St19_fire_muzzle` / st19 | 25 / 148 | 540 / 540 | Fresh miss above; no invented always-true branch. |
| `func_8010720C` / st19 | 31 / 1158 | 412 / 440 | Untried: multi-field tail, signed countdown, single-sibling frame and dead count/index reuse already tried; prior solsw3/15, stageasm41, stagesingle3. No fresh covered lead. |
| `func_8010AA28` / st03 | 32 / 1098 | 352 / 356 | Untried: explicitly refused one-use pointer across calls; same st03 history. |
| `func_80102E44` / st12 | 38 / 704 | 540 / 552 | Untried: one-use wait-table address survives calls; 11-03 loads-only ruling does not cover addresses; stagerule1, solsw32, prior solsw2/22. |
| `func_80103A74` / st0f | 40 / 1623 | 452 / 436 | Untried: one distinct tail field cannot justify a saved pointer; stagesingle2, retry5a, prior solsw2/22. |
| `func_80016E90` / main | 74 / 3919 | 328 / 324 | Untried: packet-cursor reuse and named geometry constants already tried; display-slot address lifetime and scheduling remain; mainsecond1, mainleast1, mainold1, prior solsw10/21. |
| `func_80104124` / st19 | 140 / 4466 | 888 / 912 | Untried: child alias/reloads and state-machine scheduling; typed work already tried; stageasm41/47/48/50, stagesingle3, prior solsw3/15. |
| `func_80034EB8` / main | 173 / 7411 | 1420 / 1444 | Untried: paired-table walkers, frame/register/control-flow gaps; mainretry3, retry10c, mainbig5, prior solsw10/18. |
| `func_800346AC` / main | 368 / 23259 | 2368 / 2060 | Untried: defined third argument and large control-flow/register gap; prior unset-local forms refused; same main history. |

## Families and questions

`tools/families.py --json` reported 1,102 families. Only one contains a pool
member: the 552-byte idle chooser, st12 `func_80102E44`. Its other members are
st03 `func_80108EC0`, st04 `func_80103498`, st05 `func_8010E73C`, st06
`func_8010A684`, st08 `func_80103ED0`, st0a `func_80105D54`, st0b `func_801085DC`,
st0c `func_80103FF4`, st0d `func_80106708`, st0f `func_801022B0`, st10
`func_80103674`, st11 `func_80102930`, st13 `func_8010A250`, st19
`func_801021B0`, st1a `func_8010A87C`, st1b `func_80103820`, st1c
`func_80101724`. No promotion was available to port; every copy is untouched.

Questions: none. No uncovered form is claimed as MATCHING. With no promotions,
no fixture retirement or symbol naming pass is due.
