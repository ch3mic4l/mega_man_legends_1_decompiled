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
`Contact_carry_position` does not establish the complete required layout. The 11-02/03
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

## func_80028DE0

Prior attempts: `hard-m7-farmhits26.md`, `hard-m7-mainuntried1.md`,
`hard-m7-mainretry3.md`, `mainrule1`. The old empty do/while wrapper and
literal timer pointer are not repeated. New independent field-read ordering
(11-02): stage snapshot before flags, with the original signed flag byte,
76 / 7022 / 364 B. Complete stage arms with duplicate eligibility tests
(11-02 arm-duplication ruling): 29 / 1915 / 436 B. Timer address, loop and
prologue still differ. Original 79 / 7797 / 364 B body restored.

## func_80027F78

Prior: `hard-m7-mainuntried3.md`, `hard-m7-mainretry4.md`,
`hard-m7-mainretry5.md`, `mainrule1`. Reload the selected big-table slot once
per link pair (the original reloads the scratchpad buffer selector on each
iteration, so this is data-dependent rather than invariant recomputation):
97 / 3855 / 916 B. Also reuse the dead projected depth local as the small-table
origin (11-02 reuse ruling): 90 / 3030 / 928 B. Original body restored.

A further direct audit confirms an existing defined-C barrier: the original
stores the three position halves at sp+0x10/+0x12/+0x14 and then LWC2 reads the
word at sp+0x14, including its unwritten high half at sp+0x16. C initializes
that fourth half. The original also consumes the raw return of func_8005EBC4,
whose honest shared s16 prototype requires the C's sign extension; retyping it
was already refused in mainuntried3. Neither is solved by the new pointer rule.

## func_800289A0

Prior: `hard-m7-mainbig3.md`, `hard-m7-mainbig5.md`,
`hard-m7-maintwelfth1.md`, `hard-m7-lane6.md`, `mainrule1`.
A complete typed 12-byte face (four UV halves and an index word), read through
both fields, leaves 133 / 6233 / 1076 B unchanged. Precompute the header's
CLUT/tpage portions as data-derived locals: 135 / 7487 / 1056 B, also with
that typed face. Named-constant forms already logged in the older family
studies are not rerun. Original body restored; no exact match.

## func_8002A6E8

Prior: `hard-m7-mainsixth1.md`, `hard-m7-maintwelfth1.md`,
`hard-m7-mainbig5.md`, `hard-m7-lane6.md`, `mainrule1`.
Use the existing real ModelHead for the multiple header fields (11-03 typed
record ruling): 135 / 3301 / 1128 B. A complete 12-byte face with UV and index
arrays alone ties 137 / 3561 / 1128 B; combining both views ties the header
result. Older named-mask/length forms are already exhaustively logged in
mainsixth1; no failed form is repeated. Original body restored.

## func_800272D0

Prior: `hard-m7-mainretry5.md`, `hard-m7-mainbig4.md`,
`hard-m7-maintwelfth1.md`, `hard-m7-mainretry4.md`, `mainrule1`.
Use signed bounded phase/ring counters: 137 / 6085 / 908 B. Use the real
POLY_FT4 packet fields: same result, with or without those counters. Use the
standard addPrim link on that typed packet: 131 / 6054 / 908 B. No narrow
counter, fake local, or reordered memory operation. Original body restored;
projection/UV registers and branch organization remain.

## func_80029608

Prior: `hard-m7-mainsixth1.md`, `hard-m7-maintwelfth1.md`,
`hard-m7-mainbig3.md`, `hard-m7-mainbig5.md`, `hard-m7-lane6.md`, `mainrule1`.
The corresponding complete typed face (UV plus indices) leaves
147 / 4417 / 1052 B unchanged. Precomputed CLUT/tpage data portions, with or
without that face: 146 / 5623 / 1032 B, a worse score and size. Original body
restored; old failed parked-constant variants not repeated.

## func_80026B04 (audit only)

The current implementation is the defined scratchpad-backed QuadWork form,
not the old uninitialized automatic-vector draft. `hard-m7-mainbig3.md` is the
relevant current blocker: the original follows a chain head of 1 through
projection/culling and may then load through address 1 or hand split slot 1
to func_8002466C; C retains its safe guard at those two boundaries. The new
mask, load and pointer rulings do not remove it. Measured 199 / 7087 / 2000 B;
no fresh body tried. Its identical-assembly sibling func_80023EA8 is outside
this pool and is not touched.

## func_8002AEE4

Prior: `hard-m7-mainretry5.md`, `hard-m7-maintwelfth1.md`,
`hard-m7-mainbig4.md`, `hard-m7-mainretry4.md`, `mainrule1`.
Starting from the latest safe snapshot loops, spell out each fixed three/four
vertex copy, preserving both source-word reads before either scratch write:
229 / 14534 / 1240 B. Memory-form GTE clip/depth results and original command
spacing: 225 / 12168 / 1296 B. Add the real typed ModelHead:
225 / 12359 / 1296 B. None matches; original 217 / 14714 / 864 B body restored.

## func_80029C18

Prior: `hard-m7-mainsixth1.md`, `hard-m7-mainbig5.md`,
`hard-m7-lane6.md`, `mainrule1`. Defined low-word products, masked variable
shifts and bounded signed doubling: 268 / 19891 / 1488 B (worse score than
282 / 19601 / 1480 B baseline). Grouped original rotation/translation/identity
and MAC-store GTE interfaces with that arithmetic: 200 / 10911 / 1344 B.
A complete 20-byte input record, including a genuine eight-byte point/clut
sub-record used through several fields, gives 200 / 11055 / 1344 B.
No padding initialization is removed. Original body restored; prologue,
vector/primitive registers and stores remain different.

## func_8002C0C4 and func_8002B644

Prior: `hard-m7-maintwentyfourth1.md`, `hard-m7-mainbig5.md`,
`hard-m7-lane6.md`, `hard-ptrorder.md`, `mainrule1`. Apply complete typed
ModelHead and twelve-byte UV/index face records independently and together.
C0C4 stays at 279 / 7960 / 1656 B for all three forms. B644's header view gives
299 / 8350 / 1728 B; the face alone ties 326 / 9390 / 1728 B; both tie the
header result. These are real multi-field records under the typed-pointer
ruling, with existing shader/index semantics preserved. Old failed constant
forms are not rerun. Original bodies and both fixtures retained.

## Final func_800267AC follow-up

The dead scalar mode parameter is fully consumed by callback-table setup;
reusing its storage for the later packed callback word gives 12 / 693 with the
address mask, 14 / 243 with both masks, and 7 / 390 with the unconditional
group bound (all 416 B). A separate named global `mode_table` pointer, used
once without any intervening call (11-02 pointer-local ruling), improves the
last form to **3 / 210 / 416 B**. Two lines are relocation-only; the one real
difference is C's empty-group advance copying the already computed bound,
where the original recomputes the record-pointer increment.

Keeping the group bound inside the occupied arm gives **10 / 63 / 416 B**
with the separate table base (lowest score): only the mask and bound saved
registers remain swapped, apart from relocation lines. A const table-base
pointer folds back to 7 / 390. Reversing the occupancy arms gives 20 / 953 /
412 B. Moving the bound declaration to the outer scope, using a signed address
mask, naming the callback choice, explicitly masking the reused value, or
assigning the table row after the initial bitmap clear each ties 10 / 63.
Moving the table base after the masks or record load also ties 10 / 63;
putting the address mask after the table row gives 18 / 838. A bound initialized
from the cursor then incremented by 32 ties 10 / 63. No new operation that
cancels, artificial lifetime, padding, empty block, or volatile local is used.
All drafts are restored; no exact match, no promotion, no permuter.

Nonblocking ruling question for the orchestrator: does the 11-02 dead-local
reuse ruling also cover a fully consumed scalar parameter reused with a
neutral name? The near forms above do that. No exact-match or promotion claim
rests on the answer.

## Completion

Conversions stopped at 21:09 PST on 2026-11-03, before the 22:20 cutoff.
All sixteen functions were scored; thirteen received fresh trials and missed;
three were audited without repeating their blocked older forms. Zero promoted.
The source file is restored byte for byte, and no fixture, compiler setting,
prototype block, include, foreign function, claims row, or symbol is changed.
