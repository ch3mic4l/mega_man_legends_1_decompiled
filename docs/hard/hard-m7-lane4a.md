# m7-lane4a (lane 4, r1, 2026-10-23): main's remaining `INCLUDE_ASM` functions

Eight functions reached MATCHING and the task's cap was met, so the four `next.py --segment main` leaders with an existing hard note were **not attempted again**: none of
them had a new idea behind it. They stay as the earlier notes left them.

## Converted (MATCHING)

| Function | Unit | Form that matched |
|---|---|---|
| `func_8003ACF4` (now `Stage_idx_set_node`), `func_8003786C`, `func_80037C14` | `game_80037534.c` | the literal-address `((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[n].field` form of swfix16 (m7-lane4m2 had them as "lui/addu operand order" near misses); `func_80037C14` needs a positive `if (idx <= 0x7FFF)` with the trailing `return -1` for the delay-slot `li`, and the `& 0xFFFF` mask on the parameter |
| `func_8002F998`, `func_8002D4B8`, `func_8002D2DC` | `game_8002D004.c` | plain typed C (swfix8 had listed them "not attempted") |
| `func_8002DD68`, `func_8002DD1C` | `game_8002D004.c` | the unaligned copy: the word(s) read into scalars, stored to a stack struct, then copied as a byte-aligned struct (`lwl/lwr/swl/swr`); a `Row8 t = tbl[i]` struct assignment allocates the frame before the loads (score 60) |

## Not attempted (hard notes stand)

- `func_8001DD88` (`game_8001DD88.c`, `-G32` block): its stream-pointer load and store want two `%hi` computations; `docs/hard/hard-m7-swfix9.md`, `docs/compiler.md` (D1 amendment of 2026-10-21).
- `func_80017668`: loads `$sp` from the word at 0x80098B68; C has no way to write the stack pointer; `docs/hard/hard-m7-swfix8.md`.
- `func_800177F8` (`game_80017618.c`, `-G0`): best 5 differing lines; `docs/hard/hard-m7-swfix8.md`.
- `func_8003354C` (`actor_anim.c`): matches with a typed record, but overlay prototypes declare it `void func_800335...` and the conversion is held; `docs/hard/hard-m7-swfix9.md`.

## Tool notes

- `tools/extentlint.py` named by the task does not exist in this tree (nor in `~/MML1`): the range check for it could not be run.
