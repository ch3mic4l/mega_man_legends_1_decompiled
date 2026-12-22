# hard.md continued: m7-retry12a

## m7-retry12a r1 (lane6, 2026-11-03): FUNCTIONAL retries in main `world_draw.c` / `cd_loader.c`, st13 and st0c

Pool: the FUNCTIONALs of main `world_draw.c` and `cd_loader.c`, of the st13 files and of the st0c files (no
st0e file), closest first, free files only. Figures are `tools/diff.py --nonmatching` (lines, size, score) on a fresh
ELF. One function was made MATCHING: st13 `func_80106E8C` (plain store order, the 11-01 ruling). The rest:

| Function | File | Figures | Why it stays | Next |
|---|---|---|---|---|
| `Stg_entry_setup` | st0c/subgate_scene_and_near_actors | 27 lines, 460 vs 464 B (`pl` inlined) | sweep67: the player pointer must be taken after the +0x48 store and before the +0x4C store; that mid-function one-use pointer, together with the `rect_off` reuse (11-02), sits next to the refused F354 early pointer (11-03) | report question: is the mid-function `pl` allowed? |
| `Stg_actor_variant_init` | st13/objects_and_actors | inlined `block`: 23 lines, 392 vs 408 B, score 1189 | the original keeps `actor + 0x348` in `s1` across `func_80036478` / `func_800322A8` / `func_8010CAD4` and stores `+8` through it after the last call: D7, refused (10-26 d7conv1: raw `u8 *` to one field) | none; family st09/st0e/st14/st1d all FUNCTIONAL |
| `func_8010C0DC` | st13/objects_and_actors | 21 lines, 344 vs 352 B (devsweep2, repromote2) | D7 pointer local across a call; 10-26 d7conv1 kept it | none |
| `func_80109BEC` | st13/objects_and_actors | matches only with the pointer local | D7 (devsweep2:277); the 364 B family members that are MATCHING (st06, st0c, st1a, st1b) do not hold that pointer | none |
| `func_8010103C`, `func_80103C20` | st13/stage_entry_and_ruins_foes | byte-identical only with the pointer local | D7, refused | none |
| `func_8010F4A0`, `Stg_obj_init_child`, `func_80107640` | st13/objects_and_actors | byte-identical only with the pointer local (timer pointer for `func_80107640`) | D7, refused | none |
| `func_801028DC` | st0c/subgate_scene_and_near_actors | byte-identical only with the pointer local | D7, refused | none |
| `func_80102C7C` | st13/stage_entry_and_ruins_foes | byte-identical only with a self-store | D2; no ruling covers it | none |
| `func_8011043C` | st13/objects_and_actors | byte-identical only with several devices | an `ext` pointer kept across calls (D7), an assignment inside the short-circuit, a word-wide clear | none |
| `func_8010F310` | st13/objects_and_actors | plain form 14 lines off (repromote2) | not reached in the time box | permuter on the plain form |
| `func_80102280` | st13/stage_entry_and_ruins_foes | historical (`hard-m7-stageasm49.md:182`): retained form 15 lines, 628 / 628 B; fresh forms without the frame pad and the early yaw address 77 lines (652 B, score 1819) and 69 lines (628 B, score 874) | not retried here. Still refused under the current rulings: the unused `frame_pad[6]` local (D5, one-function frame gap, no sibling named) and the `player_yaw` address held in `s0` across the `rsin` / `rcos` calls (D7; 11-03 "loads only"). The x/y/z halfword-copy order that `hard-m7-devsweep2.md:186` refused (r2) now reads as the 11-02 field-read reorder (each copy writes +0x90/+0x92/+0x94, none read by another) | retried separately in m7-soltest1 |
| `func_8001782C` | main/cd_loader | historical (`hard-m7-mainretry3.md:250`): 8 -> 7 lines, 52 / 52 B (reversed end comparison); the complement spelling also gives 7 lines but 44 B, score 625 | not retried here. The retained form holds no refused device: the gap is register allocation only (same instructions, other registers). The closest permuter output (score 55, `hard-m7-mainretry3.md:299`) was refused as a redundant algebraic scheduling form | none |
| `Cd_enqueue_4_id` | main/cd_loader | field forms 37-38 lines | only the fake raw-word view matches (mainsecond4, mainrule1) | none |
