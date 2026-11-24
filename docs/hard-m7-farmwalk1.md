# m7-farmwalk1: random walks on the farm (2026-10-24)

960 walks (30 stages x 32 seeds, `tools/pc/walk_farm.py`; one one-core farm job each, `pc_game` 80199ad41b8d on the lane's tree 6cfc9cf9ad, 60,000 frames, `walkgen.py` from pass 5600): **760 reached 60,000 frames, 197 stopped, 3 failed**; 960 job(s), 383 s wall.

The frames column of a stopped walk is the last scripted input the game saw before the stop (`last_pass`), a lower bound within one leg of the walk (30-600 passes). The tier is the function's tier at the walked tree (`tools/progress.py`).

## The stops, ranked by the walks they ended

| rank | walks | stop | unit | size | tier | stages | seeds (stage:seeds) |
|---|---|---|---|---|---|---|---|
| 1 | 32 | `func_801011D4` | st14 | 248 B | asm | 20 | 20: 1-32 |
| 2 | 32 | `Stg_entry_setup` | st19 | 436 B | asm | 25 | 25: 1-32 |
| 3 | 31 | `func_8003354C` | main | 76 B | asm | 14 | 14: 1-18, 20-32 |
| 4 | 31 | `Actor_action_leap_sideways` | main | 644 B | asm | 3, 8, 9, 18, 21, 26, 27 | 3: 3, 10, 12, 15, 24-25, 31; 8: 25; 9: 6, 10, 18, 25; 18: 3, 6, 10, 12, 15, 24-25; 21: 6, 10, 12, 15, 25; 26: 6, 10; 27: 3, 12, 15, 24-25 |
| 5 | 25 | `func_8010B988` | st1d | 356 B | asm | 29 | 29: 2-5, 7-9, 11-15, 17, 19-24, 26-31 |
| 6 | 20 | `Actor_action_step_ledge` | main | 864 B | asm | 3, 19, 26, 27, 29 | 3: 7, 23, 28, 32; 19: 7, 10, 18, 20, 28-29; 26: 3; 27: 5, 16; 29: 1, 6, 10, 16, 18, 25, 32 |
| 7 | 8 | `func_8010D7E8` | st1a | 300 B | asm | 26 | 26: 4-5, 7, 16, 18, 20, 25, 32 |
| 8 | 5 | `func_80046438` | main | 400 B | asm | 9 | 9: 1, 3, 9, 13, 16 |
| 9 | 4 | `func_80116874` | st1a | 316 B | asm | 9 | 9: 5, 8, 27, 31 |
| 10 | 3 | `func_80100DFC` | st1a | 456 B | asm | 26 | 26: 15, 22, 30 |
| 11 | 2 | `func_8010036C` | st07 | 556 B | asm | 9 | 9: 7, 28 |
| 12 | 2 | `func_8010E6A8` | st1a | 828 B | asm | 26 | 26: 27, 29 |
| 13 | 1 | `func_80103FAC` | st00 | 204 B | asm | 9 | 9: 29 |
| 14 | 1 | `func_80105DA0` | st12 | 472 B | asm | 18 | 18: 16 |

Stop messages:

- `st14:Stg_watch_init`: `pc_missing_func: st14:Stg_watch_init (0x801011D4, 248 bytes asm)`
- `st19:Stg_entry_setup`: `pc_missing_func: st19:Stg_entry_setup (0x801005CC, 436 bytes asm)`
- `main:func_8003354C`: `pc_missing_func: func_8003354C (0x8003354C, 76 bytes asm)`
- `main:Actor_action_leap_sideways`: `pc_missing_func: Actor_action_leap_sideways (0x8003E224, 644 bytes asm)`
- `st1d:func_8010B988`: `pc_missing_func: st1d:func_8010B988 (0x8010B988, 356 bytes asm)`
- `main:Actor_action_step_ledge`: `pc_missing_func: Actor_action_step_ledge (0x8003EB08, 864 bytes asm)`
- `st1a:Stg_actor_init`: `pc_missing_func: st1a:Stg_actor_init (0x8010D7E8, 300 bytes asm)`
- `main:func_80046438`: `pc_missing_func: func_80046438 (0x80046438, 400 bytes asm)`
- `st1a:func_80116874`: `pc_missing_func: st1a:func_80116874 (0x80116874, 316 bytes asm)`
- `st1a:MainGate_setup_area_1_intro`: `pc_missing_func: st1a:MainGate_setup_area_1_intro (0x80100DFC, 456 bytes asm)`
- `st07:Title_step_intro_load`: `pc_missing_func: st07:Title_step_intro_load (0x8010036C, 556 bytes asm)`
- `st1a:func_8010E6A8`: `pc_missing_func: st1a:func_8010E6A8 (0x8010E6A8, 828 bytes asm)`
- `st00:Stg_turn_pick_weighted`: `pc_missing_func: st00:Stg_turn_pick_weighted (0x80103FAC, 204 bytes asm)`
- `st12:func_80105DA0`: `pc_missing_func: st12:func_80105DA0 (0x80105DA0, 472 bytes asm)`

## The walks by stage

| stage | reached | stopped | failed |
|---|---|---|---|
| 1 | 32 (seeds 1-32) | - | - |
| 2 | 32 (seeds 1-32) | - | - |
| 3 | 21 (seeds 1-2, 4-6, 8-9, 11, 13-14, 16-22, 26-27, 29-30) | seed 3: `main:Actor_action_leap_sideways` at pass >= 48873; seed 7: `main:Actor_action_step_ledge` at pass >= 36283; seed 10: `main:Actor_action_leap_sideways` at pass >= 22895; seed 12: `main:Actor_action_leap_sideways` at pass >= 28963; seed 15: `main:Actor_action_leap_sideways` at pass >= 32259; seed 23: `main:Actor_action_step_ledge` at pass >= 24566; seed 24: `main:Actor_action_leap_sideways` at pass >= 42354; seed 25: `main:Actor_action_leap_sideways` at pass >= 28530; seed 28: `main:Actor_action_step_ledge` at pass >= 28201; seed 31: `main:Actor_action_leap_sideways` at pass >= 27794; seed 32: `main:Actor_action_step_ledge` at pass >= 40562 | - |
| 4 | 32 (seeds 1-32) | - | - |
| 5 | 32 (seeds 1-32) | - | - |
| 6 | 32 (seeds 1-32) | - | - |
| 7 | 32 (seeds 1-32) | - | - |
| 8 | 31 (seeds 1-24, 26-32) | seed 25: `main:Actor_action_leap_sideways` at pass >= 28530 | - |
| 9 | 16 (seeds 2, 4, 11-12, 14-15, 17, 19-24, 26, 30, 32) | seed 1: `main:func_80046438` at pass >= 41795; seed 3: `main:func_80046438` at pass >= 5945; seed 5: `st1a:func_80116874` at pass >= 48222; seed 6: `main:Actor_action_leap_sideways` at pass >= 20026; seed 7: `st07:Title_step_intro_load` at pass >= 15118; seed 8: `st1a:func_80116874` at pass >= 23198; seed 9: `main:func_80046438` at pass >= 22121; seed 10: `main:Actor_action_leap_sideways` at pass >= 35889; seed 13: `main:func_80046438` at pass >= 8837; seed 16: `main:func_80046438` at pass >= 22218; seed 18: `main:Actor_action_leap_sideways` at pass >= 28281; seed 25: `main:Actor_action_leap_sideways` at pass >= 28530; seed 27: `st1a:func_80116874` at pass >= 20290; seed 28: `st07:Title_step_intro_load` at pass >= 21656; seed 29: `st00:Stg_turn_pick_weighted` at pass >= 48828; seed 31: `st1a:func_80116874` at pass >= 53756 | - |
| 10 | 32 (seeds 1-32) | - | - |
| 11 | 32 (seeds 1-32) | - | - |
| 12 | 32 (seeds 1-32) | - | - |
| 13 | 32 (seeds 1-32) | - | - |
| 14 | 1 (seeds 19) | seed 1: `main:func_8003354C` at pass >= 9390; seed 2: `main:func_8003354C` at pass >= 7116; seed 3: `main:func_8003354C` at pass >= 20772; seed 4: `main:func_8003354C` at pass >= 9158; seed 5: `main:func_8003354C` at pass >= 48055; seed 6: `main:func_8003354C` at pass >= 18562; seed 7: `main:func_8003354C` at pass >= 12753; seed 8: `main:func_8003354C` at pass >= 45529; seed 9: `main:func_8003354C` at pass >= 5763; seed 10: `main:func_8003354C` at pass >= 8834; seed 11: `main:func_8003354C` at pass >= 28669; seed 12: `main:func_8003354C` at pass >= 51045; seed 13: `main:func_8003354C` at pass >= 17661; seed 14: `main:func_8003354C` at pass >= 6595; seed 15: `main:func_8003354C` at pass >= 15923; seed 16: `main:func_8003354C` at pass >= 19191; seed 17: `main:func_8003354C` at pass >= 16593; seed 18: `main:func_8003354C` at pass >= 12931; seed 20: `main:func_8003354C` at pass >= 10566; seed 21: `main:func_8003354C` at pass >= 36841; seed 22: `main:func_8003354C` at pass >= 43899; seed 23: `main:func_8003354C` at pass >= 6559; seed 24: `main:func_8003354C` at pass >= 52762; seed 25: `main:func_8003354C` at pass >= 23443; seed 26: `main:func_8003354C` at pass >= 18162; seed 27: `main:func_8003354C` at pass >= 18294; seed 28: `main:func_8003354C` at pass >= 11020; seed 29: `main:func_8003354C` at pass >= 13245; seed 30: `main:func_8003354C` at pass >= 5720; seed 31: `main:func_8003354C` at pass >= 32087; seed 32: `main:func_8003354C` at pass >= 13593 | - |
| 15 | 32 (seeds 1-32) | - | - |
| 16 | 32 (seeds 1-32) | - | - |
| 17 | 32 (seeds 1-32) | - | - |
| 18 | 24 (seeds 1-2, 4-5, 7-9, 11, 13-14, 17-23, 26-32) | seed 3: `main:Actor_action_leap_sideways` at pass >= 48873; seed 6: `main:Actor_action_leap_sideways` at pass >= 19823; seed 10: `main:Actor_action_leap_sideways` at pass >= 22895; seed 12: `main:Actor_action_leap_sideways` at pass >= 28963; seed 15: `main:Actor_action_leap_sideways` at pass >= 32259; seed 16: `st12:func_80105DA0` at pass >= 40328; seed 24: `main:Actor_action_leap_sideways` at pass >= 42354; seed 25: `main:Actor_action_leap_sideways` at pass >= 28530 | - |
| 19 | 26 (seeds 1-6, 8-9, 11-17, 19, 21-27, 30-32) | seed 7: `main:Actor_action_step_ledge` at pass >= 24536; seed 10: `main:Actor_action_step_ledge` at pass >= 57094; seed 18: `main:Actor_action_step_ledge` at pass >= 40538; seed 20: `main:Actor_action_step_ledge` at pass >= 12812; seed 28: `main:Actor_action_step_ledge` at pass >= 28305; seed 29: `main:Actor_action_step_ledge` at pass >= 17265 | - |
| 20 | 0 (seeds none) | seed 1: `st14:Stg_watch_init` at pass >= 4925; seed 2: `st14:Stg_watch_init` at pass >= 4925; seed 3: `st14:Stg_watch_init` at pass >= 4925; seed 4: `st14:Stg_watch_init` at pass >= 4925; seed 5: `st14:Stg_watch_init` at pass >= 4925; seed 6: `st14:Stg_watch_init` at pass >= 4925; seed 7: `st14:Stg_watch_init` at pass >= 4925; seed 8: `st14:Stg_watch_init` at pass >= 4925; seed 9: `st14:Stg_watch_init` at pass >= 4925; seed 10: `st14:Stg_watch_init` at pass >= 4925; seed 11: `st14:Stg_watch_init` at pass >= 4925; seed 12: `st14:Stg_watch_init` at pass >= 4925; seed 13: `st14:Stg_watch_init` at pass >= 4925; seed 14: `st14:Stg_watch_init` at pass >= 4925; seed 15: `st14:Stg_watch_init` at pass >= 4925; seed 16: `st14:Stg_watch_init` at pass >= 4925; seed 17: `st14:Stg_watch_init` at pass >= 4925; seed 18: `st14:Stg_watch_init` at pass >= 4925; seed 19: `st14:Stg_watch_init` at pass >= 4925; seed 20: `st14:Stg_watch_init` at pass >= 4925; seed 21: `st14:Stg_watch_init` at pass >= 4925; seed 22: `st14:Stg_watch_init` at pass >= 4925; seed 23: `st14:Stg_watch_init` at pass >= 4925; seed 24: `st14:Stg_watch_init` at pass >= 4925; seed 25: `st14:Stg_watch_init` at pass >= 4925; seed 26: `st14:Stg_watch_init` at pass >= 4925; seed 27: `st14:Stg_watch_init` at pass >= 4925; seed 28: `st14:Stg_watch_init` at pass >= 4925; seed 29: `st14:Stg_watch_init` at pass >= 4925; seed 30: `st14:Stg_watch_init` at pass >= 4925; seed 31: `st14:Stg_watch_init` at pass >= 4925; seed 32: `st14:Stg_watch_init` at pass >= 4925 | - |
| 21 | 27 (seeds 1-5, 7-9, 11, 13-14, 16-24, 26-32) | seed 6: `main:Actor_action_leap_sideways` at pass >= 22252; seed 10: `main:Actor_action_leap_sideways` at pass >= 43029; seed 12: `main:Actor_action_leap_sideways` at pass >= 39791; seed 15: `main:Actor_action_leap_sideways` at pass >= 32259; seed 25: `main:Actor_action_leap_sideways` at pass >= 28530 | - |
| 22 | 32 (seeds 1-32) | - | - |
| 23 | 32 (seeds 1-32) | - | - |
| 24 | 31 (seeds 1-21, 23-32) | - | seed 22: pc-game: FAIL (killed by SIGABRT; last message: ps1: ps1_to_host: address 0x001d8190 is not in PS1 R |
| 25 | 0 (seeds none) | seed 1: `st19:Stg_entry_setup` at pass >= 4925; seed 2: `st19:Stg_entry_setup` at pass >= 4925; seed 3: `st19:Stg_entry_setup` at pass >= 4925; seed 4: `st19:Stg_entry_setup` at pass >= 4925; seed 5: `st19:Stg_entry_setup` at pass >= 4925; seed 6: `st19:Stg_entry_setup` at pass >= 4925; seed 7: `st19:Stg_entry_setup` at pass >= 4925; seed 8: `st19:Stg_entry_setup` at pass >= 4925; seed 9: `st19:Stg_entry_setup` at pass >= 4925; seed 10: `st19:Stg_entry_setup` at pass >= 4925; seed 11: `st19:Stg_entry_setup` at pass >= 4925; seed 12: `st19:Stg_entry_setup` at pass >= 4925; seed 13: `st19:Stg_entry_setup` at pass >= 4925; seed 14: `st19:Stg_entry_setup` at pass >= 4925; seed 15: `st19:Stg_entry_setup` at pass >= 4925; seed 16: `st19:Stg_entry_setup` at pass >= 4925; seed 17: `st19:Stg_entry_setup` at pass >= 4925; seed 18: `st19:Stg_entry_setup` at pass >= 4925; seed 19: `st19:Stg_entry_setup` at pass >= 4925; seed 20: `st19:Stg_entry_setup` at pass >= 4925; seed 21: `st19:Stg_entry_setup` at pass >= 4925; seed 22: `st19:Stg_entry_setup` at pass >= 4925; seed 23: `st19:Stg_entry_setup` at pass >= 4925; seed 24: `st19:Stg_entry_setup` at pass >= 4925; seed 25: `st19:Stg_entry_setup` at pass >= 4925; seed 26: `st19:Stg_entry_setup` at pass >= 4925; seed 27: `st19:Stg_entry_setup` at pass >= 4925; seed 28: `st19:Stg_entry_setup` at pass >= 4925; seed 29: `st19:Stg_entry_setup` at pass >= 4925; seed 30: `st19:Stg_entry_setup` at pass >= 4925; seed 31: `st19:Stg_entry_setup` at pass >= 4925; seed 32: `st19:Stg_entry_setup` at pass >= 4925 | - |
| 26 | 16 (seeds 1-2, 8-9, 11-14, 17, 19, 21, 23-24, 26, 28, 31) | seed 3: `main:Actor_action_step_ledge` at pass >= 5678; seed 4: `st1a:Stg_actor_init` at pass >= 10803; seed 5: `st1a:Stg_actor_init` at pass >= 21769; seed 6: `main:Actor_action_leap_sideways` at pass >= 20026; seed 7: `st1a:Stg_actor_init` at pass >= 13307; seed 10: `main:Actor_action_leap_sideways` at pass >= 22895; seed 15: `st1a:MainGate_setup_area_1_intro` at pass >= 35795; seed 16: `st1a:Stg_actor_init` at pass >= 36603; seed 18: `st1a:Stg_actor_init` at pass >= 12914; seed 20: `st1a:Stg_actor_init` at pass >= 10392; seed 22: `st1a:MainGate_setup_area_1_intro` at pass >= 11004; seed 25: `st1a:Stg_actor_init` at pass >= 5600; seed 27: `st1a:func_8010E6A8` at pass >= 33396; seed 29: `st1a:func_8010E6A8` at pass >= 19832; seed 30: `st1a:MainGate_setup_area_1_intro` at pass >= 5720; seed 32: `st1a:Stg_actor_init` at pass >= 36073 | - |
| 27 | 25 (seeds 1-2, 4, 6-11, 13-14, 17-23, 26-32) | seed 3: `main:Actor_action_leap_sideways` at pass >= 48873; seed 5: `main:Actor_action_step_ledge` at pass >= 13282; seed 12: `main:Actor_action_leap_sideways` at pass >= 28963; seed 15: `main:Actor_action_leap_sideways` at pass >= 32259; seed 16: `main:Actor_action_step_ledge` at pass >= 8501; seed 24: `main:Actor_action_leap_sideways` at pass >= 42354; seed 25: `main:Actor_action_leap_sideways` at pass >= 28530 | - |
| 28 | 31 (seeds 1-17, 19-32) | - | seed 18: pc-game: FAIL (killed by SIGABRT; last message: ps1: ps1_to_host: address 0x001d8190 is not in PS1 R |
| 29 | 0 (seeds none) | seed 1: `main:Actor_action_step_ledge` at pass >= 15716; seed 2: `st1d:func_8010B988` at pass >= 12643; seed 3: `st1d:func_8010B988` at pass >= 8090; seed 4: `st1d:func_8010B988` at pass >= 37183; seed 5: `st1d:func_8010B988` at pass >= 17555; seed 6: `main:Actor_action_step_ledge` at pass >= 9045; seed 7: `st1d:func_8010B988` at pass >= 8137; seed 8: `st1d:func_8010B988` at pass >= 23444; seed 9: `st1d:func_8010B988` at pass >= 5763; seed 10: `main:Actor_action_step_ledge` at pass >= 8408; seed 11: `st1d:func_8010B988` at pass >= 16048; seed 12: `st1d:func_8010B988` at pass >= 12648; seed 13: `st1d:func_8010B988` at pass >= 18110; seed 14: `st1d:func_8010B988` at pass >= 14952; seed 15: `st1d:func_8010B988` at pass >= 11653; seed 16: `main:Actor_action_step_ledge` at pass >= 20274; seed 17: `st1d:func_8010B988` at pass >= 28259; seed 18: `main:Actor_action_step_ledge` at pass >= 25130; seed 19: `st1d:func_8010B988` at pass >= 15285; seed 20: `st1d:func_8010B988` at pass >= 16367; seed 21: `st1d:func_8010B988` at pass >= 9559; seed 22: `st1d:func_8010B988` at pass >= 8240; seed 23: `st1d:func_8010B988` at pass >= 41751; seed 24: `st1d:func_8010B988` at pass >= 28786; seed 25: `main:Actor_action_step_ledge` at pass >= 11099; seed 26: `st1d:func_8010B988` at pass >= 13924; seed 27: `st1d:func_8010B988` at pass >= 17694; seed 28: `st1d:func_8010B988` at pass >= 13632; seed 29: `st1d:func_8010B988` at pass >= 8057; seed 30: `st1d:func_8010B988` at pass >= 8100; seed 31: `st1d:func_8010B988` at pass >= 30633; seed 32: `main:Actor_action_step_ledge` at pass >= 8526 | - |
| 30 | 31 (seeds 1-17, 19-32) | - | seed 18: pc-game: FAIL (killed by SIGABRT; last message: ps1: ps1_to_host: address 0x001d8190 is not in PS1 R |

## The run

`tools/pc/walk_farm.py -v` (r1 of `m7-farmwalk1`), all 30 stages x seeds 1-32 at 60,000 frames: 960 one-core jobs in one `farm map` (one group), **383 s wall** after the
30 stage cards were made here (about 3 s each). The jobs ran on chris-box 678, big-box 96, aramis-farm 68, white-box 62, dl360 56; the longest walk took 50.6 s,
the largest peak was 7.3 MB (`--mem` 512M). The program (15 MB) and the disc image (499 MB) went to the share once and to chris-box's copy (the second run found
both there). The tree is master `5587bb0f`'s merge base plus lane3 (the walk tools of `decomp` `feee96c3`, i.e. `m7-sweep78`, are merged in; the later conversions of `decomp` are not).
Results of every walk: `build/pc/walkfarm/last.json` (local, not committed).

### Same stage and seed give the same walk (the check of item 3)

- **Farm against this machine, same binary** (`tools/pc/swalk.sh N SEED 60000 300` here, then the farm's record): 17 walks, **0 mismatches** in the kind, the stop
  function, the stop unit and the last scripted input (`last_pass`): s1x1, s2x32, s13x7 (reached 59945 / 59999 / 59894); s9x1 (`func_80046438` at 41795), s9x5
  (`st1a:func_80116874` 48222), s3x3 (`Actor_action_leap_sideways` 48873), s3x7 (`Actor_action_step_ledge` 36283), s14x5 (`func_8003354C` 48055), s18x16 (`st12:func_80105DA0` 40328),
  s20x1 (`st14:Stg_watch_init` 4925), s25x1 (`st19:Stg_entry_setup` 4925), s26x4 (`st1a:Stg_actor_init` 10803), s26x27 (`st1a:func_8010E6A8` 33396), s29x2
  (`st1d:func_8010B988` 12643); and the three FAILs below (6557, 55453, 55453, the same message). A first smoke run (4 walks) had shown the farm's `timeout` printing "dumped core"
  into the output of an aborting walk (a stop became a FAIL); the job script now drops that line (`ulimit -c 0` was set; the notice comes from `timeout`, not a core file).
- **Against coder2's local sweeps** (`m7-sweep78`, `m7-sweep79` reports): not comparable one to one, because the trees differ: their `decomp` tip `d985bae1` already had
  `Stg_entry_setup`, `Actor_action_leap_sideways`, `Actor_action_step_ledge`, `func_80046438`, `func_8010036C`, `func_80103FAC`, `func_8010B988` and `func_8003354C` converted (the swarm and lane
  merges; master and lane3 do not have them yet), and this tree has `st09:func_80105870` and `func_801088B0` converted (m7-stops9) where theirs has not. The pieces that the two trees share agree:
  stage 29 seeds 5, 7, 8 stop first at `st1d:func_8010B988` (theirs: stage 29 seeds 5-8 stop there, the chain `func_8010B988` -> `func_8003354C` -> `func_8010E384`; seed 6 stops
  here earlier, at `Actor_action_step_ledge`, which their tree has converted); stages 1-8, 10-13, 15-19, 21-24, 27, 28, 30 (their 26 stages x seeds 5-8): all four seeds reach 60,000 frames
  here except where one of the functions above is still asm (13 of 104 not reached here against their 4, every one of the 13 a function they had converted: `Actor_action_step_ledge` x4,
  `Actor_action_leap_sideways` x2, `Stg_entry_setup` x4, `func_8010B988` x3). **No mismatch that the tree does not explain.** A strict comparison needs the same tree: re-run the 7-minute
  farm run after `decomp` is merged (see Claims).

## Findings

1. **Three walks FAIL, one defect** (`ps1: ps1_to_host: address 0x001d8190 is not in PS1 RAM (KSEG0/KSEG1) or the scratchpad`, SIGABRT): stage 24 seed 22 (last input at pass 6557),
   stage 28 seed 18 and stage 30 seed 18 (both at 55453; the same state). Backtrace (gdb, s24x22): `ps1_to_host` <- `func_8001AEF0` (`src/main/game_80017618.c:1902`,
   `rev = PS1_P(u8, s->reverb);`, the sound set-up) <- `func_8001A110` <- `func_80011C90`. `0x001D8190` is a KUSEG address: on the PS1 the low 2 MB of KUSEG alias the RAM, so the real
   machine reads it; `ps1_to_host` accepts only KSEG0/KSEG1 and the scratchpad. Either `ps1_to_host` should accept the KUSEG alias or the reverb pointer is a stale value the
   game never reads on the PS1 (to be decided from the asm: `s->reverb`). Not converted or fixed here (a runtime contract, not a path stop). Replay:
   `tools/pc/swalk.sh 24 22 60000 300` (the stage 24 card is the one of `ssweep.sh`).
2. **Stages 14, 20 and 25 are single-stop stages on this tree**: stage 14 (31 of 32 seeds) stops at `main:func_8003354C` by pass 52,762 at the latest, stage 20 (all 32) at
   `st14:Stg_watch_init` at pass 4925, stage 25 (all 32) at `st19:Stg_entry_setup` at pass 4925: the first thing the stage does after Continue. Behind them the stages are unwalked.
3. Stage 9 walks (32 seeds) end in five different functions (`main:func_80046438`, `Actor_action_leap_sideways`, `st1a:func_80116874`, `st07:Title_step_intro_load`, `st00:Stg_turn_pick_weighted`; 16 reach 60,000):
   the stage links to the other stage overlays through its doors, so a walk there reaches `st1a`, `st07` and `st00` code.

## Claims: the ranked stops for the path lanes (not converted here)

`INCLUDE_ASM` still present (asm) or gone (C) on the other lanes' tips today (`git grep` on the branch): `decomp` `0b8ab55c`, `lane4` `64649fd0`, `swfix` `ceec6ebd`,
`lane6` `6607c2fd`, `match` `88aa7b62`. "C on decomp" means a plain C or FUNCTIONAL-without-asm-line definition; those stops disappear once decomp is merged.

| rank | walks | stop | size | state on other branches |
|---|---|---|---|---|
| 1 | 32 | `st14:Stg_watch_init` | 248 B | asm everywhere (stage 20, all seeds, pass 4925): **open** |
| 2 | 32 | `st19:Stg_entry_setup` | 436 B | C on decomp and match; asm on lane4, swfix, lane6 |
| 3 | 31 | `main:func_8003354C` | 76 B | C on decomp (`10eb87c1`); asm elsewhere |
| 4 | 31 | `main:Actor_action_leap_sideways` | 644 B | C on decomp and match |
| 5 | 25 | `st1d:func_8010B988` | 356 B | C on decomp (`13126f0a`) |
| 6 | 20 | `main:Actor_action_step_ledge` | 864 B | C on decomp |
| 7 | 8 | `st1a:Stg_actor_init` | 300 B | asm everywhere: **open** (stage 26) |
| 8 | 5 | `main:func_80046438` | 400 B | C on decomp and match |
| 9 | 4 | `st1a:func_80116874` | 316 B | asm everywhere: **open** (stage 9) |
| 10 | 3 | `st1a:MainGate_setup_area_1_intro` | 456 B | asm everywhere: **open** (stage 26) |
| 11 | 2 | `st07:Title_step_intro_load` | 556 B | C on decomp and match |
| 12 | 2 | `st1a:func_8010E6A8` | 828 B | asm everywhere: **open** (stage 26) |
| 13 | 1 | `st00:Stg_turn_pick_weighted` | 204 B | C on decomp and match |
| 14 | 1 | `st12:func_80105DA0` | 472 B | asm everywhere: **open** (stage 18, seed 16) |

Open on every branch: `st14:Stg_watch_init`, `st1a:Stg_actor_init`, `st1a:func_80116874`, `st1a:MainGate_setup_area_1_intro`, `st1a:func_8010E6A8`, `st12:func_80105DA0` (the `st1a` four are one overlay: stages 9 and 26).
Next: merge `decomp` into master, merge master here, and re-run `tools/pc/walk_farm.py` (about 7 minutes of farm time): the ranked table then shows the stops behind the converted ones.
