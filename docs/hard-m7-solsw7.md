# m7-solsw7 r1: FUNCTIONAL-to-MATCHING retries

Base: `b056cb15b667d0ba5f2f517f49cdfecf55a4fe3e`, branch `solsw7`.
Only the sixteen pool definitions in `src/main/game_800203A8.c` are eligible.
The unit uses the configured `-G32`; no compiler settings change. No permuter,
farm test, or local PC function test is used. Nonmatching drafts are restored.

## Initial measurements

All sixteen were measured before edits using `tools/diff.py FUNC --nonmatching`.
Expected objects were generated with `make expected`. Sandboxed legacy cc1
produces no assembly (MASPSX reports `FileNotFoundError: '-G32'`); authorized
outside-sandbox measurements succeed. Draft measurements add `--by-name` to
avoid stale linked-ELF address effects. Figures include relocation-only lines;
fewer lines or a lower score does not constitute MATCHING. Sizes are compiled /
expected symbol extents.

| Function (closest first) | Lines | C / expected B | Score |
|---|---:|---:|---:|
| `func_800267AC` | 22 | 416 / 416 | 683 |
| `func_8002786C` | 38 | 884 / 884 | 476 |
| `func_80027678` | 43 | 500 / 500 | 434 |
| `func_80027D94` | 65 | 452 / 484 | 4065 |
| `func_80027BE0` | 70 | 396 / 436 | 4720 |
| `func_80028DE0` | 79 | 364 / 432 | 7797 |
| `func_80027F78` | 118 | 864 / 932 | 5205 |
| `func_800289A0` | 133 | 1076 / 1088 | 6233 |
| `func_8002A6E8` | 137 | 1128 / 1152 | 3561 |
| `func_800272D0` | 141 | 908 / 936 | 6115 |
| `func_80029608` | 147 | 1052 / 1072 | 4417 |
| `func_80026B04` | 199 | 2000 / 1988 | 7087 |
| `func_8002AEE4` | 217 | 864 / 996 | 14714 |
| `func_8002C0C4` | 279 | 1656 / 1744 | 7960 |
| `func_80029C18` | 282 | 1480 / 1344 | 19601 |
| `func_8002B644` | 326 | 1728 / 1796 | 9390 |

`tools/families.py --json` finds two pool families: `func_800267AC` with
out-of-pool `func_80024BAC`, and `func_80026B04` with out-of-pool
`func_80023EA8`. Neither foreign definition is edited.

## func_800267AC

Prior forms: `hard-m7-mainfourth1.md`, `hard-m7-mainretry3.md`,
`hard-m7-lane6.md` and the `mainrule1` census. New combinations use the
2026-11-01/03 named-mask ruling and the existing real `Tail` sub-record:

- Const address mask: unchanged 22 lines / score 683 / 416 B.
- Non-const address mask: 15 / 708 / 416 B; mask and group bound now get the
  expected saved registers, but callback word and prologue still differ.
- Also name the occupancy mask: 16 / 258 / 416 B (lowest score). A const
  occupancy mask folds back to 15 / 708.
- Reuse the dead raw model word for the callback word (11-02 local reuse):
  24 / 963 / 424 B, or 24 / 513 with both masks.
- Explicit typed callback pointer and signed packed word: no improvement on
  their mask bases (16 / 258 and 15 / 708).
- Address-mask declaration after table setup: 20 / 999. Named callback data
  address: ties 16 / 258.
- Group bound before the occupancy branch: 10 / 405 / 416 B (fewest lines).
  The empty-group advance becomes a bound-pointer move; callback load and
  prologue remain different.

No exact match. Original FUNCTIONAL body and existing fixture retained.

## Frame-only candidates audited in ranking order

`func_8002786C`: 38 / 476 / 884 B. The 16-byte gap below the result vector
is still absent from C. `hard-m7-mainrule1.md` r2 explicitly found that
`func_800534E0` does not establish the complete required layout. The 11-02/03
single-sibling rule does not permit combining several siblings' slots.
No padding experiment repeated; unchanged, no fresh C form tried.

`func_80027678`: 43 / 434 / 500 B. Original frame 0x28 versus C's 0x20, plus
absolute timer-address materialization. Typed-player, inline-OT, combined-guard,
literal-address and padding forms are already in `hard-m7-mainretry4.md`,
`hard-m7-mainretry5.md`, `hard-m7-mainuntried2.md`. Early-address arithmetic
across draw calls is not the new early-memory-load ruling. No fresh C form.

## func_80027D94

Prior forms: `hard-m7-mainsecond2.md`, `hard-m7-mainretry4.md`,
`hard-m7-mainretry5.md`, `hard-m7-maintwelfth1.md`, `mainrule1`.
New named loop constants and genuine nested primitive-body experiments:

- Const link mask and packet length: 65 / 4065 / 452 B (baseline).
- Non-const named constants at entry: 54 / 3610 / 460 B.
- Primitive cursor initialized before initial projection: 65 / 3640 / 456 B;
  direct base-plus-offset GTE stores with it: 62 / 3225 / 448 B.
- Constants scoped after initial projection: 55 / 2595 / 460 B.
- Original GTE command spacing with that setup: 51 / 2195 / 476 B.
- Direct projection byte offsets plus that setup: 44 / 1985 / 464 B.
- Complete local packet/record types with a nested colour/coordinate body,
  used through distinct rgb0/rgb1 fields (typed-sub-record ruling):
  33 / 1860 / 472 B. Primitive/index/body cursors, prologue registers and
  alias-sensitive bias reload still differ; no overlapping address-only view.

No exact match; original FUNCTIONAL definition and fixture retained.

## func_80027BE0

Same prior mesh logs as the quad. New const link-mask/packet-length locals
leave 70 / 4720 / 396 B unchanged. Non-const named locals: 61 / 4100 / 404 B.
A complete nested primitive-body form with original GTE spacing and scoped
constants gives 54 / 3200 / 416 B. Add the original loop's named third-index
mask and direct byte-offset projection: 49 / 2460 / 420 B. This follows the
named-mask and two-distinct-field sub-record rulings. Cursor/register and
bias-reload differences remain. No exact match; original body/fixture retained.
