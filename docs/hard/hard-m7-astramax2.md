# st1a spinning fade and scaled motion

The three handlers share `src/ovl/st1a/text_8011C870.c`. The expected sizes are 300, 704 and 684 bytes. Each line count below comes from comparing against the normally linked st1a overlay. The compiler was the unit's configured GCC 2.7.2-psx at `-G0`. The code trials used committed revisions, built the expected objects and the ordinary overlay, and linked the selected C form into the overlay again. Permuter scores appear separately.

## F228 · `St1a_step_spinning_fade`

**FAKEMATCH(ps1-split, carry-temp), 0 lines, 300/300 bytes.** Production commit `8a15208ec6`, naming pass `e0bca4a09a`. MJS `261205-151427-9bd021` compared the committed function. The normal-link experiment was `261205-144542-592806`. Approximately 28 minutes of active C-form work went into the release-path updates, two clamps, draw-record lifetime and shade calculation. Setup, waiting and linked verification are outside that estimate.

| Source form | Differing lines / bytes | MJS |
|---|---:|---|
| Rebuilt fablepass11 controls, per-arm direct yaw/size updates | 12 / 304 and 16 / 300 | `261205-140857-9dc91f` |
| Split the lower saturation and matrix setup | 9 / 304 | `261205-140857-9dc91f` |
| Compound clamps and draw member addressing | 5 / 304 | `261205-141311-340af4` |
| Direct updates, per-kind draw record and signed shade | 2 / 300 | `261205-141951-7e166a` |
| Separate component load made unsigned | 3 / 304 | `261205-142241-062163` |
| Registered five-word rotation write, yaw carried across size, color written through the owning record | 0 / 300 | `261205-144542-592806` |
| Same source with the color written through the child, with direct yaw update, or with direct size update | 1 / 300, 2 / 300, 6 / 300 | `261205-144542-592806` |

The countdown calls release before reading yaw and size on its zero arm. Computing `nextYaw` before `nextSize`, storing size, then storing yaw fixes the final two crossed updates. The second conditional clears negative size on one arm. Both arms then initialize the real `St1aSpinDraw.transform.matrix`. Those two conditionals each have a distinct effect. `cc1 -da` and the normal links traced the matrix argument setup, the five stores, and the constant that fills the final signed load delay. The shade expression `(rec->f6E * 0x80) >> 12` rereads signed size after `ScaleMatrix`. The signed product fits in 32 bits and the shifts that pack the three color channels are unsigned. A portable search of the direct-update seed stopped before randomization when its object differed from preparation in text and relocations (`261205-143338-0a66d3`, exit 2).

The original form comparison in `261205-161931-ce5cef` found that widening `nextYaw` to `u32` still matched and widening `nextSize` to `s32` changed one line at 300 bytes. `261205-162120-1d1d2d` independently linked the signed full-width yaw at 0/300. Commit `811dd1d12d` documents the signed-size measurement at the declaration. `261205-163008-28aa9d` linked the documented form with `u32 nextYaw` at 0/300. Form lint on that function returned zero plain alternatives and zero undocumented needed forms. The committed promotion uses a byte local for yaw and has one plain alternative. Applying P19 would change a body token covered by P2. The task report asks for a ruling on withdrawing and replacing that promotion.

The final search batch `261205-144542-592806` linked ten source forms. The table includes the exact result and three single-change controls from that batch.

## F227 · `Stg_step_scaled_motion`

**FUNCTIONAL, 19 differing lines, 704/704 bytes.** The reconstructed per-kind record starts its short position at +0x14, its fixed position at +0x1C and their snapshots at +0x2C and +0x34. Both states copy the snapshots. The step rereads fixed Y to update height and passes the short position to the impact sound. The draw record at +0x88 holds the matrix at +0x8C, the saved XYZ at +0xAC and the color at +0xB4. The initializer writes all three and the step writes the saved position and calls `RotMatrixY` and `ScaleMatrix` on the same matrix. The records in these trials have size/offset assertions. The historic 11-line swpromo1 result required `unused[4]` and indexed a four-halfword symbol with an unchecked kind byte.

| Source form | Differing lines / bytes | MJS |
|---|---:|---|
| Unedited body | 52 / 704 | `261205-144431-1cc446` |
| Typed draw, checked local table with mapped fallback | 36 / 704 | `261205-144431-1cc446` |
| Signed threshold preload and explicit clamp arms | 46 / 708 | `261205-145010-ab4782` |
| Full-byte mapped access, direct motion fields, chained saved-coordinate stores | 19 / 704 | `261205-145951-84ea12` |
| Same motion path with a checked fast path into the four true halfwords | 26 / 708 | `261205-145951-84ea12` |
| Updated velocity held through the mapped threshold | 28 / 708 | `261205-150726-c25cd6` |
| Real fixed-position snapshot used by the subsequent update, checked table | 60 / 732 | `261205-150905-8d72c9` |

The 19-line form reads the nonzero kind with `*PS1_P(s16, PS1_A(D_80133100) + record->f03 * 2)`. It keeps the short and fixed copies on the motion record. After updating active Y it takes the draw pointer, chains the saved X and Z stores, and sets Y from the fixed coordinate. The result uses a 48-byte frame. The original 64-byte frame accounts for eight differing lines in the prologue, saves, restores and epilogue. Eleven lines concern the branch-local threshold register and its sign extension. A real 16-byte snapshot produced a 64-byte frame at the cost of additional copies. Two snapshots produced 72 bytes. The eight invalid compound-literal address forms in `261205-151213-9cca9a` yielded no measurements. The stock and mapped portable preparations produced different text or relocations on the search worker (base scores 2691 and 411, jobs `261205-151851-720d91` and `261205-151933-cf64d3`, exit 2 before random trials).

A switch over the four known indices with a mapped default reached 24/708 (`261205-151853-3cf816`). Keeping the mapped table in a switch on zero and nonzero restored 19/704. Using a real array view of the saved draw position was 20/704 (`261205-151806-53d661`). Samples of the actual signed halfword gave 19/704 against 22 lines for a raw sample (`261205-152242-25b8f5`). Changing the point where the sum became a halfword and writing the alternative clamp as early returns also retained 19/704 (`261205-152322-b6e3dd`). Approximately 33 minutes of active C-form work covered table extent, frame ownership, the fixed-to-short copies, concrete effect records and the signed clamp. The archived solutions with an artificial frame sibling or an unchecked four-entry table remain diagnostic.

Later comparisons kept the same 19/704 minimum. The 88 clamp and index forms in `261205-160633-aa9d4e` tested the signed sample and pointer/address variants. Of the 108 previous-coordinate forms in `261205-161309-bd2bce`, a real output-parameter copy gave 19/704, a by-value input gave 38/736 and returning the fixed coordinate by value gave 44/736. Among 32 scale-consumer forms in `261205-161823-69d0f2`, a caller-owned vector populated from the common size gave 19/704. Having the helper return the vector by value for a direct matrix call reached 113/768. The vector alternatives supplied actual X, Y and Z scale values to `ScaleMatrix`. A final 48 forms in `261205-163202-4cb3e3` grouped the actual signed clamp operands into a local record, returned the record by value or filled it through an output parameter. Inline full-width operands gave 31/752.

## F226 · `Stg_init_scaled_motion`

**FUNCTIONAL, 10 differing lines at 680/684 bytes. The closest form at the expected size differs on 19 lines.**

The mapped speed and acceleration tables are reread with the kind byte after `func_8002F9C4`, which can change that byte. The entry comparison alone cannot establish the callback's output kind. The nonzero launch arm multiplies two signed 16-bit operands for each of X and Z. Their product fits in `s32`. The original reads the signed coefficient separately before each product, stores X early and publishes Z after the coordinate setup. The alternate arms were compared separately where possible.

| Source form | Differing lines / output bytes | MJS |
|---|---:|---|
| Unedited initializer and historical typed draw base reconstructed with ordinary field updates | 45 / 680 | `261205-152431-80a61d` |
| Reversed signed operands in both products | 43 / 680 | `261205-152431-80a61d` |
| Sample signed X and Z, hold their products separately, store X early and Z late | 24 / 688 | `261205-152552-ccf0da` |
| Reread the post-callback index through the complete PS1 address mapping | 24 / 688 | `261205-152755-bdc716` |
| Capture raw Z, Y, X for the saved coordinates before the alternate arm publishes its asset | 23 / 688 | `261205-153121-3950fd` |
| Keep the ordinary aggregate snapshots and use typed coordinates through the draw | 24 / 688 | `261205-153511-f1e882` |
| Explicit copies of both snapshots, or assignment of each fixed-position component | 75 / 784 and 78 / 780 | `261205-153511-f1e882` |
| Nest the alternate arm’s saved X in its signed fixed-point expansion | 19 / 684 | `261205-155700-ef8a8e` |
| Publish all three saved shorts before independently expanding all three source coordinates, then copy both original aggregates in each arm | 13 / 688 | `261205-160307-505624` |
| Keep that ordering, use the original signed multiplication order and read signed Z velocity into a full-width local or directly for the product | 10 / 680 | `261205-162559-b9aa2b` |
| Four-byte draw header, typed rotation words, stored random phase byte | 27 / 684 | `261205-153944-7e6f37` |

The earlier 23-line candidate uses separate unsigned samples for the saved shorts and signed field reads for their fixed-point expansions. Its first 79 instructions agree. The matrix argument folds the draw base and the four-byte header into one address. The original forms the draw address, writes the rotation, then advances to the matrix. In the alternate arm, the compiler reads Z velocity unsigned and extends it later. The signed coefficient, the two saved coordinate registers and their store order account for the remaining differences. Early samples crossing independent stores are scheduling experiments under M26. Production keeps the existing FUNCTIONAL body.

The two scaled states share the following field evidence. `Motion_step_object` reads signed velocity at +0x44/+0x46/+0x48 and adds acceleration at +0x4C/+0x4E/+0x50. `Stg_step_scaled_motion` reads vertical velocity and acceleration and adds the result to fixed Y. Its impact sound and the common queue call read the short position at +0x14. Both handlers save +0x14 and +0x1C at +0x2C and +0x34. The step compares signed size at +0x6E and both matrix calls use that size. The setup callback receives the asset-bearing record after the initializer writes +0x78. For the draw at +0x88, the matrix calls read +0x8C and the related `Shadow_queue_at_ground` call in this unit reads the position at +0xAC. Both scaled handlers write those saved coordinates and the initializer writes the packed word at +0xB4. The reconstruction keeps the four-byte header and the other uninterpreted gaps opaque.

The 81 branch and capture alternatives in `261205-160307-505624` reached 13/688. Of 120 signed-product alternatives in `261205-162559-b9aa2b`, a signed Z load removed the separate extension. The resulting 10/680 form preserves the first 79 instructions of the normal arm. Its remaining difference is the matrix setup. The compiler computes actor +0x8C and supplies the matrix argument early. The reference takes draw +0x88 after the random-phase store, writes five rotation words, advances the draw pointer by four and supplies it to `RotMatrixY` after rereading yaw. The alternate arm now agrees apart from shifted branch destinations and relocation operands. Giving the real draw pointer to the rotation writer, the color write or the saved-coordinate writes also reached 10/680 in the 84-form batch `261205-162827-2cce36`. The 204-form batch with the nested signed X assignment gave 19 lines at the expected size.

To reconstruct the 10-line form, both arms save X, Y and Z from the short position into the draw record, in that order. They then compute fixed X, Y and Z from fresh signed reads of the short position using multiplication by 65536. Finally they assign `motion->fix2 = motion->fix` followed by `motion->pos2 = motion->pos`. The alternate arm computes each product as the signed velocity times `D_801330F4[0]`, keeping the X store before the Z result is published. Reversing only Z’s operands in the otherwise identical draw form gave 11/680. Reversing only X’s gave 12/680.

The last 90 forms, in `261205-163335-1d7d88`, tested bounded word cursors, pairs, indexed writes and helpers that returned the actual phase for the rotation. Forward cursor and pair writes stayed at 10/680. Reverse or diagonal-first writes gave 14/680. Approximately 39 minutes of active C-form work covered the motion view, post-callback table, signed products, saved coordinates, aggregate snapshots and matrix argument.

The stock portable search ran for 900 seconds on three cores in `261205-152618-bdfd4a`, lowering its score from 2466 to 1231. A full-unit reconstruction of that store ordering linked at 27/688 in `261205-154513-2e5be2`. The typed launch seed in preparation `261205-160637-c3f62b` had score 1041. Its portable worker `261205-161704-8ebec1` stopped at the initial text/relocation comparison, and collection confirmed exit 2.
