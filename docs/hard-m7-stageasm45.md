# m7-stageasm45 r1: st14/st03/st02 FUNCTIONAL retries

Merge/range base: `894fd00b0` (master `6973f0582b1c3dba1f9a08f648b7d6149aef2693`). The conflict-free merge changed only claims; merge-tree `make check` and `make pc-check` passed before the merge commit and before follow-up work.

## Step 0: inventory before code changes

All 58 FUNCTIONAL functions were measured with `tools/diff.py FUNC --unit UNIT --nonmatching` at the unchanged overlay -G0; C symbol extents were measured in the resulting nonmatching object against the expected symbol. Counts are strict tool line counts, including unresolved relocation spellings. The two plain ASM entries are listed separately. Family ownership comes from `tools/dupes.py --list` and its normalized family inventory (`tools/families.py --json`). Own st1a/st1d copies do not exclude a function. Historical device exclusions refer to prior matching forms, not permission to restore them. Shared-entry architectural blockers are excluded because the documented remedy requires an entry/split policy decision outside this task.

3 eligible; 55 FUNCTIONAL excluded; 2 never-touch ASM entries.

| Overlay / function | Start lines | C / expected B | Form | Eligibility / evidence |
|---|---:|---:|---|---|
| st02 `func_80100524` | 38 | 360 / 360 | FUNCTIONAL | excluded: fake scalar/overlapping address view (`hard-m7-smallasm2.md:33`, `hard-m7-swarm31.md:9`) |
| st02 `func_80100694` | 16 | 148 / 148 | FUNCTIONAL | excluded: parked constant D4 (`hard-m7-devsweep2.md:37`) |
| st02 `func_80100B6C` | 0 | 292 / 292 | FUNCTIONAL | excluded: store-order device (`hard-m7-devsweep2.md:327`) |
| st02 `func_80100F88` | 37 | 328 / 332 | FUNCTIONAL | excluded: parked mask / store view (`hard-m7-sweep88.md:18`, `hard-m7-sw29.md:20`) |
| st02 `func_801018DC` | 14 | 256 / 256 | FUNCTIONAL | excluded: parked constant D4 (`hard-m7-devsweep2.md:38`) |
| st02 `func_80101CC0` | 28 | 792 / 792 | FUNCTIONAL | excluded: parked constant / isolated frame local (`hard-m7-devsweep2.md:39,682`) |
| st02 `func_80102ADC` | 65 | 396 / 360 | FUNCTIONAL | excluded: fake overlapping address view (`hard-m7-smallasm2.md:33`) |
| st02 `func_8010348C` | 69 | 396 / 360 | FUNCTIONAL | excluded: fake overlapping address view (`hard-m7-smallasm2.md:34`) |
| st02 `func_8010469C` | 7 | 468 / 468 | FUNCTIONAL | excluded: early OT read / store scheduling (`hard-m7-stageasm19.md`, `hard-m7-sw29.md`) |
| st02 `func_80105AB8` | 0 | 368 / 368 | FUNCTIONAL | excluded: isolated unused frame local (`hard-m7-devsweep2.md:108`) |
| st03 `func_80100BF8` | 68 | 700 / 724 | FUNCTIONAL | eligible; existing independent functest |
| st03 `func_8010641C` | 39 | 276 / 236 | FUNCTIONAL | excluded: active family `st05:Stg_turn_relative_to_player` |
| st03 `func_8010885C` | 23 | 352 / 364 | FUNCTIONAL | excluded: active family `st04:Stg_near_mode2_pick`, `st05:Stg_near_mode2_pick`, `st08:Stg_near_mode2_pick`, `st0a:Stg_near_mode2_pick`, `st0b:Stg_near_mode2_pick`, `st0c:Stg_near_mode2_pick`, `st0d:Stg_near_mode2_pick`, `st10:Stg_near_mode2_pick`, `st11:Stg_near_mode2_pick`, `st13:Stg_near_mode2_pick` |
| st03 `func_80108EC0` | 43 | 532 / 552 | MATCHING (stagerule1 F18; was FUNCTIONAL) | excluded: active family `st04:Stg_wander_pick`, `st05:Stg_wander_pick`, `st08:Stg_wander_pick`, `st0a:Stg_wander_pick`, `st0b:Stg_wander_pick`, `st0c:Stg_wander_pick`, `st0d:Stg_wander_pick`, `st10:Stg_wander_pick`, `st11:Stg_wander_pick`, `st13:Stg_wander_pick` |
| st03 `func_8010AA28` | 32 | 352 / 356 | FUNCTIONAL | excluded: single-use pointer held across a call D7 (`hard-m7-devsweep2.md:219`) |
| st03 `func_8010AB8C` | 29 | 384 / 368 | FUNCTIONAL | excluded: single-use pointer held across a call D7 (`hard-m7-devsweep2.md:220`) |
| st03 `func_8010AFC0` | 72 | 828 / 780 | FUNCTIONAL | excluded: isolated unused frame local (`hard-m7-devsweep2.md:110`) |
| st03 `func_8010B6D0` | 23 | 292 / 268 | FUNCTIONAL | excluded: single-use pointer held across a call D7 (`hard-m7-devsweep2.md:333`) |
| st03 `func_8010D3E4` | 1 | 32 / 28 | FUNCTIONAL | excluded: shared delay-slot/overlapping entry boundary; C cannot express the entry without a split/ABI decision (`hard-ptrorder.md:731`) |
| st03 `func_8010D400` | 16 | 176 / 192 | FUNCTIONAL | excluded: shared delay-slot/overlapping entry boundary and held tail address (`hard-ptrorder.md:734`) |
| st03 `Stg_intro_step` | 50 | 440 / 472 | FUNCTIONAL | excluded: active family `st08:func_80108D18`, `st10:Stg_intro_step`, `st13:func_80110E1C` |
| st03 `func_8011137C` | 44 | 436 / 424 | FUNCTIONAL | excluded: active family `st05:func_80123878`, `st08:func_8010B0A0`, `st0c:func_80109974` |
| st03 `func_801125F8` | 75 | 728 / 772 | FUNCTIONAL | excluded: active family `st05:func_8012478C` |
| st03 `func_801134F4` | 86 | 600 / 500 | FUNCTIONAL | excluded: active family `st05:Stg_anim_palette_step`, `st08:Stg_anim_palette_step`, `st0b:Stg_anim_palette_step`, `st0d:Stg_anim_palette_step`, `st13:Stg_anim_palette_step`, `st1e:Stg_anim_palette_step` |
| st03 `func_80113DB8` | 31 | 196 / 236 | FUNCTIONAL | excluded: active family `st13:func_8011465C` |
| st14 `func_801012CC` | 129 | 1228 / 1216 | FUNCTIONAL | excluded: active family `st09:func_801179AC`, `st13:func_80105088` |
| st14 `func_801023E4` | 17 | 820 / 820 | FUNCTIONAL | excluded: active family `st13:func_80105F14` |
| st14 `func_8010335C` | 1 | 224 / 224 | FUNCTIONAL | excluded: active family `st13:func_80106E8C` |
| st14 `func_80103810` | 2 | 208 / 208 | FUNCTIONAL | excluded: active family `st13:func_80107340` |
| st14 `Stg_obj_init_child` | 7 | 308 / 308 | FUNCTIONAL | excluded: active family `st13:Stg_obj_init_child` |
| st14 `func_80103B10` | 15 | 628 / 628 | FUNCTIONAL | excluded: active family `st13:func_80107640` |
| st14 `func_80104058` | 100 | 688 / 700 | FUNCTIONAL | excluded: active family `st13:Stg_row_spawn_walk` |
| st14 `func_80104B38` | 185 | 860 / 932 | FUNCTIONAL | excluded: active family `st09:func_8011A09C`, `st13:func_80108B70` |
| st14 `func_80105578` | 7 | 708 / 708 | FUNCTIONAL | excluded: earlier farm improvement required an extra store/read scheduling device (`hard-m7-sweep100.md:16-22`); latest plain form is 7 lines (`hard-m7-stageasm28.md:7`) |
| st14 `func_801059A8` | 177 | 888 / 864 | FUNCTIONAL | excluded: historical unwritten argument-slot reads (`hard-m7-stageasm34.md`, `hard-m7-stageasm37.md`); defined functional form retained |
| st14 `func_80105D28` | 64 | 264 / 248 | FUNCTIONAL | excluded: never-touch 248 B frame family (task ruling) |
| st14 `func_80106E00` | 14 | 764 / 776 | FUNCTIONAL | excluded: active family `st09:Stg_bounce_update` |
| st14 `func_801087E0` | 0 | 352 / 352 | FUNCTIONAL | excluded: active family `st09:func_8010A68C`, `st13:func_8010C0DC` |
| st14 `func_80109040` | 0 | 408 / 408 | FUNCTIONAL | excluded: active family `st09:Stg_actor_variant_init`, `st13:Stg_actor_variant_init` |
| st14 `func_8010A02C` | 0 | 268 / 268 | FUNCTIONAL | excluded: active family `st09:func_8010BED8` |
| st14 `func_8010A5F8` | 21 | 340 / 340 | FUNCTIONAL | excluded: active family `st09:func_8010C4A4`, `st13:func_8010DEF4` |
| st14 `func_8010A948` | 16 | 196 / 200 | FUNCTIONAL | excluded: active family `st09:func_8010C7F4`, `st13:func_8010E244` |
| st14 `func_8010AA10` | 13 | 236 / 236 | FUNCTIONAL | excluded: active family `st09:func_8010C8BC`, `st13:func_8010E30C` |
| st14 `func_8010AF40` | 25 | 708 / 724 | FUNCTIONAL | excluded: active family `st09:func_8010CDEC`, `st13:func_8010E83C` |
| st14 `func_8010B39C` | 1 | 180 / 180 | FUNCTIONAL | excluded: active family `st09:Stg_actor_reaction_begin`, `st13:Stg_actor_reaction_begin` |
| st14 `func_8010B714` | 24 | 292 / 300 | FUNCTIONAL | excluded: active family `st09:Stg_actor_init` |
| st14 `func_8010B840` | 6 | 332 / 332 | FUNCTIONAL | excluded: active family `st09:func_8010D6EC` |
| st14 `func_8010BCD8` | 1 | 248 / 248 | FUNCTIONAL | excluded: active family `st09:func_8010DB84` |
| st14 `func_8010C39C` | 8 | 124 / 128 | FUNCTIONAL | excluded: active family `st09:func_8010E248` |
| st14 `func_8010C5D4` | 4 | 312 / 312 | FUNCTIONAL | excluded: single-use held pointer D7 (`hard-m7-farmhits23.md:59`) |
| st14 `func_8010CDB0` | 4 | 1076 / 1076 | FUNCTIONAL | eligible; existing independent functest |
| st14 `func_8010D984` | — | — / 112 | ASM | excluded: never touch (task ruling; shared tail) |
| st14 `func_8010D9F8` | — | — / 56 | ASM | excluded: never touch (task ruling; shared tail) |
| st14 `func_8010E03C` | 0 | 116 / 116 | FUNCTIONAL | excluded: single-use held pointer D7 (`hard-m7-devsweep2.md:291`) |
| st14 `func_8010E0B0` | 0 | 252 / 252 | FUNCTIONAL | excluded: single-use held pointer D7 (`hard-m7-farmhits23.md:67`) |
| st14 `func_8010F7BC` | 0 | 204 / 204 | FUNCTIONAL | excluded: single-use held pointer D7 (`hard-m7-devsweep2.md:292`) |
| st14 `func_801107AC` | 0 | 244 / 244 | FUNCTIONAL | excluded: active family `st05:func_80122764`, `st09:func_80113878`, `st0a:func_80112638`, `st0b:func_80111558`, `st13:func_80102C7C` |
| st14 `func_801115E0` | 75 | 728 / 772 | FUNCTIONAL | excluded: active family `st05:func_8012478C` |
| st14 `func_80112868` | 124 | 740 / 920 | FUNCTIONAL | excluded: active family `st09:func_801174E0`, `st11:func_801090A8` |
| st14 `Stg_test_flag529_scene_zero` (was `func_801132F4`) | 4 | 56 / 60 | FUNCTIONAL | eligible; existing independent functest |

## Retry figures

| Function | Start lines | End lines | Form | C / expected B | What differs |
|---|---:|---:|---|---:|---|
| st14 `func_8010CDB0` | 4 | 4 | FUNCTIONAL | 1076 / 1076 | Natural arithmetic and temporary forms tie or worsen the four-line register choice. Protected 30m farm j420 / wjjumcnp completed 62,027 iterations (752 compile errors), reached its 1,800 s budget (rc 124), and wrote no improved candidate. Existing independent fixture retained; production body unchanged. |
| st14 `Stg_test_flag529_scene_zero` (was `func_801132F4`) | 4 | 0 | MATCHING | 60 / 60 | Nested tests return 1 only on the two true conditions; the call result now copies to v1 and v0 is zeroed in the delay slot. Normal linked diff MATCH; `make check` byte-identical. Existing equivalence fixture retained. Protected 30m farm j421 / wjlpwqrn found score 0 after 359 s, but its always-true `new_var2 = 1` branch is a parked-constant device and was rejected; the manual nested tests match without it. |
| st03 `func_80100BF8` | 68 | 37 | FUNCTIONAL | 728 / 724 | Direct literal tail calls and one typed actor slot load improve register allocation; actor base reload, registers and delay slots still differ. Existing independent fixture retained. No permuter required at 37 lines. |
