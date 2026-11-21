# m7-stageasm51: never-ranked lane1 FUNCTIONAL inventory

Merge/range base: `bfeeb3d4a0fcdff79a6f7398ed004feda1415081`. Master merged without conflicts; merge-tree `make check` and `make pc-check` passed before follow-up work.

## Step 0: confirmed pool before code

The starting list has 78 names. After confirming definitions and tiers on the merged tree and checking `tools/dupes.py --list` plus normalized `tools/families.py --json`, 27 FUNCTIONAL functions remain eligible; 51 entries are excluded below. Historical device notes describe the existing or earlier form and do not exclude a fresh device-free attempt under this brief. No function from the closed stageasm44/47/48/50 pool is retried.

Measurements use `tools/diff.py` APIs (`compile_at_g(..., None, nonmatching=True)` and `diff_function`) with the configured compiler, current linked overlay ELF, and expected symbol extent. Each real source unit was compiled once. All scoped units retain -G0. Built and expected bytes come from the object symbol tables. A zero line count alone is not a promotion verdict. Functest presence means a direct qualified production-symbol reference in a fixture.

| Overlay / function | Start lines | Built / expected B | Functest | Earlier lane4 notes |
|---|---:|---:|---|---|
| st14 `func_8010E03C` | 0 | 116 / 116 | no | single-use held pointer D7 (`hard-m7-devsweep2.md:291`) (`docs/hard-m7-stageasm45.md:66`) |
| st14 `func_8010F7BC` | 0 | 204 / 204 | no | single-use held pointer D7 (`hard-m7-devsweep2.md:292`) (`docs/hard-m7-stageasm45.md:68`) |
| st02 `func_80100B6C` | 0 | 292 / 292 | no | store-order device (`hard-m7-devsweep2.md:327`) (`docs/hard-m7-stageasm45.md:15`) |
| st02 `func_80105AB8` | 0 | 368 / 368 | no | isolated unused frame local (`hard-m7-devsweep2.md:108`) (`docs/hard-m7-stageasm45.md:22`) |
| st03 `func_8010D3E4` | 1 | 32 / 28 | yes | shared delay-slot/overlapping entry boundary; C cannot express the entry without a split/ABI decision (`hard-ptrorder.md:731`) (`docs/hard-m7-stageasm45.md:31`) |
| st18 `func_80100AE8` | 2 | 140 / 140 | yes | parked brightness constant D4 (`hard-m7-sweep92.md:61-65; hard-m7-stageasm29.md:19`) (`docs/hard-m7-stageasm46.md:35`) |
| st14 `func_8010C5D4` | 4 | 312 / 312 | no | single-use held pointer D7 (`hard-m7-farmhits23.md:59`) (`docs/hard-m7-stageasm45.md:62`) |
| st14 `func_8010CDB0` | 4 | 1076 / 1076 | yes | eligible; existing independent functest (`docs/hard-m7-stageasm45.md:63`) |
| st15 `func_80101DF8` | 6 | 144 / 136 | yes | parked constant D4 / reordered calls (`hard-m7-devsweep1.md:59; hard-m7-stageasm26.md:9`) (`docs/hard-m7-stageasm46.md:32`) |
| st02 `func_8010469C` | 7 | 468 / 468 | yes | early OT read / store scheduling (`hard-m7-stageasm19.md`, `hard-m7-sw29.md`) (`docs/hard-m7-stageasm45.md:21`) |
| st02 `func_801018DC` | 14 | 256 / 256 | yes | parked constant D4 (`hard-m7-devsweep2.md:38`) (`docs/hard-m7-stageasm45.md:17`) |
| st02 `func_80100694` | 16 | 148 / 148 | yes | parked constant D4 (`hard-m7-devsweep2.md:37`) (`docs/hard-m7-stageasm45.md:14`) |
| st03 `func_8010D400` | 16 | 176 / 192 | yes | shared delay-slot/overlapping entry boundary and held tail address (`hard-ptrorder.md:734`) (`docs/hard-m7-stageasm45.md:32`) |
| st16 `func_80100A7C` | 17 | 168 / 168 | yes | parked mask D4 (`hard-m7-sw29.md:28`) (`docs/hard-m7-stageasm46.md:34`) |
| st07 `func_80100ED0` | 24 | 180 / 188 | yes | parked intermediate (`hard-m7-sweep88.md:14`) (`docs/hard-m7-stageasm46.md:22`) |
| st07 `func_80101810` | 25 | 180 / 188 | yes | parked intermediate (`hard-m7-sweep88.md:14`) (`docs/hard-m7-stageasm46.md:23`) |
| st02 `func_80101CC0` | 28 | 792 / 792 | no | parked constant / isolated frame local (`hard-m7-devsweep2.md:39,682`) (`docs/hard-m7-stageasm45.md:18`) |
| st03 `func_8010AB8C` | 29 | 384 / 368 | yes | single-use pointer held across a call D7 (`hard-m7-devsweep2.md:220`) (`docs/hard-m7-stageasm45.md:28`) |
| st07 `func_801047E0` | 32 | 292 / 292 | yes | parked constant 1 D4 (`hard-m7-stageasm20.md:19`) (`docs/hard-m7-stageasm46.md:24`) |
| st03 `func_8010AA28` | 32 | 352 / 356 | yes | single-use pointer held across a call D7 (`hard-m7-devsweep2.md:219`) (`docs/hard-m7-stageasm45.md:27`) |
| st02 `func_80100F88` | 37 | 328 / 332 | yes | parked mask / store view (`hard-m7-sweep88.md:18`, `hard-m7-sw29.md:20`) (`docs/hard-m7-stageasm45.md:16`) |
| st02 `func_80100524` | 38 | 360 / 360 | yes | fake scalar/overlapping address view (`hard-m7-smallasm2.md:33`, `hard-m7-swarm31.md:9`) (`docs/hard-m7-stageasm45.md:13`) |
| st0f `func_80103A74` | 39 | 452 / 436 | yes | single-use pointer across a call D7 (`hard-m7-devsweep2.md:263`) (`docs/hard-m7-stageasm46.md:26`) |
| st16 `func_801006A8` | 59 | 704 / 712 | yes | early-address and store-order devices (`hard-m7-stageasm20.md:18; hard-m7-sw29.md:23`) (`docs/hard-m7-stageasm46.md:33`) |
| st02 `func_80102ADC` | 65 | 396 / 360 | yes | fake overlapping address view (`hard-m7-smallasm2.md:33`) (`docs/hard-m7-stageasm45.md:19`) |
| st02 `func_8010348C` | 69 | 396 / 360 | yes | fake overlapping address view (`hard-m7-smallasm2.md:34`) (`docs/hard-m7-stageasm45.md:20`) |
| st03 `func_8010AFC0` | 72 | 828 / 780 | yes | isolated unused frame local (`hard-m7-devsweep2.md:110`) (`docs/hard-m7-stageasm45.md:29`) |

## Exclusions from the supplied list

| Overlay / function | Reason |
|---|---|
| st02 `func_80100A28` | not a defined FUNCTIONAL symbol (MATCHING) |
| st03 `func_8010641C` | active-lane exact family: st05:Stg_turn_relative_to_player |
| st03 `func_8010885C` | active-lane exact family: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st0c:Stg_near_mode2_pick, st0d:Stg_near_mode2_pick, st10:Stg_near_mode2_pick, st11:Stg_near_mode2_pick, st13:Stg_near_mode2_pick, st1a:Stg_near_mode2_pick |
| st03 `func_80108EC0` | active-lane exact family: st04:Stg_wander_pick, st05:Stg_wander_pick, st08:Stg_wander_pick, st0c:Stg_wander_pick, st0d:Stg_wander_pick, st10:Stg_wander_pick, st11:Stg_wander_pick, st13:Stg_wander_pick, st1a:Stg_wander_pick |
| st03 `Stg_intro_step` | active-lane exact family: st08:func_80108D18, st10:Stg_intro_step, st13:func_80110E1C |
| st03 `func_801125F8` | active-lane exact family: st05:func_8012478C, st1a:func_80120950 |
| st03 `func_801134F4` | active-lane exact family: st05:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0d:Stg_anim_palette_step, st13:Stg_anim_palette_step, st1a:Stg_anim_palette_step, st1d:Stg_anim_palette_step, st1e:Stg_anim_palette_step |
| st03 `func_80113DB8` | active-lane exact family: st13:func_8011465C |
| st06 `func_801090F0` | not a defined FUNCTIONAL symbol (MATCHING) |
| st06 `func_8010F024` | not a defined FUNCTIONAL symbol (MATCHING) |
| st06 `func_8011ED24` | not a defined FUNCTIONAL symbol (MATCHING) |
| st06 `func_8011FE3C` | not a defined FUNCTIONAL symbol (MATCHING) |
| st06 `func_80120368` | not a defined FUNCTIONAL symbol (MATCHING) |
| st07 `func_80100D38` | not a defined FUNCTIONAL symbol (MATCHING) |
| st07 `func_80101678` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0a `func_80102B50` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0a `func_8010A5B0` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0a `func_8010E164` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0b `func_80106550` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0b `func_80117938` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0b `func_80117A74` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0e `func_80104058` | not a defined FUNCTIONAL symbol |
| st0e `func_80106288` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0e `func_80108090` | not a defined FUNCTIONAL symbol |
| st0f `func_80101C4C` | active-lane exact family: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st0c:Stg_near_mode2_pick, st0d:Stg_near_mode2_pick, st10:Stg_near_mode2_pick, st11:Stg_near_mode2_pick, st13:Stg_near_mode2_pick, st1a:Stg_near_mode2_pick |
| st12 `func_801027E0` | active-lane exact family: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st0c:Stg_near_mode2_pick, st0d:Stg_near_mode2_pick, st10:Stg_near_mode2_pick, st11:Stg_near_mode2_pick, st13:Stg_near_mode2_pick, st1a:Stg_near_mode2_pick |
| st12 `func_80105DA0` | active-lane exact family: st08:func_80108D18, st10:Stg_intro_step, st13:func_80110E1C |
| st14 `func_801023E4` | active-lane exact family: st13:func_80105F14 |
| st14 `func_8010335C` | active-lane exact family: st13:func_80106E8C |
| st14 `func_80103810` | active-lane exact family: st13:func_80107340 |
| st14 `func_80103B10` | active-lane exact family: st13:func_80107640 |
| st14 `func_80104058` | active-lane exact family: st13:Stg_row_spawn_walk |
| st14 `func_80108090` | not a defined FUNCTIONAL symbol |
| st14 `func_801087E0` | active-lane exact family: st09:func_8010A68C, st13:func_8010C0DC, st1a:func_8010D124, st1d:func_80113788 |
| st14 `func_80109040` | active-lane exact family: st09:Stg_actor_variant_init, st13:Stg_actor_variant_init, st1d:Stg_actor_variant_init |
| st14 `func_8010A5F8` | active-lane exact family: st09:func_8010C4A4, st13:func_8010DEF4, st1d:func_80109C28 |
| st14 `func_8010A948` | active-lane exact family: st09:func_8010C7F4, st13:func_8010E244, st1d:func_80109F78, st1d:func_8010EB88 |
| st14 `func_8010AA10` | active-lane exact family: st09:func_8010C8BC, st13:func_8010E30C, st1d:func_8010A040, st1d:func_8010EC50 |
| st14 `func_8010AF40` | active-lane exact family: st09:func_8010CDEC, st13:func_8010E83C, st1d:func_8010A570 |
| st14 `func_8010B39C` | active-lane exact family: st09:Stg_actor_reaction_begin, st13:Stg_actor_reaction_begin, st1d:Stg_actor_reaction_begin, st1d:Stg_actor_reaction_begin_alt |
| st14 `func_8010B714` | active-lane exact family: st09:Stg_actor_init, st1a:Stg_actor_init |
| st14 `func_8010B98C` | not a defined FUNCTIONAL symbol (MATCHING) |
| st14 `func_8010BCD8` | active-lane exact family: st09:func_8010DB84, st1a:func_8010DDAC |
| st14 `func_8010C39C` | active-lane exact family: st09:func_8010E248, st1a:func_8010E470 |
| st14 `func_8010C490` | not a defined FUNCTIONAL symbol (MATCHING) |
| st14 `func_801107AC` | active-lane exact family: st05:func_80122764, st09:func_80113878, st13:func_80102C7C |
| st14 `func_801115E0` | active-lane exact family: st05:func_8012478C, st1a:func_80120950 |
| st17 `func_8011338C` | not a defined FUNCTIONAL symbol (MATCHING) |
| st17 `func_8011896C` | not a defined FUNCTIONAL symbol (MATCHING) |
| st1b `Stg_intro_step` | active-lane exact family: st08:func_80108D18, st10:Stg_intro_step, st13:func_80110E1C |
| st1c `func_801010C0` | active-lane exact family: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st0c:Stg_near_mode2_pick, st0d:Stg_near_mode2_pick, st10:Stg_near_mode2_pick, st11:Stg_near_mode2_pick, st13:Stg_near_mode2_pick, st1a:Stg_near_mode2_pick |

## Retry results

Step 0 was committed before production or fixture changes. Only strictly closer, device-free body changes were committed; tied and worse candidates were discarded. MATCHING rows use the plain linked build result, not a whole-unit relocation-only nonmatching probe.

| Function | Start lines | End lines | Form | C / expected B | What differs |
|---|---:|---:|---|---:|---|
| st14 `func_8010E03C` | 0 | 0 | FUNCTIONAL | 116 / 116 | Typed fields regress to 4 lines; j463 score-zero candidate retains D7. New 962-check fixture. |
| st14 `Stg_countdown_gate_step (was func_8010F7BC)` | 0 | 0 | MATCHING | 204 / 204 | Real timer/count/gate record removes D7; 2,977-check fixture. |
| st02 `func_80100B6C` | 0 | 0 | FUNCTIONAL | 292 / 292 | Typed flags regress to 3 lines / 288 B; retained scheduling form. New 513-check fixture. |
| st02 `func_80105AB8` | 0 | 0 | FUNCTIONAL | 368 / 368 | Removing unused frame locals regresses to 27 lines; D5 retained. New 801-check bounded fixture. |
| st03 `func_8010D3E4` | 1 | 1 | FUNCTIONAL | 32 / 28 | Structural review: return delay slot overlaps next entry; no ABI/entry split attempted. |
| st18 `func_80100AE8` | 2 | 2 | FUNCTIONAL | 140 / 140 | Loop rewrites 2/4/6 lines; none closer. Constant scheduling remains. Existing fixture mutant killed. |
| st14 `Stg_snapshot_anim_step (was func_8010C5D4)` | 4 | 0 | MATCHING | 312 / 312 | Real flags/random record removes D7; plain linked make check proves zero. New 2,306-check fixture. |
| st14 `func_8010CDB0` | 4 | 4 | FUNCTIONAL | 1076 / 1076 | Explicit unsigned interpolation sum ties; allocation differs. Earlier protected farm already searched. |
| st15 `func_80101DF8` | 6 | 2 | FUNCTIONAL | 136 / 136 | Two-word real control record is closer; brightness literal order remains. Strengthened 1,792-check fixture. |
| st02 `func_8010469C` | 7 | 7 | FUNCTIONAL | 468 / 468 | Swapping packet setup order regresses to 9 lines; OT/tag load timing remains. |
| st02 `func_801018DC` | 14 | 14 | FUNCTIONAL | 256 / 256 | Real typed flags tie; register/store schedule remains. |
| st02 `func_80100694` | 16 | 16 | FUNCTIONAL | 148 / 148 | Early return ties line distance (lower score); constant/register order remains. No tied-distance body committed. |
| st03 `func_8010D400` | 16 | 16 | FUNCTIONAL | 176 / 192 | Structural review: overlapping first instruction and single-use held tail address; no entry/signature change. |
| st16 `func_80100A7C` | 17 | 17 | FUNCTIONAL | 168 / 168 | Byte flags and late player read regress to 28 lines / 164 B. |
| st07 `func_80100ED0` | 24 | 24 | FUNCTIONAL | 180 / 188 | Explicit unsigned FC mask regresses to 26 lines. |
| st07 `func_80101810` | 25 | 25 | FUNCTIONAL | 180 / 188 | Explicit unsigned FC mask regresses to 27 lines. |
| st02 `func_80101CC0` | 28 | 28 | DEFERRED FUNCTIONAL | 792 / 792 | Two-argument call to real three-argument Cd_enqueue_2 leaves a2 unspecified; attempted fixture is not valid proof. Original retained. |
| st03 `func_8010AB8C` | 29 | 29 | FUNCTIONAL | 384 / 368 | Direct switch instead of local state ties; single-use subrecord held across call is not an allowed remedy. |
| st07 `func_801047E0` | 32 | 32 | FUNCTIONAL | 292 / 292 | Explicit quotient temporaries regress to 39 lines / 236 B; retained inline constants. |
| st03 `func_8010AA28` | 32 | 32 | FUNCTIONAL | 352 / 356 | Early returns instead of breaks tie; retained late real-record access. |
| st02 `func_80100F88` | 37 | 37 | FUNCTIONAL | 328 / 332 | Typed record flag accesses tie; mask allocation remains. |
| st02 `func_80100524` | 38 | 38 | FUNCTIONAL | 360 / 360 | Unsigned wrapping arithmetic ties; no fake global aggregate introduced. |
| st0f `func_80103A74` | 39 | 39 | FUNCTIONAL | 452 / 436 | Narrow signed turn temporary ties; typed position copies retained. |
| st16 `func_801006A8` | 59 | 59 | FUNCTIONAL | 704 / 712 | Direct unsigned-wrap assignment instead of unsigned alias ties; original retained. |
| st02 `func_80102ADC` | 65 | 65 | FUNCTIONAL | 396 / 360 | Reusing the updated signed tick in n regresses to 73 lines / 400 B; original retained. |
| st02 `func_8010348C` | 69 | 69 | FUNCTIONAL | 396 / 360 | The corresponding updated-tick candidate regresses to 74 lines / 400 B; original retained. |
| st03 `func_8010AFC0` | 72 | 70 | FUNCTIONAL | 828 / 780 | Assembly-width signed turn local improves by two lines; unsigned local ties at 72. Defined vector copies still cost instructions. |

### Fixtures and rejected search

The new fixtures exercise every branch of the scoped assembly with independent expected state/call models and callback mutations. E03C has 192 cases / 962 checks; F7BC 640 / 2,977; B6C 128 / 513; 5AB8 200 / 801; C5D4 576 / 2,306. Strengthened st15 1DF8 has 256 / 1,792. The 5AB8 motion domain is bounded to avoid the original C's unresolved signed-overflow domain. Mutants fail: E03C +500→+504 (193 checks), F7BC timer decrement by two (1,051), B6C spawn z +1 (32), 5AB8 scale +1 (200), C5D4 mask 0x08→0x10 (576), st15 brightness mask 0x8000→0x4000 (256). Existing st18 AE8 brightness 0x4210→0x4211 mutant fails 3,003 / 3,014 checks. All were restored and the fixtures passed again. The existing st03 AFC0 fixture has 1,024 state/callback combinations and 7,696 checks; changing its angle mask 0xFFF to 0xFFE fails 24 checks. Its original high-return-bit cases verify that only the low halfword controls the next state.

E03C's fresh real-field form measured 4 lines, 116/116 B. One protected 30-minute NFS farm search, j463 / xaecn3ca, completed after six seconds and 104 iterations (3 compile errors), reaching score zero. Its candidate computes the +500 byte pointer before optional calls for one later use, with a redundant parent assignment: rejected D7. Four real callee/entry declarations were immutable; prototype-manifest SHA-256 `a4f56fe0e01aa3e4ac10abffe31c9e4bdbb3dc39dd7f0cd2d22d4cee7e7617fa`. Other eligible ≤8-line functions already had earlier searches; the overlapping-entry pair has a structural blocker. No duplicate farm rerun was launched.

The former F7BC and C5D4 D7 historical table rows describe superseded one-use pointers. Their new records have multiple real fields with asserted extent/offsets. Neither had a dedicated hard heading to remove. C5D4's nonmatching whole-unit probe retains four relocation/absolute-jump differences; the plain-C linked build is exactly 312 B and the complete disc verifies.

### Deferred controller ABI

st02 `func_80101CC0` declares/calls `Cd_enqueue_2` with two arguments. The real `src/main/game_80017618.c` function takes three and stores the third. The assembly sets a0/a1 but leaves a2 from earlier calls. A new fixture assuming zero failed 580 of 8,640 checks in its call log; that assumption is unsupported, so the uncommitted fixture and registrations were removed. No passing fixture was removed. The original production body is unchanged. Resolve the interprocedural a2 value / ABI before claiming equivalence or changing this controller; its existing signed arithmetic and D4 form remain outside this retry's proof.

## Remaining ranking

All 27 eligible entries were assessed: fresh candidates were measured for the last three as well. The shared-entry pair received structural review and st02 1CC0 was deferred on its unresolved callee ABI. No eligible entry is unreached. The remaining FUNCTIONAL pool, closest first, is:

| Rank | Function | Lines | C / expected B |
|---:|---|---:|---:|
| 1 | st14 `func_8010E03C` | 0 | 116 / 116 |
| 2 | st02 `func_80100B6C` | 0 | 292 / 292 |
| 3 | st02 `func_80105AB8` | 0 | 368 / 368 |
| 4 | st03 `func_8010D3E4` | 1 | 32 / 28 |
| 5 | st18 `func_80100AE8` | 2 | 140 / 140 |
| 6 | st15 `func_80101DF8` | 2 | 136 / 136 |
| 7 | st14 `func_8010CDB0` | 4 | 1076 / 1076 |
| 8 | st02 `func_8010469C` | 7 | 468 / 468 |
| 9 | st02 `func_801018DC` | 14 | 256 / 256 |
| 10 | st02 `func_80100694` | 16 | 148 / 148 |
| 11 | st03 `func_8010D400` | 16 | 176 / 192 |
| 12 | st16 `func_80100A7C` | 17 | 168 / 168 |
| 13 | st07 `func_80100ED0` | 24 | 180 / 188 |
| 14 | st07 `func_80101810` | 25 | 180 / 188 |
| 15 | st02 `func_80101CC0` | 28 | 792 / 792 |
| 16 | st03 `func_8010AB8C` | 29 | 384 / 368 |
| 17 | st07 `func_801047E0` | 32 | 292 / 292 |
| 18 | st03 `func_8010AA28` | 32 | 352 / 356 |
| 19 | st02 `func_80100F88` | 37 | 328 / 332 |
| 20 | st02 `func_80100524` | 38 | 360 / 360 |
| 21 | st0f `func_80103A74` | 39 | 452 / 436 |
| 22 | st16 `func_801006A8` | 59 | 704 / 712 |
| 23 | st02 `func_80102ADC` | 65 | 396 / 360 |
| 24 | st02 `func_8010348C` | 69 | 396 / 360 |
| 25 | st03 `func_8010AFC0` | 70 | 828 / 780 |

Resolve the deferred 1CC0 ABI before a renewed matching attempt. Unchanged FUNCTIONAL functions retain their existing assembly-derived fixtures and human comments; newly finished/changed functions receive separate naming edits.
