# m7-stageasm55 r1-r2: st0b/st14 FUNCTIONAL inventory and review retries

R1 merged-tree/range base: `cbacc8ef78cb181ad3a60f94667e9bb8996cd358`. Master `0a5786bdcc58ad9015e633ea64f56f53c01772ad` merged without conflicts. Merge-tree `make check`, `make verify` and `make pc-check` passed before follow-up work.

R2 review base (names8 final tip): `c78c615a5ac62327646362ea75571aa52f62d11c`. Master `fd079a5a94e28865a5bca5f1e67e67aac1f0f1c2` merged as `a96e23dfb5b4bcb38a6409395668277f2a9e7beb`; only the claims-table conflict needed resolution.

## Step 0 and outcome

The r1 inventory measured all 67 current FUNCTIONAL bodies: 37 in st0b and 30 in st14. Its 44 foreign-family exclusions and 21 other historical exclusions remain unchanged. **R2 corrects the other two exclusions:** st0b `func_801048FC` and `func_801058E4` are eligible under the review brief and were retried. Both retain improved FUNCTIONAL bodies; no MATCHING promotion, signature, fixture, compiler flag or tier change. The st1a/st1d pool stays closed.

R2 takes path (b) for both functions. `hard.md:818` records a valid 6-line, 2076/2076 B form of `func_801048FC`; `hard.md:821` records a valid 11-line, 1252/1252 B form of `func_801058E4`. Those records are not invalidated by the poorer r1 measurements. Their saved source forms were not recovered, so this round rebuilt the recorded recipes and ran bounded retries rather than declaring the figures inapplicable. The historical best figures remain distinct from the current retained bodies below.

Measurement uses `tools/diff.py` APIs, equivalent to `tools/diff.py FUNC --unit UNIT --nonmatching`, with the unit's real compiler and -G0 setting, the current linked ELF and original symbols. Bytes are object symbol extents, not section padding. R1 start figures and all unmodified rows are preserved. Zero differing lines does not override a device ruling.

Ownership was checked with current `tools/dupes.py --list` and normalized `tools/families.py --json`. The foreign-member column names copies outside st0b/st14/st1a/st1d, regardless of their C tier. Historical same-address names in another overlay are not taken as evidence of identity. Earlier-round shorthand below denotes `docs/hard/hard-m7-NAME.md`; `hard.md` and `hard-ptrorder.md` retain their literal names. The concordance lists every earlier hard document containing a pool name; unrelated same-address mentions and other-overlay palette instances were separated from the qualified history.

## Complete inventory and current figures

Every row ends FUNCTIONAL. Only the two explicitly marked r2 retries changed; all other rows remain excluded and unchanged.

| Overlay / function | Start → end lines | End form | Built / expected B | Earlier rounds | Exclusion / remaining difference |
|---|---:|---|---:|---|---|
| st0b `func_8010179C` | 0 → 0 | FUNCTIONAL | 200 / 200 | devsweep2:384; stageasm44 | Excluded (device): Early one-field read/pointer pins the read before stores; no new device-free angle. |
| st0b `func_8010295C` | 0 → 0 | FUNCTIONAL | 332 / 332 | devsweep2:454; stageasm44 | Excluded (device): Enclosing-record stores repaired the old extent fault; the raw sub-record pointer held across the call remains a device. No new angle. |
| st0b `func_80103858` | 0 → 0 | FUNCTIONAL | 104 / 104 | devsweep2:243; farmhits25; stageasm44 | Excluded (device): Single-use raw pointer D7; prior score-zero search retains it; plain form was 10 lines off. |
| st0b `func_80104364` | 0 → 0 | FUNCTIONAL | 160 / 160 | devsweep2:244; farmhits25; stageasm44 | Excluded (device): Single-use raw pointer D7; prior score-zero search retains it; plain form was 10 lines off. |
| st0b `func_801045F8` | 0 → 0 | FUNCTIONAL | 772 / 772 | devsweep1:58; stageasm44 | Excluded (device): Parked brightness constant D4; the already-searched 05118 loop shape applies. |
| st0b `func_801048FC` | 276 → 22 | FUNCTIONAL | 2072 / 2076 | stageasm44,48,50; hard.md:818; r2 | Eligible, retried: complete actor/tail layout, signed timer, wrapping phase, array displacement loads and handler cursor rebuild the historical recipe. Retained score 770; completed farm j476/xlad718d found only rejected improvements (best 700). Historical best remains 6 lines, 2076 B. Current gap: handler registers, brightness-loop scheduling, flag toggle and symbol offsets; no parked mask local retained. |
| st0b `func_80105118` | 12 → 12 | FUNCTIONAL | 664 / 664 | devsweep1:56; stageasm44 | Excluded (device): Parked brightness constant D4; prior permuter reintroduces it. do-while and signed countdown shapes already tried. |
| st0b `func_801058E4` | 98 → 71 | FUNCTIONAL | 1244 / 1252 | stageasm44,48,50; hard.md:821; r2 | Eligible, retried: complete actor plus nested tail, signed halfword speed, shared stores, array loads, shifted countdown/index and shared heading/distance scratch rebuild the historical recipe. Retained score 1960; completed farm j477/xlnf90xj found an ordering-only best (545), not retained. Historical best remains 11 lines, 1252 B. Current gap: address formation, speed/coordinate registers, initialization order and slot-loop association. |
| st0b `func_80105DF4` | 141 → 141 | FUNCTIONAL | 712 / 748 | swarm31:12; stageasm29; hard-ptrorder:802 | Excluded (device): Historical raw alias store forces heading/load order; plain scheduling and older part/copy/store-order searches are recorded. No new device-free angle. |
| st0b `func_80106278` | 22 → 22 | FUNCTIONAL | 728 / 728 | devsweep2:245; stageasm44 | Excluded (device): Single-use raw pointer D7; inline form was 25 lines, 716/728 B. No new angle. |
| st0b `func_80106E4C` | 1 → 1 | FUNCTIONAL | 288 / 288 | devsweep2:246; stageasm44 | Excluded (device): Single-use raw pointer D7; plain form was 9 lines, 280/288 B. No new angle. |
| st0b `func_801071D0` | 13 → 13 | FUNCTIONAL | 196 / 200 | stageasm23:18; stageasm44,48,50 | Excluded (dead end): Typed words/markers and signed absent bytes improved to 13; marker cursor gave 20 and typed index tied. Frame/outgoing store differ; retain real three-argument Stg_rowtab_create. No new angle. |
| st0b `func_80107F78` | 17 → 17 | FUNCTIONAL | 364 / 364 | stageasm44 | Foreign exact family: st03:func_8010885C, st04:func_80102E34, st05:func_8010E0D8, st06:func_8010A020, st08:func_8010386C, st0a:func_801056F0, st0c:func_80103990, st0d:func_801060A4, st0f:func_80101C4C, st10:func_80103010, st11:func_801022CC, st12:func_801027E0, st13:func_80109BEC, st19:func_80101B4C, st1b:func_801031BC, st1c:func_801010C0. |
| st0b `func_80109DF4` | 7 → 7 | FUNCTIONAL | 428 / 428 | stageasm44 | Foreign exact family: st0a:Stg_row_table_alloc, st0d:Stg_row_table_alloc, st17:Stg_row_table_alloc. |
| st0b `func_8010AB6C` | 0 → 0 | FUNCTIONAL | 164 / 164 | stageasm44 | Foreign exact family: st0a:func_801091F0, st0d:func_80109324, st17:func_801028D0, st17:func_80106848. |
| st0b `func_8010AC10` | 0 → 0 | FUNCTIONAL | 208 / 208 | stageasm44 | Foreign exact family: st0a:func_80109294, st0d:func_801093C8, st17:func_80102974, st17:func_801068EC, st17:func_80106AA0. |
| st0b `func_8010ACE0` | 0 → 0 | FUNCTIONAL | 228 / 228 | stageasm44 | Foreign exact family: st0a:func_80109364, st0d:func_80109498, st17:func_80102A44. |
| st0b `func_8010B6D8` | 0 → 0 | FUNCTIONAL | 508 / 508 | devsweep2:391; stageasm44 | Excluded (device): One-field early read holds the value before stores; plain form was five lines off. No new angle. |
| st0b `func_8010D118` | 0 → 0 | FUNCTIONAL | 368 / 368 | devsweep2:392; stageasm44 | Excluded (device): One-field early read/repeated expression steers stores; plain form was four lines off. No new angle. |
| st0b `func_8010F3B8` | 20 → 20 | FUNCTIONAL | 224 / 224 | stageasm44 | Foreign exact family: st06:func_8011C0CC, st10:func_8010A584, st17:func_801105F8, st19:func_80109A38. |
| st0b `func_801102A4` | 172 → 172 | FUNCTIONAL | 688 / 668 | stageasm44 | Foreign exact family: st0a:func_80110AC4, st17:func_801114E4, st19:func_8010A924. |
| st0b `func_80110540` | 175 → 175 | FUNCTIONAL | 712 / 764 | stageasm44 | Foreign exact family: st0a:func_80110D60, st17:func_80111780, st19:func_8010ABC0. |
| st0b `func_80111558` | 0 → 0 | FUNCTIONAL | 244 / 244 | stageasm44 | Foreign exact family: st00:func_80110070, st05:func_80122764, st06:func_8011DEA8, st09:func_80113878, st0a:func_80112638, st13:func_80102C7C, shl_05:func_800D935C. |
| st0b `func_80111E90` | 25 → 25 | FUNCTIONAL | 364 / 372 | stageasm44 | Foreign exact family: st0d:func_801042D0. |
| st0b `func_80112D10` | 7 → 7 | FUNCTIONAL | 520 / 520 | devsweep1:76; stageasm44 | Excluded (device): Fake primitive view D8 at +0x90 is the recorded near-match path; no new device-free angle.; **MATCH in m7-stagesingle2 r4** (typed `StgPosUV` view at +0x90, frame slot shared with sibling func_80113120, user ruling 2026-11-01) |
| st0b `func_80113324` | 32 → 32 | FUNCTIONAL | 248 / 236 | smallasm1; sweep90,91; stageasm44,48,50 | Excluded (searched): Prior farm best 480; typed quad and shared UV improved to 32. One-based/cursor and independent texture index regressed. No fresh angle; no repeat search. |
| st0b `func_80114A14` | 12 → 12 | FUNCTIONAL | 272 / 272 | smallasm1:32; stageasm44 | Excluded (device): Best historical permuter duplicates the colour store. Plain packing already tried; no new angle and no repeat search. |
| st0b `func_80114DAC` | 21 → 21 | FUNCTIONAL | 144 / 144 | sweep86,92; stageasm44,48,50 | Excluded (searched): Prior ~60,000-iteration search had no zero; grouped OR improved to 21. RGB multiplication, decrement/early return and accumulated bits did not improve it. No fresh angle. |
| st0b `func_80114E5C` | 2 → 2 | FUNCTIONAL | 192 / 192 | stageasm44 | Foreign exact family: st0e:Stg_object_step_then_fill_packet. |
| st0b `func_80115068` | 72 → 72 | FUNCTIONAL | 540 / 520 | stageasm44 | Foreign exact family: st0e:func_8010D9F8. |
| st0b `func_80115270` | 74 → 74 | FUNCTIONAL | 540 / 520 | stageasm44 | Foreign exact family: st0e:func_8010DC00. |
| st0b `func_80115780` | 145 → 145 | FUNCTIONAL | 408 / 620 | stageasm44 | Foreign exact family: st0d:Stg_draw_slot_pair_spiral. |
| st0b `func_80115BCC` | 118 → 118 | FUNCTIONAL | 484 / 660 | stageasm44 | Foreign exact family: st0d:func_8010B6E8. |
| st0b `Stg_anim_palette_step` | 11 → 11 | FUNCTIONAL | 500 / 500 | stageasm44 | Foreign exact family: st00:Stg_anim_palette_step, st02:func_80105E60, st03:Stg_anim_palette_step, st05:Stg_anim_palette_step, st07:func_80105034, st08:Stg_anim_palette_step, st0d:Stg_anim_palette_step, st13:func_80113D98, st15:Stg_anim_palette_step, st16:Stg_anim_palette_step, st17:Stg_anim_palette_step, st1e:func_801034B8. |
| st0b `func_80116728` | 47 → 47 | FUNCTIONAL | 772 / 772 | sweep97:13; stageasm44,48,50 | Excluded (searched): Prior tail-statement search stayed at 95. Typed-player probes, component copy and flattened flags did not improve current 46; signed player sentinel retained. No fresh angle. |
| st0b `func_80117B14` | 7 → 7 | FUNCTIONAL | 316 / 316 | stageasm44,48,50 | Excluded (searched): Typed six-byte rows reached seven lines. Protected 30m j422 (131641 iterations) yielded only rejected devices; signed differences/lazy gates regressed. No repeat search. |
| st0b `func_80117F30` | 120 → 120 | FUNCTIONAL | 1180 / 1228 | swarm31:16; sweep99:12; stageasm44 | Excluded (device): Split packet read and early single-use link pointer are recorded devices; together-read plain form regressed. No new angle. |
| st14 `func_801012CC` | 129 → 129 | FUNCTIONAL | 1228 / 1216 | stageasm45,51 | Foreign exact family: st00:func_80111810, st09:func_801179AC, st0e:func_8010918C, st13:func_80105088. |
| st14 `func_801023E4` | 17 → 17 | FUNCTIONAL | 820 / 820 | stageasm45,51 | Foreign exact family: st0e:func_8010A2A4, st13:func_80105F14. |
| st14 `func_8010335C` | 1 → 1 | FUNCTIONAL | 224 / 224 | stageasm45,51 | Foreign exact family: st0e:Stg_init_and_set_tile_node, st13:Stg_init_and_set_tile_node. |
| st14 `func_80103810` | 2 → 2 | FUNCTIONAL | 208 / 208 | stageasm45,51 | Foreign exact family: st0e:Stg_hit_switch_press, st13:Stg_hit_switch_press. |
| st14 `Stg_obj_init_child` | 7 → 7 | FUNCTIONAL | 308 / 308 | stageasm45,51 | Foreign exact family: st0e:Stg_obj_init_child, st13:Stg_obj_init_child. |
| st14 `func_80103B10` | 15 → 15 | FUNCTIONAL | 628 / 628 | stageasm45,51 | Foreign exact family: st0e:Stg_scene_flag_wait_and_shrink, st13:Stg_scene_flag_wait_and_shrink. |
| st14 `func_80104058` | 100 → 100 | FUNCTIONAL | 688 / 700 | stageasm45,51 | Foreign exact family: st0e:Stg_row_spawn_walk, st13:Stg_row_spawn_walk. |
| st14 `func_80104B38` | 185 → 185 | FUNCTIONAL | 860 / 932 | stageasm45,51 | Foreign exact family: st09:func_8011A09C, st0e:func_8010D448, st13:func_80108B70. |
| st14 `func_80105578` | 7 → 7 | FUNCTIONAL | 708 / 708 | sweep100:16; stageasm28,45 | Excluded (searched): Prior 45m search r0c6flaq (133k iterations) improved only with an extra colour store/read. OR orders/types/branch and rotation-store order already tried; no repeat search. |
| st14 `func_801059A8` | 177 → 177 | FUNCTIONAL | 888 / 864 | stageasm45,51 | Foreign exact family: st0e:func_8010DF54. |
| st14 `func_80105D28` | 64 → 64 | FUNCTIONAL | 264 / 248 | stageasm45,51 | Never-touch 248 B frame family; Foreign exact family: st0e:func_8010E2D4. |
| st14 `func_80106E00` | 14 → 14 | FUNCTIONAL | 764 / 776 | stageasm45,51 | Foreign exact family: st00:Stg_bounce_update, st09:Stg_bounce_update. |
| st14 `func_801087E0` | 0 → 0 | FUNCTIONAL | 352 / 352 | stageasm45,51 | Foreign exact family: st00:func_80107060, st09:func_8010A68C, st0e:func_801019DC, st13:func_8010C0DC. |
| st14 `func_80109040` | 0 → 0 | FUNCTIONAL | 408 / 408 | stageasm45,51 | Foreign exact family: st09:Stg_actor_variant_init, st0e:Stg_actor_variant_init, st13:Stg_actor_variant_init. |
| st14 `func_8010A02C` | 0 → 0 | FUNCTIONAL | 268 / 268 | stageasm45,51 | Foreign exact family: st09:func_8010BED8, st0e:func_80103710. |
| st14 `func_8010A5F8` | 21 → 21 | FUNCTIONAL | 340 / 340 | stageasm45,51 | Foreign exact family: st09:func_8010C4A4, st0e:func_80103CDC, st13:func_8010DEF4. |
| st14 `func_8010A948` | 16 → 16 | FUNCTIONAL | 196 / 200 | stageasm45,51 | Foreign exact family: st09:func_8010C7F4, st0e:func_8010402C, st13:func_8010E244. |
| st14 `func_8010AA10` | 13 → 13 | FUNCTIONAL | 236 / 236 | stageasm45,51 | Foreign exact family: st09:func_8010C8BC, st0e:func_801040F4, st13:func_8010E30C. |
| st14 `func_8010AF40` | 25 → 0 (m7-stagerule1 F274) | MATCHING | 708 / 724 | stageasm45,51 | Foreign exact family: st09:func_8010CDEC, st0e:Stg_actor_knockback_step, st13:func_8010E83C. |
| st14 `func_8010B39C` | 1 → 1 | FUNCTIONAL | 180 / 180 | stageasm45,51 | Foreign exact family: st09:Stg_actor_reaction_begin, st0e:Stg_actor_reaction_begin, st13:Stg_actor_reaction_begin. |
| st14 `func_8010B714` | 24 → 24 | FUNCTIONAL | 292 / 300 | stageasm45,51 | Foreign exact family: st09:Stg_actor_init. |
| st14 `func_8010B840` | 6 → 6 | FUNCTIONAL | 332 / 332 | stageasm45,51 | Foreign exact family: st09:func_8010D6EC. |
| st14 `func_8010BCD8` | 1 → 1 | FUNCTIONAL | 248 / 248 | stageasm45,51 | Foreign exact family: st09:func_8010DB84. |
| st14 `func_8010C39C` | 8 → 8 | FUNCTIONAL | 124 / 128 | stageasm45,51 | Foreign exact family: st09:Stg_actor_hit_hop_launch. |
| st14 `func_8010CDB0` | 4 → 4 | FUNCTIONAL | 1076 / 1076 | stageasm45,51 | Excluded (searched): Protected 30m j420/wjjumcnp (62027 iterations) did not improve four lines. Unsigned interpolation sum ties; mflo register choice remains at two sites. No repeat search. |
| st14 `func_8010E03C` | 0 → 0 | FUNCTIONAL | 116 / 116 | stageasm45,51 | Foreign exact family: st0e:Stg_title_controller_run. |
| st14 `func_8010E0B0` | 0 → 0 | FUNCTIONAL | 252 / 252 | stageasm45,51 | Foreign exact family: st0e:func_80100BAC. |
| st14 `func_801107AC` | 0 → 0 | FUNCTIONAL | 244 / 244 | stageasm45,51 | Foreign exact family: st00:func_80110070, st05:func_80122764, st06:func_8011DEA8, st09:func_80113878, st0a:func_80112638, st13:func_80102C7C, shl_05:func_800D935C. |
| st14 `func_801115E0` | 75 → 75 | FUNCTIONAL | 728 / 772 | stageasm45,51 | Foreign exact family: st03:func_801125F8, st05:func_8012478C, st0e:Stg_hoverer_chase_player. |
| st14 `func_80112868` | 124 → 124 | FUNCTIONAL | 740 / 920 | stageasm45,51 | Foreign exact family: st09:func_801174E0, st0e:func_8010E424, st11:func_801090A8. |

## Remaining ranking

Both r2-eligible functions were reached. This ranking uses the current retained bodies, not the closer historical snapshots. The other seven entries remain excluded under r1. Any later retry must account for the recorded searches; the two r2 entries are no longer labelled ineligible or a dead end merely from their r1 figures.

| Rank | Overlay / function | Lines | Built / expected B | Requirement to reopen |
|---:|---|---:|---:|---|
| 1 | st14 `func_8010CDB0` | 4 | 1076 / 1076 | New device-free technique beyond the recorded probes; prior search already run. |
| 2 | st0b `func_80117B14` | 7 | 316 / 316 | New device-free technique beyond the recorded probes; prior search already run. |
| 3 | st14 `func_80105578` | 7 | 708 / 708 | New device-free technique beyond the recorded probes; prior search already run. |
| 4 | st0b `func_801071D0` | 13 | 196 / 200 | New device-free technique beyond the recorded probes; no fresh angle identified. |
| 5 | st0b `func_80114DAC` | 21 | 144 / 144 | New device-free technique beyond the recorded probes; prior search already run. |
| 6 | st0b `func_801048FC` | 22 | 2072 / 2076 | R2 retry completed; historical 6-line form remains unrecovered. See r2 recipe/search evidence below. |
| 7 | st0b `func_80113324` | 32 | 248 / 236 | New device-free technique beyond the recorded probes; prior search already run. |
| 8 | st0b `func_80116728` | 47 | 772 / 772 | New device-free technique beyond the recorded probes; prior search already run. |
| 9 | st0b `func_801058E4` | 71 | 1244 / 1252 | R2 retry completed; historical 11-line form remains unrecovered. See r2 recipe/search evidence below. |

The st14 ASM pair `func_8010D984` / `func_8010D9F8` remains untouched, as does the 248 B frame family. The older five-argument reading of st0b `func_801071D0` is superseded by stageasm23: caller +0x10 is not an incoming callee argument, and the real callee has three arguments. This inventory makes no target-UB claim from that rejected signature experiment.

## Earlier hard-document concordance

Line references below were collected from the merged baseline before creating this document. They include all literal name hits so that no earlier hard document is silently omitted; identity and current applicability are established in the qualified inventory above.

| Earlier document | Lines containing a pool name |
|---|---|
| [hard-m7-d1frame1.md](hard-m7-d1frame1.md) | 4 |
| [hard-m7-devsweep1.md](hard-m7-devsweep1.md) | 30, 32, 56, 57, 58, 59, 60, 61, 76, 85 |
| [hard-m7-devsweep2.md](hard-m7-devsweep2.md) | 29, 60, 153, 163, 171, 172, 177, 195, 200, 201, 203, 211, 214, 243, 244, 245, 246, 247, 260, 282, 283, 284, 285, 286, 287, 288, 289, 290, 384, 386, 387, 388, 389, 391, 392, 394, 418, 423, 424, 454, 458, 645, 648, 649, 650, 651, 655, 656, 657, 658, 660, 662, 672 |
| [hard-m7-devsweep3.md](hard-m7-devsweep3.md) | 36 |
| [hard-m7-families10.md](hard-m7-families10.md) | 59, 83 |
| [hard-m7-families11.md](hard-m7-families11.md) | 30 |
| [hard-m7-families15.md](hard-m7-families15.md) | 4 |
| [hard-m7-families18.md](hard-m7-families18.md) | 7 |
| [hard-m7-families2.md](hard-m7-families2.md) | 28, 33, 46 |
| [hard-m7-families3.md](hard-m7-families3.md) | 10, 46, 61, 78 |
| [hard-m7-families4.md](hard-m7-families4.md) | 10, 17 |
| [hard-m7-families5.md](hard-m7-families5.md) | 11, 36, 43, 49, 55 |
| [hard-m7-families6.md](hard-m7-families6.md) | 31 |
| [hard-m7-families7.md](hard-m7-families7.md) | 17 |
| [hard-m7-famport3.md](hard-m7-famport3.md) | 12, 13, 18, 27, 28, 29, 30, 46, 47, 51, 56, 57, 58 |
| [hard-m7-famport4.md](hard-m7-famport4.md) | 10, 11, 12, 19, 26, 31, 32, 33 |
| [hard-m7-farmhits12.md](hard-m7-farmhits12.md) | 14, 17 |
| [hard-m7-farmhits17.md](hard-m7-farmhits17.md) | 33, 43, 46, 47 |
| [hard-m7-farmhits23.md](hard-m7-farmhits23.md) | 17, 19, 24, 26, 29, 31, 32, 33, 36, 41, 42, 43, 46, 53, 55, 57, 66, 67, 72 |
| [hard-m7-farmhits24.md](hard-m7-farmhits24.md) | 15, 18, 31, 34, 35 |
| [hard-m7-farmhits25.md](hard-m7-farmhits25.md) | 15, 23, 24, 25, 26, 27, 44, 46, 47, 56, 62, 78 |
| [hard-m7-farmhits7.md](hard-m7-farmhits7.md) | 40 |
| [hard-m7-functd7.md](hard-m7-functd7.md) | 8, 11, 57, 58 |
| [hard-m7-nearmiss1.md](hard-m7-nearmiss1.md) | 15 |
| [hard-m7-ovlbig1.md](hard-m7-ovlbig1.md) | 36 |
| [hard-m7-ovlbig2.md](hard-m7-ovlbig2.md) | 7, 9 |
| [hard-m7-ovlbig3.md](hard-m7-ovlbig3.md) | 9, 41 |
| [hard-m7-smallasm1.md](hard-m7-smallasm1.md) | 26, 32, 34, 41, 51, 53, 54, 56 |
| [hard-m7-smallasm2.md](hard-m7-smallasm2.md) | 18, 30, 32, 42, 44, 48 |
| [hard-m7-stageasm1.md](hard-m7-stageasm1.md) | 12, 15 |
| [hard-m7-stageasm10.md](hard-m7-stageasm10.md) | 5 |
| [hard-m7-stageasm11.md](hard-m7-stageasm11.md) | 17 |
| [hard-m7-stageasm12.md](hard-m7-stageasm12.md) | 39 |
| [hard-m7-stageasm13.md](hard-m7-stageasm13.md) | 20 |
| [hard-m7-stageasm14.md](hard-m7-stageasm14.md) | 15 |
| [hard-m7-stageasm15.md](hard-m7-stageasm15.md) | 23, 29 |
| [hard-m7-stageasm16.md](hard-m7-stageasm16.md) | 14, 20 |
| [hard-m7-stageasm17.md](hard-m7-stageasm17.md) | 12, 24, 25 |
| [hard-m7-stageasm18.md](hard-m7-stageasm18.md) | 13 |
| [hard-m7-stageasm2.md](hard-m7-stageasm2.md) | 6, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 29, 32, 33, 35, 36, 37, 38, 40 |
| [hard-m7-stageasm23.md](hard-m7-stageasm23.md) | 4, 5, 18, 19 |
| [hard-m7-stageasm24.md](hard-m7-stageasm24.md) | 13, 16 |
| [hard-m7-stageasm25.md](hard-m7-stageasm25.md) | 4, 37 |
| [hard-m7-stageasm28.md](hard-m7-stageasm28.md) | 7, 8 |
| [hard-m7-stageasm29.md](hard-m7-stageasm29.md) | 7, 9, 10, 11, 12, 13 |
| [hard-m7-stageasm33.md](hard-m7-stageasm33.md) | 12, 83, 124 |
| [hard-m7-stageasm34.md](hard-m7-stageasm34.md) | 8, 9, 10, 12, 13, 14 |
| [hard-m7-stageasm37.md](hard-m7-stageasm37.md) | 10, 11, 29, 30, 45, 46, 62 |
| [hard-m7-stageasm39.md](hard-m7-stageasm39.md) | 70 |
| [hard-m7-stageasm42.md](hard-m7-stageasm42.md) | 102, 162 |
| [hard-m7-stageasm44.md](hard-m7-stageasm44.md) | 18, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 74, 78, 79, 80, 81, 82, 83, 85, 87, 88, 96, 97, 98, 99, 100, 101, 102, 103, 104, 116, 117, 118, 119, 120, 121, 123, 125, 126 |
| [hard-m7-stageasm45.md](hard-m7-stageasm45.md) | 25, 36, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 63, 66, 67, 69, 70, 71, 78 |
| [hard-m7-stageasm46.md](hard-m7-stageasm46.md) | 18, 25, 28, 38 |
| [hard-m7-stageasm47.md](hard-m7-stageasm47.md) | 73, 100 |
| [hard-m7-stageasm48.md](hard-m7-stageasm48.md) | 11, 12, 13, 14, 15, 16, 17, 18, 19, 34, 44, 48, 49, 50, 51, 52, 53, 54, 55, 56 |
| [hard-m7-stageasm49.md](hard-m7-stageasm49.md) | 16, 20, 21, 22, 25, 28, 30, 31, 32, 33, 36, 40, 42, 48, 49, 65, 72, 75, 79, 80, 82, 83, 84, 85, 87, 89, 91, 97, 100, 104, 116, 120, 121, 122, 125, 126, 131 |
| [hard-m7-stageasm5.md](hard-m7-stageasm5.md) | 7, 8, 9, 10, 11 |
| [hard-m7-stageasm50.md](hard-m7-stageasm50.md) | 13, 14, 15, 16, 17, 18, 19, 20, 21, 44, 48, 49, 50, 51, 52, 53, 54, 55, 56, 81, 82, 85, 88, 90, 96, 98, 102, 106 |
| [hard-m7-stageasm51.md](hard-m7-stageasm51.md) | 13, 20, 51, 66, 72, 73, 74, 75, 76, 78, 79, 80, 81, 82, 83, 84, 85, 87, 88, 90, 91, 103, 110, 149, 155 |
| [hard-m7-stageasm52.md](hard-m7-stageasm52.md) | 29, 31, 32, 33, 34, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 53, 54, 55, 56, 58, 59, 63 |
| [hard-m7-stageasm8.md](hard-m7-stageasm8.md) | 16 |
| [hard-m7-swarm31.md](hard-m7-swarm31.md) | 12, 16 |
| [hard-m7-sweep100.md](hard-m7-sweep100.md) | 16, 37, 40, 53, 56, 57, 66 |
| [hard-m7-sweep65.md](hard-m7-sweep65.md) | 19, 24 |
| [hard-m7-sweep66.md](hard-m7-sweep66.md) | 32 |
| [hard-m7-sweep67.md](hard-m7-sweep67.md) | 10, 16 |
| [hard-m7-sweep70.md](hard-m7-sweep70.md) | 11, 32, 36 |
| [hard-m7-sweep71.md](hard-m7-sweep71.md) | 9, 32, 33 |
| [hard-m7-sweep72.md](hard-m7-sweep72.md) | 9 |
| [hard-m7-sweep74.md](hard-m7-sweep74.md) | 11, 28, 39, 44 |
| [hard-m7-sweep82.md](hard-m7-sweep82.md) | 22 |
| [hard-m7-sweep86.md](hard-m7-sweep86.md) | 24, 34 |
| [hard-m7-sweep90.md](hard-m7-sweep90.md) | 18 |
| [hard-m7-sweep91.md](hard-m7-sweep91.md) | 12, 20 |
| [hard-m7-sweep92.md](hard-m7-sweep92.md) | 23, 67 |
| [hard-m7-sweep97.md](hard-m7-sweep97.md) | 13 |
| [hard-m7-sweep98.md](hard-m7-sweep98.md) | 13, 25 |
| [hard-m7-sweep99.md](hard-m7-sweep99.md) | 12, 13, 25 |
| [hard-m7-swfix15.md](hard-m7-swfix15.md) | 9, 26 |
| [hard-m7-swfix7.md](hard-m7-swfix7.md) | 10 |
| [hard-m7-swfixst1b.md](hard-m7-swfixst1b.md) | 60 |
| [hard-m7-walkstops1.md](hard-m7-walkstops1.md) | 11 |
| [hard-ptrorder.md](../hard-ptrorder.md) | 799, 802, 865, 873 |
| [hard.md](../hard.md) | 795, 798, 800, 811, 814, 818, 821, 824, 869 |

## R2 retry evidence

`func_801048FC`: seven manual variants reduced the weighted diff score from 8047 to 770 and the retained body from 276 to 22 differing lines. Rebuilt the `D_8011AB54[]` displacement loads and call-before-loop-initializers recipe, then corrected signed timer loads, phase wrapping and companion-address reloads across callbacks. The 21-line variant used a parked mask local and was rejected; the retained 22-line body uses the literal shift. The independent fixture passes 6,401 checks over 1,600 cases; changing the dispatch mask from `0x10 << i` to `0x20 << i` fails 2,069 checks. Farm j476/xlad718d completed one 30-minute, eight-core search (53,035 iterations, time-limit rc 124; collecting wrapper exit 0). Best score 700 moves the scratchpad +0x16A write into the else branch, changing behavior: transplanting that change into the real FUNCTIONAL body fails 266 of the fixture's 6,401 checks. The other sub-770 forms change calls, substitute an incompatible handler pointer, park a constant, or only reorder scratchpad stores. None is retained; the manual 22-line form remains.

`func_801058E4`: nineteen manual variants rebuilt the `D_8011AB5C[]` loads, `(u16)` heading, shifted countdown, shifted component index, `px`/`pz` plus shared `dx`, and 0xE4 tail/0x10 end-record recipe. The retained score is 1960, 71 differing lines, 1244/1252 B; its natural frame matches the target. A whole-actor byte access retains the assembly-selected component index without imposing a new nine-element C array bound. The independent fixture covers 2,592 cases and passes 7,777 checks; changing the strict unsigned distance bounds from `< 0x400` to `<= 0x400` fails 169 checks. Farm j477/xlnf90xj completed one 20-minute, eight-core search (121,686 iterations, time-limit rc 124; collecting wrapper exit 0). Best score 545 only moves the flag 0x200 store before brightness initialization. This unexplained scheduling-only reorder is not retained; the manual 71-line form remains.

Both searches used the real compiler/settings and ran only on the farm. No candidate was adopted and no MATCHING promotion is claimed. The r2 report records search review and fixture evidence. Neither historical best was reproduced; neither was dismissed as inapplicable.

## Validation handoff

R1 final farm j470 passed both `pc-test-farm` and `pc-san-test-farm`: 614 functions, 89,879,166 / 89,879,172 checks, at `286421a04d4528390a3bcfb948390260822803eb` (details in `.team/m7-stageasm55-r1-report.md`). R2 range/build checks, bounded search outcomes and final exact-SHA normal/sanitizer farm results belong to `.team/m7-stageasm55-r2-report.md`.
