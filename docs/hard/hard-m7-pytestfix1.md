# Devicelint D16 findings (m7-pytestfix1)

`tools/devicelint.py --tree src/main src/ovl src/logo` at the tip of m7-pytestfix1 r2 lists 1290 sites of the new rule D16 (`cast-wide-store`) in MATCHING
C: hand-written stores through a cast wider than the field, or covering two or more typed fields of a known record. The user refused every such store on
2026-11-08; the named macros `STG_SET_HALF_PAIR`, `STG_SET_BYTE_PAIR` and `STG_SET_SCALEZ_COLOUR` (`include/ovl/stgrec.h`) are the allowed form.
Nothing in `src/` changed. Each site still has to be judged: convert it to a macro where a ruling allows that, or demote the function to FUNCTIONAL.

| overlay | findings |
|---|---|
| main | 42 |
| shl_02 | 3 |
| shl_08 | 1 |
| shl_09 | 9 |
| shl_0b | 2 |
| shl_0c | 2 |
| shl_0d | 1 |
| st00 | 83 |
| st01 | 1 |
| st02 | 16 |
| st03 | 79 |
| st04 | 34 |
| st05 | 169 |
| st06 | 66 |
| st07 | 7 |
| st08 | 63 |
| st09 | 105 |
| st0a | 31 |
| st0b | 45 |
| st0c | 38 |
| st0d | 20 |
| st0e | 43 |
| st10 | 64 |
| st11 | 28 |
| st12 | 21 |
| st13 | 27 |
| st14 | 52 |
| st15 | 6 |
| st16 | 12 |
| st17 | 33 |
| st18 | 3 |
| st19 | 56 |
| st1a | 66 |
| st1b | 26 |
| st1d | 36 |
| **total** | **1290** |

## main

| file:line | function | text |
|---|---|---|
| src/main/cd_loader.c:422 | `func_80017C30` | `*(s32 *)&Fade_ctl.b4` |
| src/main/cd_loader.c:430 | `func_80017C30` | `*(s32 *)&Fade_ctl.b4` |
| src/main/cd_loader.c:438 | `func_80017C30` | `*(s32 *)&Fade_ctl.b4` |
| src/main/cd_loader.c:446 | `func_80017C30` | `*(s32 *)&Fade_ctl.b4` |
| src/main/cd_loader.c:454 | `func_80017C30` | `*(s32 *)&Fade_ctl.b4` |
| src/main/cd_loader.c:462 | `func_80017C30` | `*(s32 *)&Fade_ctl.b4` |
| src/main/cd_loader.c:470 | `func_80017C30` | `*(s32 *)&Fade_ctl.b4` |
| src/main/collide_moji_hud.c:9287 | `func_8005D298` | `*(u32 *)&p->r0` |
| src/main/collide_moji_hud.c:9288 | `func_8005D298` | `*(u32 *)&p->u0` |
| src/main/collide_moji_hud.c:10181 | `Map_draw_marker_frame` | `*(u32 *)&poly->r0` |
| src/main/collide_moji_hud.c:10215 | `Map_backdrop_draw` | `*(u32 *)&quad->r0` |
| src/main/collide_moji_hud.c:10216 | `Map_backdrop_draw` | `*(u32 *)&quad->r0` |
| src/main/collide_moji_hud.c:10217 | `Map_backdrop_draw` | `*(u32 *)&quad->r1` |
| src/main/collide_moji_hud.c:10218 | `Map_backdrop_draw` | `*(u32 *)&quad->r2` |
| src/main/collide_moji_hud.c:10225 | `Map_backdrop_draw` | `*(u32 *)&quad->r3` |
| src/main/island_map_debug.c:32 | `Island_map_reset` | `*(s32 *)&Island_map_work.step` |
| src/main/island_map_debug.c:33 | `Island_map_reset` | `*(s32 *)&Island_map_work.mode` |
| src/main/memcard_save.c:1029 | `func_80066664` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1035 | `func_80066664` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1096 | `Card_choose_card` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1169 | `Card_load_slots` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1175 | `Card_load_slots` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1199 | `Card_load_slots` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1205 | `Card_load_slots` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1216 | `Card_load_slots` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1222 | `Card_load_slots` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1248 | `Card_show_unavailable_step` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1275 | `Card_show_no_space_step` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1318 | `Card_format_step` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1326 | `Card_format_step` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1353 | `Card_format_step` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1402 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1434 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1443 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1462 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1486 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1490 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1494 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1507 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1524 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1534 | `Card_slot_save_load` | `*(s16 *)((u8 *)w + 6)` |
| src/main/memcard_save.c:1567 | `Card_show_no_saves_step` | `*(s16 *)((u8 *)w + 6)` |

## shl_02

| file:line | function | text |
|---|---|---|
| src/ovl/shl_02/aimed_shot.c:153 | `func_800D8C4C` | `*(u32 *)((u8 *)r + 0x38)` |
| src/ovl/shl_02/aimed_shot.c:154 | `func_800D8C4C` | `*(u32 *)((u8 *)r + 0x3C)` |
| src/ovl/shl_02/aimed_shot.c:165 | `func_800D8C4C` | `*(u16 *)((u8 *)r + 0xAC)` |

## shl_08

| file:line | function | text |
|---|---|---|
| src/ovl/shl_08/homing_shot.c:78 | `Shl08_initialize_homing_shot` | `*(u16 *)((u8 *)rec + 0xAC)` |

## shl_09

| file:line | function | text |
|---|---|---|
| src/ovl/shl_09/attached_effect.c:55 | `func_800D8884` | `*(u32 *)&rec->fBC` |
| src/ovl/shl_09/attached_effect.c:206 | `Shl09_update_flying_effect` | `*(u16 *)((u8 *)rec + 0xAC)` |
| src/ovl/shl_09/attached_effect.c:329 | `func_800D8F50` | `*(u32 *)&effect_matrix->m[0][0]` |
| src/ovl/shl_09/attached_effect.c:330 | `func_800D8F50` | `*(u32 *)&effect_matrix->m[0][2]` |
| src/ovl/shl_09/attached_effect.c:331 | `func_800D8F50` | `*(u32 *)&effect_matrix->m[1][1]` |
| src/ovl/shl_09/attached_effect.c:332 | `func_800D8F50` | `*(u32 *)&effect_matrix->m[2][0]` |
| src/ovl/shl_09/attached_effect.c:333 | `func_800D8F50` | `*(u32 *)&effect_matrix->m[2][2]` |
| src/ovl/shl_09/attached_effect.c:360 | `func_800D8F50` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/shl_09/attached_effect.c:506 | `func_800D9570` | `*(u16 *)((u8 *)rec + 0xAC)` |

## shl_0b

| file:line | function | text |
|---|---|---|
| src/ovl/shl_0b/timed_effect.c:104 | `Shl_initialize_timed_effect` | `*(u32 *)((u8 *)effect + 0xBC)` |
| src/ovl/shl_0b/timed_effect.c:134 | `Shl_initialize_timed_effect` | `*(u16 *)((u8 *)effect + 0xAC)` |

## shl_0c

| file:line | function | text |
|---|---|---|
| src/ovl/shl_0c/player_bound_effect.c:40 | `Shl_initialize_player_bound_effect` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/shl_0c/player_bound_effect.c:70 | `Shl_initialize_player_bound_effect` | `*(u16 *)((u8 *)rec + 0xAC)` |

## shl_0d

| file:line | function | text |
|---|---|---|
| src/ovl/shl_0d/segmented_beam.c:189 | `func_800D8AB8` | `*(u16 *)((u8 *)rec + 0xAC)` |

## st00

| file:line | function | text |
|---|---|---|
| src/ovl/st00/scene_cues.c:1055 | `func_80102600` | `*(u16 *)&rec->state` |
| src/ovl/st00/scene_cues.c:1132 | `func_80102884` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/scene_cues.c:1192 | `func_80102AE0` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/scene_cues.c:1200 | `func_80102AE0` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/charging_actors.c:270 | `func_80102C9C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/charging_actors.c:284 | `func_80102C9C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/charging_actors.c:850 | `func_80104078` | `*(u32 *)((u8 *)rec + 0x374)` |
| src/ovl/st00/charging_actors.c:994 | `func_8010452C` | `*(s16 *)((u8 *)rec + 0xC)` |
| src/ovl/st00/charging_actors.c:1008 | `func_80104544` | `*(u16 *)((u8 *)rec + 0xC)` |
| src/ovl/st00/charging_actors.c:1010 | `func_80104544` | `*(u16 *)((u8 *)rec + 0xC)` |
| src/ovl/st00/charging_actors.c:1025 | `func_801045EC` | `*(u16 *)((u8 *)rec + 0xC)` |
| src/ovl/st00/charging_actors.c:1096 | `func_80104864` | `*(u16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st00/charging_actors.c:1322 | `func_80104E64` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/charging_actors.c:1388 | `func_801050E8` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/charging_actors.c:1399 | `func_801050E8` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/leaping_actors.c:494 | `func_80105974` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/leaping_actors.c:711 | `func_801062EC` | `*(u16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st00/leaping_actors.c:804 | `func_80106584` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/leaping_actors.c:809 | `func_80106584` | `*(u32 *)((u8 *)rec + 8)` |
| src/ovl/st00/leaping_actors.c:810 | `func_80106584` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/leaping_actors.c:813 | `func_80106584` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/leaping_actors.c:886 | `func_80106800` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/interactive_objects.c:960 | `func_80107D04` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/interactive_objects.c:1042 | `func_80107FAC` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/interactive_objects.c:1053 | `func_80107FAC` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/interactive_objects.c:1069 | `func_80107FAC` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/interactive_objects.c:1078 | `func_80107FAC` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/interactive_objects.c:1118 | `func_80108220` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/interactive_objects.c:1125 | `func_80108220` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/interactive_objects.c:1138 | `func_80108220` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/interactive_objects.c:1148 | `func_80108220` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/interactive_objects.c:1165 | `func_80108220` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/interactive_objects.c:1211 | `func_801084D4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/interactive_objects.c:1221 | `func_801084D4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/interactive_objects.c:1229 | `func_801084D4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/interactive_objects.c:1932 | `func_80109BD8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/interactive_objects.c:2017 | `func_80109F6C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/interactive_objects.c:2204 | `func_8010A448` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/interactive_objects.c:2220 | `func_8010A448` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/scene_actors.c:300 | `func_8010A9C8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/scene_actors.c:343 | `func_8010A9C8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/scene_actors.c:356 | `func_8010A9C8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/scene_actors.c:399 | `func_8010AD08` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/scene_actors.c:460 | `func_8010AE00` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/scene_actors.c:483 | `func_8010AFF8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/scene_actors.c:560 | `func_8010B1C0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/scene_actors.c:574 | `func_8010B1C0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/scene_actors.c:2559 | `func_8010F47C` | `*(s32 *)((u8 *)rec + 0x38)` |
| src/ovl/st00/scene_actors.c:2560 | `func_8010F47C` | `*(s32 *)((u8 *)rec + 0x3C)` |
| src/ovl/st00/scene_actors.c:2948 | `func_80110244` | `*(u32 *)((u8 *)rec + 0x54)` |
| src/ovl/st00/scene_actors.c:2949 | `func_80110244` | `*(u32 *)((u8 *)rec + 0x58)` |
| src/ovl/st00/scene_actors.c:2950 | `func_80110244` | `*(u32 *)((u8 *)rec + 0x64)` |
| src/ovl/st00/scene_actors.c:2967 | `func_80110244` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/scene_actors.c:3030 | `func_8011032C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/scene_actors.c:3460 | `func_80111634` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st00/ruin_objects.c:405 | `func_80111718` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st00/ruin_objects.c:1175 | `func_80112C70` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1182 | `func_80112C84` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1336 | `func_8011308C` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1342 | `func_801130A8` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1423 | `func_801132BC` | `*(u32 *)&rec->f0C` |
| src/ovl/st00/ruin_objects.c:1439 | `func_801132EC` | `*(s32 *)&rec->f0C` |
| src/ovl/st00/ruin_objects.c:1459 | `func_80113390` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1467 | `func_801133B4` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1513 | `func_80113528` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1521 | `func_80113544` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1544 | `func_801135E4` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1556 | `func_80113600` | `*(s32 *)&rec->f44` |
| src/ovl/st00/ruin_objects.c:1855 | `func_80113F2C` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st00/ruin_objects.c:3037 | `func_801161D4` | `*(u16 *)&pos.b[2]` |
| src/ovl/st00/ruin_objects.c:3257 | `func_80116A9C` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st00/ruin_objects.c:3807 | `func_80117D14` | `*(u32 *)((u8 *)fx + 0x3C)` |
| src/ovl/st00/ruin_objects.c:3849 | `func_80117D80` | `*(s32 *)((u8 *)fx + 0x38)` |
| src/ovl/st00/ruin_objects.c:3850 | `func_80117D80` | `*(s32 *)((u8 *)fx + 0x3C)` |
| src/ovl/st00/ruin_objects.c:3877 | `func_80117D80` | `*(s32 *)((u8 *)child + 0x38)` |
| src/ovl/st00/ruin_objects.c:4145 | `func_80118648` | `*(s32 *)&e->f38.z` |
| src/ovl/st00/ruin_objects.c:4198 | `func_80118814` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st00/sprite_palette_anim.c:676 | `func_80118B1C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/sprite_palette_anim.c:699 | `func_80118B1C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/sprite_palette_anim.c:709 | `func_80118B1C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/sprite_palette_anim.c:725 | `func_80118B1C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st00/sprite_palette_anim.c:740 | `func_80118DAC` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st00/sprite_palette_anim.c:800 | `func_80118F48` | `*(s32 *)((u8 *)rec + 0x18)` |

## st01

| file:line | function | text |
|---|---|---|
| src/ovl/st01/title_screen.c:386 | `func_80100A70` | `*(u32 *)&p->r0` |

## st02

| file:line | function | text |
|---|---|---|
| src/ovl/st02/opening_flight_scene.c:1333 | `func_80102080` | `*(u32 *)&r->f44` |
| src/ovl/st02/opening_flight_scene.c:1334 | `func_80102080` | `*(u32 *)&r->f48` |
| src/ovl/st02/opening_flight_scene.c:1335 | `func_80102080` | `*(u32 *)&r->f4C` |
| src/ovl/st02/opening_flight_scene.c:1441 | `func_80102394` | `*(u32 *)&rec->f48` |
| src/ovl/st02/opening_flight_scene.c:1442 | `func_80102394` | `*(u32 *)&rec->f4C` |
| src/ovl/st02/opening_flight_scene.c:1443 | `func_80102394` | `*(u32 *)&rec->f44` |
| src/ovl/st02/opening_flight_scene.c:1473 | `func_801023F4` | `*(s32 *)((u8 *)rec + 0x48)` |
| src/ovl/st02/opening_flight_scene.c:1474 | `func_801023F4` | `*(s32 *)((u8 *)rec + 0x4C)` |
| src/ovl/st02/opening_flight_scene.c:1503 | `func_80102514` | `*(u32 *)&rec->f44` |
| src/ovl/st02/opening_flight_scene.c:1504 | `func_80102514` | `*(u32 *)&rec->f48` |
| src/ovl/st02/opening_flight_scene.c:1505 | `func_80102514` | `*(u32 *)&rec->f4C` |
| src/ovl/st02/flight_motion.c:362 | `func_80104184` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st02/flight_motion.c:682 | `func_80104A4C` | `*(u32 *)((u8 *)fx + 0x3C)` |
| src/ovl/st02/flight_motion.c:720 | `func_80104AB8` | `*(s32 *)((u8 *)fx + 0x38)` |
| src/ovl/st02/flight_motion.c:721 | `func_80104AB8` | `*(s32 *)((u8 *)fx + 0x3C)` |
| src/ovl/st02/flight_motion.c:748 | `func_80104AB8` | `*(s32 *)((u8 *)child + 0x38)` |

## st03

| file:line | function | text |
|---|---|---|
| src/ovl/st03/area_spawns_and_forest_scenes.c:985 | `func_80101D54` | `*(s16 *)((u8 *)r + 0xA)` |
| src/ovl/st03/area_spawns_and_forest_scenes.c:995 | `func_80101D54` | `*(s16 *)((u8 *)r + 0xA)` |
| src/ovl/st03/area_spawns_and_forest_scenes.c:998 | `func_80101D54` | `*(s16 *)((u8 *)r + 0xA)` |
| src/ovl/st03/area_spawns_and_forest_scenes.c:1008 | `func_80101D54` | `*(s16 *)((u8 *)r + 0xA)` |
| src/ovl/st03/area_spawns_and_forest_scenes.c:1011 | `func_80101D54` | `*(s16 *)((u8 *)r + 0xA)` |
| src/ovl/st03/area_spawns_and_forest_scenes.c:1020 | `func_80101D54` | `*(s16 *)((u8 *)r + 0xA)` |
| src/ovl/st03/area_spawns_and_forest_scenes.c:1772 | `func_80103578` | `*(s16 *)((u8 *)r0 + 0xA)` |
| src/ovl/st03/near_actors.c:437 | `func_80105178` | `*(u16 *)&rec->sub.f2` |
| src/ovl/st03/near_actors.c:579 | `func_80105694` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:625 | `func_80105694` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:811 | `func_80105C64` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:856 | `func_80105DC4` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:888 | `func_80105F14` | `*(u32 *)((u8 *)rec + 0x37C)` |
| src/ovl/st03/near_actors.c:891 | `func_80105F14` | `*(u32 *)((u8 *)rec + 0x37C)` |
| src/ovl/st03/near_actors.c:903 | `func_80105F14` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:914 | `func_80105F14` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:926 | `func_80105F14` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:963 | `func_8010616C` | `*(u32 *)((u8 *)rec + 0x37C)` |
| src/ovl/st03/near_actors.c:965 | `func_8010616C` | `*(u32 *)((u8 *)rec + 0x37C)` |
| src/ovl/st03/near_actors.c:984 | `func_8010616C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:995 | `func_8010616C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:1006 | `func_8010616C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:1623 | `func_801072F4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st03/near_actors.c:1675 | `func_801072F4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st03/near_actors.c:1720 | `func_8010758C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st03/near_actors.c:1741 | `func_8010758C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st03/near_actors.c:1762 | `func_8010758C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:1817 | `func_80107878` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:1823 | `func_80107878` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:1828 | `func_80107878` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/near_actors.c:1891 | `func_80107978` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/forest_script_dialog.c:288 | `func_8010A788` | `*(s16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st03/forest_script_dialog.c:292 | `func_8010A788` | `*(u16 *)&rec->state` |
| src/ovl/st03/talk_npcs.c:703 | `func_8010C7E8` | `*(s16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st03/forest_dialog_lead.c:446 | `func_8010D268` | `*(s16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st03/forest_dialog_lead.c:453 | `func_8010D268` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/forest_dialog_lead.c:740 | `func_8010DAE8` | `*(s16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st03/leash_objects.c:443 | `func_8010E720` | `*(s32 *)((u8 *)rec + 0x350)` |
| src/ovl/st03/leash_objects.c:593 | `func_8010EAB4` | `*(u32 *)((u8 *)rec + 0x350)` |
| src/ovl/st03/leash_objects.c:596 | `func_8010EAB4` | `*(u32 *)((u8 *)rec + 0x358)` |
| src/ovl/st03/walkers.c:397 | `func_8010EFB0` | `*(u32 *)((u8 *)rec + 0x350)` |
| src/ovl/st03/walkers.c:710 | `func_8010F878` | `*(s16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st03/walkers.c:748 | `func_8010F8E8` | `*(s16 *)((u8 *)r + 0x34A)` |
| src/ovl/st03/walkers.c:769 | `func_8010FA58` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st03/walkers.c:916 | `func_8010FF4C` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st03/walkers.c:917 | `func_8010FF4C` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st03/walkers.c:926 | `func_8010FF4C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st03/walkers.c:931 | `func_8010FF4C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st03/walkers.c:936 | `func_8010FF4C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st03/walkers.c:940 | `func_8010FF4C` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st03/walkers.c:960 | `func_8011006C` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st03/walkers.c:1120 | `func_801105B8` | `*(u32 *)((u8 *)rec + 0x54)` |
| src/ovl/st03/walkers.c:1121 | `func_801105B8` | `*(u32 *)((u8 *)rec + 0x58)` |
| src/ovl/st03/walkers.c:1122 | `func_801105B8` | `*(u32 *)((u8 *)rec + 0x44)` |
| src/ovl/st03/walkers.c:1123 | `func_801105B8` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st03/walkers.c:1124 | `func_801105B8` | `*(u32 *)((u8 *)rec + 0x64)` |
| src/ovl/st03/walkers.c:1145 | `func_801105B8` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st03/walkers.c:1369 | `func_80110D70` | `*(u32 *)((u8 *)rec + 0x44)` |
| src/ovl/st03/walkers.c:1370 | `func_80110D70` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st03/walkers.c:1371 | `func_80110D70` | `*(u32 *)((u8 *)rec + 0x64)` |
| src/ovl/st03/walkers.c:1504 | `func_801111A4` | `*(s32 *)((u8 *)rec + 0xDC)` |
| src/ovl/st03/walkers.c:1531 | `func_8011121C` | `*(s32 *)((u8 *)rec + 0xDC)` |
| src/ovl/st03/hoverers_tile_cubes.c:557 | `func_80111CAC` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st03/hoverers_tile_cubes.c:558 | `func_80111CAC` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st03/hoverers_tile_cubes.c:559 | `func_80111CAC` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st03/hoverers_tile_cubes.c:629 | `func_80111EBC` | `*(u32 *)((u8 *)rec + 0x44)` |
| src/ovl/st03/hoverers_tile_cubes.c:630 | `func_80111EBC` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st03/hoverers_tile_cubes.c:695 | `func_80112098` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st03/hoverers_tile_cubes.c:696 | `func_80112098` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st03/hoverers_tile_cubes.c:697 | `func_80112098` | `*(u32 *)((u8 *)obj + 0x64)` |
| src/ovl/st03/hoverers_tile_cubes.c:714 | `func_80112098` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st03/hoverers_tile_cubes.c:727 | `func_80112190` | `*(u16 *)&rec->state` |
| src/ovl/st03/hoverers_tile_cubes.c:748 | `func_80112240` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st03/hoverers_tile_cubes.c:749 | `func_80112240` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st03/hoverers_tile_cubes.c:1168 | `func_80112FF4` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st03/hoverers_tile_cubes.c:1213 | `func_80113188` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st03/hoverers_tile_cubes.c:1260 | `func_801132F8` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st03/hoverers_tile_cubes.c:1275 | `func_801132F8` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st03/hoverers_tile_cubes.c:1276 | `func_801132F8` | `*(u32 *)((u8 *)rec + 0x4C)` |

## st04

| file:line | function | text |
|---|---|---|
| src/ovl/st04/area_spawns_and_near_actors.c:913 | `func_80101C1C` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st04/area_spawns_and_near_actors.c:919 | `func_80101C1C` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st04/area_spawns_and_near_actors.c:933 | `func_80101C1C` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st04/area_spawns_and_near_actors.c:2517 | `func_80104CB8` | `*(u16 *)&obj->state` |
| src/ovl/st04/area_spawns_and_near_actors.c:2829 | `func_801055F0` | `*(u16 *)&obj->sub.f2` |
| src/ovl/st04/area_spawns_and_near_actors.c:2844 | `func_801055F0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st04/area_spawns_and_near_actors.c:2963 | `func_80105A8C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st04/gate_tour_actors.c:531 | `func_80106918` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st04/gate_tour_actors.c:536 | `func_80106918` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st04/gate_tour_actors.c:540 | `func_80106918` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st04/gate_tour_actors.c:543 | `func_80106918` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st04/gate_tour_actors.c:590 | `func_80106A24` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st04/gate_tour_actors.c:610 | `func_80106B28` | `*(s16 *)((u8 *)obj + 0xA)` |
| src/ovl/st04/gate_tour_actors.c:1044 | `func_80107850` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st04/gate_tour_actors.c:1448 | `func_801083E4` | `*(u32 *)((u8 *)record + 0xBC)` |
| src/ovl/st04/gate_tour_actors.c:1740 | `func_80108D18` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st04/gate_tour_actors.c:1789 | `func_80108EAC` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st04/gate_tour_actors.c:1904 | `func_801090CC` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st04/awards.c:268 | `func_801094D8` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st04/awards.c:295 | `func_801094D8` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st04/awards.c:345 | `func_80109754` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st04/awards.c:373 | `func_801097E0` | `*(s32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st04/awards.c:375 | `func_801097E0` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st04/awards.c:386 | `func_801097E0` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st04/awards.c:389 | `func_801097E0` | `*(s32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st04/awards.c:395 | `func_801097E0` | `*(s32 *)((u8 *)holder + 0x48)` |
| src/ovl/st04/awards.c:396 | `func_801097E0` | `*(s32 *)((u8 *)holder + 0x4C)` |
| src/ovl/st04/awards.c:399 | `func_801097E0` | `*(u32 *)((u8 *)holder + 0x18)` |
| src/ovl/st04/awards.c:413 | `func_801097E0` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st04/awards.c:488 | `func_80109B28` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st04/awards.c:502 | `func_80109BE8` | `*(s32 *)((u8 *)obj + 0x44)` |
| src/ovl/st04/awards.c:505 | `func_80109BE8` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st04/awards.c:516 | `func_80109BE8` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st04/awards.c:517 | `func_80109BE8` | `*(s32 *)((u8 *)obj + 0x4C)` |

## st05

| file:line | function | text |
|---|---|---|
| src/ovl/st05/title_intro_raid_scenes.c:380 | `func_80101330` | `*(u32 *)((u8 *)obj + 0xC)` |
| src/ovl/st05/title_intro_raid_scenes.c:588 | `func_801017C4` | `*(u16 *)&arg0->f06` |
| src/ovl/st05/title_intro_raid_scenes.c:616 | `func_801017C4` | `*(u16 *)&arg0->f06` |
| src/ovl/st05/title_intro_raid_scenes.c:659 | `func_801019DC` | `*(u32 *)((u8 *)rec + 0xC)` |
| src/ovl/st05/title_intro_raid_scenes.c:679 | `func_80101A70` | `*(u32 *)((u8 *)loader + 0x14)` |
| src/ovl/st05/title_intro_raid_scenes.c:709 | `func_80101A70` | `*(u32 *)((u8 *)loader + 0x0C)` |
| src/ovl/st05/title_intro_raid_scenes.c:788 | `func_80101C24` | `*(s32 *)((u8 *)obj + 0xC)` |
| src/ovl/st05/title_intro_raid_scenes.c:796 | `func_80101C24` | `*(s32 *)((u8 *)obj + 0x8)` |
| src/ovl/st05/title_intro_raid_scenes.c:797 | `func_80101C24` | `*(s32 *)((u8 *)obj + 0x44)` |
| src/ovl/st05/title_intro_raid_scenes.c:798 | `func_80101C24` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/title_intro_raid_scenes.c:849 | `func_80101F1C` | `*(u16 *)((u8 *)a3 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:850 | `func_80101F1C` | `*(u16 *)((u8 *)a1 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:851 | `func_80101F1C` | `*(u16 *)((u8 *)a2 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:861 | `func_80101F1C` | `*(u16 *)((u8 *)a1 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:864 | `func_80101F1C` | `*(u16 *)((u8 *)a3 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:865 | `func_80101F1C` | `*(u16 *)((u8 *)a2 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:937 | `func_801020B4` | `*(s16 *)((u8 *)record_2C + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:1157 | `func_8010249C` | `*(s16 *)((u8 *)(StgRec *)hdr + 0x6)` |
| src/ovl/st05/title_intro_raid_scenes.c:1175 | `func_801024FC` | `*(s32 *)((u8 *)obj + 0x8)` |
| src/ovl/st05/title_intro_raid_scenes.c:1176 | `func_801024FC` | `*(s16 *)((u8 *)obj + 0xC)` |
| src/ovl/st05/title_intro_raid_scenes.c:1180 | `func_801024FC` | `*(s32 *)((u8 *)obj + 0x44)` |
| src/ovl/st05/title_intro_raid_scenes.c:1181 | `func_801024FC` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/title_intro_raid_scenes.c:1394 | `func_80102AA8` | `*(u32 *)((u8 *)obj + 0xA4)` |
| src/ovl/st05/title_intro_raid_scenes.c:1395 | `func_80102AA8` | `*(u32 *)((u8 *)obj + 0xC)` |
| src/ovl/st05/title_intro_raid_scenes.c:1464 | `func_80102BDC` | `*(u32 *)((u8 *)scene + 0xA4)` |
| src/ovl/st05/title_intro_raid_scenes.c:2615 | `func_80104BD0` | `*(u16 *)((u8 *)s0 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2624 | `func_80104BD0` | `*(u16 *)((u8 *)s0 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2641 | `func_80104BD0` | `*(u16 *)((u8 *)s0 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2650 | `func_80104BD0` | `*(u16 *)((u8 *)s0 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2658 | `func_80104BD0` | `*(u16 *)((u8 *)s0 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2669 | `func_80104BD0` | `*(u16 *)((u8 *)s0 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2685 | `func_80104BD0` | `*(u16 *)((u8 *)s0 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2713 | `func_80104E08` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2722 | `func_80104E08` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2730 | `func_80104E08` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2740 | `func_80104E08` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2751 | `func_80104E08` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2759 | `func_80104E08` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:2770 | `func_80104E08` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:3096 | `func_8010573C` | `*(s16 *)((u8 *)s0 + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:3119 | `func_8010582C` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:3127 | `func_8010582C` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/title_intro_raid_scenes.c:3135 | `func_8010582C` | `*(u16 *)((u8 *)cb + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:448 | `func_801068A4` | `*(u32 *)((u8 *)obj + 0xA4)` |
| src/ovl/st05/roamers_and_spawns.c:454 | `func_801068A4` | `*(u32 *)((u8 *)obj + 0xC)` |
| src/ovl/st05/roamers_and_spawns.c:1205 | `func_80107E08` | `*(u16 *)((u8 *)obj + 0x34A)` |
| src/ovl/st05/roamers_and_spawns.c:1575 | `func_801088F4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:1617 | `func_80108A54` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:1650 | `func_80108BA4` | `*(u32 *)((u8 *)obj + 0x37C)` |
| src/ovl/st05/roamers_and_spawns.c:1653 | `func_80108BA4` | `*(u32 *)((u8 *)obj + 0x37C)` |
| src/ovl/st05/roamers_and_spawns.c:1665 | `func_80108BA4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:1676 | `func_80108BA4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:1688 | `func_80108BA4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:1720 | `func_80108DFC` | `*(u32 *)((u8 *)obj + 0x37C)` |
| src/ovl/st05/roamers_and_spawns.c:1722 | `func_80108DFC` | `*(u32 *)((u8 *)obj + 0x37C)` |
| src/ovl/st05/roamers_and_spawns.c:1743 | `func_80108DFC` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:1754 | `func_80108DFC` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:1765 | `func_80108DFC` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:2370 | `func_80109F84` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:2422 | `func_80109F84` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:2462 | `func_8010A21C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:2484 | `func_8010A21C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:2509 | `func_8010A21C` | `*(u16 *)((u8 *)record + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:2561 | `func_8010A508` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:2567 | `func_8010A508` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:2572 | `func_8010A508` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/roamers_and_spawns.c:2638 | `func_8010A608` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/hoppers_and_offset_actors.c:391 | `func_8010B0C4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/hoppers_and_offset_actors.c:547 | `func_8010B5BC` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/hoppers_and_offset_actors.c:559 | `func_8010B5BC` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/hoppers_and_offset_actors.c:977 | `func_8010C37C` | `*(u16 *)((u8 *)obj + 0x34A)` |
| src/ovl/st05/hoppers_and_offset_actors.c:998 | `func_8010C37C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/near_actors.c:432 | `func_8010CA98` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/near_actors.c:647 | `func_8010D1A8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/near_actors.c:659 | `func_8010D1A8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/near_actors.c:2118 | `func_8010FF58` | `*(s32 *)((u8 *)obj + 0x38)` |
| src/ovl/st05/near_actors.c:2119 | `func_8010FF58` | `*(s32 *)((u8 *)obj + 0x3C)` |
| src/ovl/st05/vertical_scene_actors.c:651 | `func_80110850` | `*(u16 *)&obj->sub.f2` |
| src/ovl/st05/companion_attackers.c:466 | `func_80111F80` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/companion_attackers.c:491 | `func_8011214C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/companion_attackers.c:1017 | `func_801134E0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/leashed_route_actors.c:543 | `func_801143D8` | `*(u16 *)&arg0->state` |
| src/ovl/st05/leashed_route_actors.c:577 | `func_801144D4` | `*(u16 *)&arg0->state` |
| src/ovl/st05/leashed_route_actors.c:976 | `func_80114DB8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/leashed_route_actors.c:1039 | `func_80114FF4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/leashed_route_actors.c:1092 | `func_801151E8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/leashed_route_actors.c:1549 | `func_80116254` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/leashed_route_actors.c:1589 | `func_80116380` | `*(s32 *)((u8 *)obj + 0x35C)` |
| src/ovl/st05/leashed_route_actors.c:1614 | `func_80116380` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/leashed_route_actors.c:1638 | `func_80116528` | `*(u16 *)((u8 *)r + 0x34A)` |
| src/ovl/st05/leashed_route_actors.c:1725 | `func_801167C0` | `*(s32 *)((u8 *)obj + 0x350)` |
| src/ovl/st05/leashed_route_actors.c:1862 | `func_80116B70` | `*(s32 *)((u8 *)arg0 + 0x38)` |
| src/ovl/st05/leashed_route_actors.c:1863 | `func_80116B70` | `*(s32 *)((u8 *)arg0 + 0x3C)` |
| src/ovl/st05/leashed_route_actors.c:1867 | `func_80116B70` | `*(u16 *)((u8 *)arg0 + 0x34A)` |
| src/ovl/st05/leashed_route_actors.c:1871 | `func_80116B70` | `*(u16 *)&arg0->state` |
| src/ovl/st05/stage_objects.c:733 | `func_8011A194` | `*(u32 *)((u8 *)n + 0x8)` |
| src/ovl/st05/stage_objects.c:734 | `func_8011A194` | `*(u32 *)((u8 *)n + 0xC)` |
| src/ovl/st05/stage_objects.c:1055 | `func_8011AFA0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/stage_objects.c:1951 | `func_8011C720` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/stage_objects.c:2379 | `func_8011D6F8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/stage_objects.c:2386 | `func_8011D6F8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/stage_objects.c:2532 | `func_8011DA0C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/stage_objects.c:2543 | `func_8011DA0C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/stage_objects.c:3969 | `func_80120560` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st05/stage_objects.c:4031 | `func_80120724` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st05/stage_objects.c:4037 | `func_80120724` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st05/stage_objects.c:4643 | `func_80121B70` | `*(s32 *)((u8 *)rec + 0x38)` |
| src/ovl/st05/stage_objects.c:4644 | `func_80121B70` | `*(s32 *)((u8 *)rec + 0x3C)` |
| src/ovl/st05/stage_objects.c:5108 | `func_80122A9C` | `*(u32 *)((u8 *)obj + 0x54)` |
| src/ovl/st05/stage_objects.c:5109 | `func_80122A9C` | `*(u32 *)((u8 *)obj + 0x58)` |
| src/ovl/st05/stage_objects.c:5110 | `func_80122A9C` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st05/stage_objects.c:5111 | `func_80122A9C` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/stage_objects.c:5112 | `func_80122A9C` | `*(u32 *)((u8 *)obj + 0x64)` |
| src/ovl/st05/stage_objects.c:5146 | `func_80122BA4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/stage_objects.c:5216 | `func_80122C54` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st05/stage_objects.c:5360 | `func_8012326C` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st05/stage_objects.c:5361 | `func_8012326C` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/stage_objects.c:5362 | `func_8012326C` | `*(u32 *)((u8 *)obj + 0x64)` |
| src/ovl/st05/stage_objects.c:5493 | `func_801236A0` | `*(s32 *)((u8 *)obj + 0xDC)` |
| src/ovl/st05/stage_objects.c:5524 | `func_80123718` | `*(s32 *)((u8 *)obj + 0xDC)` |
| src/ovl/st05/stage_objects.c:5874 | `func_801241A8` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st05/stage_objects.c:5875 | `func_801241A8` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/stage_objects.c:5876 | `func_801241A8` | `*(u32 *)((u8 *)obj + 0x64)` |
| src/ovl/st05/stage_objects.c:5946 | `func_801243B8` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st05/stage_objects.c:5947 | `func_801243B8` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/stage_objects.c:6233 | `func_80124CAC` | `*(s32 *)((u8 *)obj + 0xA4)` |
| src/ovl/st05/stage_objects.c:6291 | `func_80124E88` | `*(u32 *)&((StgMove *)arg0)->rot.z` |
| src/ovl/st05/stage_objects.c:6294 | `func_80124E88` | `*(u32 *)((u8 *)arg0 + 0x64)` |
| src/ovl/st05/stage_objects.c:6298 | `func_80124E88` | `*(u32 *)&arg0->fBC` |
| src/ovl/st05/stage_objects.c:6346 | `func_80124F9C` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st05/stage_objects.c:6431 | `func_80125400` | `*(u32 *)((u8 *)obj + 0x58)` |
| src/ovl/st05/stage_objects.c:6434 | `func_80125400` | `*(u32 *)((u8 *)obj + 0x64)` |
| src/ovl/st05/stage_objects.c:6437 | `func_80125400` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st05/stage_objects.c:6498 | `func_80125678` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st05/stage_objects.c:6700 | `func_80125C8C` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st05/stage_objects.c:7218 | `Stg_shot_init` | `*(u16 *)((u8 *)shot + 0xAC)` |
| src/ovl/st05/stage_objects.c:7255 | `func_80126D98` | `*(u32 *)((u8 *)r + 0x38)` |
| src/ovl/st05/stage_objects.c:7256 | `func_80126D98` | `*(u32 *)((u8 *)r + 0x3C)` |
| src/ovl/st05/stage_objects.c:7267 | `func_80126D98` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st05/stage_objects.c:7540 | `func_80127610` | `*(u32 *)&obj->pos.z` |
| src/ovl/st05/stage_objects.c:7581 | `func_801277A4` | `*(u32 *)&obj->pos.z` |
| src/ovl/st05/stage_objects.c:7618 | `func_80127914` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st05/stage_objects.c:7661 | `func_80127A0C` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st05/stage_objects.c:7728 | `func_80127AD0` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st05/stage_objects.c:8211 | `func_801283B0` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st05/stage_objects.c:8520 | `func_80128FC8` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st05/stage_objects.c:8549 | `func_80128FC8` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st05/stage_objects.c:8611 | `func_80129244` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st05/stage_objects.c:8644 | `func_801292D0` | `*(s32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st05/stage_objects.c:8646 | `func_801292D0` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/stage_objects.c:8656 | `func_801292D0` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/stage_objects.c:8659 | `func_801292D0` | `*(s32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st05/stage_objects.c:8665 | `func_801292D0` | `*(s32 *)((u8 *)child + 0x48)` |
| src/ovl/st05/stage_objects.c:8666 | `func_801292D0` | `*(s32 *)((u8 *)child + 0x4C)` |
| src/ovl/st05/stage_objects.c:8670 | `func_801292D0` | `*(u32 *)((u8 *)child + 0x18)` |
| src/ovl/st05/stage_objects.c:8685 | `func_801292D0` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st05/stage_objects.c:9328 | `func_8012A920` | `*(u32 *)&arg0->f48` |
| src/ovl/st05/stage_objects.c:9342 | `func_8012A96C` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st05/stage_objects.c:9359 | `func_8012A96C` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/stage_objects.c:9360 | `func_8012A96C` | `*(u32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st05/tossed_object.c:917 | `func_8012AB24` | `*(u32 *)((u8 *)record + 0x44)` |
| src/ovl/st05/tossed_object.c:1070 | `func_8012B0B4` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/tossed_object.c:1071 | `func_8012B0B4` | `*(u32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st05/tossed_object.c:1094 | `func_8012B15C` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st05/tossed_object.c:1104 | `func_8012B15C` | `*(s32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st05/tossed_object.c:1105 | `func_8012B15C` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/tossed_object.c:1110 | `func_8012B15C` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st05/tossed_object.c:1111 | `func_8012B15C` | `*(s32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st05/tossed_object.c:1143 | `func_8012B298` | `*(s32 *)((u8 *)obj + 0x48)` |

## st06

| file:line | function | text |
|---|---|---|
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:118 | `func_80100804` | `*(u32 *)((u8 *)r + 0x8)` |
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:119 | `func_80100804` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:123 | `func_80100804` | `*(u32 *)((u8 *)r + 0x8)` |
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:124 | `func_80100804` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:414 | `func_801010E4` | `*(u32 *)((u8 *)d + 0x14)` |
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:415 | `func_801010E4` | `*(u32 *)((u8 *)d + 0xC)` |
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:442 | `func_801011D8` | `*(u32 *)&d->pos.x` |
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:443 | `func_801011D8` | `*(u32 *)((u8 *)d + 0xC)` |
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:482 | `func_8010130C` | `*(u32 *)((u8 *)r + 0xA4)` |
| src/ovl/st06/area_spawns_and_city_hall_scenes.c:489 | `func_8010130C` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/flag_steps_and_scene_slots.c:46 | `func_80101DAC` | `*(u16 *)((u8 *)r + 0x8)` |
| src/ovl/st06/flag_steps_and_scene_slots.c:52 | `func_80101DAC` | `*(u16 *)((u8 *)r + 0x8)` |
| src/ovl/st06/flag_steps_and_scene_slots.c:55 | `func_80101DAC` | `*(u16 *)((u8 *)r + 0x8)` |
| src/ovl/st06/flag_steps_and_scene_slots.c:61 | `func_80101DAC` | `*(u16 *)((u8 *)r + 0x8)` |
| src/ovl/st06/flag_steps_and_scene_slots.c:141 | `func_8010205C` | `*(u16 *)((u8 *)r + 0x8)` |
| src/ovl/st06/flag_steps_and_scene_slots.c:146 | `func_8010205C` | `*(u16 *)((u8 *)r + 0x8)` |
| src/ovl/st06/intro_scene.c:35 | `func_8010246C` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/intro_scene.c:264 | `func_80102B3C` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/intro_scene.c:320 | `func_80102D54` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/intro_scene.c:523 | `func_8010338C` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/intro_cue_steps.c:128 | `func_8010374C` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/intro_cue_steps.c:1284 | `func_80105C3C` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/license_scene.c:674 | `func_80107AF0` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/near_actors.c:290 | `func_80108348` | `*(u32 *)((u8 *)stg + 0x35C)` |
| src/ovl/st06/contribution_talkers.c:161 | `func_8010D2E8` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st06/contribution_talkers.c:162 | `func_8010D2E8` | `*(u32 *)((u8 *)r + 0x8)` |
| src/ovl/st06/charge_and_path_actors.c:123 | `func_8010FF90` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st06/charge_and_path_actors.c:240 | `func_80110514` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st06/charge_and_path_actors.c:412 | `func_80110AF0` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st06/charge_and_path_actors.c:433 | `func_80110BA4` | `*(u32 *)((u8 *)((StgRec *)h) + 0x360)` |
| src/ovl/st06/charge_and_path_actors.c:562 | `func_80110F18` | `*(u32 *)((u8 *)d + 0x8)` |
| src/ovl/st06/charge_and_path_actors.c:563 | `func_80110F18` | `*(u32 *)((u8 *)d + 0xC)` |
| src/ovl/st06/path_movers_and_talkers.c:441 | `func_8011201C` | `*(u16 *)((u8 *)obj + 0x34A)` |
| src/ovl/st06/path_movers_and_talkers.c:449 | `func_8011201C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st06/leashed_scene_actors.c:868 | `func_80115D04` | `*(s32 *)((u8 *)r + 0x350)` |
| src/ovl/st06/flyers_and_routes.c:809 | `func_80118D20` | `*(u32 *)&r->pos.z` |
| src/ovl/st06/flyers_and_routes.c:952 | `func_80119210` | `*(u32 *)&r->pos.z` |
| src/ovl/st06/flyers_and_routes.c:999 | `func_801193A4` | `*(u32 *)&r->pos.z` |
| src/ovl/st06/flyers_and_routes.c:1052 | `func_80119514` | `*(u32 *)((u8 *)o + 0x8)` |
| src/ovl/st06/flyers_and_routes.c:1053 | `func_80119514` | `*(u32 *)((u8 *)o + 0xC)` |
| src/ovl/st06/flyers_and_routes.c:1065 | `func_80119514` | `*(u32 *)((u8 *)o + 0x328)` |
| src/ovl/st06/flyers_and_routes.c:1067 | `func_80119514` | `*(u32 *)((u8 *)o + 0x328)` |
| src/ovl/st06/flyers_and_routes.c:1105 | `func_801196E8` | `*(u32 *)((u8 *)o + 0x08)` |
| src/ovl/st06/flyers_and_routes.c:1106 | `func_801196E8` | `*(u32 *)((u8 *)o + 0x0C)` |
| src/ovl/st06/flyers_and_routes.c:1119 | `func_801196E8` | `*(u32 *)((u8 *)o + 0x328)` |
| src/ovl/st06/flyers_and_routes.c:1178 | `func_801197D0` | `*(u32 *)((u8 *)slot + 0x328)` |
| src/ovl/st06/flyers_and_routes.c:1196 | `func_801197D0` | `*(u32 *)((u8 *)peer + 0x328)` |
| src/ovl/st06/flyers_and_routes.c:2006 | `func_8011B5F0` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st06/flyers_and_routes.c:2034 | `func_8011B5F0` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st06/flyers_and_routes.c:2129 | `func_8011B998` | `*(u16 *)((u8 *)proj + 0xAC)` |
| src/ovl/st06/flyers_and_routes.c:3387 | `func_8011E75C` | `*(u32 *)((u8 *)r + 0xDC)` |
| src/ovl/st06/flyers_and_routes.c:3650 | `func_8011F1B4` | `*(s32 *)((u8 *)r + 0xA4)` |
| src/ovl/st06/flyers_and_routes.c:3683 | `func_8011F2EC` | `*(u32 *)((u8 *)r + 0xA4)` |
| src/ovl/st06/flyers_and_routes.c:3714 | `func_8011F454` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st06/flyers_and_routes.c:3768 | `func_8011F688` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st06/flyers_and_routes.c:3769 | `func_8011F688` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st06/flyers_and_routes.c:3770 | `func_8011F688` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st06/flyers_and_routes.c:3885 | `func_8011FABC` | `*(s32 *)((u8 *)r + 0xDC)` |
| src/ovl/st06/flyers_and_routes.c:3911 | `func_8011FB34` | `*(s32 *)((u8 *)r + 0xDC)` |
| src/ovl/st06/route_and_puff_fx.c:272 | `func_801205C4` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st06/route_and_puff_fx.c:273 | `func_801205C4` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st06/route_and_puff_fx.c:274 | `func_801205C4` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st06/route_and_puff_fx.c:341 | `func_801207D4` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st06/route_and_puff_fx.c:342 | `func_801207D4` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st06/route_and_puff_fx.c:445 | `func_80120AAC` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st06/route_and_puff_fx.c:448 | `func_80120AAC` | `*(u32 *)((u8 *)r + 0x64)` |

## st07

| file:line | function | text |
|---|---|---|
| src/ovl/st07/attract_demo.c:2495 | `Stg_step_swaying_transform` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st07/attract_demo.c:2496 | `Stg_step_swaying_transform` | `*(s16 *)((u8 *)r + 0xE)` |
| src/ovl/st07/attract_demo.c:2536 | `func_80104520` | `*(u16 *)&r->f0C` |
| src/ovl/st07/attract_demo.c:2537 | `func_80104520` | `*(u16 *)&r->f0E` |
| src/ovl/st07/attract_demo.c:2560 | `func_8010453C` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st07/attract_demo.c:2561 | `func_8010453C` | `*(s16 *)((u8 *)r + 0xE)` |
| src/ovl/st07/attract_demo.c:2569 | `func_8010453C` | `*(s32 *)((u8 *)r + 0x18)` |

## st08

| file:line | function | text |
|---|---|---|
| src/ovl/st08/near_actors.c:1810 | `func_80105718` | `*(u16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st08/near_actors.c:1812 | `func_80105718` | `*(u16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st08/near_actors.c:1828 | `func_80105718` | `*(u16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st08/near_actors.c:1830 | `func_80105718` | `*(u16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st08/near_actors.c:2269 | `func_80106770` | `*(u32 *)((u8 *)rec + 0x38)` |
| src/ovl/st08/near_actors.c:2270 | `func_80106770` | `*(u32 *)((u8 *)rec + 0x3C)` |
| src/ovl/st08/walkers_and_painter.c:479 | `func_80107DC8` | `*(s32 *)((u8 *)r + 0x350)` |
| src/ovl/st08/walkers_and_painter.c:848 | `func_8010876C` | `*(u32 *)&rec->f354.x` |
| src/ovl/st08/walkers_and_painter.c:849 | `func_8010876C` | `*(u32 *)&rec->f354.z` |
| src/ovl/st08/walkers_and_painter.c:850 | `func_8010876C` | `*(s32 *)((u8 *)rec + 0x350)` |
| src/ovl/st08/walkers_and_painter.c:1002 | `func_80108C68` | `*(u32 *)((u8 *)r + 0x350)` |
| src/ovl/st08/walkers_and_painter.c:1299 | `func_80109530` | `*(s16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st08/walkers_and_painter.c:1334 | `func_801095A0` | `*(s16 *)((u8 *)r + 0x34A)` |
| src/ovl/st08/walkers_and_painter.c:1876 | `func_8010A7E4` | `*(u32 *)((u8 *)r + 0x54)` |
| src/ovl/st08/walkers_and_painter.c:1877 | `func_8010A7E4` | `*(u32 *)((u8 *)r + 0x58)` |
| src/ovl/st08/walkers_and_painter.c:1878 | `func_8010A7E4` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st08/walkers_and_painter.c:1879 | `func_8010A7E4` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st08/walkers_and_painter.c:1880 | `func_8010A7E4` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st08/walkers_and_painter.c:1960 | `func_8010AA94` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st08/walkers_and_painter.c:1961 | `func_8010AA94` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st08/walkers_and_painter.c:1962 | `func_8010AA94` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st08/walkers_and_painter.c:2085 | `func_8010AEC8` | `*(s32 *)((u8 *)r + 0xDC)` |
| src/ovl/st08/walkers_and_painter.c:2110 | `func_8010AF40` | `*(s32 *)((u8 *)r + 0xDC)` |
| src/ovl/st08/awards_and_trials.c:554 | `func_8010B9D0` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st08/awards_and_trials.c:555 | `func_8010B9D0` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st08/awards_and_trials.c:556 | `func_8010B9D0` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st08/awards_and_trials.c:624 | `func_8010BBE0` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st08/awards_and_trials.c:625 | `func_8010BBE0` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st08/awards_and_trials.c:668 | `func_8010BD3C` | `*(u32 *)&r->fBC` |
| src/ovl/st08/awards_and_trials.c:679 | `func_8010BDC0` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st08/awards_and_trials.c:680 | `func_8010BDC0` | `*(u32 *)&m->rot.x` |
| src/ovl/st08/awards_and_trials.c:681 | `func_8010BDC0` | `*(u32 *)&m->rot.z` |
| src/ovl/st08/awards_and_trials.c:684 | `func_8010BDC0` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st08/awards_and_trials.c:696 | `func_8010BDC0` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st08/awards_and_trials.c:854 | `func_8010C4AC` | `*(u32 *)&r->fBC` |
| src/ovl/st08/awards_and_trials.c:891 | `func_8010C670` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st08/awards_and_trials.c:892 | `func_8010C670` | `*(u32 *)&m->rot.x` |
| src/ovl/st08/awards_and_trials.c:893 | `func_8010C670` | `*(u32 *)&m->rot.z` |
| src/ovl/st08/awards_and_trials.c:894 | `func_8010C670` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st08/awards_and_trials.c:1237 | `func_8010D1A0` | `*(u32 *)&rec->f48` |
| src/ovl/st08/awards_and_trials.c:1669 | `func_8010D908` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st08/awards_and_trials.c:1830 | `func_8010E114` | `*(u32 *)&r->f48` |
| src/ovl/st08/awards_and_trials.c:1960 | `func_8010E520` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st08/awards_and_trials.c:1995 | `func_8010E520` | `*(u32 *)&r->f48` |
| src/ovl/st08/awards_and_trials.c:2014 | `func_8010E6C4` | `*(u32 *)((u8 *)child + 0x44)` |
| src/ovl/st08/awards_and_trials.c:2019 | `func_8010E6C4` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st08/awards_and_trials.c:2035 | `func_8010E79C` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st08/awards_and_trials.c:2058 | `func_8010E828` | `*(s32 *)((u8 *)r + 0x4C)` |
| src/ovl/st08/awards_and_trials.c:2060 | `func_8010E828` | `*(s32 *)((u8 *)r + 0x48)` |
| src/ovl/st08/awards_and_trials.c:2070 | `func_8010E828` | `*(s32 *)((u8 *)r + 0x48)` |
| src/ovl/st08/awards_and_trials.c:2073 | `func_8010E828` | `*(s32 *)((u8 *)r + 0x4C)` |
| src/ovl/st08/awards_and_trials.c:2080 | `func_8010E828` | `*(s32 *)((u8 *)child + 0x48)` |
| src/ovl/st08/awards_and_trials.c:2081 | `func_8010E828` | `*(s32 *)((u8 *)child + 0x4C)` |
| src/ovl/st08/awards_and_trials.c:2083 | `func_8010E828` | `*(s32 *)((u8 *)child + 0x18)` |
| src/ovl/st08/awards_and_trials.c:2098 | `func_8010E828` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st08/awards_and_trials.c:2169 | `func_8010EB70` | `*(u32 *)&rec->f48` |
| src/ovl/st08/awards_and_trials.c:2183 | `func_8010EC30` | `*(s32 *)((u8 *)r + 0x44)` |
| src/ovl/st08/awards_and_trials.c:2186 | `func_8010EC30` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st08/awards_and_trials.c:2197 | `func_8010EC30` | `*(s32 *)((u8 *)r + 0x48)` |
| src/ovl/st08/awards_and_trials.c:2198 | `func_8010EC30` | `*(s32 *)((u8 *)r + 0x4C)` |
| src/ovl/st08/puff_and_tile_fx.c:378 | `func_801105AC` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st08/puff_and_tile_fx.c:388 | `func_801105AC` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st08/puff_and_tile_fx.c:549 | `func_80110BDC` | `*(u32 *)&rec->f48` |

## st09

| file:line | function | text |
|---|---|---|
| src/ovl/st09/stage_entry_and_linked_chaser.c:270 | `func_80100788` | `*(u16 *)((u8 *)scene + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:629 | `func_801012B4` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:688 | `func_80101580` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:770 | `func_801017F0` | `*(u32 *)((u8 *)r + 0x380)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:796 | `func_801017F0` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:805 | `func_801017F0` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:810 | `func_801017F0` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:815 | `func_801017F0` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:830 | `func_801017F0` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:871 | `func_80101C3C` | `*(u32 *)((u8 *)r + 0x380)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:895 | `func_80101C3C` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:902 | `func_80101C3C` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:907 | `func_80101C3C` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:936 | `func_80101EA8` | `*(u32 *)((u8 *)actor + 0x380)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1226 | `func_801024C0` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1276 | `func_8010265C` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1313 | `func_8010265C` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1341 | `func_80102844` | `*(u32 *)((u8 *)rec + 0x380)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1457 | `func_80102B4C` | `*(u32 *)((u8 *)r + 0x380)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1584 | `func_80102F30` | `*(u32 *)((u8 *)r + 0x380)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1673 | `func_801031E8` | `*(u32 *)((u8 *)r + 0x374)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1680 | `func_801031E8` | `*(u32 *)((u8 *)r + 0x374)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1705 | `func_801031E8` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1889 | `func_801037E4` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:1969 | `func_80103A68` | `*(u16 *)((u8 *)r + 0x0A)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:2025 | `func_80103CC4` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st09/stage_entry_and_linked_chaser.c:2033 | `func_80103CC4` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st09/ground_attacker.c:151 | `func_80103E80` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/ground_attacker.c:167 | `func_80103E80` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/ground_attacker.c:616 | `func_80104D3C` | `*(u16 *)&r->state` |
| src/ovl/st09/ground_attacker.c:639 | `func_80104D3C` | `*(u16 *)&r->state` |
| src/ovl/st09/ground_attacker.c:646 | `func_80104D3C` | `*(u16 *)&r->state` |
| src/ovl/st09/ground_attacker.c:657 | `func_80104D3C` | `*(u16 *)&r->state` |
| src/ovl/st09/ground_attacker.c:770 | `func_8010525C` | `*(u32 *)((u8 *)r + 0x374)` |
| src/ovl/st09/ground_attacker.c:838 | `func_80105394` | `*(u16 *)&r->state` |
| src/ovl/st09/ground_attacker.c:873 | `func_80105394` | `*(u16 *)&r->state` |
| src/ovl/st09/kind_actors.c:110 | `func_801059D4` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/kind_actors.c:118 | `func_801059D4` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/kind_actors.c:153 | `func_801059D4` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/kind_actors.c:558 | `func_80106904` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/kind_actors.c:678 | `func_80106D1C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st09/kind_actors.c:698 | `func_80106D1C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st09/kind_actors.c:1081 | `func_80107C28` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/kind_actors.c:1168 | `func_80107E54` | `*(u16 *)((u8 *)r + 0x34A)` |
| src/ovl/st09/kind_actors.c:1184 | `func_80107E54` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/kind_actors.c:1409 | `func_8010870C` | `*(u16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st09/kind_actors.c:1543 | `func_80108A8C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st09/kind_actors.c:1635 | `func_80108D0C` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/kind_actors.c:1698 | `func_80108F90` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/kind_actors.c:1710 | `func_80108F90` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/kind_actors.c:1947 | `func_8010981C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st09/ground_objects.c:513 | `func_8010AD14` | `*(s32 *)((u8 *)rec + 0x38)` |
| src/ovl/st09/ground_objects.c:514 | `func_8010AD14` | `*(s32 *)((u8 *)rec + 0x3C)` |
| src/ovl/st09/ground_objects.c:1969 | `func_8010D838` | `*(u32 *)((u8 *)r + 0x378)` |
| src/ovl/st09/ground_objects.c:2002 | `func_8010DAFC` | `*(u32 *)&r->f368` |
| src/ovl/st09/ground_objects.c:2162 | `func_8010DF14` | `*(u32 *)((u8 *)r + 0x378)` |
| src/ovl/st09/ground_objects.c:2402 | `func_8010E480` | `*(u16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st09/ground_objects.c:2496 | `Stg_ground_obj_init` | `*(u32 *)((u8 *)rec + 0x368)` |
| src/ovl/st09/ground_objects.c:2498 | `Stg_ground_obj_init` | `*(u32 *)((u8 *)rec + 0x378)` |
| src/ovl/st09/ground_objects.c:2499 | `Stg_ground_obj_init` | `*(u32 *)((u8 *)rec + 0x37C)` |
| src/ovl/st09/ground_objects.c:3445 | `func_801101D4` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/ground_objects.c:3528 | `func_8011047C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3539 | `func_8011047C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3555 | `func_8011047C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3564 | `func_8011047C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3596 | `func_801106F0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3603 | `func_801106F0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3616 | `func_801106F0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3626 | `func_801106F0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3643 | `func_801106F0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3684 | `func_801109A4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3694 | `func_801109A4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/ground_objects.c:3702 | `func_801109A4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/slam_and_throwables.c:752 | `func_80112918` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/slam_and_throwables.c:768 | `func_80112918` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/slam_and_throwables.c:855 | `func_80112C84` | `*(s32 *)((u8 *)r + 0x38)` |
| src/ovl/st09/slam_and_throwables.c:856 | `func_80112C84` | `*(s32 *)((u8 *)r + 0x3C)` |
| src/ovl/st09/slam_and_throwables.c:1504 | `func_80114400` | `*(u32 *)((u8 *)r + 0x54)` |
| src/ovl/st09/slam_and_throwables.c:1505 | `func_80114400` | `*(u32 *)((u8 *)r + 0x58)` |
| src/ovl/st09/slam_and_throwables.c:1506 | `func_80114400` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st09/slam_and_throwables.c:1523 | `func_80114400` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/slam_and_throwables.c:1586 | `func_801144E8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/leapers.c:341 | `func_801157F0` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st09/leapers.c:359 | `func_80115898` | `*(u32 *)((u8 *)(StgRec *)h + 0xBC)` |
| src/ovl/st09/leapers.c:375 | `func_801158E4` | `*(s32 *)((u8 *)r + 0x64)` |
| src/ovl/st09/leapers.c:387 | `func_801158E4` | `*(s16 *)((u8 *)r + 0x0A)` |
| src/ovl/st09/leapers.c:388 | `func_801158E4` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st09/leapers.c:395 | `func_801158E4` | `*(u16 *)((u8 *)r + 0xDA)` |
| src/ovl/st09/sprite_fx.c:190 | `func_80116C14` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/sprite_fx.c:213 | `func_80116C14` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/sprite_fx.c:223 | `func_80116C14` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/sprite_fx.c:239 | `func_80116C14` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st09/sprite_fx.c:254 | `func_80116EA4` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/sprite_fx.c:314 | `func_80117040` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/sprite_fx.c:410 | `func_80117248` | `*(u32 *)((u8 *)r + 8)` |
| src/ovl/st09/tile_triggers_and_shootables.c:190 | `func_801178B4` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/tile_triggers_and_shootables.c:742 | `func_8011893C` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/tile_triggers_and_shootables.c:762 | `func_8011893C` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/tile_triggers_and_shootables.c:823 | `func_80118B7C` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/tile_triggers_and_shootables.c:1135 | `func_801194C8` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/tile_triggers_and_shootables.c:1155 | `func_801194C8` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/tile_triggers_and_shootables.c:1181 | `func_801195F4` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/tile_triggers_and_shootables.c:1425 | `func_80119EA4` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/tile_triggers_and_shootables.c:1445 | `func_80119EA4` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st09/tile_triggers_and_shootables.c:1471 | `func_80119FD0` | `*(u32 *)((u8 *)r + 0x18)` |

## st0a

| file:line | function | text |
|---|---|---|
| src/ovl/st0a/woods_scenes_and_hopper.c:273 | `func_80100860` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st0a/woods_scenes_and_hopper.c:607 | `func_801011B4` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st0a/woods_scenes_and_hopper.c:1083 | `func_80101DA8` | `*(u32 *)&r->f35C` |
| src/ovl/st0a/woods_scenes_and_hopper.c:1434 | `func_80102658` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st0a/woods_scenes_and_hopper.c:1587 | `func_80102B50` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0a/woods_scenes_and_hopper.c:1600 | `func_80102B50` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0a/woods_boss.c:1283 | `func_8010A5B0` | `*(u32 *)((u8 *)r + 0x8)` |
| src/ovl/st0a/woods_boss.c:1284 | `func_8010A5B0` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st0a/woods_boss.c:1899 | `func_8010BA90` | `*(s32 *)((u8 *)r + 0x350)` |
| src/ovl/st0a/woods_boss.c:2296 | `func_8010C0A0` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st0a/woods_boss.c:3494 | `func_8010EBE8` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st0a/woods_boss.c:3613 | `func_8010EF3C` | `*(u16 *)((u8 *)r + 0xA)` |
| src/ovl/st0a/woods_boss.c:3620 | `func_8010EF3C` | `*(u16 *)((u8 *)r + 0x1DE)` |
| src/ovl/st0a/shots_and_particles.c:702 | `func_8010FD54` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st0a/shots_and_particles.c:773 | `func_8010FF18` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st0a/shots_and_particles.c:778 | `func_8010FF18` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st0a/shots_and_particles.c:1227 | `func_801112C0` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st0a/shots_and_particles.c:1281 | `func_801114D0` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st0a/shots_and_particles.c:1458 | `func_80111A44` | `*(s32 *)((u8 *)r + 0x38)` |
| src/ovl/st0a/shots_and_particles.c:1459 | `func_80111A44` | `*(s32 *)((u8 *)r + 0x3C)` |
| src/ovl/st0a/shots_and_particles.c:2203 | `Stg_shot_init` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st0a/shots_and_particles.c:2242 | `func_801135CC` | `*(u32 *)((u8 *)r + 0x38)` |
| src/ovl/st0a/shots_and_particles.c:2243 | `func_801135CC` | `*(u32 *)((u8 *)r + 0x3C)` |
| src/ovl/st0a/shots_and_particles.c:2254 | `func_801135CC` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st0a/shots_and_particles.c:2346 | `func_80113988` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st0a/sprite_fx.c:360 | `func_80113D90` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st0a/sprite_fx.c:383 | `func_80113D90` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st0a/sprite_fx.c:393 | `func_80113D90` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st0a/sprite_fx.c:409 | `func_80113D90` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st0a/sprite_fx.c:424 | `func_80114020` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st0a/sprite_fx.c:484 | `func_801141BC` | `*(s32 *)((u8 *)r + 0x18)` |

## st0b

| file:line | function | text |
|---|---|---|
| src/ovl/st0b/lake_entry_scenes.c:259 | `func_80100844` | `*(u32 *)((u8 *)rec + 0x0C)` |
| src/ovl/st0b/scene_and_near_actors.c:138 | `func_80101270` | `*(u32 *)((u8 *)r + 0x0C)` |
| src/ovl/st0b/scene_and_near_actors.c:752 | `func_80102270` | `*(u32 *)((u8 *)r + 0x0C)` |
| src/ovl/st0b/scene_and_near_actors.c:2398 | `func_80105118` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0b/scene_and_near_actors.c:2403 | `func_80105118` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0b/scene_and_near_actors.c:2406 | `func_80105118` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0b/effects_and_shots.c:1784 | `func_8010CD90` | `*(u16 *)&rec->sub.f2` |
| src/ovl/st0b/effects_and_shots.c:1788 | `func_8010CD90` | `*(u16 *)&rec->state` |
| src/ovl/st0b/effects_and_shots.c:1988 | `func_8010D288` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0b/effects_and_shots.c:1996 | `func_8010D288` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0b/effects_and_shots.c:2002 | `func_8010D288` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0b/effects_and_shots.c:2005 | `func_8010D288` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0b/effects_and_shots.c:2672 | `func_8010E8DC` | `*(s32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st0b/effects_and_shots.c:2701 | `func_8010E8DC` | `*(u16 *)((u8 *)rec + 0xAC)` |
| src/ovl/st0b/effects_and_shots.c:2796 | `func_8010EC84` | `*(u16 *)((u8 *)proj + 0xAC)` |
| src/ovl/st0b/effects_and_shots.c:2995 | `func_8010F534` | `*(s32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st0b/effects_and_shots.c:3061 | `func_8010F6F8` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st0b/effects_and_shots.c:3067 | `func_8010F6F8` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st0b/effects_and_shots.c:3509 | `func_80110964` | `*(s32 *)((u8 *)rec + 0x38)` |
| src/ovl/st0b/effects_and_shots.c:3510 | `func_80110964` | `*(s32 *)((u8 *)rec + 0x3C)` |
| src/ovl/st0b/effects_and_shots.c:3936 | `func_8011171C` | `*(u32 *)((u8 *)rec + 0xA4)` |
| src/ovl/st0b/effects_and_shots.c:3975 | `func_80111884` | `*(u16 *)((u8 *)rec + 0xAC)` |
| src/ovl/st0b/effects_and_shots.c:4112 | `func_80111D44` | `*(u32 *)&rec->fBC` |
| src/ovl/st0b/effects_and_shots.c:4780 | `func_80113410` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0b/effects_and_shots.c:4957 | `func_8011396C` | `*(s32 *)&rec->pos.z` |
| src/ovl/st0b/effects_and_shots.c:4960 | `func_8011396C` | `*(s32 *)&rec->pos.z` |
| src/ovl/st0b/effects_and_shots.c:4965 | `func_8011396C` | `*(s32 *)&rec->pos.z` |
| src/ovl/st0b/effects_and_shots.c:5286 | `func_80114360` | `*(u16 *)&fx->f0A` |
| src/ovl/st0b/effects_and_shots.c:5310 | `func_80114360` | `*(u16 *)&fx->f0A` |
| src/ovl/st0b/effects_and_shots.c:5320 | `func_80114360` | `*(u16 *)&fx->f0A` |
| src/ovl/st0b/effects_and_shots.c:5336 | `func_80114360` | `*(u16 *)&fx->f0A` |
| src/ovl/st0b/effects_and_shots.c:5352 | `func_801145F0` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0b/effects_and_shots.c:5416 | `func_8011478C` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0b/effects_and_shots.c:5464 | `func_80114838` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0b/effects_and_shots.c:5486 | `func_80114838` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0b/effects_and_shots.c:5531 | `func_80114A14` | `*(s32 *)((u8 *)fx + 0x20)` |
| src/ovl/st0b/effects_and_shots.c:5533 | `func_80114A14` | `*(s32 *)((u8 *)fx + 0x1C)` |
| src/ovl/st0b/effects_and_shots.c:5534 | `func_80114A14` | `*(s32 *)((u8 *)fx + 0x24)` |
| src/ovl/st0b/effects_and_shots.c:5566 | `func_80114B44` | `*(u32 *)((u8 *)fx + 0x20)` |
| src/ovl/st0b/effects_and_shots.c:5568 | `func_80114B44` | `*(u32 *)((u8 *)fx + 0x1C)` |
| src/ovl/st0b/effects_and_shots.c:5569 | `func_80114B44` | `*(u32 *)((u8 *)fx + 0x24)` |
| src/ovl/st0b/effects_and_shots.c:5620 | `func_80114C94` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0b/effects_and_shots.c:5890 | `func_80115270` | `*(u32 *)((u8 *)fx + 0x38)` |
| src/ovl/st0b/effects_and_shots.c:5891 | `func_80115270` | `*(u32 *)((u8 *)fx + 0x3C)` |
| src/ovl/st0b/lake_encounter.c:1393 | `func_80118580` | `*(s16 *)((u8 *)rec + 0x0C)` |

## st0c

| file:line | function | text |
|---|---|---|
| src/ovl/st0c/subgate_scene_and_near_actors.c:87 | `func_80100168` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st0c/subgate_scene_and_near_actors.c:215 | `func_80100168` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st0c/subgate_scene_and_near_actors.c:1283 | `func_80102568` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st0c/subgate_scene_and_near_actors.c:1445 | `func_80102A60` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0c/subgate_scene_and_near_actors.c:1461 | `func_80102A60` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st0c/turning_and_leashed_actors.c:1039 | `func_80107530` | `*(u32 *)((u8 *)rec + 0x8)` |
| src/ovl/st0c/turning_and_leashed_actors.c:1040 | `func_80107530` | `*(u32 *)((u8 *)rec + 0xC)` |
| src/ovl/st0c/turning_and_leashed_actors.c:1663 | `func_80108A10` | `*(s32 *)((u8 *)rec + 0x350)` |
| src/ovl/st0c/turning_and_leashed_actors.c:1797 | `func_80108CDC` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st0c/turning_and_leashed_actors.c:1855 | `func_80108EA0` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st0c/turning_and_leashed_actors.c:1860 | `func_80108EA0` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st0c/turning_and_leashed_actors.c:1947 | `func_80109368` | `*(u32 *)((u8 *)rec + 0x44)` |
| src/ovl/st0c/turning_and_leashed_actors.c:1948 | `func_80109368` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0c/turning_and_leashed_actors.c:1949 | `func_80109368` | `*(u32 *)((u8 *)rec + 0x64)` |
| src/ovl/st0c/turning_and_leashed_actors.c:2066 | `func_8010979C` | `*(s32 *)((u8 *)rec + 0xDC)` |
| src/ovl/st0c/turning_and_leashed_actors.c:2091 | `func_80109814` | `*(s32 *)((u8 *)rec + 0xDC)` |
| src/ovl/st0c/route_and_facing_actors.c:268 | `func_8010A2A4` | `*(u32 *)((u8 *)rec + 0x44)` |
| src/ovl/st0c/route_and_facing_actors.c:269 | `func_8010A2A4` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0c/route_and_facing_actors.c:270 | `func_8010A2A4` | `*(u32 *)((u8 *)rec + 0x64)` |
| src/ovl/st0c/route_and_facing_actors.c:339 | `func_8010A4B4` | `*(u32 *)((u8 *)rec + 0x44)` |
| src/ovl/st0c/route_and_facing_actors.c:340 | `func_8010A4B4` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0c/route_and_facing_actors.c:449 | `Stg_shot_init` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st0c/route_and_facing_actors.c:486 | `func_8010A9E8` | `*(u32 *)((u8 *)r + 0x38)` |
| src/ovl/st0c/route_and_facing_actors.c:487 | `func_8010A9E8` | `*(u32 *)((u8 *)r + 0x3C)` |
| src/ovl/st0c/route_and_facing_actors.c:498 | `func_8010A9E8` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st0c/route_and_facing_actors.c:702 | `func_8010B064` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st0c/route_and_facing_actors.c:726 | `func_8010B064` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st0c/route_and_facing_actors.c:735 | `func_8010B064` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st0c/route_and_facing_actors.c:751 | `func_8010B064` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st0c/route_and_facing_actors.c:767 | `func_8010B2F4` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0c/route_and_facing_actors.c:828 | `func_8010B490` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0c/route_and_facing_actors.c:909 | `func_8010B684` | `*(s16 *)((u8 *)rec + 0x0C)` |
| src/ovl/st0c/route_and_facing_actors.c:1003 | `func_8010B838` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0c/route_and_facing_actors.c:1031 | `func_8010B838` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0c/route_and_facing_actors.c:1036 | `func_8010B838` | `*(u32 *)((u8 *)rec + 0x14)` |
| src/ovl/st0c/route_and_facing_actors.c:1040 | `func_8010B838` | `*(u32 *)((u8 *)rec + 0x14)` |
| src/ovl/st0c/route_and_facing_actors.c:1046 | `func_8010B838` | `*(s32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0c/route_and_facing_actors.c:1047 | `func_8010B838` | `*(s32 *)((u8 *)rec + 0x4C)` |

## st0d

| file:line | function | text |
|---|---|---|
| src/ovl/st0d/boat_shop_scenes.c:495 | `func_80100DF0` | `*(u32 *)&rec->f0C` |
| src/ovl/st0d/boat_shop_scenes.c:909 | `func_80101644` | `*(u32 *)((u8 *)rec + 0xC)` |
| src/ovl/st0d/boat_shop_scenes.c:2400 | `func_80104184` | `*(u32 *)&rec->fBC` |
| src/ovl/st0d/near_actors_and_awards.c:3026 | `func_8010A0C0` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0d/near_actors_and_awards.c:3168 | `func_8010A4CC` | `*(u32 *)&rec->pos.z` |
| src/ovl/st0d/near_actors_and_awards.c:3199 | `func_8010A4CC` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0d/near_actors_and_awards.c:3250 | `func_8010A748` | `*(u32 *)&rec->pos.z` |
| src/ovl/st0d/near_actors_and_awards.c:3284 | `func_8010A7D4` | `*(s32 *)&arg0->f4C` |
| src/ovl/st0d/near_actors_and_awards.c:3286 | `func_8010A7D4` | `*(s32 *)&arg0->f48` |
| src/ovl/st0d/near_actors_and_awards.c:3296 | `func_8010A7D4` | `*(s32 *)&arg0->f48` |
| src/ovl/st0d/near_actors_and_awards.c:3299 | `func_8010A7D4` | `*(s32 *)&arg0->f4C` |
| src/ovl/st0d/near_actors_and_awards.c:3304 | `func_8010A7D4` | `*(s32 *)&temp_s2->f48` |
| src/ovl/st0d/near_actors_and_awards.c:3305 | `func_8010A7D4` | `*(s32 *)&temp_s2->f4C` |
| src/ovl/st0d/near_actors_and_awards.c:3308 | `func_8010A7D4` | `*(u32 *)((u8 *)temp_s2 + 0x18)` |
| src/ovl/st0d/near_actors_and_awards.c:3322 | `func_8010A7D4` | `*(u32 *)((u8 *)arg0 + 0x18)` |
| src/ovl/st0d/near_actors_and_awards.c:3394 | `func_8010AB1C` | `*(u32 *)&arg0->f48` |
| src/ovl/st0d/near_actors_and_awards.c:3408 | `func_8010ABDC` | `*(s32 *)((u8 *)rec + 0x44)` |
| src/ovl/st0d/near_actors_and_awards.c:3411 | `func_8010ABDC` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0d/near_actors_and_awards.c:3422 | `func_8010ABDC` | `*(s32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0d/near_actors_and_awards.c:3423 | `func_8010ABDC` | `*(s32 *)((u8 *)rec + 0x4C)` |

## st0e

| file:line | function | text |
|---|---|---|
| src/ovl/st0e/stage_entry_and_cutscene.c:209 | `func_801005A0` | `*(u32 *)((u8 *)rec + 0x0C)` |
| src/ovl/st0e/ruins_actors.c:1936 | `func_80104DF8` | `*(u32 *)((u8 *)rec + 0x358)` |
| src/ovl/st0e/ruins_actors.c:1937 | `func_80104DF8` | `*(u32 *)((u8 *)rec + 0x35C)` |
| src/ovl/st0e/ruins_actors.c:1938 | `func_80104DF8` | `*(u32 *)((u8 *)rec + 0x368)` |
| src/ovl/st0e/ruins_actors.c:1940 | `func_80104DF8` | `*(u32 *)((u8 *)rec + 0x370)` |
| src/ovl/st0e/ruins_actors.c:2022 | `func_80105148` | `*(u32 *)((u8 *)rec + 0x35C)` |
| src/ovl/st0e/ruins_actors.c:2024 | `func_80105148` | `*(u32 *)((u8 *)rec + 0x35C)` |
| src/ovl/st0e/ruins_actors.c:2027 | `func_80105148` | `*(u32 *)((u8 *)rec + 0x35C)` |
| src/ovl/st0e/ruins_actors.c:2033 | `func_801051B0` | `*(u32 *)((u8 *)rec + 0x368)` |
| src/ovl/st0e/ruins_actors.c:2174 | `func_80105580` | `*(u32 *)((u8 *)rec + 0x370)` |
| src/ovl/st0e/ruins_actors.c:2310 | `func_801059A8` | `*(u32 *)((u8 *)rec + 0x54)` |
| src/ovl/st0e/ruins_actors.c:2311 | `func_801059A8` | `*(u32 *)((u8 *)rec + 0x58)` |
| src/ovl/st0e/ruins_actors.c:2312 | `func_801059A8` | `*(u32 *)((u8 *)rec + 0x44)` |
| src/ovl/st0e/ruins_actors.c:2313 | `func_801059A8` | `*(u32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0e/ruins_actors.c:2314 | `func_801059A8` | `*(u32 *)((u8 *)rec + 0x64)` |
| src/ovl/st0e/ruins_actors.c:2417 | `func_80105B60` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st0e/ruins_actors.c:3266 | `func_8010766C` | `*(s32 *)((u8 *)rec + 0xA4)` |
| src/ovl/st0e/ruins_actors.c:3327 | `func_801078A8` | `*(s32 *)((u8 *)rec + 0x44)` |
| src/ovl/st0e/ruins_actors.c:3328 | `func_801078A8` | `*(s32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0e/ruins_actors.c:3329 | `func_801078A8` | `*(s32 *)((u8 *)rec + 0x64)` |
| src/ovl/st0e/ruins_actors.c:3426 | `func_80107C94` | `*(u32 *)((u8 *)object + 0x44)` |
| src/ovl/st0e/ruins_actors.c:3427 | `func_80107C94` | `*(u32 *)((u8 *)object + 0x48)` |
| src/ovl/st0e/ruins_actors.c:3428 | `func_80107C94` | `*(u32 *)((u8 *)object + 0x64)` |
| src/ovl/st0e/ruins_actors.c:3645 | `func_8010834C` | `*(s32 *)((u8 *)rec + 0x44)` |
| src/ovl/st0e/ruins_actors.c:3646 | `func_8010834C` | `*(s32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0e/ruins_actors.c:3647 | `func_8010834C` | `*(s32 *)((u8 *)rec + 0x64)` |
| src/ovl/st0e/ruins_actors.c:3915 | `func_80108D30` | `*(s32 *)((u8 *)rec + 0x44)` |
| src/ovl/st0e/ruins_actors.c:3916 | `func_80108D30` | `*(s32 *)((u8 *)rec + 0x48)` |
| src/ovl/st0e/ruins_actors.c:3917 | `func_80108D30` | `*(s32 *)((u8 *)rec + 0x64)` |
| src/ovl/st0e/switches_and_objects.c:47 | `func_80109094` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0e/switches_and_objects.c:421 | `func_80109C8C` | `*(u32 *)&r->pos2.x` |
| src/ovl/st0e/switches_and_objects.c:422 | `func_80109C8C` | `*(u32 *)&r->pos2.z` |
| src/ovl/st0e/switches_and_objects.c:425 | `func_80109C8C` | `*(u32 *)&r->pos.z` |
| src/ovl/st0e/switches_and_objects.c:492 | `func_80109DEC` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0e/switches_and_objects.c:1193 | `func_8010B554` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st0e/switches_and_objects.c:1480 | `func_8010BCDC` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0e/switches_and_objects.c:1627 | `func_8010BFB4` | `*(s32 *)((u8 *)rec + 0x44)` |
| src/ovl/st0e/switches_and_objects.c:1628 | `func_8010BFB4` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st0e/switches_and_objects.c:2069 | `func_8010D250` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st0e/switches_and_objects.c:2089 | `func_8010D250` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st0e/switches_and_objects.c:2117 | `func_8010D37C` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st0e/switches_and_objects.c:2433 | `func_8010DC00` | `*(u32 *)((u8 *)fx + 0x38)` |
| src/ovl/st0e/switches_and_objects.c:2434 | `func_8010DC00` | `*(u32 *)((u8 *)fx + 0x3C)` |

## st10

| file:line | function | text |
|---|---|---|
| src/ovl/st10/area_spawns_and_near_actors.c:359 | `func_80100C10` | `*(u32 *)((u8 *)rec + 0xA4)` |
| src/ovl/st10/area_spawns_and_near_actors.c:371 | `func_80100C10` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st10/area_spawns_and_near_actors.c:377 | `func_80100C10` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st10/area_spawns_and_near_actors.c:389 | `func_80100C10` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st10/area_spawns_and_near_actors.c:606 | `func_80101338` | `*(u32 *)((u8 *)obj + 0x35C)` |
| src/ovl/st10/area_spawns_and_near_actors.c:967 | `func_80101BE8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st10/area_spawns_and_near_actors.c:1135 | `func_801020E0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st10/area_spawns_and_near_actors.c:1153 | `func_801020E0` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st10/area_spawns_and_near_actors.c:2647 | `func_80104EC4` | `*(u16 *)&obj->sub.f2` |
| src/ovl/st10/area_spawns_and_near_actors.c:2660 | `func_80104EC4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st10/area_spawns_and_near_actors.c:2778 | `func_80105360` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st10/npcs_and_shooters.c:1196 | `func_80107254` | `*(u32 *)((u8 *)obj + 0x8)` |
| src/ovl/st10/npcs_and_shooters.c:1197 | `func_80107254` | `*(u32 *)((u8 *)obj + 0xC)` |
| src/ovl/st10/npcs_and_shooters.c:1801 | `func_80108734` | `*(s32 *)((u8 *)obj + 0x350)` |
| src/ovl/st10/walker_and_shots.c:302 | `func_80108FC4` | `*(u32 *)((u8 *)obj + 0x350)` |
| src/ovl/st10/walker_and_shots.c:631 | `func_8010988C` | `*(s16 *)((u8 *)obj + 0x34A)` |
| src/ovl/st10/walker_and_shots.c:670 | `func_801098FC` | `*(s16 *)((u8 *)r + 0x34A)` |
| src/ovl/st10/walker_and_shots.c:710 | `func_80109AA8` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st10/walker_and_shots.c:738 | `func_80109AA8` | `*(u16 *)((u8 *)obj + 0xAC)` |
| src/ovl/st10/walker_and_shots.c:834 | `func_80109E50` | `*(u16 *)((u8 *)proj + 0xAC)` |
| src/ovl/st10/walker_and_shots.c:1030 | `func_8010A700` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st10/walker_and_shots.c:1087 | `func_8010A8C4` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st10/walker_and_shots.c:1092 | `func_8010A8C4` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st10/walker_and_shots.c:1158 | `func_8010AC08` | `*(u32 *)((u8 *)r + 0x38)` |
| src/ovl/st10/walker_and_shots.c:1159 | `func_8010AC08` | `*(u32 *)((u8 *)r + 0x3C)` |
| src/ovl/st10/walker_and_shots.c:1225 | `func_8010AD74` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st10/walker_and_shots.c:1359 | `Stg_shot_init` | `*(u16 *)((u8 *)shot + 0xAC)` |
| src/ovl/st10/walker_and_shots.c:1393 | `func_8010B3A4` | `*(u32 *)((u8 *)r + 0x38)` |
| src/ovl/st10/walker_and_shots.c:1394 | `func_8010B3A4` | `*(u32 *)((u8 *)r + 0x3C)` |
| src/ovl/st10/walker_and_shots.c:1405 | `func_8010B3A4` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st10/walker_and_shots.c:1605 | `func_8010BAC0` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st10/walker_and_shots.c:1654 | `func_8010BC54` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st10/walker_and_shots.c:1696 | `func_8010BD88` | `*(u32 *)&obj->f48` |
| src/ovl/st10/award_events.c:501 | `func_8010C4F0` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st10/award_events.c:689 | `func_8010CCFC` | `*(u32 *)&obj->f48` |
| src/ovl/st10/award_events.c:824 | `func_8010D108` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st10/award_events.c:855 | `func_8010D108` | `*(u32 *)&rec->f48` |
| src/ovl/st10/award_events.c:906 | `func_8010D384` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st10/award_events.c:933 | `func_8010D410` | `*(s32 *)((u8 *)record + 0x4C)` |
| src/ovl/st10/award_events.c:935 | `func_8010D410` | `*(s32 *)((u8 *)record + 0x48)` |
| src/ovl/st10/award_events.c:945 | `func_8010D410` | `*(s32 *)((u8 *)record + 0x48)` |
| src/ovl/st10/award_events.c:948 | `func_8010D410` | `*(s32 *)((u8 *)record + 0x4C)` |
| src/ovl/st10/award_events.c:953 | `func_8010D410` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st10/award_events.c:954 | `func_8010D410` | `*(s32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st10/award_events.c:957 | `func_8010D410` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st10/award_events.c:972 | `func_8010D410` | `*(u32 *)((u8 *)record + 0x18)` |
| src/ovl/st10/award_events.c:1040 | `func_8010D758` | `*(u32 *)&obj->f48` |
| src/ovl/st10/award_events.c:1054 | `func_8010D818` | `*(s32 *)((u8 *)obj + 0x44)` |
| src/ovl/st10/award_events.c:1057 | `func_8010D818` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st10/award_events.c:1068 | `func_8010D818` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st10/award_events.c:1069 | `func_8010D818` | `*(s32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st10/award_events.c:1178 | `func_8010DBD0` | `*(u32 *)&rec->f48` |
| src/ovl/st10/award_events.c:1210 | `func_8010DC1C` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st10/award_events.c:1239 | `func_8010DC1C` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st10/award_events.c:1244 | `func_8010DC1C` | `*(u32 *)((u8 *)obj + 0x14)` |
| src/ovl/st10/award_events.c:1248 | `func_8010DC1C` | `*(u32 *)((u8 *)obj + 0x14)` |
| src/ovl/st10/award_events.c:1254 | `func_8010DC1C` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st10/award_events.c:1255 | `func_8010DC1C` | `*(s32 *)((u8 *)obj + 0x4C)` |
| src/ovl/st10/sprite_fx.c:228 | `func_8010EB64` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st10/sprite_fx.c:252 | `func_8010EB64` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st10/sprite_fx.c:261 | `func_8010EB64` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st10/sprite_fx.c:276 | `func_8010EB64` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st10/sprite_fx.c:293 | `func_8010EDF4` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st10/sprite_fx.c:354 | `func_8010EF90` | `*(s32 *)((u8 *)obj + 0x18)` |

## st11

| file:line | function | text |
|---|---|---|
| src/ovl/st11/area_spawns_and_near_actors.c:211 | `func_801005F4` | `*(u32 *)&((StgRec *)hdr)->f35C` |
| src/ovl/st11/area_spawns_and_near_actors.c:592 | `func_80100EA4` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st11/area_spawns_and_near_actors.c:760 | `func_8010139C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st11/area_spawns_and_near_actors.c:779 | `func_8010139C` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st11/npcs_and_shooters.c:1167 | `func_80105E6C` | `*(u32 *)((u8 *)obj + 0x8)` |
| src/ovl/st11/npcs_and_shooters.c:1168 | `func_80105E6C` | `*(u32 *)((u8 *)obj + 0xC)` |
| src/ovl/st11/npcs_and_shooters.c:1763 | `func_801071A0` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st11/npcs_and_shooters.c:1826 | `func_80107364` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st11/npcs_and_shooters.c:1831 | `func_80107364` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st11/npcs_and_shooters.c:1978 | `Stg_shot_init` | `*(u16 *)((u8 *)rec + 0xAC)` |
| src/ovl/st11/npcs_and_shooters.c:2017 | `func_80107B00` | `*(u32 *)((u8 *)r + 0x38)` |
| src/ovl/st11/npcs_and_shooters.c:2018 | `func_80107B00` | `*(u32 *)((u8 *)r + 0x3C)` |
| src/ovl/st11/npcs_and_shooters.c:2029 | `func_80107B00` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st11/sprite_fx_tile_cube.c:182 | `func_80107EF8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st11/sprite_fx_tile_cube.c:205 | `func_80107EF8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st11/sprite_fx_tile_cube.c:215 | `func_80107EF8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st11/sprite_fx_tile_cube.c:231 | `func_80107EF8` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st11/sprite_fx_tile_cube.c:246 | `func_80108188` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st11/sprite_fx_tile_cube.c:306 | `func_80108324` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st11/sprite_fx_tile_cube.c:428 | `func_801086F4` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st11/sprite_fx_tile_cube.c:478 | `func_80108888` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st11/sprite_fx_tile_cube.c:514 | `func_801089BC` | `*(u32 *)&r->f48` |
| src/ovl/st11/sprite_fx_tile_cube.c:548 | `func_80108A08` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st11/sprite_fx_tile_cube.c:576 | `func_80108A08` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st11/sprite_fx_tile_cube.c:581 | `func_80108A08` | `*(u32 *)((u8 *)obj + 0x14)` |
| src/ovl/st11/sprite_fx_tile_cube.c:585 | `func_80108A08` | `*(u32 *)((u8 *)obj + 0x14)` |
| src/ovl/st11/sprite_fx_tile_cube.c:591 | `func_80108A08` | `*(s32 *)((u8 *)obj + 0x48)` |
| src/ovl/st11/sprite_fx_tile_cube.c:592 | `func_80108A08` | `*(s32 *)((u8 *)obj + 0x4C)` |

## st12

| file:line | function | text |
|---|---|---|
| src/ovl/st12/gate_entry_scene_and_tile_cubes.c:748 | `func_80101618` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st12/gate_entry_scene_and_tile_cubes.c:798 | `func_801017AC` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st12/near_actor_modes.c:59 | `func_801018E8` | `*(u16 *)((u8 *)obj + 0x0C)` |
| src/ovl/st12/near_actor_modes.c:64 | `func_801018E8` | `*(u16 *)((u8 *)obj + 0x0C)` |
| src/ovl/st12/npcs_and_leash_obj.c:617 | `func_80105460` | `*(s32 *)((u8 *)obj + 0x350)` |
| src/ovl/st12/npcs_and_leash_obj.c:775 | `func_801057F4` | `*(u32 *)&rec->f354.x` |
| src/ovl/st12/npcs_and_leash_obj.c:776 | `func_801057F4` | `*(u32 *)&rec->f354.z` |
| src/ovl/st12/npcs_and_leash_obj.c:777 | `func_801057F4` | `*(s32 *)((u8 *)rec + 0x350)` |
| src/ovl/st12/walker_route_actor.c:280 | `func_80105CF0` | `*(u32 *)((u8 *)obj + 0x350)` |
| src/ovl/st12/walker_route_actor.c:616 | `func_801065B8` | `*(s16 *)((u8 *)obj + 0x34A)` |
| src/ovl/st12/walker_route_actor.c:660 | `func_80106628` | `*(s16 *)((u8 *)r + 0x34A)` |
| src/ovl/st12/walker_route_actor.c:724 | `func_8010691C` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st12/walker_route_actor.c:725 | `func_8010691C` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st12/walker_route_actor.c:726 | `func_8010691C` | `*(u32 *)((u8 *)obj + 0x64)` |
| src/ovl/st12/walker_route_actor.c:855 | `func_80106D50` | `*(s32 *)((u8 *)obj + 0xDC)` |
| src/ovl/st12/walker_route_actor.c:892 | `func_80106DC8` | `*(s32 *)((u8 *)obj + 0xDC)` |
| src/ovl/st12/route_facing_actor.c:416 | `func_80107858` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st12/route_facing_actor.c:417 | `func_80107858` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st12/route_facing_actor.c:418 | `func_80107858` | `*(u32 *)((u8 *)obj + 0x64)` |
| src/ovl/st12/route_facing_actor.c:488 | `func_80107A68` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st12/route_facing_actor.c:489 | `func_80107A68` | `*(u32 *)((u8 *)obj + 0x48)` |

## st13

| file:line | function | text |
|---|---|---|
| src/ovl/st13/stage_entry_and_ruins_foes.c:1158 | `func_80102088` | `*(s32 *)((u8 *)rec + 0x38)` |
| src/ovl/st13/stage_entry_and_ruins_foes.c:1159 | `func_80102088` | `*(s32 *)((u8 *)rec + 0x3C)` |
| src/ovl/st13/stage_entry_and_ruins_foes.c:2426 | `func_80104654` | `*(u16 *)((u8 *)h + 0xA)` |
| src/ovl/st13/stage_entry_and_ruins_foes.c:2450 | `func_80104654` | `*(u16 *)((u8 *)h + 0xA)` |
| src/ovl/st13/stage_entry_and_ruins_foes.c:2460 | `func_80104654` | `*(u16 *)((u8 *)h + 0xA)` |
| src/ovl/st13/stage_entry_and_ruins_foes.c:2480 | `func_80104654` | `*(u16 *)((u8 *)h + 0xA)` |
| src/ovl/st13/stage_entry_and_ruins_foes.c:2496 | `func_801048E4` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st13/stage_entry_and_ruins_foes.c:2559 | `func_80104A80` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st13/objects_and_actors.c:126 | `func_80104F90` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st13/objects_and_actors.c:127 | `func_80104F90` | `*(u32 *)((u8 *)rec + 0x14)` |
| src/ovl/st13/objects_and_actors.c:505 | `func_80105A5C` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st13/objects_and_actors.c:1255 | `func_801071C4` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st13/objects_and_actors.c:1289 | `func_80107248` | `*(s32 *)((u8 *)rec + 0x48)` |
| src/ovl/st13/objects_and_actors.c:2117 | `func_80108978` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st13/objects_and_actors.c:2137 | `func_80108978` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st13/objects_and_actors.c:2165 | `func_80108AA4` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st13/objects_and_actors.c:5557 | `func_8010EFD4` | `*(s16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st13/objects_and_actors.c:5654 | `Stg_ground_obj_init` | `*(u32 *)((u8 *)rec + 0x368)` |
| src/ovl/st13/objects_and_actors.c:5656 | `Stg_ground_obj_init` | `*(u32 *)((u8 *)rec + 0x378)` |
| src/ovl/st13/objects_and_actors.c:5657 | `Stg_ground_obj_init` | `*(u32 *)((u8 *)rec + 0x37C)` |
| src/ovl/st13/objects_and_actors.c:6451 | `func_80110870` | `*(u32 *)((u8 *)rec + 0x350)` |
| src/ovl/st13/objects_and_actors.c:6454 | `func_80110870` | `*(u32 *)((u8 *)rec + 0x358)` |
| src/ovl/st13/walker.c:352 | `func_80110D6C` | `*(u32 *)((u8 *)rec + 0x350)` |
| src/ovl/st13/walker.c:672 | `func_80111634` | `*(s16 *)((u8 *)rec + 0x34A)` |
| src/ovl/st13/walker.c:713 | `func_801116A4` | `*(s16 *)((u8 *)r + 0x34A)` |
| src/ovl/st13/actor4e0.c:460 | `func_80111F88` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st13/actor4e0.c:490 | `func_80112180` | `*(u16 *)((u8 *)rec + 0xA)` |

## st14

| file:line | function | text |
|---|---|---|
| src/ovl/st14/stage_entry_and_scene_25.c:278 | `func_80100784` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st14/stage_entry_and_scene_25.c:280 | `func_80100784` | `*(u32 *)((u8 *)rec + 0xA4)` |
| src/ovl/st14/stage_entry_and_scene_25.c:307 | `func_80100784` | `*(u32 *)((u8 *)rec + 0xA4)` |
| src/ovl/st14/lake_scene.c:86 | `func_80100D00` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st14/lake_scene.c:88 | `func_80100D00` | `*(u32 *)((u8 *)rec + 0xA4)` |
| src/ovl/st14/lake_scene.c:114 | `func_80100D00` | `*(u32 *)((u8 *)rec + 0xA4)` |
| src/ovl/st14/stage_objects.c:76 | `func_801011D4` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st14/stage_objects.c:77 | `func_801011D4` | `*(u32 *)((u8 *)rec + 0x14)` |
| src/ovl/st14/stage_objects.c:480 | `func_80101DCC` | `*(u32 *)&r->pos2.x` |
| src/ovl/st14/stage_objects.c:481 | `func_80101DCC` | `*(u32 *)&r->pos2.z` |
| src/ovl/st14/stage_objects.c:484 | `func_80101DCC` | `*(u32 *)&r->pos.z` |
| src/ovl/st14/stage_objects.c:554 | `func_80101F2C` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st14/stage_objects.c:1299 | `func_80103694` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st14/stage_objects.c:1890 | `func_80104940` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st14/stage_objects.c:1910 | `func_80104940` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st14/stage_objects.c:1936 | `func_80104A6C` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st14/stage_objects.c:2093 | `func_80104F18` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st14/stage_objects.c:2116 | `func_80104F18` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st14/stage_objects.c:2126 | `func_80104F18` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st14/stage_objects.c:2142 | `func_80104F18` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st14/stage_objects.c:2157 | `func_801051A8` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st14/stage_objects.c:2217 | `func_80105344` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st14/stage_objects.c:2661 | `func_801061B4` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st14/stage_objects.c:2742 | `func_80106438` | `*(u16 *)((u8 *)rec + 0x0A)` |
| src/ovl/st14/stage_objects.c:2800 | `func_80106694` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st14/stage_objects.c:2808 | `func_80106694` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st14/actor_attacks.c:563 | `func_8010770C` | `*(u16 *)&arg0->state` |
| src/ovl/st14/actor_attacks.c:585 | `func_8010770C` | `*(u16 *)&arg0->state` |
| src/ovl/st14/actor_attacks.c:591 | `func_8010770C` | `*(u16 *)&arg0->state` |
| src/ovl/st14/actor_attacks.c:601 | `func_8010770C` | `*(u16 *)&arg0->state` |
| src/ovl/st14/actor_attacks.c:676 | `func_80107B60` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st14/actor_attacks.c:700 | `func_80107C2C` | `*(u32 *)((u8 *)arg0 + 0x374)` |
| src/ovl/st14/actor_attacks.c:748 | `func_80107D64` | `*(u16 *)&arg0->state` |
| src/ovl/st14/actor_attacks.c:777 | `func_80107D64` | `*(u16 *)&arg0->state` |
| src/ovl/st14/interactive_and_patrol_actors.c:2042 | `func_8010B98C` | `*(u32 *)((u8 *)r + 0x378)` |
| src/ovl/st14/interactive_and_patrol_actors.c:2080 | `func_8010BC50` | `*(u32 *)&r->f368` |
| src/ovl/st14/interactive_and_patrol_actors.c:2253 | `func_8010C068` | `*(u32 *)((u8 *)rec + 0x378)` |
| src/ovl/st14/interactive_and_patrol_actors.c:2605 | `func_8010C830` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st14/boss_and_lake_group.c:816 | `func_8010DEF8` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st14/boss_and_lake_group.c:1021 | `func_8010E594` | `*(u16 *)((u8 *)r + 0x04)` |
| src/ovl/st14/boss_and_lake_group.c:1022 | `func_8010E594` | `*(u16 *)((u8 *)r + 0x00)` |
| src/ovl/st14/boss_and_lake_group.c:1023 | `func_8010E594` | `*(u16 *)((u8 *)r + 0x0A)` |
| src/ovl/st14/boss_and_lake_group.c:1024 | `func_8010E594` | `*(u16 *)((u8 *)r + 0x06)` |
| src/ovl/st14/boss_and_lake_group.c:1025 | `func_8010E594` | `*(s16 *)((u8 *)r + 0x08)` |
| src/ovl/st14/boss_and_lake_group.c:1026 | `func_8010E594` | `*(s16 *)((u8 *)r + 0x02)` |
| src/ovl/st14/boss_and_lake_group.c:1027 | `func_8010E594` | `*(u32 *)((u8 *)r + 0x0C)` |
| src/ovl/st14/boss_and_lake_group.c:1902 | `func_8010FBB8` | `*(s32 *)((u8 *)rec + 0x38)` |
| src/ovl/st14/boss_and_lake_group.c:1903 | `func_8010FBB8` | `*(s32 *)((u8 *)rec + 0x3C)` |
| src/ovl/st14/boss_and_lake_group.c:2880 | `func_80111B00` | `*(s32 *)((u8 *)r + 0xA4)` |
| src/ovl/st14/boss_and_lake_group.c:3039 | `func_80111FF4` | `*(s32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st14/boss_and_lake_group.c:3061 | `func_80111FF4` | `*(s16 *)((u8 *)rec + 0xAC)` |
| src/ovl/st14/boss_and_lake_group.c:3134 | `func_801123AC` | `*(s32 *)&arg0->fBC` |

## st15

| file:line | function | text |
|---|---|---|
| src/ovl/st15/epilogue.c:404 | `func_801008BC` | `*(s32 *)((u8 *)r + 0xC)` |
| src/ovl/st15/epilogue.c:421 | `func_801008BC` | `*(s32 *)((u8 *)r + 0xC)` |
| src/ovl/st15/epilogue.c:445 | `func_801008BC` | `*(s32 *)((u8 *)r + 0xC)` |
| src/ovl/st15/epilogue.c:510 | `func_80100B34` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st15/epilogue.c:514 | `func_80100B34` | `*(s32 *)((u8 *)rec + 0xC)` |
| src/ovl/st15/epilogue.c:1164 | `Stg_anim_start` | `*(u32 *)&r->pos.z` |

## st16

| file:line | function | text |
|---|---|---|
| src/ovl/st16/flight_actors_fx.c:419 | `func_80101804` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st16/flight_actors_fx.c:423 | `func_80101804` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st16/flight_actors_fx.c:425 | `func_80101804` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st16/flight_actors_fx.c:432 | `func_80101804` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st16/flight_actors_fx.c:438 | `func_80101804` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st16/flight_actors_fx.c:443 | `func_80101804` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st16/flight_actors_fx.c:445 | `func_80101804` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st16/flight_actors_fx.c:461 | `func_80101804` | `*(s16 *)((u8 *)r + 0xC)` |
| src/ovl/st16/flight_actors_fx.c:842 | `func_8010244C` | `*(u32 *)((u8 *)fx + 0x3C)` |
| src/ovl/st16/flight_actors_fx.c:892 | `func_801024B8` | `*(s32 *)((u8 *)self + 0x38)` |
| src/ovl/st16/flight_actors_fx.c:893 | `func_801024B8` | `*(s32 *)((u8 *)self + 0x3C)` |
| src/ovl/st16/flight_actors_fx.c:920 | `func_801024B8` | `*(s32 *)((u8 *)fx + 0x38)` |

## st17

| file:line | function | text |
|---|---|---|
| src/ovl/st17/air_battle_parts.c:380 | `func_80103520` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st17/air_battle_parts.c:385 | `func_80103520` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st17/air_battle_parts.c:388 | `func_80103520` | `*(u16 *)((u8 *)obj + 0xA)` |
| src/ovl/st17/part_motion_particles.c:1035 | `func_8010526C` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st17/part_motion_particles.c:1261 | `func_80105830` | `*(u16 *)((u8 *)obj + 0xE)` |
| src/ovl/st17/part_motion_particles.c:1267 | `func_80105830` | `*(u16 *)((u8 *)obj + 0xE)` |
| src/ovl/st17/glow_sparks.c:65 | `func_80105A0C` | `*(u32 *)((u8 *)obj + 0xC)` |
| src/ovl/st17/glow_sparks.c:99 | `func_80105A0C` | `*(u16 *)((u8 *)sub + 0xC)` |
| src/ovl/st17/point_actors_shots.c:2021 | `func_8010F600` | `*(u32 *)&m.m[0][0]` |
| src/ovl/st17/point_actors_shots.c:2022 | `func_8010F600` | `*(u32 *)&m.m[0][2]` |
| src/ovl/st17/point_actors_shots.c:2023 | `func_8010F600` | `*(u32 *)&m.m[1][1]` |
| src/ovl/st17/point_actors_shots.c:2024 | `func_8010F600` | `*(u32 *)&m.m[2][0]` |
| src/ovl/st17/point_actors_shots.c:2025 | `func_8010F600` | `*(u32 *)&m.m[2][2]` |
| src/ovl/st17/point_actors_shots.c:2193 | `func_8010FB1C` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st17/point_actors_shots.c:2221 | `func_8010FB1C` | `*(u16 *)((u8 *)obj + 0xAC)` |
| src/ovl/st17/point_actors_shots.c:2315 | `func_8010FEC4` | `*(u16 *)((u8 *)proj + 0xAC)` |
| src/ovl/st17/point_actors_shots.c:2515 | `func_80110774` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st17/point_actors_shots.c:2576 | `func_80110938` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st17/point_actors_shots.c:2581 | `func_80110938` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st17/point_actors_shots.c:3233 | `func_80111FCC` | `*(s16 *)((u8 *)fx + 0x8)` |
| src/ovl/st17/point_actors_shots.c:3235 | `func_80111FCC` | `*(s16 *)((u8 *)fx + 0x8)` |
| src/ovl/st17/point_actors_shots.c:3430 | `func_80112748` | `*(u32 *)((u8 *)obj + 0xBC)` |
| src/ovl/st17/point_actors_shots.c:3531 | `Stg_shot_init` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st17/point_actors_shots.c:3571 | `func_80112CCC` | `*(u32 *)((u8 *)r + 0x38)` |
| src/ovl/st17/point_actors_shots.c:3572 | `func_80112CCC` | `*(u32 *)((u8 *)r + 0x3C)` |
| src/ovl/st17/point_actors_shots.c:3583 | `func_80112CCC` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st17/point_actors_shots.c:4001 | `func_80113AF4` | `*(u32 *)&obj->pos.z` |
| src/ovl/st17/air_battle_timeline.c:561 | `func_8011606C` | `*(u32 *)((u8 *)r + 0x308)` |
| src/ovl/st17/air_battle_timeline.c:961 | `func_80116B04` | `*(u32 *)((u8 *)rec + 0xC)` |
| src/ovl/st17/air_battle_timeline.c:1611 | `func_80117CEC` | `*(u32 *)((u8 *)rec + 0xC)` |
| src/ovl/st17/air_battle_timeline.c:2216 | `func_80118CD0` | `*(u32 *)((u8 *)r + 0xC)` |
| src/ovl/st17/timeline_and_tint_scenes.c:740 | `func_8011A2FC` | `*(u32 *)((u8 *)obj + 0xA4)` |
| src/ovl/st17/timeline_and_tint_scenes.c:741 | `func_8011A2FC` | `*(s32 *)((u8 *)obj + 0xC)` |

## st18

| file:line | function | text |
|---|---|---|
| src/ovl/st18/takeoff.c:167 | `func_80100298` | `*(u32 *)&r->pos.x` |
| src/ovl/st18/takeoff.c:169 | `func_80100298` | `*(u32 *)&r->pos.z` |
| src/ovl/st18/takeoff.c:1133 | `func_80101C08` | `*(u16 *)&((StgRec *)obj)->f0C` |

## st19

| file:line | function | text |
|---|---|---|
| src/ovl/st19/near_actors_and_gun_foes.c:2529 | `func_80105154` | `*(s32 *)((u8 *)(StgRec *)h + 0x38)` |
| src/ovl/st19/near_actors_and_gun_foes.c:2530 | `func_80105154` | `*(s32 *)((u8 *)(StgRec *)h + 0x3C)` |
| src/ovl/st19/near_actors_and_gun_foes.c:3148 | `func_801066C0` | `*(s32 *)((u8 *)r + 0x348)` |
| src/ovl/st19/near_actors_and_gun_foes.c:3468 | `func_80107090` | `*(u32 *)((u8 *)r + 0x31C)` |
| src/ovl/st19/near_actors_and_gun_foes.c:3470 | `func_80107090` | `*(u32 *)((u8 *)r + 0x32C)` |
| src/ovl/st19/near_actors_and_gun_foes.c:3571 | `func_801073CC` | `*(s32 *)((u8 *)(StgRec *)h + 0x38)` |
| src/ovl/st19/near_actors_and_gun_foes.c:3572 | `func_801073CC` | `*(s32 *)((u8 *)(StgRec *)h + 0x3C)` |
| src/ovl/st19/proximity_actor_shots.c:715 | `func_80108750` | `*(u32 *)((u8 *)r + 0x358)` |
| src/ovl/st19/proximity_actor_shots.c:717 | `func_80108750` | `*(u32 *)((u8 *)r + 0x354)` |
| src/ovl/st19/proximity_actor_shots.c:739 | `func_8010896C` | `*(u32 *)((u8 *)r + 0x358)` |
| src/ovl/st19/proximity_actor_shots.c:741 | `func_8010896C` | `*(u32 *)((u8 *)r + 0x354)` |
| src/ovl/st19/proximity_actor_shots.c:768 | `func_8010896C` | `*(u32 *)((u8 *)r + 0x354)` |
| src/ovl/st19/proximity_actor_shots.c:873 | `func_80108F5C` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st19/proximity_actor_shots.c:900 | `func_80108F5C` | `*(u16 *)((u8 *)r + 0xAC)` |
| src/ovl/st19/proximity_actor_shots.c:1001 | `func_80109304` | `*(u16 *)((u8 *)proj + 0xAC)` |
| src/ovl/st19/proximity_actor_shots.c:1202 | `func_80109BB4` | `*(u32 *)((u8 *)r + 0xBC)` |
| src/ovl/st19/proximity_actor_shots.c:1265 | `func_80109D78` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st19/proximity_actor_shots.c:1271 | `func_80109D78` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st19/proximity_actor_shots.c:1721 | `func_8010B040` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st19/proximity_actor_shots.c:1722 | `func_8010B040` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st19/proximity_actor_shots.c:1723 | `func_8010B040` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st19/proximity_actor_shots.c:1863 | `func_8010B474` | `*(s32 *)((u8 *)r + 0xDC)` |
| src/ovl/st19/proximity_actor_shots.c:1894 | `func_8010B4EC` | `*(s32 *)((u8 *)r + 0xDC)` |
| src/ovl/st19/awards_and_effects.c:561 | `func_8010BF7C` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st19/awards_and_effects.c:562 | `func_8010BF7C` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st19/awards_and_effects.c:563 | `func_8010BF7C` | `*(u32 *)((u8 *)r + 0x64)` |
| src/ovl/st19/awards_and_effects.c:633 | `func_8010C18C` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st19/awards_and_effects.c:634 | `func_8010C18C` | `*(u32 *)((u8 *)r + 0x48)` |
| src/ovl/st19/awards_and_effects.c:777 | `func_8010C5C8` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st19/awards_and_effects.c:828 | `func_8010C75C` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st19/awards_and_effects.c:871 | `func_8010C890` | `*(u32 *)&r->f48` |
| src/ovl/st19/awards_and_effects.c:1506 | `func_8010D804` | `*(s32 *)((u8 *)r + 0x48)` |
| src/ovl/st19/awards_and_effects.c:1644 | `func_8010DC10` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st19/awards_and_effects.c:1671 | `func_8010DC10` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st19/awards_and_effects.c:1723 | `func_8010DE8C` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st19/awards_and_effects.c:1749 | `func_8010DF18` | `*(s32 *)((u8 *)r + 0x4C)` |
| src/ovl/st19/awards_and_effects.c:1751 | `func_8010DF18` | `*(s32 *)((u8 *)r + 0x48)` |
| src/ovl/st19/awards_and_effects.c:1761 | `func_8010DF18` | `*(s32 *)((u8 *)r + 0x48)` |
| src/ovl/st19/awards_and_effects.c:1764 | `func_8010DF18` | `*(s32 *)((u8 *)r + 0x4C)` |
| src/ovl/st19/awards_and_effects.c:1769 | `func_8010DF18` | `*(s32 *)((u8 *)holder + 0x48)` |
| src/ovl/st19/awards_and_effects.c:1770 | `func_8010DF18` | `*(s32 *)((u8 *)holder + 0x4C)` |
| src/ovl/st19/awards_and_effects.c:1773 | `func_8010DF18` | `*(u32 *)((u8 *)holder + 0x18)` |
| src/ovl/st19/awards_and_effects.c:1787 | `func_8010DF18` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st19/awards_and_effects.c:1856 | `func_8010E260` | `*(s32 *)((u8 *)r + 0x48)` |
| src/ovl/st19/awards_and_effects.c:1870 | `func_8010E320` | `*(s32 *)((u8 *)r + 0x44)` |
| src/ovl/st19/awards_and_effects.c:1873 | `func_8010E320` | `*(u32 *)((u8 *)r + 0x18)` |
| src/ovl/st19/awards_and_effects.c:1884 | `func_8010E320` | `*(s32 *)((u8 *)r + 0x48)` |
| src/ovl/st19/awards_and_effects.c:1885 | `func_8010E320` | `*(s32 *)((u8 *)r + 0x4C)` |
| src/ovl/st19/awards_and_effects.c:2000 | `func_8010E6D8` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st19/sparks_and_particles.c:320 | `func_8010F628` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st19/sparks_and_particles.c:344 | `func_8010F628` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st19/sparks_and_particles.c:354 | `func_8010F628` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st19/sparks_and_particles.c:370 | `func_8010F628` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st19/sparks_and_particles.c:386 | `func_8010F8B8` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st19/sparks_and_particles.c:449 | `func_8010FA54` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st19/sparks_and_particles.c:815 | `func_801103DC` | `*(u32 *)&r->f0C` |

## st1a

| file:line | function | text |
|---|---|---|
| src/ovl/st1a/main_gate_scenes.c:334 | `func_80100DFC` | `*(u32 *)((u8 *)rec + 0xC)` |
| src/ovl/st1a/main_gate_scenes.c:1615 | `func_80102F20` | `*(u32 *)((u8 *)spawned_record + 0x48)` |
| src/ovl/st1a/main_gate_scenes.c:1624 | `func_80102F20` | `*(u32 *)((u8 *)linked_record + 0x48)` |
| src/ovl/st1a/main_gate_scenes.c:1640 | `func_80102FEC` | `*(u32 *)((u8 *)spawned_record + 0x48)` |
| src/ovl/st1a/main_gate_scenes.c:1650 | `func_80102FEC` | `*(u32 *)((u8 *)linked_record + 0x48)` |
| src/ovl/st1a/finale_scene.c:1438 | `func_80107BAC` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1a/finale_scene.c:1446 | `func_80107BAC` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1a/near_actor_modes.c:650 | `func_80109144` | `*(u32 *)((u8 *)record + 0x374)` |
| src/ovl/st1a/ground_actors.c:829 | `func_8010DA60` | `*(u32 *)((u8 *)r + 0x378)` |
| src/ovl/st1a/ground_actors.c:865 | `func_8010DD24` | `*(u32 *)((u8 *)r + 0x368)` |
| src/ovl/st1a/ground_actors.c:1029 | `func_8010E13C` | `*(u32 *)((u8 *)rec + 0x378)` |
| src/ovl/st1a/ground_actors.c:1263 | `func_8010E6A8` | `*(u16 *)((u8 *)obj + 0x34A)` |
| src/ovl/st1a/ground_actors.c:1353 | `Stg_ground_obj_init` | `*(u32 *)((u8 *)rec + 0x368)` |
| src/ovl/st1a/ground_actors.c:1355 | `Stg_ground_obj_init` | `*(u32 *)((u8 *)rec + 0x378)` |
| src/ovl/st1a/ground_actors.c:1356 | `Stg_ground_obj_init` | `*(u32 *)((u8 *)rec + 0x37C)` |
| src/ovl/st1a/ground_actors.c:2109 | `func_8010FFD8` | `*(u32 *)((u8 *)r + 0x350)` |
| src/ovl/st1a/ground_actors.c:3563 | `func_80112D7C` | `*(u16 *)((u8 *)cursor + 0x2)` |
| src/ovl/st1a/ground_actors.c:3624 | `func_80112F48` | `*(u16 *)((u8 *)cursor + 0x2)` |
| src/ovl/st1a/ground_actors.c:3631 | `func_80112F48` | `*(u16 *)((u8 *)cursor + 0x2)` |
| src/ovl/st1a/ground_actors.c:3671 | `func_801130A8` | `*(u32 *)((u8 *)cursor + 0x4)` |
| src/ovl/st1a/actor_chaser.c:1704 | `func_80116780` | `*(u32 *)&rec->f4E0[0x10]` |
| src/ovl/st1a/boss_and_shots.c:1560 | `func_8011F578` | `*(u32 *)((u8 *)record + 0xBC)` |
| src/ovl/st1a/boss_and_shots.c:1624 | `func_8011F73C` | `*(u32 *)((u8 *)record + 0xBC)` |
| src/ovl/st1a/boss_and_shots.c:1629 | `func_8011F73C` | `*(u32 *)((u8 *)record + 0xBC)` |
| src/ovl/st1a/boss_and_shots.c:2309 | `func_80120E70` | `*(s32 *)((u8 *)record + 0x38)` |
| src/ovl/st1a/boss_and_shots.c:2310 | `func_80120E70` | `*(s32 *)((u8 *)record + 0x3C)` |
| src/ovl/st1a/boss_and_shots.c:2323 | `func_80120E70` | `*(s32 *)((u8 *)record + 0xA4)` |
| src/ovl/st1a/boss_and_shots.c:2422 | `func_80121164` | `*(s32 *)&mat->m[0][0]` |
| src/ovl/st1a/boss_and_shots.c:2453 | `func_80121164` | `*(u16 *)((u8 *)rec + 0xAC)` |
| src/ovl/st1a/boss_and_shots.c:2771 | `func_801220D0` | `*(s16 *)((u8 *)rec + 0xAC)` |
| src/ovl/st1a/boss_and_shots.c:2890 | `func_80122448` | `*(s16 *)((u8 *)record + 0xAC)` |
| src/ovl/st1a/boss_and_shots.c:3235 | `func_801231A0` | `*(u32 *)((u8 *)p + 0x54)` |
| src/ovl/st1a/boss_and_shots.c:3236 | `func_801231A0` | `*(u32 *)((u8 *)p + 0x58)` |
| src/ovl/st1a/boss_and_shots.c:3237 | `func_801231A0` | `*(u32 *)((u8 *)p + 0x64)` |
| src/ovl/st1a/quad_actors_shutters.c:47 | `func_80124060` | `*(u32 *)((u8 *)record + 0x18)` |
| src/ovl/st1a/quad_actors_shutters.c:698 | `func_80125438` | `*(s32 *)((u8 *)record + 0x18)` |
| src/ovl/st1a/quad_actors_shutters.c:1000 | `func_80125C88` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st1a/quad_actors_shutters.c:1020 | `func_80125C88` | `*(s32 *)((u8 *)r + 0x18)` |
| src/ovl/st1a/quad_actors_shutters.c:1048 | `func_80125DB4` | `*(u32 *)((u8 *)record + 0x18)` |
| src/ovl/st1a/quad_actors_shutters.c:1239 | `func_8012642C` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st1a/quad_actors_shutters.c:1275 | `func_80126550` | `*(u32 *)((u8 *)((StgRec *)h) + 0x44)` |
| src/ovl/st1a/quad_actors_shutters.c:1293 | `func_801265F4` | `*(u32 *)((u8 *)((StgRec *)h) + 0x44)` |
| src/ovl/st1a/quad_actors_shutters.c:1311 | `func_80126698` | `*(u32 *)((u8 *)((StgRec *)h) + 0x44)` |
| src/ovl/st1a/quad_actors_shutters.c:1339 | `func_80126780` | `*(u32 *)((u8 *)((StgRec *)fx) + 0x44)` |
| src/ovl/st1a/quad_actors_shutters.c:1372 | `func_80126890` | `*(u32 *)((u8 *)r + 0x44)` |
| src/ovl/st1a/quad_actors_shutters.c:1726 | `func_801273A0` | `*(s32 *)((u8 *)record + 0x18)` |
| src/ovl/st1a/quad_actors_shutters.c:1774 | `func_8012748C` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st1a/quad_actors_shutters.c:1775 | `func_8012748C` | `*(u32 *)((u8 *)record + 0x44)` |
| src/ovl/st1a/quad_actors_shutters.c:1882 | `func_80127850` | `*(u32 *)((u8 *)record + 0x44)` |
| src/ovl/st1a/quad_actors_shutters.c:1911 | `func_801278C0` | `*(u32 *)((u8 *)record + 0x44)` |
| src/ovl/st1a/quad_actors_shutters.c:1931 | `func_801278C0` | `*(u32 *)((u8 *)record + 0x48)` |
| src/ovl/st1a/quad_actors_shutters.c:1949 | `func_801279E8` | `*(u32 *)((u8 *)record + 0x48)` |
| src/ovl/st1a/effects.c:190 | `func_80127EE8` | `*(u32 *)((u8 *)record + 0x48)` |
| src/ovl/st1a/effects.c:197 | `func_80127F00` | `*(u32 *)((u8 *)record + 0x48)` |
| src/ovl/st1a/effects.c:276 | `func_8012806C` | `*(u32 *)((u8 *)new_rec + 0x44)` |
| src/ovl/st1a/effects.c:278 | `func_8012806C` | `*(u32 *)((u8 *)rec + 0x44)` |
| src/ovl/st1a/effects.c:297 | `func_801280DC` | `*(u32 *)((u8 *)new_rec + 0x44)` |
| src/ovl/st1a/effects.c:299 | `func_801280DC` | `*(u32 *)((u8 *)rec + 0x44)` |
| src/ovl/st1a/effects.c:349 | `func_801281F8` | `*(u32 *)((u8 *)rec + 0x18)` |
| src/ovl/st1a/effects.c:473 | `func_801284E0` | `*(u16 *)((u8 *)h + 0xA)` |
| src/ovl/st1a/effects.c:497 | `func_801284E0` | `*(u16 *)((u8 *)h + 0xA)` |
| src/ovl/st1a/effects.c:507 | `func_801284E0` | `*(u16 *)((u8 *)h + 0xA)` |
| src/ovl/st1a/effects.c:527 | `func_801284E0` | `*(u16 *)((u8 *)h + 0xA)` |
| src/ovl/st1a/effects.c:543 | `func_80128770` | `*(s32 *)((u8 *)record + 0x18)` |
| src/ovl/st1a/effects.c:607 | `func_8012890C` | `*(s32 *)((u8 *)record + 0x18)` |
| src/ovl/st1a/effects.c:1922 | `Stg_anim_start` | `*(u32 *)&record->pos.z` |

## st1b

| file:line | function | text |
|---|---|---|
| src/ovl/st1b/flutter_story_scenes.c:1028 | `func_80101CB0` | `*(s32 *)((u8 *)obj + 0xC)` |
| src/ovl/st1b/flutter_story_scenes.c:1033 | `func_80101CB0` | `*(s32 *)((u8 *)obj + 0xC)` |
| src/ovl/st1b/near_actor_modes.c:67 | `func_801022D4` | `*(s32 *)((u8 *)obj + 0xC)` |
| src/ovl/st1b/near_actor_modes.c:73 | `func_801022D4` | `*(s32 *)((u8 *)obj + 0xC)` |
| src/ovl/st1b/leash_obj.c:194 | `func_8010748C` | `*(s32 *)((u8 *)obj + 0x350)` |
| src/ovl/st1b/leash_obj.c:332 | `func_80107820` | `*(u32 *)&obj->f354.x` |
| src/ovl/st1b/leash_obj.c:333 | `func_80107820` | `*(u32 *)&obj->f354.z` |
| src/ovl/st1b/leash_obj.c:334 | `func_80107820` | `*(s32 *)((u8 *)obj + 0x350)` |
| src/ovl/st1b/walker_talk_actor.c:142 | `func_80107D1C` | `*(u32 *)((u8 *)obj + 0x350)` |
| src/ovl/st1b/walker_talk_actor.c:480 | `func_801085E4` | `*(s16 *)((u8 *)obj + 0x34A)` |
| src/ovl/st1b/walker_talk_actor.c:512 | `func_80108654` | `*(s16 *)((u8 *)r + 0x34A)` |
| src/ovl/st1b/walker_talk_actor.c:766 | `func_80109084` | `*(s16 *)&obj->f4E0[8]` |
| src/ovl/st1b/walker_talk_actor.c:775 | `func_801090D0` | `*(u16 *)&obj->f4E0[8]` |
| src/ovl/st1b/walker_talk_actor.c:829 | `func_80109228` | `*(u16 *)&obj->f4E0[0]` |
| src/ovl/st1b/walker_talk_actor.c:861 | `func_80109358` | `*(u16 *)&obj->f4E0[0]` |
| src/ovl/st1b/walker_talk_actor.c:876 | `func_801093EC` | `*(u16 *)&obj->f4E0[0]` |
| src/ovl/st1b/route_actor.c:133 | `func_80109D74` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st1b/route_actor.c:134 | `func_80109D74` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st1b/route_actor.c:135 | `func_80109D74` | `*(u32 *)((u8 *)obj + 0x64)` |
| src/ovl/st1b/route_actor.c:253 | `func_8010A1A8` | `*(s32 *)((u8 *)obj + 0xDC)` |
| src/ovl/st1b/route_actor.c:283 | `func_8010A220` | `*(s32 *)((u8 *)obj + 0xDC)` |
| src/ovl/st1b/route_tiles_refill.c:259 | `func_8010ACB0` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st1b/route_tiles_refill.c:260 | `func_8010ACB0` | `*(u32 *)((u8 *)obj + 0x48)` |
| src/ovl/st1b/route_tiles_refill.c:261 | `func_8010ACB0` | `*(u32 *)((u8 *)obj + 0x64)` |
| src/ovl/st1b/route_tiles_refill.c:328 | `func_8010AEC0` | `*(u32 *)((u8 *)obj + 0x44)` |
| src/ovl/st1b/route_tiles_refill.c:329 | `func_8010AEC0` | `*(u32 *)((u8 *)obj + 0x48)` |

## st1d

| file:line | function | text |
|---|---|---|
| src/ovl/st1d/linked_obj.c:226 | `func_80103920` | `*(u32 *)((u8 *)rec + 0x380)` |
| src/ovl/st1d/linked_obj.c:252 | `func_80103920` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:261 | `func_80103920` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:266 | `func_80103920` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:271 | `func_80103920` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:286 | `func_80103920` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:327 | `func_80103D6C` | `*(u32 *)((u8 *)rec + 0x380)` |
| src/ovl/st1d/linked_obj.c:350 | `func_80103D6C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:357 | `func_80103D6C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:362 | `func_80103D6C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:387 | `func_80103FD8` | `*(u32 *)((u8 *)actor + 0x380)` |
| src/ovl/st1d/linked_obj.c:719 | `func_8010478C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:756 | `func_8010478C` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:774 | `func_80104974` | `*(u32 *)((u8 *)rec + 0x380)` |
| src/ovl/st1d/linked_obj.c:871 | `func_80104C7C` | `*(u32 *)((u8 *)rec + 0x380)` |
| src/ovl/st1d/linked_obj.c:999 | `func_80105060` | `*(u32 *)((u8 *)rec + 0x380)` |
| src/ovl/st1d/linked_obj.c:1085 | `func_80105318` | `*(u32 *)((u8 *)rec + 0x374)` |
| src/ovl/st1d/linked_obj.c:1092 | `func_80105318` | `*(u32 *)((u8 *)rec + 0x374)` |
| src/ovl/st1d/linked_obj.c:1117 | `func_80105318` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:1407 | `func_80105DF4` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/linked_obj.c:1415 | `func_80105DF4` | `*(u16 *)((u8 *)rec + 0xA)` |
| src/ovl/st1d/patrol_actors.c:650 | `func_8010738C` | `*(u32 *)((u8 *)rec + 0x374)` |
| src/ovl/st1d/gunner_and_patrol.c:298 | `func_8010AD08` | `*(u32 *)((u8 *)rec + 0x328)` |
| src/ovl/st1d/gunner_and_patrol.c:299 | `func_8010AD08` | `*(u32 *)((u8 *)rec + 0x330)` |
| src/ovl/st1d/enemy_shots.c:354 | `func_8010F9B4` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st1d/enemy_shots.c:407 | `func_8010FB78` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st1d/enemy_shots.c:412 | `func_8010FB78` | `*(u32 *)((u8 *)rec + 0xBC)` |
| src/ovl/st1d/key_door.c:35 | `func_801108AC` | `*(u32 *)((u8 *)obj + 0x18)` |
| src/ovl/st1d/key_door.c:36 | `func_801108AC` | `*(u32 *)((u8 *)obj + 0x14)` |
| src/ovl/st1d/key_door.c:594 | `Stg_tile_restore_tick` | `*(s32 *)((u8 *)obj + 0x18)` |
| src/ovl/st1d/key_door.c:793 | `func_80112294` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st1d/key_door.c:816 | `func_80112294` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st1d/key_door.c:826 | `func_80112294` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st1d/key_door.c:853 | `func_80112294` | `*(u16 *)((u8 *)fx + 0xA)` |
| src/ovl/st1d/key_door.c:868 | `func_80112524` | `*(s32 *)((u8 *)rec + 0x18)` |
| src/ovl/st1d/key_door.c:928 | `func_801126C0` | `*(s32 *)((u8 *)rec + 0x18)` |
