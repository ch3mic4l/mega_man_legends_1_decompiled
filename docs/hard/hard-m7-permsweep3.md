# Third FUNCTIONAL permuter sweep

Pool at `4759dfa0c976d56737ba12603f15f5f9b314473f`. The corrected permsweep2 ledger has 223 functions, with 82 excluded and 141 admitted at that sweep’s closeout. Four searches finished there. The present brief also excludes F170, which appears in the 69-row ruling census. This leaves 136 rows (142,260 expected bytes). F210 remains eligible.

## Prepared starting forms

The linked figures come from each retained seed’s `linked.txt`. Each SHA-256 identifies its `seed-body.c` under the permsweep2 scratch directory.

| ID | Unit and function | Bytes | Seed | Linked lines / score | Seed SHA-256 |
|---|---|---:|---|---:|---|
| F237 | `st1d/text:St1d_step_damage_dispatch` | 1304 | hard-m7-fnlstage11-variants.md ### byte-threshold-local (2 recorded lines) | 2 / 120 | `2da6097b9a0d22a7192c4591abebfa844bcddd63a87100a0293a2d64a5d1371c` |
| F179 | `st0b/text_80101270:Stg_update_multi_part_actor` | 2076 | hard-m7-nearpass1-variants.md ### held-brightness-reproduction (2 recorded lines) | 2 / 10 | `97cf9a5520483e8a89ae1f3f715717dfab85234c6797d58bd5fe4cd1756e2f91` |
| F246 | `shl_0d/text:Shl_append_beam_segments` | 776 | hard-m7-fnlstage11-variants.md ### separate-loop-endpoints (4 recorded lines) | 4 / 210 | `d475aae28fbc614777ad6aae069681598379e1c6640af9abc76521ec9e96d97f` |
| F148 | `st05/text_8011A194:Stg_landing_sequence_step` | 792 | nearpass1 shared-height-helper | 4 / 70 | `1f81bbf9ca0541b138a1ec424c83965c7e2f17fb1dbd80c67ffffca962e0024d` |

the 4 permsweep2 prepared seeds were not searched: the MJS worker takes no prepared-seed input; tooling item carried to the orchestrator

## Search results

The score is the permuter’s best score. The seed column identifies the source the worker actually compiled.

| ID | Unit and function | Bytes | Seed | MJS job | Best score | Result |
|---|---|---:|---|---|---:|---|
| F237 | `st1d/text:St1d_step_damage_dispatch` | 1304 | committed FUNCTIONAL | 261202-025201-dbeafd | 4030 | remains FUNCTIONAL |
| F179 | `st0b/text_80101270:Stg_update_multi_part_actor` | 2076 | committed FUNCTIONAL | 261202-025132-0af610 | 50 | remains FUNCTIONAL |
| F246 | `shl_0d/text:Shl_append_beam_segments` | 776 | committed FUNCTIONAL | 261202-025103-fa7722 | 136 | remains FUNCTIONAL |
| F148 | `st05/text_8011A194:Stg_landing_sequence_step` | 792 | committed FUNCTIONAL | 261202-025049-3223a3 | 235 | remains FUNCTIONAL |

### First four submissions

```sh
.venv/bin/python tools/mjs/run.py 463fd51ab3549b316de16cb23c745755da66353d -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-463fd51ab3549b316de16cb23c745755da66353d-acb27a3d66095a2d -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-acb27a3d66095a2d
.venv/bin/python tools/mjs/run.py 463fd51ab3549b316de16cb23c745755da66353d -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-463fd51ab3549b316de16cb23c745755da66353d-a04e623581170d88 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-a04e623581170d88
.venv/bin/python tools/mjs/run.py 463fd51ab3549b316de16cb23c745755da66353d -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-463fd51ab3549b316de16cb23c745755da66353d-bb76bcdb18409d8e -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-bb76bcdb18409d8e
.venv/bin/python tools/mjs/run.py 463fd51ab3549b316de16cb23c745755da66353d -d -c 8 -m 12G -t 1799 -n mml-permute --key mml-pm-463fd51ab3549b316de16cb23c745755da66353d-a04daa4514185e27 -- .venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/pf-a04daa4514185e27
```
