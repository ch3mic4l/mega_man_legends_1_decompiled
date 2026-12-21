# m7-remb2 r1: Batch 2 ruling retries

Base: `cbaf735b956175d0425951c62f739d28eb8425fa` (master merged into lane4).
After review: zero promotions, twelve FUNCTIONAL misses, no skips. No shared header,
compiler setting or out-of-pool function changed. Each search was bounded below
25 minutes; the one farm permuter ran for 180 seconds on eight cores.

## Measurement and gates

The class-d condition for R107/R199/R005/R013/R178/R085/R193/R122/R038/R183/R185
is: **“Device-free scheduling/register-allocation retry; keep only legal field
macros and original reads/calls/stores.”** The accompanying gate is **“Existing
raw cross-field stores must first become approved real-field macros; do not
reuse an invalid historical low-score form.”** R054's separate condition is below.
Review found that R038's effect view re-types real fields and is not honest; its extent alone does not satisfy the gate.
The approved computed random halfword-pair macro was already present after merge.

Scratch measurements use each unit's normal compiler and `-G` setting through
`gprobe.compile_c`, enabling only the target function's NON_MATCHING group.
They use `tools.diff`'s expected object, linked ELF and original symbols for
address comparison. Counts are differing display lines / score; sizes are
candidate bytes / expected bytes. Equal sizes are written once. These scratch
figures are search evidence, not promotion proof. Both attempted promotions passed the normal linked `tools/diff.py` and whole-game
`make check`, but review refused their forms; they are FUNCTIONAL again.
The retained driver, variants and output are under `/tmp/remb2/` (`probe.py`,
`variants1.py`..`variants3.py`, `callback_fix.py`, `tail_probe.py`, `tail2.py`,
`actor2.py`, `actor3.py`, and their logs); compile errors are excluded from the
figures below. The review found refused forms in both attempted promotions.
Their guards, fixtures and registrations were restored in m7-remb3 r1.

## Review demotions

R178 and R038 are FUNCTIONAL again. The linked byte matches below are historical
measurements, not accepted promotions. The naming passes are retained. The
m7-remb3 r1 report records the restoration commits and focused fixture results.

| Row / function / unit | Historical measurement | Blocking ruling after review |
| --- | --- | --- |
| R178 `func_8010CDE4`, st1d/gunner_and_patrol | Refused byte-offset form matched, 404 B; typed array-element memcpy differs 1 line / score 10 | Raw `(u8 *)parent + 0x188 + 8*i` exists to flip addition operand order. Use of a byte offset instead of the real `f180[i + 1]` field is refused; cross-type memcpy is not a ruled promotion form. Keep FUNCTIONAL. |
| R038 `func_8010EFD4`, st13/objects_and_actors | Refused view form matched, 828 B | Gate G fails: +368/+378 head clears overlay real fields instead of approved macros; the +360 whole-StgPos copy overlays four real halfwords and puns an SVECTOR. Keep FUNCTIONAL. The short comment is merged; computed random half-pair rationale remains. |

## Unchanged misses

| Row / function / unit | Measured baseline | Bounded trials and remaining blocker |
| --- | --- | --- |
| R107 `func_80110630`, st19/sparks_and_particles | 1 / 200, 148 B | Honest callback-record aliases, explicit branch and split callback retain 1 / 200. The jalr delay slot still differs. No never-assigned local from the rejected historical draft. |
| R199 `func_801D8490`, support/support_screen | 8 / 250, 148 B | OT offset/index and head/tail locals retain 8 / 250. Inlining the DB expression gives 26 / 410, 156/148 B. Preserve all four calls and the existing addPrims contract. |
| R005 `func_801080E8`, st10/npcs_and_shooters | 7 / 35, 260 B | First replace raw +8/+C words with real-field BYTE_QUAD macros in scratch. Macro-only and effect lexical scope retain 7 / 35. Position memcpy gives 16 / 1240, 244/260 B; reading stored position gives 7 / 50. One display line is the existing Stg_effect_bind_pos/func_80047148 symbol alias; six are register differences. Do not change an out-of-pool declaration to hide it. |
| R013 `func_80106D00`, st11/npcs_and_shooters | 6 / 30, 260 B | Real-field macros and effect scope retain 6 / 30. Position memcpy gives 15 / 1235, 244/260 B; stored-position reads give 6 / 45. Independent fixed-position store orders give 6 / 50–60. Calls and observable reads retain their order. |
| R085 `func_8010B7A4`, st17/orbit_actor | 2 / 20, 452 B | Reverse increments and signed j retain 2 / 20; reversed initialization gives 5 / 285; signed i gives 4 / 420; derived j gives 37 / 1578, 456/452 B. Final cursor-loop setup still differs. Farm permuter also stops at score 20; no generated edit adopted. |
| R193 `func_800D8854`, shl_06/spread_shot | 12 / 360, 536 B | Split mask retains 12 / 360; inline spread gives 18 / 2490; commuted operands 18 / 420; s16 spread 23 / 1570, 548/536 B. Repeated a0 setup order remains. Existing sibling-backed frame locals unchanged; no extra gap or pad. |
| R122 `func_801066A0`, st1a/finale_scene | 36 / 680, 664/668 B | The 11-03 named non-const ~2 mask, reused by the actual two masked stores, gives 2 / 20, 668 B; const folds back to baseline, s8 gives 5 / 85. Remaining li a0=2 / v0=0x80 order differs. No parked unused constant or early address added. |
| R183 `func_801109A4`, st1d/key_door | 105 / 3746, 1216 B | Reversed bounds, signed delta with unsigned comparison and inline final copy retain 105 / 3746. Cursor increment variant worsens to 117 / 4110, 1228/1216 B. The historical two-line figure is not the merged baseline. No fabricated table extent or view introduced. |
| R185 `func_80111D78`, st1d/key_door | 5 / 175, 1252/1248 B | Explicit 0/1 assignments and equivalent while retain baseline. s32/u32 match local gives 24 / 660, 1236/1248 B; for initialization gives 15 / 920, 1248 B; negated boolean gives 9 / 975, 1252/1248 B. Extra match=1 load still fails the delay-slot shape. Existing real-field half-pair retained. |
| R054 `Stg_actor_init`, st14/interactive_and_patrol_actors | 24 / 1700, 292/300 B | Real-field macros alone retain baseline; direct real scale halfwords give 18 / 1070, 288/300 B. A Q2 byte-table carry consumed by a shift (the byte field may alias the table) plus real macros reaches 10 / 250, 300 B; zero-store scheduling still differs. No early +348/+358 pointer, and constant-zero uses of a computed-word macro were not accepted as legal gains. |

R054's exact condition: **“Replace raw zero words +358/+35C with real half-pairs,
+368/+36C with real half+byte+byte macros; +378 is a computed whole-word pair.
Preserve call and lookup order.”** The 11-10 computed pair and three-field macro
ruling requires fields to retain their own uses and does not license historical
address-only +348/+358 pointers. Scratch used f354.z/w, f35C/E, f368/36A/B,
f36C/E/F and computed f378/f37A. The committed function remains byte-for-byte
unchanged from base because no permitted trial matched.

## Farm search and final evidence

Own recorded local job `j1051`, farm permuter `c4zgui5g`, R085, eight cores,
180 seconds. Farm completed with rc 124 (time bound), wrapper exit 0, best score
20, 27,820 iterations, 936 compile errors. Its best source only adds a redundant
j assignment in loop initialization; it does not match and was not adopted.
Logs: `/home/chris/.local/share/servbot/jobs/j1051/out.log` and
`/tmp/remb2/permuter-R085/`. No separate farm test was requested or run:
**farm test: lane tip (orchestrator)**.

Per-function commit IDs, branchclash and exact-tip validation are in
`.team/m7-remb2-r1-report.md`. The review supersedes the original promotion claims. No refused form is retried in Batch 3.
