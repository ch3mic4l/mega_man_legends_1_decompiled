# m7-stageasm2 r1: st0b `INCLUDE_ASM` functions, smallest first (coder3, 2026-10-28)

The 11 st0b functions below were all hard-logged before. Figures are the best device-free form of this session against the expected object's symbol
size; "lines" is `tools/diff.py` differing lines. Nothing landed: no device-free MATCH, and no device-free FUNCTIONAL form that the PC build needs now.

| Function | Unit | Figure (this session) | What differs / why it stays ASM |
|---|---|---|---|
| `func_80114DAC` | st0b/text_8010A110 | 17 lines, 152 vs 144 B (score 945) | the `fx` copy lands in a2 (target a1), the counter in a1/a2 (target a0); the jal delay slot is a `nop` (target `move a0,a1`); the f18 store is `sw` (target `sh`); f09 is reloaded twice (target once). About 60,000 earlier permuter iterations found nothing. |
| `func_801071D0` | st0b/text_80101270 | 18 lines, 196 vs 200 B (score 506), 3-argument form | the target passes a 5th stack word to the 3-parameter `Stg_rowtab_create` (frame 0x30 vs our 0x20): UB, so no MATCH; swapped counter/pointer registers, `li`/`addiu` order, `sb 0xd` against the jal |
| `func_8010F3B8` | st0b/text_8010A110 | 26 lines, 228 vs 224 B (score 1218); single-array form 28 lines; index form 43 lines, 236 B | textured-quad family (`func_80109A38`, `8010A584`, `801105F8`, `8011C0CC`, `80113324`): best of the family is 23 lines |
| `func_80113324` | st0b/text_8010A110 | 37 lines, 248 vs 236 B (score 1609) | same family; the earlier sweep's plain form was 36 lines and its permuter best 480 (`docs/hard-m7-sweep91.md`) |
| `func_80114A14` | st0b/text_8010A110 | 18 lines, 280 vs 272 B (score 920) with a halfword motion block (+0x2C..0x36) and a diagonal MATRIX at +0x18; a typed variant 47 lines | the target loads f0B into v0 and masks into v1 (`sll a3,v1,2` in the beqz delay slot) and does `lbu f09` before the `sw zero` stores and `lhu 4(a2)` after them; ours splits the OR chain and emits an early `sh 0x28` plus `nop`. The earlier 30 min permuter best (110) only stores f40 twice (a D7 device). Not within 8 lines, so no permuter run. |
| `func_80117B14` | st0b/text_80116A88 | not re-measured: earlier plain forms 2775-3190 (332 vs 316 B), goto form 30 lines, 320 B | the target shares tail blocks by jumping into the if arms (`<` block after the `kind == 1` test, `>` block after the `f1 == 5` fall-through); no structured C produces that order |
| `func_80111E90` | st0b/text_8010A110 | not re-measured: its st0d copy `func_801042D0` is 17 lines off (`docs/hard.md:791`) | the call of `Stg_rowtab_create` passes 5 words to a 3-parameter definition (UB), so it cannot be MATCHING |
| `func_80115068` | st0b/text_8010A110 | not re-measured: 24 lines, 516 vs 520 B (`docs/hard-m7-farmhits12.md`) | frame 0x48 vs ours 0x40; `andi` before `lw t0,0x10(sp)` in the loop tail |
| `func_80115270` | st0b/text_8010A110 | not re-measured: 2 lines, score 16, 520 B (`docs/hard-m7-swfix7.md`) | the spill slot is 0x10(sp) in the target, ours 0x18 behind an `s32 pad[2]`; no pad gives a different frame. The pad is a device, and the permuter's scorer ignores stack offsets. A FUNCTIONAL landing was not attempted: it needs a functest and nothing in the PC build needs it now. |
| `func_80115780` | st0b/text_8010A110 | not reached | per `docs/hard-m7-farmhits17.md`: 744 B family; reads an unset pad half of a stack vector |
| `func_80115BCC` | st0b/text_8010A110 | not reached | cannot be MATCHING: reads the unset pad half of a stack vector (`docs/hard-m7-families11.md:30`) |

## Questions for the orchestrator

- `func_80115270` is the only near miss (2 lines) and it needs the pad local. If the user wants it FUNCTIONAL-with-device, say so and it gets a functest.
- No per-function compiler flag was tried; none seems to apply (frame and block-order differences, not `-G`).
