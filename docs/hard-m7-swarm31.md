# Hard functions of wave 31 (m7-swarm31 fixer A)

| Function | Unit | Best honest figure | Device it needed |
|---|---|---|---|
| func_80117B0C | st1a/text_80113460 | 1 differing line (score 5): `lbu v0,8(a0)` in the original, cc1 reads f08 through `s0` | a call through an unprototyped `void (*)()` cast with an extra argument (UB, review P1); plain `func_80117AB4(arg0)` and `f08 = f08 + 1` / `func_80117AB4(h)` variants keep the 1-line mismatch. Back to INCLUDE_ASM. |
| func_80100920 | st1d/text | 14 differing lines without the `s32 pad[2]` frame slot (2 lines with it) | an unused 8-byte frame-pad local (review P2, devicelint D5), no sibling evidence. Back to INCLUDE_ASM. |
| func_80100524 | st02/text | 38 differing lines (score 850) with `D_800BBA98 -= 0x15555` or `title[0].w8 -= 0x15555`; the original keeps the D_800BBA98 address in v1 and loads D_8010A5DC above the store | the one-member `StgTitleWord` view of the scalar `D_800BBA98` (a fake view used only to move the D_8010A5DC load; review P2). Back to INCLUDE_ASM. |
| func_80125880 | st05/text_8011A194 | 8 differing lines, 964 vs 980 B with the `t = p.x; p.x = t;` pairs removed | self-assignment pairs through an s32 temporary (stores the original makes, with no operation between; review P2). Back to INCLUDE_ASM. |
| func_80119B78 | st06/text_80117290 | 2 differing lines (score 20) with natural f03,f04 order and f56,f58,f54; 5 lines with the plain f54,f56,f58 order | statement order kept only for the scheduler (f04 before f03, f56 before the f58/f54 stores; review P2, devicelint D10). Back to INCLUDE_ASM. |
