# m7-solsw20 r1: bounded FUNCTIONAL-to-MATCHING retry log

Base: `89ed4096a3799e4428f0490726b41e1be27de4b2`. All 34 owned functions were measured with `tools/diff.py FUNC --nonmatching --unit UNIT` at the configured flags. Main `game.c` uses -G32; `shadow.c`, `nearobj_slots.c` and overlays use -G0. No compiler settings changed. Ten baseline byte matches retain documented devices.

Outcome: **1 promoted / 2 misses / 31 untried conversion forms**. Untried means measured and audited, but no new form selected; earlier logged forms were not repeated. All trial edits for misses were restored. No permuter, farm test or local PC test was run.

## Fresh forms measured

Edited-source measurements used `--by-name` because the linked ELF was stale; their baseline was measured in the same mode. The main promotion was then rebuilt and confirmed with the normal address-resolved diff and full `make check`.

### main `Title_toggle_stage`: promoted (100 B)

11-02 complete-arm duplication: put `D_800C1B61[0] = 0` after the stage selection in **each** arm, leaving `D_800C1B92` and the task-restart call shared. This is a fresh branch form beyond the previously logged final-two-store swap. By-name baseline: 10 lines / score 365; sub-index-only arm duplication: 2 / 10, both remaining differences relocations. Plain C promotion and normal rebuild: **MATCH**. Existing assembly-derived aliased-task fixture remains registered and unchanged. Other fresh variants: duplicate both resets 4 / 70; duplicate complete tails including call 13 / 770, 108 B; duplicate transition store alone 8 / 100; put sub-index clear before stage store in both arms 4 / 70; reverse both resets in duplicated arms 8 / 100. No scheduling barrier or constant local used.

### st14 `func_8010CDB0`: unchanged (1076 B target)

Closest nonzero baseline: 4 lines / score 20 / 1076 B. Prior product temporaries, operand order and local reuse were skipped. New algebraic endpoint forms were measured in both interpolation cases, with unsigned summation and a signed interpretation before division to preserve low-word arithmetic:

- End heading weighted by total plus remaining-count times (start minus end): 52 lines / score 1280 / 1084 B.
- Start heading weighted by total plus elapsed-count times (end minus start): 64 lines / score 1920 / 1092 B.

Neither improves the baseline. No body change retained. These are ordinary arithmetic forms, not a request for an extra ruling.

### st08 `func_80105F1C`: unchanged (420 B target)

Baseline: 4 lines / score 310 / 416 B in this tree (earlier logs sometimes counted only two instruction differences). The already logged typed-tail-only form was not repeated. New combinations use the existing `StgSubHit` block for `hits` and the correctly typed pass to `func_80105B9C`, together with a distinct independent-store order (11-02 field-plus-typed-pass and 11-01 independent stores):

- Bounce y velocity before clearing z velocity: 14 lines / score 380 / 416 B.
- Fixed z coordinate before fixed y: 12 lines / score 355 / 416 B.
- Bounce state increment before the two velocity stores: 8 lines / score 335 / 416 B.

No improvement retained. Earlier D7 single-use-address and alias-local forms remain excluded.

## Complete pool audit

Baseline figures include relocation differences as reported by the tool. A baseline MATCH does not establish a legal promotion.

| File | Function | Initial distance | Result / reason | Earlier record |
|---|---|---|---|---|
| `src/main/game.c` | `func_80011C90` | 59 differing lines, size 620 vs 628 bytes (score 1934) | D1 volatile-counter / file-cut boundary; compiler changes forbidden. | `hard-m7-mainfix1.md` |
| `src/main/game.c` | `Frame_vsync_cb` | 7 differing lines, size 36 vs 40 bytes (score 340) | D1 counter addressing; no finer cut or compiler change allowed. | `hard-m7-mainfix1.md` |
| `src/main/game.c` | `func_80012BC4` | 29 differing lines, size 192 vs 188 bytes (score 1445) | TCB/gp allocation; cursor and per-slot reload already tried. | `hard-m7-mainretry3.md` |
| `src/main/game.c` | `func_800131FC` | 7 differing lines (score 35) | Parked zero-index local remains D4; direct, goto and named table forms already tried. | `hard-m7-retry3a.md` |
| `src/main/game.c` | `func_800133D8` | 9 differing lines, size 52 vs 64 bytes (score 345) | D1 absolute store boundary; compiler/file changes forbidden. | `hard-m7-mainfix1.md` |
| `src/main/game.c` | `Title_toggle_stage` | 10 differing lines (score 505) | Promoted by duplicating only the sub-index clear in both arms (11-02 arm duplication). | `hard-m7-solsw20.md` |
| `src/main/game.c` | `func_800137D4` | 13 differing lines (score 275) | OT argument registers; typed rows, index locals and pointer forms already tried. | `hard-m7-mainretry3.md` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_8010CDB0` | 4 differing lines (score 20) | MISS: two endpoint-factored interpolation forms; baseline retained. | `hard-m7-singlerule1.md` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_8010E03C` | MATCH | D7 +0x500 address passed once across calls; 11-03 permits loads only. | `hard-m7-retry7b.md` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_8010E0B0` | MATCH | D7 +0x500 pointer used once; no second field access or typed pass plus field. | `hard-m7-stagefam7.md` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_801107AC` | MATCH | D2 self-store/address device; no fresh permitted form. | `hard-m7-retry7b.md` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_801115E0` | 75 differing lines, size 728 vs 772 bytes (score 4176) | Frame gap / dead SVECTOR; no single original sibling covers the gap. | `hard-m7-stagebig1.md` |
| `src/main/shadow.c` | `func_8002C794` | 64 differing lines, size 304 vs 312 bytes (score 2170) | Typed queue and packed-value forms already tried; register/alias scheduling remains. | `hard-m7-mainretry3.md` |
| `src/main/shadow.c` | `func_8002C8CC` | 47 differing lines, size 320 vs 324 bytes (score 1858) | Typed queue/cursor forms already tried; index and byte offset allocation remains. | `hard-m7-mainretry3.md` |
| `src/main/shadow.c` | `Shadow_draw_queued_quad` | 7 differing lines, size 984 vs 968 bytes (score 433) | Defined SVECTOR padding initialization is required; removing it reads uninitialized data. | `hard-m7-retry4a.md` |
| `src/ovl/st09/leapers.c` | `func_80116104` | MATCH | D7 one-field +0xCC pointer across call; typed view has no second existing use. | `hard-m7-stagefam2.md` |
| `src/ovl/st09/leapers.c` | `func_801161E0` | MATCH | D7 flags field only; repeated accesses to that field count once. | `hard-m7-stagefam2.md` |
| `src/ovl/st09/leapers.c` | `func_8011661C` | MATCH | D7 heading field read twice still counts once under 11-02. | `hard-m7-retry2a.md` |
| `src/main/nearobj_slots.c` | `func_80035508` | MATCH | Unused frame word with no single sibling covering it; zero is device-bearing. | `hard-m7-retry3a.md` |
| `src/main/nearobj_slots.c` | `func_80035724` | 17 differing lines, size 432 vs 452 bytes (score 1000) | Sibling frame already retried; arm-tail cross-jump persists. | `hard-m7-mainrule1.md` |
| `src/ovl/st02/flight_motion.c` | `func_8010469C` | 7 differing lines (score 580) | Early OT/tag reads across stores remain D10; no opaque call, so 11-03 load ruling does not apply. | `hard-m7-retry10b.md` |
| `src/ovl/st02/flight_motion.c` | `func_80105AB8` | MATCH | Private unused frame pad; no covering original sibling. | `hard-m7-retry10b.md` |
| `src/ovl/st05/roamers_and_spawns.c` | `func_801090AC` | MATCH | One-field pointer across calls remains D7. | `hard-m7-retry4a.md` |
| `src/ovl/st05/roamers_and_spawns.c` | `func_8010A9EC` | 6 differing lines, size 640 vs 644 bytes (score 280) | Shadow-copy/y-update dependent stores; typed/callee-correct forms already logged, no fresh covered form. | `hard-m7-stagefam3.md` |
| `src/ovl/st08/near_actors.c` | `func_80103ED0` | 38 differing lines, size 540 vs 552 bytes (score 704) | One-use table address across opaque calls remains D7/F354; arm duplication already ruled. | `hard-m7-retry7c.md` |
| `src/ovl/st08/near_actors.c` | `func_80105F1C` | 4 differing lines, size 416 vs 420 bytes (score 310) | MISS: typed hit block plus three independent store orders; all worse, original retained. | `hard-m7-stagesingle1.md` |
| `src/ovl/st10/area_spawns_and_near_actors.c` | `Stg_actor_shadow_step` | 7 differing lines, size 640 vs 644 bytes (score 285) | Typed tail and real effect-word array already tried; shadow-y/call setup and missing nop persist. | `hard-m7-stagerule1.md` |
| `src/ovl/st10/area_spawns_and_near_actors.c` | `func_80101F5C` | 55 differing lines, size 408 vs 388 bytes (score 4819) | One-field sub-record D7; typed/byte-copy variants already tried. | `hard-m7-stagefam3.md` |
| `src/ovl/st1a/quad_actors_shutters.c` | `func_80124158` | 105 differing lines (score 3746) | Stage-watch control flow/register allocation; prior field-order/local forms exhausted. | `hard-m7-stagefam1.md` |
| `src/ovl/st1a/quad_actors_shutters.c` | `func_80125E80` | 145 differing lines, size 892 vs 932 bytes (score 6532) | Spawn-pass loops/allocation remain far off; no new ruling covers the residual. | `hard-m7-stagefam2.md` |
| `src/ovl/st00/interactive_objects.c` | `func_80107060` | 21 differing lines, size 344 vs 352 bytes (score 693) | Early +0x308 pointer has one +0x30C store only; D7 remains. | `hard-m7-retry11b.md` |
| `src/ovl/st05/vertical_scene_actors.c` | `func_80110214` | MATCH | Cancelling pointer steps remain D2; typed two-field tail and plain countdown already tried. | `hard-m7-stageasm49.md` |
| `src/ovl/st0d/boat_shop_scenes.c` | `func_801042D0` | 22 differing lines, size 364 vs 372 bytes (score 548) | Outgoing extra words cannot justify conflicting three-argument allocator ABI. | `hard-m7-stagefam3.md` |
| `src/ovl/st1a/terminal_messages.c` | `func_8012C1C0` | 17 differing lines (score 405) | Cell/byte allocation; consumed-local reuse and operand/compare forms already tried. | `hard-m7-singlerule1.md` |

## Exact families outside this pool

The promoted main function has no family in `tools/families.py`. No copies outside the pool were edited. For the audited pool members with exact families, the other copies are:

- `st14:func_801107AC` (244 B): `st00:func_80110070`, `st05:func_80122764`, `st06:func_8011DEA8`, `st09:func_80113878`, `st0a:func_80112638`, `st0b:func_80111558`, `st13:func_80102C7C`, `shl_05:func_800D935C`.
- `st1a:func_80124158` (1216 B): `st00:func_80111810`, `st09:func_801179AC`, `st0e:func_8010918C`, `st13:func_80105088`, `st14:func_801012CC`, `st1d:func_801109A4`.
- `st00:func_80107060` (352 B): `st09:func_8010A68C`, `st0e:func_801019DC`, `st13:func_8010C0DC`, `st14:func_801087E0`, `st1a:func_8010D124`, `st1d:func_80113788`.
- `st05:func_8010A9EC`, `st10:Stg_actor_shadow_step` (644 B): `st06:Stg_actor_shadow_step`, `st0a:Stg_actor_shadow_step`, `st0c:func_80101E90`, `st11:func_801007CC`.
- `st08:Stg_wander_pick` (552 B): `st03:Stg_wander_pick`, `st04:Stg_wander_pick`, `st05:Stg_wander_pick`, `st06:Stg_wander_pick`, `st12:Stg_wander_pick`.
- `st10:func_80101F5C` (388 B): `st05:func_8010B438`, `st06:func_80108F6C`, `st0a:func_801029CC`, `st0c:Stg_hopper_chase_player`, `st11:func_80101218`.
- `st1a:func_80125E80` (932 B): `st09:func_8011A09C`, `st0e:func_8010D448`, `st13:func_80108B70`, `st14:func_80104B38`.
- `st14:Stg_hoverer_chase_player` (772 B): `st03:func_801125F8`, `st05:func_8012478C`, `st0e:Stg_hoverer_chase_player`, `st1a:func_80120950`.
- `st09:func_801161E0` (268 B): `st0e:func_8010645C`, `st13:func_80103C20`.
- `st09:Stg_start_hit_knockback` (220 B): `st0e:Stg_start_hit_knockback`, `st13:func_80103B44`.
- `st09:Stg_leaper_turn_back_step` (168 B): `st0e:Stg_leaper_turn_back_step`, `st13:Stg_leaper_turn_back_step`.
- `st0d:func_801042D0` (372 B): `st0b:func_80111E90`.
- `st14:func_8010E0B0` (252 B): `st0e:func_80100BAC`.
- `st05:Stg_turn_relative_to_player` (236 B): `st03:Stg_turn_relative_to_player`.
- `main:Frame_vsync_cb` (40 B): `logo:Logo_vsync_cb`.

## Questions

None. Every retained form is covered by the current rulings. No questionable candidate was promoted.
