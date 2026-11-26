# m7-stageasm47: st00/st06/st0e/st17/st19 FUNCTIONAL retries

Step 0 completed at merge `99bb6c615`, before production edits. All 114 guarded functions were freshly compiled with the same `diff.py --nonmatching` pipeline, using each unit compiler and refreshed linked overlay ELF. Start/end count differing lines; bytes are built / expected symbol extent. Zero-distance guarded code is not a promotion verdict. `dupes.py --list` exact families and conservative unverified families were checked against every protected/foreign overlay, including st0a/st0b in review.

## Complete inventory

| Function | Start | End | Form | Bytes / expected | Eligibility / remaining difference |
|---|---:|---:|---|---:|---|
| `st00 Stg_entry_setup` | 0 | 0 | FUNCTIONAL unchanged | 524 / 524 | Recorded exclusion: rectangle read/store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 func_801010C4` | 0 | 0 | FUNCTIONAL unchanged | 672 / 672 | Recorded exclusion: initialization store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 Stg_bounce_update` | 14 | 14 | FUNCTIONAL unchanged | 764 / 776 | Foreign family: st09, st14, st1a, st1d |
| `st00 func_80104A08` | 74 | 74 | FUNCTIONAL unchanged | 492 / 476 | Foreign family: st09 |
| `st00 func_80105DEC` | 0 | 0 | FUNCTIONAL unchanged | 576 / 576 | Foreign family: st09; Recorded exclusion: early saved origin pointer (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 Stg_init_bobbing_object` | 0 | 0 | FUNCTIONAL unchanged | 428 / 428 | Recorded exclusion: scale store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 func_80107060` | 21 | 21 | FUNCTIONAL unchanged | 344 / 352 | Foreign family: st09, st13, st14, st1a, st1d (includes conservative unverified candidate) |
| `st00 func_80108220` | 41 | 41 | FUNCTIONAL unchanged (MATCHING since stagerule1 F687) | 684 / 692 | Foreign family: st09 |
| `st00 func_8010C35C` | 4 | 4 | FUNCTIONAL unchanged | 628 / 628 | Foreign family: st13 (includes conservative unverified candidate) |
| `st00 func_8010C6B8` | 74 | 74 | FUNCTIONAL unchanged | 392 / 360 | Foreign family: st02 |
| `st00 func_8010D9A8` | 73 | 73 | FUNCTIONAL unchanged | 392 / 312 | Eligible; earlier attempts must be read before a new probe |
| `st00 func_8010E6E0` | 75 | 75 | FUNCTIONAL unchanged | 392 / 312 | Eligible; earlier attempts must be read before a new probe |
| `st00 func_80110070` | 0 | 0 | FUNCTIONAL unchanged | 244 / 244 | Foreign family: shl_05, st05, st09, st0a, st0b, st13, st14; Recorded exclusion: D2 copy family (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 func_8011085C` | 19 | 19 | FUNCTIONAL unchanged | 836 / 836 | Foreign family: st09 |
| `st00 Stg_watch_init` | 0 | 0 | MATCHING since m7-stagerule1 F301 (the st09 Stg_watch_init body; was FUNCTIONAL unchanged) | 248 / 248 | Foreign family: st09, st1a, st1d (includes conservative unverified candidate); Recorded exclusion: parked constant (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 func_80111810` | 129 | 129 | FUNCTIONAL unchanged | 1228 / 1216 | Foreign family: st09, st13, st14, st1a, st1d (includes conservative unverified candidate) |
| `st00 func_80112568` | 36 | 36 | FUNCTIONAL unchanged | 376 / 372 | Foreign family: st09 |
| `st00 func_801129D4` | 8 | 8 | FUNCTIONAL unchanged | 224 / 224 | Eligible; Typed matrix stays 8; j428 best reorders the state increment before initialization, rejected; state-byte load/store placement and relocation spelling differ |
| `st00 St00_set_matrix_at_slot0_actor_midpoint` | 2 | 2 | FUNCTIONAL unchanged | 240 / 240 | Recorded exclusion: unused frame locals (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 func_80112F70` | 14 | 14 | FUNCTIONAL unchanged | 160 / 160 | Recorded exclusion: unused frame locals (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 func_80114170` | 9 | 9 | FUNCTIONAL unchanged | 512 / 512 | Foreign family: st09; Recorded exclusion: early single-use pointer (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 func_801164A8` | 0 | 0 | FUNCTIONAL unchanged | 432 / 432 | Recorded exclusion: unused frame local (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st00 func_8011917C` | 79 | 79 | FUNCTIONAL unchanged | 544 / 540 | Eligible; earlier attempts must be read before a new probe |
| `st00 Stg_anim_palette16_step` | 6 | 6 | FUNCTIONAL unchanged | 460 / 460 | Recorded exclusion: frame local and signed palette shifts (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_80103438` | 47 | 47 | FUNCTIONAL unchanged | 708 / 728 | Eligible; Nested wait gate stays 47; player byte stores/state-machine registers differ |
| `st06 func_80104344` | 13 | 13 | FUNCTIONAL unchanged | 176 / 176 | Recorded exclusion: recorded store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_80105234` | 14 | 14 | FUNCTIONAL unchanged | 180 / 180 | Recorded exclusion: recorded store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_80105D20` | 0 | 0 | FUNCTIONAL unchanged | 2296 / 2296 | Recorded exclusion: unused frame local (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_801067CC` | 5 | 5 | FUNCTIONAL unchanged | 180 / 176 | Eligible; Typed row index stays 5; pointer loop worsens to 11; j427 best adds duplicate branches and an empty loop, rejected; initialization/loop scheduling differs |
| `st06 Stg_actor_shadow_step` | 92 | 92 | FUNCTIONAL unchanged | 684 / 644 | Foreign family: st05, st0a, st0c, st10, st11 (includes conservative unverified candidate) |
| `st06 func_80108F6C` | 4 | 4 | FUNCTIONAL unchanged | 388 / 388 | Foreign family: st05, st0a, st0c, st10, st11 |
| `st06 func_8010C0F4` | 2 | 2 | FUNCTIONAL unchanged | 280 / 280 | Recorded exclusion: overlapping store (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_8010DD70` | 0 | 0 | FUNCTIONAL unchanged | 280 / 280 | Recorded exclusion: overlapping store (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_8010E234` | 0 | 0 | FUNCTIONAL unchanged | 280 / 280 | Recorded exclusion: overlapping store (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_80112C9C` | 0 | 0 | FUNCTIONAL unchanged | 284 / 284 | Recorded exclusion: overlapping store (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_80112F34` | 0 | 0 | FUNCTIONAL unchanged | 280 / 280 | Recorded exclusion: overlapping store (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_80114988` | 0 | 0 | FUNCTIONAL unchanged | 352 / 352 | Recorded exclusion: unused frame local (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 St06_table_cue_actor_update` | 11 | 11 | FUNCTIONAL unchanged | 108 / 116 | Own-lane family: st0b copy, frozen this task (includes conservative unverified candidate) |
| `st06 St06_step_flyer_launch_child` | 0 | 0 | FUNCTIONAL unchanged | 516 / 516 | Recorded exclusion: early counter preload (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_80119B78` | 3 | 3 | FUNCTIONAL unchanged | 276 / 276 | Recorded exclusion: recorded store/read order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st06 func_80119EFC` | 0 | 0 | FUNCTIONAL unchanged | 536 / 536 | Foreign family: st05, st08 |
| `st06 func_8011C0CC` | 20 | 20 | FUNCTIONAL unchanged | 224 / 224 | Foreign family: st0b, st10 |
| `st06 func_8011CA58` | 66 | 66 | FUNCTIONAL unchanged | 300 / 396 | Foreign family: st05, st08 |
| `st06 func_8011CEB4` | 21 | 21 | FUNCTIONAL unchanged | 304 / 308 | Foreign family: st05, st08 |
| `st06 func_8011DEA8` | 0 | 0 | FUNCTIONAL unchanged | 244 / 244 | Foreign family: shl_05, st05, st09, st0a, st0b, st13, st14 |
| `st06 func_8011EEBC` | 65 | 65 | FUNCTIONAL unchanged | 740 / 760 | Eligible; earlier attempts must be read before a new probe |
| `st06 func_8011FC94` | 30 | 30 | FUNCTIONAL unchanged | 420 / 424 | Foreign family: st03, st05, st08, st0c, st12, st1b |
| `st06 func_80120968` | 9 | 9 | FUNCTIONAL unchanged | 164 / 164 | Recorded exclusion: D7 scheduling history (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st0e func_80100BAC` | 0 | 0 | FUNCTIONAL unchanged | 252 / 252 | Foreign family: st14 |
| `st0e func_801019DC` | 0 | 0 | FUNCTIONAL unchanged | 352 / 352 | Foreign family: st09, st13, st14, st1a, st1d (includes conservative unverified candidate) |
| `st0e func_80102104` | 17 | 17 | FUNCTIONAL unchanged | 216 / 208 | Recorded exclusion: ABI/signature bound: target leaves a1/a2 unset for the real three-argument handler; hard-m7-stageasm22 and hard-m7-farmhits6 |
| `st0e Stg_actor_variant_init` | 10 | 10 | FUNCTIONAL unchanged | 408 / 408 | Foreign family: st09, st13, st14, st1d |
| `st0e func_80103710` | 6 | 6 | FUNCTIONAL unchanged | 268 / 268 | Foreign family: st09, st14, st1d |
| `st0e Stg_actor_reaction_begin` | 1 | 1 | FUNCTIONAL unchanged | 180 / 180 | Foreign family: st09, st13, st14, st1d |
| `st0e func_80104F10` | 20 | 20 | FUNCTIONAL unchanged | 400 / 400 | Eligible; Nested unsigned lifetime gate stays 20; threshold constant and copy/load register scheduling differ |
| `st0e Stg_start_hit_knockback` | 1 | 1 | FUNCTIONAL unchanged | 220 / 220 | Foreign family: st09, st13 |
| `st0e func_8010645C` | 1 | 1 | FUNCTIONAL unchanged | 268 / 268 | Foreign family: st09, st13 |
| `st0e Stg_leaper_turn_back_step` | 5 | 5 | FUNCTIONAL unchanged | 168 / 168 | Foreign family: st09, st13 |
| `st0e Stg_hoverer_chase_player` | 76 | 76 | FUNCTIONAL unchanged | 728 / 772 | Foreign family: st03, st05, st14, st1a |
| `st0e func_801081AC` | 34 | 34 | FUNCTIONAL unchanged | 276 / 300 | Recorded exclusion: Recorded single-use +0xCC view and toggle scheduling; hard-m7-farmhits24 |
| `st0e func_8010918C` | 129 | 129 | FUNCTIONAL unchanged | 1228 / 1216 | Foreign family: st09, st13, st14, st1a, st1d (includes conservative unverified candidate) |
| `st0e func_8010A2A4` | 17 | 17 | FUNCTIONAL unchanged | 820 / 820 | Foreign family: st13, st14 |
| `st0e Stg_init_and_set_tile_node` | 1 | 1 | FUNCTIONAL unchanged | 224 / 224 | Foreign family: st13, st14 |
| `st0e Stg_hit_switch_press` | 2 | 2 | FUNCTIONAL unchanged | 208 / 208 | Foreign family: st13, st14 |
| `st0e Stg_obj_init_child` | 7 | 7 | FUNCTIONAL unchanged | 308 / 308 | Foreign family: st13, st14 |
| `st0e Stg_scene_flag_wait_and_shrink` | 15 | 15 | FUNCTIONAL unchanged | 628 / 628 | Foreign family: st13, st14 |
| `st0e Stg_row_spawn_walk` | 100 | 100 | FUNCTIONAL unchanged | 688 / 700 | Foreign family: st13, st14 |
| `st0e func_8010D448` | 185 | 185 | FUNCTIONAL unchanged | 860 / 932 | Foreign family: st09, st13, st14, st1a |
| `st0e func_8010D9F8` | 72 | 72 | FUNCTIONAL unchanged | 540 / 520 | Own-lane family: st0b copy (frozen this task; eligible family work next round) |
| `st0e func_8010DC00` | 74 | 74 | FUNCTIONAL unchanged | 540 / 520 | Own-lane family: st0b copy (frozen this task; eligible family work next round) |
| `st0e func_8010DF54` | 177 | 177 | FUNCTIONAL unchanged | 888 / 864 | Foreign family: st14, st1a |
| `st0e func_8010E2D4` | 64 | 64 | FUNCTIONAL unchanged | 264 / 248 | Foreign family: st14, st1a; Never-touch 248-byte frame family |
| `st0e func_8010E424` | 124 | 124 | FUNCTIONAL unchanged | 740 / 920 | Foreign family: st09, st11, st14 |
| `st0e func_8010E8A0` | 33 | 33 | FUNCTIONAL unchanged | 376 / 372 | Recorded exclusion: Recorded dead-write device and unmasked shift UB in the old matching form; hard-m7-sw29 and hard-m7-stageasm27 |
| `st17 Stg_row_table_alloc` | 0 | 0 | FUNCTIONAL unchanged | 428 / 428 | Foreign family: st0a, st0b, st0d; Recorded exclusion: recorded read/store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 func_801028D0` | 0 | 0 | FUNCTIONAL unchanged | 164 / 164 | Foreign family: st0a, st0b, st0d; Recorded exclusion: early pointer/store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 func_80106848` | 0 | 0 | FUNCTIONAL unchanged | 164 / 164 | Foreign family: st0a, st0b, st0d; Recorded exclusion: early pointer/store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 St17_timed_paired_script_actor_update` | 0 | 0 | FUNCTIONAL unchanged | 116 / 116 | Foreign family: st0b (includes conservative unverified candidate); Recorded exclusion: early pointer (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 St17_apply_first_hit` | 2 | 2 | FUNCTIONAL unchanged | 160 / 160 | Recorded exclusion: parked mask constant (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 St17_orbit_actor_append_near_points` | 20 | 20 | FUNCTIONAL unchanged | 328 / 328 | Recorded exclusion: Two held table addresses banned by D7; hard-m7-farmhits24 |
| `st17 func_8010B68C` | 10 | 10 | FUNCTIONAL unchanged | 280 / 280 | Recorded exclusion: target omits real sixth argument (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 St17_step_cursor_effect_group` | 0 | 0 | FUNCTIONAL unchanged | 452 / 452 | Recorded exclusion: cancelling increments (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 func_801105F8` | 20 | 20 | FUNCTIONAL unchanged | 224 / 224 | Foreign family: st0b, st10 |
| `st17 func_801114E4` | 172 | 172 | FUNCTIONAL unchanged | 688 / 668 | Own-lane family: st0a, st0b copies (frozen this task; eligible family work next round) |
| `st17 func_80111780` | 175 | 175 | FUNCTIONAL unchanged | 712 / 764 | Own-lane family: st0a, st0b copies (frozen this task; eligible family work next round) |
| `st17 func_80111AB8` | 31 | 31 | FUNCTIONAL unchanged | 664 / 668 | Eligible; Signed rand local worsens to 41; jump-table destinations and random register allocation differ |
| `st17 Stg_shot_init` | 14 | 14 | FUNCTIONAL unchanged | 1032 / 1032 | Foreign family: st05, st0a, st0c, st10, st11; Recorded exclusion: scheduler local/store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 St17_emit_sparks_below` | 7 | 7 | FUNCTIONAL unchanged | 340 / 344 | Recorded exclusion: parked constant needed by recorded match (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 St17_emit_sparks_negative_z` | 19 | 19 | FUNCTIONAL unchanged | 344 / 344 | Recorded exclusion: parked constant needed by recorded match (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 func_80113894` | 5 | 5 | FUNCTIONAL unchanged | 476 / 476 | Recorded exclusion: parked stride and single-use pointer (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 func_80114060` | 67 | 67 | FUNCTIONAL unchanged | 460 / 496 | Recorded exclusion: Parked zero and uninitialized position word in target-form attempt; hard-m7-sweep96 |
| `st17 Stg_anim_palette_step` | 11 | 11 | FUNCTIONAL unchanged | 500 / 500 | Foreign family: st02, st03, st05, st07, st08, st0b, st0d, st13, st14, st15, st16, st1a, st1d, st1e; Recorded overlapping colour stores (hard-m7-devsweep2) |
| `st17 func_80115274` | 27 | 27 | FUNCTIONAL unchanged | 348 / 348 | Recorded exclusion: recorded rotation store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 func_801153D0` | 30 | 30 | FUNCTIONAL unchanged | 348 / 348 | Recorded exclusion: recorded rotation store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st17 func_80115C24` | 32 | 32 | FUNCTIONAL unchanged | 1092 / 1096 | Eligible; Typed fixed-position subrecord stays 32; constant/store scheduling differs |
| `st17 St17_step_timeline_unlock_and_spawn_records` | 28 | 28 | FUNCTIONAL unchanged | 212 / 212 | Recorded exclusion: Parked mask / redundant-condition match; hard-m7-sw29 and hard-m7-stageasm9 |
| `st19 func_80101B4C` | 0 | 0 | FUNCTIONAL unchanged | 364 / 364 | Foreign family: st03, st04, st05, st08, st0a, st0b, st0c, st0d, st0f, st10, st11, st12, st13, st1a, st1b, st1c |
| `st19 func_80104124` | 140 | 140 | FUNCTIONAL unchanged | 888 / 912 | Eligible; earlier attempts must be read before a new probe |
| `st19 func_801046A0` | 16 | 16 | FUNCTIONAL unchanged | 692 / 692 | Recorded exclusion: field-interior view/store order (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st19 St19_fire_muzzle` | 28 | 28 | FUNCTIONAL unchanged | 544 / 540 | Eligible; Bounded side switch worsens to 33; player address hoisting and helper registers differ |
| `st19 func_80106238` | 26 | 26 | FUNCTIONAL unchanged | 612 / 616 | Eligible; Sector switch worsens to 57; selector/call registers and branches differ |
| `st19 func_8010720C` | 31 | 31 | FUNCTIONAL unchanged | 412 / 440 | Recorded exclusion: Early single-use +0x2E8/+0x360 addresses; hard-m7-stageasm4/22 |
| `st19 func_80109A38` | 31 | 31 | FUNCTIONAL unchanged | 224 / 224 | Foreign family: st0b, st10 |
| `st19 func_8010A924` | 172 | 172 | FUNCTIONAL unchanged | 688 / 668 | Own-lane family: st0a, st0b copies (frozen this task; eligible family work next round) |
| `st19 func_8010ABC0` | 175 | 175 | FUNCTIONAL unchanged | 712 / 764 | Own-lane family: st0a, st0b copies (frozen this task; eligible family work next round) |
| `st19 func_8010B64C` | 44 | 44 | FUNCTIONAL unchanged | 436 / 424 | Foreign family: st03, st05, st08, st0c, st12, st1b |
| `st19 func_8010FCD4` | 72 | 72 | FUNCTIONAL unchanged | 384 / 436 | Recorded exclusion: PS1_RESIDUE uninitialized output (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st19 St19_run_scene_script` | 1 | 1 | FUNCTIONAL unchanged | 148 / 148 | Eligible; Sentinel switch stays 1; j426 zero score adds redundant state reads and an empty conditional, rejected; callback argument move / jalr delay slot differs |
| `st19 func_80111458` | 10 | 10 | FUNCTIONAL unchanged | 256 / 268 | Recorded exclusion: Raw-offset read scheduling device; hard-m7-stageasm4 and hard-m7-sw29 |
| `st19 func_80111B1C` | 23 | 23 | FUNCTIONAL unchanged | 236 / 236 | Recorded exclusion: Recorded output-store order device; hard-dwaudit and hard-m7-smallasm1 |
| `st19 func_80113048` | 1 | 1 | FUNCTIONAL unchanged | 236 / 236 | Recorded exclusion: early single-use pointer (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st19 St19_step_actor_clip_06_script_cues` | 12 | 12 | FUNCTIONAL unchanged | 120 / 132 | Recorded exclusion: early single-use pointer (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st19 St19_step_actor_clip_01_slide_z` | 1 | 1 | FUNCTIONAL unchanged | 180 / 180 | Recorded exclusion: early single-use pointer (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |
| `st19 func_80114E60` | 29 | 29 | FUNCTIONAL unchanged | 344 / 356 | Recorded exclusion: early single-use pointer (hard-m7-devsweep2/3, stageasm38/40/41, farmhits24) |

## Retry log

New ideas and their outcomes are recorded here before/after each probe. Earlier attempts: stageasm38/39/40/41/43, plus function-specific hard-doc headings.

- Before probing st19 `80110630`: read stageasm4/22/39/41, sweep86, smallasm1. New idea: express the sentinel-byte split as a switch with a common completion label, retaining the post-callback state read. Typed-table locals and the recorded split-if forms are not repeated. A protected 30-minute farm search will retain immutable emitted prototypes for all direct callees and the entry signature.
- Before probing st06 `801067CC`: read stageasm6/22/39/41, sweep86, farmhits6/12 and nearmiss1. New idea: represent the 0x14-byte source rows as a real array of typed descriptors and iterate that array, rather than the already-tried byte-stride loops. The real void initialization callee remains fixed.
- Before probing st00 `801129D4`: read stageasm19/40, hard-dwaudit and hard-ptrorder (init/scale description). New idea: a multi-use typed matrix subrecord for the eight existing word stores, formed where the matrix initialization begins; no early state store or padding. Existing test is retained.

Historical exclusion audit: the inventory above distinguishes guarded production code from rejected historical target forms. Explicit device/ABI/UB blockers are excluded even when the current FUNCTIONAL implementation is defined. Merely having a rejected mutant does not exclude the otherwise eligible 1/5-line functions. The earlier broad fake-view grouping for st19 `601C` and st00 `1917C` is superseded by their later device-free FUNCTIONAL descriptions; they remain eligible.

- First hand probes: st19 sentinel switch stays 1 line, 148/148 B; st06 descriptor-pointer loop is worse (11, 168/176 B), descriptor-index loop stays 5 (180/176 B); st00 matrix subrecord stays 8 (224/224 B). No production edit. Protected 30m NFS runs: j426/wnaism1d, j427/wnbb5yle, j428/wnbcfhpw.
- Before probing st0e `80104F10`: read stageasm39/41 and all matching hard-doc hits. New idea: split the lifetime gate into nested tests with an inclusive unsigned threshold (`>= 0x5F5E10`), retaining all copy/store order and post-callback reads. This differs from the recorded reversed gate and whole-copy probes.
- Before probing st19 `80106238`: read stageasm27/39/41, farmhits16/17. New idea: select the four bearing quadrants with a switch on the masked angle sector, rather than retrying selector widths or typed direction rows.
- Before probing st19 `8010601C`: read stageasm4/39/41, sweep96/100 and smallasm2. New idea: a bounded switch on the signed side byte, selecting the same two shot rows; no early pointer or player-view changes.

- Second hand probes: st0e nested lifetime gate stays 20 lines, 400/400 B; st19 bearing-sector switch worsens 26 to 57, 608/616 B; side-byte switch worsens 28 to 33, 552/540 B. Scratch only.
- Before probing st17 `80111AB8`: read stageasm11/14/38/40/43, farmhits17. New idea: use the signed return type of `rand()` for its local, with unsigned casts retained on the shifted bit extraction; the grouped cases and f50 stores remain unchanged.
- Before probing st17 `80115C24`: read stageasm14/38/40/43, sweep98 and the hard.md attempt. New idea: use a real fixed-position subrecord pointer at each object's fixed-coordinate initialization, with three actual field writes; no declaration/signature changes or early address lifetime.
- Before probing st06 `80103438`: read stageasm6/27/39/41, farmhits17. New idea: express the case-4 wait path as nested gates and a common advance label, preserving the order and short-circuiting of calls/global reads. This does not repeat typed intro/player views.

- Third hand probes: st17 signed-rand form worsens 31 to 41 lines (672/668 B); fixed-position subrecord stays 32 (1092/1096 B); st06 nested wait gate stays 47 (708/728 B). Scratch only; production remains unchanged.
- History-only follow-up for the two st00 sequence steppers: read the shared `8010C6B8` heading in hard-m7-swfix14. The PS1_P_LOW replacement and retained counter-address variants were already tried there, so they were not repeated here.

### Completed protected search audit

All three task-local clients exited 0. Each search used four cores, an immutable entry signature and immutable real direct-callee declarations. The st19 search stopped on score zero after 432 seconds; st06 and st00 exhausted their 1,800-second budgets (farm rc 124, normal search timeout). A search completion is not an equivalence verdict.

| Queue / farm job | Best permuter score | Recompiled candidate lines; bytes / expected | Decision |
|---|---:|---|---|
| j426 / wnaism1d, st19 `80110630` | 0 | 0; 148 / 148 | Reject: adds `new_var = rec->state && rec->state` and an empty `if (new_var && rec->state)`. No gameplay reason explains the reads or conditional. Removing the entire addition restores 1 line, 148 / 148 B. |
| j427 / wnbb5yle, st06 `801067CC` | 50 | 7; 176 / 176 | Reject: duplicates the same call/write in both arms of `if (i)` and inserts an empty `do {} while (0)`. Removing both devices restores 5 lines, 180 / 176 B. |
| j428 / wnbcfhpw, st00 `801129D4` | 30 | 10; 224 / 224 | Reject: moves `f08 += 1` before `f0D`, color and matrix initialization solely for scheduling. Restoring the completion order returns 8 lines, 224 / 224 B. |

The figures above recompile each returned body in its full original translation unit and use the inventory's linked-ELF comparison; permuter scores are a separate metric. The st19 runner-up (score 5) and all three score-10 forms assign new pointer locals inside the switch before its first label: execution skips those assignments, then the callback uses an uninitialized pointer. They are rejected as UB. The st06 next candidate also retains the empty loop and parks constant 1 in a local; st00's other candidate adds unused assignment locals and retains the early state increment. No candidate was installed in production.

Returned files are local build artifacts under `build/us/stageasm47/farm-<seed-tag>/`; candidate-versus-clean whole-unit measurements are in `/tmp/stageasm47-audit-unit.log`. Production end figures remain equal to start throughout the inventory. The bounded round ends here: nine new hand probes and three protected searches, no retained source/test/tool changes or promotions. The five eligible functions with no new probe are st06 `8011EEBC`, st00 `8010D9A8`, `8010E6E0`, `8011917C`, and st19 `80104124`; their distances remain in the ranking below. No new test or naming commit is due.

## Remaining eligible ranking

- `st19 St19_run_scene_script`: 1 lines, 148 / 148 B.
- `st06 func_801067CC`: 5 lines, 180 / 176 B.
- `st00 func_801129D4`: 8 lines, 224 / 224 B.
- `st0e func_80104F10`: 20 lines, 400 / 400 B.
- `st19 func_80106238`: 26 lines, 612 / 616 B.
- `st19 St19_fire_muzzle`: 28 lines, 544 / 540 B.
- `st17 func_80111AB8`: 31 lines, 664 / 668 B.
- `st17 func_80115C24`: 32 lines, 1092 / 1096 B.
- `st06 func_80103438`: 47 lines, 708 / 728 B.
- `st06 func_8011EEBC`: 65 lines, 740 / 760 B.
- `st00 func_8010D9A8`: 73 lines, 392 / 312 B.
- `st00 func_8010E6E0`: 75 lines, 392 / 312 B.
- `st00 func_8011917C`: 79 lines, 544 / 540 B.
- `st19 func_80104124`: 140 lines, 888 / 912 B.
