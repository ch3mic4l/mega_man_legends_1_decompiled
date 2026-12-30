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
| `main:func_80015DB4` | 308 | excluded | `src/main/game_states.c`, lane4 `28cc1cc1a` |
| `main:func_800137D4` | 188 | excluded | `src/main/game.c`, decomp `9fb77d837` and lane4 `28cc1cc1a` |
| `st13:Stg_actor_reaction_begin` | 180 | FUNCTIONAL | [Reaction timer and tint](hard-m7-censusnear3.md) |
| `support:Support_draw_frame` | 148 | excluded | `src/ovl/support/support_screen.c`, lane4 `a32318fd0` |
| `main:func_80031D5C` | 112 | excluded | `src/main/pool_bearing.c`, decomp `4f5b3de8b` |
| `st17:func_8010B68C` | 280 | FUNCTIONAL | [Cursor effect group](hard-m7-censusnear3.md) |
| `st1a:func_80122DEC` | 436 | FUNCTIONAL | [Fade family](hard-m7-censusnear3.md) |
| `st02:func_80100524` | 360 | excluded | `src/ovl/st02/opening_flight_scene.c`, lane6 `f77317a18` and lane1 (`farmhits`) `b3a4eb23f` |
| `main:func_8005382C` | 476 | excluded | `src/main/collide_moji_hud.c`, decomp `2e15f6b59` and lane6 `3e6fb9dbc` |
| `st00:func_8011085C` | 836 | FUNCTIONAL | [Player backup and restore](hard-m7-censusnear3.md) |
| `st05:func_801188C0` | 784 | FUNCTIONAL | [Motion and bounce](hard-m7-censusnear3.md) |
| `shl_06:func_800D8854` | 536 | FUNCTIONAL | [Spread scheduling](hard-m7-censusnear3.md) |
| `main:func_80049C54` | 1036 | excluded | `src/main/collide_moji_hud.c`, decomp `2e15f6b59` and lane6 `3e6fb9dbc` |

The seven exclusions satisfy the brief's `branch-changed` test. Each cited branch differs from master on the row's source path and has a non-merge commit on that path in `master..<branch>`. The checked-out lane1 ref is `farmhits`.

## m7-ubfree1 r1 retry ledger

The pool is the brief's nine census rows of ruled UB classes; the figures and the exact reasons are in [the ubfree1 log](hard-m7-ubfree1.md).

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st13:St13_dispatch_player_area_trigger` | 96 | FAKEMATCH | [D12 state-byte arms](hard-m7-ubfree1.md) |
| `logo:func_80011DA8` | 480 | FUNCTIONAL | [Independent byte stores](hard-m7-ubfree1.md) |
| `main:func_80063BC8` | 104 | FUNCTIONAL | [Active byte needs absolute_externs](hard-m7-ubfree1.md) |
| `main:func_80031F84` | 308 | FUNCTIONAL | [No caller width](hard-m7-ubfree1.md) |
| `st1d:func_80111C1C` | 304 | FUNCTIONAL | [Typed reads reschedule stores](hard-m7-ubfree1.md) |
| `main:func_800221E0` | 380 | FUNCTIONAL | [Pad store](hard-m7-ubfree1.md) |
| `main:func_8002466C` | 1344 | FUNCTIONAL | [Unwritten pad, allocation](hard-m7-ubfree1.md) |
| `main:func_80026B04` | 1988 | FUNCTIONAL | triage measured: the UB form is 198 lines, not the blocker ([log](hard-m7-ubfree1.md)) |
| `main:func_80038894` | 2616 | FUNCTIONAL | triage measured: the UB form is 165 lines, not the blocker ([log](hard-m7-ubfree1.md)) |

## Named-store retries

m7-ubalt1-r1 retained all 26 rows as FUNCTIONAL. See the [linked trials and layout reasons](hard-m7-ubalt1.md).

| Function | PS1 bytes | Census trail | Retry |
| --- | ---: | --- | --- |
| `st0e:func_80100BAC` | 252 | `hard-m7-retry23c.md:10` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st14:func_8010E0B0` | 252 | `hard-m7-retry28b.md:35` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st1a:func_80110090` | 356 | `hard-m7-retry26b.md:6` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st09:Stg_actor_variant_init` | 408 | `hard-m7-union1.md:65` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st0e:Stg_actor_variant_init` | 408 | `hard-m7-union1.md:66` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st13:Stg_actor_variant_init` | 408 | `hard-m7-union1.md:67` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st1a:func_8010FDE0` | 504 | `hard-m7-union1.md:68` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st17:func_80108668` | 508 | `hard-m7-ptrpass3.md:26` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st1d:func_80107AF0` | 968 | `hard-m7-typefields2.md:61` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st05:Stg_init_animation_block` | 152 | `hard-m7-scalez2e.md:27` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st00:St00_matrix_actor_setup` | 248 | `hard-m7-union1.md:73` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st09:func_8010DB84` | 248 | `hard-m7-solsw128.md:63` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st13:func_8010103C` | 248 | `hard-m7-retry28b.md:81` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st14:func_8010BCD8` | 248 | `hard-m7-solsw128.md:57` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st1a:func_8010DDAC` | 248 | `hard-m7-retry28b.md:40` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st09:func_80105870` | 356 | `hard-m7-union1.md:78` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st1d:func_8010B988` | 356 | `hard-m7-typefields2.md:65` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st00:Stg_entry_setup` | 524 | `hard-m7-heldmatch1.md:17` | [Layout triage](hard-m7-ubalt1.md#layout-triage) |
| `shl_05:Shl05_initialize_shot` | 616 | `hard-m7-union1.md:72` | [Layout triage](hard-m7-ubalt1.md#layout-triage) |
| `st19:func_8010556C` | 684 | `hard-m7-remb3.md:80` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st0b:Stg_init_lake_multipart_actor` | 772 | `hard-m7-union1.md:79` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st09:func_80107334` | 968 | `hard-m7-typefields2.md:11` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st1d:func_80113238` | 1080 | `hard-m7-union1.md:84` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st00:func_80106B10` | 1080 | `hard-m7-fakematch3.md:21` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st09:func_8010A13C` | 1080 | `hard-m7-fakematch3.md:22` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |
| `st1a:func_8010CBD4` | 1080 | `hard-m7-fakematch3.md:23` | [Linked trial](hard-m7-ubalt1.md#linked-trials) |

## m7-censusready1 r1 — functriage4 retry dispositions

The merge baseline is `1afb92d2f65d5adee0b1dbb2dd68aebef9f04ce9` on `farmhits`. The task started at `c851e4fd368cf7bf5555de8fb29a8c8818336d47`, two census documentation commits later. The retry covers the six ready rows and nine nearest rows assigned from [functriage4](hard-m7-functriage4.md). Target sizes come from the census. See [the retry measurements](hard-m7-censusready1.md) for every FUNCTIONAL row.

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st09:func_801131FC` | 660 | FAKEMATCH | Normal linked MATCH, edited D12 under the F2 ruling. The kind-6 spawn uses the 0x10C-byte pool and the two position tracks and draw position fit in 0x98 bytes. The wrapper dispatches through `D_8011E2A8[3]`. The initializer clears the frame and the wrapper wraps at six. The two 12-halfword banks use indices 0 through 11. Using both complete banks matches without an explicit frame pad. The first trial with only the pad removed was off by eight instructions. The fixture covers both banks through frame 5. Starting row [matchsweep1](hard-m7-matchsweep1.md#refused-forms-stay-functional). |
| `main:func_8001DA8C` | 580 | branch-changed | `swfix:caf37b04d` changes `src/main/cd_loader.c` relative to master. |
| `st19:St19_fire_muzzle` | 540 | FAKEMATCH | Normal linked MATCH, edited D12 under the F2 ruling. The kind-0x41 dispatch identifies the 0x3C0 actor slot. The selected point is 4 or 7, and the side and shot arrays each have two entries. The branch checks side before the array reads and the intervening calls preserve it. The moving piece uses the actual first 0x2C bytes of the 0x10C allocation. The effect uses the 0x48-byte effect record and preserves the original low-RAM origin when allocation fails. The starting row is [cgen2b](hard-m7-cgen2b.md) at line 14. |
| `st01:Stg_entry_setup` | 340 | branch-changed | Normal linked MATCH in the withdrawn F354 trials. Lane6 acquired `f77317a18` during this retry and the test merge then conflicted in this file. `b3a4eb23f` withdrew both entry setups. The effective area is always 0. The first three tables have one entry each. The area selector at `D_80100EF8[0]` is zero and the block and record extents are 54 words at `D_80100E20` and 30 words at `D_80100DA8`. The existing rectangle access uses the first eight-byte record. The starting rows are [retry37a](hard-m7-retry37a.md) and [retry34d](hard-m7-retry34d.md). |
| `st02:Stg_entry_setup` | 340 | branch-changed | Normal linked MATCH in the withdrawn F354 trials. Lane6 acquired `f77317a18` during this retry and the test merge then conflicted in this file. `b3a4eb23f` withdrew both entry setups. Areas 0 through 3 select one of four entries in each indexed table. Block selectors 0, 16, 32 and 48 use an eight-byte stride in a 512-byte bank. Four 40-byte records occupy the 160-byte table. The existing rectangle access uses four eight-byte records. The starting rows are [retry37a](hard-m7-retry37a.md) and [retry34d](hard-m7-retry34d.md). |
| `st1a:func_80111E44` | 252 | MATCHING | Normal linked MATCH. A named adjacent-byte store clears f74 through f77. Kind 0x5A selects the motion layout within the 0x3C0 actor slot. The view ends at 0x44, with fixed coordinates at 0x1C and 0x34. This function reads no tables. The starting row is [remb3](hard-m7-remb3.md) at line 75. |
| `main:func_8003EEC0` | 712 | FUNCTIONAL | The target-gate form and farm search are recorded in the measurements. |
| `st1a:func_80117B0C` | 76 | FUNCTIONAL | One linked line, score 5. The phase load still uses the saved register. |
| `st1a:func_801066A0` | 668 | FUNCTIONAL | Two linked lines, score 20. The remaining instructions materialize two constants in a different order. |
| `st19:func_80106238` | 616 | FUNCTIONAL | Two linked lines, score 400, with and without the flat 44-byte declaration. Twelve address-resolved lines, score 450. The sized direction table trial increased the difference. |
| `st09:func_80114A18` | 836 | FUNCTIONAL | Three linked lines, score 65. The position-address schedule survives the typed player-field trial. |
| `main:func_800177F8` | 40 | branch-changed | `swfix:caf37b04d` changes `src/main/cd_loader.c` relative to master. |
| `st0b:func_801048FC` | 2,076 | FUNCTIONAL | Four linked lines, score 30. The named adjacent-byte store and sized handler banks tied the baseline. |
| `main:Save_image_seal` | 1,828 | FUNCTIONAL | Four linked lines, score 120. The save checksum still uses a raw word view of the sector ring. |
| `st0a:func_8010DD20` | 1,092 | FUNCTIONAL | The baseline is four linked lines, score 420. A full-width unused argument matches in the normal link while retaining incompatible coordinate views. The named source fields give 12 linked lines, score 1,155. |

The trial fixture restricted st01 and st02 to their real area ranges. The fixture change was withdrawn with the overlapping entry setups.

## m7-censusnear4 r1

The merge baseline is `d59f3bf3d2fdf9610f943e50772b57edba22f1e3` on `farmhits`. The 24 rows below are the assigned `near` rows from [functriage4](hard-m7-functriage4.md). See the [retry measurements and farm evidence](hard-m7-censusnear4.md).

| Function | Target bytes | Census lines | Starting row | Disposition | Evidence |
|---|---:|---:|---|---|---|
| `main:func_8001AEF0` | 1024 | 13 | [hard-m7-retry35b:8](hard-m7-retry35b.md#m7-retry35b-r1) | branch-changed | `decomp:b17d31d9a` changes `src/main/cd_loader.c` relative to master. |
| `main:func_800176A4` | 56 | 18 | [hard-m7-retry31a:16](hard-m7-retry31a.md#m7-retry31a-r1-the-codegen-near-misses-after-retry30a-lane4) | branch-changed | `decomp:b17d31d9a` changes `src/main/cd_loader.c` relative to master. |
| `st1c:func_80102E3C` | 276 | 19 | [hard-m7-union1:83](hard-m7-union1.md#s1-and-s2-declared-type-union-linked) | MATCHING | Normal linked MATCH with named stores in a kind-2 motion record. |
| `main:func_800267AC` | 416 | 20 | [hard-m7-retry34f:13](hard-m7-retry34f.md#measured-tries) | FUNCTIONAL | See the retry measurements. |
| `main:func_80048EA4` | 872 | 20 | [hard-m7-retry33b:36](hard-m7-retry33b.md#m7-retry33b-r1-retry33as-list-the-rows-it-left-farmhits) | branch-changed | `decomp:2e15f6b59`, `lane6:3e6fb9dbc` changes `src/main/collide_moji_hud.c` relative to master. |
| `main:func_80017B24` | 268 | 21 | [hard-m7-retry34d:16](hard-m7-retry34d.md#measured-tries) | branch-changed | `decomp:b17d31d9a` changes `src/main/cd_loader.c` relative to master. |
| `main:func_8005B5D8` | 644 | 21 | [hard-m7-retry35b:18](hard-m7-retry35b.md#m7-retry35b-r1) | branch-changed | `decomp:2e15f6b59`, `lane6:3e6fb9dbc` changes `src/main/collide_moji_hud.c` relative to master. |
| `st13:func_80103B44` | 220 | 21 | [hard-m7-retry28b:41](hard-m7-retry28b.md#misses-each-keeps-its-functional-form-and-functest) | branch-changed | `swfix:b98afa50f` changes `src/ovl/st13/stage_entry_and_ruins_foes.c` relative to master. |
| `st1a:func_80116874` | 316 | 21 | [hard-m7-retry33a:47](hard-m7-retry33a.md#rows-left-functional-without-a-try-the-triage) | FAKEMATCH | Normal linked MATCH with one D7 address held across the call, a kind-0x11 motion record and a seven-entry handler table. |
| `st0d:func_801042D0` | 372 | 22 | [hard-m7-cgen1c:15](hard-m7-cgen1c.md#m7-cgen1c-lane3-r1-codegen-census-retries-with-the-farm-permuter) | FUNCTIONAL | See the retry measurements. |
| `st1a:func_80121ED4` | 300 | 22 | [hard-m7-solsw28:25](hard-m7-solsw28.md#fresh-retry-measurements) | FUNCTIONAL | See the retry measurements. |
| `main:func_8001CC7C` | 228 | 23 | [hard-m7-cgenpat1:14](hard-m7-cgenpat1.md#1-clusters) | branch-changed | `decomp:b17d31d9a` changes `src/main/cd_loader.c` relative to master. |
| `main:func_8004B414` | 440 | 23 | [hard-m7-retry34f:17](hard-m7-retry34f.md#measured-tries) | branch-changed | `decomp:2e15f6b59`, `lane6:3e6fb9dbc` changes `src/main/collide_moji_hud.c` relative to master. |
| `st0b:func_80105DF4` | 748 | 23 | [hard-m7-typefields2:51](hard-m7-typefields2.md#other-screened-rows) | FUNCTIONAL | See the retry measurements. |
| `st17:func_80111AB8` | 668 | 23 | [hard-m7-retry8b:37](hard-m7-retry8b.md#retried-still-functional) | FUNCTIONAL | See the retry measurements. |
| `main:func_8005B85C` | 304 | 24 | [hard-m7-retry34d:51](hard-m7-retry34d.md#review-follow-up) | branch-changed | `decomp:2e15f6b59`, `lane6:3e6fb9dbc` changes `src/main/collide_moji_hud.c` relative to master. |
| `main:func_80060618` | 1256 | 24 | [hard-m7-cgenpat1:84](hard-m7-cgenpat1.md#3-the-pattern-a-block-boundary-that-cc1-removes-after-scheduling) | FUNCTIONAL | See the retry measurements. |
| `st09:Stg_actor_init` | 300 | 24 | [hard-m7-retry28b:49](hard-m7-retry28b.md#misses-each-keeps-its-functional-form-and-functest) | FUNCTIONAL | One shared proof and search for st09 and st1a. |
| `st1a:Stg_actor_init` | 300 | 24 | [hard-m7-union1:82](hard-m7-union1.md#s1-and-s2-declared-type-union-linked) | FUNCTIONAL | One shared proof and search for st09 and st1a. |
| `st0b:func_801058E4` | 1252 | 25 | [hard-m7-typefields2:51](hard-m7-typefields2.md#other-screened-rows) | FUNCTIONAL | See the retry measurements. |
| `st17:func_80115C24` | 1096 | 25 | [hard-m7-retry8b:23](hard-m7-retry8b.md#closer-functional) | FUNCTIONAL | See the retry measurements. |
| `st00:func_8011917C` | 540 | 26 | [hard-m7-typefields2:12](hard-m7-typefields2.md#candidate-and-result-table) | FUNCTIONAL | See the retry measurements. |
| `st1d:func_8010D27C` | 424 | 27 | [hard-m7-union1:71](hard-m7-union1.md#s1-and-s2-declared-type-union-linked) | FUNCTIONAL | See the retry measurements. |
| `main:func_800176DC` | 88 | 28 | [hard-m7-cgenpat1:13](hard-m7-cgenpat1.md#1-clusters) | branch-changed | `decomp:b17d31d9a` changes `src/main/cd_loader.c` relative to master. |

## m7-exclretry3 r1 branch exclusions

All 29 pool functions (12,236 expected PS1 bytes) are FUNCTIONAL on `8485d6afaf36f6d2f537aa0907b975a8f5da6bfa`. Each is excluded as branch-changed, so there are no new codegen measurements or promotions.

Master comparison revision: `beced4fbc6245aac3583e048010d1e50db30b6a5`. For every file below, at least one listed branch differs from that master revision and has a non-merge commit on the path in its range since master. The table lists the newest qualifying commit for each branch and the starting row from functriage4.

Branch tips checked: `decomp:5d973f6687518a2f29df586534426e3ba2ef457b`, `lane3:ba0d4ce3f9d81e514a97d2972dcfccba07664d77`, `lane4:edb51835b708c61cf33dbcda518d8ad2635b53ab`, `lane6:e263bc5faa90ddbc9d5fd52fc762b6e78c3c38eb`, `swfix:206ab2025ee776a3c141381e444b274c0be0ce51`.

| Function | Target bytes | File | Census source | Branch and qualifying commit |
| --- | ---: | --- | --- | --- |
| `main:func_800137D4` | 188 | `src/main/game.c` | [`hard-m7-cgenpat1.md:12`](hard-m7-cgenpat1.md#1-clusters) | `lane4:27b761310ec5` |
| `main:func_800176A4` | 56 | `src/main/cd_loader.c` | [`hard-m7-retry31a.md:16`](hard-m7-retry31a.md#m7-retry31a-r1-the-codegen-near-misses-after-retry30a-lane4) | `decomp:b17d31d9ae3e` |
| `main:func_800176DC` | 88 | `src/main/cd_loader.c` | [`hard-m7-cgenpat1.md:13`](hard-m7-cgenpat1.md#1-clusters) | `decomp:b17d31d9ae3e` |
| `main:func_800177E0` | 24 | `src/main/cd_loader.c` | [`hard-m7-cgenpat1.md:18`](hard-m7-cgenpat1.md#1-clusters) | `decomp:b17d31d9ae3e` |
| `main:func_800177F8` | 40 | `src/main/cd_loader.c` | [`hard-m7-cgenpat1.md:15`](hard-m7-cgenpat1.md#1-clusters) | `decomp:b17d31d9ae3e` |
| `main:func_80017B24` | 268 | `src/main/cd_loader.c` | [`hard-m7-retry34d.md:16`](hard-m7-retry34d.md#measured-tries) | `decomp:b17d31d9ae3e` |
| `main:func_8001AEF0` | 1,024 | `src/main/cd_loader.c` | [`hard-m7-retry35b.md:8`](hard-m7-retry35b.md#m7-retry35b-r1) | `decomp:b17d31d9ae3e` |
| `main:func_8001CC7C` | 228 | `src/main/cd_loader.c` | [`hard-m7-cgenpat1.md:14`](hard-m7-cgenpat1.md#1-clusters) | `decomp:b17d31d9ae3e` |
| `main:func_80048EA4` | 872 | `src/main/collide_moji_hud.c` | [`hard-m7-retry33b.md:36`](hard-m7-retry33b.md#m7-retry33b-r1-retry33as-list-the-rows-it-left-farmhits) | `lane6:3e6fb9dbc34e` |
| `main:func_80049C54` | 1,036 | `src/main/collide_moji_hud.c` | [`hard-m7-cgenpat1.md:83`](hard-m7-cgenpat1.md#3-the-pattern-a-block-boundary-that-cc1-removes-after-scheduling) | `lane6:3e6fb9dbc34e` |
| `main:func_8004B414` | 440 | `src/main/collide_moji_hud.c` | [`hard-m7-retry34f.md:17`](hard-m7-retry34f.md#measured-tries) | `lane6:3e6fb9dbc34e` |
| `main:func_8005382C` | 476 | `src/main/collide_moji_hud.c` | [`hard-m7-cgenpat1.md:108`](hard-m7-cgenpat1.md#3-the-pattern-a-block-boundary-that-cc1-removes-after-scheduling) | `lane6:3e6fb9dbc34e` |
| `main:func_8005B5D8` | 644 | `src/main/collide_moji_hud.c` | [`hard-m7-retry35b.md:18`](hard-m7-retry35b.md#m7-retry35b-r1) | `lane6:3e6fb9dbc34e` |
| `main:func_8005B85C` | 304 | `src/main/collide_moji_hud.c` | [`hard-m7-retry34d.md:51`](hard-m7-retry34d.md#review-follow-up) | `lane6:3e6fb9dbc34e` |
| `st00:func_8010F9F4` | 660 | `src/ovl/st00/scene_actors.c` | [`hard-m7-fakematch3.md:16`](hard-m7-fakematch3.md#m7-fakematch3-the-unwritten-pad-ruling-and-the-matching-siblings-that-hold-forms-refused-since-swfix-2026-11-16) | `swfix:35b9c7583b77` |
| `st05:func_8010B438` | 388 | `src/ovl/st05/hoppers_and_offset_actors.c` | [`hard-m7-retry16e.md:34`](hard-m7-retry16e.md#screened-no-new-covered-form) | `swfix:116c91e6f64d` |
| `st05:func_8011B534` | 956 | `src/ovl/st05/stage_objects.c` | [`hard-m7-cgenpat1.md:107`](hard-m7-cgenpat1.md#3-the-pattern-a-block-boundary-that-cc1-removes-after-scheduling) | `swfix:a0ae9795a322` |
| `st05:func_8012114C` | 456 | `src/ovl/st05/stage_objects.c` | [`hard-m7-retry43o.md:17`](hard-m7-retry43o.md#measured-forms) | `swfix:a0ae9795a322` |
| `st05:func_8012A16C` | 572 | `src/ovl/st05/stage_objects.c` | [`hard-m7-retry43o.md:19`](hard-m7-retry43o.md#measured-forms) | `swfix:a0ae9795a322` |
| `st06:func_8011A59C` | 572 | `src/ovl/st06/flyers_and_routes.c` | [`hard-m7-retry43o.md:20`](hard-m7-retry43o.md#measured-forms) | `swfix:b98afa50f68d` |
| `st06:func_8011EEBC` | 760 | `src/ovl/st06/flyers_and_routes.c` | [`hard-m7-retry43o.md:24`](hard-m7-retry43o.md#measured-forms) | `swfix:b98afa50f68d` |
| `st0a:St0a_step_homing_object_fall` | 264 | `src/ovl/st0a/shots_and_particles.c` | [`hard-m7-retry16d.md:18`](hard-m7-retry16d.md#groups-closed-by-a-ruling-no-form-tried) | `swfix:b98afa50f68d` |
| `st0b:func_8010B118` | 368 | `src/ovl/st0b/effects_and_shots.c` | [`hard-m7-fakematch2.md:42`](hard-m7-fakematch2.md#m7-fakematch2-the-42-other-functional-functions-that-match-as-written-swfix-2026-11-16) | `swfix:b98afa50f68d` |
| `st0b:func_8011602C` | 264 | `src/ovl/st0b/effects_and_shots.c` | [`hard-m7-typefields2.md:58`](hard-m7-typefields2.md#other-screened-rows) | `swfix:b98afa50f68d` |
| `st0d:func_8010BB48` | 264 | `src/ovl/st0d/near_actors_and_awards.c` | [`hard-m7-matchsweep1.md:32`](hard-m7-matchsweep1.md#full-linked-check-of-the-measured-bodies-m7-matchsweep1fix-r1) | `swfix:aefa668798ec` |
| `st13:func_80103B44` | 220 | `src/ovl/st13/stage_entry_and_ruins_foes.c` | [`hard-m7-retry28b.md:41`](hard-m7-retry28b.md#misses-each-keeps-its-functional-form-and-functest) | `swfix:b98afa50f68d` |
| `st13:func_80103C20` | 268 | `src/ovl/st13/stage_entry_and_ruins_foes.c` | [`hard-m7-retry28b.md:41`](hard-m7-retry28b.md#misses-each-keeps-its-functional-form-and-functest) | `swfix:b98afa50f68d` |
| `st14:func_8010A02C` | 268 | `src/ovl/st14/interactive_and_patrol_actors.c` | [`hard-m7-matchsweep1.md:32`](hard-m7-matchsweep1.md#full-linked-check-of-the-measured-bodies-m7-matchsweep1fix-r1) | `swfix:6325ec133f67` |
| `st1d:Stg_chase_player_timed_b` | 268 | `src/ovl/st1d/patrol_actors.c` | [`hard-m7-fakematch3.md:20`](hard-m7-fakematch3.md#m7-fakematch3-the-unwritten-pad-ruling-and-the-matching-siblings-that-hold-forms-refused-since-swfix-2026-11-16) | `swfix:6325ec133f67` |

## m7-partstore1 r1

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st00:func_8010F674` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st05:func_80121D68` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st05:func_801220E8` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st06:func_8011D4AC` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D12). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st06:func_8011D82C` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st09:func_80112E7C` | 628 | excluded | branch-changed: farmhits `c070e1a72` in `src/ovl/st09/slam_and_throwables.c`. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st09:Stg_start_hit_knockback` | 220 | FAKEMATCH | Kind 0x13 hit countdown and bearing (D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st09:func_801161E0` | 268 | FAKEMATCH | Kind 0x13 ground flags (D7); typed member address retained. linked MATCH. Direct form: 11 differing lines (score 453), 260/268 B. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0a:func_80111C3C` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0a:func_80111FBC` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0b:func_80110B5C` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0b:func_80110EDC` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0d:func_80109944` | 244 | MATCHING | Kind 0x55 selector; renamed `St0d_animation_preview_init`. linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st0e:Stg_start_hit_knockback` | 220 | FAKEMATCH | Kind 0x13 hit countdown and bearing (D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st13:func_80102600` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st14:Stg_actor_variant_init` | 408 | FAKEMATCH | Kind 0x37 colour/latch and damage store (D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st14:func_8010FDB0` | 628 | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st14:func_80110130` | 660 | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st17:func_80106B70` | 804 | FUNCTIONAL | Question 5: overlapping byte and scene-state word at +0x07. historical cast-store MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st19:func_801039B8` | 388 | excluded | branch-changed: farmhits `44af96fec` in `src/ovl/st19/near_actors_and_gun_foes.c`. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |
| `st1d:Stg_actor_variant_init` | 408 | FAKEMATCH | Kind 0x37 colour/latch and damage store (D7). linked MATCH. [Partstore retry](hard-m7-partstore1.md#retry-dispositions) |

## m7-codegen4 r1

The 20 retry rows below remain FUNCTIONAL. The detailed log gives the held and new
comparisons for each function.

| Function | Retry evidence |
| --- | --- |
| `st09:func_801179AC` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `st1a:func_80124158` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `st1d:func_801109A4` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_80027BE0` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_8003AD14` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_8001E550` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_80047354` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_8002D50C` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_800477A0` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `st19:func_8010FCD4` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_80016E90` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_80061E0C` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `st1a:func_801226E4` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_80061C50` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `st0b:func_80117F30` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_800238B4` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_8002E7A8` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `main:func_8006430C` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `st05:func_80113E6C` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |
| `st1d:func_80100920` | [Measured retry](hard-m7-codegen4.md#codegen-retries-round-4) |

## m7-exclretry2 r1

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st05:func_8010BBFC` | 272 | MATCHING | Linked MATCH as `St05_init_offset_actor`. [Typed motion and fixture](hard-m7-exclretry2.md#record-extent-and-fixture-paths) |
| `st05:func_8011ADB4` | 492 | FUNCTIONAL | [Question 5](hard-m7-exclretry2.md#question-5), mixed widths at +0x444. |
| `st05:func_8011CE1C` | 368 | FUNCTIONAL | [Question 5](hard-m7-exclretry2.md#question-5), child coordinate store and readback schedule. |
| `st05:func_8011DE74` | 352 | FAKEMATCH | Linked MATCH with real kind-9 fields and F1. [Typed tail and fixture](hard-m7-exclretry2.md#record-extent-and-fixture-paths) |
| `st13:func_8010EFD4` | 828 | excluded | branch-changed, lane6 `29ede1717` in `src/ovl/st13/objects_and_actors.c`. [Census source](hard-m7-fakematch3.md#the-family-members-retry28as-15-functional-ones) |
| `st09:func_80112E7C` | 628 | excluded | branch-changed, farmhits `c070e1a72` in `src/ovl/st09/slam_and_throwables.c`. [Census source](hard-m7-matchsweep1.md#full-linked-check-of-the-measured-bodies-m7-matchsweep1fix-r1) |
| `st19:func_801039B8` | 388 | excluded | branch-changed, farmhits `44af96fec` in `src/ovl/st19/near_actors_and_gun_foes.c`. [Census source](hard-m7-union1.md#excluded-rows-13-open-on-a-lane-branch) |
| `st00:func_80112F70` | 160 | excluded | branch-changed, lane3 `81d4e18dc` in `src/ovl/st00/ruin_objects.c`. [Census source](hard-m7-frc4.md#m7-frc4-frame-sibling-study-rows-honest-frame-forms-swfix) |
| `st00:func_801164A8` | 432 | excluded | branch-changed, lane3 `81d4e18dc` in `src/ovl/st00/ruin_objects.c`. [Census source](hard-m7-fakematch6.md#m7-fakematch6-the-remaining-style-only-fakematch-rows-swfix-2026-11-17) |

## Structural census follow-up

The full measurements and placement decisions are in [m7-structural1](hard-m7-structural1.md).

| Disposition | Census entries |
| --- | --- |
| MATCHING | `main:Debug_mem_view_draw` (formerly `func_80012A5C`), `st06:func_80113DE4`, `st06:func_801141EC` |
| FUNCTIONAL | `main:func_800175D8`, `main:func_800175FC`, `main:func_80017618`, `main:func_80017668`, `main:func_8001FE38`, `main:func_8002DE5C`, `main:func_8002DEEC`, `main:func_80033F04`, `main:func_80037440` |
| FUNCTIONAL | `st00:func_80105DEC`, `st03:St03_step_idle`, `st03:func_8010D400`, `st09:func_80109C94`, `st0e:func_8010E2D4` |
| FUNCTIONAL | `st13:func_8010D928`, `st13:func_8010D9F8`, `st14:func_80105D28`, `st14:func_8010D984`, `st14:func_8010D9F8`, `st1a:func_80128F2C`, `st1a:func_801292AC` |

## m7-codegen3 (the codegen retry rows)

The 16 rows of the m7-codegen3 r1 retry pool are logged in `docs/hard/hard-m7-codegen3.md`, with each row's figure and reason.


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
| `st0d:Stg_draw_slot_pair_spiral` | 620 | FUNCTIONAL | 129 differing lines with an initialized vector |
| `st0d:func_8010B6E8` | 660 | FUNCTIONAL | 80 differing lines with an initialized vector |

[Census starting rows, linked comparisons and farm results](hard-m7-codegen6.md). Counts in the evidence column are linked differing lines.

## m7-promo1 r1

The pool and the figures are in [the promo1 log](hard-m7-promo1.md) (BASE `8b9c66cc33`, census `functriage.py --measure`).

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st1a:Stg_cutscene_player_track_step` | 668 | FAKEMATCH | F1 edited body, diff.py MATCH (was 2 lines) |
| `st09:St09_init_ground_offset_actor` | 356 | FUNCTIONAL | 6 lines; split-column index (R3) |
| `shl_06:Shl06_initialize_spread_shots` | 536 | FUNCTIONAL | 12 lines; six order trials no better |
| `main:Memory_range_zero` | 20 | FUNCTIONAL | 2 lines; goto loops 2 / 300 |
| `st17:St17_init_random_drift_motion` | 668 | FUNCTIONAL | 24 lines; hand casts first |
| `main:Actor_action_aim_target` | 712 | FUNCTIONAL | 6 lines; raw record casts first |
| `main:Start_reset_player_if_changed` | 172 | FUNCTIONAL | 9 lines; D16 one lhu over one array |
| `logo:Logo_fade_setup` | 480 | FUNCTIONAL | word over four bytes: ruling question |
| `main:Pool_take_classC0_object` | 120 | MATCHING | +0x10 clear through ObjSlotHdr (record member), diff.py MATCH (was 3 lines) |
| `main:Pool_take_classE0_object` | 120 | MATCHING | same form, diff.py MATCH (was 3 lines) |
| `main:Memory_clear_mask_bits` | 52 | FUNCTIONAL | 7 lines; register choice, 12 forms no better |
| `main:Table_lookup_entry` | 444 | FUNCTIONAL | MATCH as written; refused trap store (11-09) |
| `main:Boot_start_title_task` | 64 | FUNCTIONAL | 9 lines; gp addressing (D1 gate) |
| `main:func_80031D5C` | 112 | FUNCTIONAL | 8 lines; register choice (farm best 30) |
| `main:func_80031F84` | 308 | FUNCTIONAL | 5 lines; refused narrow parameter |

MATCH as written, refused form unchanged (FUNCTIONAL, screened): `main:Table_copy_row8`, `main:Stage_idx_break_cell_step`, `main:Player_step_request`, `shl_05:Shl05_initialize_shot`, `shl_09:Shl09_update_attachment_matrix`, `shl_09:Shl09_spawn_forward_effect`, `shl_0a:Shl_update_ballistic_shell`, `st00:Stg_breakable_tip_over`, `st06:St06_cutscene_stage_step`, `st0e:Stg_row_spawn_walk`, `st14:Stg_row_spawn_walk`, `st0e:Stg_title_controller_init`, `st0e:Stg_init_entry_object`, `st14:Stg_init_entry_object`, `st1a:Stg_transition_step`, `st00:Stg_slot_hit_reaction`, `st00:St00_place_at_actor_point`, `st1a:St1a_actor_init_with_owner`.

Skipped by the brief: `st00:Stg_scaling_object_init` (decomp m7-neonmatch1).

Excluded, `branch-changed` (80 rows, 39,604 B): `st00:Stg_entry_setup`, `st02:St02_step_tumbling_arc_fx`, `st05:Stg_run_turn_countdown`, `st05:St05_init_landing_actor`, `st05:St05_set_message_value_by_count`, `st05:St05_step_message_35`, `st06:Stg_path_mover_step`, `st06:Stg_linked_slot_create`, `st09:Stg_init_actor_with_children`, `st0b:St0b_step_cued_jitter`, `st13:Stg_init_entry_object`, `st13:Stg_row_spawn_walk`, `st19:St19_init_part_record`, `st19:Stg_select_script_pair`, `st1d:St1d_init_actor_and_child`, `st1d:Stg_init_actor_with_children`, `st03:St03_step_idle`, `st05:St05_step_ground_wave`, `st09:Stg_slot_hit_reaction`, `st1d:Stg_init_object_with_children`, `st02:Stg_init_sequence_actor_cd`, `st14:Stg_title_controller_init`, `st08:Stg_update_bouncing_actor`, `st09:Stg_jump_toward_player_step`, `st09:Stg_enemy_hit_step`, `st0a:Stg_woods_boss_step_circle`, `st13:Stg_enemy_hit_step`, `st14:St14_step_walk_and_turn`, `st1a:Stg_enemy_hit_step`, `st05:Stg_spawn_player_orbit_shot`, `st13:Stg_ground_obj_run`, `st1a:Stg_init_actor_record`, `st1d:Stg_init_actor_record`, `st06:Stg_route_check_entry`, `st06:St06_step_damage_and_death_fx`, `st08:Stg_route_check_entry`, `st0a:Stg_launch_from_third_point`, `st0b:Stg_update_multi_part_actor`, `st11:Stg_launch_from_third_point`, `main:Stage_effect_pickup_test`, `st0b:Stg_lake_trigger_row_reached`, `st0c:Stg_launch_from_third_point`, `st10:Stg_launch_from_third_point`, `st19:St19_init_eight_point_actor`, `st1a:Stg_colour_fade_step`, `st1a:Stg_colour_fade_step_alt`, `st17:St17_cursor_effect_start`, `st02:Stg_scene_phase_step`, `st05:Stg_route_check_entry`, `st1a:St1a_step_table_object`, `st05:St05_step_tossed_bounce`, `st14:func_8010D9F8`, `st19:St19_choose_direction`, `st1a:St1a_init_carrier_attachment`, `st00:Stg_jump_toward_player_step`, `st13:func_8010D9F8`, `st03:Stg_face_near_obj_step`, `st0a:Stg_track_player_pitch`, `st0c:Stg_track_player_pitch`, `st10:Stg_track_player_pitch`, `st05:Stg_landing_sequence_step`, `st13:Stg_chase_player_timed`, `st1a:St1a_step_spinning_fade`, `st05:Stg_track_place_record`, `st08:Stg_track_place_record`, `st0b:St0b_step_turret_sweep_fire`, `main:StgFx_spray`, `st03:Stg_route_turn_advance`, `st0c:Stg_route_turn_advance`, `st12:Stg_route_turn_advance`, `st14:Stg_actor_init`, `st09:Stg_actor_init`, `st0b:Stg_aim_state_start`, `st19:Stg_route_turn_advance`, `st1a:Stg_actor_init`, `st09:Stg_tile_trigger_wait`, `st05:St05_step_dash_to_point_face_player`, `st0b:Stg_waypoint_component_step`, `st14:St14_spawn_crossing_fx`, `st05:Stg_init_support_choice_actor`.

Not reached in the time box (41 rows, 20,308 B; census lines in brackets): `main:Memory_range_is_clear` (3), `st17:Stg_select_script_pair` (3), `main:Stack_restore_scratchpad` (4), `main:Stack_restore_high` (4), `main:Memory_range_clear` (4), `shl_0d:Shl_append_beam_segments` (4), `main:Stack_switch_scratchpad` (6), `main:Model_draw_jointed_unflagged` (6), `main:Moji_sub_0A_frame_flash` (7), `st07:Stg_entry_setup` (9), `main:Map_draw_queued_tiles` (11), `main:Moji_cmd_call_selected` (11), `main:Model_draw_jointed_pools_unflagged` (12), `main:Map_wall_resolve_diagonal` (14), `main:Model_split_quad` (15), `main:Model_split_quad_copy` (17), `main:Player_start_hit_effect` (17), `main:func_8004AC8C` (17), `st1a:Stg_player_in_box` (17), `main:Memory_copy_blocks16` (18), `st1d:Subcity_request_area_reentry` (19), `main:Stack_switch_high` (20), `main:func_8001B33C` (20), `main:Thread_init_slots` (22), `main:Map_walk_models_mode01` (22), `main:Map_walk_models_mode23` (22), `main:Map_edge_move_nearer` (22), `st0d:Stg_aim_state_start` (22), `main:func_8005382C` (23), `main:Fade_draw_overlay` (24), `main:Tile_draw_by_depth` (24), `main:func_8004B414` (24), `main:Moji_frame_step` (24), `st1b:Stg_route_turn_advance` (24), `st17:Stg_spawn_linked_records` (25), `st1d:Stg_spawn_pass_nodes` (25), `st00:Stg_tile_trigger_wait` (26), `st00:St00_palette_anim_step` (26), `main:Moji_draw_window_background` (27), `main:func_800176DC` (28), `main:Start_down_menu_step` (28).

## m7-stgfamsw4 r1

The pool (the census's FUNCTIONAL rows of 29-60 lines) and the figures are in [the stgfamsw4 log](hard-m7-stgfamsw4.md) (BASE `13a54335f4`, census `functriage.py --measure`).

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `main:Moji_sub_03_frame_place` | 304 | MATCHING | the permsweep1 output-10 body, diff.py MATCH (was 46 lines) |
| `main:Actor_aim_turn_step` | 192 | FUNCTIONAL | 27 lines; honest forms 27+, the 1-line forms store `held` |
| `main:Actor_draw_all` | 500 | FUNCTIONAL | 2 lines; memmap literal for a game variable (refused 11-04) |
| `main:Cd_read_buffer_start` | 228 | FUNCTIONAL | 23 lines; address rebuilt per call: scalar extern for an array only (refused) |
| `st1a:St1a_choose_next_state` | 480 | FUNCTIONAL | 24 lines; bank address scheduling and a t1/t2 swap, 12 forms no better |
| `main:Moji_cmd_E4_answer_swap` | 636 | FUNCTIONAL | 22 lines; early `w44` load, volatile 35 |
| `main:Sound_init` | 436 | FUNCTIONAL | 5 lines with the parked-const device (was 25); farm permuter `w1u7pipk` (1,500 s) best 130, no better |
| `main:Cd_flush_marked_image_pages` | 152 | FUNCTIONAL | 38 lines; hand-written asm (literal addresses, inlined copy, `$ra` at 0($sp)) |
| `main:Cd_supervise` | 336 | FUNCTIONAL | 19 lines; scalar extern + compiler flag only (refused) |
| `st02:Stg_scene_step_start` | 792 | FUNCTIONAL | 42 lines; permsweep1 best 320 (a parked 0xFF) |
| `main:Hud_draw_sprite_coloured` | 292 | FUNCTIONAL | 41 lines; D16 word stores, no allowed macro |
| `st1a:St1a_draw_packet_row` | 252 | FUNCTIONAL | 31 lines with u/v locals (was 44); `packet[5]` built in the loop |
| `st1d:St1d_step_countdown_point_fx` | 340 | FUNCTIONAL | 44 lines; raw record offsets need typing first |
| `st02:Stg_step_sequences_ab` | 360 | FUNCTIONAL | 40 lines; best device form 20 (swfix14), not a match |
| `st02:Stg_step_sequences_cd` | 360 | FUNCTIONAL | same code as `_ab` (census error) |
| `main:func_8005D6E8` | 216 | FUNCTIONAL | 48 lines; word view of the row through `Hud_work` |
| `main:Sound_mixer_step` | 1,024 | FUNCTIONAL | 13 lines (was 19); mode/seq pointer strength reduction |
| `main:Map_probe_trigger_part` | 696 | FUNCTIONAL | 49 lines; the permuter's match is the refused `do { } while (0)` |
| `st1d:Stg_interactive_object_state` | 1,080 | FUNCTIONAL | 41 lines; MATCH only with the split `n * 10 / 10` (cancelling arithmetic, no class) plus carry-temp: promoted in `4ec62933c4`, back to FUNCTIONAL in `fcd54784e2` (m7-stgfamsw4fix r1) |
| `st1a:Stg_intro_effect_step` | 876 | MATCHING | `s16 effectPos`, the pose stored position first (`5ca72ec722`); was 46 lines |
| `main:Mesh_draw_gouraud_quads` | 484 | FUNCTIONAL | 19 lines (was 31); three 0x54-stride cursors need stride arithmetic (refused) |
| `main:Start_pair_digits_draw` | 236 | FUNCTIONAL | 42 lines (was 53) with the `Start_strip_digits_draw` goto body (not committed: a goto loop the target does not have); `catPrimLen` in the loop 66 (constants hoisted, the target keeps them in the loop) |
| `main:Actor_test_pool_room` | 244 | FUNCTIONAL | 43 lines; R3 (refused 2026-11-19) |
| `main:func_8002C8CC` | 324 | FUNCTIONAL | 47 lines; register allocation, four earlier attempts; not retried |
| `main:Nearobj_collide_pairs` | 416 | FUNCTIONAL | 51 lines; reads the caller's frame residue (UB) |
| `main:Stage_idx_apply_choices` | 1,068 | FUNCTIONAL | 60 lines; R3 halfword read over two byte globals (refused) |
| `main:Mesh_draw_gouraud_tris` | 436 | FUNCTIONAL | 38 lines (was 49); the quads' stride-cursor cause |
| `main:Start_strip_digits_draw` | 240 | FUNCTIONAL | 42 lines with a goto loop (was 60; not committed); the target's loop hoists the division magic only |
| `main:Actor_pools_update_distances` | 552 | FUNCTIONAL | 58 lines; frame 0x10 against 8 (frc4); not retried |
| `st1a:Stg_place_owner_orbit_sprite` | 536 | FUNCTIONAL | 60 lines; frame 0x28 against 0x20, table reads (ovlretry2); not retried |

Excluded, `branch-changed` (23 rows, 13,804 B; the branches in brackets: `st06:Stg_route_turn_advance` (lane4), `st19:St19_step_point_fx_then_flag` (lane3), `main:Stage_pickup_spray` (decomp), `st0e:St0e_step_hit_swing_decay` (lane3,lane4), `st11:Stg_track_player_pitch` (lane4), `st00:Stg_step_sprite_sequences` (lane3), `st00:Stg_step_sprite_sequences_alt` (lane3), `st03:St03_step_area_2_scene_select` (lane4,lane6), `st00:Stg_step_sequences_ab` (lane3), `st08:Stg_route_turn_advance` (lane3,lane4), `st00:Stg_interactive_object_state` (lane3), `st09:Stg_interactive_object_state` (lane4,lane6), `st1a:Stg_interactive_object_state` (lane4), `main:Pool_flush_pending_frees` (lane4), `main:StgFx_step_effect` (decomp), `st05:Stg_route_turn_advance` (lane3,lane4,lane6), `st1a:Stg_init_scaled_motion` (lane4), `st1d:St1d_step_burst_then_fade` (lane4), `st05:St05_test_gate_crossed` (lane3,lane4,lane6), `st1a:Stg_step_scaled_motion` (lane4), `st05:Stg_route_update_speed` (lane3,lane4,lane6), `st06:Stg_route_update_speed` (lane4), `st08:Stg_route_update_speed` (lane3,lane4)).

Resumed (2026-11-25 05:04), `branch-changed` at that test: `main:Map_trigger_lookup`, `main:Moji_cmd_CE_name_entry`, `main:Moji_build_window_prims`, `main:Map_edge_move`, `main:Map_ground_height` (decomp, `src/main/collide_moji_hud.c`), `st06:St06_step_intro` (lane3).

All the pool's rows not `branch-changed` were examined (the last four in the resumed pass's last half hour).

## m7-promo2 r1

The pool and the figures are in [the promo2 log](hard-m7-promo2.md) (BASE `edc6cf08b9`; census `functriage.py --measure`, then
`--inplace` over the 47 rows no branch changes).

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st09:Stg_init_actor_with_children` | 968 | FUNCTIONAL | not edited: table-word copy (refused 11-10) |
| `st0b:St0b_step_cued_jitter` | 200 | FUNCTIONAL | not edited: alias-class cast (Small Q4) |
| `st1d:St1d_init_actor_and_child` | 512 | MATCHING | plain C through St1dFx3E0 fields and a field copy for f0E, diff.py MATCH |
| `st09:Stg_slot_hit_reaction` | 576 | FUNCTIONAL | not edited: 1 line; pointer to a local (D7) |
| `main:Memory_range_is_clear` | 40 | FUNCTIONAL | not edited: 3 lines; farm hits refused (mainretry7) |
| `st17:Stg_select_script_pair` | 100 | FUNCTIONAL | not edited: carry temp (D15) and byte-offset table reads |
| `st0a:Stg_woods_boss_step_circle` | 1092 | FUNCTIONAL | not edited: 4 lines; unprototyped argument (R3) |
| `st1a:Stg_enemy_hit_step` | 384 | FAKEMATCH | ps1-split (new PS1_GET_HALF_BYTE_BYTE_WORD) + D7, diff.py MATCH (was 4 lines) |
| `st1a:Stg_init_actor_record` | 356 | FUNCTIONAL | MATCH in place; the +0x1D8 pointer before the call (D7 R2 question) and the +0x348 view |
| `st0a:Stg_launch_from_third_point` | 260 | FUNCTIONAL | not edited: 6 lines; farm rrz67tm8 nothing better |
| `st0b:Stg_update_multi_part_actor` | 2076 | FUNCTIONAL | 4 lines in place (score 30), not edited; farm smyjt63d no hit |
| `main:func_8005382C` | 476 | FUNCTIONAL | 11 lines in place (one s2/s3 swap); a parked 0x40000 local 25 lines; permsweep1 best 30 |
| `main:Moji_sub_0A_frame_flash` | 644 | FUNCTIONAL | not edited: 3 lines; OT order, permsweep1 best 235 |
| `main:Stage_effect_pickup_test` | 296 | skipped | `branch-changed` after the census: decomp `1feb0301eb` in `stage_fx.c` |
| `st17:St17_cursor_effect_start` | 280 | FUNCTIONAL | not edited: 9 lines; unset callee argument |
| `main:Map_draw_queued_tiles` | 380 | FUNCTIONAL | 2 lines; PS1_RESIDUE pad 22, memmap address 32 |
| `st1a:St1a_step_table_object` | 504 | MATCHING | pair, quad and scale-z macros, diff.py MATCH (was 11 scratch lines) |
| `main:Map_wall_resolve_diagonal` | 724 | FUNCTIONAL | not edited: 4 lines; farm hit only with D2 |
| `st1d:Subcity_request_area_reentry` | 304 | FUNCTIONAL | typed row 24 lines, u16 index 45 lines; the MATCH needs byte-offset reads |
| `main:StgFx_spray` | 764 | skipped | `branch-changed` after the census: decomp `1feb0301eb` in `stage_fx.c` |
| `st1d:Stg_spawn_pass_nodes` | 1248 | FUNCTIONAL | 5 lines (1 real) with STG_SET_HALF_PAIR_WORD; two i = 1 forms 6 and 8; farm permuter `vyy9eszb` best 290, no hit |

Skipped by the brief: `st00:Stg_scaling_object_init`.

Excluded, `branch-changed` at the census (67 rows, 30,036 B; the branches in brackets, farmhits = lane1): `st00:Stg_entry_setup` (lane3), `st02:St02_step_tumbling_arc_fx` (farmhits), `st05:Stg_run_turn_countdown` (lane3+lane6+farmhits), `st05:St05_init_landing_actor` (lane3+lane6+farmhits), `st05:St05_set_message_value_by_count` (lane3+lane6+farmhits), `st05:St05_step_message_35` (lane3+lane6+farmhits), `st06:Stg_path_mover_step` (lane3), `st06:Stg_linked_slot_create` (lane6), `st13:Stg_init_entry_object` (swfix), `st13:Stg_row_spawn_walk` (swfix), `st19:St19_init_part_record` (lane3), `st19:Stg_select_script_pair` (swfix), `st1d:Stg_init_actor_with_children` (swfix), `st03:St03_step_idle` (lane6), `st05:St05_step_ground_wave` (lane3+lane6+farmhits), `st1d:Stg_init_object_with_children` (swfix), `st02:Stg_init_sequence_actor_cd` (farmhits), `st14:Stg_title_controller_init` (decomp+lane3), `st08:Stg_update_bouncing_actor` (decomp+lane3), `st09:Stg_jump_toward_player_step` (decomp), `st09:Stg_enemy_hit_step` (swfix), `st13:Stg_enemy_hit_step` (swfix), `st14:St14_step_walk_and_turn` (decomp+lane3), `st05:Stg_spawn_player_orbit_shot` (lane3+lane6+farmhits), `st13:Stg_ground_obj_run` (swfix), `st1d:Stg_init_actor_record` (swfix), `st06:Stg_route_check_entry` (lane6), `st06:St06_step_damage_and_death_fx` (lane6), `st08:Stg_route_check_entry` (decomp+lane3+lane6), `st11:Stg_launch_from_third_point` (decomp), `st0b:Stg_lake_trigger_row_reached` (lane6+farmhits), `st0c:Stg_launch_from_third_point` (decomp+lane6), `st10:Stg_launch_from_third_point` (decomp), `st19:St19_init_eight_point_actor` (lane3), `st1a:Stg_colour_fade_step` (decomp), `st1a:Stg_colour_fade_step_alt` (decomp), `st07:Stg_entry_setup` (swfix), `st02:Stg_scene_phase_step` (farmhits), `st05:Stg_route_check_entry` (lane3+lane6+farmhits), `main:Model_draw_jointed_pools_unflagged` (decomp), `st05:St05_step_tossed_bounce` (lane3+lane6+farmhits), `st14:func_8010D9F8` (decomp+lane3), `st19:St19_choose_direction` (lane3), `st1a:St1a_init_carrier_attachment` (decomp), `st00:Stg_jump_toward_player_step` (lane3), `st13:func_8010D9F8` (swfix), `st03:Stg_face_near_obj_step` (lane6), `st0c:Stg_track_player_pitch` (decomp+lane6), `st10:Stg_track_player_pitch` (decomp), `st05:Stg_landing_sequence_step` (lane3+lane6+farmhits), `st13:Stg_chase_player_timed` (swfix), `st1a:St1a_step_spinning_fade` (decomp), `st05:Stg_track_place_record` (lane3+lane6+farmhits), `st08:Stg_track_place_record` (decomp+lane3+lane6), `st1b:Stg_route_turn_advance` (lane6), `st03:Stg_route_turn_advance` (decomp+lane6), `st0c:Stg_route_turn_advance` (decomp+lane6), `st12:Stg_route_turn_advance` (decomp+lane6), `st14:Stg_actor_init` (lane3+swfix), `st09:Stg_actor_init` (swfix), `st0b:Stg_aim_state_start` (lane6+farmhits), `st19:Stg_route_turn_advance` (lane6), `st00:Stg_tile_trigger_wait` (lane3), `st00:St00_palette_anim_step` (lane3), `st05:St05_step_dash_to_point_face_player` (lane3+lane6+farmhits), `st14:St14_spawn_crossing_fx` (decomp+lane3), `st05:Stg_init_support_choice_actor` (lane3+lane6+farmhits)

Not reached in the time box (26 rows; in-place lines in brackets): `main:Moji_cmd_call_selected` (10), `main:Model_split_quad` (15), `main:Model_split_quad_copy` (17), `main:Player_start_hit_effect` (17), `main:func_8004AC8C` (17), `st1a:Stg_player_in_box` (17), `st0a:Stg_track_player_pitch` (17), `main:Memory_copy_blocks16` (18), `main:func_8001B33C` (20), `main:Thread_init_slots` (19), `main:Map_walk_models_mode01` (20), `main:Map_walk_models_mode23` (error), `main:Map_edge_move_nearer` (11), `st0d:Stg_aim_state_start` (22), `st0b:St0b_step_turret_sweep_fire` (23), `main:Fade_draw_overlay` (21), `main:Tile_draw_by_depth` (18), `main:func_8004B414` (23), `main:Moji_frame_step` (24), `st17:Stg_spawn_linked_records` (25), `st1a:Stg_actor_init` (24), `st09:Stg_tile_trigger_wait` (26), `main:Moji_draw_window_background` (26), `st0b:Stg_waypoint_component_step` (25), `main:func_800176DC` (28), `main:Start_down_menu_step` (24).

## m7-promo3 r1

The pool and the figures are in [the promo3 log](hard-m7-promo3.md) (BASE `c4eeece0f5`; m7-promo2 r1's 67 `branch-changed` rows re-tested
per file; `functriage.py --measure --inplace` over the 16 freed rows).

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st02:Stg_init_sequence_actor_cd` | 132 | FUNCTIONAL | not edited: in place MATCH only with the third argument through a cast function type (R3) |
| `main:Model_draw_jointed_pools_unflagged` | 144 | FUNCTIONAL | not edited: 12 lines; numeric lui/ori addresses (memmap game record refused) |
| `st06:Stg_linked_slot_create` | 276 | FUNCTIONAL | (s16) casts + STG_SET_HALF_PAIR_WORD 16 lines; MATCH needs the refused narrow copies |
| `st11:Stg_launch_from_third_point` | 260 | FUNCTIONAL | STG_SET_BYTE_QUAD x2 for the D16 clears: 6 lines (s0 vs a0 base) |
| `st0c:Stg_launch_from_third_point` | 260 | FUNCTIONAL | not edited: 7 lines by name; the st11 body |
| `st06:St06_step_damage_and_death_fx` | 760 | FUNCTIONAL | 4 lines in place (1 real: sign extension before >> 6); five forms 4-65 lines; farm permuter w26po8pc best 10, no hit |
| `st06:Stg_route_check_entry` | 456 | FUNCTIONAL | not edited: 5 lines; register choice, farm c55ixm51 best 60 |
| `st1a:Stg_colour_fade_step` | 436 | FUNCTIONAL | not edited: 8 lines; needs a non-void func_800318D8 (refused) |
| `st1a:Stg_colour_fade_step_alt` | 436 | FUNCTIONAL | not edited: 8 lines; as Stg_colour_fade_step |
| `st02:Stg_scene_phase_step` | 360 | FUNCTIONAL | not edited: 10 lines; D7 pointer and a hand half store |
| `st1a:St1a_init_carrier_attachment` | 480 | FUNCTIONAL | not edited: 12 lines; hand casts and views |
| `st0c:Stg_track_player_pitch` | 456 | FUNCTIONAL | not edited: 17 lines (D7) |
| `st1a:St1a_step_spinning_fade` | 300 | FUNCTIONAL | not edited: 22 lines |
| `st0c:Stg_route_turn_advance` | 424 | FUNCTIONAL | not edited: 24 lines |
| `st12:Stg_route_turn_advance` | 424 | FUNCTIONAL | not edited: 24 lines |
| `st19:Stg_route_turn_advance` | 424 | FUNCTIONAL | not edited: 25 lines |

Excluded, `branch-changed` at BASE (51 rows, 24,008 B; the branches in brackets, farmhits = lane1): `st00:Stg_entry_setup` (lane3, 524 B), `st02:St02_step_tumbling_arc_fx` (lane6+farmhits, 368 B), `st05:Stg_run_turn_countdown` (lane3+lane6+farmhits, 304 B), `st05:St05_init_landing_actor` (lane3+lane6+farmhits, 492 B), `st05:St05_set_message_value_by_count` (lane3+lane6+farmhits, 204 B), `st05:St05_step_message_35` (lane3+lane6+farmhits, 432 B), `st06:Stg_path_mover_step` (lane3, 1232 B), `st13:Stg_init_entry_object` (lane3+swfix, 1084 B), `st13:Stg_row_spawn_walk` (lane3+swfix, 700 B), `st19:St19_init_part_record` (lane3, 388 B), `st19:Stg_select_script_pair` (lane6, 100 B), `st1d:Stg_init_actor_with_children` (decomp+swfix, 968 B), `st03:St03_step_idle` (lane6, 28 B), `st05:St05_step_ground_wave` (lane3+lane6+farmhits, 440 B), `st1d:Stg_init_object_with_children` (swfix, 404 B), `st14:Stg_title_controller_init` (lane3, 252 B), `st08:Stg_update_bouncing_actor` (lane3, 420 B), `st09:Stg_jump_toward_player_step` (lane6, 836 B), `st09:Stg_enemy_hit_step` (lane6+swfix, 384 B), `st13:Stg_enemy_hit_step` (lane3+swfix, 384 B), `st14:St14_step_walk_and_turn` (lane3, 1076 B), `st05:Stg_spawn_player_orbit_shot` (lane3+lane6+farmhits, 368 B), `st13:Stg_ground_obj_run` (lane3+swfix, 828 B), `st1d:Stg_init_actor_record` (swfix, 356 B), `st08:Stg_route_check_entry` (lane3, 456 B), `st0b:Stg_lake_trigger_row_reached` (lane3+lane6+farmhits, 316 B), `st10:Stg_launch_from_third_point` (lane6, 260 B), `st19:St19_init_eight_point_actor` (lane3, 684 B), `st07:Stg_entry_setup` (lane6+farmhits, 348 B), `st05:Stg_route_check_entry` (lane3+lane6+farmhits, 456 B), `st05:St05_step_tossed_bounce` (lane3+lane6+farmhits, 784 B), `st14:func_8010D9F8` (lane3, 56 B), `st19:St19_choose_direction` (lane3, 616 B), `st00:Stg_jump_toward_player_step` (lane3+farmhits, 836 B), `st13:func_8010D9F8` (lane3+swfix, 60 B), `st03:Stg_face_near_obj_step` (lane6, 192 B), `st10:Stg_track_player_pitch` (lane6, 456 B), `st05:Stg_landing_sequence_step` (lane3+lane6+farmhits, 792 B), `st13:Stg_chase_player_timed` (lane3+swfix, 208 B), `st05:Stg_track_place_record` (lane3+lane6+farmhits, 396 B), `st08:Stg_track_place_record` (lane3, 396 B), `st1b:Stg_route_turn_advance` (lane6, 424 B), `st03:Stg_route_turn_advance` (lane6, 424 B), `st14:Stg_actor_init` (lane3+swfix, 300 B), `st09:Stg_actor_init` (lane6+swfix, 300 B), `st0b:Stg_aim_state_start` (lane6+farmhits, 372 B), `st00:Stg_tile_trigger_wait` (lane3+lane6+farmhits, 372 B), `st00:St00_palette_anim_step` (lane3+lane6+farmhits, 540 B), `st05:St05_step_dash_to_point_face_player` (lane3+lane6+farmhits, 956 B), `st14:St14_spawn_crossing_fx` (lane3, 112 B), `st05:Stg_init_support_choice_actor` (lane3+lane6+farmhits, 324 B).

## m7-promo4 r1

The pool and the figures are in [the promo4 log](hard-m7-promo4.md) (BASE `d4c799029b`; m7-promo2 r1's 26 unworked rows, m7-promo3 r1's 51
`branch-changed` rows re-tested per file, and item 4's three rows).

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st02:St02_step_tumbling_arc_fx` | 368 | FAKEMATCH | linked MATCH: frame-pad, PS1_SET_MATRIX_ROT_WORDS (ps1-split), the St02TumbleFx kind type; functest PASS |
| `main:Fade_draw_overlay` | 268 | FUNCTIONAL | in place 21 -> 9 lines with frame-pad `pad[6]`; left: buf/mask a2/a3 swap (12 forms) |
| `main:Model_split_quad` | 1344 | FUNCTIONAL | 15 lines: u1/v1 a3/t0 swap and the kept prim/last copy (4 forms) |
| `main:Model_split_quad_copy` | 1344 | FUNCTIONAL | not edited: 17 lines; Model_split_quad's residue |
| `main:Player_start_hit_effect` | 452 | FUNCTIONAL | not edited: 17 lines; cross-jumped side arms |
| `st1a:Stg_player_in_box` | 104 | FUNCTIONAL | 5 forms 17-24 lines; byte load scheduled first |
| `main:Tile_draw_by_depth` | 424 | FUNCTIONAL | not edited: 18 lines; the unwritten SVECTOR pad (D17) and two register choices |
| `main:Memory_copy_blocks16` | 56 | FUNCTIONAL | 18 -> 12 lines (64 B against 56); hand asm likely |
| `main:Thread_init_slots` | 188 | FUNCTIONAL | not edited: 19 lines; the 0x100 base register |
| `main:Map_walk_models_mode01` | 416 | FUNCTIONAL | not edited: 20 lines; s5/s6 swap, prologue schedule |
| `main:Map_walk_models_mode23` | 416 | FUNCTIONAL | not edited: 22 lines (nonmatching); mode01's |
| `main:func_8001B33C` | 168 | FUNCTIONAL | not edited: 20 lines; the match overruns the 32 B table (R3) |
| `st0d:Stg_aim_state_start` | 372 | FUNCTIONAL | not edited: 22 lines; extra stack arguments to the 3-parameter Stg_rowtab_create (R3) |
| `main:Start_down_menu_step` | 1256 | FUNCTIONAL | 24 lines (20 shifted targets); choice-byte copy and s1 tail; 4 forms |
| `main:func_800176DC` | 88 | FUNCTIONAL | not edited: 28 lines; hand-asm shape |
| `st00:Stg_entry_setup` | 524 | FUNCTIONAL | in place MATCH needs STAGE_RECT_TABLE (refused 11-04): question |
| `st05:Stg_run_turn_countdown` | 304 | FUNCTIONAL | MATCH only with the D2 pair; without it 6-12 lines (5 forms); branch-changed again at the tip |
| `st05:St05_set_message_value_by_count` | 204 | FUNCTIONAL | not edited: bound overrun (R3); branch-changed again at the tip |

Excluded, `not-functional` (2 rows): `main:func_800318D8`, `main:func_80032488` (plain C on BASE).

Excluded, `branch-changed`, item 1 at BASE (12 rows; the branches in brackets): `main:func_8004AC8C`, `main:func_8004B414`,
`main:Map_edge_move_nearer`, `main:Moji_cmd_call_selected`, `main:Moji_draw_window_background`, `main:Moji_frame_step` (decomp+swfix),
`st09:Stg_tile_trigger_wait` (lane3), `st0a:Stg_track_player_pitch` (decomp+lane6), `st0b:Stg_waypoint_component_step`,
`st0b:St0b_step_turret_sweep_fire` (decomp+lane3), `st17:Stg_spawn_linked_records` (lane3), `st1a:Stg_actor_init` (decomp+lane3); item 4
`st0c:Stg_run_row_handler` (decomp).

Excluded, `branch-changed`, item 2 (49 rows at the tip, 23,116 B; the branches in brackets): `st00:St00_palette_anim_step` (decomp, 540 B), `st03:Stg_face_near_obj_step` (decomp, 192 B), `st03:Stg_route_turn_advance` (decomp, 424 B), `st03:St03_step_idle` (decomp, 28 B), `st06:Stg_path_mover_step` (decomp, 1232 B), `st08:Stg_route_check_entry` (decomp, 456 B), `st08:Stg_track_place_record` (decomp, 396 B), `st08:Stg_update_bouncing_actor` (decomp, 420 B), `st10:Stg_launch_from_third_point` (decomp, 260 B), `st10:Stg_track_player_pitch` (decomp, 456 B), `st19:St19_choose_direction` (decomp, 616 B), `st19:St19_init_eight_point_actor` (decomp, 684 B), `st19:St19_init_part_record` (decomp, 388 B), `st00:Stg_jump_toward_player_step` (decomp+lane3, 836 B), `st00:Stg_tile_trigger_wait` (decomp+lane3, 372 B), `st05:St05_init_landing_actor` (decomp+lane3, 492 B), `st05:St05_step_dash_to_point_face_player` (decomp+lane3, 956 B), `st05:St05_step_ground_wave` (decomp+lane3, 440 B), `st05:St05_step_tossed_bounce` (decomp+lane3, 784 B), `st05:Stg_init_support_choice_actor` (decomp+lane3, 324 B), `st05:Stg_landing_sequence_step` (decomp+lane3, 792 B), `st05:Stg_route_check_entry` (decomp+lane3, 456 B), `st05:Stg_spawn_player_orbit_shot` (decomp+lane3, 368 B), `st05:Stg_track_place_record` (decomp+lane3, 396 B), `st09:Stg_jump_toward_player_step` (decomp+lane3, 836 B), `st14:St14_spawn_crossing_fx` (decomp+lane3, 112 B), `st14:St14_step_walk_and_turn` (decomp+lane3, 1076 B), `st14:Stg_title_controller_init` (decomp+lane3, 252 B), `st14:func_8010D9F8` (decomp+lane3, 56 B), `st0b:Stg_aim_state_start` (decomp+lane3+lane6, 372 B), `st09:Stg_actor_init` (decomp+lane3+swfix, 300 B), `st09:Stg_enemy_hit_step` (decomp+lane3+swfix, 384 B), `st14:Stg_actor_init` (decomp+lane3+swfix, 300 B), `st1b:Stg_route_turn_advance` (decomp+lane6, 424 B), `st13:Stg_chase_player_timed` (decomp+swfix, 208 B), `st13:Stg_enemy_hit_step` (decomp+swfix, 384 B), `st13:Stg_ground_obj_run` (decomp+swfix, 828 B), `st13:Stg_init_entry_object` (decomp+swfix, 1084 B), `st13:Stg_row_spawn_walk` (decomp+swfix, 700 B), `st13:func_8010D9F8` (decomp+swfix, 60 B), `st1d:Stg_init_actor_record` (decomp+swfix, 356 B), `st1d:Stg_init_actor_with_children` (decomp+swfix, 968 B), `st1d:Stg_init_object_with_children` (decomp+swfix, 404 B), `st05:St05_set_message_value_by_count` (lane3, 204 B), `st05:Stg_run_turn_countdown` (lane3, 304 B), `st05:St05_step_message_35` (lane3+lane6, 432 B), `st0b:Stg_lake_trigger_row_reached` (lane3+lane6, 316 B), `st19:Stg_select_script_pair` (lane3+lane6, 100 B), `st07:Stg_entry_setup` (lane6, 348 B).

## m7-promo5 r1

The pool and the figures are in [the promo5 log](hard-m7-promo5.md) (BASE `36b869d958`; the census's 43 free rows of 28 lines or fewer, and
m7-promo4 r1's 61 `branch-changed` rows re-tested per file).

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `shl_0a:Shl_update_ballistic_shell` | 352 | FAKEMATCH | linked MATCH: frame-pad, D12, PS1_GET_WORD_HI_U16 (ps1-split), the Shl0aShellRec kind type; functest PASS |
| `st06:St06_cutscene_stage_step` | 2296 | FAKEMATCH | linked MATCH: frame-pad, addr-across-call, the St06CutsceneRec kind type, D_80123EFC one 0x78-byte table; functest PASS |
| `main:Camera_scene_step` | 2616 | FUNCTIONAL | linked MATCH with PS1_RESIDUE and PS1_GET_HALF_PAIR_WORD; held: three small objects read as one point (R3, question) |
| `shl_09:Shl09_update_attachment_matrix` | 732 | FUNCTIONAL | linked MATCH with the Shl09MatrixRec kind type (overlap gone); held: the +0x53C table index range (question) |
| `main:Tile_draw_by_depth` | 424 | FUNCTIONAL | PS1_RESIDUE(v.pad) 19 lines (was 18); register choices |
| `main:Stage_idx_break_cell_step` | 648 | FUNCTIONAL | not edited: hand casts over the IDX records and the scratchpad window |
| `main:Player_step_request` | 704 | FUNCTIONAL | not edited: unbounded u8 index into Player_request_hold_bits (R3) |
| `st0e:Stg_init_entry_object` | 1084 | FUNCTIONAL | not edited: narrow copy w2, D7 raw pointer (as st14) |
| `st14:Stg_init_entry_object` | 1084 | FUNCTIONAL | not edited: as st0e |
| `st0e:Stg_row_spawn_walk` | 700 | FUNCTIONAL | not edited: the s8 latch without width evidence |
| `st14:Stg_row_spawn_walk` | 700 | FUNCTIONAL | not edited: as st0e |
| `st1d:Subcity_request_area_reentry` | 304 | FUNCTIONAL | in place MATCH over 2-byte labels (overrun); typed row 24 lines |
| `shl_05:Shl05_initialize_shot` | 616 | FUNCTIONAL | not edited: the +0x51E index range (question) |
| `shl_09:Shl09_spawn_forward_effect` | 244 | FUNCTIONAL | not edited: the local 16.16 union, no ruling |

Read with no new idea (newest rows stand; figures in the promo5 log): `st1a:St1a_actor_init_with_owner` (1), `main:Actor_draw_all` (2),
`main:Map_draw_queued_tiles` (2), `main:Memory_range_zero` (2), `main:Memory_range_is_clear` (3), `main:Memory_range_clear` (4),
`shl_0d:Shl_append_beam_segments` (4), `st1d:Stg_spawn_pass_nodes` (5), `main:Memory_clear_mask_bits` (7), `main:Boot_start_title_task` (8),
`logo:Logo_fade_setup` (9), `main:Start_reset_player_if_changed` (9), `shl_06:Shl06_initialize_spread_shots` (12), `main:Model_split_quad`
(15), `main:Model_split_quad_copy` (17), `main:Player_start_hit_effect` (17), `st1a:Stg_player_in_box` (17), `main:Memory_copy_blocks16`
(18), `main:Cd_supervise` (19), `main:Sound_mixer_step` (19), `main:Thread_init_slots` (19), `main:Map_walk_models_mode01` (20),
`main:func_8001B33C` (20), `main:Fade_draw_overlay` (21), `main:Cd_read_buffer_start` (23), `main:Start_down_menu_step` (24),
`main:Sound_init` (25), `main:func_800176DC` (28). Skipped by the brief: the `$sp` `Stack_*` helpers (`main:Stack_restore_high`,
`main:Stack_restore_scratchpad`, `main:Stack_switch_scratchpad`, `main:Stack_switch_high`). Held: `st00:Stg_entry_setup` (item 2) and
`st07:Stg_entry_setup` (free at BASE; both use `STAGE_RECT_TABLE`, st07 also overruns `D_80105658`).

Excluded, `branch-changed` (promo4's rows still changed at BASE, 60 rows, 31,352 B; the branches in brackets): `main:Map_edge_move_nearer` (decomp+swfix, 1032 B), `main:Moji_cmd_call_selected` (decomp+swfix, 112 B), `main:Moji_draw_window_background` (decomp+swfix, 1964 B), `main:Moji_frame_step` (decomp+swfix, 304 B), `main:func_8004AC8C` (decomp+swfix, 508 B), `main:func_8004B414` (decomp+swfix, 440 B), `st00:St00_palette_anim_step` (decomp, 540 B), `st00:Stg_jump_toward_player_step` (decomp+lane3, 836 B), `st00:Stg_tile_trigger_wait` (decomp+lane3, 372 B), `st03:Stg_face_near_obj_step` (decomp, 192 B), `st03:Stg_route_turn_advance` (decomp, 424 B), `st03:St03_step_idle` (decomp, 28 B), `st05:St05_init_landing_actor` (decomp+lane3, 492 B), `st05:St05_set_message_value_by_count` (lane3, 204 B), `st05:St05_step_dash_to_point_face_player` (decomp+lane3, 956 B), `st05:St05_step_ground_wave` (decomp+lane3, 440 B), `st05:St05_step_message_35` (lane3, 432 B), `st05:St05_step_tossed_bounce` (decomp+lane3, 784 B), `st05:Stg_init_support_choice_actor` (decomp+lane3, 324 B), `st05:Stg_landing_sequence_step` (decomp+lane3, 792 B), `st05:Stg_route_check_entry` (decomp+lane3, 456 B), `st05:Stg_run_turn_countdown` (lane3, 304 B), `st05:Stg_spawn_player_orbit_shot` (decomp+lane3, 368 B), `st05:Stg_track_place_record` (decomp+lane3, 396 B), `st06:Stg_path_mover_step` (decomp, 1232 B), `st08:Stg_route_check_entry` (decomp, 456 B), `st08:Stg_track_place_record` (decomp, 396 B), `st08:Stg_update_bouncing_actor` (decomp, 420 B), `st09:Stg_actor_init` (decomp+lane3+swfix, 300 B), `st09:Stg_enemy_hit_step` (decomp+lane3+swfix, 384 B), `st09:Stg_jump_toward_player_step` (decomp+lane3, 836 B), `st09:Stg_tile_trigger_wait` (lane3, 372 B), `st0a:Stg_track_player_pitch` (decomp, 456 B), `st0b:St0b_step_turret_sweep_fire` (decomp+lane3, 748 B), `st0b:Stg_aim_state_start` (decomp+lane3, 372 B), `st0b:Stg_lake_trigger_row_reached` (lane3, 316 B), `st0b:Stg_waypoint_component_step` (decomp+lane3, 1252 B), `st10:Stg_launch_from_third_point` (decomp, 260 B), `st10:Stg_track_player_pitch` (decomp, 456 B), `st13:Stg_chase_player_timed` (decomp+swfix, 208 B), `st13:Stg_enemy_hit_step` (decomp+swfix, 384 B), `st13:Stg_ground_obj_run` (decomp+swfix, 828 B), `st13:Stg_init_entry_object` (decomp+swfix, 1084 B), `st13:Stg_row_spawn_walk` (decomp+swfix, 700 B), `st13:func_8010D9F8` (decomp+swfix, 60 B), `st14:St14_spawn_crossing_fx` (decomp+lane3, 112 B), `st14:St14_step_walk_and_turn` (decomp+lane3, 1076 B), `st14:Stg_actor_init` (decomp+lane3+swfix, 300 B), `st14:Stg_title_controller_init` (decomp+lane3, 252 B), `st14:func_8010D9F8` (decomp+lane3, 56 B), `st17:Stg_spawn_linked_records` (lane3, 1096 B), `st19:St19_choose_direction` (decomp, 616 B), `st19:St19_init_eight_point_actor` (decomp, 684 B), `st19:St19_init_part_record` (decomp, 388 B), `st19:Stg_select_script_pair` (lane3, 100 B), `st1a:Stg_actor_init` (decomp+lane3, 300 B), `st1b:Stg_route_turn_advance` (decomp, 424 B), `st1d:Stg_init_actor_record` (decomp+swfix, 356 B), `st1d:Stg_init_actor_with_children` (decomp+swfix, 968 B), `st1d:Stg_init_object_with_children` (decomp+swfix, 404 B).
