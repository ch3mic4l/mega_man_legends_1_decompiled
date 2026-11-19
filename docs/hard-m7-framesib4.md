# m7-censusnear3 r1 retry ledger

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
