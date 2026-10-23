# m7-lane4b (lane 4, r1, 2026-10-23): main's `INCLUDE_ASM` functions, second batch

Eight functions reached MATCHING (the task's cap); two more were close and stay `INCLUDE_ASM` (the cap was met while they were still being worked on).
The four leaders with a hard note from earlier rounds (`func_8001DD88`, `func_80017668`, `func_800177F8`, `func_8003354C`: `docs/hard-m7-lane4a.md`) and `func_80045FE4` / `func_80046008`
(`docs/hard-m7-swfix9.md`) were not attempted: no new idea behind them.

## Converted (MATCHING)

| Function | Unit | Form that matched |
|---|---|---|
| `func_800303CC`, `func_8002F928`, `func_80030604` | `game_8002D004.c` | plain typed C (a squared distance in a stack `VECTOR` as `func_80030374` has it; two halfword pairs picked by a flag bit; a call that adds the halfword at +0x56 as the fifth argument) |
| `func_8002DDA0` | `game_8002D004.c` | `func_8002DD1C`'s form for three words: the middle word read first, a partial struct store, then the third word (a plain three-scalar order gave 7 differing lines) |
| `func_8003B2D4` | `game_80037534.c` | `func_8003B360`'s switch without the object test |
| `func_8005A598`, `func_80056778` | `game_800485E4.c` | `MojiSlot` command handlers; compound assignments (`|=`, `++`, `+=`) in `func_80056778` to get the original's load/store order |
| `func_80048D08` | `game_800485E4.c` | the `STAGE_RECT_*` macros (`include/ovl/stgrect.h`: a constant table address gives `addu at,index,at`), and `if (dz < h) return map; else return 0;` for the shared-zero-return layout |

## Not matched (left `INCLUDE_ASM`)

- **`func_8002DC84`** (`game_8002D004.c`): returns a 16-byte struct by hidden pointer (`Quad func(u32 **tbl, s32 i, s32 j)`, unpacks entry j of the record `tbl[6 + i]` into header, top byte,
  and two 24-bit addresses | 0x80000000; the overlay callers declare it `void f(s32 *, s32, s32, s32)`). Best **17 differing lines, score 125**, all of them register allocation: the original keeps the record
  pointer in `t0` and the 0xFFFFFF mask in `a0`, mine puts the pointer in `a0`. Forms tried: `off = j * 8 + 4` as a separate local (size 148 -> 152 B, the biggest gain), the entry pointer in two steps, the
  count in a reused local `w = hdr & 0xFF` (from the permuter, 320 -> 125), both entry words in locals (worse), the byte shift as `e[1] >> 24` through a local (the plain form loads the byte with `lbu`). 10 minutes of permuter (3,700
  iterations, nothing under 125).
- **`func_8003B4BC`** (`game_80037534.c`, `s32 (s32 stage, s32 rec)`, raises the 2-bit choice by one, saturating at 3: returns 1 / 0 / -1): best **1 differing line, score 10**: `addu a2,v0,v1` (the word offset first) where mine has
  `addu a2,v1,v0`. The group index in a `grp` local (not the reused parameter) and `v++` before the store got it from 6 lines to 1. `word = &((u32 *)row)[rec >> 4]`, `(u32 *)(row + ((rec >> 4) << 2))`, the offset written first,
  and the whole address in one expression all keep or worsen it (a separate `idx` local: 13 lines). `func_8003B540` (its twin, FUNCTIONAL) has the same operand-order problem; the permuter was not run on this one (cap reached).
