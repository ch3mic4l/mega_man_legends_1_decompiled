# m7-stageasmfam1: four st05/st06/st08 families (lane3)

Range base: `c04ab21d4`. Figures are `tools/diff.py --nonmatching` on the base tree after `make expected` (differing lines, built/expected size,
score). ASM means no committed C to measure. Rulings: the 2026-11-01/11-02 matching-form rulings in `docs/lane-rules.md`.

## Step 0: census

| Family | Members and base figures | Earlier rounds (best line, forms, permuter) | Named blocker | Does an 11-01/11-02 ruling allow it? |
|---|---|---|---|---|
| 396 B | st05 `func_80121314` FUNCTIONAL 23 lines, 388/396 B (score 910); st06 `func_8011CA58` FUNCTIONAL 66 lines, 300/396 B (score 5548); st08 `func_80109FBC` ASM | families3:41 (if/else-if chain on `dir`, 20 lines, 392/396 B, permuter 12 min best 395 only with a `do {} while (0)` and an `s8` sign copy: devices); stagefam2 (typed `StgSubCCCell`, 27→23 lines) | the target keeps `sin << 13` in one register and loads `f24` before `f1C` in the `dir == 0` arm; 8 B short | Possibly: "unobservable reordering of field reads" (11-02) covers the `f24`/`f1C` load order if the C order can follow the asm. |
| 456 B | st05 `func_8012114C` FUNCTIONAL 23 lines, 452/456 B (score 460); st06 `func_8011C890` ASM; st08 `func_80109DF4` ASM | families9:45 (16-line draft, two 20-min farm runs: 455 and 130 via device temps); sweep95 (st06 copy 26 lines, 10-min farm best 380); stagefam2 (widening/parity variants 26–42 lines) | register choice of `x`/`z` and of the `dir` reload; position of `z - 0x41` in the f18 arm; 4 B short (tail) | Yes for the forms tried here: a single return value (`ret`), typed sub-record pointer with many field uses (10-26/11-02), no new device needed. |
| 572 B | st05 `func_8012A16C` FUNCTIONAL 41 lines, 572/572 B (score 635); st06 `func_8011A59C` ASM; st08 `func_8010F6C4` ASM | families12:29 (34-line draft, register naming and two load orders; `m`/`ca` as `s16`); families9, stageasm3; three earlier farm searches | register allocation (`ax`, `ca`, `cb`, `m`, `sub`) and two `mflo`/`lh` load orders | Partly: 11-02 "unobservable field reorder" for the `lh 0x10`/`lh 0x44` order; the register allocation has no ruling. |
| 720 B | st05 `func_801214A0` FUNCTIONAL 59 lines, 716/720 B (score 2175); st06 `func_8011CBE4` ASM; st08 `func_8010A148` ASM | families9:42 (119 lines, 700/720 B, 30-min farm 2295); sweep100:52; stagefam2 excluded it (frame dead end) | an unused 32-byte frame; the parameter copied to `a2` and the record read through it | No: 11-01 allows a frame gap only through a sibling-shared slot, and this function has no sibling to share it with. |

Order of work (smallest gap first): 456 B (23), 396 B (23, but 8 B short), 572 B (41), 720 B (59).

## New attempts (stageasmfam1-r1, lane3)

Figures are `tools/diff.py --nonmatching` (differing lines, built/expected size, score) unless noted.

- **456 B (st05 `func_8012114C`), improved FUNCTIONAL, committed (b85e7a1d8).** 23 → 12 lines, 456/456 B, score 460 → 120 (one guarded
  block `if (x == tbl[0] && z == tbl[1]) { ...; ret = 1; }` instead of two early returns; the f18 arm adds the parity term to the stored
  `z - 0x40`). The functest `st05_func_8012114C` passes. Remaining: the `sub->dir` reload lands in `a0` (target `v1`), and `z - 0x41` is
  formed after the parity term (the target forms it in `v1` right after the last use of `dir`). Hand forms with no gain: `sub->f18 - 1 + p`,
  `sub->f18 + (p - 1)`, `+= p - 1` (all 460 B), `z - 0x41 + p` and `p + (z - 0x41)` (21 lines), `p + z - 0x41` (12 lines, score 255).
  Farm permuter (30 min, 8 cores, job zs30s800, 67,055 iterations) from this body: best permuter score 80 (base 95), only with a new
  temporary for the f16-arm parity term; the score-90 outputs reuse the dead `x` or `sum` for it. All rejected as devices (throwaway
  temporary); none reaches a MATCH. st06 `func_8011C890` and st08 `func_80109DF4` stay ASM.
- **396 B (st05 `func_80121314`), no MATCH.** Best body G: 20 lines, 392/396 B, score 665 (committed: 23 lines, 388/396 B, score 910).
  It needs a `do {} while (0)`-style device to go further, so the committed body stays. Blocker: the target reloads `f1C`/`f24` in every
  `dir` arm, while gcc's CSE forwards the field it stored last; no honest form (if/else-if chain, switch, typed cell, field-read reorder
  allowed by 11-02) brings the reload back. More than 8 lines off, so no permuter run. st06/st08 stay as they are.
- **572 B (st05 `func_8012A16C`), improved FUNCTIONAL, committed (8bbe35d02).** 41 → 25 lines, 572/572 B, score 635 → 355; the functest
  `st05_func_8012A16C` passes. Remaining: register choice (`sub` t3 for target t1; axis temp and `ca` t1/t2 for target t2/t3), an extra
  `move v0,a3` after `mflo a3` (the target goes straight to `sll v0,a3,0x10`), and the order of `lh 0x44(t0)`/`lh 0x10(t4)`. Tried with no
  gain: `(s16)` casts on `t`, `cb` before `ca`, `m` as `s32`, `e` and `sub` set late, declaration order, local types (`s32`/`s16`/`u16` mixes),
  the compare reversed (allowed by 11-02), dropping the redundant casts. More than 8 lines off, so no permuter run. st06 `func_8011A59C` and st08
  `func_8010F6C4` stay ASM (no MATCH to port).
- **720 B (st05 `func_801214A0`), not attempted.** The 32-byte frame (`addiu sp,sp,-0x20`, no call, no register saved, no slot used) is unused, and the 11-01
  ruling allows a frame gap only through a sibling-shared slot; the function has none. Needs a new ruling before any work. st06/st08 stay ASM.

## lastasm1 r1 (decomp lane, 2026-11-02)

Figures as above (`tools/diff.py --nonmatching`, differing lines, built/expected size, score). No MATCH in either family, so the
committed st05 FUNCTIONAL bodies stay and st06/st08 stay as they are. No permuter run: the 396 B draft is more than 8 lines off, and the
456 B body is the one zs30s800 already searched.

- **396 B (st05 `func_80121314`), committed 23 lines, 388/396 B, score 910.** The target loads the `dir` byte (`lbu 0xd8`) between the two
  stores and reloads `f1C`/`f24` with `lw` in every arm (order `f24, f1C` in arms 0 and 2, `f1C, f24` in arms 1 and default). Ours hoists the
  byte load above both stores, and CSE forwards the stored values. New forms, none better:
  every read through the cell (`sub->tbl`, `sub->idx`, `sub->f12`, `sub->dir` in the chain): 23 lines, 910 (unchanged);
  the two stores through a `s32 *fix` local (`fix[0]`, `fix[2]`, also the call argument): 31 lines, 400/396 B, 1446 (`fix` held in s4, still forwarded);
  the two stores through `((StgMove *)arg0)->fix.x` / `.z` with the arms on `f1C`/`f24` (different address expressions): 23 lines, 910;
  `sinv` shifted after the stores: 34 lines, 975; one reused temporary for both stored values and `sinv`: 34 lines, 975 (and a device);
  `switch (sub->dir)` on the all-cell body: 38 lines, 412/396 B, 2095.
  The forwarding is the blocker: every store/load spelling of the same address gets CSE'd, so the reload needs a block boundary the C
  does not show.
- **456 B (st05 `func_8012114C`), committed 12 lines, 456/456 B, score 120.** Blocker unchanged: the `sub->dir` reload lands in `a0` (target
  `v1`), so `z - 0x41` cannot move up into `v1` right after `srl`. New forms, none better:
  arms swapped (`if (!(sub->dir & 1))`): 19 lines, 660; `bit` as `s32`: 49 lines, 452 B, 1270; `bit` as `u32`: 38 lines, 464 B, 2190; `dir` as
  `s32`: 31 lines, 452 B, 1025; f18 arm as `sub->f18 + p - 1`: 19 lines, 460 B, 765; both arms as `field - 1 + p`: 20 lines, 460 B, 690;
  parity terms commuted (`((dir >> 1) & 1) + bit + 1`): 12 lines, 120 (unchanged); four local-declaration orders: 12 lines/120 twice, 21 lines/305
  twice; `sum = 0x200 - sum` then one `f12` store: 30 lines, 1525.
