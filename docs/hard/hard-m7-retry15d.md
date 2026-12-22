# m7-retry15d: functions that stay FUNCTIONAL

Lane 6 (mml-coder6), base `6a3cf461c` (master `0cd0f24bf` merged). Each figure comes from `tools/diff.py FUNC --unit UNIT --nonmatching` on the lane's tree, measured on 2026-11-05.
The only forms tried were those the 2026-11-01..04 rulings allow. Nine of the eleven pool functions are not original FUNCTIONALs: the m7-cast15c sweeps (`docs/hard/hard-m7-cast15c.md`)
demoted them for devicelint D14. Their NON_MATCHING body still matches (or nearly matches) only through the refused cast word store at +0x15C.

| Function | Unit | Lines with the kept C | What was tried here | Why it stays |
|---|---|---|---|---|
| `func_801035F4` (family 282, 496 B) | st09/stage_entry_and_linked_chaser | MATCH (device) | asm read | The original writes f15C and f15E with one `sw` at +0x15C (0x200, then `sh` 0x4210 at +0x15E). Only a cast word store (refused 2026-11-04) or a u32/u16 union at +0x15C (refused 2026-11-04) gives that `sw`. |
| `func_80105FC4` (family 282) | st14/stage_objects | 6 (device) | asm read | Same `sw` at +0x15C. |
| `func_801074DC` (family 282) | st1a/finale_scene | 5 (device) | asm read | Same `sw` at +0x15C. |
| `func_80105724` (family 282) | st1d/linked_obj | MATCH (device) | asm read | Same `sw` at +0x15C. |
| `func_80102410` (family 282) | st00/scene_cues | not measured | none: st00 is a recon-lane3-r2 file | Listed only. Same family asm, so the same `sw` at +0x15C. |
| `func_80107C24` | st04/gate_tour_actors | MATCH (device) | asm read | `sw` at +0x15C, refused cast word store. |
| `func_80106048` | st04/area_spawns_and_near_actors | 2 (device) | asm read | `sw` at +0x15C, refused cast word store. |
| `func_8010211C` | st16/flight_actors_fx | MATCH (device) | asm read | `sw` at +0x15C, refused cast word store (demoted in cast15c r1, a03f7028f). |
| `func_80106A54` | st1b/facing_dialogue | MATCH (device); 8 lines, 96 / 92 B with `f15C = 0x200; f15E = 0x4210;` | the honest two-halfword form | cc1 emits two `sh` where the original has one `sw`. Two honest halfword stores can't give the word store. |
| `func_8010E574` | st0b/effects_and_shots | MATCH (device) | asm read | `sw` at +0x15C, refused cast word store. |
| `func_80115780` with helper `Stg115780_fill` | st0b/effects_and_shots | 145 (408 / 620 B) | none new | The original copies the never-written pad halfword at sp+0x16 into packet word 4. That is an unset-local read (UB), a FUNCTIONAL form under the 10-23/24 ruling. retry7d and stagefam3 already logged it. |
| `func_8012C6A0` | st05/timed_trial | MATCH (D8 device) | the honest `D_800C1B94[(s8)obj->f0F * 3].zero` (`include/rec16.h`) | **MATCHES**, but `D_800C1B94` has 15 elements, and `index * 3` is past the end for f0F >= 5 and f0F < 0 (the signed byte the asm accepts). The sibling `func_8012B948` was kept FUNCTIONAL for the same reason (UBSan, functest indices -128..127). No ruling covers this, so it is a question in the report, not a promotion. |

No farm permuter run was spent: none of these is a near miss under an allowed form. The +0x15C nine need an instruction that only a refused form gives. `func_8012C6A0` already matches and waits on a ruling.
