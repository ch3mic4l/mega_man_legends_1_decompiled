# m7-sweep67 (decomp lane, r1): the forged-stage re-sweep and the next overlay stops

Six functions MATCHING (no FUNCTIONAL, no new functest), each on the first or second draft from the family recipes:

| function | size | notes |
|---|---|---|
| `st04:Stg_entry_setup` (was `func_80100268`) | 484 B | the set-up of the selected entry, `func_80022FD4` list first; entry 0 sets `D_8010AABB` and `D_8010AAA2`; the player pointer (`PL_WORK`) is taken before the 0x4C store and used after the calls (`s1`) |
| `st0b:Stg_anim_start` (was `func_80116340`) | 156 B | the animation start in the st15/st05 form (`ticks_shown = 0` before the `entry_ticks` store, the duration in a local); the plain st16 order gives 168 B. `ticks` is `u32` (formlint) |
| `st1d:Subcity_step_spawn_rows_or_facing_tint` | 164 B | a stage object's per-frame step; the colour is chosen by an `if`/`else` that stores `f40` in each arm, with the arms in this order (the `?:` form and a `color` local both keep a constant in a register: 11 differing lines); the `(u16)` cast is needed (formlint NEEDED, 1 differing line) |
| `st17:Stg_anim_palette_step` (was `func_801144B4`) | 500 B | the st0b `func_80116444` code with st17's tables, matched at once |
| `st08:Stg_entry_setup` (was `func_80100384`) | 500 B | a `switch` on the entry (case 0, case 4, default); the file's scalar `D_800C1B62` declaration moved up for it |
| `st0c:Stg_entry_setup` (was `func_80100C18`) | 464 B | sweep66's 3-line miss: the player pointer is taken **after the 0x48 store and before the 0x4C store** (not at the top, not before the 0x48 store): then it sits in `v1`, the rest follows; and the `Sce_flag_test(0x1A)` arms are `== 0 ? 0 : 1` in that order |

## Names (m7-sweep67 naming pass, `docs/naming.md`)
- `Stg_anim_start` takes the st0b copy (eleven MATCHING copies; the rule in the sweep66 r3 review).
- `Stg_anim_palette_step`: the palette step next to each animation start. The asm of its 16 copies (one per overlay) is identical under masking; eight are MATCHING C and renamed together (st00 st0b st0d st14 st15 st16 st17 st1a).
- `Stg_entry_setup`: the 21 MATCHING copies of the entry set-up in 21 overlays, renamed in one `[sym]` commit. Their bodies differ by the entry-specific side effects, so the name says only the common skeleton; the sweep66 r3 note that kept the set-ups unnamed gave the screen being unknown as the reason, which stays true and is said in the naming row.

## The sweep (`ssweep.sh N`, 20,000 frames, own log, on master `792bb655`; the stages in the second block re-run on the final tree)

| stage | previous stop | stop on `792bb655` |
|---|---|---|
| 1 3 5 7 10 13 15 17 21 22 24 25 28 30 | none | none ("frames 20000 reached") |
| 2 | `st02:func_80101CC0` | `st02:func_80101CC0` (792 B, mml-coder5's file) |
| 4 | `st04:func_80100268` (484 B) | `st04:func_80100268` |
| 6 | aborts | SIGABRT: `ps1: VectorNormal: the sum of squares is zero (the original does not return)` (not a missing function) |
| 8 | `st08:func_80100384` | `st08:func_80100384` |
| 9 | `st09:Stg_entry_setup` | `st09:Stg_entry_setup` (604 B) |
| 11 | `st0b:Stg_anim_start` | `st0b:func_80116340` (156 B) |
| 12 | `st0c:func_80100C18` | `st0c:func_80100C18` |
| 14 | `st0e:func_8010148C` | `st0e:func_8010148C` (1,080 B) |
| 16 | `st10:Stg_entry_setup` | `st10:Stg_entry_setup` (860 B) |
| 18 | aborts | SIGABRT: `pc_ps1_fn: R4: 0x20001300 is not a function entry` |
| 19 | `st13:func_80105F14` | `st13:func_80105F14` (820 B) |
| 20 | `st14:func_801044F8` | `st14:func_801044F8` (756 B) |
| 23 | `st17:func_801144B4` | `st17:func_801144B4` |
| 26 | `st1a:Stg_entry_setup` | `st1a:Stg_entry_setup` (532 B) |
| 27 | `st1b:func_80100818` | `st1b:func_80100818` (520 B) |
| 29 | `st1d:Subcity_step_spawn_rows_or_facing_tint` | `st1d:Subcity_step_spawn_rows_or_facing_tint` |

Stages 1..30 not listed ran to 20,000 frames. After the six conversions (the final tree):

| stage | old stop | new stop |
|---|---|---|
| 4 | `st04:func_80100268` | `st04:func_80102358` (444 B) |
| 8 | `st08:func_80100384` | `st08:func_80111644` (156 B; an `INCLUDE_ASM` copy of `Stg_anim_start`: it takes the name when it is C) |
| 11 | `st0b:func_80116340` | none in 20,000 frames |
| 12 | `st0c:func_80100C18` | none in 20,000 frames |
| 23 | `st17:func_801144B4` | none in 20,000 frames |
| 29 | `st1d:Subcity_step_spawn_rows_or_facing_tint` | `st1d:func_801113A4` (936 B) |

None of the stops is on the swarm list (`.team/wave27/funcs-on-swarm.txt`, checked for every function named below). Next, smallest first: `st08:func_80111644` (156), `st04:func_80102358` (444), `st1b:func_80100818` (520), `st1a:Stg_entry_setup` (532), `st09:Stg_entry_setup` (604), `st14:func_801044F8` (756), `st13:func_80105F14` (820, mml-coder's file), `st10:Stg_entry_setup` (860), `st1d:func_801113A4` (936), `st0e:func_8010148C` (1,080), `st02:func_80101CC0` (792, mml-coder5's file).
