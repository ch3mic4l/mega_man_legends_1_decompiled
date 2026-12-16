# Main FUNCTIONAL pass, batch 4

BASE `35d782270488a6cd58f0d9eb88eac9f1481de9e2`. The two assigned units
contain 29 FUNCTIONAL entries (17,224 expected bytes). `tools/progress.py`
supplied the tiers and expected sizes. The build passed `make check`, and
`make expected` confirmed the reference objects were current. For each row,
`tools/diff.py FUNC --unit UNIT --nonmatching` compared the scratch C object
against the reference with relocations resolved using the normal linked ELF.
The inventory sorts by differing lines and then score. The tier remains
FUNCTIONAL for each row.

| Function | Unit | Expected B | Built B | Differing lines | Score |
| --- | --- | ---: | ---: | ---: | ---: |
| `Table_copy_row8` | `main/game_8002D004` | 76 | 76 | 0 | 0 |
| `Memory_range_zero` | `main/game_80017618` | 20 | 24 | 2 | 105 |
| `Memory_range_is_clear` | `main/game_80017618` | 40 | 40 | 3 | 210 |
| `Memory_range_clear` | `main/game_80017618` | 24 | 28 | 4 | 115 |
| `Stack_restore_high` | `main/game_80017618` | 24 | 8 | 4 | 400 |
| `Model_draw_jointed_unflagged` | `main/game_8002D004` | 1252 | 1248 | 6 | 125 |
| `Table_lookup_entry` | `main/game_8002D004` | 444 | 444 | 7 | 35 |
| `Memory_clear_mask_bits` | `main/game_80017618` | 52 | 52 | 7 | 65 |
| `Model_draw_jointed_pools_unflagged` | `main/game_8002D004` | 144 | 136 | 12 | 698 |
| `Memory_copy_blocks16` | `main/game_80017618` | 56 | 80 | 18 | 930 |
| `Sound_stop_used_slots` | `main/game_80017618` | 168 | 152 | 20 | 682 |
| `Stack_switch_high` | `main/game_80017618` | 80 | 8 | 20 | 2200 |
| `Fade_draw_overlay` | `main/game_80017618` | 268 | 260 | 24 | 310 |
| `func_800176DC` | `main/game_80017618` | 88 | 116 | 28 | 1150 |
| `Cd_read_buffer_start` | `main/game_80017618` | 228 | 232 | 30 | 1303 |
| `Cd_supervise` | `main/game_80017618` | 336 | 340 | 37 | 875 |
| `Sound_init` | `main/game_80017618` | 436 | 436 | 38 | 950 |
| `Cd_flush_marked_image_pages` | `main/game_80017618` | 152 | 120 | 38 | 4320 |
| `Sound_mixer_step` | `main/game_80017618` | 1024 | 1028 | 49 | 395 |
| `Cd_state_read_range` | `main/game_80017618` | 688 | 680 | 61 | 1155 |
| `func_8002EA50` | `main/game_8002D004` | 1088 | 1096 | 68 | 2245 |
| `Effect_draw_queued_sprites` | `main/game_8002D004` | 1172 | 1180 | 75 | 1198 |
| `Pool_reset_actor_pools` | `main/game_8002D004` | 680 | 548 | 116 | 6820 |
| `Effect_draw_queued_squares` | `main/game_8002D004` | 740 | 824 | 125 | 6927 |
| `func_8002EE90` | `main/game_8002D004` | 1304 | 1304 | 152 | 1408 |
| `Load_screen_spin_step` | `main/game_80017618` | 796 | 812 | 156 | 6773 |
| `Load_screen_close_ring` | `main/game_80017618` | 1624 | 1620 | 171 | 2460 |
| `Model_block_draw` | `main/game_8002D004` | 984 | 992 | 214 | 14197 |
| `Cd_state_read_chunks` | `main/game_80017618` | 3236 | 3232 | 231 | 2490 |

## Findings in inventory order

Offsets are reference object text offsets unless marked scratch. Uniform changes
to relocated jump targets are counted in the linked figures and identified
separately from instruction changes where relevant. Scratch trials used the same
unit compiler and flags, with `NON_MATCHING` and relocations from the BASE ELF.
The prior [triage](hard-m7-fnltriage1.md), [mainperm1](hard-m7-mainperm1.md),
[mainperm2](hard-m7-mainperm2.md) and the refresh at
`lane4:docs/hard/hard-m7-fnlmain1.md` supplied earlier attempts and rulings.
The unchanged functions received no additional permuter sweeps.

| Function | Difference | Trial or reason for carrying |
| --- | --- | --- |
| `Table_copy_row8` | The exact 76 B body loads both source words before the frame adjustment, then stages the words for the byte-aligned copy. | Private recompile of M14's staged local form gave linked MATCH. Whole `Row8` initialization puts the frame adjustment before the loads (2 lines, 76 B, score 60). Carry under M14. |
| `Memory_range_zero` | At 0x1b8 the branch compares the incoming a0 cursor. Scratch first copies it to v0 and branches on v0. | Explicit guard-return and compare-before-increment each gave 2 lines, 24 B, score 300. Reversing the compare operands gave 2 lines, 24 B, score 110. Guard-break, one-past and tail checks added instructions. |
| `Memory_range_is_clear` | At 0x1e0–0x1f0, v0 holds -1 and v1 holds the read word. Scratch assigns those registers in reverse and emits a second -1 on the non-clear exit. | Shared exit label gave 6 lines, 48 B, score 225. Moving the range check into the loop condition gave 5 lines, 44 B, score 320. Break and one-past variants expanded the body. |
| `Memory_range_clear` | At 0x1c8–0x1d4, a0 stays the cursor and v0 holds -1. Scratch adds a cursor copy and puts -1 in v1. | Explicit guard-return and compare-before-increment each gave 2 lines, 28 B, score 300. Reversed operands gave 4 lines, 28 B, score 120. Other loop-end forms added instructions. |
| `Stack_restore_high` | 0x50–0x5c materializes the save address and loads the saved value into the architectural stack pointer. The PC stub compiles to an empty return. | M29 covers a stack-pointer read in a separately named function. A stack-pointer write remains outside that ruling. |
| `Model_draw_jointed_unflagged` | At 0x101c–0x1028, the reference uses `lui; ori; addu; lbu` for the fog-byte lookup. Scratch folds the low relocation into the load. The extra word also moves jump destinations. | Earlier refresh isolated one added instruction in the reference body. P5 restricts inline assembly and the measured C form still folds the low part. |
| `Table_lookup_entry` | The call at 0x2a60 and six local jump operands, including 0x2afc, are all 0x24 earlier in scratch. Those lines do not establish a local arithmetic or scheduling difference. | M33 refuses the prior early table cursor across a call with a memmap trap. Authorized exclusion. |
| `Memory_clear_mask_bits` | At 0x218–0x234, the reference loads into t0/t1 with -1 in v0. Scratch loads into v0/v1 with -1 in a3. | Separate logical intermediate retained 7 lines, 52 B, score 65. Direct bit clear gave 7 lines, 44 B, score 625. Counted form gave 8 lines, 44 B, score 635. |
| `Model_draw_jointed_pools_unflagged` | At 0xe5c–0xe70 the saved-register setup and loop-bound literal differ. The prior end-pointer trial leaves `ori` versus `addiu` for the same bound. | Q2 in [mainq1](hard-m7-mainq1.md) leaves the same-`li` encoding case FUNCTIONAL. Authorized exclusion. |
| `Memory_copy_blocks16` | At 0x8c–0xb8, a0/a1 are the sole cursors. Scratch creates a3/t2 and t0/t1 offset cursors with separate increments. Both read the block before writing it. | Carry the known C body. A serial load/store rewrite changes behavior for overlapping ranges. |
| `Sound_stop_used_slots` | At 0x3d24–0x3d54 and 0x3da8, the reference uses two slot bases and a 0x28-byte frame. Scratch uses a 0x20-byte frame. | The previously byte-exact second cursor requires reaching byte 0x24 outside the slot table. The object extent blocks that form. |
| `Stack_switch_high` | 0x00–0x4c saves incoming sp, selects scratchpad or high RAM, sets sp with the offset and tail-jumps. The PC stub compiles to an empty return. | M29 limits the named stack macro to a read. The stack switch requires an architectural write. |
| `Fade_draw_overlay` | At 0x51c, 0x52c and 0x58c, the original has a conditional 0x18 frame, tag mask in a3 and buffer slot in a2. Scratch lacks the frame and swaps those registers. | [promo4](hard-m7-promo4.md) records the prior pad measurements. Its best result was 9 lines, score 45, with register and order residue. |
| `func_800176DC` | Reference loop at 0xc4 uses one base register for all eight loads and another for all eight stores. Scratch at 0x80–0x94 sets up additional biased cursors and a shadowed count before the loop. | Carry the block snapshot. Interleaving loads and writes would break overlap behavior. |
| `Cd_read_buffer_start` | At 0x5668–0x5688 and 0x5708–0x572c, the reference rematerializes Cd_read_loc and Cd_result. Scratch keeps their bases live across calls. | [Compiler notes](../compiler.md) record prior flag comparisons with the real arrays. The legal extent still leaves the scheduling difference. |
| `Cd_supervise` | At 0x5354 the reference saves only ra at stack offset 0x10. It rematerializes Cd_result at 0x53e0–0x53ec. Scratch saves s0 and uses it as a cached base. | D1 refuses the scalar extern that matched by changing the real array extent ([compiler notes](../compiler.md), D1). Authorized exclusion. |
| `Sound_init` | 0x2804–0x2874 preloads v1 with 127 amid the flag clears and volume defaults. At 0x28f4–0x2914 loop setup and byte-store constants have different placement. | Chaining two volume assignments retained 38 lines, 436 B, score 950. A tail-counted channel reset gave 43 lines, 436 B, score 1430. |
| `Cd_flush_marked_image_pages` | At 0x11c the 0x10 reference frame saves only ra. The marked-page branch contains an inline eight-word copy. Scratch calls the copy helper and uses a 0x20 frame with saved registers. | Two inline block snapshots with opposite compare operand order each gave 44 lines, 176 B, score 2715. Inlining removed the call but left pointer and loop code generation to resolve. |
| `Sound_mixer_step` | At 0x3b18–0x3bbc the s0/s3 bases and s2 index differ. At 0x3cb0 the reference has the reserved-slot value live in s0. Scratch reloads it from the slot structure at +0x1c. | Carry both the register assignments and the lifetime of the reserved-slot read. Moving the read across calls requires a stable-memory proof. |
| `Cd_state_read_range` | At 0x4418–0x4454 the reference rematerializes the output buffer for consecutive calls and the byte load. Scratch shares a saved s0 base. | Carry the real extern extent and address materialization difference. |
| `func_8002EA50` | 0x1a50–0x1a74 assigns packet bases to different saved registers. 0x1b94–0x1ba8 uses an a2 biased packet pointer while scratch uses a3 and offsets biased by six more. The byte load and zero halfword store also exchange order at 0x1d3c–0x1d44. | Carry the packet base and store ordering differences. |
| `Effect_draw_queued_sprites` | At 0x508 the original allocates 0x58 B versus scratch 0x50 B, with matrix and count in s2/s1 versus s1/s0. Later GTE and ordering-table cursors also exchange registers. | Carry the saved-register and cursor differences. Frame size alone leaves these differences. |
| `Pool_reset_actor_pools` | At 0x17b4–0x17c4 the original initializes s0 as an index and directly materializes the clear pointer into a0. Scratch holds a pool base in s0 and moves it into a0. At 0x19fc–0x1a10 the original uses global-plus-stride indexing and scratch advances a biased pointer. | Carry the pool addressing and call-argument differences. |
| `Effect_draw_queued_squares` | At 0x99c the original allocates 0x50 B and scratch 0x40 B. At 0xa4c–0xa54 the original gets two packed XY words from the stack for GTE loads. Scratch uses separately shaped corner locals. | Carry the layout and packed-coordinate differences. |
| `func_8002EE90` | At 0x1e98 the original saves a1 in s3 and scratch uses s2. The original keeps the pool base in s0 and reuses s2 for loop indices at 0x20d4, 0x20f8 and 0x2364. Scratch uses s1 for the pool and multiple index registers. | Carry the register lifetimes across the pool passes. |
| `Load_screen_spin_step` | At 0xf24–0xf30 the original loads the phase byte into a2 and allocates a 0x40 frame against scratch 0x38. At 0x1014–0x101c the mask registers are s5/s8 versus scratch s4/s6. Scratch also starts index multiplication earlier. | Carry the frame and packet arithmetic scheduling differences. |
| `Load_screen_close_ring` | At 0x1670–0x1674 the original puts the computed corner address in v0 and increments its index. Scratch computes into a2 and advances a stride accumulator first. Packet-tag temporaries differ at 0x1924 and 0x1bbc–0x1bc8. | Carry the ring-cursor and packet-tag allocation. Shifted jump offsets add to the linked count. |
| `Model_block_draw` | At 0x13cc–0x13e0 the original uses a 0x38 frame versus scratch 0x18 and a scratchpad base in t7 versus t5. At 0x1590 the original uses a saved ordering-table base and scratch reads it again at 0x3c(t8). | Carry the frame, cursor and ordering-table base differences. |
| `Cd_state_read_chunks` | At 0x46b4–0x46bc the original uses independent s5/s3 bank bases. Scratch derives s2 from Cd_chunk_work+8 via s3. The rolling remainder uses v0 versus scratch a1 at 0x499c–0x49a4, and shift/store order differs at 0x4c5c–0x4c68. | Carry the bank-address and remainder allocation differences. |

## Ruling evidence

M14 two-word staging would unlock `Table_copy_row8` (76 B). A private
recompile of its existing staged local body produced
`diff: Table_copy_row8 (main/game_8002D004) (nonmatching): MATCH` against the
normal linked BASE ELF. The ordinary row-value trial was 2 lines / 76 B, score
60. The overlay passes a translated PS1 address to a word-aligned source and
may supply an unaligned destination. An admitted idiom would need to preserve
both word reads before any destination write, including overlap, and have a
defined byte transfer on PC. The existing fixture covers row selection and
unaligned destination writes. Retain M14's refusal and look for a defined
typed/byte-copy form before asking to reopen it.

M29's "forbidden elsewhere" rule refuses the stack-pointer writes needed by
`Stack_restore_high` (24 B) and `Stack_switch_high` (80 B), 104 B total.
Both PS1 bodies replace the active stack pointer. Applying that operation to
the host stack would break the PC call frame. Keep both rows FUNCTIONAL under
the refusal. No private linked trial was run and no ruling change is proposed.
