# m7-solsw13 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `b056cb15b667d0ba5f2f517f49cdfecf55a4fe3e`. All twelve pool entries were scored with their configured overlay pipeline (`-G0`); no compiler setting changed. No permuter, farm, or local PC test was run.

Result: one promotion, seven misses, four untried. Untried means scored and reviewed against the prior hard notes, without a new C-form experiment. Failed candidates were restored exactly. The committed promotion is st04 `func_801061D8` (`8b86f4fd3`, naming `a55823083`).

## Promotion

`func_801061D8` no longer carries the incremented step across the flag stores. The plain final `rec->f08++` matches. One original sibling alone, st04 `func_801092F8`, supplies the frame evidence: both original frames are 0x30 bytes, have no stack access at sp+0x10..0x1F, and save registers throughout sp+0x20..0x2F. This satisfies the shared-slot rule without combining siblings or using a slot inferred from converted C. The slot comment names that sibling. A middle-position increment was measured first (7 lines, score 235) and rejected.

The final body is 912 B and MATCHING. Formlint's repeated fA4 read was cached, then its narrow local widened to u32. The necessary s16 heading cast has the measured 36-line / 912-to-908 B comment. The independent fixture `src/pc/functest/st04_Stg_step_north_gate_camera.c` is retained; its old check totals are not claimed as a test run in this task.

## Fresh baseline

Figures below use the fresh linked tree and `tools/diff.py FUNC --unit UNIT --nonmatching`. A zero describes the FUNCTIONAL body, including its existing devices, and does not authorize promotion.

| Unit / function | Lines / score | C / expected B | Disposition |
|---|---:|---:|---|
| st04 `func_801061D8` | MATCH | 912 / 912 | promoted |
| st1d `func_80113238` | 3 / 15 | 1080 / 1080 | miss; Q1 below |
| st17 `func_8010787C` | MATCH | 116 / 116 | untried; one-use early address |
| st06 `func_801067CC` | 5 / 230 | 180 / 176 | miss |
| st19 `func_80111458` | 10 / 725 | 256 / 268 | miss |
| st10 `func_8010A584` | 12 / 70 | 224 / 224 | miss |
| st1d `func_80113788` | 21 / 693 | 344 / 352 | untried; one-field early address |
| st19 `func_80111B1C` | 23 / 1115 | 236 / 236 | miss |
| st10 `Stg_intro_step` | 50 / 1073 | 440 / 472 | untried; parked arithmetic zero |
| st04 `func_80107264` | 71 / 2559 | 740 / 744 | miss |
| st1a `func_80124158` | 105 / 3746 | 1216 / 1216 | miss |
| st1a `func_80125E80` | 145 / 6532 | 892 / 932 | untried; prior loop/frame searches |

## Misses and forms tried

Scratch comparisons used `--by-name` while an edited source made its linked ELF stale. Those figures are labelled below and compared only with a baseline in the same mode. Closest consequential candidates were also rebuilt and checked with a fresh linked ELF. No by-name verdict is treated as a promotion.

- **st1d `func_80113238`:** removing `next` and placing the state increment before both flag stores gives 11 lines / 710 by name; between f00 and f06 gives 5 / 35; between f06 and f00 gives 8 / 50. The f00/state/f06 form was temporarily made plain C and rebuilt: **2 lines / 20**, both final-store positions. A real 0x1C-byte group view at record +0x308 (u16 flags at +0, u32 effect word at +0x18) plus f00/f06/state stores gives a **fresh linked MATCH, 1080 B**, with no carry local. Its pointer accesses two distinct real fields, fitting the 2026-10-26 typed-sub-record rule. However, it retains the pre-existing cancelling arithmetic described in Q1. Removing that arithmetic gives **41 lines / 1520, 1040 / 1080 B**. No candidate or type declaration is committed.
- **st06 `func_801067CC`:** swapping the independent handler-table and D_800BC7F0 setup stores gives 11 lines / 320 by name, still 180 / 176 B. The closest retained form stays 5 / 230. Earlier natural loop forms and the refused void-callee return-type / empty-loop devices were not rerun (`hard-m7-stagesingle1.md`, `hard-m7-stageasm41.md`, `hard-m7-farmhits12.md`).
- **st10 `func_8010A584`:** loop-tail UV-index advance gives 11 / 80 by name; declaration-time index initialization gives 13 / 88; signed index, host pointer formed after the allocator, and assignment at the first source load each give 10 / 60. Narrow u/v loads worsen to 12 / 260, 232 / 224 B. The host-pointer candidate was rebuilt and remeasured with a fresh linked ELF: **12 / 70, 224 / 224 B**, no improvement over the baseline. The s2/s3 allocation remains. Prior two-word typed cursors and permuter noise were not rerun (`hard-m7-families15.md`, `hard-m7-stagefam6.md`).
- **st19 `func_80111458`:** complete switch arms each containing the common camera/update tail (the 2026-11-02 arm-duplication ruling) give 65 / 3408 by name, 376 / 268 B. The 10 / 725 baseline stays. The old raw-offset f10 word view was not reintroduced (`hard-m7-sw29.md`, `hard-m7-stageasm41.md`).
- **st19 `func_80111B1C`:** a chained assignment for the identical sentinel stores, keeping their order, gives 20 / 1100 by name, exactly the restored baseline in that mode. It remains 236 B. Prior table-row/cursor forms and empty-loop barriers were not repeated (`hard-m7-stageasm4.md`, `hard-m7-stageasm41.md`, `hard-m7-sw29.md`).
- **st04 `func_80107264`:** wide saved-byte locals, grouped independent x/y/z backup stores, and both together each give 66 / 2409 by name, exactly the restored baseline in that mode, 740 / 744 B. No form is retained. The existing typed tail and restore-first arm already incorporate earlier work (`hard-m7-stagesingle1.md`, `hard-m7-stageasm21.md`).
- **st1a `func_80124158`:** a real three-field controller view at record +0x14 (list address, selected address, signed key), and that view together with full StgRec object fields before ObjCall casts, each give 103 / 3731 by name, exactly the restored baseline in that mode, 1216 B. No view or source change is retained (`hard-m7-stagefam1.md`, `hard-m7-stagerule1.md`).

## Untried after prior-attempt review

- st17 `func_8010787C`: the early +0x4E0 address is passed once after opaque calls. Neither a second field access nor a preceding memory load exists to apply the newer rulings. The original zero is the refused D7 form (`hard-m7-families18.md`, `hard-m7-functd7.md`).
- st10 `Stg_intro_step`: the zero parked in s16 is added to a heading and tested, not a repeated clear mask. The 11-03 non-const mask ruling does not reopen it (`hard-m7-retry10b.md`, `hard-m7-devsweep2.md`).
- st1d `func_80113788`: the +0x308 pointer serves one word store. A second honest field use is absent; the old one-field D7 forms were not repeated (`hard-m7-sw29.md`, `hard-m7-stagefam1.md`).
- st1a `func_80125E80`: the current loops are far off and no new mask, load-before-call, or multi-field pointer opportunity was identified beyond the typed map/row forms already tried. The earlier table, tile-pointer and stack-copy forms were read and not repeated (`hard-ptrorder.md`, `hard-m7-stagerule1.md`).

## Q1: cancelling arithmetic in the exact st1d candidate

The retained FUNCTIONAL body forms `n = ((v & 0x7F) << 8) | f0E`, then `scaled = n * 10`, then calls the helper with `scaled / 10`. Here n is 0..32767, so the signed multiplication is defined and the division cancels it exactly. The original assembly also performs the multiply/divide sequence; the existing source comment explicitly says the separate local prevents folding.

May that assembly-derived two-statement conversion remain in MATCHING C, despite the general ban on cancelling operations? No current ruling clearly permits it, so the exact typed-group candidate stays uncommitted and the function remains FUNCTIONAL. The no-cancellation measurement above establishes the outstanding gap. A review copy is saved locally at `.team/m7-solsw13-13238-question.c`.
