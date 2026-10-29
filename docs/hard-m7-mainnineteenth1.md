# hard-m7-mainnineteenth1: figure rows (task m7-mainnineteenth1-r1, mml-coder2)

Up to 35 min per function toward a device-free MATCH. "Lines" = differing lines in `tools/diff.py FUNC --nonmatching`;
"score" is the diff score; bytes are ours against the expected symbol size.

| Function | Unit | Tier kept | Best form | Lines / score | Bytes (ours / expected) | What differs |
|---|---|---|---|---|---|---|
| `func_800177CC` | main/game_80017618 | FUNCTIONAL | committed `for(;;){ *p = 0; if (p == end) break; p++; }`: 4 lines, 28 B, score 275. Better, not committed: `do { *p = 0; } while (end != p++);`: 2 lines, 24 B, score 105 (`p++ != end` gives 110) | 2 / 105 | 24 / 20 | the original loops `sw; bne a1,a0; addiu a0` on the pointer itself; ours copies the old pointer first (`move v0,a0`) because the post-increment value is compared |
| `func_80045FE4`, `func_80046008` | main/game_80043F34 | ASM | `return func_8002FE74(rec[1])` (`s32`, `u32`, `u8`, `s16`, temporary and cast variants) | 2 / 260 | n/a (ASM) / 36 each | the original copies the result to `v1` (`move v1,v0`) after the call; no typed form reproduces the dead copy. Stays ASM |
| `func_8001782C` | main/game_80017618 | FUNCTIONAL | `do{ a=*src; b=*dst; a=a&b; *dst=b&(a^ones); src++; dst++; }while(src!=end)` with `ones=-1` | 8 / 75 | 52 / 52 | register allocation only (same instructions, different temporaries) |
| `func_800545C8` | main/game_800485E4 | FUNCTIONAL | committed form | 20 / 130 | 204 / 204 | register numbering only (flags in `a1`, the target has `v1`); the local-`c` form is worse (33 lines, 196 B, score 462) |
| `func_80035508` | main/game_8003545C | FUNCTIONAL | `s32 sxy[2]; s32 z;` (pad word) | 0 with the pad / 5 without | 232 / 232 | byte-identical only with an unused pad word (`s32 o[3]` or `sxy[2]` + `z`), which is a device. The scalar forms are 5 lines off (score 25, frame 8 against 0x10) |
| `func_80046A0C` | main/game_80043F34 | FUNCTIONAL | committed form (`row16` codegen local) | 24 / 680 | 296 / 296 | not a near miss: with or without `row16`, and with the sum `base + D_800C1B6B[0]*0x10 + entry` reordered, the same 24 lines / 680 |

Notes:
- Farm permuter (30 min each): `func_800177CC` (job svkeew1l) best permuter score 10, but that output stores once before the loop (not equivalent) and carries codegen locals; `func_8001782C` (job svl25jvc) best permuter score 55 (not 0). Neither is an honest MATCH.
- `func_80045FE4`/`func_80046008` stay ASM: no new run (they need a temporary C body and the earlier rows already cover the dead `move v1,v0`).
- Not reached: none; all seven functions got their first-pass time.
- No device-free MATCH was found in this round; no function changed tier.
