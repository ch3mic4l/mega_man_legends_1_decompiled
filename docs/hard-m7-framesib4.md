# m7-censusready1 r1 — functriage4 retry dispositions

The merge baseline is `1afb92d2f65d5adee0b1dbb2dd68aebef9f04ce9` on `farmhits`. The task started at `c851e4fd368cf7bf5555de8fb29a8c8818336d47`, two census documentation commits later. The retry covers the six ready rows and nine nearest rows assigned from [functriage4](hard-m7-functriage4.md). Target sizes come from the census. See [the retry measurements](hard-m7-censusready1.md) for every FUNCTIONAL row.

| Function | Target bytes | Disposition | Evidence |
|---|---:|---|---|
| `st09:func_801131FC` | 660 | FAKEMATCH | Normal linked MATCH, edited D12 under the F2 ruling. The kind-6 spawn uses the 0x10C-byte pool and the two position tracks and draw position fit in 0x98 bytes. The wrapper dispatches through `D_8011E2A8[3]`. The initializer clears the frame and the wrapper wraps at six. The two 12-halfword banks use indices 0 through 11. Using both complete banks matches without an explicit frame pad. The first trial with only the pad removed was off by eight instructions. The fixture covers both banks through frame 5. Starting row [matchsweep1](hard-m7-matchsweep1.md#refused-forms-stay-functional). |
| `main:func_8001DA8C` | 580 | branch-changed | `swfix:caf37b04d` changes `src/main/game_80017618.c` relative to master. |
| `st19:St19_fire_muzzle` | 540 | FAKEMATCH | Normal linked MATCH, edited D12 under the F2 ruling. The kind-0x41 dispatch identifies the 0x3C0 actor slot. The selected point is 4 or 7, and the side and shot arrays each have two entries. The branch checks side before the array reads and the intervening calls preserve it. The moving piece uses the actual first 0x2C bytes of the 0x10C allocation. The effect uses the 0x48-byte effect record and preserves the original low-RAM origin when allocation fails. The starting row is [cgen2b](hard-m7-cgen2b.md) at line 14. |
| `st01:Stg_entry_setup` | 340 | branch-changed | Normal linked MATCH in the withdrawn F354 trials. Lane6 acquired `f77317a18` during this retry and the test merge then conflicted in this file. `b3a4eb23f` withdrew both entry setups. The effective area is always 0. The first three tables have one entry each. The area selector at `D_80100EF8[0]` is zero and the block and record extents are 54 words at `D_80100E20` and 30 words at `D_80100DA8`. The existing rectangle access uses the first eight-byte record. The starting rows are [retry37a](hard-m7-retry37a.md) and [retry34d](hard-m7-retry34d.md). |
| `st02:Stg_entry_setup` | 340 | branch-changed | Normal linked MATCH in the withdrawn F354 trials. Lane6 acquired `f77317a18` during this retry and the test merge then conflicted in this file. `b3a4eb23f` withdrew both entry setups. Areas 0 through 3 select one of four entries in each indexed table. Block selectors 0, 16, 32 and 48 use an eight-byte stride in a 512-byte bank. Four 40-byte records occupy the 160-byte table. The existing rectangle access uses four eight-byte records. The starting rows are [retry37a](hard-m7-retry37a.md) and [retry34d](hard-m7-retry34d.md). |
| `st1a:func_80111E44` | 252 | MATCHING | Normal linked MATCH. A named adjacent-byte store clears f74 through f77. Kind 0x5A selects the motion layout within the 0x3C0 actor slot. The view ends at 0x44, with fixed coordinates at 0x1C and 0x34. This function reads no tables. The starting row is [remb3](hard-m7-remb3.md) at line 75. |
| `main:func_8003EEC0` | 712 | FUNCTIONAL | The target-gate form and farm search are recorded in the measurements. |
| `st1a:func_80117B0C` | 76 | FUNCTIONAL | One linked line, score 5. The phase load still uses the saved register. |
| `st1a:func_801066A0` | 668 | FUNCTIONAL | Two linked lines, score 20. The remaining instructions materialize two constants in a different order. |
| `st19:func_80106238` | 616 | FUNCTIONAL | Two linked lines, score 400, with and without the flat 44-byte declaration. Twelve address-resolved lines, score 450. The sized direction table trial increased the difference. |
| `st09:func_80114A18` | 836 | FUNCTIONAL | Three linked lines, score 65. The position-address schedule survives the typed player-field trial. |
| `main:func_800177F8` | 40 | branch-changed | `swfix:caf37b04d` changes `src/main/game_80017618.c` relative to master. |
| `st0b:func_801048FC` | 2,076 | FUNCTIONAL | Four linked lines, score 30. The named adjacent-byte store and sized handler banks tied the baseline. |
| `main:func_80065384` | 1,828 | FUNCTIONAL | Four linked lines, score 120. The save checksum still uses a raw word view of the sector ring. |
| `st0a:func_8010DD20` | 1,092 | FUNCTIONAL | The baseline is four linked lines, score 420. A full-width unused argument matches in the normal link while retaining incompatible coordinate views. The named source fields give 12 linked lines, score 1,155. |

The trial fixture restricted st01 and st02 to their real area ranges. The fixture change was withdrawn with the overlapping entry setups.

## m7-censusnear4 r1

The merge baseline is `d59f3bf3d2fdf9610f943e50772b57edba22f1e3` on `farmhits`. The 24 rows below are the assigned `near` rows from [functriage4](hard-m7-functriage4.md). See the [retry measurements and farm evidence](hard-m7-censusnear4.md).

| Function | Target bytes | Census lines | Starting row | Disposition | Evidence |
|---|---:|---:|---|---|---|
| `main:func_8001AEF0` | 1024 | 13 | [hard-m7-retry35b:8](hard-m7-retry35b.md#L8) | branch-changed | `decomp:b17d31d9a` changes `src/main/game_80017618.c` relative to master. |
| `main:func_800176A4` | 56 | 18 | [hard-m7-retry31a:16](hard-m7-retry31a.md#L16) | branch-changed | `decomp:b17d31d9a` changes `src/main/game_80017618.c` relative to master. |
| `st1c:func_80102E3C` | 276 | 19 | [hard-m7-union1:83](hard-m7-union1.md#L83) | MATCHING | Normal linked MATCH with named stores in a kind-2 motion record. |
| `main:func_800267AC` | 416 | 20 | [hard-m7-retry34f:13](hard-m7-retry34f.md#L13) | FUNCTIONAL | See the retry measurements. |
| `main:func_80048EA4` | 872 | 20 | [hard-m7-retry33b:36](hard-m7-retry33b.md#L36) | branch-changed | `decomp:2e15f6b59`, `lane6:3e6fb9dbc` changes `src/main/game_800485E4.c` relative to master. |
| `main:func_80017B24` | 268 | 21 | [hard-m7-retry34d:16](hard-m7-retry34d.md#L16) | branch-changed | `decomp:b17d31d9a` changes `src/main/game_80017618.c` relative to master. |
| `main:func_8005B5D8` | 644 | 21 | [hard-m7-retry35b:18](hard-m7-retry35b.md#L18) | branch-changed | `decomp:2e15f6b59`, `lane6:3e6fb9dbc` changes `src/main/game_800485E4.c` relative to master. |
| `st13:func_80103B44` | 220 | 21 | [hard-m7-retry28b:41](hard-m7-retry28b.md#L41) | branch-changed | `swfix:b98afa50f` changes `src/ovl/st13/text.c` relative to master. |
| `st1a:func_80116874` | 316 | 21 | [hard-m7-retry33a:47](hard-m7-retry33a.md#L47) | FAKEMATCH | Normal linked MATCH with one D7 address held across the call, a kind-0x11 motion record and a seven-entry handler table. |
| `st0d:func_801042D0` | 372 | 22 | [hard-m7-cgen1c:15](hard-m7-cgen1c.md#L15) | FUNCTIONAL | See the retry measurements. |
| `st1a:func_80121ED4` | 300 | 22 | [hard-m7-solsw28:25](hard-m7-solsw28.md#L25) | FUNCTIONAL | See the retry measurements. |
| `main:func_8001CC7C` | 228 | 23 | [hard-m7-cgenpat1:14](hard-m7-cgenpat1.md#L14) | branch-changed | `decomp:b17d31d9a` changes `src/main/game_80017618.c` relative to master. |
| `main:func_8004B414` | 440 | 23 | [hard-m7-retry34f:17](hard-m7-retry34f.md#L17) | branch-changed | `decomp:2e15f6b59`, `lane6:3e6fb9dbc` changes `src/main/game_800485E4.c` relative to master. |
| `st0b:func_80105DF4` | 748 | 23 | [hard-m7-typefields2:51](hard-m7-typefields2.md#L51) | FUNCTIONAL | See the retry measurements. |
| `st17:func_80111AB8` | 668 | 23 | [hard-m7-retry8b:37](hard-m7-retry8b.md#L37) | FUNCTIONAL | See the retry measurements. |
| `main:func_8005B85C` | 304 | 24 | [hard-m7-retry34d:51](hard-m7-retry34d.md#L51) | branch-changed | `decomp:2e15f6b59`, `lane6:3e6fb9dbc` changes `src/main/game_800485E4.c` relative to master. |
| `main:func_80060618` | 1256 | 24 | [hard-m7-cgenpat1:84](hard-m7-cgenpat1.md#L84) | FUNCTIONAL | See the retry measurements. |
| `st09:Stg_actor_init` | 300 | 24 | [hard-m7-retry28b:49](hard-m7-retry28b.md#L49) | FUNCTIONAL | One shared proof and search for st09 and st1a. |
| `st1a:Stg_actor_init` | 300 | 24 | [hard-m7-union1:82](hard-m7-union1.md#L82) | FUNCTIONAL | One shared proof and search for st09 and st1a. |
| `st0b:func_801058E4` | 1252 | 25 | [hard-m7-typefields2:51](hard-m7-typefields2.md#L51) | FUNCTIONAL | See the retry measurements. |
| `st17:func_80115C24` | 1096 | 25 | [hard-m7-retry8b:23](hard-m7-retry8b.md#L23) | FUNCTIONAL | See the retry measurements. |
| `st00:func_8011917C` | 540 | 26 | [hard-m7-typefields2:12](hard-m7-typefields2.md#L12) | FUNCTIONAL | See the retry measurements. |
| `st1d:func_8010D27C` | 424 | 27 | [hard-m7-union1:71](hard-m7-union1.md#L71) | FUNCTIONAL | See the retry measurements. |
| `main:func_800176DC` | 88 | 28 | [hard-m7-cgenpat1:13](hard-m7-cgenpat1.md#L13) | branch-changed | `decomp:b17d31d9a` changes `src/main/game_80017618.c` relative to master. |
