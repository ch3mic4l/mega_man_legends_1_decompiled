# Hard log: st05 `INCLUDE_ASM` give-ups (m7-stageasm3)
Swarm/sweep give-ups of the st05 overlay, tried again smallest first by `m7-stageasm3-r1`. Figure = best device-free form's
`tools/diff.py FUNC --nonmatching` result; bytes = the form's size vs the expected symbol size.

| Function | Unit | Best device-free form | Lines off | Bytes (form / expected) | What differs |
|---|---|---|---|---|---|
| `func_8012B948` | st05/text_8012B314 | two-call form (`count == 3`: `func_8005C224(row.f10 + q * q)`, else `func_8005C224(row.f04[count])`); landed FUNCTIONAL, test `st05_func_8012B948` | 4 (score 26) | 204 / 204 | frame only: asm has 0x20 with ra at 0x18, the C has 0x18 with ra at 0x10; only the device `s32 pad[2]` (D5) gives 0x20. A single-call form (value in a local `v`) is worse: 6 lines (score 36) |
| `func_8012B788` | st05/text_8012B314 | `for (;;)` walk of the six-byte entries with a second pointer `ez` (`Ent6T`, the tail from +2) for the flat/z/sub fields, `goto test`/`next` joins; landed FUNCTIONAL, test `st05_func_8012B788` | 77 (score 3480) | 360 / 372 | register assignment (asm: r in t5, i in t4, pl in t2, rp in t3, e in t1, ez in t0), where `rp = &r->pos` is hoisted, when `n << 6` is formed, the frame (asm `addiu sp,-0x10` with no stores) and the loop-bottom order. The earlier attempt (`docs/hard-m7-farmhits24.md`) was 75 lines at 380 B; every variant here (if/else nesting, unrotated and rotated loop, one pointer or two, s16/s32 temps) landed at 77-120 |
