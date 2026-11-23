# m7-soltest1 r1: st13 Stg_throwable_fly

Result: MATCHING, 628 / 628 bytes, 0 differing lines, score 0. The retry
replaces the early yaw address with scalar loads before rsin and rcos. It
also makes the collision-result left shift unsigned. The existing independent
`st13_Stg_throwable_fly` fixture and its registration are retained.

## Original-frame evidence and applicable rulings

The target's original frame is 0x38 bytes. Its only stack accesses save and
restore s0 at 0x28, s1 at 0x2C and ra at 0x30; sp+0x10..0x27 is unused.
The original st00 `func_8010F674` has the same frame, saved-register offsets
and entire unused 24-byte region. That one sibling covers the gap by itself;
no union of siblings is needed. This follows the 2026-11-02 original-sibling
frame ruling. Evidence: `expected/split/st00/asm/text_8010A9C8.s`, function
`func_8010F674`, and the target's original assembly.

The suggested neighbours `func_80102088`, `func_801024F4`, `func_80102894`
and `Stg_state_tint_step` only establish a 16-byte gap at sp+0x10..0x1F;
they do not establish the target's full gap. Other 0x38-byte frames in this
unit, including `func_80101F60`, `func_8010310C`, `func_80103368` and
`func_80103580`, use their lower stack area for outgoing arguments or locals.

The yaw is loaded afresh before each trig call; its second load remains
after rsin, so an opaque call can change the player record. There is no
pointer local surviving either call. This uses the 2026-11-03 early-load
ruling and the 2026-11-02 permission to reuse a fully consumed scalar local.
The independent final screen/flag stores use the 2026-11-01 store-order ruling.
`D_800B5206[0]` is the signed yaw halfword at Player_work+0x56, also expressed
by `PL_WORK.rot.y` (rot starts at +0x54).

## Measurements

All fresh candidates were compiled with the unit's configured PS1 pipeline
in scratch files, with only the target promoted; the other FUNCTIONAL bodies
remained assembly. Relocations were resolved using the current st13 ELF.

| Form | Differing lines | Score | Built / original bytes | Outcome |
| --- | ---: | ---: | --- | --- |
| Retained target-only control, including its early yaw pointer | 0 | 0 | 628 / 628 | Control only; the early pointer is not an allowed MATCHING form. |
| Scalar yaw loads before each trig call, verified single-sibling gap | 0 | 0 | 628 / 628 | Accepted fresh form. |
| Scalar yaw loads plus one typed StgMoveArr motion pointer and shared gap | 43 | 612 | 636 / 628 | Rejected; typed multi-field use is allowed but worsens codegen. |
| Same typed-motion form with no unused frame slot | 48 | 742 | 636 / 628 | Rejected; no-pad variant does not match. |
| Accepted form with unsigned collision-result shift | 0 | 0 | 628 / 628 | Landed; removes signed-left-shift UB without changing codegen. |
| Accepted form with an s16 cast instead of the collision-result shift | 0 | 0 | 628 / 628 | Also matches; unsigned shift retained. |
| Accepted form with lifetime local widened to s32 | 1 | 200 | 628 / 628 | Rejected; loses the unsigned-byte lifetime behavior. |

The conventional whole-unit `--nonmatching` comparison reproduces the earlier
15-line, score-75 result, but also changes preceding FUNCTIONAL functions and
therefore symbol offsets. The target-only control and final normal build
match exactly; the 15-line figure is not the final function's distance.

Formlint: widening the lifetime local to either s32 or u32 changes one line;
caching f0F changes 36 lines and grows 628 -> 636 bytes. Both retained forms
have their measured reasons beside the code. No PLAIN MATCHES remain.

The prior stageasm49 no-pad/direct-yaw and logical screen-store retries were
read first and were not repeated. No permuter was run, as instructed; the
rejected forms above preserve the near-miss measurements. No new ruling is
needed for the landed form.
