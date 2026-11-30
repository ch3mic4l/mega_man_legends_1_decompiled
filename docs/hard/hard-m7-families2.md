# hard.md continued: m7-families2

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families2 (lane 3): match-class families that did not convert

Figures are the plain `tools/diff.py` on the built tree, measured in place (temporary edit, `nice ninja -j16`, `tools/diff.py FUNC`,
then restored with `git checkout`). Nothing from these attempts is committed.

- **200 B x 6, st?? `func_8010C7F4` (family of six).** m2c's raw output and the manual variants gave 32 differing lines; the permuter's
  best score after the time box was 700. The shape of the difference is in the register allocation of the first temporaries, not in an
  expression the permuter reaches. Left as ASM.
- **180 B x 4, st0a `func_80110878` (with st0b `func_80110058`, st17 `func_80111298`, st19 `func_8010A6D8`).** The record view is
  `StgRec` (`f00`, `f0B`, `f8C`, `fCC`), the callee `func_80110D60(rec, s32, rec)`. m2c's form gives 17 differing lines (score 885).
  The target loads `fCC` into `a0`, forms `0x40 - fCC*16` into `a1` (masked later) and builds `a1 << 16` AFTER the `0xE0 - fCC*0x38` term;
  our cc1 masks `a1` at once and shifts it first. Permuter best: 165 (a `new_var = ...` assignment inside the or-chain, 8 min); the
  reordered or-chain and a one-line `var_a1 = ...; var_a1 &= 0xFF;` give 13 differing lines (score 310). Left as ASM.
- **308 B, st0c `func_80109668` (apply class, MATCHING source st05 `func_8012356C`).** st0c declares `D_800C356C` as `s8 []` (used by
  `text.c`'s `mode = D_800C356C`) and `D_800C356D` as a scalar; the source needs the opposite (`D_800C356C` scalar for `+= 1`, `D_800C356D[0]`).
  `xdeclcheck` rejects the copy in the same unit. Resolving it needs the st0c `text.c` function that takes `mode = D_800C356C` to match
  with the scalar (it keeps the address in `s1`, which only the array form does). Left as ASM.
- **188 B x 2, st07 `func_80100ED0` / `func_80101810` (same unit `text.c`).** The body is `if (c->f10 == 0) { call(5); *obj &= 0xFD; D_800BBA90 &= ~3;
  <four more title-record bytes> &= ~3; }`. The target reads each of the four bytes with `lui; lbu %lo` and writes it with `lui at; sb %lo`
  (the scalar-global pattern, the `-4` mask kept in `a0`); the file declares them as `extern s8 X[]` (func_801007E0 matches with the array
  stores), and with arrays cc1 keeps each address in a register (180 vs 188 B, 31 differing lines). Declaring them `u8` scalars
  gives 28 lines (184 B) here and breaks `func_801007E0` (8 lines, 68 vs 84 B). Reaching both needs the two functions to see the bytes as
  different types (separate originals), which one unit cannot express without a cast hack. Left as ASM.
- **248 B x 3, st0e `func_8010E2D4` (with st14 `func_80105D28`, st1a `func_801292AC`).** A line-slot creator `(s32 a0, u16 a1, s32 a2, s16 a3, u8 a4)`:
  three `((rand() & 7) + 6) * a4`, then a slot from `func_8002D4B8` filled in the order 0x00, 0x0C, 0x08, 0x04, 0x18, 0x10 (the same
  shape as shl_08's `ShlTrailLine`). The target leaves a0..a3 in their argument home slots (`sw a0..a3` at entry, `lw` at the use) and
  uses only s0-s2; every C form tried keeps the arguments in s1-s6 (frame 0x30 vs 0x20, 256 vs 248 B, 42 differing lines, score 3228) and
  hoists `(a3 << 16)` ahead of the later `rand` calls. The permuter (8 min) best was 1460. Per-function compiler settings measured 2026-10-29, none helps: `docs/hard/hard-m7-d1frame1.md`. Left as ASM.
- **252 B x 2, st0e `func_80100BAC` / st14 `func_8010E0B0`.** The record initialiser (flags, `f54`/`f56`/`f58`, a word at 0x158 and one at
  0x15C, 0x18 brightness halfwords every 8 bytes from 0x186, a bit in 0x22E, `func_8002F9C4`, `func_800322A8`, `func_80101090(rec, rec + 0x500, 0)`,
  six bytes in 0x10B..0x14F, `state = 0`, `f0D++`). With `StgRec *temp_s1 = (StgRec *)((u8 *)arg0 + 0x500)` at the top (the address lives in s1
  as in the target), the word store at 0x15C and the raw-offset PS1-layout views the best form is 13 differing lines, 244 vs 252 B (score 740):
  cc1 turns the `f03 == 0 ? 0xC00 : 0x800` choice into `li a1,0x800; bnez; li a1,0xC00` where the target has a real branch pair
  (`j; li v0,0xC00 / li v0,0x800`) with the `f56` store after the join. `f58 = 0` stored in both arms gives 248 B (score 335); the
  permuter's score-160 variant stores `f58` in the else arm only (not equivalent, rejected). Left as ASM.
- **260 B x 4, st0a `func_8010B444` (with st0c `func_801083C4`, st10 `func_801080E8`, st11 `func_80106D00`).** The twin of st0a `func_8010A5B0`
  (an effect slot with `f38` from the vector at 0x190, then, when `f03 == 0`, the state words, `pos` from 0x190 and the three `<< 16`
  words, `func_8002FEA4(rec, -0x300, -0x400, 0)`, else `f08 = 2`). The form `fx->f38 = *(StgPos *)&arg0->f180[2]; ...; arg0->f1C = vx << 16;
  arg0->f20 = vy << 16; arg0->f24 = vz << 16;` is 6 differing lines (score 30): the three `lh`/`sw` use `a0` as base where the target
  uses `s0` (cc1 propagates the call's `move a0,s0` into them; the target's argument move is scheduled before the loads yet its loads still
  name `s0`). The permuter (7 + 8 min) found nothing better than the start. Left as ASM.
- **236 B x 6, st09 `func_8010C8BC` (with st0e `func_801040F4`, st13 `func_8010E30C`, st14 `func_8010AA10`, ...).** The colour fade: `f56` turn
  (`Bearing_step_yaw`), `fA7 == -1` clears `state`, `f15E` packed from the bytes 0x64/0x65/0x66, `b66 += 1`, `f15E |= ~0x7FFF`, and when
  `(s8)b66 >= 0x10` clamp it to 0x10 and step the other two by 4 (the byte views follow st09's `func_8010CAB4`). Best form: 30 differing lines,
  240 vs 236 B (score 1407; 1647 with a `u16` temp). The target loads byte 0x66 twice before the `f15E` store (once for the OR, once for the
  increment), ORs `-0x8000` from a register and loads byte 0x64 signed (`lb`) once; cc1 reads 0x66 once up front and again after the store, uses
  `ori 0x8000`, and re-loads 0x64. Permuter 8 min best 595. Left as ASM.
