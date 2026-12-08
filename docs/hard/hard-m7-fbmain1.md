# fbmain1 (m7-fbmain1): main Map_walk_models_mode01 / Map_walk_models_mode23 (F035 / F036), the prologue's constant loads

BASE `9c1bb57304` (Step 0 found mml1-1.0 already merged). Coder: Claude Opus 5.5, 2026-12-08. Levers from the read-only prep note
`~/.cache/mml-tmp/fburn/levers-F035-F036.md` (L1, L3, L4, L5, L6; L2, the parked 0x7FFFFFFF local, out of scope: it needs a ruling).
"Lines" is the `tools/diff.py --nonmatching` count of the body linked in its unit, score after the slash. Every build and comparison
ran in MJS, on an off-branch scratch commit that holds every form behind one selector (`#define FBM N`) and a scratch driver that
sets it, links `main.elf` and diffs both walks; nothing of that tree is on the branch.

## L5: the table extern and `ModelFn` at file scope

`01af03405d`: `extern u32 Model_draw_mode_handlers[]` and `typedef void ModelFn(u8 *data, s32 depth)` moved out of F035's
`#ifdef NON_MATCHING` block to file scope above it (kept in the C file: `ModelFn` has no other user, and `include/gamehelpers.h` is
read by every main unit). Either walk now builds alone (the permuter's start file, a one-function in-place build).
`make check` at `01af03405d`: green (MJS `261208-045551-c2b7e4`, disc matches SLUS-00603; the hook's own form again as
`261208-060733-369bf0`).

## The forms measured (both copies, every value the same verdict for F035 and F036)

Grid 1, MJS `261208-053505-454341` (scratch `d67f99191d`; two earlier submits `261208-050047-cb587b` (no `make expected`) and
`261208-052600-64bbc5` (a scratch edit of mine dropped F036's `spad` line) measured nothing). Baseline at BASE: **12 lines, score 570**
(the committed comment said 430; this pass's measurement in the same driver is 570). `handlers` = `u32 *handlers =
Model_draw_mode_handlers;` declared between the mask and the record pointer (L1).

| FBM | Form | Lines / score |
|---|---|---|
| 0 | committed body (BASE) | 12 / 570 |
| 1 | L1, row before the `&=` | 14 / 703 |
| 2 | **L1, `&=` before the row** (`fns = &handlers[mode * 4]`) | **9 / 115** |
| 3 | L1, `fns = handlers + mode * 4`, row first | 14 / 703 |
| 4 | L1+L4, `fns = mode * 4 + handlers`, row first | 14 / 703 |
| 5 | L1+L4, `fns = mode * 4 + handlers`, `&=` first | 9 / 115 |
| 6 | L1+L4, `mode *= 4; fns = &handlers[mode]`, row first | 14 / 703 |
| 7 | L1, `fns` as the declaration initialiser after rec | 14 / 703 |
| 8 | L1, typed rows `u32 (*handlers)[4]` (extern `[][4]`), row first | 14 / 703 |
| 9 | the same, `&=` first | 9 / 115 |
| 10 | typed rows, no local (`fns = Model_draw_mode_handlers[mode]`) | 12 / 570 |
| 11 | L3(b) alone: `u32 first = bits[0] & 0x7FFFFFFF;` after `bits`, `bits[0] = first;` after the row | 14 / 523 |
| 12 | **L1+L3(b)**, store after the row | **11 / 68** |
| 13 | L1+L3(b), store before the row | 11 / 68 |
| 14 | L1+L3(c) (all set-up as statements, `first` read first) | 11 / 68 |
| 15 | L3(c) alone | 14 / 523 |
| 16 | L1+L3(c), store before the row | 11 / 68 |
| 17 | L1+L6 (`end` initialiser after rec), row first | 14 / 703 |
| 18 | L1+L6, `&=` first | 9 / 115 |
| 19 | L1+L3(b)+L6 | 11 / 68 |
| 20 | L1 with `handlers` declared before the mask | 14 / 703 |
| 21 | L1, `&=`, then `end`, then the row | 9 / 115 |
| 22 | L1+L3(b), store after `end` | 11 / 68 |

What the two best leave (most of each count is the `%lo` and jump-target address noise of the nonmatching layout, 4 bytes off):
- **FBM 2 (L1, 9 / 115):** exactly the predicted residue: the mask's `lui/ori s6` comes before `lui/ori v1, 0x7FFFFFFF` (the original
  has them the other way round, with `sw s6` between). The table's address is now ahead of the record pointer and the `sll`/`addu s7,
  a1, v0` are the original's.
- **FBM 12 (L1+L3(b), 11 / 68):** every instruction is in the original's order (the split read puts 0x7FFFFFFF ahead of the mask), but
  the register allocator swaps two saved registers: the mask is in s5 and the group end (`rec + 32`) in s6, where the original has s6
  and s5 (four instructions and two saves).

Grid 2, MJS `261208-055523-2cc752` (scratch `c43c48deff`): eleven variants of FBM 12 aimed at the s5/s6 swap: `group_end` declared at
function scope (first, after the set-up, beside `word`), `word` at function scope, `first` as `s32`, `end`/`fns`/`rec` declaration
orders, `group_end = &rec[32]`. **All 11 / 68**: no declaration order or scope moves the allocation.

Not measured: L2 (the parked 0x7FFFFFFF local; out of scope, needs a ruling).

## Result

Committed FBM 2 on both copies (`0062fb8b21`, FUNCTIONAL 12 -> 9 lines): L1 is the allowed [M14] form (a one-use pointer local set
once from a global, its address in its own register in the asm, no call before its use), and it has the fewest lines. FBM 12 is
nearer in substance (a register-only residue) but has more lines, and its split read-then-store (`first`) has no reason in the logic
beyond the order, so it would need a ruling before any promotion ([M1] "a statement order nothing in the logic explains"; it is not
[M15]'s carry temp, since no store lies between the read and the store). It is the start the permuter should get.

## Permuter (step 3)

Run in the fix round m7-fbmain1fix1 r1 (2026-12-08, revision `71a6958546`, the committed FBM 2 body), through the host MJS caller
`tools/permute.sh FUNC --unit main/game_800203A8 --time 30m --cores 8 --detach` (portable search, 1800 s each). The FBM 12 seeds are the
preparation's own `package/base.c` with only the prologue changed to the FBM 12 form (`u32 first = bits[0] & 0x7FFFFFFF;` after
`bits`, `bits[0] = first;` between `fns` and `end`), passed with `--seed`. Every preparation reported the committed body's linked
comparison: full-unit 9 differing lines (score 115), single-function 6 lines (score 100).

| function | start | preparation MJS | search MJS | start score | best score | best output's change |
|---|---|---|---|---|---|---|
| Map_walk_models_mode01 | committed (FBM 2) | `261208-081925-c32b95` | `261208-082555-27d63f` | 3339 | 2756 | `bits = group_end;` and `while (rec < bits)`: reuses `bits` as the group bound (clobbers the bitmap pointer; wrong behaviour) |
| Map_walk_models_mode23 | committed (FBM 2) | `261208-081928-99f1c0` | `261208-082604-65cb5a` | 3339 | 2896 | `tail` left unset, reads through `(&rec->tail)`, and a dead `if (group_end) ... else` branch around the bit step |
| Map_walk_models_mode01 | FBM 12 seed | `261208-082642-dd8477` | `261208-083227-7f586b` | 3107 | 2656 | the same `bits = group_end;` reuse as above |
| Map_walk_models_mode23 | FBM 12 seed | `261208-082651-c76c25` | `261208-083235-0b56fd` | 3107 | 2837 | `end = group_end;` and `while (rec < end)`: reuses `end` (clobbers the table end; wrong behaviour) |

Outcome: **no hit** (no score 0); none is a candidate form and none was linked. Three best outputs change the walk's behaviour (`Map_walk_models_mode01` committed and FBM 12 seed clobber `bits`; `Map_walk_models_mode23` FBM 12 seed clobbers `end`), while the fourth (`Map_walk_models_mode23` committed) only fails to match with rejected form changes (unset `tail`, `(&rec->tail)` reads, and a dead `if (group_end) ... else` branch).
The FBM 12 seed starts lower (3107 against 3339) and ends lower, consistent with its register-only residue. Both walks stay
FUNCTIONAL at FBM 2 (9 lines); FBM12-Q1 (the ruling on FBM 12's split read-then-store) stays open. Retained results:
`build/us/permute/Map_walk_models_mode{01,23}/mjs-<search id>/` (gitignored).
