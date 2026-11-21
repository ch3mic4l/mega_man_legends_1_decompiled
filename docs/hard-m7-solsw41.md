# m7-solsw41 r1: bounded MATCHING retries

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`, branch `solsw41`.
0 promoted / 5 misses / 12 without a fresh source form. All 17 pool entries were measured.
All production source, guards, fixtures, symbols and compiler settings remain unchanged.
No permuter, farm test or local pc-test was run.

## Measurement method

Entry figures use `tools/diff.py FUNC --nonmatching`, with an explicit
`--unit st1b/text_80109988` for the ambiguous `func_8010A380`.
`game_80037534.c` uses its configured -G32; `game_8003B5B4.c` and overlays use -G0.
Missing expected objects were generated with `make expected`. The sandboxed legacy
compiler supplied no assembly; those failed attempts are not measurements. The
authorized outside-sandbox compiler path produced all figures below.

Fresh probes compile a temporary copy with only the selected NON_MATCHING group
enabled, using the configured compiler pipeline, the current linked ELF and the
original symbol definitions. Other FUNCTIONAL groups remain assembly. Thus the
isolated figures are not directly comparable to whole-unit NON_MATCHING display
counts. Scratch declaration-preparation errors for `func_8003A264` are excluded;
its successful probes use the existing canonical extern declarations after common.h.

## Fresh probes, all rejected

### func_80037CD8

The entry MATCH retains the explicitly refused per-iteration invariant product
and frame padding. A real `IdxRecord *source` uses both count and node fields,
removing `roff` and its per-iteration recomputation. It gives 40 differing lines,
score 1100, 644/648 B. Binding a real candidate record only after the map-index
range test, using its count and node fields, gives the same 40 / 1100 / 644 B.
The old pad was present in these scratch comparisons under the previously logged
sibling-gap ruling; neither candidate matches, and no new gap justification is claimed.

Rulings: ordinary typed records and the multi-field pointer rule; the 11-02
invariant-recomputation refusal remains in force. Prior: hard-m7-mainrule1 r2,
hard-m7-maineighth1, hard-m7-mainfix1, prior hard-m7-solsw15 and hard-m7-solsw2.
About 2 focused minutes.

### Camera_move_start_scene_hold

A two-byte typed scene-control view names the actual state and phase bytes.
It reads and writes both fields, uses word-sized saved values, and removes the
zero-index device and parked mark local. Result: 14 lines / score 575, 80/80 B.
The required separate address formation is still absent. No typed view was retained.

Rulings: honest multi-field subrecord; no early address survives a call.
Prior: hard-m7-devsweep1, hard-m7-mainsecond1, hard-m7-lastasm2,
hard-m7-retry10a, prior hard-m7-solsw15. About 2 focused minutes.

### func_80117B14 (st0b)

Use the canonical `PL_WORK` position fields instead of separate coordinate externs;
the pointer has distinct x/z accesses. Result: 15 / 505, 316/316 B. Writing complete
side-comparison arms with that player view gives 17 / 510, 316/316 B. A typed
`StgPos *` to the actual player position gives 12 / 290, 308/316 B. None improves
the retained body. No signed-difference/lazy-gate or consumed-hit-local retry,
parked constant, dummy read or protected search was repeated.

Rulings: real multi-field views and complete branch arms. Prior:
hard-m7-stageasm44/48/50, hard-m7-stagesingle2, hard-m7-retry7b,
prior hard-m7-solsw4 and hard-m7-solsw18. About 3 focused minutes.

### func_80039E50

Isolated original: 8 / 140, 348/348 B. Fresh independent initialization groupings:

| Form | Lines / score | Bytes |
| --- | ---: | ---: |
| `D_80097D2C = CAMW(0x3C) = 0x200` | 8 / 335 | 348/348 |
| `CAMW(0x3C) = D_80097D2C = 0x200` | 8 / 140 | 348/348 |
| Distance store before time store | 8 / 335 | 348/348 |
| Follow-distance assignment after transition initialization | 8 / 140 | 348/348 |
| Follow-distance assignment after yaw assignment | 18 / 665 | 348/348 |

The load remains ahead of the 0x200 stores. No carry temporary, scheduling barrier
or constant-register device was introduced. Rulings: 11-01 independent stores and
11-02 independent field-read order. Prior: hard-m7-card-t9zy, hard-m7-mainrule1,
hard-m7-mainnear1, hard-m7-mainretry4/5, hard-m7-solsw24. About 3 focused minutes.

### func_8003A264

Starting from the previously documented explicit shorter-arc arithmetic, fresh
independent initialization groupings give:

| Form | Lines / score | Bytes |
| --- | ---: | ---: |
| Time assigned from the distance assignment | 5 / 270 | 336/336 |
| Distance assigned from the time assignment | 5 / 75 | 336/336 |
| Follow-distance assignment after transition initialization | 5 / 75 | 336/336 |
| Follow-distance assignment after yaw assignment | 19 / 670 | 336/336 |

Best equals the earlier isolated best; it is not a new improvement. The source
load still precedes the two 0x200 stores. Rulings: independent stores and field
reads; no carry temp or barrier. Prior: hard-m7-mainretry4/5,
hard-m7-lane4d, hard-m7-solsw24. About 3 focused minutes.

## Entry census and history-screened dispositions

The twelve untried entries received measurement and history screening, not a new
source form. No zero or old near-match overrides a refusal.

| Function | Entry lines / score; built/expected bytes | Disposition |
| --- | --- | --- |
| `func_80037CD8` | MATCH; 648/648 | Miss above; invariant recomputation is refused. |
| `func_80038370` | 2 / 10; 308/308 | Untried: private sp+0x10..0x6F gap has no established single covering sibling; mainsecond1/mainrule1, prior solsw15 and solsw24. |
| `func_80039B80` | 4 / 20; 36/36 | Untried: parked 1 has no original held-register counterpart; devsweep1/mainsecond1 and solsw24's switch, unsigned-test and consumed-local forms. |
| `Camera_move_start_scene_hold` | 6 / 30; 80/80 | Miss above; original zero index is still a device. |
| `func_8010A9EC` | 6 / 280; 640/644 | Untried: the shadow y store overlaps the eight-byte copy, so moving it above the copy is not independent; stagefam3/stagerule1, prior solsw20/22 and solsw30. |
| `func_80117B14` | 7 / 255; 316/316 | Miss above; comparison load order remains. |
| `Stage_choice_setup` | 13 / 710; 764/764 | Untried: exact scalar-byte extern contradicts canonical array storage; retry10a/mainrule1 and prior solsw2 already tried the compatible bounded array declaration. |
| `func_80039E50` | 25 / 505; 348/348 | Miss above; constant/source-load scheduling remains. |
| `func_8003A264` | 28 / 590; 336/336 | Miss above; isolated best remains 5 / 75. |
| `func_8010A380` (st1b) | 44 / 1952; 436/424 | Untried: typed route, narrow heading, reload/shared-tail family forms already tried; stagefam5/retry10b, prior solsw22. |
| `Camera_reverse_transition` | 67 / 5665; 316/316 | Untried: initial loads, vector copies and stores still reorder; ptrorder/mainretry4/5 and solsw24. |
| `Camera_run_queued_command` | 68 / 5615; 256/288 | Untried: switch/copy shape and original jump-table alignment; mainsecond1/mainrule1/swfix24 and solsw24. No compiler or layout workaround authorized. |
| `func_80038648` | 86 / 3778; 628/588 | Untried: scalar alias for an array and negative table base remain refused; mainfix1/farmhits26/mainrule1 and solsw24. |
| `func_80117F30` | 100 / 3053; 1204/1228 | Untried: strip/OT register allocation; stagesingle2/retry7b and prior solsw4/18. Old search results require a copy local or moving SetDrawMove above the RECT writes it reads. |
| `func_80037FB4` | 106 / 6176; 908/880 | Untried: matrix/vector copy and trig/shift allocation; mainuntried3/mainretry4/5 and solsw24 already tried complete copies and per-use shift reloads. |
| `func_8003A918` | 122 / 8694; 808/780 | Untried: normal/scaling allocation; mainuntried2/mainretry4/5 and solsw24 already tried maximum-component and loop forms. |
| `func_80038894` | 209 / 2185; 2628/2616 | Untried: original blend supplies an unwritten fourth vector word; retained C defines it as zero. lane6/maintwentysecond1/mainrule1 and solsw24. |

## Exact families outside the pool

`tools/families.py --json /tmp/solsw41-families.json` finds two families involving
pool entries. There is no second in-pool copy and no successful form to port.

- 424 B, st1b `func_8010A380`: st03 `func_8011137C`, st05 `func_80123878`,
  st06 `func_8011FC94`, st08 `func_8010B0A0`, st0c `func_80109974`,
  st12 `func_80106F28`, st19 `func_8010B64C`.
- 644 B, st05 `func_8010A9EC`: st06 `Stg_actor_shadow_step`, st0a `Stg_actor_shadow_step`,
  st0c `func_80101E90`, st10 `Stg_actor_shadow_step`, st11 `func_801007CC`.

No outside-pool source was edited. Neither D1-approved measure-first main function
named in the general brief is in this pool, so neither setting was measured.
Questions: none. No uncertain form is proposed for MATCHING.
