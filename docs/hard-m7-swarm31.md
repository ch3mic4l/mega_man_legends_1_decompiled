# Hard functions of wave 31 (m7-swarm31 fixer A)

| Function | Unit | Best honest figure | Device it needed |
|---|---|---|---|
| func_80117B0C | st1a/text_80113460 | 1 differing line (score 5): `lbu v0,8(a0)` in the original, cc1 reads f08 through `s0` | a call through an unprototyped `void (*)()` cast with an extra argument (UB, review P1); plain `func_80117AB4(arg0)` and `f08 = f08 + 1` / `func_80117AB4(h)` variants keep the 1-line mismatch. Back to INCLUDE_ASM. |
| func_80100920 | st1d/text | 14 differing lines without the `s32 pad[2]` frame slot (2 lines with it) | an unused 8-byte frame-pad local (review P2, devicelint D5), no sibling evidence. Back to INCLUDE_ASM. |
