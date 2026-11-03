# hard.md continued: m7-retry12a

## m7-retry12a r1 (lane6, 2026-11-03): FUNCTIONAL retries in main `game_800203A8.c` / `game_80017618.c`, st13 and st0c

Pool: the FUNCTIONALs of main `game_800203A8.c` and `game_80017618.c`, of the st13 files and of the st0c files (no
st0e file), closest first, free files only. Figures are `tools/diff.py --nonmatching` (lines, size, score) on a fresh
ELF. One function was made MATCHING: st13 `func_80106E8C` (plain store order, the 11-01 ruling). The rest:

| Function | File | Figures | Why it stays | Next |
|---|---|---|---|---|
| `Stg_entry_setup` | st0c/text | 27 lines, 460 vs 464 B (`pl` inlined) | sweep67: the player pointer must be taken after the +0x48 store and before the +0x4C store; that mid-function one-use pointer, together with the `rect_off` reuse (11-02), sits next to the refused F354 early pointer (11-03) | report question: is the mid-function `pl` allowed? |
| `Stg_actor_variant_init` | st13/text_80104F90 | inlined `block`: 23 lines, 392 vs 408 B, score 1189 | the original keeps `actor + 0x348` in `s1` across `func_80036478` / `func_800322A8` / `func_8010CAD4` and stores `+8` through it after the last call: D7, refused (10-26 d7conv1: raw `u8 *` to one field) | none; family st09/st0e/st14/st1d all FUNCTIONAL |
| `func_8010C0DC` | st13/text_80104F90 | 21 lines, 344 vs 352 B (devsweep2, repromote2) | D7 pointer local across a call; 10-26 d7conv1 kept it | none |
| `func_80109BEC` | st13/text_80104F90 | matches only with the pointer local | D7 (devsweep2:277); the 364 B family members that are MATCHING (st06, st0c, st1a, st1b) do not hold that pointer | none |
| `func_8010103C`, `func_80103C20` | st13/text | byte-identical only with the pointer local | D7, refused | none |
| `func_8010F4A0`, `Stg_obj_init_child`, `func_80107640` | st13/text_80104F90 | byte-identical only with the pointer local (timer pointer for `func_80107640`) | D7, refused | none |
| `func_801028DC` | st0c/text | byte-identical only with the pointer local | D7, refused | none |
| `func_80102C7C` | st13/text | byte-identical only with a self-store | D2; no ruling covers it | none |
| `func_8011043C` | st13/text_80104F90 | byte-identical only with several devices | an `ext` pointer kept across calls (D7), an assignment inside the short-circuit, a word-wide clear | none |
| `func_8010F310` | st13/text_80104F90 | plain form 14 lines off (repromote2) | not reached in the time box | permuter on the plain form |
| `func_80102280` | st13/text | | exhaustive earlier search logged | none |
| `func_8001782C` | main/game_80017618 | | 13 logged tries, a register-allocation dead end; not retried | none |
| `Cd_enqueue_4_id` | main/game_80017618 | field forms 37-38 lines | only the fake raw-word view matches (mainsecond4, mainrule1) | none |
