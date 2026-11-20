# Frame-sibling and carry-temp retries, round 4

All 13 functions (11,204 PS1 bytes) remain FUNCTIONAL. The figures are scratch-object comparisons against the expected functions with original symbol resolution. A figure gives differing lines, score, and built/expected bytes. Each held body compiled.

## Held bodies and remaining blockers

| Function | Held comparison | Blocker |
| --- | --- | --- |
| `st14:func_801059A8` | 71 / 2561 / 828/864 | Same-file `func_80104808` covers the frame gap, and the held body already uses the resulting 0x60 frame. The tighter recipe in [retry33c](hard-m7-retry33c.md) reads an unwritten upper half of a Z argument. The current word-argument callee consumes the low half, but evaluating the unwritten half as part of the argument still rules out that recipe. |
| `main:func_80063C30` | 31 / 823 / 704/704 | The target separately loads the active byte at the symbol and forms the request base. The closest new defined form still forms one address and shares it. The historical matching negative subscript is outside the array. |
| `main:func_80033F04` | 98 / 3498 / 780/696 | The target's nonzero-offset `%gp_rel` matrix and vector member references are emitted as absolute relocations by this toolchain. A frame local does not address the code-size difference. [cgen1b](hard-m7-cgen1b.md) |
| `st1a:func_80121C14` | 52 / 2336 / 704/704 | The motion kind's +0xAC saved coordinate and +0x8C matrix still need a layout established for this record. The existing named +0xAC field in the shared record is a byte, and the shot type's position does not establish this kind's layout. The held conversion still uses overlapping raw views. |
| `main:func_80040818` | 125 / 4169 / 760/724 | The box source and probe points change stack load order and register allocation. [retry33b](hard-m7-retry33b.md) already reached the target 0x38 frame and still missed. The box at +0x78 and the held raw position accesses also need a proved layout for promotion. |
| `st0a:func_80110D60` | 110 / 2340 / 764/764 | The held form compiles with the table declaration outside the guard. No same-file sibling for sp+0x18..0x1F was established here. |
| `st0b:func_80110540` | 110 / 2340 / 764/764 | The table declaration is outside the guard. No same-file sibling for sp+0x18..0x1F was established here. |
| `st17:func_80111780` | 86 / 2153 / 764/764 | The typed table declaration is outside the guard. The held pad cites same-file `func_801144B4`, whose unused sp+0x10..0x27 covers the gap. The loop and packet stores still differ. |
| `st19:func_8010ABC0` | 106 / 2315 / 764/764 | The typed table declaration is outside the guard. The st17 sibling is in another overlay and supplies no basis for a pad here. |
| `st0e:func_8010DF54` | 93 / 2731 / 828/864 | The tighter spark call form uses unwritten argument bits. The st14 frame sibling is in another overlay. |
| `st1a:func_80128F2C` | 92 / 2726 / 828/864 | The historical one-line form changes the declaration to take by-value `SVECTOR`s, which disagrees with the real word-argument callee and would copy unwritten pad bits. The st14 sibling cannot justify a pad here. [cgen1h](hard-m7-cgen1h.md) |
| `main:func_80037FB4` | 106 / 6176 / 908/880 | The historical 8-line scalar-block variant fails its GP-relative link and uses the wrong object declaration. The linked addressing and trig schedule remain open. [mainuntried3](hard-m7-mainuntried3.md) |
| `main:func_8002235C` | 455 / 44119 / 1532/1848 | The historical 1,848-byte object failed to link because it left a reference to `Tile_faces`, a local inline helper with no expected function symbol. The held helper is inlined and the body still differs across the face loop. [solsw94](hard-m7-solsw94.md) |

The old four-ring `cc1` failures named undeclared tables: `D_80116420`, `D_8011B668`, `D_8011C138`, and `D_801180A4`, respectively. At the retry base, all four declarations are visible before the FUNCTIONAL guard. The held scratch compiles reproduce the line differences, so the historical compile failures no longer govern those rows.

## Edited scratch comparisons

| Function | Edit | Lines / score / bytes |
| --- | --- | --- |
| st0a and st0b ring copies | Share the angle load after the branch, carry the packed colour across trig calls, use a word loop counter | 114 / 3775 / 756/764, 141 / 4452 / 748/764, 117 / 5128 / 748/764 for each copy |
| st17 ring | Same three edits, then remove the held pad in a separate probe | 91 / 3453 / 756/764, 127 / 4310 / 748/764, 129 / 5259 / 748/764, 106 / 2315 / 764/764 |
| st19 ring | Same three edits | 111 / 3615 / 756/764, 135 / 4422 / 748/764, 114 / 5113 / 748/764 |
| st14 spark | Explicitly sign-extend Z and clamp the brightness after subtraction | 72 / 2276 / 832/864 |
| st0e spark | Zero-extend Z, then try the subtraction-first clamp separately | 93 / 2731 / 828/864, 94 / 2446 / 832/864 |
| st1a spark | Same two edits | 92 / 2726 / 828/864, 92 / 2436 / 832/864 |
| st1a motion | Assign the limit separately before the shared comparison | 52 / 2336 / 704/704 |
| main request | Read the active byte before forming the request pointer | 10 / 934 / 708/704 |
| main request | Use an unsigned phase in the early-load form, then try a conditional mask assignment separately | 19 / 1376 / 708/704, 31 / 1479 / 700/704 |
| main request | Use an F1 boundary, a volatile load, then both | 13 / 1028 / 708/704, 31 / 823 / 704/704, 13 / 1028 / 708/704 |
| main ledge step | Copy the first probe with `memcpy` and initialise the second from it | 137 / 4265 / 760/724 |
| main camera | Copy the matrix object representation with `memcpy` | 132 / 10191 / 940/880 |

The actor-steering and tile rows were triaged from the held measurements and their toolchain/link evidence. No candidate reached zero differences, so there was no promotion, naming commit, or linked MATCH to record. The FUNCTIONAL bodies and registered fixtures remain in place.

## Main retry pool follow-up

All eight are FUNCTIONAL. Figures give differing lines, score, and built/expected bytes. [Full probe ledger](hard-m7-mainbig1.md)

| Function | Held comparison | Remaining blocker |
| --- | --- | --- |
| `main:func_8004A060` | 343 / 2170 / 3112/3116 | Ramp dispatch registers and height-store scheduling. |
| `main:func_80023EA8` | 183 / 5231 / 1992/1988 | 0x70 target frame versus 0x60 held. The identical sibling does not establish a spare slot. A pad would leave the unset GTE halves and chained head-1 handling open. |
| `main:func_80020BB4` | 116 / 1992 / 1708/1700 | Tile and scratchpad scheduling with a larger held frame. |
| `main:func_8002626C` | 21 / 565 / 1352/1344 | Initial GTE word loads read the high halves before the historical tighter form writes them. |
| `main:Moji_cmd_B8_answer_list_build` | 64 / 2483 / 928/928 | Saved-register assignment and branch constants. The slot union offsets are outside this body. |
| `main:func_80051BE4` | 139 / 12654 / 704/804 | The F1 probes leave the case 4–7 store and reload order unresolved. |
| `main:func_8003A918` | 122 / 8694 / 808/780 | Stack layout and register allocation across normal rescaling and the color call. |
| `main:StgFx_spray` | 24 / 146 / 764/764 | Argument-save order in the prologue, with relocation and label differences in the scratch diff. |

## m7-censusnear3 r1 retry ledger

The pool and sizes come from lane1's `functriage4.tsv`. The retry figures and remaining code-generation gaps are in [the census near-row log](hard-m7-censusnear3.md).

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `main:func_8001782C` | 52 | FUNCTIONAL | [Register assignment](hard-m7-censusnear3.md) |
| `st1a:func_80122FA0` | 436 | FUNCTIONAL | [Fade family](hard-m7-censusnear3.md) |
| `main:func_80015DB4` | 308 | excluded | `src/main/game_800155A4.c`, lane4 `28cc1cc1a` |
| `main:func_800137D4` | 188 | excluded | `src/main/game.c`, decomp `9fb77d837` and lane4 `28cc1cc1a` |
| `st13:Stg_actor_reaction_begin` | 180 | FUNCTIONAL | [Reaction timer and tint](hard-m7-censusnear3.md) |
| `support:func_801D8490` | 148 | excluded | `src/ovl/support/text.c`, lane4 `a32318fd0` |
| `main:func_80031D5C` | 112 | excluded | `src/main/game_80031618.c`, decomp `4f5b3de8b` |
| `st17:func_8010B68C` | 280 | FUNCTIONAL | [Cursor effect group](hard-m7-censusnear3.md) |
| `st1a:func_80122DEC` | 436 | FUNCTIONAL | [Fade family](hard-m7-censusnear3.md) |
| `st02:func_80100524` | 360 | excluded | `src/ovl/st02/text.c`, lane6 `f77317a18` and lane1 (`farmhits`) `b3a4eb23f` |
| `main:func_8005382C` | 476 | excluded | `src/main/game_800485E4.c`, decomp `2e15f6b59` and lane6 `3e6fb9dbc` |
| `st00:func_8011085C` | 836 | FUNCTIONAL | [Player backup and restore](hard-m7-censusnear3.md) |
| `st05:func_801188C0` | 784 | FUNCTIONAL | [Motion and bounce](hard-m7-censusnear3.md) |
| `shl_06:func_800D8854` | 536 | FUNCTIONAL | [Spread scheduling](hard-m7-censusnear3.md) |
| `main:func_80049C54` | 1036 | excluded | `src/main/game_800485E4.c`, decomp `2e15f6b59` and lane6 `3e6fb9dbc` |

The seven exclusions satisfy the brief's `branch-changed` test. Each cited branch differs from master on the row's source path and has a non-merge commit on that path in `master..<branch>`. The checked-out lane1 ref is `farmhits`.

## m7-partstore1 r1

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st00:func_8010F674` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st05:func_80121D68` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st05:func_801220E8` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st06:func_8011D4AC` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D12). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st06:func_8011D82C` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st09:func_80112E7C` | 628 | excluded | branch-changed: farmhits `c070e1a72` in `src/ovl/st09/text_80111650.c`. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st09:func_80116104` | 220 | FAKEMATCH | Kind 0x13 hit countdown and bearing (D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st09:func_801161E0` | 268 | FAKEMATCH | Kind 0x13 ground flags (D7); typed member address retained. linked MATCH. Direct form: 11 differing lines (score 453), 260/268 B. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0a:func_80111C3C` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0a:func_80111FBC` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0b:func_80110B5C` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0b:func_80110EDC` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0d:func_80109944` | 244 | MATCHING | Kind 0x55 selector; renamed `St0d_animation_preview_init`. linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0e:func_80106380` | 220 | FAKEMATCH | Kind 0x13 hit countdown and bearing (D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st13:func_80102600` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st14:Stg_actor_variant_init` | 408 | FAKEMATCH | Kind 0x37 colour/latch and damage store (D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st14:func_8010FDB0` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st14:func_80110130` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st17:func_80106B70` | 804 | FUNCTIONAL | Question 5: overlapping byte and scene-state word at +0x07. historical cast-store MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st19:func_801039B8` | 388 | excluded | branch-changed: farmhits `44af96fec` in `src/ovl/st19/text.c`. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st1d:Stg_actor_variant_init` | 408 | FAKEMATCH | Kind 0x37 colour/latch and damage store (D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |

## m7-exclretry2 r1

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st05:func_8010BBFC` | 272 | MATCHING | Linked MATCH as `St05_init_offset_actor`. [Typed motion and fixture](hard-m7-exclretry2.md#record-extent-and-fixture-paths) |
| `st05:func_8011ADB4` | 492 | FUNCTIONAL | [Question 5](hard-m7-exclretry2.md#question-5), mixed widths at +0x444. |
| `st05:func_8011CE1C` | 368 | FUNCTIONAL | [Question 5](hard-m7-exclretry2.md#question-5), child coordinate store and readback schedule. |
| `st05:func_8011DE74` | 352 | FAKEMATCH | Linked MATCH with real kind-9 fields and F1. [Typed tail and fixture](hard-m7-exclretry2.md#record-extent-and-fixture-paths) |
| `st13:func_8010EFD4` | 828 | excluded | branch-changed, lane6 `29ede1717` in `src/ovl/st13/text_80104F90.c`. [Census source](hard-m7-fakematch3.md#L30) |
| `st09:func_80112E7C` | 628 | excluded | branch-changed, farmhits `c070e1a72` in `src/ovl/st09/text_80111650.c`. [Census source](hard-m7-matchsweep1.md#L32) |
| `st19:func_801039B8` | 388 | excluded | branch-changed, farmhits `44af96fec` in `src/ovl/st19/text.c`. [Census source](hard-m7-union1.md#L46) |
| `st00:func_80112F70` | 160 | excluded | branch-changed, lane3 `81d4e18dc` in `src/ovl/st00/text_80111718.c`. [Census source](hard-m7-frc4.md#L9) |
| `st00:func_801164A8` | 432 | excluded | branch-changed, lane3 `81d4e18dc` in `src/ovl/st00/text_80111718.c`. [Census source](hard-m7-fakematch6.md#L16) |

## m7-codegen6 r1

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `main:func_800329D4` | 1996 | FUNCTIONAL | 474 stock, 476 with the per-frame resolution trial |
| `st00:func_80112568` | 372 | FUNCTIONAL | 45 differing lines with both extents checked, a scalar count and signed vector fields |
| `st05:func_8011D1E0` | 928 | FUNCTIONAL | 73 differing lines with the named state-byte pair |
| `st05:func_80125880` | 980 | FUNCTIONAL | 59 differing lines with bounded dispatch, a hit-status word copy and the phase-byte address |
| `st0a:func_80110AC4` | 668 | FUNCTIONAL | 132 differing lines with signed vector fields and a local `u16` row counter |
| `st0b:func_801102A4` | 668 | FUNCTIONAL | 132 differing lines with the same ring form |
| `st0b:func_80115BCC` | 660 | FUNCTIONAL | 118 differing lines with halfword extraction from the coordinate words |
| `st0d:func_80108040` | 1064 | FUNCTIONAL | 200 differing lines with a defined fourth camera word |
| `st0d:func_8010B29C` | 620 | FUNCTIONAL | 129 differing lines with an initialized vector |
| `st0d:func_8010B6E8` | 660 | FUNCTIONAL | 80 differing lines with an initialized vector |

[Census starting rows, linked comparisons and farm results](hard-m7-codegen6.md). Counts in the evidence column are linked differing lines.
