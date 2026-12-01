# hard.md continued: m7-families13

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families13 (lane 3): the typedef-copy bug of family_apply, the 956 B family, the 836 B family left

Range base: the merge of `master` into `lane3` (`7524ecd24`; `make check` byte-identical).

### Done

| Item | Result | Commit |
|---|---|---|
| `tools/family_apply.py` copied the next function's text when a typedef or prototype sat between (root cause: the `TYPE_BLOCK` regex ran a one-line struct typedef on to the next `} Name;`) | fixed (a one-line typedef is a block of its own; block bodies need indented or `#` lines), checked by fuzzing `type_blocks` over every `src/**` file; a type the copy's file defines below the copy is now a `TYPE` warning; 4 tests | `b9e198af5`, `fcc9445aa` |
| the 956 B family (`st0b:func_80112004`, copy `st0d:func_80104444`) | MATCHING in both; `StgAimRec` / `StgAimSrc` are the shared definitions (st0b's, moved above the function), `func_801123C0` / `func_80104800` divide by `(s16)f04`; `HIT_DAMAGE_MASK` acknowledged in `config/pc_lint_acknowledged.yaml`; formlint, extentlint, xdeclcheck clean | `ad05e5f26`, `3e986bf50`, `52c06e241`, `d4a1f4cd5`, `0924b370a` |
| naming pass of the 956 B family | parameters `rec` / `aim`, locals `entry` / `first`, names kept (`docs/naming.md`) | `adbd91872` |

### Left: the 836 B family (`st00:func_8011085C`, copy `st09:func_80114A18`), 5 differing lines

The function is the three-state step of a stage object that was close to `st00:func_80110BA0`: state 0 saves the player's position (an 8-byte copy, lwl/lwr) and the 16 bytes at `D_800B51CC` (Player_work + 0x1C), turns the player toward the object with `func_80031198`, derives a 1/32 step toward the player, restores the player, and starts a 0x15 countdown in the tail at +0xBC (`StgTail114D5C`, moved above the function); state 1 steps the position by the deltas for the countdown and tests `func_8004B414` / the hit word; state 2 spawns an effect and clears the flags. The C is a small variation of `func_80110BA0`.

Found by hand (each a step from 142 differing lines to 5, in this order), kept as the form to start from:

- the `func_8002FEA4(pl, 0, 0, +-0x800)` call is **two calls**, one in each arm of `if (arg0->f0E & 0x40)` (the single call with a conditional argument or an `int side` set in the arms gives 848 B and straight-line `li`; gcc's cross-jumping joins the two calls into the one `jal` of the target, and the arms are what keep the later `lui`s from being hoisted into saved registers: 142 -> 73 lines);
- the two positions passed to `func_80031198` are **pointer locals** assigned inside case 0 (`plpos = (SVECTOR *)&pl->pos`, `mypos = (SVECTOR *)&arg0->pos`), not recomputed at each use (73 -> 76 lines, but the right registers for them);
- the first read of the player's heading is `*(u16 *)(D_800B51B0 + 0x56)` (a constant address of its own), **not** `D_800B5206[0]`: with the symbol, gcc's cse keeps the symbol's address in a saved register for the later store `D_800B5206[0] = func_80031198(...)` (76 -> 38 lines);
- `mypos` and the effect pointer `fx` are **one variable** (`StgFx *mypos`, cast at the two `func_80031198` calls and reused for `Pool_take_class80_object()`'s result in case 2): that gives the target's register assignment (s1 for it, s2 the player, s3 the tail) (38 -> 12 lines);
- `PL_WORK *pl = (PL_WORK *)D_800B51B0;` is declared **after** `tail`, `plpos`, `mypos`, `rot` (the farm permuter's find, 12 -> 5 lines).

What is left: the prologue's `sw s3` / `sw s2` order is right, but the two `addiu` for the pointers come in the other order (target: `addiu s4,s2,0x14` then `move a0,s4` then `addiu s1,s0,0x14`; ours: `s1` first). Statement order of the three assignments (all six orders, also at the very top of case 0, inside the call's argument list), declaration order (all 120 orders of the first five locals) and an `if/else` side variable do not move it. Four farm permuter runs (25 + 30 + 30 + 20 minutes, 16 cores, 300-380k iterations each) found nothing below 70 (their best results are devices: an `if (arg0->state)` that is always true with the rest of case 0 written twice, and a read of `mypos` before it is set, neither acceptable). The 5-line form is not committed (`INCLUDE_ASM` stays). The copy `st09:func_80114A18` waits on it (`tools/family_apply.py st00:func_8011085C`).

Next ideas: a different RTL for `plpos` (the member address through `PL_WORK` as a macro-free `&pl->pos` of a local `PL_WORK *` copy of the pointer), or a union of the two pointer locals; the order of the two `addiu` is the scheduler's tie-break, so anything that changes which pseudo is created first (an extra use of `plpos` before the call) is worth one more permuter run.
