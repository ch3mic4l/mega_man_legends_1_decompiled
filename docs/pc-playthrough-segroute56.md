# P-S56 — chained buster air victory, chapter 8 and Energy Charge

The PC recording wins the final Clozer air phase on the inherited buster
loadout, enters chapter 8, and continues directly through the support car's
Energy Charge to stage 25 / area 3. No Shining Laser or new equipment is
introduced. This closes the P-S53 air endpoint; it does not close the earlier
forged `0x604` prerequisite or the raised Clozer boss entrance join. A
continuous, unforged New Game completion and PS1 acceptance remain open.

## Keep the recipe chain available

P-S53's retirement of lane6's recipe chain is superseded here. Decomp's
`seg_ch8_heal_terminal`, `seg_ch9_heal_uptown`, `seg_ch9_heal_uptown_win` and
`seg_ch9_heal_subcity1` depend on `seg_ch8_heal_card`. These 15 entries and all
15 press files they reference are restored exactly from master `46d6e51c6`:

- `seg_lake_takeoff_join_card`
- `seg_clozer_two_keys`, `seg_clozer_generator`
- `seg_clozer_boss_join_card`, `seg_clozer_boss`, `seg_clozer_gen_boss_join_card`
- `seg_clozer_console_join_card`, `seg_clozer_console_keys`, `seg_clozer_gen_console_join_card`
- `seg_clozer_air_join_card`, `seg_clozer_air_battle`, `seg_clozer_air_battle_win`
- `seg_clozer_flutter_return`, `seg_ch8_city_walk`, `seg_ch8_heal_card`

The recipe's disclosed equipment, position and flag forges remain recipe
provenance. They are not earned by the chained buster route. None of these
IDs retires in P-S56: decomp has not rebased onto the new card, and inherited
chained gaps remain. The redundant P-S53 `seg_clozer_two_keys` alias for
key534 is removed so the original recipe entry can keep that ID.

The nine IDs reused in P-S53 now have distinct chained identities:

| Recipe ID retained unchanged | Chained ID |
|---|---|
| `seg_clozer_boss_join_card` | `card-clozer-chained-boss-join` |
| `seg_clozer_boss` | `seg_clozer_chained_boss` |
| `seg_clozer_console_join_card` | `card-clozer-chained-console-join` |
| `seg_clozer_console_keys` | `seg_clozer_chained_console_keys` |
| `seg_clozer_air_battle` | `seg_clozer_chained_air_battle` |
| `seg_clozer_generator` | `seg_clozer_chained_generator` |
| `seg_clozer_gen_boss_join_card` | `card-clozer-chained-gen-boss-join` |
| `seg_clozer_gen_console_join_card` | `card-clozer-chained-gen-console-join` |
| `seg_clozer_flutter_return` | `seg_clozer_chained_flutter_return` |

The separate segroute53 review fix records driver, tested source, start and
end in the four chained Clozer press-file headers, including the raised
boss entrance join. Those recordings were made against
`7630d61780810f6836fd46845c682ac9948f1a7b`. The recipe two-key file's temporary
review clarification is subsequently removed to restore the exact master
file; the distinction is recorded here instead.

## Final actor: volumes, attacks and aim

The actor with selector `0x0f` enters with life 2048 at pass 33692. In
`src/ovl/st17/orbit_actor.c`, `func_8010A530` initializes life from enemy
metadata byte +8 shifted left four and places it at `(0,-2048,-3584)`.
`func_8010A6D0` applies a pending hit, dispatches its movement state, then
registers hit volumes unless `f08 == 2` or `f09 == 3`.

`func_8010A884` copies eight transformed model points, indices
`1,3,5,7,9,10,12,14`. Their radii are `184,184,184,184,184,216,216,216`.
These are world-unit radii: `nearobj_table.c` stores the radius divided by
four, and `nearobj_collide.c` reconstructs it by multiplying by four. The
first point alone omits flag `0x80`; `Nearobj_pick_nearest` excludes points with
that flag from target acquisition. This identifies a targetable point,
not a damage multiplier. `St17_apply_first_hit` subtracts the first
nonzero low-24-bit damage word among all eight entries. It has no explicit
weak-point multiplier and applies at most one entry per update.

In orbit (`func_8010A9CC`), yaw decreases by 12 per update, radius is 3584,
and body Y is the stored height minus 2048. The passive winner trace has
129 orbit samples; body and all eight registered point centers are at
Y=-2048. The deck feet are Y=-1473, a 575-unit difference. The centers move
vertically in the other attack modes, so that height is not universal.
The successful jumping trace reaches feet Y=-1965.

Orbit emits a three-missile burst with timer reloads 15,15,200 (initial
60). After its initial 128-update hold, a random `1/64` test can select a
flyby (`func_8010B58C`, state 1) or vertical attack (`func_8010B5DC`, state
2). `func_8010B968` emits paired shots every three updates while squared
range is at most 16000000; `func_8010BC00` emits paired spread shots at four
heights. `func_8010BE04` creates type-6 missiles which retain the player
point address; `func_8010FEC4` in `point_actors_shots.c` steers them with bounded
turn and acceleration and a lifetime counter.

R2 does not guarantee acquisition around this orbit. `Nearobj_pick_nearest`
requires each axis within 2000 and squared distance at most 4000000;
`Actor_action_aim_target` uses the selected point for assisted yaw/pitch only when
the player is eligible. Manual aim uses L1/R1 and camera pitch;
`Projectile_init_homing` launches the buster using that pitch and projectile yaw.
No stationary safe spot was established. The retained win uses lateral
movement and periodic jumps; the samples do not prove either input is
necessary in every possible winning route.

The inherited buster power selector is7. `Weapon_get_slot_hit_value(player,1)`
reads halfword0 of the selected eight-byte slot entry; the rebuilt main ELF
has slot1 table at0x80089B6C and entry7 begins `(90,18,48,0)`.
`Projectile_queue_homing_contact` passes that90 as the hit word. The byte64 read from
`Projectile_homing_radius_table[7]` is the projectile radius, not its damage.

The one-pass trace from33692 through35564 records22 distinct life decrements
of90 (2048 down to68), followed by removal; its nonzero hit words are all90.
Thus 23 accepted 90-damage hits exhaust2048. This resolves the six-pass
trace's occasional180 drop as two accepted updates between samples, rather
than evidence of a damage multiplier. The read-only samples are retained in
`build/pc/segroute56/damage/observations.jsonl`.

The ship budget matters separately from player HP: `func_80116900` in
`air_battle_timeline.c` requires positive ship life to advance. In the passive
winner trace it starts at 3056/6400 and is 2916/6400 when the boss disappears.
Mega Man finishes with 46/96 HP. The observed player footprint during the
final phase is X=-303..303, Z=-765..431; this is a measured path footprint,
not a certified safe rectangle.

## Frozen inputs and chapter-8 cards

`config/pc_play_seg_clozer_air_win_chained.press` includes Continue from
`card-clozer-chained-gen-console-join`, the console, Flutter return and
both earlier air phases. Its pad prefix preserves the reviewed boundary
recording. At 33692 it has HP72 and final enemy life2048. The new part was
captured with `jev_pcrun`: aim toward the actor's body with an 18-pass
linear lead (only when measured speed sum is below 150), yaw tolerance35,
LEFT+SQUARE, and CROSS held24 of each60 passes. All steering is frozen
ordinary pad input, not a replay-time memory controller.

| Pass | Recorded checkpoint |
|---|---|
| 33692 | stage23 area3, chapter7, HP72, final actor life2048 |
| 35408 | final actor gone, HP46, ship life2916 |
| 35564 | stage23 area3, chapter7, HP46, `0x607=1`, `0x2A=0` |
| 38204 | stage27 area8, `(112,-1,216)`, yaw3072, HP46, mode3, chapter/pending8, `0x2A=1` |

`func_80115A24` sets `0x607` after successful battle completion.
`func_8011A574` in `timeline_and_tint_scenes.c` performs the chapter transfer and sets
`0x2A`. The transfer clears the battle flag, so requiring `0x607` at the
chapter-8 endpoint would reject the real route. The release checks assert
the kill flag before transfer and the arrival flag afterward.

`seg_clozer_chained_air_buster_win` checks that route.
**`card-ch8-chained`** runs the same inputs and saves at38205 as ordinary
`chain: copy`, one file, no position, stage, equipment, flag or chapter
override. It is the chapter-8 arrival card for decomp. A fresh Continue
restores maximum HP96; the live route itself arrives at46.

`config/pc_play_seg_ch8_car_heal_chained.press` continues directly at38204,
without another Continue. It reuses the recipe car/menu timings shifted
by10604 through51662, then records fresh stage4/stage5 walking. The older
city timing starts moving during the chained stage4 load. The fresh walk
also re-approaches the stage5 door after shooting: recoil otherwise puts
the player outside its interaction range.

| Pass | Recorded checkpoint |
|---|---|
| 40196 | stage27 area1, support mode5, HP46 |
| 42338 | support mode5, Energy Charge has restored HP96 |
| 48788 | gameplay mode3 again, HP96 |
| 52670 | stage25 area3 arrival, HP96 |
| 53000 | stage25 area3, `(-6144,-1,8192)`, yaw3072, mode3, HP96, chapter/pending8 |

`seg_ch8_chained_city_walk` checks the complete air/car/city replay from
the same console card. **`card-ch8-chained-heal`** saves that route at53001
as ordinary `chain: copy`, one file, with no overrides. This is the proposed
replacement root for decomp's `seg_ch8_heal_terminal`; that rebase remains
an orchestrator/decomp action. Both new cards preserve the earlier
`0x604` and raised-boss-entry provenance.

## Reproduction and comparison limits

The manifest records all four new milestones, exact endpoints, card
producer dependencies, and the live46->96 Energy Charge checkpoints.
The complete PC replays and card seals are retained under ignored
`build/pc/segroute56/`; no cards or game bytes are committed.

```sh
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_clozer_air_win_chained.press --backend pc --cd-timing cpu --card1 build/pc/cards/segroute53-console-earned.mcd --from-pass 33692 --step 6 --end-pass 38204 --out build/pc/segroute56/replay-air --timeout 600
.venv/bin/python tools/pc/release_check.py --no-build --jobs 4
```

The first command requires the ordinary console card produced by
`card-clozer-chained-gen-console-join`; the all-entry release check builds
fresh dependency cards itself. The new car tail is replayed together with
the entire air file, not from a freshly Continued chapter-8 card.

The model-point and radius facts can be reproduced from the user's ignored
extracted st17 overlay with `struct.unpack_from('<8b', data, 0x1BCF0)` and
`struct.unpack_from('<8h', data, 0x1BCF8)`; those offsets are relative to
load address0x80100000. The passive trace is
`build/pc/segroute56/air-win-observed/observations.jsonl`, a read-only GDB
observation at `pc_jev_state_text`, not a RAM-modifying route.

Exactly one Redux comparison was run per new press file, each using the
complete prefix from the ordinary console card. Adjacent duplicate pad
intervals were compacted only after asserting every pass's mask and all CD
entries were identical, to fit the emulator's script environment.

| New file | Redux result | Common PC/Redux state comparison |
|---|---|---|
| air win | 300s timeout; paused CPU exception at frame17984, PC0x80011CFC, RA0x80011EB8; last probe7926 | SAME through7926, 455 common state lines |
| car/heal tail, with full air prefix | 300s timeout; paused CPU exception at frame17987, PC/RA0x80033228; last probe7927 | SAME through7927, 455 common state lines |

Both stop in the stage18 console prefix, HP96/chapter7. There is no observed
first state difference on their common sampled prefix, and no Redux sample
of the final battle, chapter transfer, Energy Charge or city endpoint.
The paired crosschecks are in `build/pc/segroute56/air-win-redux/` and
`build/pc/segroute56/heal-redux/`. These results leave PS1 acceptance open;
they do not establish the cause of either exception.

No PC gameplay defect was identified. The PC-only observer now exposes
`flag607` and `flag2a`; manifest validation accepts them and tests reject
wrong or missing values. The gameplay C is unchanged and `make check`
continues to prove PS1 byte identity. Tool tests also guard save ordering,
absence of card overrides, preserved air input prefixes, and the live
Energy Charge checkpoints.
