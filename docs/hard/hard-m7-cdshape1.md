# m7-cdshape1 r1: `Cd_read_buffer_start` and `Cd_state_read_chunks`, the address-rebuild shape from the Pd/8u cell

Task m7-cdshape1 r1 (lane decomp, 2026-12-16, BASE `0b65dbad19`). Seed: tailtool1's ranked trials
(`docs/hard/hard-m7-tailtool1.md`, rank 2): cell Pd/8u (cc1 2.7.2-psx, aspsx 2.77, -G 8, unsigned char) reported closer than
the project compiler for `Cd_read_buffer_start` and best for `Cd_state_read_chunks` (both `src/main/game_80017618.c`,
FUNCTIONAL + functest). No asm, no bytes.

Figures are `tools/diff.py FUNC --nonmatching --unit main/game_80017618 --by-name` in MJS (differing lines, built / expected
bytes, score), run by a trial harness that swaps the unit's compiler settings (cc1, aspsx, -G, char signedness, and for the
`+ax` cells a list of `absolute_externs`) inside the job only; nothing of it is committed. Cell names follow tailtool1's legend
(cc1 P 2.7.2-psx; aspsx a 2.56, d 2.77; the number is -G). The project cell is the real setting (cc1 2.7.2-psx, -G 32).

## Result

No match, no committed body change: both functions stay FUNCTIONAL as at BASE. The address-rebuild mechanism is found (below), and
it needs an absolute extern, which F032-Q1 (b) refuses; no plain-C form under the project compiler reproduces it.

| Function | Project cell at BASE | Best measured shape | Why it is not committed |
|---|---|---|---|
| `Cd_read_buffer_start` | 22 lines, 232 / 228 B, score 1,248 | 4 lines, 228 / 228 B, score 20 (cell Pa/8u+ax with `Cd_read_loc[4]`) | needs the `absolute_externs` route (F032-Q1 (b)) |
| `Cd_state_read_chunks` | 181 lines, 3,232 / 3,236 B, score 2,225 | none better (every cell worse) | - |

(The brief's 56 -> 55 lines are tailtool1's own counting mode; this task measured the same BASE body at 22 lines by name.)

## Step 1: the Pd/8u cell (MJS `261216-182016-72186f`, BASE body)

| Function | project | Pd/8u | Pa/8u | Pd/0u |
|---|---|---|---|---|
| `Cd_read_buffer_start` | 22 lines, 232 B | 32 lines, 200 B | 32 lines, 200 B | 22 lines, 232 B (= project) |
| `Cd_state_read_chunks` | 181 lines, 3,232 B | 312 lines, 2,992 B | 312 lines, 3,024 B | 181 lines, 3,232 B (= project) |

At -G 8 every 1..8-byte global of the file goes gp-relative (`Cd_error_flags`, `Cd_state_ticks`, ...), where the target uses
`lui`/`%lo` for them: that is most of the -G 8 cell's extra lines and all of its lost bytes. The one spot it gets right is the
shape the brief names: **`Cd_result` is rebuilt (`lui`/`addiu`) before each `Cd_control_b_retry` call** instead of being kept in
`s0`, while `Cd_read_loc` (declared `u8 []`, size unknown) stays in a saved register as in the project cell. aspsx 2.56 or 2.77
makes no difference (Pd/8u = Pa/8u in lines); -G 0 is the project cell exactly. The neighbouring target
`Cd_state_read_range` rebuilds `Cd_result` per call too, so the rebuild is file-wide, not a form of this one function.

## The mechanism

cc1 2.7.2's cost model treats the address of a global it believes to be small data (known size <= -G) as one cheap instruction
(`addiu rX,gp,%gprel`), so it rematerialises the address at each use instead of keeping it in a callee-saved register across
calls; an address it believes to be far data costs `lui`+`addiu`, so CSE keeps it in `s0`/`s1`. The target's code is the cheap
choice (rebuilt per call) expanded the far way (`lui`/`addiu`): cc1 saw the buffers as small, the assembler placed them as
absolute. In this project that split is exactly what `absolute_externs` (`config/compilers.yaml`) models: cc1 keeps its size
view, maspsx is told not to use `gp`.

Proof (MJS `261216-184010-9aecb4`, BASE body, project cc1 and aspsx 2.56):

| Form | Cell | Lines | Size (B) | Score |
|---|---|---|---|---|
| BASE (`u8 Cd_read_loc[]`) | project | 22 | 232 | 1,248 |
| BASE | Pa/8u+ax (all of the file's data absolute) | 17 | 232 | 823 |
| BASE | Pa/32u+ax | 17 | 232 | 823 |
| BASE | Pa/8u+ax2 (only `Cd_read_loc`, `Cd_result` absolute) | 32 | 200 | - |
| `extern u8 Cd_read_loc[4]` | project | 22 | 232 | 1,248 |
| `extern u8 Cd_read_loc[4]` | **Pa/8u+ax, Pa/32u+ax** | **4** | **228 (exact)** | **20** |
| `extern u8 Cd_read_loc[4]` | Pa/8u+ax2, Pa/32u+ax2 | 20 | 196 | - |

With the buffer's size known and the file's globals absolute, both addresses are rebuilt per call and the function is 4 lines
from the target at the exact size (-G 8 or 32 alike). Under the project's settings the same declaration changes nothing.
`Cd_state_read_chunks` does not follow: the `+ax` cells give 200 lines, 3,240 B (worse than 181).

Adopting this would add the file's globals (or at least `Cd_read_loc`, `Cd_result` and the globals the rest of the file needs,
`ax2` alone is worse) as new absolute externs of `src/main/game_80017618.c`: refused by F032-Q1 (b) and outside gate D1's
"the project compiler stays". Not done; named for a future ruling.

## Step 2: plain-C forms under the project compiler

All at the project cell, `Cd_read_buffer_start`, each the BASE body with one change (MJS `261216-182732-10d8e7`):

| Form | Change | Lines | Size (B) |
|---|---|---|---|
| l1 | labels before each call (basic-block break) | 22 | 232 |
| l2 | `&Cd_read_loc[0]` at each call | 22 | 232 |
| l5 | `lba` re-read from `Cd_file_table` for `CdIntToPos` | 22 | 232 |
| l6 | each call in its own block with its own address local | 22 | 232 |
| l7 | the calls under `if (1)` | 22 | 232 |

Batch 4 (MJS `261216-190954-fa0a75`, project cell; its `Pa/8u+ax` half failed in the trial harness and is not counted):

| Form | Change | Lines | Size (B) | Score |
|---|---|---|---|---|
| perm420 | permuter run 1's best, as found (`do { ... } while (new_var)`, `new_var = 0`) | 11 | 240 | 745 |
| dw0 | the same loop with `while (0)` and no variable | 25 | 232 | 1,668 |
| dw0b | `while (0)` around the first retry call only | 22 | 232 | 1,258 |
| nul0 | `0` for `NULL` in the second retry call | 22 | 232 | 1,248 |

The permuter's gain comes from the live loop variable (an extra register and branch, 12 B over the target), not from the
rebuild: with the variable gone (dw0) the gain is gone.

## Permuter

| Run | Function | MJS | Best score (base) | Best form | Kept |
|---|---|---|---|---|---|
| 1 | `Cd_read_buffer_start` | `261216-183254-491109` (prep `261216-182800-b717e6`) | 420 (1,248) | a fake `do { ... } while (new_var)` around `CdReadyCallback` + the first retry call, `new_var = 0` | no: style device, not a match |
| 1 | `Cd_state_read_chunks` | `261216-183301-50c309` (prep `261216-182816-115fad`) | 1,954 (2,225 by diff.py) | a dead statement `new_var = &rec[3];` between `case` labels, used for `rec[3]` | no: style device; work on this function stopped (every cell worse) |
| 2 | `Cd_read_buffer_start` | `261216-192853-4a24b0` (seeded from run 1's best) | 420 (420): no gain in 265,464 iterations; ended by its 1,800 s cap (exit -9 -> job exit 2) | - | no |

## Next

- `Cd_read_buffer_start` reaches 4 lines at the exact size only through `absolute_externs` for the file. A ruling that lifts
  F032-Q1 (b) for this file would make it a near-match worth a permuter pass; without it, the rebuild cannot be expressed.
- `Cd_state_read_chunks`: no cell helps; its 181 lines are register allocation and scheduling spread over 3 KiB, not this mechanism.
