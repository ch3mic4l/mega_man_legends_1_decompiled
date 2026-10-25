# m7-sweep82 (decomp lane, r1): hard log

Range base `dd14939a` (the merge of master, `make check` green). Six stops were named by the brief (`INCLUDE_ASM` on every branch); the re-walks of
stages 20, 9, 26 (and 18) then named more. The walk is `tools/pc/swalk.sh`, 60,000 frames, the seeds of the brief's table.

## Converted (MATCHING, plain C, `make check` byte-identical)

| function | size | commit | form |
|---|---|---|---|
| `st14:func_801011D4` | 248 B | `f1974ba9` | the last of the seven copies of st13's `func_80104F90` (same form) |
| `st12:func_80105DA0` | 472 B | `908ec466` | an exact copy of st03's `func_8010F060` |
| `st1a:func_80116874` | 316 B | `b687ceeb` | see "Flags" (early address) |
| `st1a:func_8010E6A8` | 828 B | `7389ecc8` | local `StgGrp348` (PS1-layout, 0x38 B) for the effect group at +0x348 |
| `st14:func_80113084` | 140 B | `b7faa5d3` | new top stop of stage 20 (32 of 32 seeds); local `StgCellObj` / `StgCellBox` records |
| `st1a:func_80110090` | 356 B | `2f808ff5` | a copy of st1d's `func_8010B988` (sweep79), only `D_80131F74` differs; new stop of stage 26 (8 seeds) |
| `main:func_8001F580` | 100 B | `d7dd7006` | stage 26 stop (4 seeds); `Pool_free_below_entry_area` is declared unprototyped now (the asm passes no argument; the `(0)` argument filled the delay slot) |

Naming passes: `4fa13aab`, `9ccb5c09`, `4aacb317`, `504b430c` (comments, names kept, `docs/naming.md` rows).

## Not converted

- **`st1a:func_8010D7E8`** (300 B, stage 26, 8 seeds). A family of three, all `INCLUDE_ASM`: st09 `func_8010D5C0`, st14 `func_8010B714` and this one (they differ only in the
  `D_` symbol at +0x78: `D_80131E50` in st1a, `D_8011E0A8` in st09, `D_80115BE0` in st14). Best C: **8 differing lines (score 240)**; the four `sw zero` stores at
  +0x358 / +0x35C / +0x368 / +0x36C land late, the target has them right after `sh zero,0xB2` and before `sll v0,v0,2` (the per-kind record read comes after them). Forms tried: the stores
  before/after the `u` read, a `rec` pointer local (before/after the `fB2` store: 8 lines / 17 lines), the words grouped. Farm permuter 15 min x 8 cores: 126,000 iterations, nothing under 240.
  The body is in the lane's scratchpad only; the tree has `INCLUDE_ASM`. Next: a FUNCTIONAL with a functest for the family, or the +0x358 words as a struct member run.
- **`st1a:func_80100DFC`** (456 B, stage 26, 4 seeds). **1 differing line (score 10)**: `addu at,v1,at` against the target's `addu at,at,v1` (operand order of an index add).
  Many index-expression variants failed; farm permuter 110,000 iterations, nothing better than the start. Needs `typedef struct { u16 y; u8 pad2[10]; } IdxY;` and the externs
  `D_8012F708`, `D_8012EB4C`, `D_8012F580`, `D_801396F8`; the form sets `D_800B51B8 = 3; D_800B51B9 = 0; D_801396F8 = y;` and `pl->f09 = 1` right after `pl->kind = 3`.
  A 1-line near-match with an operand-order difference: a FUNCTIONAL candidate (functest needed).
- **`st14:func_801132F4`** (60 B, the new top stop of stage 20 after `func_80113084`, 32 of 32 seeds): already in `docs/hard-m7-swfix7.md` (3 differing lines: the target copies the
  call result to `v1` before the `beqz`, the zeroing is in the delay slot). Not retried.
- **`st09:func_80105870`** (356 B, stage 9, 3 seeds) and **`st09:func_801088B0`** (476 B, stage 9, 2 seeds): lane3 holds a FUNCTIONAL of each (`docs/hard-m7-stops9.md`: 9-11 / 4 differing
  lines), not on master. Left to lane3.
- **`st1a:func_8011FFAC`** (604 B, stage 26, 2 seeds): over the 600 B limit, listed only.
- **`st1a:func_801289F4`** (308 B, stage 9, 4 seeds): a beam-effect set-up (a 0x44-byte record with a local `StgFxBeam` view). Best C **13 differing lines (score 540)** with the stores in the order
  `f30, f34, f14` and the copy `f3A, f38, f3C` (the first form was 23 lines). Left: the target loads `0x1C, 0x1E, 0x20, 0x40` into `v1, a0, a2, a1` in address order and stores `0x3A` before `0x38`;
  the colour word `(c << 16) | (c << 8) | 0x2E000000 | c` is built in a different register order (`sll,sll,lui,or,or,or`). Farm permuter 15 min x 8 cores: 131,000 iterations, best 560.
  Family: none. The body is in the lane's scratchpad only.

## m7-sweep82 r2: four conversions taken back to `INCLUDE_ASM` (the review's P2s 1 and 2)

The review (`m7-decomp8182-review`) found a scheduling device in each; the plain form does not match, so each function is `INCLUDE_ASM` again (a FUNCTIONAL needs a functest of the
asm's behaviour with doubles for 4-6 callees each; not written).
- **`st1a:func_80116874`** (316 B): the `+0x4E0` address of the record kept in `s1` from the top. Plain form with the address at its use: 304 B (16 differing lines); as a ternary 304 B
  (21 lines, score 1234); with the test inverted (`f0C != 0` first) 308 B (20 lines). The target computes `addiu s1,s0,0x4e0` after the `jal func_801169B0`, in the delay slot of the `bnez`,
  and uses it once (`move a0,s1`): the source had the pointer from the top, scheduled past the call.
- **`st1a:func_8010D914`** (the same device, `+0x348` kept in `s1`, used once in the `func_8003648C` call): not measured again.
- **`st12:func_80105DA0`** (472 B) and **`st03:func_8010F060`** (the same asm): the local `turn` (always 0, `move s2,zero` in the delay slot of the range check, used only in state 1 as
  `f56 = (f56 + turn) & 0xFFF; if (turn == 0 && ...)`). Without it (`f56 &= 0xFFF`, `func_8003A13C()` tested directly) st12's function is 440 B and 50 lines differ (the jump table
  entries shift with it). A FUNCTIONAL needs a functest with doubles for func_800322A8, func_8003A13C, func_80053A08, Camera_move_end_scene_restore, func_8001DA8C, func_80031824.
- **`st10:func_80109074`** has the same `turn` local (swarm commit `fee4a92c`): not touched here (outside the task), the same treatment applies.
