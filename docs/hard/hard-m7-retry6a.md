# hard.md continued: m7-retry6a

## m7-retry6a r1 (lane6, 2026-11-03): FUNCTIONAL retries in st0d `near_actors_and_awards.c` and st13

Pool: the FUNCTIONALs of st0d `near_actors_and_awards.c`, then st13 `func_80110E1C` (`walker.c`) and
`func_8011465C` (`tile_scripts_boss_trio.c`). Figures are `tools/diff.py --nonmatching` (lines, size, score) on a fresh ELF.
One function was made MATCHING: st0d `func_80109324` (plain store order, the 11-01 ruling). The rest:

| Function | File | Figures | Why it stays | Next |
|---|---|---|---|---|
| `func_801060A4` | st0d/near_actors_and_awards | byte-identical C, D7 | reads f35E/f364 through the saved `s0` pointer while the record pointer sits in `s2`; no ruling covers a second pointer to the same record kept across a call; a 14-copy family with 12 earlier hard logs | a ruling on the D7 form |
| `func_8010B6E8` | st0d/near_actors_and_awards | 82 lines, 644 vs 660 B, score 5052 | the original reads the unset pad half of a stack VECTOR (`docs/hard/hard-m7-families11.md`): the unset-local form is UB, so FUNCTIONAL; twin st0b `func_80115BCC` | none |
| `func_8010B29C` | st0d/near_actors_and_awards | 128 lines, 560 vs 620 B, score 11020 | far off after many earlier tries (helper `Stg_packet_table_value`); twin st0b `func_80115780`; not retried past a look | a bigger task |
| `func_80108040` | st0d/near_actors_and_awards | 200 lines, 1000 vs 1064 B, score 12790 | far off (helper `St0d_scene_arg`); its st08 copy was MATCHING with a device and demoted at r2 | a bigger task |
| `func_80110E1C` | st13/walker | 50 lines, 440 vs 472 B, score 1073 | the 472 B family (st08 `func_80108D18`, st03, st10, st12, st1b): st08's demoted C, ported, is byte-identical here too. Measured: the early `mode` read is not needed (still MATCH without it); `u8 next` (the f09 + 1 carried across the `f00 &= 0xFD` store) is needed: without it 4 lines, with the two stores swapped 6 lines; the zero `s16 turn` added to f56 and tested before the wait is needed: without it 50 lines, as `const` 50 lines (folded) | user ruling on `turn` (a zero kept in a saved register, added and tested, no loop) and on the case-20 carry; if both are allowed the family may follow |
| `func_8011465C` | st13/tile_scripts_boss_trio | MATCHING on this tip | master demoted it to FUNCTIONAL in stagerule1; this branch predates that, so it was not edited here (an edit would conflict at merge) | none here |
