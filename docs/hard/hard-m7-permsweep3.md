# Third FUNCTIONAL permuter sweep

Pool at `4759dfa0c976d56737ba12603f15f5f9b314473f`. The corrected permsweep2 ledger has 223 functions, with 82 excluded and 141 admitted at that sweep’s closeout. Four searches finished there. The present brief also excludes F170, which appears in the 69-row ruling census. This leaves 136 rows (142,260 expected bytes). F210 remains eligible.

## Prepared starting forms

The linked figures come from each retained seed’s `linked.txt`. Each SHA-256 identifies its `seed-body.c` under the permsweep2 scratch directory.

| ID | Unit and function | Bytes | Seed | Linked lines / score | Seed SHA-256 |
|---|---|---:|---|---:|---|
| F237 | `st1d/stage_entry_and_path_actor:St1d_step_damage_dispatch` | 1304 | hard-m7-fnlstage11-variants.md ### byte-threshold-local (2 recorded lines) | 2 / 120 | `2da6097b9a0d22a7192c4591abebfa844bcddd63a87100a0293a2d64a5d1371c` |
| F179 | `st0b/scene_and_near_actors:Stg_update_multi_part_actor` | 2076 | hard-m7-nearpass1-variants.md ### held-brightness-reproduction (2 recorded lines) | 2 / 10 | `97cf9a5520483e8a89ae1f3f715717dfab85234c6797d58bd5fe4cd1756e2f91` |
| F246 | `shl_0d/segmented_beam:Shl_append_beam_segments` | 776 | hard-m7-fnlstage11-variants.md ### separate-loop-endpoints (4 recorded lines) | 4 / 210 | `d475aae28fbc614777ad6aae069681598379e1c6640af9abc76521ec9e96d97f` |
| F148 | `st05/stage_objects:Stg_landing_sequence_step` | 792 | nearpass1 shared-height-helper | 4 / 70 | `1f81bbf9ca0541b138a1ec424c83965c7e2f17fb1dbd80c67ffffca962e0024d` |

the 4 permsweep2 prepared seeds were not searched: the MJS worker takes no prepared-seed input; tooling item carried to the orchestrator

## Search results

The score is the permuter’s best score. The seed column identifies the source the worker actually compiled.

| ID | Unit and function | Bytes | Seed | MJS job | Best score | Result |
|---|---|---:|---|---|---:|---|
| F237 | `st1d/stage_entry_and_path_actor:St1d_step_damage_dispatch` | 1304 | committed FUNCTIONAL | 261202-025201-dbeafd | 4030 | remains FUNCTIONAL |
| F179 | `st0b/scene_and_near_actors:Stg_update_multi_part_actor` | 2076 | committed FUNCTIONAL | 261202-025132-0af610 | 50 | remains FUNCTIONAL |
| F246 | `shl_0d/segmented_beam:Shl_append_beam_segments` | 776 | committed FUNCTIONAL | 261202-025103-fa7722 | 136 | remains FUNCTIONAL |
| F148 | `st05/stage_objects:Stg_landing_sequence_step` | 792 | committed FUNCTIONAL | 261202-025049-3223a3 | 235 | remains FUNCTIONAL |
| F235 | `st1a/terminal_messages:Stg_player_in_box` | 104 | committed FUNCTIONAL | 261202-035306-93004a | 150 | remains FUNCTIONAL |
| F115 | `main/pool_bearing:func_80031D5C` | 112 | committed FUNCTIONAL | 261202-035300-1ddb13 | 30 | remains FUNCTIONAL |
| F022 | `main/cd_loader:Cd_read_buffer_start` | 228 | committed FUNCTIONAL | 261202-035338-527dcf | 420 | remains FUNCTIONAL |
| F098 | `main/start_menu:Start_pair_digits_draw` | 236 | committed FUNCTIONAL | 261202-035410-e0e7e5 | 1567 | remains FUNCTIONAL |
| F097 | `main/start_menu:Start_strip_digits_draw` | 240 | committed FUNCTIONAL | 261202-045447-da96e4 | unavailable | timed out (exit 124), lowest logged score 1462, no result package |
| F176 | `st0a/woods_boss:Stg_launch_from_third_point` | 260 | committed FUNCTIONAL | 261202-045456-568700 | 30 | remains FUNCTIONAL, no improvement |
| F188 | `st0c/turning_and_leashed_actors:Stg_launch_from_third_point` | 260 | committed FUNCTIONAL | 261202-045546-a47efa | 35 | remains FUNCTIONAL, no improvement |
| F196 | `st10/npcs_and_shooters:Stg_launch_from_third_point` | 260 | committed FUNCTIONAL | 261202-045608-64e0b8 | 35 | remains FUNCTIONAL, no improvement |
| F198 | `st11/npcs_and_shooters:Stg_launch_from_third_point` | 260 | committed FUNCTIONAL | 261202-053606-8b7a66 | 30 | no improvement |
| F016 | `main/cd_loader:Fade_draw_overlay` | 268 | committed FUNCTIONAL | 261202-053708-5b098c | 30 | remains FUNCTIONAL |
| F213 | `st17/orbit_actor:St17_cursor_effect_start` | 280 | committed FUNCTIONAL | 261202-053559-5841d9 | unavailable | worker killed during shutdown, exit 2, lowest logged score 119 |
| F228 | `st1a/boss_and_shots:St1a_step_spinning_fade` | 300 | committed FUNCTIONAL | 261202-053638-8f92a4 | 1257 | remains FUNCTIONAL |

### First four submissions

```sh
.venv/bin/python tools/mjs/run.py 463fd51ab3549b316de16cb23c745755da66353d -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-463fd51ab3549b316de16cb23c745755da66353d-acb27a3d66095a2d -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-acb27a3d66095a2d
.venv/bin/python tools/mjs/run.py 463fd51ab3549b316de16cb23c745755da66353d -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-463fd51ab3549b316de16cb23c745755da66353d-a04e623581170d88 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-a04e623581170d88
.venv/bin/python tools/mjs/run.py 463fd51ab3549b316de16cb23c745755da66353d -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-463fd51ab3549b316de16cb23c745755da66353d-bb76bcdb18409d8e -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-bb76bcdb18409d8e
.venv/bin/python tools/mjs/run.py 463fd51ab3549b316de16cb23c745755da66353d -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-463fd51ab3549b316de16cb23c745755da66353d-a04daa4514185e27 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-a04daa4514185e27
```

### Second batch submissions

```sh
.venv/bin/python tools/mjs/run.py c900541e8b3fee67792cdd35eb00c7b1ceaad190 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-c900541e8b3fee67792cdd35eb00c7b1ceaad190-3022e600e2496258 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-3022e600e2496258
.venv/bin/python tools/mjs/run.py c900541e8b3fee67792cdd35eb00c7b1ceaad190 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-c900541e8b3fee67792cdd35eb00c7b1ceaad190-94f2e3b6fa72f231 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-94f2e3b6fa72f231
.venv/bin/python tools/mjs/run.py c900541e8b3fee67792cdd35eb00c7b1ceaad190 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-c900541e8b3fee67792cdd35eb00c7b1ceaad190-e4582f89fb961223 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-e4582f89fb961223
.venv/bin/python tools/mjs/run.py c900541e8b3fee67792cdd35eb00c7b1ceaad190 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-c900541e8b3fee67792cdd35eb00c7b1ceaad190-f274965054638f65 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-f274965054638f65
```

### Third batch submissions

```sh
.venv/bin/python tools/mjs/run.py 20c3a77b21b8954f3697783298e239478d20a0e5 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-20c3a77b21b8954f3697783298e239478d20a0e5-95040a62b8ee8e93 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-95040a62b8ee8e93
.venv/bin/python tools/mjs/run.py 20c3a77b21b8954f3697783298e239478d20a0e5 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-20c3a77b21b8954f3697783298e239478d20a0e5-7e2abd389c7407ca -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-7e2abd389c7407ca
.venv/bin/python tools/mjs/run.py 20c3a77b21b8954f3697783298e239478d20a0e5 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-20c3a77b21b8954f3697783298e239478d20a0e5-470893467d4748d1 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-470893467d4748d1
.venv/bin/python tools/mjs/run.py 20c3a77b21b8954f3697783298e239478d20a0e5 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-20c3a77b21b8954f3697783298e239478d20a0e5-09e288a8d64d5f87 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-09e288a8d64d5f87
```

### Fourth batch submissions

```sh
.venv/bin/python tools/mjs/run.py 163612916c87b8b748f761c6009eb134ffe70754 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-163612916c87b8b748f761c6009eb134ffe70754-fde84294e711738b -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-fde84294e711738b
.venv/bin/python tools/mjs/run.py 163612916c87b8b748f761c6009eb134ffe70754 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-163612916c87b8b748f761c6009eb134ffe70754-0fbaa95c1cc24265 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-0fbaa95c1cc24265
.venv/bin/python tools/mjs/run.py 163612916c87b8b748f761c6009eb134ffe70754 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-163612916c87b8b748f761c6009eb134ffe70754-b1eb38dd73011bb6 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-b1eb38dd73011bb6
.venv/bin/python tools/mjs/run.py 163612916c87b8b748f761c6009eb134ffe70754 -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-163612916c87b8b748f761c6009eb134ffe70754-bcdca7a6a6608cfa -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-bcdca7a6a6608cfa
```

## Next sweep

Resume the smallest unsearched rows with F126 and F127 (312 bytes each), F006 (324 bytes) and F125 (360 bytes). The report lists all 120 deferred rows. Recover F097 and F213 with enough time for shutdown and collection. The four prepared seeds still need worker input support.
