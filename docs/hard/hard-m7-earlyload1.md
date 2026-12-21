# m7-earlyload1: early loads before an opaque call (r1)

Base `9feac1a51`. Two parts: st1a `func_80103CB8` in a defined form (pool item 1), then a sweep for misses whose only device
is a plain memory load the asm makes before a `jal` and holds in a saved register (the 2026-11-03 ruling). Only free files
(`git diff --name-only master...<branch> -- src` for decomp, lane3, lane4, lane6, farmhits) were candidates.

## Pool item 1

st1a `func_80103CB8`: FUNCTIONAL (`52b595948`). The only matching form is a whole-point struct copy, which is undefined on
partial overlap; the committed form copies through a local `StgPos` (30 lines, score 948) with the overlap fixtures kept.
`docs/hard/hard-m7-retry9a.md` corrected (`0ff0b447c`).

## Sweep

No function in a free file has an early value load across a call as its only device. Every candidate holds an address
(D7 / F354, still a device), reads ahead of stores with no call between (not covered by the 11-03 ruling), or keeps another
device.

| overlay | function | file | result | reason |
|---|---|---|---|---|
| st09 | `func_8010F8E8` | `ground_objects.c` | unchanged | store order, assignment inside a short-circuit, word clear, `rec + 0x348` address held (D7) |
| st1a | `func_8010FB10` | `ground_actors.c` | unchanged | same family as st09 `func_8010F8E8` |
| sup | `func_801D9388` | `support/support_screen.c` | unchanged | `selection` read ahead of the `D_801DC212` stores, no call between |
| st02 | `func_8010469C` | `flight_motion.c` | unchanged | pointer and prim tag read ahead of the clut / tpage stores, no call between |
| st04 | `func_801061D8` | | unchanged | frame pad, and a step read ahead of stores with no call |
| st02 | `func_80100F88` | `text.c` | unchanged | word-clear schedule |
| st1a | `func_80125628` | | unchanged | matrix copy schedule |
| st05 | `func_80115430`, `func_801157E4` | | unchanged | heading read before `func_80031BEC` is in the asm order already; 44 / 46 lines still differ for other reasons |
| st0b | `func_8010295C` | `scene_and_near_actors.c` | unchanged | `sub_rec = rec->f4E0` is an array address (D7 / F354), plus a word view past `f158` |
| st09, st1a | `Stg_ground_obj_init` | | already MATCHING | |
| main | `Cd_enqueue_4_id` | `cd_loader.c` | unchanged | raw-word view of the request node; no call in the function |
| main | `func_80019DE0` | `cd_loader.c` | unchanged | parked constants 0x7F / 0xF (mainthird1) |
| main | `Moji_cmd_DD_list_choice` | | already MATCHING (swfix21) | |

Busy files, not tried: st08 `Stg_react_with_periodic_effect` (`awards_and_trials.c`), st0b `func_8010B6D8` / `func_8010D118`
(`effects_and_shots.c`), st10 `func_80108AC8` (`npcs_and_shooters.c`), st13 `Stg_ground_obj_init` (`objects_and_actors.c`), st1a
`func_8011BA74`, st0a `func_801091F0`. The farmhits23 D7 pointer rows stay devices (address arithmetic).

## Question

Several near-misses (sup `func_801D9388`, st02 `func_8010469C`, st04 `func_801061D8`) need a plain field or global read
placed ahead of independent stores, with no call between. The 11-03 ruling covers a load before an opaque call only. Is a
read ahead of stores it does not depend on also an allowed form, or does it stay D10 ("statement order nothing in the logic
explains")?
