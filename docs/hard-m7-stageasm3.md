# Hard log: st05 `INCLUDE_ASM` give-ups (m7-stageasm3)
Swarm/sweep give-ups of the st05 overlay, tried again smallest first by `m7-stageasm3-r1`. Figure = best device-free form's
`tools/diff.py FUNC --nonmatching` result; bytes = the form's size vs the expected symbol size.

| Function | Unit | Best device-free form | Lines off | Bytes (form / expected) | What differs |
|---|---|---|---|---|---|
| `func_8012B948` | st05/text_8012B314 | two-call form (`count == 3`: `func_8005C224(row.f10 + q * q)`, else `func_8005C224(row.f04[count])`); landed FUNCTIONAL, test `st05_func_8012B948` | 4 (score 26) | 204 / 204 | frame only: asm has 0x20 with ra at 0x18, the C has 0x18 with ra at 0x10; only the device `s32 pad[2]` (D5) gives 0x20. A single-call form (value in a local `v`) is worse: 6 lines (score 36) |
