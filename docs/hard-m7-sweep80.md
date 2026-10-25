# m7-sweep80 (decomp lane, r1): hard log

Range base `cc4029f3` (the merge of master, `make check` green). Addendum 1 (the sweep79 review) first: `func_8010B988`'s pointer to +0x1D8 is now the state timer record
(`StgTmr`, set up front like `group`, as `func_8010BAEC` and `func_8010C070` do; byte-identical), and `func_80107334`'s `s16 slot` comment says the width is recovered
from the asm's sign-extensions (Addendum 2, the user's ruling: a narrow counter is MATCHING when the asm shows that width).

## The walks (`tools/pc/swalk.sh N SEED 60000 1500`, 5 at a time under nice, seeds 9 to 12)

The 25 stages 1-8, 10-13, 15-19, 21-25, 27, 28, 30 (100 walks), then stage 29 (seeds 9, 11, 12 and the re-walk of seed 5).

| stages | seeds | result |
|---|---|---|
| 1, 2, 4-8, 10-13, 15-17, 22-24, 28, 30 (19 stages, 76 walks) | 9-12 | **60,000 frames reached** in all |
| 3 (10, 12), 18 (10, 12), 21 (10, 12), 27 (12) | | stopped at `main:func_8003E224` (644 B): **converted MATCHING** (below); all seven re-walked: 60,000 frames |
| 19 (10), 29 (10) | | stopped at `main:func_8003EB08` (864 B): not converted (below) |
| 25 (9, 10, 11, 12) | | stopped at `st19:Stg_entry_setup` (436 B): not converted (below) |
| 29 (5, 9, 11, 12) | | stopped at `st1d:func_8010E384` (272 B): not converted (below) |
| the other walks of 3, 18, 19, 21, 27 (seeds 9, 11, ...) | | 60,000 frames reached |

Why three new stops: the device audit (`docs/hard-dwaudit.md`, m7-dwaudit2) sent `func_8003E224`, `func_8003EB08` and `st19:Stg_entry_setup` back to `INCLUDE_ASM` because each matched only with
a `do { } while (0)`; the walks of sweeps 78/79 passed them as C, these walks reach them as asm again.

## Conversions

- `main:func_8003E224` (644 B, MATCHING, `932e68e2`): the device wrapped the `+0x48` store of phase 4 (`vz = +-0xC0` from the side byte `+0xB`). Written as the store in each arm of the side test
  (`if (rec[0xB] != 0) +0x48 = 0xC0; else = -0xC0;`) it matches with no wrapper, 0 differing lines (formlint: `anim_end` widened to s32; extentlint: the function's byte-view lines tagged).

## Not converted

| function | size | state | what differs / tried |
|---|---|---|---|
| `st1d:func_8010E384` | 272 B | INCLUDE_ASM; near-match C 12 differing lines (sweep79) | farm permuter job submitted (90 min, 8 cores, `--where nfs`); see the report for its fate |
| `main:func_8003EB08` | 864 B | INCLUDE_ASM; plain form 9 differing lines | the device wrapped the inner `if (pad & +0x124)`; without it the compare `gap >= 0 ? gap < 0x20 : floor - height < 0x20` branches the other way (`bnez` to the body then `j else` in the target; `beqz` to the else then `j body` ours). `if (gap < 0) gap = floor - height; if (gap < 0x20)` is worse (32 lines, 848 B). Farm permuter submitted (60 min). |
| `st19:Stg_entry_setup` | 436 B | INCLUDE_ASM; plain form 15 differing lines, 440 B | the switch on `D_800C1B61[0]` (cases 0, 3, default): without the dead `do { } while (0)` after case 0's `break` the player pointer `pl` (`D_800B51B0`) is rematerialised at each use (`a0`, and a `lui at` for case 3's `f44E` since the address folds with `D_800B55FE`) instead of one saved register (`s0`) held across the `func_8001DA8C` call. Tried: if/else (424 B, 22 lines), default-first case order (432 B, 19 lines). Farm permuter submitted (60 min). |
