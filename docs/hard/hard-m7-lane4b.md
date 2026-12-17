# m7-lane4b (lane 4, r1, 2026-10-23): main's `INCLUDE_ASM` functions, second batch

Eight functions reached MATCHING (the task's cap); two more were close and stay `INCLUDE_ASM` (the cap was met while they were still being worked on).
The four leaders with a hard note from earlier rounds (`func_8001DD88`, `func_80017668`, `func_800177F8`, `func_8003354C`: `docs/hard/hard-m7-lane4a.md`) and `func_80045FE4` / `func_80046008`
(`docs/hard/hard-m7-swfix9.md`) were not attempted: no new idea behind them.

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
- **`Stage_choice_increment`** (`game_80037534.c`, `s32 (s32 stage, s32 rec)`, raises the 2-bit choice by one, saturating at 3: returns 1 / 0 / -1): best **1 differing line, score 10**: `addu a2,v0,v1` (the word offset first) where mine has
  `addu a2,v1,v0`. The group index in a `grp` local (not the reused parameter) and `v++` before the store got it from 6 lines to 1. `word = &((u32 *)row)[rec >> 4]`, `(u32 *)(row + ((rec >> 4) << 2))`, the offset written first,
  and the whole address in one expression all keep or worsen it (a separate `idx` local: 13 lines). `Stage_choice_set` (its twin, FUNCTIONAL) has the same operand-order problem; the permuter was not run on this one (cap reached).

## r2 (2026-10-23): `func_8002D464`, `func_8002D4B8` back to FUNCTIONAL (review P2, the dead test)

The two effect-primitive allocators (`game_8002D004.c`; 84 B and 84 B, 11 lines when the dead `if (n >= 0)` is simply removed) matched only with a test that is always true (`(u32)n < 0x100` makes `n >= 0` certain)
and two identical arms: a scheduling device. No branch-free form matches, so the PS1 build is `INCLUDE_ASM` again and the plain C is the `#ifdef NON_MATCHING` body, with the native test `src/pc/functest/func_8002D464.c`
(100 checks: counts 0..0x101, 0x7FFFFFFF, 1<<31, 0xFFFFFFFF for both functions; the count/queue/cursor/return contracts; the list outside the written slot untouched; mutants killed: `>` for `>=`, a signed compare, cursor step 0x28 in the 0x20 twin).
Forms tried (all `func_8002D464`, line counts against the 84 B target):
- the early return `if ((u32)n >= 0x100) return 0;` then the body: **5 lines (score 225)**, the best. The block layout is right (the zero return out of line at the end); what is left is the count's address: gcc
  keeps one `lui; addiu` base for the load and the store where the original has `lui; lw` and, later, a second `lui; sw`. The device matched because the extra join made cse treat the store's `lui` as new.
- the result in a variable (`ret = 0; if (...) ret = prim;`): 17 lines, 80 B (the return merged); the then-arm with the else-return after it (the old plain form): 11 lines.
- the count as `Effect_sprite_queue[Effect_sprite_queue_count[0]++]` (+ test on `Effect_sprite_queue_count[0]`), a re-read in the test and again for the index, `Effect_sprite_queue_count[0]++` with `n` kept, `++n`, the count store after the list store, the cursor store first, the cursor
  pointer set before the count read: 5 to 18 lines, none under 5.
- the permuter, 12 minutes (80,000 iterations) from the early-return form: the only results under 225 are a never-set local tested (`if (new_var)` with identical arms, score 115), an identity `inline` wrapped round the count read
  (score 200) and `Effect_sprite_queue_count[new_var]` with a local set to 0x100 and later to 0 (score 5: not even the same address); all are devices or wrong.
`docs/hard-ptrorder.md` listed `func_8002D464` as MATCHING (userpath44); that row now reads FUNCTIONAL (the START-TRIANGLE variant still reaches it, through the test's contract and the unchanged PC build).

## r2: one signature per helper (review P2, the declarations)

- `func_800303CC` is `s32 (StgPos *a, StgPos *b)` (named fields `x`, `z` instead of halfword indexing): the st0b declaration already said so. MATCH unchanged.
- `func_8003786C` is `void (u16)`: `include/ovl/st0c_decls.h` and `st19/text_801106C4.c` declared `s32`; every call passes a constant.
- Found by the same grep over the 17 functions of lane4a/4b (`src/` and `include/`, every declaration of each name): `func_8002D464` returns `u32 *` (`include/ovl/st0e_decls.h` and `st19/text_80107898.c` said `u8 *`; the one st0e call that assigned it to a `u8 *` got a cast) and
  `func_8002D4B8` returns `u32 *` (`shl_08/text.c` said `void *`; its calls cast). All others agree: `func_8002DD1C`, `func_8002D2DC`, `func_8003B2D4`, `func_80048D08`, `func_80037C14`; `func_8002DDA0`, `func_8002DD68`, `func_8002F928`, `func_8002F998`,
  `func_80030604`, `func_8005A598`, `func_80056778` and `Stage_idx_set_node` (func_8003ACF4) have no declaration outside their own file.
- extentlint (swarm copy, base `26fb9e51`): five hits in r1's functions fixed without a code change: `PS1-layout` tags on the byte-view lines of `func_8002F928`, `func_80056778`, `func_8005A598`, and `(u32)n << 3` in `func_80048D08` (MATCH unchanged).
