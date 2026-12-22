# hard.md continued: m7-farmhits25

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues
`docs/hard/hard-m7-farmhits24.md`.)

## m7-farmhits25 (farmhits lane, r1): farm permuter on FUNCTIONAL near misses with no run logged

Scope: `src/ovl` FUNCTIONAL functions whose newest plain figure is 12 differing lines or fewer and whose hard-log rows mention no farm
permuter run. 49 candidates (a few names exist in two units); the others were skipped because the unmerged lane3 branch edits those functions (naming and
comment edits), so five got one 45 min farm permuter run each (`tools/permute_farm.py --time 45m`, from the best plain C). One matched; the rest are below.

| Function (unit) | State | Figure | Hard-log row |
|---|---|---|---|
| `func_8010B064` (st0c/route_and_facing_actors) | MATCHING | plain form was 11 differing lines; the permuter's hit is the `(char)` cast on the `f24` store with plain `Tri3` locals. r1 kept two store orders it explained only as "the original's" (case 1 `f14` last, case 2 `f18` mid-run); the r1fix review (P2) rejected that. r1fix (grid of orders, measured): case 1 matches with `f14` right after `f09`, before the size stores (the order of cases 0 and 3); case 2 matches with `f14` first (as cases 0 and 3) and the colour word `f18` followed by its `f26` (the pair of cases 1 and 3) after `f08`. Case 2 with `f14` and `f18` adjacent does not match (best 4 lines, score 80): `f18` has to follow `f08` or come later. No scheduling comment is left | `docs/hard/hard-m7-devsweep2.md` (old row) |
| `func_80114E5C` (st0b/effects_and_shots) | FUNCTIONAL | base 4 lines; the hit (score 0) has the swapped `packet[4]` / `packet[3]` store order of the existing FUNCTIONAL C plus two junk locals (`&r->f38`, `-0x3C`); a store order that nothing in the logic explains is a scheduling device, so it does not count | `docs/hard/hard-m7-devsweep2.md` |
| `func_8011925C` (st1a/foe_combat) | FUNCTIONAL | base 12 lines, 188 vs 196 B, score 449; the hit (score 0) is the existing FUNCTIONAL C: `sub = (u8 *)h + 0x440` taken before the handler call and used after it only to land in a saved register (D7); the device-free form stays at 12 lines | `docs/hard/hard-m7-devsweep3.md` |
| `func_80116A2C` (st05/leashed_route_actors) | FUNCTIONAL | base 1 line (score 200); best of the 45 min run 115, no hit | `docs/hard/hard-m7-devsweep2.md` |
| `func_801D8490` (support/support_screen) | FUNCTIONAL | base 8 lines (score 250); best of the 45 min run 115, no hit | `docs/hard/hard-m7-swfix15.md` |

### Not run: changed on the lane3 branch (re-queue after lane3 merges)

Newest plain figure in brackets: `func_8010B21C` (1), `func_8010C0F4` (1), `func_8010DD70` (1), `func_8010E234` (1), `func_80112C9C` (1),
`func_80112F34` (1), `func_80103810` (2), `func_8010B6D0` (2), `func_8012ABE0` (2), `func_801076F8` (3), `func_801128C4` (3),
`func_80103710` (4), `func_8010965C` (4), `func_8010D118` (4), `func_8010E278` (4), `func_8010B6D8` (5), `func_8010A9EC` (6),
`func_8011C260` (6), `func_801076F0` (8), `func_80118DC0` (8), and 9-12: `func_801003D8`, `func_8010693C`, `func_80106E4C`,
`func_80114DC4`, `func_8011BC80`, `func_80103858`, `func_80104344`, `func_80104364`, `func_8010CE38`, `func_80100B6C`, `func_80101218`,
`func_80101F5C`, `func_801028DC`, `func_801029CC`, `func_8010787C`, `func_80108F6C`, `func_8010B438`, `func_8010E03C`, `func_8010EB64`,
`func_800D8D14`, `func_80100694`, `func_80105DD8`, `func_80113460`.

## m7-farmhits25 (farmhits lane, r2 + r3): the rest of the 44, from the plain device-free base

The lane3 branch merged, so the "Not run" functions above were rerun. Each base is the current FUNCTIONAL C minus its scheduling
devices (inlined pointer, natural store order, constants inline). Result: **one device-free hit in 44 functions: `func_8010EB64` (st10), now MATCHING.** In the other 43 every score-0
output re-adds a device (a junk `new_var`, a chained assignment, a cancelling op or an `if (1)`), so all stay FUNCTIONAL. A score-0
output that re-adds the same local the base had dropped is evidence the original source had such a local, but under the rulings it
is not MATCHING.

### r2: score 0 or low, inspected in r3 (all devices)

| Function (unit) | Job | Score | What the hit re-adds |
|---|---|---|---|
| `func_801003D8` (st16/flight_scene_cues) | rjhhnnhs | 0 | `mask = -3` parked in a local |
| `func_8010693C` (st1a/finale_scene) | rjhprfkl | 0 | `mask = -3` parked in a local |
| `func_80104364` (st0b/scene_and_near_actors) | rmragiud | 0 | `p = (u8 *)rec + 0x4E0` pointer |
| `func_8011BC80` (st1a/foe_combat) | (r2) | 0 | local `one` |
| `func_80106E4C` (st0b/scene_and_near_actors) | (r2) | 15 | `sub` pointer |
| `func_80103858` (st0b/scene_and_near_actors) | (r2) | 0 | `p` pointer |

### r2: no hit (plain base score -> best)

| Function (unit) | Figure |
|---|---|
| `func_8010C0F4`, `func_8010DD70` (st06, overlap group) | 200 -> 200 (the search cannot change field widths) |
| `func_8010E234`, `func_80112C9C`, `func_80112F34` (st06) | 2245 -> 2245, 5245 -> 5245, 210 -> 210 |
| `func_8012ABE0` | 2260 -> no output |
| `func_80103810` | 2245 -> 205 |
| `func_8010B6D0` (st0e) | 865 -> 195 |
| `func_8010A9EC` | -> 240 |
| `func_801128C4`, `func_801076F8` | -> 1055 |
| `func_8010B21C` | best 0 restores the old device (`f08` before `f40`), not a hit |
| `func_80103710`, `func_8010965C`, `func_8010E278` | 515 -> 10, 490 -> 10, 215 -> 10: score 10 only with a junk `new_var` / chained assignment |
| `func_8010B6D8`, `func_8010D118`, `func_801076F0`, `func_8011C260`, `func_80118DC0` | 0, 10, 0, 0, 20-30: junk-device outputs |

### r3: the 17 not run in r2 (4 cores each, `--time 45m`, plain base)

| Function (unit) | Job, node | Run | Result |
|---|---|---|---|
| `func_80104344` (st06/intro_cue_steps) | rojxyt71, white-box | 2700 s, 185397 iterations | best 50, no hit |
| `func_80100B6C` (st02/opening_flight_scene) | rolleo3s, white-box | 111 s, 2154 | score 0 with a junk `short new_var` |
| `func_80101218` (st11/area_spawns_and_near_actors) | rolyk8xr, big-box | 151 s, 7754 | score 0 with `StgSub *new_var` |
| `func_80101F5C` (st10/area_spawns_and_near_actors) | rom2vgc0, big-box | 53 s, 2662 | score 0 with `u8 *new_var` |
| `func_801028DC` (st0c/subgate_scene_and_near_actors) | rombkjh5, dl360 | 22 s, 495 | score 0 with `StgSub *new_var` |
| `func_801029CC` (st0a/woods_scenes_and_hopper) | romooq1a, dl360 | 107 s, 2779 | score 0 with `u8 *new_var` |
| `func_8010787C` (st17/scene_text_groups) | romtbdtc, dl360 | 6 s, 71 | score 0 with `u8 *new_var = (u8 *)h + 0x4E0` |
| `func_80108F6C` (st06/near_actors) | ron5k2bd, dl360 | 343 s, 7815 | score 0 with `u8 *new_var` and `if (1) { return; }` |
| `func_8010B438` (st05/hoppers_and_offset_actors) | rq8z50q9, big-box | 74 s, 2830 | score 0 with `StgSub *new_var = &rec->sub` |
| `func_8010CE38` (st05/near_actors) | rq93xszq, big-box | 2700 s, 204629 | best 70, no hit |
| `func_8010E03C` (st14/boss_and_lake_group) | rq98oq9w, big-box | 1 s, 19 | score 0 with `u8 *new_var = h + 0x500` |
| `func_80100694` (st02/opening_flight_scene) | rq9dcyx0, big-box | 38 s, 1053 | score 0 with `unsigned int new_var = 3` |
| `func_80113460` (st19/script_actors) | rq9ong4j, big-box | 1 s, 3 | score 0 with `St19Rec14 *new_var` |
| `func_80105DD8` (st1a/finale_scene) | rq9tjh7q, big-box | 8 s, 195 | score 0 with `new_var`, `new_var2`, `new_var3 = -3` and `2 ^ 0` |
| `func_800D8D14` (shl_0b/timed_effect) | rq9y2tp4, white-box | 2700 s, 194163 | best 215, no hit |
| `func_8010B6D0` (st03/forest_dialog_partner) | rqbai3kl, big-box | 2700 s, 200311 | best 305, no hit |
| `func_8010EB64` (st10/sprite_fx) | rryew5eb | 186 s, 10298 iterations, big-box, peak 405012 KB | **MATCHING.** Score 0: the plain base plus the `(char)` cast on the `f24` store (the B064 form). Promoted with the store orders of cases 1, 2 and 4 normalised to the sibling cases, each measured: case 1 with `f14` first in the size-store order was 14 lines (score 375), `f14` first then `f24, f08, f09, f22, f23` was 5 lines (score 80), `f14` right after `f09` matches. The unused pad local and the scheduling comments are gone. |

Reading: apart from `func_8010EB64` (above), the sub-record-pointer and constant-local functions all reach score 0 only by re-adding that local, and the timed-out ones
(80104344, 8010CE38, 800D8D14, 8010B6D0 st03) sit at 50-305 after about 200,000 iterations with no sign of converging. They need
the real source's shape, which the search does not reach. A new idea (not a rerun) is the only thing that would change these rows.

Resolved in m7-stageasm39: `func_80114DC4`. Current MATCHING forms and proof: `docs/hard/hard-m7-stageasm39.md`.
