# m7-sweep73 (decomp lane, r1): hard log

Range base `19f221e9`. The re-sweep's next stops, then a sweep again. `tools/permute_farm.py` is not on this base: `build/permute_farm.py` from `ebf2973a`.

## Done

| function | bytes | tier | note |
|---|---|---|---|
| `st06:Stg_entry_setup` (was `func_8010051C`) | 412 | MATCHING | the family skeleton (st10's `Stg_entry_setup`); matched on the second try (the second read of `D_800C1B61` is its own local, `rec`, as st10's) |
| `st13:func_80105088` | 1,216 | FUNCTIONAL | the same code as `st00:func_80111810` (identical asm under masking of the relocations; its data 0x9850 below st00's). `StgWatch` / `STG_EDGE` moved to `include/ovl/stgwatch.h`; the st00 functest now runs both units (`run_unit`, 92 checks, 50,000 seeded cases per unit; the unit's data address is st00's minus `g_shift`). Hand mutants of the st13 body caught: `dx <= w`, `dz` from `w`, the 0xE0 class's copy swapped, key `==`, `w[1] = e + 0xC`, `D_80118C9D != 0`, `f08 = 1`, the last copy from the wrong word, the player's x shift. Permuter (`permute_farm`, 6 min, 8 cores): base score ~4650, best 2520 (a restructure that does not read better); not pursued |
| `st06:func_8010130C` | 356 | MATCHING | takes the record in `a0` (its one caller now passes it, no unset local). The words +0xA4, +0x24, +0x28 of the record are reached through a byte-offset cast (tagged PS1-layout): the member form lets cc1 hoist the +0xA4 store above the `D_800BC7F0` store and load both words first (12 differing lines) |
| `st06:func_8011320C`, `st06:func_8010ECE8` | 260 / 260 | MATCHING | one body, two units (table `D_80125404` / `D_801251F0`, radius 0x50 / 0x30): the record step; `fAC` is read into a `u8` local (the field is loaded signed otherwise; formlint: 2 differing lines for `u32`/`s32`) |

Not mine (as the task said): `st14:func_801011D4` (the swarm's working tree has it modified) and `st1d:Subcity_step_spawn_nodes_or_facing_tint` (swarm claim `st1d-text_801108AC`); the families `st09:func_80119A5C`, `st1a:func_80125840` (coder3).

## The re-sweep (`ssweep.sh N`, 20,000 frames, forged cards)

| stage | result |
|---|---|
| 6 | was `st06:func_8010051C`; then `func_8010130C`, `func_8011320C`, `func_8010ECE8` in turn; now **20,000 frames reached** |
| 19 | was `st13:func_80105088`; now **20,000 frames reached** |
| 9 | still `st09:func_80119A5C` (756 B, family, coder3) |
| 18 | still the forged-card abort (`docs/hard-m7-sweep72.md`) |
| 20 | still `st14:func_801011D4` (248 B, swarm) |
| 26 | still `st1a:func_80125840` (756 B, family, coder3) |
| 29 | still `st1d:Subcity_step_spawn_nodes_or_facing_tint` (228 B, swarm) |

Next stops: the swarm's two (`st14:func_801011D4`, `st1d:Subcity_step_spawn_nodes_or_facing_tint`) and coder3's two families; after them a new sweep of stages 1..30 (this task re-ran only the stages whose stop moved).
