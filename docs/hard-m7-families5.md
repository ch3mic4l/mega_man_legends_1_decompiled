# hard.md continued: m7-families5

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families5 (lane 3): the sweep stops FUNCTIONAL, then the families not tried yet

Base `38f6f0ec` (lane3 `90eb8cd4` with master `717f92b1` merged: master did not yet have lane 3's tip when the task started, and the sweep74/75 docs and the shared functests live on master).

### 1. The 700 B spawn-row walker (the stage 14 stop): FUNCTIONAL

`st0e:func_8010C968` = `st13:func_80108090` = `st14:func_80104058` (the normalised splits are identical, 175 lines each). One C body, `Stg_row_spawn_walk` in `include/ovl/stgrowspawn.h`
(a `static inline` under `NON_MATCHING`), called by one FUNCTIONAL wrapper per copy; the PS1 side stays `INCLUDE_ASM`. The honest form is the families4 form (708 vs 700 B, `docs/hard-m7-families4.md`):
the target keeps `skip` in `s2` and the row pointer in `s1`, and the 0xE0 arm sits after the 0x60 arm's tail. What the asm does that the first reading missed: `skip` (`s2`) is cleared by **every row of
another kind than 0x20** and is *not* cleared by a 0x20 row, so a 0x20 row after a skipped row (of either kind) is skipped too; the functest has that as a literal row pair and a model-only control.

Functest `src/pc/functest/st13_func_80108090.c` (one test for the three units): an asm model run over the same 2 MiB image (the real pool allocators and `func_8001DCD0`, the flag query `func_8001DA58` a recording double
that answers from the image's flag table), 400 seeded scenes per unit (flag table, the three pools' in-use words, 1 to 7 rows), a literal scene of nine rows (the expected fields as numbers, the flag queries in order, no stray store
outside the used slots), 14 model-only controls (each differs on at least 18 cases) and 26 hand mutants of the C, **all caught**: the 0x35 sub-kind, `skip` cleared at every row, the 0x20 flag read from `f30`, the two selectors
swapped, the 0x60C clear left out or asked as 0x60D, the word +0x1C from the wrong halfword, the byte 7 shifted by 3, the end test `f00 > 0`, the 0xE0 halfwords swapped, the 0x20 object from the 0x60 pool, the word +0x18 from the
wrong halfword, a negated query, the selector 3 for 2, the other kinds keeping `skip`, the 0x60 arm setting `skip`, a wrong byte in each object, the 0xE0 record without its first byte, the 0x35 test without its sub-kind.
(An equivalent mutant exists and is not counted: sign-extending or zero-extending the halfword before `<< 16` gives the same word.)
