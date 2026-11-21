# m7-famport3 r1: FUNCTIONAL near-miss retries

Measured after opening merge `50589666e` using `tools/diff.py FUNC --unit UNIT --nonmatching`. Symbol extents are built/expected bytes. All 48 FUNCTIONAL bodies are listed, sorted by differing lines. Zero lines does not supersede a recorded device ruling. Compiler flags remain unchanged (`-G0`).

Family identities were checked with `tools/dupes.py --list` and `tools/families.py`. Copies in lane3 st04/st05/st08/st09/st13/st1e/shl_0d or lane4 st1a/st1d exclude a family from edits. Lane4's additional claims stages st02/st03/st06/st0e/st14/st19 and the small stages/shl_02..shl_0b were also checked; the only additional overlap is st10 func_8010A584 (st06/st19), excluded here. In particular, the 92-line actor family has an active st05 copy, so its three owned copies are inventoried but excluded under the brief's explicit ownership rule.

## Merged baseline inventory

| Function | Overlay | Lines off | Built/expected B | Family copies | Newest prior hard note and attempt | Eligibility |
|---|---|---:|---:|---|---|---|
| `Stg_entry_setup` | st0c | 0 | 464/464 | No exact family in survey | `docs/hard-m7-devsweep2.md`: reuses rect_off for the loaded entry word; byte-identical device retained. The newer hard-ptrorder note names the different st05 function. | Eligible |
| `func_801060A4` | st0d | 0 | 364/364 | `st03:Stg_near_mode2_pick`, `st04:Stg_near_mode2_pick`, `st05:Stg_near_mode2_pick`, `st06:Stg_near_mode2_pick`, `st08:Stg_near_mode2_pick`, `st0a:Stg_near_mode2_pick`, `st0b:Stg_near_mode2_pick`, `st0c:Stg_near_mode2_pick`, `st0d:Stg_near_mode2_pick`, `st0f:Stg_near_mode2_pick`, `st10:Stg_near_mode2_pick`, `st11:Stg_near_mode2_pick`, `st12:Stg_near_mode2_pick`, `st13:Stg_near_mode2_pick`, `st19:Stg_near_mode2_pick`, `st1a:Stg_near_mode2_pick`, `st1b:Stg_near_mode2_pick`, `st1c:Stg_near_mode2_pick` | `docs/hard-m7-stageasm46.md`:  st0f Stg_near_mode2_pick ; 22 ; 22 ; 352 / 364 ; FUNCTIONAL ; excluded: active-lane family: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st0a:Stg_near_mode2_pick, st0b:Stg_near_mode2_pick, st0c:Stg_near_mode2_pick, st0d:Stg_near_mode2_pick, st10:Stg_near_mode2_pick, st11:Stg_near_mode2_pick, st13:Stg_near_mode2_pick  | Excluded: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st13:Stg_near_mode2_pick, st1a:Stg_near_mode2_pick |
| `func_80109324` | st0d | 0 | 164/164 | `st0a:func_801091F0`, `st0b:func_8010AB6C`, `st0d:func_80109324`, `st17:func_801028D0`, `st17:func_80106848` | `docs/hard-m7-stageasm44.md`:  st0a func_801091F0 ; 19 ; 164/164 ; active family: st0d:func_80109324  | Eligible |
| `func_801072D0` | st0c | 2 | 212/212 | `st0a:Stg_timed_retreat_step`, `st0c:Stg_timed_retreat_step`, `st10:Stg_timed_retreat_step`, `st11:Stg_timed_retreat_step` | `docs/hard-m7-stageasm44.md`:  st0a Stg_timed_retreat_step ; 13 ; 200/212 ; active family: st0c:Stg_timed_retreat_step, st10:Stg_timed_retreat_step, st11:Stg_timed_retreat_step  | Eligible |
| `func_80105C0C` | st11 | 2 | 212/212 | `st0a:Stg_timed_retreat_step`, `st0c:Stg_timed_retreat_step`, `st10:Stg_timed_retreat_step`, `st11:Stg_timed_retreat_step` | `docs/hard-m7-stageasm44.md`:  st0a Stg_timed_retreat_step ; 13 ; 200/212 ; active family: st0c:Stg_timed_retreat_step, st10:Stg_timed_retreat_step, st11:Stg_timed_retreat_step  | Eligible |
| `func_801028DC` | st0c | 4 | 388/388 | `st05:func_8010B438`, `st06:func_80108F6C`, `st0a:func_801029CC`, `st0c:func_801028DC`, `st10:func_80101F5C`, `st11:func_80101218` | `docs/hard-m7-stageasm44.md`:  st0a func_801029CC ; 4 ; 388/388 ; active family: st05:func_8010B438, st0c:func_801028DC, st10:func_80101F5C, st11:func_80101218  | Excluded: st05:func_8010B438 |
| `func_80101218` | st11 | 4 | 388/388 | `st05:func_8010B438`, `st06:func_80108F6C`, `st0a:func_801029CC`, `st0c:func_801028DC`, `st10:func_80101F5C`, `st11:func_80101218` | `docs/hard-m7-stageasm44.md`:  st0a func_801029CC ; 4 ; 388/388 ; active family: st05:func_8010B438, st0c:func_801028DC, st10:func_80101F5C, st11:func_80101218  | Excluded: st05:func_8010B438 |
| `func_801085AC` | st0d | 7 | 428/428 | `st0a:Stg_row_table_alloc`, `st0b:Stg_row_table_alloc`, `st0d:Stg_row_table_alloc`, `st17:Stg_row_table_alloc` | `docs/hard-m7-stageasm44.md`:  st0b Stg_row_table_alloc ; 7 ; 428/428 ; active family: st0d:Stg_row_table_alloc  | Eligible |
| `func_80108690` | st0c | 8 | 84/88 | `st0a:Stg_step_angle_away`, `st0c:Stg_step_angle_away`, `st10:Stg_step_angle_away`, `st11:Stg_step_angle_away` | `docs/hard-m7-famport1.md`:  st0c Stg_step_angle_away ; target-minus-current, signed absolute distance ; 8 ; 84 / 88  | Eligible |
| `func_801086E8` | st0c | 8 | 84/88 | `st0a:Stg_step_angle_toward`, `st0c:Stg_step_angle_toward`, `st10:Stg_step_angle_toward`, `st11:Stg_step_angle_toward` | `docs/hard-m7-famport1.md`:  st0c Stg_step_angle_toward ; target-minus-current, signed absolute distance ; 8 ; 84 / 88  | Eligible |
| `func_801083B4` | st10 | 8 | 84/88 | `st0a:Stg_step_angle_away`, `st0c:Stg_step_angle_away`, `st10:Stg_step_angle_away`, `st11:Stg_step_angle_away` | `docs/hard-m7-famport1.md`:  st10 Stg_step_angle_away ; same ; 8 ; 84 / 88  | Eligible |
| `func_8010840C` | st10 | 8 | 84/88 | `st0a:Stg_step_angle_toward`, `st0c:Stg_step_angle_toward`, `st10:Stg_step_angle_toward`, `st11:Stg_step_angle_toward` | `docs/hard-m7-famport1.md`:  st10 Stg_step_angle_toward ; same ; 8 ; 84 / 88  | Eligible |
| `func_80106FCC` | st11 | 8 | 84/88 | `st0a:Stg_step_angle_away`, `st0c:Stg_step_angle_away`, `st10:Stg_step_angle_away`, `st11:Stg_step_angle_away` | `docs/hard-m7-famport1.md`:  st11 Stg_step_angle_away ; same ; 8 ; 84 / 88  | Eligible |
| `func_80107024` | st11 | 8 | 84/88 | `st0a:Stg_step_angle_toward`, `st0c:Stg_step_angle_toward`, `st10:Stg_step_angle_toward`, `st11:Stg_step_angle_toward` | `docs/hard-m7-famport1.md`:  st11 Stg_step_angle_toward ; same ; 8 ; 84 / 88  | Eligible |
| `func_80106FF4` | st10 | 13 | 200/212 | `st0a:Stg_timed_retreat_step`, `st0c:Stg_timed_retreat_step`, `st10:Stg_timed_retreat_step`, `st11:Stg_timed_retreat_step` | `docs/hard-m7-stageasm44.md`:  st0a Stg_timed_retreat_step ; 13 ; 200/212 ; active family: st0c:Stg_timed_retreat_step, st10:Stg_timed_retreat_step, st11:Stg_timed_retreat_step  | Eligible |
| `func_801076F8` | st11 | 15 | 1032/1032 | `st05:Stg_shot_init`, `st0a:Stg_shot_init`, `st0c:Stg_shot_init`, `st10:func_8010AF9C`, `st11:Stg_shot_init`, `st17:Stg_shot_init` | `docs/hard-m7-stageasm44.md`:  st0a Stg_shot_init ; 14 ; 1032/1032 ; active family: st05:func_80126990, st0c:Stg_shot_init, st10:func_8010AF9C, st11:Stg_shot_init  | Excluded: st05:Stg_shot_init |
| `func_801022CC` | st11 | 16 | 364/364 | `st03:Stg_near_mode2_pick`, `st04:Stg_near_mode2_pick`, `st05:Stg_near_mode2_pick`, `st06:Stg_near_mode2_pick`, `st08:Stg_near_mode2_pick`, `st0a:Stg_near_mode2_pick`, `st0b:Stg_near_mode2_pick`, `st0c:Stg_near_mode2_pick`, `st0d:Stg_near_mode2_pick`, `st0f:Stg_near_mode2_pick`, `st10:Stg_near_mode2_pick`, `st11:Stg_near_mode2_pick`, `st12:Stg_near_mode2_pick`, `st13:Stg_near_mode2_pick`, `st19:Stg_near_mode2_pick`, `st1a:Stg_near_mode2_pick`, `st1b:Stg_near_mode2_pick`, `st1c:Stg_near_mode2_pick` | `docs/hard-m7-stageasm46.md`:  st0f Stg_near_mode2_pick ; 22 ; 22 ; 352 / 364 ; FUNCTIONAL ; excluded: active-lane family: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st0a:Stg_near_mode2_pick, st0b:Stg_near_mode2_pick, st0c:Stg_near_mode2_pick, st0d:Stg_near_mode2_pick, st10:Stg_near_mode2_pick, st11:Stg_near_mode2_pick, st13:Stg_near_mode2_pick  | Excluded: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st13:Stg_near_mode2_pick, st1a:Stg_near_mode2_pick |
| `func_801042D0` | st0d | 22 | 364/372 | `st0b:func_80111E90`, `st0d:func_801042D0` | `docs/hard-m7-stageasm44.md`:  st0b func_80111E90 ; 25 ; 364/372 ; active family: st0d:func_801042D0  | Eligible |
| `func_8010A584` | st10 | 24 | 224/224 | `st06:func_8011C0CC`, `st0b:func_8010F3B8`, `st10:func_8010A584`, `st17:func_801105F8`, `st19:func_80109A38` | `docs/hard-m7-famport1.md`:  st10 func_8010A584 ; PS1-addressed texture bytes and four-packet loop ; 22 ; 224 / 224  | Excluded: st06:func_8011C0CC, st19:func_80109A38 |
| `func_80103010` | st10 | 26 | 348/364 | `st03:Stg_near_mode2_pick`, `st04:Stg_near_mode2_pick`, `st05:Stg_near_mode2_pick`, `st06:Stg_near_mode2_pick`, `st08:Stg_near_mode2_pick`, `st0a:Stg_near_mode2_pick`, `st0b:Stg_near_mode2_pick`, `st0c:Stg_near_mode2_pick`, `st0d:Stg_near_mode2_pick`, `st0f:Stg_near_mode2_pick`, `st10:Stg_near_mode2_pick`, `st11:Stg_near_mode2_pick`, `st12:Stg_near_mode2_pick`, `st13:Stg_near_mode2_pick`, `st19:Stg_near_mode2_pick`, `st1a:Stg_near_mode2_pick`, `st1b:Stg_near_mode2_pick`, `st1c:Stg_near_mode2_pick` | `docs/hard-m7-stageasm46.md`:  st0f Stg_near_mode2_pick ; 22 ; 22 ; 352 / 364 ; FUNCTIONAL ; excluded: active-lane family: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st0a:Stg_near_mode2_pick, st0b:Stg_near_mode2_pick, st0c:Stg_near_mode2_pick, st0d:Stg_near_mode2_pick, st10:Stg_near_mode2_pick, st11:Stg_near_mode2_pick, st13:Stg_near_mode2_pick  | Excluded: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st13:Stg_near_mode2_pick, st1a:Stg_near_mode2_pick |
| `func_80106D00` | st11 | 29 | 244/260 | `st0a:func_8010B444`, `st0c:func_801083C4`, `st10:func_801080E8`, `st11:func_80106D00` | `docs/hard-m7-famport1.md`:  st11 func_80106D00 ; unsigned shifts, direct typed effect call, byte clear ; 29 ; 244 / 260  | Eligible |
| `func_801083C4` | st0c | 30 | 244/260 | `st0a:func_8010B444`, `st0c:func_801083C4`, `st10:func_801080E8`, `st11:func_80106D00` | `docs/hard-m7-famport1.md`:  st0c func_801083C4 ; unsigned shifts, typed effect bridge, byte clear ; 30 ; 244 / 260  | Eligible |
| `func_801080E8` | st10 | 30 | 244/260 | `st0a:func_8010B444`, `st0c:func_801083C4`, `st10:func_801080E8`, `st11:func_80106D00` | `docs/hard-m7-famport1.md`:  st10 func_801080E8 ; same ; 30 ; 244 / 260  | Eligible |
| `func_80107C1C` | st0c | 38 | 368/316 | `st0a:func_8010AC9C`, `st0c:func_80107C1C`, `st10:func_80107940`, `st11:func_80106558` | `docs/hard-m7-stageasm44.md`:  st0a func_8010AC9C ; 38 ; 368/316 ; active family: st0c:func_80107C1C, st10:func_80107940, st11:func_80106558  | Eligible |
| `func_80107940` | st10 | 38 | 368/316 | `st0a:func_8010AC9C`, `st0c:func_80107C1C`, `st10:func_80107940`, `st11:func_80106558` | `docs/hard-m7-stageasm44.md`:  st0a func_8010AC9C ; 38 ; 368/316 ; active family: st0c:func_80107C1C, st10:func_80107940, st11:func_80106558  | Eligible |
| `func_80106558` | st11 | 38 | 368/316 | `st0a:func_8010AC9C`, `st0c:func_80107C1C`, `st10:func_80107940`, `st11:func_80106558` | `docs/hard-m7-stageasm44.md`:  st0a func_8010AC9C ; 38 ; 368/316 ; active family: st0c:func_80107C1C, st10:func_80107940, st11:func_80106558  | Eligible |
| `Stg_intro_step` | st10 | 50 | 440/472 | `st03:Stg_intro_step`, `st08:func_80108D18`, `st10:Stg_intro_step`, `st12:func_80105DA0`, `st13:func_80110E1C`, `st1b:Stg_intro_step` | `docs/hard-m7-stageasm46.md`:  st12 func_80105DA0 ; 50 ; 50 ; 440 / 472 ; FUNCTIONAL ; excluded: active-lane family: st08:func_80108D18, st10:Stg_intro_step, st13:func_80110E1C  | Excluded: st08:func_80108D18, st13:func_80110E1C |
| `func_80101F5C` | st10 | 55 | 408/388 | `st05:func_8010B438`, `st06:func_80108F6C`, `st0a:func_801029CC`, `st0c:func_801028DC`, `st10:func_80101F5C`, `st11:func_80101218` | `docs/hard-m7-stageasm44.md`:  st0a func_801029CC ; 4 ; 388/388 ; active family: st05:func_8010B438, st0c:func_801028DC, st10:func_80101F5C, st11:func_80101218  | Excluded: st05:func_8010B438 |
| `func_80109974` | st0c | 81 | 504/424 | `st03:func_8011137C`, `st05:func_80123878`, `st06:func_8011FC94`, `st08:func_8010B0A0`, `st0c:func_80109974`, `st12:func_80106F28`, `st19:func_8010B64C`, `st1b:func_8010A380` | `docs/hard-m7-famport2.md`:  st0c func_80109974 ; FUNCTIONAL ; 81 ; 504 / 424 ; Correctly typed local vectors replace overlapping record views; code allocation and copy setup differ. The movement helper now accepts its actual StgRec record.  | Excluded: st05:func_80123878, st08:func_8010B0A0 |
| `func_80101E90` | st0c | 92 | 684/644 | `st05:func_8010A9EC`, `st06:Stg_actor_shadow_step`, `st0a:Stg_actor_shadow_step`, `st0c:func_80101E90`, `st10:Stg_actor_shadow_step`, `st11:func_801007CC` | `docs/hard-m7-famport2.md`:  st0c func_80101E90 ; FUNCTIONAL ; 92 ; 684 / 644 ; Typed actor access and byte-safe transform copies change register allocation; original state/collision/effect ordering is retained.  | Excluded: st05:func_8010A9EC |
| `Stg_actor_shadow_step` | st10 | 92 | 684/644 | `st05:func_8010A9EC`, `st06:Stg_actor_shadow_step`, `st0a:Stg_actor_shadow_step`, `st0c:func_80101E90`, `st10:Stg_actor_shadow_step`, `st11:func_801007CC` | `docs/hard-m7-famport2.md`:  st10 Stg_actor_shadow_step ; FUNCTIONAL ; 92 ; 684 / 644 ; Same actor family, with this overlay's state table and damage helper.  | Excluded: st05:func_8010A9EC |
| `func_801007CC` | st11 | 92 | 684/644 | `st05:func_8010A9EC`, `st06:Stg_actor_shadow_step`, `st0a:Stg_actor_shadow_step`, `st0c:func_80101E90`, `st10:Stg_actor_shadow_step`, `st11:func_801007CC` | `docs/hard-m7-famport2.md`:  st11 func_801007CC ; FUNCTIONAL ; 92 ; 684 / 644 ; Same actor family, with this overlay's state table and damage helper.  | Excluded: st05:func_8010A9EC |
| `func_801084C8` | st0c | 116 | 544/456 | `st0a:func_8010B548`, `st0c:func_801084C8`, `st10:func_801081EC`, `st11:func_80106E04` | `docs/hard-m7-stageasm44.md`:  st0a func_8010B548 ; 116 ; 544/456 ; active family: st0c:func_801084C8, st10:func_801081EC, st11:func_80106E04  | Eligible |
| `func_801081EC` | st10 | 116 | 544/456 | `st0a:func_8010B548`, `st0c:func_801084C8`, `st10:func_801081EC`, `st11:func_80106E04` | `docs/hard-m7-stageasm44.md`:  st0a func_8010B548 ; 116 ; 544/456 ; active family: st0c:func_801084C8, st10:func_801081EC, st11:func_80106E04  | Eligible |
| `func_80106E04` | st11 | 116 | 544/456 | `st0a:func_8010B548`, `st0c:func_801084C8`, `st10:func_801081EC`, `st11:func_80106E04` | `docs/hard-m7-stageasm44.md`:  st0a func_8010B548 ; 116 ; 544/456 ; active family: st0c:func_801084C8, st10:func_801081EC, st11:func_80106E04  | Eligible |
| `func_8010B6E8` | st0d | 118 | 484/660 | `st0b:func_80115BCC`, `st0d:func_8010B6E8` | `docs/hard-m7-famport1.md`:  st0d func_8010B6E8 ; defined packet halfword and byte-safe record words ; 118 ; 484 / 660  | Eligible |
| `func_801090A8` | st11 | 124 | 740/920 | `st09:func_801174E0`, `st0e:func_8010E424`, `st11:func_801090A8`, `st14:func_80112868` | `docs/hard-m7-famport2.md`:  st11 func_801090A8 ; FUNCTIONAL ; 124 ; 740 / 920 ; Typed scroll rows, double-buffer selection and GPU packet macros replace the assembly's scalar address/packet operations.  | Excluded: st09:func_801174E0 |
| `func_80108028` | st0c | 143 | 832/716 | `st0a:func_8010B0A8`, `st0c:func_80108028`, `st10:func_80107D4C`, `st11:func_80106964` | `docs/hard-m7-stageasm44.md`:  st0a func_8010B0A8 ; 143 ; 832/716 ; active family: st0c:func_80108028, st10:func_80107D4C, st11:func_80106964  | Eligible |
| `func_80107D4C` | st10 | 143 | 832/716 | `st0a:func_8010B0A8`, `st0c:func_80108028`, `st10:func_80107D4C`, `st11:func_80106964` | `docs/hard-m7-stageasm44.md`:  st0a func_8010B0A8 ; 143 ; 832/716 ; active family: st0c:func_80108028, st10:func_80107D4C, st11:func_80106964  | Eligible |
| `func_80106964` | st11 | 143 | 832/716 | `st0a:func_8010B0A8`, `st0c:func_80108028`, `st10:func_80107D4C`, `st11:func_80106964` | `docs/hard-m7-stageasm44.md`:  st0a func_8010B0A8 ; 143 ; 832/716 ; active family: st0c:func_80108028, st10:func_80107D4C, st11:func_80106964  | Eligible |
| `func_8010B29C` | st0d | 145 | 408/620 | `st0b:func_80115780`, `st0d:func_8010B29C` | `docs/hard-m7-famport1.md`:  st0d func_8010B29C ; defined packet halfword, byte-safe record words, PS1-addressed table ; 145 ; 408 / 620  | Eligible |
| `func_80108040` | st0d | 220 | 988/1064 | No exact family in survey | `docs/hard-m7-famport2.md`:  st0d func_80108040 ; FUNCTIONAL ; 220 ; 988 / 1064 ; Camera-scene state machine uses copied vectors and argument words; original call order, signed halfword decisions and request publication are retained.  | Eligible |
| `func_8010695C` | st0c | 239 | 1172/1328 | `st0a:func_801099DC`, `st0c:func_8010695C`, `st10:func_80106680`, `st11:func_80105298` | `docs/hard-m7-stageasm44.md`:  st0a func_801099DC ; 239 ; 1172/1328 ; active family: st0c:func_8010695C, st10:func_80106680, st11:func_80105298  | Eligible |
| `func_80106680` | st10 | 239 | 1172/1328 | `st0a:func_801099DC`, `st0c:func_8010695C`, `st10:func_80106680`, `st11:func_80105298` | `docs/hard-m7-stageasm44.md`:  st0a func_801099DC ; 239 ; 1172/1328 ; active family: st0c:func_8010695C, st10:func_80106680, st11:func_80105298  | Eligible |
| `func_80105298` | st11 | 239 | 1172/1328 | `st0a:func_801099DC`, `st0c:func_8010695C`, `st10:func_80106680`, `st11:func_80105298` | `docs/hard-m7-stageasm44.md`:  st0a func_801099DC ; 239 ; 1172/1328 ; active family: st0c:func_8010695C, st10:func_80106680, st11:func_80105298  | Eligible |
| `func_80106FAC` | st0c | 255 | 1248/804 | `st0a:func_8010A02C`, `st0c:func_80106FAC`, `st10:func_80106CD0`, `st11:func_801058E8` | `docs/hard-m7-stageasm44.md`:  st0a func_8010A02C ; 255 ; 1248/804 ; active family: st0c:func_80106FAC, st10:func_80106CD0, st11:func_801058E8  | Eligible |
| `func_80106CD0` | st10 | 255 | 1248/804 | `st0a:func_8010A02C`, `st0c:func_80106FAC`, `st10:func_80106CD0`, `st11:func_801058E8` | `docs/hard-m7-stageasm44.md`:  st0a func_8010A02C ; 255 ; 1248/804 ; active family: st0c:func_80106FAC, st10:func_80106CD0, st11:func_801058E8  | Eligible |
| `func_801058E8` | st11 | 255 | 1248/804 | `st0a:func_8010A02C`, `st0c:func_80106FAC`, `st10:func_80106CD0`, `st11:func_801058E8` | `docs/hard-m7-stageasm44.md`:  st0a func_8010A02C ; 255 ; 1248/804 ; active family: st0c:func_80106FAC, st10:func_80106CD0, st11:func_801058E8  | Eligible |

## Retry figures

All 34 eligible bodies were reached through the 15 family probes below; 14 foreign-lane bodies were left unchanged. Nine bodies are now MATCHING, eight further FUNCTIONAL bodies improved, and 39 FUNCTIONAL bodies remain (25 eligible). No pool family was left unreached. Compiler settings and real callee signatures are unchanged.

| Original function | Overlay | Start lines | End lines | Final form / name | Start B -> final B / expected B | Retry |
|---|---|---:|---:|---|---|---|
| `Stg_entry_setup` | st0c | 0 | 0 | FUNCTIONAL | 464 -> 464 / 464 | Entry |
| `func_80109324` | st0d | 0 | 0 | FUNCTIONAL | 164 -> 164 / 164 | Spark |
| `func_801072D0` | st0c | 2 | 0 | MATCHING: `Stg_timed_retreat_step` | 212 -> 212 / 212 | Retreat |
| `func_80105C0C` | st11 | 2 | 0 | MATCHING: `Stg_timed_retreat_step` | 212 -> 212 / 212 | Retreat |
| `func_801085AC` | st0d | 7 | 7 | FUNCTIONAL | 428 -> 428 / 428 | Rows |
| `func_80108690` | st0c | 8 | 0 | MATCHING: `Stg_step_angle_away` | 84 -> 88 / 88 | Angles |
| `func_801086E8` | st0c | 8 | 0 | MATCHING: `Stg_step_angle_toward` | 84 -> 88 / 88 | Angles |
| `func_801083B4` | st10 | 8 | 0 | MATCHING: `Stg_step_angle_away` | 84 -> 88 / 88 | Angles |
| `func_8010840C` | st10 | 8 | 0 | MATCHING: `Stg_step_angle_toward` | 84 -> 88 / 88 | Angles |
| `func_80106FCC` | st11 | 8 | 0 | MATCHING: `Stg_step_angle_away` | 84 -> 88 / 88 | Angles |
| `func_80107024` | st11 | 8 | 0 | MATCHING: `Stg_step_angle_toward` | 84 -> 88 / 88 | Angles |
| `func_80106FF4` | st10 | 13 | 0 | MATCHING: `Stg_timed_retreat_step` | 200 -> 212 / 212 | Retreat |
| `func_801042D0` | st0d | 22 | 22 | FUNCTIONAL | 364 -> 364 / 372 | Aim |
| `func_80106D00` | st11 | 29 | 29 | FUNCTIONAL | 244 -> 244 / 260 | Effects |
| `func_801083C4` | st0c | 30 | 30 | FUNCTIONAL | 244 -> 244 / 260 | Effects |
| `func_801080E8` | st10 | 30 | 30 | FUNCTIONAL | 244 -> 244 / 260 | Effects |
| `func_80107C1C` | st0c | 38 | 38 | FUNCTIONAL | 368 -> 368 / 316 | Actor init |
| `func_80107940` | st10 | 38 | 38 | FUNCTIONAL | 368 -> 368 / 316 | Actor init |
| `func_80106558` | st11 | 38 | 38 | FUNCTIONAL | 368 -> 368 / 316 | Actor init |
| `func_801084C8` | st0c | 116 | 109 | FUNCTIONAL | 544 -> 512 / 456 | Pitch |
| `func_801081EC` | st10 | 116 | 109 | FUNCTIONAL | 544 -> 512 / 456 | Pitch |
| `func_80106E04` | st11 | 116 | 109 | FUNCTIONAL | 544 -> 512 / 456 | Pitch |
| `func_8010B6E8` | st0d | 118 | 90 | FUNCTIONAL | 484 -> 492 / 660 | Vector packet |
| `func_80108028` | st0c | 143 | 144 | FUNCTIONAL | 832 -> 832 / 716 | Shooter |
| `func_80107D4C` | st10 | 143 | 144 | FUNCTIONAL | 832 -> 832 / 716 | Shooter |
| `func_80106964` | st11 | 143 | 144 | FUNCTIONAL | 832 -> 832 / 716 | Shooter |
| `func_8010B29C` | st0d | 145 | 145 | FUNCTIONAL | 408 -> 408 / 620 | Scalar packet |
| `func_80108040` | st0d | 220 | 200 | FUNCTIONAL | 988 -> 1000 / 1064 | Camera |
| `func_8010695C` | st0c | 239 | 182 | FUNCTIONAL | 1172 -> 1216 / 1328 | Turn timers |
| `func_80106680` | st10 | 239 | 182 | FUNCTIONAL | 1172 -> 1216 / 1328 | Turn timers |
| `func_80105298` | st11 | 239 | 182 | FUNCTIONAL | 1172 -> 1216 / 1328 | Turn timers |
| `func_80106FAC` | st0c | 255 | 255 | FUNCTIONAL | 1248 -> 1248 / 804 | Attack |
| `func_80106CD0` | st10 | 255 | 255 | FUNCTIONAL | 1248 -> 1248 / 804 | Attack |
| `func_801058E8` | st11 | 255 | 255 | FUNCTIONAL | 1248 -> 1248 / 804 | Attack |

## Fresh probes and rejected forms

- **Entry:** New independent fixture first. Separate loaded-word local: 27 lines, 460/464 B; typed 8 B entry rectangle: 36 lines, 460/464 B. Both worse. j450 best score 50 uses an unused local and an early single-use pointer across a call; rejected. Original rect_off scheduling device remains FUNCTIONAL even at zero diff.
- **Spark:** Real POLY_FT4 XY-then-UV field groups: 16 lines, 164/164 B, worse. Prior farm search already recorded in devsweep2; not repeated. Existing early field-load scheduling device stays FUNCTIONAL.
- **Retreat:** Use the real StgSub2E8 countdown, sound timer and axis fields with offset/size assertions. Narrow signed timer and the documented signed-halfword expression preserve assembly arithmetic. Promoted and separately named Stg_timed_retreat_step; independent three-overlay family model retained.
- **Rows:** A real 16 B entry and 0x314 B row object (record begins at 0x88, within 0x3c0) tie seven lines. j451 reaches zero by unexplained header store order 0,4,2,3 and moving the counter increment before those stores; rejected scheduling device. Original body retained.
- **Angles:** Explicit unsigned magnitude from the signed halfword delta gives device-free absolute distance, including -32768. Six promotions, followed by separate naming as Stg_step_angle_away / Stg_step_angle_toward. Both independent angle models retained; no repeat of prior permuters.
- **Aim:** Unsigned shifts in place of multiplication tie 22 lines, 364/372 B; not retained. Actual three-argument Stg_rowtab_create prototype preserved; assembly stores its two stack arguments without inventing an a3 argument.
- **Effects:** memset of the actual eight-byte record range gives 33 lines, 236/260 B; named byte fields give 28 lines, 252/260 B but worse score. Neither uniformly improves the diff; both discarded.
- **Actor init:** memset of the complete existing 0x310..0x327 and 0x32c..0x337 field ranges gives 35 lines, 336/316 B but a worse score (3745 versus 3595); discarded.
- **Pitch:** Copy the first four bytes of the complete eight-byte subrecord into/from a u32 with memcpy, replacing three field packs. No aliasing or alignment assumption; signed target/current remain s16. 116 to 109 lines; 544 to 512 B against 456 B. Widening target/current gives mixed metrics and was discarded.
- **Vector packet:** Build actual x/y/z fields in a complete SDK SVECTOR. A separate vector packet helper copies x/y bytes and reads vz; pad is never read. 118 to 90 lines; 484 to 492 B against 660 B. Scalar sister helper/caller kept unchanged.
- **Shooter:** Fresh logical local scopes for origin/player and probe/transformed vectors tie 143 lines, 832/716 B; not retained. Final diff reports 144 because preceding bodies moved. Independently compiled merged/final bodies have identical normalized machine instructions, identical relocation offsets/types/symbols and identical 832 B sizes in all three overlays; no worse body was retained.
- **Scalar packet:** Sharing the new vector path yields 134 lines, 388/620 B: farther from expected size. Isolated the improvement to B6E8 and retained this scalar body unchanged.
- **Camera:** Test the first signed turn result before the second call in each branch, retaining exactly two calls and position reloads. Preserve unsigned negate/shift in the negative branch versus arithmetic shift in the positive branch. 220 to 200 lines; 988 to 1000 B against 1064 B.
- **Turn timers:** Use the existing complete StgSub2E8 subrecord for the real f44/countdown/f4A fields and signed sound_timer/side_sound_timer at offsets 0x48/0x49. Assertions record layout; the pointer serves many fields and calls. 239 to 182 lines; 1172 to 1216 B against 1328 B.
- **Attack:** Fresh semantic scopes for shot/fx/position and branch-local probe/transformed/hit values give 255 lines, 1248/804 B, worse score (16676 versus 16335); discarded. No fake frame or overlapping record view retried.

## Fixtures and farm searches

The new Stg_entry_setup fixture models the assembly independently with synthetic 2 MiB RAM, scratch state and a call log: all 256 signed scene bytes, five valid rows and both flag paths (2,560 cases, 7,680 checks). Hooked calls mutate table data to prove reload behavior. Changing the production scene threshold from <7 to <8 kills 20 checks; restoring it passes. The wrapper is fixture-gated and keeps the actual void(void) signature. Five RAM alias literals were subsequently expressed through PS1_KSEG0_BASE for PC lint.

Existing focused models pass for retreat (2,414 checks), both angle directions (24,009 each), pitch (6,913), vector packet (715), scalar packet (716), turn timers (21,145), and camera (101,073). Family fixtures exercise every owned copy plus their existing st0a copy where registered. The prior famport1 angle threshold mutant failed 147 checks, as recorded in that round's hard note. Final authoritative whole-tree normal/sanitizer results belong in the task report.

Protected permuters use the actual prototypes outside the mutated region and disable function/external type mutation. j448/j449 failed during setup, before searching; corrected j450 searched entry for the full 30m (318,117 iterations, best score 50, rc124 time-budget completion). j451 searched the row writer and stopped at zero (4,102 iterations, rc0). Both best forms were rejected as described above. Jobs' out.log and their saved build/us/permute/famport3-{entry,row}-result candidates preserve the evidence. No permuter result was adopted.

## Remaining eligible ranking

Every row below was reached; this is the next round's ranking, not an untried list. Zero diff entries remain blocked by their recorded devices. The 14 excluded rows are in the baseline inventory; the excluded st11 Stg_shot_init now measures 14 rather than 15 lines after neighboring functions moved, still 1032/1032 B, with no source-body edit.

| Lines off | Overlay | Function | Built/expected B | Family retry |
|---:|---|---|---:|---|
| 0 | st0c | `Stg_entry_setup` | 464/464 | Entry |
| 0 | st0d | `func_80109324` | 164/164 | Spark |
| 7 | st0d | `func_801085AC` | 428/428 | Rows |
| 22 | st0d | `func_801042D0` | 364/372 | Aim |
| 29 | st11 | `func_80106D00` | 244/260 | Effects |
| 30 | st0c | `func_801083C4` | 244/260 | Effects |
| 30 | st10 | `func_801080E8` | 244/260 | Effects |
| 38 | st0c | `func_80107C1C` | 368/316 | Actor init |
| 38 | st10 | `func_80107940` | 368/316 | Actor init |
| 38 | st11 | `func_80106558` | 368/316 | Actor init |
| 90 | st0d | `func_8010B6E8` | 492/660 | Vector packet |
| 109 | st0c | `func_801084C8` | 512/456 | Pitch |
| 109 | st10 | `func_801081EC` | 512/456 | Pitch |
| 109 | st11 | `func_80106E04` | 512/456 | Pitch |
| 144 | st0c | `func_80108028` | 832/716 | Shooter |
| 144 | st10 | `func_80107D4C` | 832/716 | Shooter |
| 144 | st11 | `func_80106964` | 832/716 | Shooter |
| 145 | st0d | `func_8010B29C` | 408/620 | Scalar packet |
| 182 | st0c | `func_8010695C` | 1216/1328 | Turn timers |
| 182 | st10 | `func_80106680` | 1216/1328 | Turn timers |
| 182 | st11 | `func_80105298` | 1216/1328 | Turn timers |
| 200 | st0d | `func_80108040` | 1000/1064 | Camera |
| 255 | st0c | `func_80106FAC` | 1248/804 | Attack |
| 255 | st10 | `func_80106CD0` | 1248/804 | Attack |
| 255 | st11 | `func_801058E8` | 1248/804 | Attack |
