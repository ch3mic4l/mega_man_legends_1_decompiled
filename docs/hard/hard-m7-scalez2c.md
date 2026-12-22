# m7-scalez2c: STG_SET_SCALEZ_COLOUR over the f15C/f15E word stores

Lane 4 (mml-coder4), base `48593d16d`, no master merge, measured 2026-11-08. The macro came in by cherry-picking swfix `b5cb406de`
(`3d726bc84` here). Pool: every `+ 0x15C) = ` cast store in `src/ovl/st1a`, `st03`, `st08`, `st0d`, `st09` and `st00`. That is 71 sites:
42 workable sites in 41 functions, and 29 sites skipped because another branch changes their file. In every workable function the cast
store became `STG_SET_SCALEZ_COLOUR(rec, z, colour)`, with z in the low half and colour in the high half as the asm splits the constant.
Figures come from `tools/diff.py FUNC --unit UNIT --nonmatching` with the honest form in place. All 41 functests pass.

Rule applied (scalez1-r1 review, P2): the macro is the only cast store allowed. A function whose body still holds another hand-written
cast or byte-offset word or halfword store over typed fields stays FUNCTIONAL even when its C matches. It got one honest attempt (two
field assignments for each such store), and the miss of that attempt is given below. Its C keeps the macro and the old device stores.

Result: 11 MATCHING, 30 FUNCTIONAL with the macro (31 sites), 29 skipped.

Commit note: the `[st00]` commit `653b9dccd` says each of its four functions "still misses in its honest form". For `func_80104A08`
that is wrong: it stays FUNCTIONAL because of the carry-temp ruling (2026-11-02), as the table says.

P2 hits accepted in the MATCHING bodies (each one read):
- `u8 *` passes to callees (no store).
- `func_8010CB4C`: typed `((StgRec *)rec)->` casts of the `ObjHdr *` parameter. This is a type cast to the record, not a byte-offset
  store.
- The `*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))` scratchpad read.
- `func_8010F0B4`: s8 `-1` stores to the u8 pad bytes `pad109[2]` (+0x10B) and `pad101[6]` (+0x107). These are byte stores to one field
  each. The `= 0xFF` form misses by 1 line.
- A `*(u8 *)&obj->fAC` byte read.

"Other device stores" names the field pairs (or 8-byte groups) that the body still writes with one cast word store. "inside X(8)" is
a word store inside an 8-byte sub-record.

## Sites

| Overlay | Function | Site | Result |
|---|---|---|---|
| st1a | `func_801074DC` | `st1a/finale_scene.c:1213` | FUNCTIONAL: other device stores (f64/f66); honest two-field form misses by 7 lines (500 vs 496 B) |
| st1a | `func_80118560` | `st1a/foe_combat.c:336` | skipped: lane6 changes `foe_combat.c` |
| st1a | `func_80119320` | `st1a/foe_combat.c:862` | skipped: lane6 changes `foe_combat.c` |
| st1a | `func_8011C620` | `st1a/foe_combat.c:2403` | skipped: lane6 changes `foe_combat.c` |
| st1a | `Stg_near_actor_init` | `st1a/near_actor_modes.c:806` | skipped: decomp changes `near_actor_modes.c` |
| st1a | `func_8010C1C8` | `st1a/near_actor_modes.c:2113` | skipped: decomp changes `near_actor_modes.c` |
| st1a | `func_8010C3CC` | `st1a/near_actor_modes.c:2190` | skipped: decomp changes `near_actor_modes.c` |
| st1a | `func_8011F3E0` | `st1a/boss_and_shots.c:1471` | skipped: lane6 changes `boss_and_shots.c` |
| st1a | `func_80113E04` | `st1a/actor_chaser.c:314` | skipped: lane6 changes `actor_chaser.c` |
| st1a | `func_80114A7C` | `st1a/actor_chaser.c:752` | skipped: lane6 changes `actor_chaser.c` |
| st1a | `func_80114DD8` | `st1a/actor_chaser.c:870` | skipped: lane6 changes `actor_chaser.c` |
| st1a | `func_80115A90` | `st1a/actor_chaser.c:1281` | skipped: lane6 changes `actor_chaser.c` |
| st1a | `func_80117AB4` | `st1a/actor_chaser.c:2385` | skipped: lane6 changes `actor_chaser.c` |
| st1a | `func_8010CA38` | `st1a/ground_actors.c:230` | skipped: decomp changes `ground_actors.c` |
| st1a | `func_8010FDE0` | `st1a/ground_actors.c:2078` | skipped: decomp changes `ground_actors.c` |
| st1a | `func_80110090` | `st1a/ground_actors.c:2158` | skipped: decomp changes `ground_actors.c` |
| st1a | `func_801115A0` | `st1a/ground_actors.c:2852` | skipped: decomp changes `ground_actors.c` |
| st1a | `func_80111E44` | `st1a/ground_actors.c:3143` | skipped: decomp changes `ground_actors.c` |
| st1a | `func_80112134` | `st1a/ground_actors.c:3264` | skipped: decomp changes `ground_actors.c` |
| st1a | `func_8011277C` | `st1a/ground_actors.c:3423` | skipped: decomp changes `ground_actors.c` |
| st1a | `func_80112DF0` | `st1a/ground_actors.c:3615` | skipped: decomp changes `ground_actors.c` |
| st1a | `func_801131DC` | `st1a/ground_actors.c:3771` | skipped: decomp changes `ground_actors.c` |
| st03 | `func_8010D020` | `st03/forest_dialog_lead.c:363` | MATCHING |
| st03 | `func_8010D130` | `st03/forest_dialog_lead.c:413` | FUNCTIONAL: other device stores (inside sub(8), f44/f46, f48/f4A, state/f0B); honest two-field form misses by 15 lines (328 vs 312 B) |
| st03 | `func_8010D9A4` | `st03/forest_dialog_lead.c:713` | FUNCTIONAL: other device stores (f44/f46, f48/f4A, state/f0B); honest two-field form misses by 12 lines (336 vs 324 B) |
| st03 | `func_8010C6A8` | `st03/talk_npcs.c:667` | FUNCTIONAL: other device stores (f44/f46, f48/f4A, state/f0B); honest two-field form misses by 7 lines (332 vs 320 B) |
| st03 | `func_8010CB4C` | `st03/talk_npcs.c:827` | MATCHING (P2 note: typed `((StgRec *)rec)->` casts of the ObjHdr* parameter) |
| st03 | `func_8010A5D0` | `st03/forest_script_dialog.c:223` | FUNCTIONAL: other device stores (inside sub(8), f44/f46, f48/f4A, state/f0B); honest two-field form misses by 20 lines (456 vs 440 B) |
| st03 | `func_8010B2CC` | `st03/forest_script_dialog.c:716` | MATCHING |
| st03 | `func_8010E300` | `st03/leash_objects.c:320` | MATCHING |
| st03 | `func_8010E5C8` | `st03/leash_objects.c:407` | FUNCTIONAL: other device stores (inside sub(8)); honest two-field form misses by 18 lines |
| st03 | `func_8010B63C` | `st03/forest_dialog_partner.c:311` | MATCHING |
| st03 | `func_8010B6D0` | `st03/forest_dialog_partner.c:336` | FUNCTIONAL: other device stores (f64/f66, f74/pad75); honest two-field form misses by 8 lines (276 vs 268 B) |
| st03 | `func_8010BA38` | `st03/forest_dialog_partner.c:460` | FUNCTIONAL: other device stores (f350/f352); honest two-field form misses by 4 lines (216 vs 212 B) |
| st03 | `func_80105360` | `st03/near_actors.c:488` | FUNCTIONAL: other device stores (f64/f66, f350/f352, f35C/f35E, f360/f362, f37C/f37E, state/f0B); honest two-field form misses by 24 lines (844 vs 820 B) |
| st03 | `Stg_near_actor_init` | `st03/near_actors.c:1969` | FUNCTIONAL: direct-field form misses by 37 lines (428 vs 448 B); the StgSub348 view is a fake overlapping view |
| st08 | `func_80107AE4` | `st08/walkers_and_painter.c:377` | MATCHING |
| st08 | `func_80107C70` | `st08/walkers_and_painter.c:444` | FUNCTIONAL: other device stores (inside sub(8)); honest two-field form misses by 18 lines |
| st08 | `Stg_init_animated_object` | `st08/walkers_and_painter.c:611` | FUNCTIONAL: other device stores (f64/f66, f58/f5A, f60/f62, f44/f46, f48/f4A, f74/pad75, inside f354(8)); honest two-field form misses by 18 lines (344 vs 320 B) |
| st08 | `Stg_near_actor_init` | `st08/near_actors.c:423` | FUNCTIONAL: direct-field form misses by 37 lines (428 vs 448 B); the StgSub348 view is a fake overlapping view |
| st08 | `func_801055A4` | `st08/near_actors.c:1759` | FUNCTIONAL: other device stores (f64/f66, f54/f56, f58/f5A, f44/f46, f48/f4A, f74/pad75, inside sub(8)); honest two-field form misses by 18 lines (404 vs 372 B) |
| st08 | `func_801055A4` | `st08/near_actors.c:1764` | FUNCTIONAL: other device stores (f64/f66, f54/f56, f58/f5A, f44/f46, f48/f4A, f74/pad75, inside sub(8)); honest two-field form misses by 18 lines (404 vs 372 B) |
| st08 | `func_80105C2C` | `st08/near_actors.c:1946` | FUNCTIONAL: other device stores (f54/f56, f64/f66, f58/f5A, f44/f46, f48/f4A, f74/pad75, f350/f352); honest two-field form misses by 14 lines (320 vs 296 B) |
| st08 | `Stg_init_inward_slide` | `st08/near_actors.c:2144` | FUNCTIONAL: other device stores (f64/f66, f54/f56, f58/f5A, f44/f46, f48/f4A, f74/pad75); honest two-field form misses by 13 lines (492 vs 468 B) |
| st08 | `func_8010683C` | `st08/near_actors.c:2301` | FUNCTIONAL: other device stores (f350/f352); honest two-field form misses by 4 lines (216 vs 212 B) |
| st08 | `func_80107620` | `st08/near_actors.c:2789` | MATCHING |
| st0d | `func_80102168` | `st0d/boat_shop_scenes.c:1255` | MATCHING |
| st0d | `func_80102B14` | `st0d/boat_shop_scenes.c:1610` | FUNCTIONAL: StgEnt18 view indexes past f180, plus cast stores on the untyped `init` |
| st0d | `func_80103474` | `st0d/boat_shop_scenes.c:1962` | MATCHING |
| st0d | `func_8010390C` | `st0d/boat_shop_scenes.c:2119` | FUNCTIONAL: halfword split into two byte-field tests (refused 2026-11-03) |
| st0d | `Stg_near_actor_init` | `st0d/near_actors_and_awards.c:480` | skipped: farmhits changes `near_actors_and_awards.c` |
| st0d | `func_80107EF8` | `st0d/near_actors_and_awards.c:1871` | skipped: farmhits changes `near_actors_and_awards.c` |
| st0d | `func_8010964C` | `st0d/near_actors_and_awards.c:2670` | skipped: farmhits changes `near_actors_and_awards.c` |
| st0d | `func_80109834` | `st0d/near_actors_and_awards.c:2723` | skipped: farmhits changes `near_actors_and_awards.c` |
| st0d | `func_80109944` | `st0d/near_actors_and_awards.c:2765` | skipped: farmhits changes `near_actors_and_awards.c` |
| st09 | `func_80107334` | `st09/kind_actors.c:875` | FUNCTIONAL: other device stores (f44/f46, f48/f4A, f64/f66, state/f0B); honest two-field form misses by 78 lines (984 vs 968 B) |
| st09 | `func_80107D28` | `st09/kind_actors.c:1129` | FUNCTIONAL: other device stores (state/f0B); honest two-field form misses by 7 lines (304 vs 300 B) |
| st09 | `func_801088B0` | `st09/kind_actors.c:1449` | FUNCTIONAL: honest form of the other split stores still 6 lines off |
| st09 | `func_80105870` | `st09/ground_attacker.c:993` | skipped: decomp changes `ground_attacker.c` |
| st09 | `Stg_actor_variant_init` | `st09/ground_objects.c:576` | skipped: decomp changes `ground_objects.c` |
| st09 | `func_8010FD88` | `st09/ground_objects.c:3299` | skipped: decomp changes `ground_objects.c` |
| st09 | `Stg_obj_init_links` | `st09/stage_entry_and_linked_chaser.c:525` | FUNCTIONAL: other device stores (f64/f66, f44/f46, f48/f4A, f32C/f32E, f330/f332, f368/f36A, f36C/pad36E, f370/f372, state/f0B); honest two-field form misses by 18 lines (352 vs 328 B) |
| st09 | `func_801035F4` | `st09/stage_entry_and_linked_chaser.c:1776` | FUNCTIONAL: other device stores (f64/f66, f44/f46, f48/f4A, inside pos(8), state/f0B); honest two-field form misses by 26 lines (516 vs 496 B) |
| st00 | `func_80102410` | `st00/scene_cues.c:959` | FUNCTIONAL: other device stores (f64/f66, f44/f46, f48/f4A, inside pos(8), state/f0B); honest two-field form misses by 26 lines (516 vs 496 B) |
| st00 | `func_8010648C` | `st00/leaping_actors.c:751` | FUNCTIONAL: other device stores (state/f0B); honest two-field form misses by 2 lines (252 vs 248 B) |
| st00 | `func_80106974` | `st00/leaping_actors.c:935` | FUNCTIONAL: other device stores (f30C/f30E); honest two-field form misses by 7 lines (416 vs 412 B) |
| st00 | `func_8010E928` | `st00/scene_actors.c:2222` | MATCHING |
| st00 | `func_8010F0B4` | `st00/scene_actors.c:2437` | MATCHING (P2 note: s8 -1 byte stores on u8 pad bytes pad109[2]/pad101[6] kept (the `= 0xFF` form misses by 1 line)) |
| st00 | `func_80104A08` | `st00/charging_actors.c:1140` | FUNCTIONAL: needs a carry temp across a store (refused 2026-11-02) |
| st00 | `func_801078B8` | `st00/interactive_objects.c:828` | FUNCTIONAL: other device stores (f64/f66, inside pad101(7), state/f0B); honest two-field form misses by 10 lines (668 vs 656 B) |
| st00 | `func_8010A844` | `st00/interactive_objects.c:2314` | FUNCTIONAL: other device stores (f64/f66, inside pos(8), state/f0B); honest two-field form misses by 18 lines (396 vs 388 B) |
