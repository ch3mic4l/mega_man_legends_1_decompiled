# m7-mainuntried1: five untried main FUNCTIONALs (2026-10-27)

Brief: try a device-free MATCHING form for the five `src/main` FUNCTIONALs that had no `docs/hard*.md` row, smallest first,
40 min each; a near miss (<= 8 differing lines) gets one farm permuter run.
Result of r1: 0 MATCHING, all five stay FUNCTIONAL. No function reached <= 8 differing lines, so no permuter run was made.

| Function | Unit | Size | Best device-free figure | Why it stays |
|---|---|---|---|---|
| `func_80024BAC` (and its neighbour `func_800267AC`, same unit) | game_800203A8 | 420 B | 12 differing lines, score 290 | a PC-safe address chain for `func_800267AC` regressed the PS1 codegen; the plain form leaves a register-allocation / load-order difference |
| `func_80028DE0` | game_800203A8 | 432 B | 10 differing lines, score 550 (C5-clean) | instruction order differs in the middle of the body; no plain-C reorder moved it |
| `Game_format_play_time` | game_80064060 | 452 B | 57 differing lines, score 1170 (FUNCTIONAL baseline 96 lines, score 4535) | the original's load/store interleave is not reachable without scheduling devices |
| `func_8003606C` | game_800358F0 (`Near_pool`) | 552 B | 69 differing lines, 512 vs 552 B, score 2880 (baseline 138 lines, 212 B, score 14390) | the original keeps the unreduced `lui`/`addu` address; `off`, `p * 0x5F4` and `D_800B51C4[p * 0x2FA]` forms all merged into one reduced address |
| `func_80038648` | game_80037534 | 588 B | 19 differing lines, score 540, 592 vs 588 B; or 23 lines, score 460, equal size | needs an `__asm__("D_80098678")` scalar alias (the shared `D_80098678[]` extern is unsized and addressed absolutely), a PS1-layout offset macro and a `(D_8009A598 - 15)[i]` loop base, and still differs: the original loads `0x200` and the three call arguments (`a1..a3`) right after the clearing loop, gcc sinks them next to the call |

Notes for a later try:
- `func_80038648`: loading the camera position before the first call forces saved registers and a 0x28 frame; loading it after the call gives the 0x18 frame of the original. The remaining difference is only the hoisting of `li v1,0x200` plus three `lw` after the loop, and `v1` (not `v0`) for the two `Camera_follow_distance`/`D_80097D34` stores.
- `func_8003606C`: no variant reproduced the unreduced address; a different loop shape (index not strength-reduced) is the open question.
