# Main, logo, shell and support FUNCTIONAL refresh (m7-fnlmain1 r1)

BASE `df7cc0dfafed79c4527e842190a5c4cfd339ae0b` after the Step 0 master fast-forward. Re-read all 137 [fnltriage1 pool rows](hard-m7-fnltriage1.md#pool) with `tools/progress.py` using PS1/NON_MATCHING preprocessing and expected object sizes across 26 units. All names and sizes agreed. 136 functions / 129,368 B remain FUNCTIONAL (main 129, shell 4, support 2, logo 1).

| Historical class | BASE tier | Functions | Expected bytes |
|---|---|---:|---:|
| A | — | 0 | 0 |
| B | FAKEMATCH | 1 | 244 |
| C | FUNCTIONAL | 132 | 124,924 |
| D | FUNCTIONAL | 4 | 4,444 |

The original pool had no A option. The sole B, `Shl09_spawn_forward_effect`, reached FAKEMATCH in master merge `18fc58e72a` before BASE, as recorded in the [original outcome](hard-m7-fnltriage1.md#measured-retry-outcome-after-the-inventory-commit). The current pass examined three C rows against the newer D17 aggregate analysis (`6907e50d8e`). The live Servbot tasks, their briefs, and the lane claim tables showed no overlap with these three functions or this log. Zero promotions or demotions.

## Measured retries

Scratch copies used the BASE unit compiler flags via `m2ctx.unit_compiler` and `gprobe.compile_c` with `-DNON_MATCHING`. Each compiled variant was linked with `diff.diff_elf(refuse_stale=True)` and measured with `diff.diff_function`. The comparisons used expected relocation addresses. D17 measurements ran `devicelint.lint_source` for the named function with the PS1 branch visible and the equivalent scratch input on both versions, `6907e50d8e^` and BASE. These are source and linked-code probes. They did not execute a PC fixture or write PS1 RAM.

| Function | Compared forms | Linked result and disposition |
|---|---|---|
| `Table_copy_row8` (76 B, `main/model_tables`) | BASE versus registered `PS1_COPY_BYTES8_VIEW`, with direct copy, aggregate initializer or member stores. Also tried a typed destination pointer, a typed source-row pointer and named destination member stores. | BASE matches. Direct view 12 lines, score 780 (48 B). Best initialized row, typed destination and named-member row each 2 lines, score 60 (76 B). Typed source-row pointer 5 lines, score 85. Ordered member stores 5 lines, score 265 and reverse 7 lines, score 278. Two staged scalar loads with `PS1_COPY_BYTES8_WORDS` match exactly, but [M14](../lane-rules-history.md) expressly refuses this staging for `func_8002DD1C` (the old name). The aggregate test cut D17 from 2 to 1 by clearing the whole-local unset finding. The remaining raw destination cast was avoided in the typed variants, which still differ and inherited a D10 scratch comment. FUNCTIONAL. |
| `Map_draw_queued_tiles` (380 B) | Replace `v.pad = 0` with `PS1_RESIDUE(v.pad)`. | BASE 11 lines, score 255. Variant 24 lines, score 537 (388 B). D17 stayed 1 because the raw `u32` read at record +0x18 remains. Operand order remains open. FUNCTIONAL. |
| `Tile_draw_by_depth` (424 B) | Replace `v.pad = 0` with `PS1_RESIDUE(v.pad)`. | BASE 24 lines, score 820 (420 B). Variant 18 lines, score 555 (416 B). D17 stayed 4 (three raw reads and an unset scalar finding). FUNCTIONAL. |

D17 credits initialized members in a whole-record read. It does not approve a cast or staged copy. The existing `Table_copy_row8` fixture is registered and exercises five rows at four skews. Its own header still says MATCHING and the production source still says there is no functest. Carry both stale comments. The other C rows retain their original blockers, including the M37 R3 loop-temporary refusal for `Stage_idx_break_cell_step`, the bounds refusals for `Player_step_request` and `Stage_effect_pickup_test`, and the overlap issue for `Map_probe_trigger_part`.

## Open rulings

**`Logo_fade_setup` (480 B).** The two aligned stores start at `Logo_scene` (0x80059C50) and `Logo_fade_level` (0x80059C54). They cover two named one-byte states and two further bytes apiece. A ruling could allow two proved four-byte slots and registered word accesses with the correct neighboring-byte effects. The historical word form matched, but adjacency supplies neither object extent nor native behavior under M34/P9. Keep FUNCTIONAL until both complete extents and the intended effects are demonstrated.

**`Shl05_initialize_shot` (616 B).** A proof that the signed player byte at +0x51E stays in 0–7 at the call would admit an ordinary lookup of the eight-row table and unblock the historical byte match. The [writer audit](hard-m7-fnlbound1.md) did not close the reachable writer and save paths. An out-of-range signed value would make the C lookup undefined. Require the bound proof or a defined fallback with the same PS1 instructions and a boundary test.

**`Shl09_update_attachment_matrix` (732 B).** A separate 0–7 proof for the signed player byte at +0x53C would allow the three eight-row lookups in the historical byte match with typed `Shl09MatrixRec`. The [writer audit](hard-m7-fnlbound1.md) left answer-list indexing and copying open. A byte outside the table range risks undefined reads from all three tables. Require proof for this field at this call, or a defined fallback with the same PS1 instructions and a boundary test.

**`Camera_scene_step` (2,616 B).** The matching scratch form reloads three GP-relative halfword symbols at 0x80098660, 0x80098662 and 0x80098664 and passes the first to `func_80049C54`, which reads three components. The typed SVECTOR control historically differed by 55 lines (2,624 B). A proved aggregate or a registered split with defined PC component reads could preserve the three PS1 relocations. Require evidence for the vector's extent and for the paired player fields used by the exact form under P4. Keep FUNCTIONAL while those cross-object reads remain unresolved.
