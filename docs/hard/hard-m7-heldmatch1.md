# m7-heldmatch1 r1

The retry pool is the 16 named rows of `.team/functriage3.tsv`. At merge base
`474858fd2`, every row was FUNCTIONAL and every source file passed the brief's
two-part foreign-branch check. After `make expected`, `functriage.py --only
POOL --inplace` rebuilt each held body in its normal overlay or main link.
Fifteen matched. The existing 108 B st06 table handler could not complete
the in-place build against the 116 B archive slot.

## Held-body results

| Function | B | In place | Disposition and reason |
|---|---:|---|---|
| main `func_8002DD1C` | 76 | MATCH | FUNCTIONAL. The local pair copy fixes register scheduling by the form refused on 11-02. The aggregate cast is also unsupported. See [retry36a](hard-m7-retry36a.md). |
| main `func_80037CD8` | 648 | MATCH | FUNCTIONAL. Frame R3 expressly refuses the in-loop `roff = rec * 12` scheduling temporary. The unused pad has no cited frame sibling. |
| shl_09 `Shl09_spawn_forward_effect` | 244 | MATCH | FUNCTIONAL. The local 16.16 word/halfword union remains refused under the 11-09 ruling. D7 does not cover that union. The separate MojiSlot ruling concerns different storage. |
| st00 `Stg_entry_setup` | 524 | MATCH | FUNCTIONAL. The `STAGE_RECT_*` constants use a memmap address to force operand order, refused 11-04. The carried value across the scratchpad store has its own class but cannot cover the memmap form. |
| st05 `func_80110214` | 304 | MATCH | FUNCTIONAL. Cancelling countdown increment and decrement force a reload (D2). The nearby approved flag self-store has separate provenance. |
| st05 `func_8011CE1C` | 368 | MATCH | FUNCTIONAL. The accesses through +0x442, the +0xC4 position and the overlapping motion view still need real fields. The held form also uses a word-coordinate store and shifted readback for scheduling. |
| st09 `func_8010F780`, st13 `func_801102D4`, st1a `func_8010F9A8` | 264 each | MATCH each | FAKEMATCH(D12, D7). Identical arms form the declared `sub` address before the movement and sound calls. The existing assembly-derived fixture matrix now has a registry entry for each copy. |
| st09 `func_8010F8E8`, st13 `func_8011043C`, st1a `func_8010FB10` | 384 each | MATCH each | FUNCTIONAL. The saved raw +0x348 pointer reaches across the declared sub-record to the +0x354 word, which covers two position halfwords. The body reads and writes at both widths, and reads a word over the fields at +0x368..+0x36B. D7 covers the scheduling device only. A store macro alone leaves the refused reads. |
| st1d `func_8010CDE4` | 404 | MATCH | FUNCTIONAL. The held form reads an `SVECTOR` array as `StgPos` via raw displacement to steer addition operand order. |
| st05 `func_8011DE74` | 352 | MATCH | FUNCTIONAL. The held form casts into generic padding at +0x520/+0x524. The typed kind-9 trial below misses the required store schedule. |
| st06 `func_80108F6C` | 388 | MATCH | FAKEMATCH(D7), edited. Saved sub-record address across calls. The held byte-pair casts and padded motion view were replaced. |
| st06 `func_80115F34` | 116 | 108 B form, build failed | FAKEMATCH(D7), edited. The address of the existing `f4E0` member stays live across the dispatcher call and the optional update. The linked trial below verifies the full size. |

## Edited linked trials

| Function | Measured form | Linked result |
|---|---|---|
| 264 B family | Widen the animation tag local to `u32` following formlint. Widening the separate signed countdown changes 10 lines and reduces 264 B to 260 B, so the body retains that width. | MATCH in st09, st13 and st1a |
| st06 `func_80115F34` | Save `((StgRec *)hdr)->f4E0` as `u8 *` and pass it directly to the final void-pointer parameter. | MATCH, 116 B |
| st06 `func_80108F6C` | Use byte-pair macros for +0x34A and +0x0A, and the actor kind's typed motion fields. Scratchpad +0x58 selects `D_80121BD8[0][1]` in 0x3C0-byte slots. The actor step selects `St06_shadow_handlers[4]`. Apply the plain local widths and cache the just-stored height within the collision branch. | MATCH, 388 B |
| st05 `func_8011DE74` | Use named `u32` and `s32` fields in a flat kind-9 type with the shared prefix. Scratchpad +0x5C selects `D_8012DB04[9][5]` in 0x5A4-byte slots, then `D_80131A5C[0]`. | 3 differing lines, score 165, 348/352 B. The compiler moves the +0x524 clear into the later load delay slot. Trial reverted. |
| st1d `func_8010CDE4` | Copy `sizeof(child->pos)` bytes with `memcpy` from `&parent->f180[child_index + 1]`, then try the index relative to `&parent->f180[1]`. Both preserve the fourth halfword and use the real array extent. | Each 1 differing line, score 10, 404/404 B. Both trials reverted. |
