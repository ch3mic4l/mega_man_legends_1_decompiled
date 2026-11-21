# m7-stageasm46 r1: small-stage and shell FUNCTIONAL inventory

Task-start tip: `644ea12c5`; master merge base: `6973f0582b1c3dba1f9a08f648b7d6149aef2693`. `git merge --no-ff --no-commit master` reported already up to date. No merge commit or conflict resolution was needed. Baseline `make check` and `make pc-check` passed before this inventory was written.

## Step 0: inventory before code changes

All 26 FUNCTIONAL functions were measured with `tools/diff.py FUNC --unit UNIT --nonmatching` at the configured overlay -G0. The C extent was independently read from the resulting nonmatching object symbol and compared with its expected symbol. Counts are the tool's differing-line counts, including relocation spellings. `tools/dupes.py --list` and the normalized `tools/families.py --json` inventory establish exact-copy ownership. Historical evidence below is an exclusion under this brief, not permission to restore an old device. Repeated shell function names are qualified by overlay.

**0 eligible; 8 excluded by active-lane family ownership; 18 excluded by documented devices. No plain ASM functions remain in any of the 18 scoped overlays.** No production source, header, fixture, compiler flag or function tier changed. No permuter was launched: there is no eligible function.

| Overlay / function | Start lines | End lines | C / expected B | Form | Eligibility / evidence |
|---|---:|---:|---:|---|---|
| shl_02 `func_800D8854` | 101 | 101 | 1204 / 1016 | FUNCTIONAL | excluded: setup store ordering D10 (`hard-m7-devsweep3.md:22`) |
| shl_03 `func_800D8A7C` | 74 | 74 | 624 / 496 | FUNCTIONAL | excluded: isolated unused frame pad D5 (`hard-m7-farmhits22.md:18`) |
| shl_04 `func_800D8894` | 12 | 12 | 356 / 356 | FUNCTIONAL | excluded: isolated unused frame pad D5 (`hard-m7-farmhits22.md:17`) |
| shl_04 `func_800D8AE4` | 37 | 37 | 352 / 352 | FUNCTIONAL | excluded: isolated unused frame pad D5 (`hard-m7-farmhits22.md:17`) |
| shl_05 `func_800D8928` | 194 | 194 | 824 / 616 | FUNCTIONAL | excluded: cancelling flag operation D2 (`hard-m7-devsweep1.md:23`) |
| shl_05 `func_800D935C` | 38 | 38 | 220 / 244 | FUNCTIONAL | excluded: active-lane family: `st05:func_80122764`, `st09:func_80113878`, `st0a:func_80112638`, `st0b:func_80111558`, `st13:func_80102C7C` |
| shl_06 `func_800D8854` | 56 | 56 | 544 / 536 | FUNCTIONAL | excluded: isolated unused frame pad D5 (`hard-m7-farmhits22.md:19`) |
| shl_06 `func_800D8A6C` | 74 | 74 | 580 / 448 | FUNCTIONAL | excluded: isolated unused frame pad D5; earlier D8 now typed (`hard-m7-farmhits22.md:19`) |
| shl_0b `func_800D8D14` | 12 | 12 | 328 / 336 | FUNCTIONAL | excluded: early read / timer scheduling D10 (`hard-m7-devsweep2.md:323; hard-m7-stageasm26.md:17`) |
| st07 `func_80100ED0` | 24 | 24 | 180 / 188 | FUNCTIONAL | excluded: parked intermediate (`hard-m7-sweep88.md:14`) |
| st07 `func_80101810` | 25 | 25 | 180 / 188 | FUNCTIONAL | excluded: parked intermediate (`hard-m7-sweep88.md:14`) |
| st07 `func_801047E0` | 32 | 32 | 292 / 292 | FUNCTIONAL | excluded: parked constant 1 D4 (`hard-m7-stageasm20.md:19`) |
| st0f `func_80101C4C` | 22 | 22 | 352 / 364 | FUNCTIONAL | excluded: active-lane family: `st04:Stg_near_mode2_pick`, `st05:Stg_near_mode2_pick`, `st08:Stg_near_mode2_pick`, `st0a:Stg_near_mode2_pick`, `st0b:Stg_near_mode2_pick`, `st0c:Stg_near_mode2_pick`, `st0d:Stg_near_mode2_pick`, `st10:Stg_near_mode2_pick`, `st11:Stg_near_mode2_pick`, `st13:Stg_near_mode2_pick` |
| st0f `func_80103A74` | 39 | 39 | 452 / 436 | FUNCTIONAL | excluded: single-use pointer across a call D7 (`hard-m7-devsweep2.md:263`) |
| st12 `func_801019EC` | 56 | 56 | 312 / 284 | FUNCTIONAL | excluded: isolated unused frame area D5 (`hard-m7-devsweep2.md:185`) |
| st12 `func_801027E0` | 22 | 22 | 352 / 364 | FUNCTIONAL | excluded: active-lane family: `st04:Stg_near_mode2_pick`, `st05:Stg_near_mode2_pick`, `st08:Stg_near_mode2_pick`, `st0a:Stg_near_mode2_pick`, `st0b:Stg_near_mode2_pick`, `st0c:Stg_near_mode2_pick`, `st0d:Stg_near_mode2_pick`, `st10:Stg_near_mode2_pick`, `st11:Stg_near_mode2_pick`, `st13:Stg_near_mode2_pick` |
| st12 `func_80105DA0` | 50 | 50 | 440 / 472 | FUNCTIONAL | excluded: active-lane family: `st08:func_80108D18`, `st10:Stg_intro_step`, `st13:func_80110E1C` |
| st12 `func_80106F28` | 44 | 44 | 436 / 424 | FUNCTIONAL | excluded: active-lane family: `st05:func_80123878`, `st08:func_8010B0A0`, `st0c:func_80109974` |
| st15 `func_801003A0` | 20 | 20 | 264 / 256 | FUNCTIONAL | excluded: parked mask D4 (`hard-m7-devsweep2.md:44`) |
| st15 `func_80101DF8` | 6 | 6 | 144 / 136 | FUNCTIONAL | excluded: parked constant D4 / reordered calls (`hard-m7-devsweep1.md:59; hard-m7-stageasm26.md:9`) |
| st16 `func_801006A8` | 59 | 59 | 704 / 712 | FUNCTIONAL | excluded: early-address and store-order devices (`hard-m7-stageasm20.md:18; hard-m7-sw29.md:23`) |
| st16 `func_80100A7C` | 17 | 17 | 168 / 168 | FUNCTIONAL | excluded: parked mask D4 (`hard-m7-sw29.md:28`) |
| st18 `func_80100AE8` | 2 | 2 | 140 / 140 | FUNCTIONAL | excluded: parked brightness constant D4 (`hard-m7-sweep92.md:61-65; hard-m7-stageasm29.md:19`) |
| st1b `Stg_intro_step` | 50 | 50 | 440 / 472 | FUNCTIONAL | excluded: active-lane family: `st08:func_80108D18`, `st10:Stg_intro_step`, `st13:func_80110E1C` |
| st1b `func_8010A380` | 44 | 44 | 436 / 424 | FUNCTIONAL | excluded: active-lane family: `st05:func_80123878`, `st08:func_8010B0A0`, `st0c:func_80109974` |
| st1c `func_801010C0` | 22 | 22 | 352 / 364 | FUNCTIONAL | excluded: active-lane family: `st04:Stg_near_mode2_pick`, `st05:Stg_near_mode2_pick`, `st08:Stg_near_mode2_pick`, `st0a:Stg_near_mode2_pick`, `st0b:Stg_near_mode2_pick`, `st0c:Stg_near_mode2_pick`, `st0d:Stg_near_mode2_pick`, `st10:Stg_near_mode2_pick`, `st11:Stg_near_mode2_pick`, `st13:Stg_near_mode2_pick` |

The following scoped overlays have neither FUNCTIONAL nor plain ASM entries: `shl_07`, `shl_08`, `shl_09`, `shl_0a`. The other fourteen each have the FUNCTIONAL entries listed above and no plain ASM entries. Never-touch stage functions outside this inventory were not edited.

## Remaining distance ranking

No eligible retry was left unreached. The table below ranks the excluded remainder for dispatcher context; a later task must explicitly change scope or resolve its recorded blocker before retrying it. Distances and sizes are unchanged from Step 0.

| Rank | Overlay / function | Lines off | C / expected B | Exclusion |
|---:|---|---:|---:|---|
| 1 | st18 `func_80100AE8` | 2 | 140 / 140 | parked brightness constant D4 |
| 2 | st15 `func_80101DF8` | 6 | 144 / 136 | parked constant D4 / reordered calls |
| 3 | shl_04 `func_800D8894` | 12 | 356 / 356 | isolated unused frame pad D5 |
| 4 | shl_0b `func_800D8D14` | 12 | 328 / 336 | early read / timer scheduling D10 |
| 5 | st16 `func_80100A7C` | 17 | 168 / 168 | parked mask D4 |
| 6 | st15 `func_801003A0` | 20 | 264 / 256 | parked mask D4 |
| 7 | st0f `func_80101C4C` | 22 | 352 / 364 | active-lane family |
| 8 | st12 `func_801027E0` | 22 | 352 / 364 | active-lane family |
| 9 | st1c `func_801010C0` | 22 | 352 / 364 | active-lane family |
| 10 | st07 `func_80100ED0` | 24 | 180 / 188 | parked intermediate |
| 11 | st07 `func_80101810` | 25 | 180 / 188 | parked intermediate |
| 12 | st07 `func_801047E0` | 32 | 292 / 292 | parked constant 1 D4 |
| 13 | shl_04 `func_800D8AE4` | 37 | 352 / 352 | isolated unused frame pad D5 |
| 14 | shl_05 `func_800D935C` | 38 | 220 / 244 | active-lane family |
| 15 | st0f `func_80103A74` | 39 | 452 / 436 | single-use pointer across a call D7 |
| 16 | st12 `func_80106F28` | 44 | 436 / 424 | active-lane family |
| 17 | st1b `func_8010A380` | 44 | 436 / 424 | active-lane family |
| 18 | st12 `func_80105DA0` | 50 | 440 / 472 | active-lane family |
| 19 | st1b `Stg_intro_step` | 50 | 440 / 472 | active-lane family |
| 20 | shl_06 `func_800D8854` | 56 | 544 / 536 | isolated unused frame pad D5 |
| 21 | st12 `func_801019EC` | 56 | 312 / 284 | isolated unused frame area D5 |
| 22 | st16 `func_801006A8` | 59 | 704 / 712 | early-address and store-order devices |
| 23 | shl_03 `func_800D8A7C` | 74 | 624 / 496 | isolated unused frame pad D5 |
| 24 | shl_06 `func_800D8A6C` | 74 | 580 / 448 | isolated unused frame pad D5; earlier D8 now typed |
| 25 | shl_02 `func_800D8854` | 101 | 1204 / 1016 | setup store ordering D10 |
| 26 | shl_05 `func_800D8928` | 194 | 824 / 616 | cancelling flag operation D2 |
