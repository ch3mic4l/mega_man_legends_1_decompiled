# m7-families18: families with no MATCHING copy that did not match in the time box

Task m7-families18 r1 (2026-10-26), branch `lane3`, range base `d29f42e24`.

| family | copies | what was tried | where it stops |
|---|---|---|---|
| 128 B: `st09:Stg_actor_hit_hop_launch`, `st14:Stg_actor_hit_hop_launch`, `st1a:Stg_actor_hit_hop_launch` | 3 (all ASM) | m2c output; `state += 1`, `state++`, `++state`, `state = state + 1`, `(u8)` cast; `f4E` stored through a cast pointer | Build is 124 B against 128 B. Branches and the `f46` stores match; cc1 hoists the `lbu state` above the `li 0x20; sh f4E` pair (`li` takes `v1`), the target keeps `li v0; sh; lbu; nop; addiu; sb`. No form kept the load after the store |
| 116 B: `st06:St06_table_cue_actor_update`, `st17:St17_timed_paired_script_actor_update` | 2 (FUNCTIONAL) | the sub-record address (`f4E0` / `(u8 *)h + 0x4E0`) formed at its use, in the final `func_80107AEC` call, in both copies | The device: the address is taken early and held in a saved register across the dispatcher and the optional `func_80032488` call. Device-free form builds 108 B against 116 B in both copies |
| 536 B: `st06:func_80119EFC`, `st08:func_8010F024` | 2 (FUNCTIONAL) | the Game_work address `gw` formed at the byte read after the stage switch instead of in the prologue | The device: `gw` is formed in the prologue only for that later read. Device-free form builds 532 B against 536 B (25 differing lines) |
