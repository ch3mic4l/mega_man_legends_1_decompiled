# m7-solsw39 r1: bounded MATCHING retry

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`. No promotions; all
source probes restored. No compiler configuration changes, permuter, farm
or local PC tests. Measurements ended before 00:18 PST, 2026-11-04.

## Fresh measurements and misses

### main `func_80018534` (796 B, stays ASM)

Read `hard-m7-lane4h.md`, `hard-m7-lane4i.md`,
`hard-m7-maineleventh1.md`, and `hard-m7-d1lane1.md` first. The old
coordinate extern overlap and pointers before `D_80082197` are not eligible.

Isolated scratch C used the configured -G0 pipeline: a 40-byte quad record
with real word/halfword/byte fields, one `Pt16` coordinate array, paired
color words at `Load_screen_picture_colours`, page words at `Load_screen_picture_pages`, and indices based
at the real `D_80082194` table. Mode and progress are reusable loaded values;
both transform-call arms have their own arguments. These are isolated
candidate distances, not byte-identity claims or adopted replacements.

| Index access | Normal -O2: lines / score; built B | Approved scratch -O2 -fno-expensive-optimizations: lines / score; built B |
|---|---|---|
| Count-indexed four corners; quad `&buffer[count]` | 117 / 2910; 804 | 129 / 3770; 804 |
| One typed four-byte row cursor | 110 / 3270; 784 | 122 / 4130; 784 |

The row cursor advances once per record to one-past at exit. A four-cursor
draft was discarded because its final displaced-pointer increments would
exceed the 40-byte table's one-past bound; its distances are not eligible
results. The approved D1 setting does not match and is not adopted. About
7 minutes, including layout/prior-attempt inspection.

### main `func_8001CC7C` (228 B, stays ASM)

Reconstructed the ordinary baseline: file-table LBA load, original resets,
`PS1_A(dest)`, real `Cd_file_table[file].size` access, callback/seek/read
calls. It reproduces the logged 22 lines / score 1248, 232/228 B
(`--nonmatching --by-name`); it does not open a new form. The position and
result-buffer addresses remain saved across calls instead of being rebuilt.
Typed-entry, folded-assignment and early position-pointer searches already
appear in `hard.md` and were not repeated. No compiler-setting approval
applies here; the 11-03 load ruling does not cover a one-use early address.
About 2 minutes; restored ASM.

### st04 `func_80107264` (744 B, stays FUNCTIONAL)

Earlier typed-tail, byte-width and grouped position-store forms are in
`hard-m7-stagesingle1.md` and `hard-m7-solsw13.md`. Fresh probes reorder only
independent flag updates in the restore arm (11-01 independent stores /
11-02 independent field-read ruling):

| Restore-arm order | Lines / score, --nonmatching --by-name | Built / target B |
|---|---|---|
| Tail flags, player flags, global flags | 52 / 1884 | 744 / 744 |
| Global flags, tail flags, player flags | 52 / 1884 | 744 / 744 |
| Player flags, global flags, tail flags | 66 / 2409 | 740 / 744 |

Baseline in that same mode: 66 / 2409, 740/744 B; address-resolved baseline:
71 / 2559. The first two recover the target size but differ in the prologue,
initialization loads/stores and restore order. No barrier or carry temp
added; original FUNCTIONAL source and fixture restored. About 3 minutes.

### st09 `func_80114A18` (836 B, stays FUNCTIONAL)

Read `hard-m7-families13.md`, `hard-m7-stagefam4.md`, and prior solsw22 notes.
Fresh lexical scopes put two `SVECTOR *` position locals only in case 0 and
a separate `StgFx *` allocator result only in case 2. With the player pointer
at function scope: 37 / 206, 836 B. With it also inside case 0: 42 / 622,
836 B. Baseline: 3 / 210, 836 B. Neither matches; restored both, retaining
no position-as-effect view for promotion. About 1 minute.

## Pool inventory and prior-only exclusions

Every entry was measured by `tools/diff.py --nonmatching` in its assigned
unit. An ASM entry measures retained assembly, not a C candidate: apparent
matches and relocation-only distances do not count as promotions. Expected
objects needed `make expected`; sandbox MASPSX `FileNotFoundError: '-G0'`
results were discarded and measurements rerun outside the sandbox.

| Function | Tier | Baseline lines / score; built / target B | Disposition / prior evidence |
|---|---|---|---|
| `func_80017820` | ASM | ASM only; 12 B | Untried: architectural stack-register comparison; ordinary local-address C is not equivalent. Prior register-variable forms emit 8/12 B, `hard.md:129`. |
| `func_80017860` | ASM | ASM only; 12 B | Untried: trap stub; instruction words or undefined C are not plain C, `hard.md:168`. |
| `func_80018534` | ASM | ASM only; 796 B | Fresh miss above; D1 probe measured. |
| `func_8001CC7C` | ASM | ASM only; 228 B | Reconstructed baseline miss above. |
| st04 `func_80107264` | FUNCTIONAL | 71 / 2559; 740 / 744 | Fresh miss above. |
| `func_800176A4` | FUNCTIONAL | 18 / 930; 80 / 56 | Untried: explicit/block/aggregate copy and loop forms exhausted; `hard-m7-mainretry2.md`, `hard-m7-mainretry3.md`, `hard-m7-solsw8.md`. |
| `func_800176DC` | FUNCTIONAL | 28 / 1150; 116 / 88 | Untried: preserve whole-block loads for overlaps; named block and aggregate forms already tried, `hard-m7-mainretry3.md`. |
| `func_80017734` | FUNCTIONAL | 38 / 4320; 120 / 152 | Untried: original inline copy and hand-assembly frame/register shape, `hard-m7-mainretry2.md`. |
| `func_800177CC` | FUNCTIONAL | 2 / 105; 24 / 20 | Untried: postincrement copy/loop-tail blocker; direct/goto/recursive forms logged, `hard-m7-swfix16.md`, `hard-m7-mainretry3.md`. |
| `func_800177E0` | FUNCTIONAL | 4 / 115; 28 / 24 | Untried: same loop-tail blocker plus held -1, `hard-m7-mainrule1.md`, `hard-m7-mainretry3.md`. |
| `func_800177F8` | FUNCTIONAL | 3 / 210; 40 / 40 | Untried: const/retry/common-exit forms already measured, `hard-m7-solsw8.md`; stale-pointer and indeterminate forms still refused. |
| `func_8001782C` | FUNCTIONAL | 7 / 65; 52 / 52 | Untried: complement and cursor orders exhausted, `hard-m7-mainfn1.md`, `hard-m7-mainretry3.md`; redundant algebraic search form refused. |
| `func_80017B24` | FUNCTIONAL | 27 / 325; 260 / 268 | Untried: buffer/mask and frame gap; pad/OT forms already measured, `hard-m7-mainrule1.md`, `hard-m7-solsw8.md`. No frame local added. |
| st09 `func_80113878` | FUNCTIONAL | MATCH; 244 / 244 | Untried: expressly refused position self-stores, D2; `hard-m7-devsweep1.md`, `hard-m7-stagefam4.md`. |
| st09 `func_80114A18` | FUNCTIONAL | 3 / 210; 836 / 836 | Fresh miss above. |
| `func_8001DA8C` | FUNCTIONAL | 50 / 1546; 584 / 580 | Untried: nested mode tests, duplicated/shared call tails and byte-mask schedules logged, `hard-m7-mainretry3.md`, `hard-m7-swfix21.md`, `hard-m7-functd7.md`. |
| st1a `func_8012C1C0` | FUNCTIONAL | 17 / 405; 104 / 104 | Untried: widths, unsigned/signed neutral reuse and masks already measured, `hard-m7-singlerule1.md`, `hard-m7-retry2a.md`, `hard-m7-solsw4.md`. |

## Family boundary

`tools/families.py --json` finds two multi-copy normalized families touching
the pool. No candidate matched, so nothing was ported. Outside-pool copies:

- 244 B, pool st09 `func_80113878`: st00 `func_80110070`, st05
  `func_80122764`, st06 `func_8011DEA8`, st0a `func_80112638`, st0b
  `func_80111558`, st13 `func_80102C7C`, st14 `func_801107AC`, shl_05
  `func_800D935C`.
- 836 B, pool st09 `func_80114A18`: st00 `func_8011085C`.

No new ruling question; no uncovered form is committed as MATCHING.
