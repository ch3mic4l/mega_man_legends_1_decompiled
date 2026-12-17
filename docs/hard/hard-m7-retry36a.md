# m7-retry36a r1 linked recheck

The 26 assigned FUNCTIONAL bodies were measured in increasing assembly size at base `eaa7e7707e1ab918103d99a7ffc57ce46a588572` with the pinned US build and address-resolved `tools/diff.py`. MATCH means zero differing lines. The D7 promotions keep the original bodies and registered functests.

| Unit | Function | ASM bytes | Measured | Class and ruling | Result |
|---|---|---:|---|---|---|
| main | `func_8002DD1C` | 76 | MATCH | Local-pair copy, refused 2026-11-02 (mainrule1). The stack pair is also read through an incompatible `Bytes8` aggregate. Codegen category. | FUNCTIONAL |
| st0b | `func_80103858` | 104 | MATCH | D7, holds the +0x4E0 address across animation start for one table call. The cast is outside the real-member exception in R2. | FAKEMATCH(D7) |
| st0b | `func_801028E8` | 116 | MATCH | D7, early +0x4E0 byte address kept through the handler and optional animation for the tail call. | FAKEMATCH(D7) |
| st0b | `func_80102F24` | 116 | MATCH | D7, early +0x4E0 byte address kept through the handler and optional animation for the tail call. | FAKEMATCH(D7) |
| st0b | `func_8010355C` | 116 | MATCH | D7, early +0x4E0 byte address kept through the handler and optional animation for the tail call. | FAKEMATCH(D7) |
| st17 | `func_8010787C` | 116 | MATCH | D7, early +0x4E0 byte address kept through the handler and optional animation for the tail call. | FAKEMATCH(D7) |
| st17 | `func_80109CA4` | 116 | MATCH | D7, early +0x4E0 `StgTabRec` address kept through the handler and optional animation for the tail call. | FAKEMATCH(D7) |
| st0b | `func_80103D5C` | 132 | MATCH | D7, early +0x4E0 byte address kept through dispatch and optional animation for a conditional tail call. | FAKEMATCH(D7) |
| st0b | `func_80104364` | 160 | MATCH | D7, early +0x4E0 `StgTabRec` address kept through model and animation setup for one table call. The scale/colour macro has the 2026-11-07 exception. Formlint also matched with either of two redundant `(u8)` casts removed. The D7 device survives those edits, and the FAKEMATCH rule requires body tokens to stay identical. | FUNCTIONAL |
| st17 | `func_8010B458` | 200 | MATCH | D7, +0x4E0 `StgTabRec` address kept through state-entry calls solely to read and decrement the timer field. The payload cast is outside R2. Formlint also matched with the redundant `(u8)` state-update cast removed. The D7 device survives that edit, and the FAKEMATCH rule requires body tokens to stay identical. | FUNCTIONAL |
| st0d | `func_80102B14` | 236 | MATCH | D8 view, one-field `StgEnt18` overlay refused 2026-11-10. The pad stores run past the real `f180[11]` subobject. Codegen category. | FUNCTIONAL |
| shl_09 | `Shl09_spawn_forward_effect` | 244 | MATCH | Fixed-point word/halfword local union, refused 2026-11-09. Codegen category. | FUNCTIONAL |
| st09 | `func_8010F780` | 264 | MATCH | D12 identical arms force the same pointer assignment, outside Small Q3. Codegen category. | FUNCTIONAL |
| st13 | `func_801102D4` | 264 | MATCH | D12 identical arms force the same pointer assignment, outside Small Q3. Codegen category. | FUNCTIONAL |
| st1a | `func_8010F9A8` | 264 | MATCH | D12 identical arms force the same pointer assignment, outside Small Q3. Codegen category. | FUNCTIONAL |
| st05 | `func_80110214` | 304 | MATCH | D2 cancelling `countdown++` and `countdown--`. Codegen category. | FUNCTIONAL |
| st05 | `func_8011CE1C` | 368 | MATCH | Refused coordinate store/readback scheduling (D10). The body also uses `StgMotionArr` over separate `StgRec` fields and writes a `StgPos` over the members at +0xC4. | FUNCTIONAL |
| st09 | `func_8010F8E8` | 384 | MATCH | D14/D16 class, cast word access over the declared +0x354 halfwords. The body also prepares the extension address early and forces a short circuit. | FUNCTIONAL |
| st13 | `func_8011043C` | 384 | MATCH | D14/D16 class, cast word access over the declared +0x354 halfwords. The body also prepares the extension address early and forces a short circuit. | FUNCTIONAL |
| st1a | `func_8010FB10` | 384 | MATCH | D14/D16 class, cast word access over the declared +0x354 halfwords. The body also prepares the extension address early and forces a short circuit. | FUNCTIONAL |
| st1d | `func_8010CDE4` | 404 | MATCH | D8 view, incompatible aggregate read of `StgPos` over declared `SVECTOR` entries of `f180`, plus operand-order scheduling. | FUNCTIONAL |
| st05 | `func_8012C344` | 432 | MATCH with declaration exposed in isolation. Guarded typed trial 24 differing lines, score 330, 440 / 432 B. | D8 mid-record extern, a 0x30-byte stride view beginning +0xC into the real `Rec16` table. | FUNCTIONAL |
| main | `func_80037CD8` | 648 | MATCH | Frame R3 (2026-11-11) expressly refuses the in-loop scheduling temporary `roff = rec * 12`. | FUNCTIONAL |
| st0e | `func_8010A2A4` | 820 | MATCH | Cast-read class, reads an `s16` over the high half of `u32 f30`. The early raw +0x2C pointer introduces the subrecord refused by stagebig1 on 2026-11-02. Codegen category. | FUNCTIONAL |
| st13 | `func_80105F14` | 820 | MATCH | Cast-read class, reads an `s16` over the high half of `u32 f30`. Same early raw +0x2C pointer and invented subrecord as the st0e copy. Codegen category. | FUNCTIONAL |
| st14 | `func_801023E4` | 820 | MATCH | Cast-read class, reads an `s16` over the high half of `u32 f30`. Same early raw +0x2C pointer and invented subrecord as the st0e copy. Codegen category. | FUNCTIONAL |

For st05 `func_8012C344`, the direct linked probe stopped at the undeclared `D_800C1BA0`. Temporarily exposing the existing declaration gave a linked MATCH with the body untouched. The typed trial indexed `Score_records` with three `Rec16` entries per cursor step and bounded the signed index to the table's extent. The linked ELF yielded the figure above, while the full archive build exceeded the chunk by eight bytes. The trial changed the instruction sequence substantially and was outside the near-miss set. Both probes were restored.

The static `triage3_class` bucket was assigned downstream of `tools/functriage.py`. Its `blocker_class` column only reflects ordered keywords in hard rows. The first D7 hit can hide another disqualifying form, and broad words such as “carry” and “sibling” can select classes unrelated to the code. There are no dedicated keyword classes for D2, D8, D12, local-pair copies, local unions, or a cast read narrower than its underlying field. The rows record those decisions explicitly. The codegen labels identify the broad fallback category. No tool change.
