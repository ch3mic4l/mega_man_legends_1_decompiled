# m7-tablesweep1: handlers typed unlike their table's call, tree-wide

Task m7-tablesweep1 (lane 4, 2026-10-25). A function called through a pointer type unlike its definition is undefined on the PC build (x86-64) even when the PS1 bytes match. `tools/tablecheck.py` lists every C handler whose definition type differs from the type its dispatch table is called through.

## Census before the sweep (base 29bda9503)

`tablecheck.py --unit U` over all 44 built overlay units (12 shl, 31 stage, support; `st18`, the 11 other shl units and `support` were already clean). **31 units, 571 handlers, 631 findings** (a handler in two tables is two findings). Kind: every finding is "handler typed unlike the table" (`by_handler`); **no finding is a call through an incompatible typedef** (0): the call types (`ObjCall`, `StgFn`, the title-controller and effect-record function types) were consistent per table, and no handler was reached through two tables of different call types, so the handlers are what drifted and the sweep retypes only handlers.

| unit | handlers | findings |
|---|---:|---:|
| shl_09 | 3 | 3 |
| st00 | 20 | 20 |
| st01 | 5 | 5 |
| st02 | 11 | 11 |
| st03 | 12 | 12 |
| st04 | 15 | 25 |
| st05 | 72 | 85 |
| st06 | 28 | 38 |
| st07 | 20 | 21 |
| st08 | 21 | 24 |
| st09 | 13 | 13 |
| st0a | 15 | 15 |
| st0b | 30 | 32 |
| st0c | 14 | 15 |
| st0d | 13 | 15 |
| st0e | 29 | 29 |
| st0f | 5 | 7 |
| st10 | 18 | 21 |
| st11 | 16 | 16 |
| st12 | 11 | 11 |
| st13 | 32 | 32 |
| st14 | 27 | 27 |
| st15 | 2 | 2 |
| st16 | 4 | 4 |
| st17 | 20 | 20 |
| st19 | 36 | 38 |
| st1a | 51 | 51 |
| st1b | 11 | 21 |
| st1c | 5 | 6 |
| st1d | 10 | 10 |
| st1e | 2 | 2 |
| **total** | **571** | **631** |

By type (handlers; definition -> the type the table's call passes):

| definition | call type | handlers |
|---|---|---:|
| `void (StgRec *)` | `void (ObjHdr *)` | 193 |
| `void (u8 *)` | `void (StgRec *)` | 158 |
| `void (void)` | `void (StgRec *)` | 58 |
| `void (StgRec *)` | `void (StgFx *)` | 31 |
| `void (StgFx *)` | `void (ObjHdr *)` | 26 |
| `void (StgHdlRec *)` | `void (TitleCtl *)` | 24 |
| `void (StgFx *)` | `void (StgRec *)` | 14 |
| `void (StgRec *)` | `void (TitleCtl *)` | 11 |
| `void (TitleCtl *)` | `void (StgHdlRec *)` | 10 |
| `void (void)` | `void (TitleCtl *)` | 9 |
| `void (void)` | `void (StgHdlRec *)` | 7 |
| `void (void)` | `void (StgFx *)` | 7 |
| `void (StgRec *)` | `void (StgHdlRec *)` | 7 |
| `void (StgRec *)` | `void (u8 *)` | 6 |
| `void (u8 *)` | `void (StgFx *)` | 2 |
| `void (u8 *, u8 *)` | `void (StgRec *, s32)` | 2 |
| `void (u8 *, u8 *)` | `void (StgRec *, StgPos *)` | 2 |
| `void (StgAnim *)` | `void (ObjHdr *)` | 1 |
| `void (u8 *)` | `void (ObjHdr *)` | 1 |
| `void (StgRec *)` | `void (StgRec *, u32)` | 1 |
| `void (void)` | `void (ObjHdr *)` | 1 |

## The sweep (m7-tablesweep1 r1)

One commit per unit (31, smallest first, `[UNIT] N handlers: take the type their table's call passes`), `make check` byte-identical on each,
`tablecheck --unit U` clean, `extentlint`/`xdeclcheck` clean on each commit. **After: 44 units, 8,232 C functions in tables or records, 0 mismatches**
(`tablecheck.py` over every unit). `tablecheck.py --range 29bda9503 HEAD` (the new mode, below) is clean over the 31 touched units.
No function went FUNCTIONAL and none gets a hard row: every handler found a typed form that matches.

**Forms.** A handler is retyped to the type its table is called through (`ObjHdr *` for main's object loops, `StgRec *`, `StgFx *`,
`StgHdlRec *`, `TitleCtl *`, `StgPos *`/`s32` for the two-argument ones), in its definition and in every declaration of its unit's files
and `include/ovl/<unit>*.h`:
1. **Alias local** (the repo's handler form, used for all but the ones of 2.): `void f(NEW *h) { OLD *arg0 = (OLD *)h; ... }`. The 82 handlers
   that had no parameter (`void f(void)`) just gain the call's parameter, unread; an unread old parameter (st06 `func_80101A38`, st07
   `func_801007E0`, `func_80100CCC`) is retyped in place, no local (devicelint D6).
2. **Cast at each use** (about 65 handlers, 11 %): where the alias local moved a register allocation (the argument copy hoisted or the
   frame 4-8 B shorter; found with `tools/diff.py` after the alias build), the parameter is `NEW *h` and every use reads `((OLD *)h)->f` (or
   `(u8 *)h`); this matched in every case. `func_8011266C` (st1d) was the first (80 B vs 84 B with the alias).
3. A handler whose second argument is an address held in an `s32`/`u32` (st0b `func_8010A70C`, `func_8010A834`) views it with
   `PS1_P(StgSpark, h1)` (C1), not a cast from the integer (pc-check: int-to-pointer-cast).
A direct call of a retyped handler with the old pointer type (st05 `func_80107E08` calls `func_8010D400` with a `StgRec *`) takes an
explicit cast; it was the only one cc1 warned about.

**Found on the way.** The functions are in the range, so the lints reached older code in them and the sweep fixed it in two follow-up commits:
extentlint (3 `Player_work` byte views in st05 as `PL_WORK` fields, 1 field view past `state`, 1 `PS1-layout` tag), devicelint D6 (3 dead alias
locals: the argument was never read), formlint (11 PLAIN MATCHES applied, 8 NEEDED sites commented with formlint's figures, st05/st11/st19/st1a).

**Not covered.** `tablecheck --verbose` still lists 87 tables (340 C functions) as unresolved: dispatch that is asm or scene-script driven,
or an address expression the tool does not model. Their handlers are unchecked; that is the next tablecheck extension, not a sweep.

## tablecheck --range (addendum 1)

`tools/tablecheck.py --range BASE [HEAD]`: every function whose column-0 definition in a `src/ovl/<unit>/*.c` or `src/main/*.c` file is new
or differs from the one at BASE (any tier; HEAD omitted: the working tree, untracked files included) is checked as handler and as caller
(`--funcs` semantics, so a converted dispatcher and its inner dispatches are covered), in the changed units, or in every unit when a main
function changed. One line per mismatch; exit 1 on any, 0 otherwise, 2 on a git or setup error. It reads the built ELFs: build HEAD first. About
1.5 s per unit. Tests: `tests/test_tablecheck.py` (clean range, changed handler of another type with a pre-existing mismatch outside the range,
new dispatcher through another type, empty range, working tree, errors, the definition scanner). Row in `docs/commands.md`. `docs/lane-rules.md`
is left to the orchestrator.
