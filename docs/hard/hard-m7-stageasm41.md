# m7-stageasm41: st06/st0e/st19 FUNCTIONAL retries

Merged master `14b225f353755e992bd9011ec9ddffa116fc26cc` into the unreviewed stageasm39 tip `d5d00fcd41b3008032997c593da812bdc9e9d309`; range base is merge `2dfeb9019a4327ef5da1ed2f45af59f00f990b0d`.
No promotion survived the device/signature audit. At the stageasm41 retry tip `71421defb`, all production guards, fixtures, source and headers equal the merge base. The subsequent stageasm39 r2 fix `97b413e7e` changes its own marker view and field assertions, independently of these retries. Candidate-only improvements below were not installed.

## Figures and attempts

Start and end are **production** lines off, freshly compiled with the unit compiler and compared using the refreshed linked overlay ELF. Bytes are production / expected. Scratch candidate figures are explicitly identified in the last column; a lower scratch distance is not a promotion or equivalence verdict.

| Function | Start | End | Production form | Bytes / expected | New attempt and remaining difference |
|---|---:|---:|---|---:|---|
| `st19 St19_run_scene_script` | 1 | 1 | FUNCTIONAL, unchanged | 148 / 148 | New typed handler-table/handler-local and split-flow probes stay at 1 (148 B). Farm zero reads an uninitialized pointer in duplicate branches; rejected. |
| `st19 func_80113048` | 1 | 1 | FUNCTIONAL, unchanged | 236 / 236 | New multi-use motion subrecord with late +0x4E0 argument: 12 lines, 228 B. Guarded 1-line form retains the known early single-use pointer; not promoted. |
| `st06 func_80119B78` | 3 | 3 | FUNCTIONAL, unchanged | 276 / 276 | Typed peer-word view and prototyped definition can score zero only with the prior forbidden store/read order. Natural header and rotation order: 5 lines, 272 B. Tentative promotion restored in 8700956d9; no net source/header change. |
| `st06 func_801067CC` | 5 | 5 | FUNCTIONAL, unchanged | 180 / 176 | Natural index/pointer loops, typed result and stride probes stay >=5. Farm zero changes the real void main callee to volatile unsigned int; rejected. Correct signature stays 5. |
| `st06 func_80120968` | 9 | 9 | FUNCTIONAL, unchanged | 164 / 164 | Combined gate, saved kind byte, direct flags and goto probes stay >=9. Preserve the defined mask on all 256 child indices. |
| `st19 func_80111458` | 10 | 10 | FUNCTIONAL, unchanged | 256 / 268 | Real f10 member added to a scratch handler record and signed/unsigned counter forms stay 10. A redundant range test reaches 5 but is a scheduling device; rejected. |
| `st19 St19_step_actor_clip_06_script_cues` | 12 | 12 | FUNCTIONAL, unchanged | 120 / 132 | Switch/condition forms stay 12. Target saves a +0x4E0 address for a single later call; no new multi-field record use supports that pointer. |
| `st06 func_80104344` | 13 | 13 | FUNCTIONAL, unchanged | 176 / 176 | Inline player view and equivalent unsigned addition stay 13. Constant placement and caller register allocation differ. |
| `st06 func_80105234` | 14 | 14 | FUNCTIONAL, unchanged | 180 / 180 | Inline player view and equivalent unsigned addition stay 14. Constant placement and caller register allocation differ. |
| `st19 func_801046A0` | 16 | 16 | FUNCTIONAL, unchanged | 692 / 692 | Not retried: existing field-interior view and store-order device. Measured only; guarded form retained. |
| `st0e func_80102104` | 17 | 17 | FUNCTIONAL, unchanged | 216 / 208 | Signed/unsigned kind locals stay 17; byte local is worse. Callee really has three arguments; do not omit the zero arguments to copy the target delay slots. |
| `st0e func_80104F10` | 20 | 20 | FUNCTIONAL, unchanged | 400 / 400 | Typed multi-use hit-work view stays 20. Whole fixed-position copy: 19 lines but 408 B; not adopted. Reversed gate: 21 lines, 396 B. |
| `st19 func_80111B1C` | 23 | 23 | FUNCTIONAL, unchanged | 236 / 236 | Typed table row: 25 lines, 236 B; array view stays 23. Stack-index/output-byte register allocation differs. |
| `st19 func_80106238` | 26 | 26 | FUNCTIONAL, unchanged | 612 / 616 | Signed halfword selector probe: 25 lines, 612 B (input comes from an unsigned byte). Other widths/typed direction rows do not match. Scratch improvement only; production unchanged. |
| `st19 St19_fire_muzzle` | 28 | 28 | FUNCTIONAL, unchanged | 544 / 540 | Typed shot-work view: 32 lines, 544 B; late/inline player views worse. Player address hoisting and branch/helper registers differ. |
| `st19 func_80114E60` | 29 | 29 | FUNCTIONAL, unchanged | 344 / 356 | Stage-local probe stays 29. No second real +0x4E0 field access supports an early saved pointer. |
| `st19 func_8010720C` | 31 | 31 | FUNCTIONAL, unchanged | 412 / 440 | Typed multi-field effect work: 27 lines, 420 B; typed spark rows stay 31. Named byte/word phase union plus work view: 29 lines, 420 B. Scratch probes only. |
| `st0e func_8010E8A0` | 33 | 33 | FUNCTIONAL, unchanged | 376 / 372 | Typed player position and do-loop stay 33; narrow selector worse. Preserve masked shift count and callback-mutated selector semantics. |
| `st0e func_801081AC` | 34 | 34 | FUNCTIONAL, unchanged | 276 / 300 | Typed multi-field turn work stays 34; narrow difference worse. Flag toggle, address lifetime and branches differ. |
| `st06 func_80103438` | 47 | 47 | FUNCTIONAL, unchanged | 708 / 728 | Typed intro work: 60 lines, 712 B; inline/late player views worse. State-machine and byte-store register allocation differs. |
| `st06 func_8011EEBC` | 65 | 65 | FUNCTIONAL, unchanged | 740 / 760 | VECTOR/SVECTOR locals and equivalent hit/damage expressions stay 65. Saved registers and event control flow differ. |
| `st19 func_8010FCD4` | 72 | 72 | FUNCTIONAL, unchanged | 384 / 436 | Measured, no new candidate: PS1_RESIDUE leaves an uninitialized local copied on the PS1 side. Resolve defined-output/provenance first; no speculative pad or zero initialization to force a match. |
| `st19 func_80104124` | 140 | 140 | FUNCTIONAL, unchanged | 888 / 912 | Existing typed work timer used directly instead of the equivalent record member stays 140. Child-address reloads across calls/stores remain necessary for alias cases. |

## Rejected promotion and searches

Commits `1a015640d` and `dba7b0ab0` tentatively typed the st06 peer word and promoted `80119B78`. Historical `docs/hard/hard-m7-swarm31.md` records the non-natural f04/f03 store order and f56-before-zero reads as devices. The apparent match still depended on those devices. Corrective commit `8700956d9` restores both files exactly to the merge base; no reset, amend or rebase was used. A tiny peer-word record with no independent second field access is also not a basis for a scheduling view. No naming pass is due because no conversion remains.

- `j402`: official K&R import rejected the function before farm submission. `j404` imported that exact known K&R definition through a scratch-only parser adapter, then completed the 30-minute NFS search (`w9pbb7gz`): 164,800 iterations, 5,663 compile errors, 74,971 permuter failures, best score 5. Rejected returned `output-5-1/source.c`: `new_var` is `u32 *`, so `new_var + 0x328` writes at byte offset 0xCA0 instead of 0x328, outside `StgRec`. It also retains the forbidden f04-before-f03 and f56-before-zero ordering and an early single-use address. No valid improvement; production stays 3 lines off, 276/276 bytes.
- `j403` / `w9nios90`: st06 `801067CC`, zero-score output changes `Camera_init_scene_motion` from its actual `void` signature to `volatile unsigned int`. Rejected; the signature-correct source stays 5 lines off.
- `j405`: bonus setup failed before submission because a scratch source had no project root. `j406` / `wa4fv699`: new typed-table st19 `80110630` idea, zero after 3,964 iterations (158 compile errors). Output reads an uninitialized pointer in `if (new_var)` and assigns the same value in both arms. Rejected; defined source stays 1 line off.

## Remaining ranking and exclusions

Every eligible row above was measured. All ten primary functions and both bonus functions received a new probe; the remaining eligible table was also probed except device-bound `801046A0` and residue-bound `8010FCD4`, which were measured and audited only. No eligible row was left unmeasured. Rank the next round by the production End column; the 25-line selector and 27-line effect-work scratch ideas may be useful starts after independent equivalence checks. Known device-bound 1/3/16-line forms do not represent acceptable near-matches.

The five overlapping-store st06 functions (`8010C0F4`, `8010DD70`, `8010E234`, `80112C9C`, `80112F34`), recorded device-bound `80117BF0`, `80114988`, `80105D20`, both 180-byte retries and every foreign-overlay family remain excluded. The complete excluded-family inventory and its prior distances remain in `docs/hard/hard-m7-stageasm39.md`; none was retried. The st14 shared-tail pair and all 248-byte-frame family members were untouched.
