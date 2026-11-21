# m7-mainbig3: four large main functions, FUNCTIONAL first

Range base: `dfe9fa6919cc20c7cc9c503c5d8b4aa52b0a5249` (master merge into
swfix, 2026-10-29). Review-fix base: `0b9d3c05e` (master merge, r2).
All four primary functions now have defined FUNCTIONAL C
under `NON_MATCHING`, independent assembly-model equivalence tests and naming
passes. The normal PS1 build retains each original `INCLUDE_ASM`. No MATCHING
promotion or stretch conversion landed; no scheduling device was introduced.

The figures below are `tools/diff.py --nonmatching` measurements of the committed
C forms. Scores use that tool's scale; a farm permuter score is a separate scale.

| Function | Unit | Tier | C / original bytes | Differing lines | Diff score | Targeted checks |
|---|---|---|---:|---:|---:|---:|
| `func_80026B04` | `game_800203A8.c` | FUNCTIONAL | 2,000 / 1,988 | 199 | 7,087 | 28,707 |
| `func_8002626C` | `game_800203A8.c` | FUNCTIONAL | 1,352 / 1,344 | 21 | 565 | 12,105 |
| `func_800289A0` | `game_800203A8.c` | FUNCTIONAL | 1,076 / 1,088 | 133 | 6,233 | 9,254 |
| `func_800477A0` | `game_80047318.c` | FUNCTIONAL | 680 / 1,064 | 245 | 18,160 | 22,759 |

### func_80026B04 (`src/main/game_800203A8.c`, 1,988 bytes)

Its 497 normalized instructions are identical to `func_80023EA8`, including the
call to `func_8002466C`. The C and independent assembly-model fixtures reuse that
verified sibling's implementation and model, but the test calls the new
production symbol through `void func_80026B04(u8 *pair)`. Proposed name:
`Model_draw_entry_grid`; callers `Model_draw_sections_mode3` and `func_80026A78` pass packed
face/UV entries. The production scratchpad view is the existing `QuadWork`.

Unsigned low-word shifts with a five-bit shift count preserve MIPS shift
semantics. A chained first face (head 1) now runs the projection and cull work,
including vertex halfwords, scratchpad flags and screen words, primitive
coordinates and GTE state. Only the unsafe draw link and split handoff are
skipped: the original draw path first **loads** through address 1 at
`0x800271E4`; the split path stores slot 1 at scratchpad 0x13C at `0x80027154`
and passes it to `func_8002466C`. The loop-top skip is only for head 0, matching
`0x80026BF4`.

The assembly model rejects head-1 scenes only at those draw/split boundaries.
Three literal-image rows compare culled first chained faces (NCLIP, screen and
depth culls), including all partial writes and GTE state. A hand mutant that
restores the old early head-1 skip is rejected. Two additional rows compare
the model's partial image at the draw/split boundary against the C's safe skip;
neither makes a split call or writes a draw link. The suite still covers
split/cull/fog/chain paths and kills the existing store mutants and split-call
controls. The revised C measures 2,000 / 1,988 bytes, 199 differing lines,
score 7,087; it remains FUNCTIONAL. No permuter run.

Follow-up resolved by m7-mainbig3s r1 (review base `be79bf249`):
`func_80023EA8`, `func_80024F30` and `func_80025900` now skip only head 0
at the loop top. Their own assembly confirms both head-1 boundaries:

| Sibling | Loop-top head-0 branch | Draw load through address 1 | Split slot-1 store at scratchpad 0x13C |
|---|---|---|---|
| `func_80023EA8` | `0x80023F98` | `0x80024588` | `0x800244F8` |
| `func_80024F30` | `0x80025028` | `0x8002563C` | `0x80025594` |
| `func_80025900` | `0x800259F0` | `0x80026184` | `0x800260F4` |

All three split paths pass that slot to `func_8002466C`. The safe C skips
immediately before each unsafe step, preserving the earlier vertex, flags,
screen-coordinate, primitive and GTE writes. `func_80024F30` also stores its
primitive tag at `0x80025638`, before the unsafe draw load; its guard follows
that store. This is the same pair of unsafe boundaries, with an additional
preceding store to retain.

`func_80023EA8` reuses the r2 assembly model and literal rows for NCLIP,
screen and depth culls, plus draw/split boundary images and the early-skip
hand mutant. The other two tests share an independent assembly-prefix model
in `head1test.h`: NCLIP and depth culls, a screen cull for `func_80025900`
(`func_80024F30` has no screen cull), and both draw/split boundaries. Every
row compares the whole scratchpad, the OT/primitive window, input regions,
all 64 GTE registers and unchanged RAM outside the regions. An early-skip
hand control must differ from each expected image. The draw boundary for
`func_80024F30` includes its tag store. All three remain FUNCTIONAL.

### func_8002626C (`src/main/game_800203A8.c`, 1,344 bytes)

The 336 normalized instructions match `func_8002466C`, **not** `func_80022A94`
(the earlier sibling identification in `hard-m7-mainasm1.md` was incorrect).
The test reuses the assembly-identical sibling's independent register model
and fixtures, invokes `u32 func_8002626C(void)`, and compares return value,
scratchpad, GTE registers, RAM output and unchanged memory. Literal and random
rows exercise the quad/triangle index lists, texture interpolation and links;
the hand mutants must be detected. Proposed name: `Model_emit_grid`; this
entry's caller path remains unidentified.

The C initializes three vector padding halfwords that the original leaves
unwritten; the GTE ignores those high halves. This defined initialization adds
8 bytes. Remaining differences include stack stores and register allocation.
One 30-minute, eight-core NFS farm permuter run: `u9ml13vk` (Servbot `j276`),
completed 48,405 iterations with 1,543 reported errors. Permuter score:
21,260 base, 19,740 best (separate scale from the diff score above); no match.
The best candidate
moves the padding initialization after the first GTE vector load, leaving a
padding halfword uninitialized when that load reads it. It was rejected; the
committed defined C and its figures above remain unchanged.
No uninitialized padding or early raw-pointer scheduling form is acceptable
for promotion.

### func_800289A0 (`src/main/game_800203A8.c`, 1,088 bytes)

Proposed name: `Model_draw_block_bounded`, called by `Model_draw_jointed_st17`.
The existing `ModelHead` view supplies the exact `void (ModelHead *)` prototype.
Unlike `func_80029608`, this renderer rejects an ordering-table byte offset
at or above `0x2000`: `(OTZ >> 1) >= 0x800`. The check follows primitive
reservation and coordinate stores; a rejected face still consumes that space,
but does not write tag, colour or UV data and does not link into the OT.

The independent assembly model and separate literal-image builder both retain
those partial writes. Six boundary rows cover triangle and quad slots
`0x7FF`, `0x800`, `0x801`; 3,000 random scenes span the depth boundary. All 16
hand controls, including an off-by-one bound mutant, are required to fail.
The 133-line allocation/scheduling gap remains FUNCTIONAL; no permuter run.

### func_800477A0 (`src/main/game_80047318.c`, 1,064 bytes)

Proposed name: `Effect_step_scale_fade`. The exact `void (u8 *)` handler is
dispatched by `Effect_scale_draw_step` through `D_8008A718`; its effect kind is unknown.
The C consolidates the common velocity and size additions using unsigned
halfword wrapping, then reloads signed halfwords for branch comparisons.
It preserves six fade rules (mode 0/3/default, 1, 2, 4, 5, 6), unmasked grey
colour composition, state/timer/angle wraparound and the matrix state at the
`RotMatrixY` call. This compact plain form is substantially smaller than the
original and remains FUNCTIONAL; no near-match or permuter run claimed.

The independent model follows assembly registers and branches, rather than
the consolidated switch. Eleven literal rows, 1,568 threshold combinations
and 4,096 random records compare the entire 2 MiB RAM image, scratchpad and
GTE state. A call hook checks the angle, matrix address and 32 pre-call matrix
bytes and leaves a marker to detect writes after the call. Four hand mutants
(lost mode mask, lost default grey, late matrix scale and missing fade state
change) are killed. The table type check reports no mismatch.

All tests call production C, not a duplicate implementation. Their synthetic
fixtures contain only hand-derived layout facts and generated input values.
Naming proposals remain proposals while the functions are FUNCTIONAL.
