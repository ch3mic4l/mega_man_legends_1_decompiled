# m7-solsw55 r1: bounded MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`.
Outcome: **0 promoted / 3 fresh misses / 13 untried beyond measurement and history screening**.
All 16 pool entries retain their original tier and source. No compiler setting,
ABI, fixture, or symbol name changes. No permuter, farm test, or local PC test.
Conversion work ended at approximately 01:40 PST on 2026-11-04, before the 03:35 cutoff.

## Measurement method

Ran `make expected`, then `tools/diff.py FUNC --nonmatching` at the configured
settings, adding `--unit st10/area_spawns_and_near_actors` for `func_80101F5C` and `--unit st0d/boat_shop_scenes`
for `func_801042D0` because those names occur in other units too.
Every pool file uses -G0/-O2, including the main loader's existing file override.
The sandboxed MASPSX subprocess failed with `FileNotFoundError: '-G0'`; those
failed attempts are excluded. The measurements below succeeded outside the
sandbox with the same configured pipeline.

An ASM entry measures retained assembly, including relocation differences
caused by FUNCTIONAL neighbours, and is never counted as a C match.
Fresh candidates were compiled from isolated source copies under `/tmp` with
`gprobe.compile_c` and compared with `diff.diff_function`, using the current
linked ELF and original-symbol map. Other FUNCTIONAL bodies stayed ASM.
Figures include the diff tool's relocation artifacts; no improvement is a
byte-identity claim. No production source was edited for these probes.

## Priority entries and fresh misses

### `func_80017820`: unchanged ASM, no new C probe

Inspected its original assembly and `docs/hard.md:129`, plus prior solsw39.
It compares the architectural stack pointer with the argument. A local-address
comparison would change its meaning; the previously tried register-variable
forms miss the return-delay-slot placement. No new plain-C machine-state
representation was found. About 1 active minute with the next stub.

### `func_80017860`: unchanged ASM, no new C probe

Inspected its original assembly and `docs/hard.md:168`, plus prior solsw39.
The body is a trap followed by return. The earlier raw instruction-word match
is not decompiled C. No instruction encoding, inline assembly, or undefined
C substitute was tried. Shares the one-minute stub audit above.

### `func_80018534`: fresh miss, unchanged ASM

Prior: hard-m7-lane4h, hard-m7-lane4i, hard-m7-maineleventh1,
hard-m7-d1lane1, and prior hard-m7-solsw39. The former overlapping coordinate
extern and pointers before `D_80082197` remain excluded.

The scratch draft uses one four-byte point record for both coordinates,
paired color words, a complete 40-byte quad record, the real corner-table base
`D_80082194`, and the existing primitive-link macros. Fresh control forms:

| Form | Normal -O2: lines / score; built / expected B | Approved scratch -O2 -fno-expensive-optimizations |
| --- | --- | --- |
| Typed corner-row cursor, stop at the table's one-past end | 111 / 4205; 784 / 796 | 118 / 5040; 784 / 796 |
| Four byte cursors, stop before their final increment | 114 / 4750; 840 / 796 | 133 / 6265; 840 / 796 |

The first differs from the prior counted row-cursor loop by testing the cursor
against the table end. The second addresses the bounds failure of the old
four-cursor forms: all cursors start within the actual 40-byte table, and
none advances beyond its last live element after the tenth quad. The quad
cursor advances only to its array's one-past end. Both retain real x/y field
accesses instead of an extern starting inside a point.

Rulings examined: 11-01 typed array walking and 10-26 honest record views;
the brief's measure-first D1 approval was exercised only in scratch compiler
configuration. Neither setting matches, so neither source nor flags were
adopted. About 5 active minutes, including reconstruction and measurements.
`func_8001246C` is outside this pool and was not measured or touched.

### `func_8001CC7C`: fresh miss, unchanged ASM

Prior: hard.md:297, hard-m7-mainsecond4, hard-m7-d1lane1, and prior solsw39.
Reconstructed the ordinary reader using the real file-entry fields, a loaded
LBA used for both the saved LBA and position conversion, `PS1_A(dest)`, and
array declarations for the position and eight-byte result buffers.

| Form | Lines / score | Built / expected B |
| --- | --- | --- |
| Reconstructed isolated baseline | 28 / 1288 | 232 / 228 |
| Save file size before destination address | 28 / 1288 | 232 / 228 |
| Clear byte status before the independent tick counter | 32 / 1418 | 232 / 228 |

The two fresh probes reorder independent stores/field reads under the
11-01/11-02 rulings. They preserve the initial volatile state store, call
order, and all actual array declarations. The addresses still remain in
saved registers where the original rebuilds them, and the third saved
register remains. No early one-use address, scalar-for-array declaration,
or compiler flag change was introduced. About 2 active minutes.

### `func_800177F8`: fresh miss, unchanged FUNCTIONAL

Prior: hard-m7-mainbig4, hard-m7-swfix8, hard-m7-mainretry3,
hard-m7-retry3a, and hard-m7-solsw8. The already tried const/unsigned,
retry-label, common-exit and stale-pointer forms were not repeated.

Fresh form: a sentinel-controlled `while (*first == clear_word)` loop,
returning zero upon reaching the inclusive last word, advancing the cursor
only otherwise, and returning the named `const s32 clear_word = -1` after
a mismatch. This is 9 differing lines / score 980, 56 / 40 B; isolated
baseline is 3 / 210, 40 / 40 B. The named-constant rule allows the source
form, but it does not match. No loaded-word return, extra read, changed
inclusive bound, or stale cursor was retained. About 1 active minute.

## Complete pool census and exclusions

"Untried" below means measured and history-screened without a fresh conversion
form. A successful ASM comparison is not a promotion. Measurements are the
whole-file NON_MATCHING baseline; scratch figures above are separate.

| Function / unit | Tier | Initial lines / score; built / expected B | Disposition / earlier evidence |
| --- | --- | --- | --- |
| `func_80017820` / main | ASM | ASM MATCH; 12 / 12 | Untried: architectural stack-pointer comparison; hard.md:129, prior solsw39. |
| `func_80017860` / main | ASM | ASM MATCH; 12 / 12 | Untried: trap stub; hard.md:168, prior solsw39. |
| `func_80018534` / main | ASM | ASM 39 / 195; 796 / 796 | Fresh miss above; actual C and approved D1 scratch setting measured. |
| `func_8001CC7C` / main | ASM | ASM 13 / 65; 228 / 228 | Fresh miss above; actual C differs in saved addresses and frame saves. |
| `func_800176A4` / main | FUNCTIONAL | 18 / 930; 80 / 56 | Untried: explicit and aggregate block-copy forms exhausted; hard.md:176, mainretry2/3, prior solsw8/39. Whole-block reads must precede writes for overlaps. |
| `func_800176DC` / main | FUNCTIONAL | 28 / 1150; 116 / 88 | Untried: whole-block load/store shape; hard.md:193 and mainretry3 already tried typed blocks and aggregate snapshots. |
| `func_80017734` / main | FUNCTIONAL | 38 / 4320; 120 / 152 | Untried: original inline eight-word copy and t-register/ra-only frame shape; mainretry2. No ABI or callee change. |
| `func_800177CC` / main | FUNCTIONAL | 2 / 105; 24 / 20 | Untried: postincrement copy remains; direct/goto/recursive forms already logged in swfix16, mainretry3, retry3a. Isolated baseline confirms 2 / 105. |
| `func_800177E0` / main | FUNCTIONAL | 4 / 115; 28 / 24 | Untried: same loop-tail plus constant-register obstacle; mainretry3, mainrule1, retry3a. Isolated baseline confirms 4 / 115. |
| `func_800177F8` / main | FUNCTIONAL | 3 / 210; 40 / 40 | Fresh sentinel-while miss above. |
| `func_8001782C` / main | FUNCTIONAL | 7 / 65; 52 / 52 | Untried: complement/cursor orders exhausted; mainfn1 and mainretry3. Redundant algebraic scheduling form remains refused. Isolated baseline confirms 7 / 65. |
| `func_80017B24` / main | FUNCTIONAL | 27 / 325; 260 / 268 | Untried: frame/buffer/mask register shape; mainrule1 and prior solsw15 already measured the approved sibling-frame and widened-index forms. |
| `Stg_actor_shadow_step` / st10 | FUNCTIONAL | 7 / 285; 640 / 644 | Untried: shadow copy/y update are dependent; stagerule1 F193, solsw2/32 and prior solsw46. Typed shadow, snapshots and copy forms already tried. Isolated baseline confirms 7 / 285. |
| `func_80101F5C` / st10 | FUNCTIONAL | 55 / 4819; 408 / 388 | Untried: 388 B family expressly ruled FUNCTIONAL on 11-03 (solsw34); one masked halfword cannot justify an early subrecord pointer. Direct/copy forms remain unmatched. |
| `func_800D8AE4` / shl_04 | FUNCTIONAL | 37 / 793; 352 / 352 | Untried: sp+0x20..0x37 gap lacks one original same-offset sibling; stageasm54, leftover1 and prior solsw47. The different +0x10..0x2F update slot does not cover it. |
| `func_801042D0` / st0d | FUNCTIONAL | 22 / 548; 364 / 372 | Untried: original outgoing stack stores do not authorize changing the real three-argument Stg_rowtab_create ABI; stagefam3, stageasm56 and prior solsw50. |

Approximate active audit/measurement time for each untried entry: under one
minute, with shared log reads and compilation across the related main loops.
The priority stubs share one minute as noted above. No function reached its
45-minute limit; known exhausted or refused forms were screened out early.

## Family boundaries

`tools/families.py --json` reports three normalized families touching this pool.
No candidate matched, so no family source was ported. Outside-pool copies:

- 644 B, pool st10 `Stg_actor_shadow_step`: st05 `func_8010A9EC`, st06
  `Stg_actor_shadow_step`, st0a `Stg_actor_shadow_step`, st0c `func_80101E90`, st11 `func_801007CC`.
- 388 B, pool st10 `func_80101F5C`: st05 `func_8010B438`, st06
  `func_80108F6C`, st0a `func_801029CC`, st0c `func_801028DC`, st11 `func_80101218`.
- 372 B, pool st0d `func_801042D0`: st0b `func_80111E90`.

No new ruling question. No naming pass is due because no function was promoted.
Existing FUNCTIONAL fixtures and registrations remain untouched.
