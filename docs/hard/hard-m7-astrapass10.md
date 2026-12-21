# Astra batch 10 FUNCTIONAL retries

## Original batch

All six rows were measured on the lane7 claim commit 6f2236b0f6. The live-claim check and both farm ledgers left all six available. The first column of figures is the prescribed `tools/diff.py --nonmatching` baseline and best. The next column gives the baseline and best with just that function switched to C in a private normal link. Each private link used the normal unit linker script and its other normal objects. Size is candidate / original bytes. Minutes are approximate active row time, with shared spark work apportioned across the three copies. At that revision all six remained FUNCTIONAL.

| ID | Unit and function | Nonmatching lines, baseline → best | Private normal lines, baseline → best | Size | Min | What changed in scratch and why the row stops |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| F071 | main/collide_moji_hud · Map_wall_probe | 120 → 82 | 120 → 82 | 1136 / 1112 | 4 | Typed cell, chain, box and part cursors with the original eight-byte snapshot. Two word copies, countdown loops, an explicit scratch-point base, mask polarity and reordered bounds all lost lines. The snapshot still spills and the inner x load rematerializes its address. The overlap at scratch 0xBC rules out the old split assignment. Superseded by a605a87136. |
| F194 | st0e/switches_and_objects · Stg_fx_sparks_update | 103 → 66 | 103 → 65 | 860 / 864 | 2 | Separate projection temporaries for each endpoint, shift yaw after the first height, use halfword brightness, zero both pads and copy each completed vector into the existing by-value endpoint type. cc1 copies words through stack slots where the original assembles halfwords. Slot-cursor iteration increased differences. Superseded by a605a87136. |
| F208 | st14/text_801011D4 · Stg_fx_sparks_update | 103 → 65 | 103 → 65 | 860 / 864 | 1 | Same family form, independently compiled and linked. Private score 3975. Direct construction of the packed coordinates, initialization timing and a countdown cursor also missed. The original reads the two untouched pad halfwords. Superseded by a605a87136. |
| F232 | st1a/text_80127AE4 · Stg_fx_sparks_update | 103 → 65 | 103 → 65 | 860 / 864 | 1 | Same family form using this copy's Ent8 field names. Private score 3815, the same as st0e. Moving each pad write up to its z assignment lost lines. The defined argument construction still has different loads and stores. Superseded by a605a87136. |
| F186 | st0b/lake_encounter · Stg_scroll_vram_strips | 100 → 36 | 100 → 36 | 1228 / 1228 | 6 | Keep a packet cursor and the consumed packet separately. Load the cursor, assign it to dm, advance cursor from dm by one DR_MOVE, then store the advanced cursor in the scratch word. Full-width integer cursor also gave 36. The phase load, packet load and advance are scheduled differently in all four strips. Reordering RECT writes, splitting height from phase and inlining a packet allocator did not close the gap. Superseded by a605a87136. |
| F056 | main/actor_anim · Math_steer_direction | 99 → 79 | 96 → 73 | 780 / 696 | 2 | Advance a pointer to real MATRIX rows for the three cur stores and select VectorNormalS in separate branches with the original tie result. Tried interleaving columns, separate wrapping dot additions and a shared copy tail. Field references still need high/low address materialization where the target uses gp-relative halfword stores. Superseded by a605a87136. |

The census recorded 87 for the wall probe, 92 for each spark copy and the strip scroller, and 99 for steering. The refused PS1-only wall assignment and by-value spark arguments with unwritten pads or residue members were excluded. The earlier seven-line initialized-pad spark experiment used a different callee signature. These trials kept the current StgSparkPt interface. No partial C form was committed.

## Fix round 1

The baseline column is the full NON_MATCHING unit. The next two columns show the best hand-written form in the full unit and in a private normal link with only the selected function compiled from C. For F186 the final comparison is the production link. The [variants appendix](hard-m7-astrapass10-variants.md) retains the original 36- and 65-line seeds and the packed spark form for each overlay.

| ID | Function and unit | Baseline | Full | Private or production | Bytes, built / target | Active min | Outcome and stop evidence |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| F186 | Stg_scroll_vram_strips · st0b | 100 | 0 | 0 | 1228 / 1228 | 9 | MATCHING in 1e1db54046. Two 1,080-second farm jobs, 4k9wihnr and 4k9womgh, started on the committed 36-line seed. Both farm jobs were cancelled after about four minutes (250 s and 222 s) with no hit. The match came from the manual st09-pattern change. Reserving a packet in the scratch word and deriving its address from the advanced cursor, as in the st09 sibling, resolved all four scheduling differences. The four strip phases retain their separate scroll values and share the consumed packet pointer. |
| F194 | Stg_fx_sparks_update · st0e | 103 | 55 | 53 | 856 / 864 | 8 | FUNCTIONAL. Farm jobs 4kaz5izj (960 s, reconstructed vector copy), 4kofrljb (600 s, split xy/z copy) and 4ks9we18 (480 s, packed xy) all ended cancelled while queued. Constructing the two actual endpoint objects removes the extra vector-copy frame. The resulting call loads four words where the target assembles eight halfwords. Byte copies into xy and an inline projection helper also missed. |
| F208 | Stg_fx_sparks_update · st14 | 103 | 53 | 53 | 856 / 864 | 2 | FUNCTIONAL. The common packed form gives 75 lines with the inherited unused array and 53 after removing it in scratch. Full and private links separately confirm 53. The endpoint loads still differ. |
| F232 | Stg_fx_sparks_update · st1a | 103 | 53 | 53 | 856 / 864 | 2 | FUNCTIONAL. Rebuilt the same packed form with the Ent8 field names. The reconstructed argument-copy form gives 65 and the packed form gives 53, with both pads defined on every call. |
| F071 | Map_wall_probe · main | 120 | 82 | 82 | 1136 / 1112 | 4 | FUNCTIONAL. The typed lists and an eight-byte snapshot retain the partial-overlap case at scratch 0xBC. Two independent four-byte snapshots increase the private difference to 92. A whole scalar snapshot still spills, and the old compiler emits an unresolved call for the memmove builtin. Reusing the point pointer for inner x reads gives 100 lines or more. No tested overlap-safe copy removed the spill and held the x pointer across calls. |
| F056 | Math_steer_direction · main | 99 | 79 | 73 | 780 / 696 | 3 | FUNCTIONAL. Private baseline 96. The row cursor and a signed branch selecting the second vector on ties give 73. Walking the remaining matrix columns gives 90 privately, splitting the wrapping dot additions gives 108. Whole-vector pointers and a shared call tail also miss. The aggregate accesses still materialize interior addresses where the original uses gp-relative fields. No aggregate-preserving address form tested reproduces them. |

Minutes are approximate active work in this round, apportioned once across the three spark copies. The remote searches ran concurrently with the manual probes and verification.

## Fix round 2

F194, F208 and F232 share the same by-value endpoint interface. Each construction below was compiled independently in st0e, st14 and st1a. Each private link used the normal overlay linker script, the candidate object with only the spark update switched to C, and all other normal objects. All three overlays gave the same measurements.

| Endpoint construction | Differing lines | Bytes against 864 | Linked score |
| --- | ---: | ---: | ---: |
| Packed xy seed | 53 | 856 | 4100 |
| Vector-copy seed | 65 | 860 | 3815 |
| Copy each of the four halfwords separately into the argument | 69 | 884 | 3650 |
| Initialize both arguments from the vector fields | 80 | 916 | 4403 |
| Assign xy, z and pad individually from vector fields | 68 | 884 | 3254 |
| Copy each half of xy separately, then assign z and pad | 69 | 876 | 3460 |
| Zero-initialize the two vectors before projection and copy each whole endpoint | 86 | 924 | 5399 |
| Initialize arguments from six scalar halfword coordinates | 109 | 868 | 7412 |
| Assign argument members from six scalar halfword coordinates | 109 | 868 | 7412 |

The original loads eight unsigned halfwords from the stack between storing brightness and calling Stg_fx_spark_line. Every candidate loaded four words in that interval. Even four explicit two-byte copies per endpoint changed only how the compiler populated the argument slots. It still reloaded each completed StgSparkPt by words. Both pads were defined in every trial.

Each farm job searched its st0e appendix seed for 600 s on four scheduler-assigned cores with `--where any`. The two searches cover all three copies. Scores are the permuter's imported start and best output.

| Row | Overlay | Packed 53-line seed | Vector-copy 65-line seed | Result |
| --- | --- | --- | --- | --- |
| F194 | st0e | 4qt7loo6, 4040 → 3765, no hit | 4qt8hzq2, 3549 → 3500, no hit | FUNCTIONAL |
| F208 | st14 | 4qt7loo6, 4040 → 3765, no hit | 4qt8hzq2, 3549 → 3500, no hit | FUNCTIONAL |
| F232 | st1a | 4qt7loo6, 4040 → 3765, no hit | 4qt8hzq2, 3549 → 3500, no hit | FUNCTIONAL |
