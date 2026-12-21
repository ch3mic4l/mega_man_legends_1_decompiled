# Woods carrier hit classes (P-S63)

The earned road loadout already has an accepted attack. This corrects the
hypothesis that the buster is excluded by the carrier's class mask. It does
not establish a carrier return, a boss defeat, or earned flag `0x604`.
The inherited `card-woods-boss-604` remains a forge.

## Acceptance and direction of a hit word

`src/ovl/st0a/near_actors.c:func_8010490C` first requires a nonzero low
24-bit amount. It then requires any bit in `0x38000000` and carrier
`f328 & 8`. It adds the amount to `f332`; bit `0x20000000` returns the
carrier immediately, otherwise the accumulated amount must reach descriptor
byte `0x29`. The captured descriptor value is 30. Accumulation also decays
in the carrier's ordinary step (`func_80104154`, halfword `+0x332`), so
two separated weak hits are not equivalent
to a 32-damage hit. A return sets `f09 = 1`, clears the halfword at `0xA`
and accumulation, and faces opposite the owner.

`src/main/nearobj_table.c:func_800341BC` stores its seventh argument `g`
in `Nearobj_entry_value`; `Nearobj_append_pair` is the swept two-position variant.
Outgoing attack words must be read at the producer. A reciprocal enemy
contact word observed on a shot or carrier does not identify the buster's
outgoing word. Passive queue captures identify
`Projectile_queue_homing_contact -> 0x08000020` on the earned Power Raiser beta loadout.
This supplies both the accepted class and 32 damage, exceeding 30.

The boss's ordinary damage reader is different:
`src/ovl/st0a/woods_boss.c:func_8010EBE8` accepts `0x18000000` but
rejects `0x20000000`. Nonzero ordinary damage reduces life. A lethal hit
requires `Player_disable_hits_if_alive()`; otherwise life is held at 1. State 8 starts the
death sequence. `func_8010E254` state 3 sets `0x604` after its animation
completion condition. A class-20 carrier interrupt is therefore not by
itself proof of ordinary boss damage or defeat.

## Sources usable or potentially present in Woods

The class column lists accepted bits, not a requirement that the entire top
byte equal that value. Composite words such as `0x28000008` contain both
class-08 and class-20 bits. A zero low24 amount still fails the first gate.

| Class bits | Writer | Producer / action | Earned road ownership or Woods presence |
|---|---|---|---|
| 08 | main `Projectile_queue_homing_contact` | Main buster; `Weapon_get_slot_hit_value(player, 1)` supplies damage | Owned, unlimited ammunition. Power Raiser beta already raises damage to 32. Observed outgoing word `0x08000020`. |
| 08 + 20 | main `func_800435F8` (the `QUEUE_CALL` macro) | Attached actor effect follows owner positions `+0x400` or `+0x418`, word `0x28000008`; setup `func_800433FC` | Normal-arm ground kick, owned without buying a part. Remove Splash Mine in START → Special Weapons; TRIANGLE then reaches setup `func_800433FC`. Passive capture `unequip-confirm` records row0, effect code80 and this outgoing word. Airborne carrier contact is not established. |
| 10 | main `func_800441CC` | Explosion/effect damage from `D_80097DDC`; Splash Mine ends through this handler | Splash Mine slot11 already equipped, energy24. Thus no new weapon development is needed for class10. A kicked carrier bomb also explodes through this handler: `kick-trajectory` captures `0x1000000A` (damage10). The direct player-damage branch is not outgoing player damage. |
| 10 + 20 | main `func_800441CC` | Special effect branch `0x31000000` | Zero low24: cannot interrupt the carrier by that word alone. |
| 10; or 10 + 20 | main `Effect_scale_draw_step` | Effect of unresolved identity: normally `0x10000008`, type6 `0x30000000` | Common code, but no input-earned Woods instance established. Type6 has zero low24. Not a proved environment or weapon source. |
| 08 | st0a `func_8010FD54`, `func_8010FF18` | Stage projectile with amount in signed `f0E` (initializer chooses 4, 8 or32 from flags) | Present in arena captures. Not an owned weapon; enemy projectile contact does not prove a player-controlled carrier hit. |
| 08 | st0a `func_80110438` | Homing projectile, table `D_801163F8[f0D]` OR `0x49000000` | Stage projectile; distinct from the carrier's bomb. Presence alone does not establish the collision pairing needed to redirect it. |
| 08 | st0a `func_8011191C` | Carrier's carried/dropped bomb contact registration, `0x08000000` | Present, but zero low24. Its own contact word cannot satisfy the carrier damage gate. |
| 08 | st0a `func_80112AC8`, `func_80112D24`, `func_80112F3C` | Stage projectile variants, amount `f0D` | Code exists in Woods overlay; exact live variant / ownership not established. Not an earned weapon source. |
| 08 | st0a `Stg_near_obj_register` | Near-object projectile registration (`0x08000005` or player table damage) | Conditional stage object code. A live usable instance in this arena was not established. |
| 10 | st0a `func_8010C0A0` | Direct boss damage synthesis on lethal returned-bomb / other flagged damage paths | Internal consequence, not a player weapon. Mask `0x400` subtracts descriptor byte `0xB`; byte is255 in the capture. Six such returns leave6 from1536; the seventh is lethal if no other damage occurs. |

The current ordinary road save owns Power Raiser beta (flag `0x50D`, part14)
and Turbo Charger beta (`0x50F`, part16), equips14/16, and has buster levels
1/1/0/0, 130z, maximum HP80 and Splash Mine energy24. P-S53's existing
`config/pc_play_road_stage10_shop.press` buys these for200z and120z from the
input-earned City Hall heal card's450z. This existing route supplies class08.
Splash Mine development consumes the Mine Kit (`0x558`): the rescued shop
man's ST04 area0 dialogue grants it; Roll's Flutter development dialogue
consumes it and grants slot11 (flag `0x4CB`). The earned road card already
has that result, so class10 has no further purchase cost here.

A fresh ordinary-input shop capture in this task also shows Range Booster
beta for160z. Power Raiser beta plus Range Booster beta costs360z, within
450z, replacing the120z Turbo Charger purchase. The ordinary-input `shop-range-road` experiment buys and equips that pair: flags `0x50D/0x50E`, parts14/15, levels1/0/1/0 and90z. Its recorded onward walk fails to reach Woods: at30351 it is still stage5, window24, (-6111,-1,9183), HP48. This proves acquisition and equipment, not a completed range detour or a change to the accepted road-card milestone. At range level0,
`func_80037634(player, 1)` gives18 for the buster's flight lifetime; level1
gives22. The existing damage32 is sufficient; reach and collision clearance
remain separate conditions.

## Other special-weapon writers

Slots are the game's internal special-weapon slots, matched to the recipe
list already documented in `docs/pc-playthrough.md`. These overlays can be
loaded for the equipped weapon; their existence does not give the save that
weapon. Only slot11 is owned on the earned road card. No acquisition route
for the other slots was established here. Ingredient flag lists are recipe
requirements, not proof that a chest is reachable before Woods.

| Slot / weapon | Accepted writer(s) | Class bits | Required ingredient flags |
|---|---|---|---|
| 2 Machine Buster | shl_02 `Stg_near_obj_register` | 08 | 55B |
| 3 Powered Buster | shl_03 `Shl03_register_collision` | 08 | 559 |
| 4 Drill Arm | shl_04 `Shl04_register_follow_collision` | 08 | 562 |
| 5 Grenade Arm | shl_05 `Shl05_dispatch_and_register_shot` | 08 | 55A |
| 6 Spread Buster | shl_06 `Shl06_register_collision` | 08 | 566,567,568 |
| 7 Vacuum Arm | no accepted collision writer found in shl_07 | none established | 55E,55F,560 |
| 8 Active Buster | shl_08 `func_800D8E38` | 08 | 563 |
| 9 Blade Arm | shl_09 `Shl09_update_attachment_matrix`, `Shl09_register_forward_span`; `Shl09_register_flying_collision` | 08+20 for span, 08 for flying | 564,565 |
| 10 Grand Grenade | shl_0a `func_800D8E48` | 08; subsequent explosion uses main handler | 561 |
| 11 Splash Mine | shl_0b `Shl_update_effect_contact`; main `func_800441CC` | 08 contact, 10 explosion | 558; already owned |
| 12 Shield Arm | shl_0c `func_800D8D74` | 08+20, word `0x28000001` | 55C,55D |
| 13 Shining Laser | shl_0d `Shl_append_beam_segments` | 08 | 569,56A,56B |

## Literal queue-writer inventory

The following inventory is a source search of both registration functions,
using argument7 for the sphere form and argument9 for the swept form,
and selecting expressions with literal accepted mask bits. Macro
`QUEUE_CALL` is attributed to its enclosing user `func_800435F8`, rather
than the preceding function. Repeated call sites in a function are grouped.
This is a literal-writer inventory, **not a completed proof over arbitrary
dynamic words**. It omits queue implementations/declarations and does not
infer weapon ownership from function names. The remaining table-driven
whole-word registrations require separate value/producer tracing. Other
stage overlays' code is not loaded as Woods stage0A code; their rows are
not evidence of an object available in the Woods arena.

| Source | Writer | Outgoing expression(s) |
|---|---|---|
| `src/main/weapon_attacks.c` | `func_800435F8` | `0x28000008` |
| `src/main/weapon_attacks.c` | `Projectile_queue_homing_contact` | `t \| 0x08000000` |
| `src/main/stage_fx.c` | `func_800441CC` | `0x31000000`; `value \| 0x10000000` |
| `src/main/effect_scale_radial.c` | `Effect_scale_draw_step` | `0x10000008`; `0x30000000` |
| `src/ovl/shl_02/aimed_shot.c` | `Stg_near_obj_register` | `0x08000005`; `player_val \| 0x08000000` |
| `src/ovl/shl_03/trail_shot.c` | `Shl03_register_collision` | `contact_value \| 0x88000000` |
| `src/ovl/shl_04/follow_effect.c` | `Shl04_register_follow_collision` | `contact_value \| 0x88000000` |
| `src/ovl/shl_05/landing_shot.c` | `Shl05_dispatch_and_register_shot` | `D_80089C6C[D_800B56CC].f0 \| 0x08000000` |
| `src/ovl/shl_06/spread_shot.c` | `Shl06_register_collision` | `contact_value \| 0x88000000` |
| `src/ovl/shl_08/homing_shot.c` | `func_800D8E38` | `contact_value \| 0x88000000` |
| `src/ovl/shl_09/attached_effect.c` | `Shl09_update_attachment_matrix` | `contact_value \| 0x28000000` |
| `src/ovl/shl_09/attached_effect.c` | `Shl09_register_forward_span` | `contact_value \| 0x28000000` |
| `src/ovl/shl_09/attached_effect.c` | `Shl09_register_flying_collision` | `Shl09_flying_contact_values[(s8)level] \| 0x08000000` |
| `src/ovl/shl_0a/ballistic_shell.c` | `func_800D8E48` | `damage \| 0x88000000` |
| `src/ovl/shl_0b/timed_effect.c` | `Shl_update_effect_contact` | `rec->tail.ending \| 0x08000000` |
| `src/ovl/shl_0c/player_bound_effect.c` | `func_800D8D74` | `0x28000001` |
| `src/ovl/shl_0d/segmented_beam.c` | `Shl_append_beam_segments` | `beam->color \| 0x08000000` |
| `src/ovl/st00/scene_actors.c` | `func_8010F354` | `0x08000000` |
| `src/ovl/st00/scene_actors.c` | `func_8011032C` | `tail->f08 \| 0x09880000` |
| `src/ovl/st05/stage_objects.c` | `func_80120560` | `*(s8 *)&obj->f0E \| 0x08000000` |
| `src/ovl/st05/stage_objects.c` | `func_80120724` | `*(s8 *)&rec->f0E \| 0x08000000` |
| `src/ovl/st05/stage_objects.c` | `func_80121A48` | `0x08000000` |
| `src/ovl/st05/stage_objects.c` | `func_80124F9C` | `0x08800000` |
| `src/ovl/st05/stage_objects.c` | `func_80125880` | `0x08880000` |
| `src/ovl/st05/stage_objects.c` | `func_80125C8C` | `0x08880000` |
| `src/ovl/st05/stage_objects.c` | `Stg_near_obj_register` | `0x08000005`; `player_val \| 0x08000000` |
| `src/ovl/st06/leashed_scene_actors.c` | `St06_queue_joint_4_near_entry` | `0x64000010` |
| `src/ovl/st06/flyers_and_routes.c` | `func_8011D18C` | `0x08000000` |
| `src/ovl/st08/near_actors.c` | `func_80105B9C` | `0x0C800000` |
| `src/ovl/st08/awards_and_trials.c` | `func_8010BD3C` | `0x0C800000` |
| `src/ovl/st09/slam_and_throwables.c` | `func_80112B5C` | `0x08000000` |
| `src/ovl/st09/slam_and_throwables.c` | `func_80113D08` | `rec->f0D \| 0x08000000` |
| `src/ovl/st09/slam_and_throwables.c` | `func_80113F64` | `r->f0D \| 0x08000000` |
| `src/ovl/st09/slam_and_throwables.c` | `func_8011417C` | `r->f0D \| 0x08000000` |
| `src/ovl/st09/slam_and_throwables.c` | `func_801144E8` | `tail->f08 \| 0x09880000` |
| `src/ovl/st09/leapers.c` | `func_80115A0C` | `((rec->f03 & 0x7F) * 2) \| 0x29000000` |
| `src/ovl/st0a/shots_and_particles.c` | `func_8010FD54` | `*(s8 *)&r->f0E \| 0x08000000` |
| `src/ovl/st0a/shots_and_particles.c` | `func_8010FF18` | `(s8)r->f0E \| 0x08000000` |
| `src/ovl/st0a/shots_and_particles.c` | `func_80110438` | `D_801163F8[r->f0D] \| 0x49000000` |
| `src/ovl/st0a/shots_and_particles.c` | `func_8011191C` | `0x08000000` |
| `src/ovl/st0a/shots_and_particles.c` | `func_80112AC8` | `rec->f0D \| 0x08000000` |
| `src/ovl/st0a/shots_and_particles.c` | `func_80112D24` | `r->f0D \| 0x08000000` |
| `src/ovl/st0a/shots_and_particles.c` | `func_80112F3C` | `r->f0D \| 0x08000000` |
| `src/ovl/st0a/shots_and_particles.c` | `Stg_near_obj_register` | `0x08000005`; `player_val \| 0x08000000` |
| `src/ovl/st0b/effects_and_shots.c` | `func_8010F534` | `*(s8 *)&rec->f0E \| 0x08000000` |
| `src/ovl/st0b/effects_and_shots.c` | `func_8010F6F8` | `(s8)rec->f0E \| 0x08000000` |
| `src/ovl/st0b/effects_and_shots.c` | `func_8010FC18` | `D_8011B640[obj->f0D] \| 0x49000000` |
| `src/ovl/st0b/effects_and_shots.c` | `func_8011083C` | `0x08000000` |
| `src/ovl/st0c/turning_and_leashed_actors.c` | `func_80108CDC` | `*(s8 *)&rec->f0E \| 0x08000000` |
| `src/ovl/st0c/turning_and_leashed_actors.c` | `func_80108EA0` | `(s8)rec->f0E \| 0x08000000` |
| `src/ovl/st0c/route_and_facing_actors.c` | `Stg_near_obj_register` | `0x08000005`; `player_val \| 0x08000000` |
| `src/ovl/st10/walker_and_shots.c` | `func_8010A700` | `*(s8 *)&obj->f0E \| 0x08000000` |
| `src/ovl/st10/walker_and_shots.c` | `func_8010A8C4` | `*(s8 *)&rec->f0E \| 0x08000000` |
| `src/ovl/st10/walker_and_shots.c` | `func_8010AD74` | `0x08880000` |
| `src/ovl/st10/walker_and_shots.c` | `Stg_near_obj_register` | `0x08000005`; `player_val \| 0x08000000` |
| `src/ovl/st11/npcs_and_shooters.c` | `func_801071A0` | `*(s8 *)&obj->f0E \| 0x08000000` |
| `src/ovl/st11/npcs_and_shooters.c` | `func_80107364` | `(s8)obj->f0E \| 0x08000000` |
| `src/ovl/st11/npcs_and_shooters.c` | `Stg_near_obj_register` | `0x08000005`; `player_val \| 0x08000000` |
| `src/ovl/st13/stage_entry_and_ruins_foes.c` | `func_80101F60` | `0x08000000` |
| `src/ovl/st13/stage_entry_and_ruins_foes.c` | `func_8010310C` | `rec->f0D \| 0x08000000` |
| `src/ovl/st13/stage_entry_and_ruins_foes.c` | `func_80103368` | `rec->f0D \| 0x08000000` |
| `src/ovl/st13/stage_entry_and_ruins_foes.c` | `func_80103580` | `rec->f0D \| 0x08000000` |
| `src/ovl/st13/stage_entry_and_ruins_foes.c` | `func_80104B68` | `0x68000010` |
| `src/ovl/st13/stage_entry_and_ruins_foes.c` | `func_80104C9C` | `0x68000010` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_8010FA90` | `0x08000000` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_80110C3C` | `rec->f0D \| 0x08000000` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_80110E98` | `rec->f0D \| 0x08000000` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_801110B0` | `rec->f0D \| 0x08000000` |
| `src/ovl/st14/boss_and_lake_group.c` | `func_801123AC` | `0x08000020` |
| `src/ovl/st17/point_actors_shots.c` | `func_80110774` | `*(s8 *)&obj->f0E \| 0x08000000` |
| `src/ovl/st17/point_actors_shots.c` | `func_80110938` | `*(s8 *)&r->f0E \| 0x08000000` |
| `src/ovl/st17/point_actors_shots.c` | `func_80110E58` | `D_8011C110[r->f0D] \| 0x49000000` |
| `src/ovl/st17/point_actors_shots.c` | `Stg_near_obj_register` | `0x08000005`; `player_val \| 0x08000000` |
| `src/ovl/st19/proximity_actor_shots.c` | `func_80109BB4` | `*(s8 *)&r->f0E \| 0x08000000` |
| `src/ovl/st19/proximity_actor_shots.c` | `func_80109D78` | `*(s8 *)&rec->f0E \| 0x08000000` |
| `src/ovl/st19/proximity_actor_shots.c` | `func_8010A298` | `D_8011807C[rec->f0D] \| 0x49000000` |
| `src/ovl/st1a/boss_and_shots.c` | `func_8011F578` | `*(s8 *)&record->f0E \| 0x08000000` |
| `src/ovl/st1a/boss_and_shots.c` | `func_8011F73C` | `*(s8 *)&record->f0E \| 0x08000000` |
| `src/ovl/st1a/boss_and_shots.c` | `func_8011FFAC` | `record->f0D \| 0x08000000` |
| `src/ovl/st1a/boss_and_shots.c` | `func_80120208` | `rec->f0D \| 0x08000000` |
| `src/ovl/st1a/boss_and_shots.c` | `func_80120420` | `rec->f0D \| 0x08000000` |
| `src/ovl/st1a/boss_and_shots.c` | `func_80121418` | `0x09000030` |
| `src/ovl/st1a/effects.c` | `func_801289F4` | `0x68000010` |
| `src/ovl/st1a/effects.c` | `func_80128B28` | `0x68000010` |
| `src/ovl/st1a/effects.c` | `func_8012A270` | `color \| 0x10000000` |
| `src/ovl/st1d/enemy_shots.c` | `func_8010F9B4` | `*(s8 *)&rec->f0E \| 0x08000000` |
| `src/ovl/st1d/enemy_shots.c` | `func_8010FB78` | `(s8)rec->f0E \| 0x08000000` |
| `src/ovl/st1d/enemy_shots.c` | `func_801101C4` | `rec->f0D \| 0x08000000` |
| `src/ovl/st1d/enemy_shots.c` | `func_80110420` | `rec->f0D \| 0x08000000` |
| `src/ovl/st1d/enemy_shots.c` | `func_80110638` | `rec->f0D \| 0x08000000` |

## Capture limits

All exploratory captures are passive reads or ordinary inputs, under
`build/pc/segroute63/`; no RAM write, forged equipment or changed timing.
The frozen CPU CD-timing model was used throughout. Private `.mcd` files,
JSON traces and screenshots are evidence kept outside Git.

The `manual-side-range` trace first reduces boss life1536 to1504 at11994,
with carrier return count0 and accumulation0. The stop label in that
exploratory driver says "first carrier interruption" when either boss life
falls or a carrier returns; **that label is not evidence of an interrupt**.
`manual-side-continue` reaches boss life1440 (three32-damage hits) but ends
at17586 with player HP0, no carrier returns and no `0x604`. No PC probe
errors were reported. This proves a damaging buster trajectory, not a win.

At the longer side position, a passive queue trace finds a buster expiring
about223 units from the carrier. At the closer position, shots reach the
boss's upper geometry and stop short of the carrier. The collision lists
contain flat steps (type1/type2 boxes), not a demonstrated ramp: the main
roof heights in the captured pose are978,738 and634. Position, range,
shot radius and the carrier's short exposed interval must all be satisfied;
an accepted class alone does not solve these geometric conditions.


## Ground kick and collision follow-up

The normal arm needs no development or money. `func_80060618`'s special-weapon
removal branch clears player `+0x170` and `+0x44F`. With no special weapon,
`Player_start_hit_effect` selects metadata row0 (effect code80), whose main effect
dispatch reaches `func_800433C0` / `func_800433FC` and the accepted
`func_800435F8` word. The `unequip-confirm` input sequence, from the ordinary
road card and the existing mine-gauge prefix, reaches those functions at
10867/10868 and10882/10883 after TRIANGLE at10860 held30 passes. Thus removing
the weapon exposes the kick; a developed Drill or Blade Arm is not required.

`kick-bomb` uses that normal arm. At11128 a dropped bomb first changes to
state [1,0,1] with velocity (-7850,-2048,-2342), toward the boss. It lands at
11164 in state [3,0,1], at (-6883,-1,7171); the boss is at
(-7881,-2,7026), still about1000 units away. The explosion's captured
outgoing word is `0x1000000A`. Boss life stays1536, and the player dies at
12716 with `0x604` clear. The driver's `kicked=16` counts repeated samples
of the kicked state, not16 distinct kicks. A fixed-input passive replay to
12717 has no probe errors. The jump-and-kick follow-up reaches13060 with
HP0, boss life1536 and no kicked state; no airborne kick success is claimed.

`func_80111C3C` explains the redirect: class20 in the bomb's `f9C` starts
stateA1, chooses horizontal velocity from the player's heading and sets
upward velocity. Its ordinary `func_8011191C` registration still has zero
low24 damage. `func_8011272C` creates the later explosion. Neither the
redirect nor an explosion by itself proves the boss's returned-carrier
`f440 & 0x400` event. The boss's separate `0x4000` event is the phase-one
gauge break, not an established kicked-bomb reward.

A passive map inspection at 11000 identifies raised collision boxes around
the arena. Ordinary inputs subsequently reach the 193-high step at
(-7945,-193,3810), pass 10382, HP64 (`arena-step`), then the northwest
385-high shelf at (-9278,-385,3810), pass 10566, HP64 (`arena-step8`).
A separate jump reaches the north shelf at (-7462,-488,3530), pass 10446,
HP64 (`north-shelf`; this endpoint is still airborne). Therefore the raised
geometry is traversable; a fresh ground jump's measured height of 172 is
not an upper bound on progress through adjacent steps and the near-wall
jump behavior.

The northwest firing attempt ends at 11210 with HP0, boss life1536,
accumulation0, return count0 and `0x604` clear. The north firing attempt
ends at 10974 with the same boss/interrupt results and HP0. Nearby kind51
actors remain alive, and hits displace the player from the shelf. These
captures prove ledge access, not a stable firing position or carrier contact.
Leaving manual aim also resets pitch. No earned `0x604`, replacement Woods
card or earned Cardon continuation was produced in this bounded attempt.

The `north-clear-fire` follow-up holds ordinary R2 + SQUARE before manual
aim. It ends at 11638, HP0, boss life1536, return count0, accumulation0,
and `0x604` clear. The three observed kind51 actors retain life448; that
auto-aim sequence did not clear them. No enemy identity or invulnerability
conclusion is inferred from those unchanged values.

The literal inventory above is intentionally incomplete as a global
producer census. Dynamic whole-word registrations outside Woods and the
special-weapon recipe ingredients' earliest acquisition routes remain
unresolved. They are not evidence that an accepted attack is unavailable:
the earned buster, mine and unequipped-arm kick already settle availability
for this save. The exact remaining route condition is a nonzero accepted
carrier hit while `f328 & 8`, followed by its return and the boss death
sequence. This attempt records neither condition as achieved.

The final mapped eastern approach (`east-stair`) follows the 193/385/577/769
steps and reaches (-6526,-769,4423) at 10610 with HP64. `east-fire` then
ends at 11254, (-6592,-832,3715), HP0, boss life1536, return count0,
accumulation0 and `0x604` clear. There are no probe errors. This further
rules out an inability to reach the high ledge; it does not establish a
carrier shot. Height also affects the boss's action selection:
`func_8010DD20` distinguishes player/boss height differences below512 from
the larger-height branch, which can select action1 before its orbit timer
expires. Waiting at a higher point therefore need not preserve the lower
position's attack sequence. No additional input search was made after this
single mapped eastern approach and firing follow-up.
