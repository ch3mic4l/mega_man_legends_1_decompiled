# m7-mainnear1 (lane 4, r1): farm permuter runs on four `src/main` near misses that never had one

Scope: `src/main` FUNCTIONAL or `INCLUDE_ASM` functions whose newest figure in `docs/hard*.md` is <= 12 differing lines and that had no farm
permuter run logged. Four qualified. Each got one `tools/permute_farm.py --time 45m --cores 8 --where nfs` run from the best plain C (the
body of its `#ifdef NON_MATCHING` block). None produced a device-free score-0 hit, so no source changed and every function keeps its tier.

| Function | Unit | Figure before | Permuter best (45 min) | Iterations | Result |
|---|---|---|---|---|---|
| `func_8002DD1C` | game_8002D004 | 2 lines, score 60 (plain `Row8 t = tbl[i]` form) | nothing better than the start | 270,268 | stays FUNCTIONAL: only the `u32 t0/t1` + `struct { u32 a, b; } t` form scores 0, and it is a device |
| `func_80037CD8` | game_80037534 | 8 lines, score 40 | 40 | 313,022 | unchanged: the frame of 0x20 still needs the unused `u8 pad[8]` |
| `func_80039E50` | game_80037534 | 8 of 87 lines | score 200 | 355,680 | unchanged (score 200 is the best output; the 87-line figure stands) |
| `func_80031E60` | game_80031618 | 10 lines, score 255 | score 150 | 200,750 | invalid: the output writes `ang = (u32) w2;` over the bearing, a semantic change; real figure stays 10 lines / 255 |

Notes:
- `func_8002DD1C`: the first run started from the device form, which already scores 0, so nothing could improve. The second run started
  from the plain base (`Row8 t; t = tbl[i]; *(Bytes8 *)dst = *(Bytes8 *)&t;`, 2 differing lines: `addiu sp,sp,-8` sits at d20 instead of d2c).
  The permuter found nothing better in 270k iterations. The frame word needs a second local the plain code does not have.
- `func_80031E60` is the twin of `func_80031DCC`; the score-150 output overwrites a live value, so it does not count.
- Not run: `func_80012BC4` (32 lines), `func_8002DE5C` (ASM, aspsx lui/ori, `hard-m7-lane6.md`), `func_80012A5C` (`.rodata` order, no C change
  can move it), and 22 functions that already have a permuter run logged.

Borderline functions noted while listing (not run), worth a look if the orchestrator wants more permuter work:
`func_8005382C`, `func_80046A0C`, `func_80037890`, `func_80031D5C`, `func_80031DCC`, `func_80031EF0`, `func_8005B5D8`, `func_8005A634`.
