# m7-solsw24 r1: matching retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`. One promotion, five fresh misses,
eleven history-screened functions without a new conversion form. All 17 pool entries were
scored with `tools/diff.py FUNC --nonmatching` at their configured settings: main
`game_80037534.c` uses -G32, the three overlay files use -G0. No settings changed.
No permuter, farm test or local pc-test was run.

## Promotion

`func_80039630` (440 B) matches with the final follow-position stores in x/y/z order,
rather than x/z/y. This is the 2026-11-01 independent-store and 2026-11-02 field-read
reorder ruling: all three destination words are distinct, their player/height inputs
are unchanged, and no call lies between them. Whole-file NON_MATCHING starts at
38 lines / score 650; the isolated original is 14 / 380. The x/y/z form is 0 / 0,
440/440 B. z/x/y gives 15 / 415, z/y/x 8 / 40, y/x/z 14 / 525, y/z/x 10 / 505;
the typed-player form remains 14 / 380. The existing shared `CameraWork` layout and
the assembly-derived fixture remain unchanged.

Conversion: `9c1e19bac`. Formlint-required heading cache and home-copy NEEDED figures:
`c2366c33d`. Separate naming pass: `8e7633696`. The symbol remains unchanged because
its callers/fixture consumers are outside the pool; the proposal is in `docs/naming.md`
and the task note is at the end of `docs/naming-log.md`.

## Fresh misses: source restored/unchanged

Scratch probes compile one selected FUNCTIONAL body as plain C and keep the other
FUNCTIONAL bodies as assembly. This avoids counting whole-file NON_MATCHING section
movement and literal/relocation display differences as instruction changes. Every
scratch comparison uses the current linked ELF and the original symbol definitions;
only the full byte-identical rebuild authorizes a promotion. Figures below are
lines / score, followed by built/expected bytes. Failed declaration-only scratch
preparations are not scores.

| Function | Forms tried and outcome | Earlier evidence consulted |
| --- | --- | --- |
| `func_80039B80` | A switch with zero/default arms and a positive unsigned-byte test each give 3 / 20, 36/36 B. Reusing the consumed flag local as the returned word gives 4 / 220, 36/36 B. The flag still lands in v0 instead of v1; the parked-constant device is not retained. | `hard-m7-retry10a.md`, `hard-m7-mainsecond1.md`, `hard-m7-devsweep1.md` |
| `func_80037FB4` | Reloading scratchpad shift counts at use via `PS1_SLLV` gives 96 / 4663, 916/880 B. Also measuring a complete initial vector copy gives 69 / 1978, 912/880 B; replacing the matrix/padding copy by a byte copy gives 76 / 5880, 944/880 B. Copy forms are measurement-only: overlapping input contracts are not established, and none matches. Original 106 / 6176, 908/880 B retained. | `hard-m7-mainuntried3.md`, `hard-m7-mainretry4.md`, `hard-m7-mainretry5.md` |
| `func_80039E50` | Replacing the offset macros with the existing `CameraWork` fields gives the same isolated 8 / 140, 348/348 B. The followDistance load still precedes the two 0x200 stores. Original whole-file score is 25 / 505. | `hard-m7-card-t9zy.md`, `hard-m7-mainrule1.md` |
| `func_8003A264` | Explicit lower-bound/arc locals, as in the neighboring camera start, improve the isolated 9 / 495 to 5 / 75, 336/336 B. The source-distance load still precedes the 0x200 stores. Whole-file baseline is 28 / 590. No new constant local or load/store barrier added; original source retained. | `hard-m7-mainretry4.md`, `hard-m7-mainretry5.md`, `hard-m7-lane4d.md` |
| `func_8003A918` | Sequential maximum-absolute-component comparisons using a fully consumed temporary, then either the existing conditional do/while or an ordinary for loop, both give 151 / 13897, 640/780 B. They lose to the original 122 / 8694, 808/780 B, which remains unchanged. | `hard-m7-mainuntried2.md`, `hard-m7-mainretry4.md`, `hard-m7-mainretry5.md` |

## History-screened: no new conversion form

These were measured and read, but no previously untried form within the current rulings
was identified. No refused form was repeated merely to reproduce a zero.

| Function | Entry lines / score; bytes | Reason and prior evidence |
| --- | --- | --- |
| `func_80037CD8` | MATCH; 648/648 | Retains unused frame padding and the expressly refused per-iteration loop-invariant product. `hard-m7-mainrule1.md` r2 and the 11-02 ruling; prior `hard-m7-solsw15.md`. |
| `func_80038370` | 2 / 10; 308/308 | The isolated instruction match still needs the private sp+0x10..0x6F gap. No one original sibling covering it is established. `hard-m7-mainsecond1.md`, `hard-m7-mainrule1.md`, prior `hard-m7-solsw15.md` (3A918/3AD14 do not cover it). |
| `func_80038648` | 86 / 3778; 628/588 | Existing closer forms need a scalar alias for an array; the retained negative table base is also not a promotion form. Argument/constant scheduling remains. `hard-m7-mainuntried1.md`, `hard-m7-farmhits26.md`, `hard-m7-lane6gap1.md`. |
| `func_80038894` | 209 / 2185; 2628/2616 | The original blend passes an unwritten fourth vector word; the C explicitly writes zero instead. The callee argument/codegen mismatch and allocation remain. `hard-m7-lane6.md`, `hard-m7-maintwentysecond1.md`, `hard-m7-mainbig5.md`. |
| `Camera_reverse_transition` | 67 / 5665; 316/316 | Isolated baseline 59 / 5200. Typed camera/vector and snapshot variants were already tried; vector copies and initial loads/stores still schedule differently. `hard-ptrorder.md`, `hard-m7-mainretry4.md`, `hard-m7-mainretry5.md`. |
| `Camera_run_queued_command` | 68 / 5615; 256/288 | Isolated baseline 68 / 5605. Switch/copy-loop shape and the original jump-table alignment remain; no compiler-setting or padding workaround. `hard-m7-mainsecond1.md`, `hard-m7-mainrule1.md`. |
| `func_80111458` | 10 / 725; 256/268 | Real-field/signed/unsigned views and duplicated switch-arm tails already tried. The old raw-offset reload and redundant range-test devices remain refused. `hard-m7-stageasm41.md`, `hard-m7-stagesingle3.md`, prior `hard-m7-solsw13.md`. |
| `func_80111B1C` | 23 / 1115; 236/236 | Isolated baseline 20 / 1100. Typed rows/cursors, independent output store orders and chained sentinel stores already tried; empty-loop reload barriers remain refused. `hard-m7-stageasm4.md`, `hard-m7-stageasm41.md`, prior `hard-m7-solsw13.md`. |
| `func_80113878` | MATCH; 244/244 | Retains the expressly refused position self-stores. `hard-m7-devsweep1.md`; no new authorization for them. |
| `func_80114A18` | 3 / 210; 836/836 | The two position-address setups remain reversed. Real position views and declaration/order variants were already exhausted; no oversized pointer or unset-local form. `hard-m7-families13.md`, `hard-m7-stageasm13.md`, prior `hard-m7-solsw22.md`. |
| `func_8012C1C0` | 17 / 405; 104/104 | Width/corner/cell/result locals, early returns and consumed-local reuse already tried. `hard-m7-sweep71.md`, `hard-m7-stageasm42.md`, `hard-m7-stageasm52.md`, `hard-m7-singlerule1.md`, prior `hard-m7-solsw20.md`. |

## Families outside the pool

`tools/families.py` identifies no family for the promoted function. The unmodified
`func_80113878` has copies in st00 (`func_80110070`), st05 (`func_80122764`), st06
(`func_8011DEA8`), st0a (`func_80112638`), st0b (`func_80111558`), st13
(`func_80102C7C`), st14 (`func_801107AC`) and shl_05 (`func_800D935C`).
`func_80114A18` has the st00 copy `func_8011085C`. All are outside the pool and untouched.
