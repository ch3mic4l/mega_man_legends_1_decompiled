# m7-mainleast1: seven least-tried main FUNCTIONALs (2026-10-28)

Brief: try a device-free MATCHING form for seven `src/main` FUNCTIONALs, smallest first, 35 min each; a near miss (<= 8 differing
lines) gets one farm permuter run. Result of r1: 0 MATCHING, all seven stay FUNCTIONAL. No device-free form reached <= 8 differing
lines, so no permuter run was made. Sizes are the expected object's symbol sizes (the asm header).

| Function | Unit | Size | Best device-free figure | Why it stays |
|---|---|---|---|---|
| `func_8005D528` | game_800485E4 | 76 B | 9 differing lines (seven forms gave 9 to 11) | the committed FUNCTIONAL form is byte-identical only with a zero-index local, which is a device |
| `func_8001A6DC` | game_80017618 | 104 B | 11 differing lines, 96 vs 104 B (score 549); three forms gave 11, 11 and 15 | the best form is 8 bytes (two instructions) short; no plain C reproduces the missing moves |
| `func_800545C8` | game_800485E4 | 204 B | 9 differing lines, 200 vs 204 B (score 625) with an if/else form; the committed form is 20 lines (score 130) | the if/else form is closer in lines but loses 4 bytes and is no closer to a match; the committed form keeps the right size |
| `func_80067D10` | game_80064060 | 264 B | not re-measured: the earlier rows say only an unused local reproduces the frame | the frame needs a pad local only this function has (a device) |
| `func_8005DE28` | game_800485E4 | 276 B | 15 differing lines, score 175 (best of a 24-variant sweep); the committed form is 41 lines | the order of the loads and stores is not reachable by any plain statement order tried |
| `func_80016E90` | game_800155A4 | 324 B | 44 differing lines, 300 vs 324 B (score 2700) in an *experimental* variant with a scalar `extern u32 D_80098934;` in this `{g: 0}` file (measured, **not applied** to the source); with the `[]` extern 75 lines, 308 vs 324 B (score 4091); committed 74 lines, 328 vs 324 B | the original reads `D_80098934` by an absolute `lui`/`lw`; a `[]` extern at -G32 hoists the symbol address into a saved register (see `docs/hard-m7-lane6gap1.md`). The experimental scalar form is the only one that gets close, but 44 lines remain: constants in s1/s2/s3 and the order of the halfword stores |
| `func_800679B8` | game_80064060 | 452 B | 82 differing lines, 448 vs 452 B (score 3185) with one digit local reused for the store and the glyph lookup; the committed form is 96 lines (score 4535); four other forms gave 106 to 116 lines | the original computes every quotient first (all the `multu`/`mfhi` pairs up front) and interleaves the stores with the glyph loads; no plain C moves that. The earlier row (`docs/hard-m7-mainuntried1.md`) reports 57 lines (score 1170) for a form not kept |

## Questions for the orchestrator (D1)

- `func_80016E90`: two distinct things. (1) *Measured, not applied:* an experimental scalar `extern u32 D_80098934;` variant, which gave
  44 differing lines on this function; the source was never changed to it. (2) *Proposed, untried:* converting the declaration for the
  whole file (every `D_80098934[0]` user in `game_800155A4.c`, already `{g: 0}`; `game_80013FB8.c` already does it), and its `make check`
  over the whole file. It is a one-word object read by a scalar, not the refused scalar-extern-for-an-array case (2026-10-28).
  **Orchestrator answer (m7-mainleast1-r2): not pursued.** A whole-file declaration change that still leaves 44 differing lines on this
  function gains nothing toward a match; `func_80016E90` stays FUNCTIONAL.
- No `-G0` cut was made.
