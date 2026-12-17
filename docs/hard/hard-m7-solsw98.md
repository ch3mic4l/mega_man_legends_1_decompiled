# m7-solsw98 r1: bounded FUNCTIONAL to MATCHING retries

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`; branch `solsw98`.
Result: **0 promoted / 14 fresh misses / 9 untried source forms**.
All 23 pool entries were measured and screened against earlier hard logs.
Six initial and 108 resumed handwritten variants were compiled across the 14
misses (114 total). No production source, declaration, compiler setting,
fixture or symbol changed.
Untried means no fresh source form after scoring and history screening.

## Measurement and scope

`make expected` supplied the expected objects. The complete survey used
`tools/diff.py FUNC --nonmatching`, at the source's configured settings:
main -G32/-O2, except `game_8005ECE0.c` at its existing -G0/-O2 cut.
`game.c` retains its configured absolute extern for Boot_task_state. No setting
was measured or changed outside that configuration.

The sandbox rejects the legacy compiler before it emits assembly, producing
MASPSX's misleading FileNotFoundError for -G32/-G0. The successful survey and
scratch probes ran outside that restriction with the same configured pipeline.
Failed sandbox executions are setup errors, not source scores.

Fresh probes compiled isolated temporary translation units through
`gprobe.compile_c` / `configure.cc_stages`. Only the selected NON_MATCHING group
became ordinary C; all other FUNCTIONAL groups kept their normal ASM branches.
`diff.diff_function` compared each object with its expected object using the
fresh linked main ELF and original symbols. Every candidate has a baseline in
that same context. These isolated figures are separate from the whole-unit
NON_MATCHING survey; relocation-context changes are not improvements.
Production source files were never edited. Scratch code, objects and listings
are outside the repository and are not committed.

Local time at entry was 20:47 PST on November 4. The undated 02:00 conversion
cutoff is November 5, explicitly confirmed by the orchestrator at 21:10.
Conversion resumed then after the initial six-form pass; the final scratch
trial ended at 22:17 on November 4. Each eligible entry received a bounded
trial. No permuter, farm test, local pc-test, queue action, claim,
foreign-worktree operation, merge or push ran.

## Initial six-form pass

Figures are differing lines / score; compiled / expected bytes. Focused times
exclude the shared survey and history screen; each initial trial took under
three focused minutes. The resumed pass and cumulative estimates follow below.

### Save_image_seal

Prior: `hard-m7-mainuntried3.md`, `hard-m7-mainbig5.md`,
`hard-m7-retry10c.md`, `hard-m7-solsw53.md`. The solsw53 matching form was
subsequently refused as a placement device; neither its early loop initializer
nor the dead assignment it disguised was repeated.

Two fresh forms reuse one fully consumed random-seed local for the word read
in the later checksum loops, with a neutral `value` name. The seed store fully
consumes that value before the loops overwrite it. Seed calls, shift/OR,
stores, loop initialization and memory access order retain their original C
positions. This uses the 2026-11-02 fully consumed local reuse ruling.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original baseline | 4 | 120 | 1828 / 1828 |
| Low seed local, then checksum word | 4 | 120 | 1828 / 1828 |
| High seed local, then checksum word | 46 | 390 | 1828 / 1828 |

No match; the final seed's shift/OR scheduling remains. Unchanged FUNCTIONAL.

### func_80060618

Prior: `hard-m7-maintwentysecond1.md`, `hard-m7-mainbig5.md`,
`hard-m7-retry11a.md`, `hard-m7-retry11b.md`, `hard-m7-solsw31.md`.
The previous flags/list-position reuse and duplicated choice-initialization
arms were not replayed. No empty one-iteration loop was introduced.

Fresh forms reuse the answer-flags local for the later case-2 player-slot
value after the flags have been consumed, or reuse the list-position local
for the initial case-3 choice before reloading ST(5). A third form combines
these two reuses. The choice is still read once, both initial stores precede
its conditional increment, and every callback-visible load/store retains
its order. Values from the choice byte fit the word local without truncation.
These use the 2026-11-02 fully consumed local reuse ruling.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original baseline | 29 | 358 | 1256 / 1256 |
| Flags, then player slot | 36 | 403 | 1256 / 1256 |
| Choice, then list position | 31 | 368 | 1256 / 1256 |
| Both reuses | 38 | 413 | 1256 / 1256 |

No match; player/list-position register allocation and choice setup remain.
Unchanged FUNCTIONAL.

### func_80067E6C

Prior: `hard-m7-mainsecond2.md`, `hard-m7-mainretry4.md`,
`hard-m7-mainretry5.md`, `hard-m7-retry10c.md`, `hard-m7-solsw53.md`.
The old pair-copy and source/destination cursor variants were not repeated.
The grouped read/store sequence refused in retry10c was not used.

Fresh form: express both fixed-count record loops with real backward gotos,
keeping the existing lexical declaration scopes, accesses and record order.
Both loops are nonempty and execute the same nine and three iterations.
This tests the 2026-11-01 goto-loop ruling without a reload barrier, frame
local, pointer advance across a record boundary or reordered memory access.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original baseline | 79 | 3305 | 372 / 396 |
| Goto record loops | 96 | 8129 | 380 / 396 |

No match; record/table addressing and the size gap remain. Unchanged FUNCTIONAL.

## Resumed conversion pass, November 4 evening

The pool was revisited in ranked order, skipping only the nine barriers in the
survey. Each of the 14 other entries received new scratch forms. The 45-minute
per-function limit was not exceeded; the estimates below include initial and
resumed focused work, not the shared census/history/setup. The final START
reuse trial was a bounded follow-up after that first sweep. No permuter ran.

All forms were discarded. No source, fixture, declaration, compiler option or
name changed, and no nonzero score was treated as MATCHING. Counts include
exploratory views that were subsequently ruled out for promotion; a score is
not evidence that an overlapping view satisfies the refused-forms checklist.

### Save_image_seal

Unchanged FUNCTIONAL; approximately 6 focused minutes. Six more: clear all six real sum arrays
through counted, end-tested and do-loop cursors; reuse fully consumed seed locals as the real loop
index, or the clear index as the checksum word. Cursor initialization stays at the loop, after the
seed stores. The 11-01 cursor and 11-02 local-reuse rulings apply. Best remains 4/120, same size:
the last seed shift/OR scheduling differs. The refused early initializer is excluded.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 4 | 120 | 1828 / 1828 |
| `all_blocks_counted_sum_cursor` | 19 | 220 | 1828 / 1828 |
| `all_blocks_end_sum_cursor` | 214 | 7145 | 1836 / 1828 |
| `all_blocks_do_sum_cursor` | 105 | 4570 | 1796 / 1828 |
| `low_seed_then_loop_index` | 4 | 120 | 1828 / 1828 |
| `high_seed_then_loop_index` | 62 | 615 | 1828 / 1828 |
| `clear_index_then_word` | 70 | 480 | 1828 / 1828 |

### func_80012BC4

Unchanged FUNCTIONAL; approximately 5 focused minutes. Eight: reuse the consumed TCB offset or gp
local as the later copy index; use the real kernel KUSEG alias, a byte-stride TCB index, or a typed
saved-context subrecord with tcb/sp/gp/restore fields. The context is at its actual +0xC within the
existing 0x80 setup slot. Real multi-field views and consumed-local reuse apply. The baseline
27/1435, 192/188 B remains best; KUSEG changes instruction selection without matching. No plain read
was moved across stores.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 27 | 1435 | 192 / 188 |
| `saved_context_kseg` | 27 | 1435 | 192 / 188 |
| `saved_context_kuseg` | 34 | 1745 | 184 / 188 |
| `indexed_saved_context_kuseg` | 40 | 2200 | 172 / 188 |
| `offset_then_copy_index` | 30 | 2075 | 192 / 188 |
| `gp_then_copy_index` | 29 | 1780 | 192 / 188 |
| `kuseg_offset_copy_reuse` | 29 | 2050 | 184 / 188 |
| `kuseg_gp_copy_reuse` | 28 | 1895 | 184 / 188 |
| `tcb_byte_index_and_kuseg` | 31 | 2225 | 180 / 188 |

### func_80060618

Unchanged FUNCTIONAL; approximately 7 focused minutes. Eleven resumed forms plus the initial three:
choice increment/assignment condition and independent initial-store order; flags then choice; pad
snapshot scoped to case 3; player slot or answer then list position, separately and with the shared
draw tail. Consumed locals, independent stores and ordinary complete branch tails are the applicable
forms. Best fresh result is 27/343, 1256/1256 B; player/list register allocation and choice setup
remain. The later slot/list trial is 37/753; answer/list 36/403. No one-iteration scheduling loop.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 29 | 358 | 1256 / 1256 |
| `slot_then_list_position` | 37 | 753 | 1256 / 1256 |
| `answer_then_list_position` | 36 | 403 | 1256 / 1256 |
| `slot_list_and_shared_draw` | 56 | 748 | 1252 / 1256 |
| `answer_list_and_shared_draw` | 55 | 398 | 1252 / 1256 |
| `choice_increment` | 29 | 358 | 1256 / 1256 |
| `choice_assigned_condition` | 29 | 358 | 1256 / 1256 |
| `choice_reverse_stores_increment` | 53 | 673 | 1264 / 1256 |
| `choice_choice_flags_reuse` | 27 | 343 | 1256 / 1256 |
| `choice_increment_record_test` | 49 | 703 | 1264 / 1256 |
| `case_scoped_pad_snapshot` | 69 | 1254 | 1252 / 1256 |
| `case_pad_and_choice_increment` | 69 | 1254 | 1252 / 1256 |

### func_8006227C

Unchanged FUNCTIONAL; approximately 2 focused minutes. Seven: real packet word cursor and typed
five-word packet in for/goto loops, rotated real backedge, named loop flag constants, and a separate
consumed packed-position local. C1/C6 integer heads and libgpu links remain intact. Best 41/2160,
252/236 B. Structured loops hoist too many packet constants into a larger frame; goto forms lose the
divide-magic hoist. No parked non-loop constant or pointer round trip.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 53 | 4005 | 248 / 236 |
| `for_words_xy_reuse` | 66 | 3645 | 252 / 236 |
| `for_word_packet_xy_reuse` | 66 | 3645 | 252 / 236 |
| `goto_words_xy_reuse` | 41 | 2160 | 252 / 236 |
| `goto_word_packet_xy_reuse` | 41 | 2160 | 252 / 236 |
| `rotated_goto_xy` | 51 | 2305 | 256 / 236 |
| `rotated_goto_named_flags` | 43 | 2360 | 252 / 236 |
| `rotated_goto_position` | 44 | 2375 | 252 / 236 |

### func_80062028

Unchanged FUNCTIONAL; approximately 2 focused minutes. The same seven freshly authored digit-loop
forms as 6227C, preserving this routine's own flags and packet values. Best 41/2160, 256/240 B.
Loop-constant and quotient allocation still differ. The genuine loop constant rule applies, with no
selective scheduling barrier.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 60 | 3495 | 252 / 240 |
| `for_words_xy_reuse` | 63 | 3515 | 256 / 240 |
| `for_word_packet_xy_reuse` | 63 | 3515 | 256 / 240 |
| `goto_words_xy_reuse` | 41 | 2160 | 256 / 240 |
| `goto_word_packet_xy_reuse` | 41 | 2160 | 256 / 240 |
| `rotated_goto_xy` | 51 | 2305 | 260 / 240 |
| `rotated_goto_named_flags` | 43 | 2360 | 256 / 240 |
| `rotated_goto_position` | 44 | 2375 | 256 / 240 |

### func_80067E6C

Unchanged FUNCTIONAL; approximately 4 focused minutes. Three more: consume the restore selector
before reusing it as the first real loop index, an ordinary restore early-return branch, and both.
Best new trial 79/3405, 368/396 B, worse than baseline score 3305. Fully consumed reuse and normal
branch structure apply. The rejected grouped loads across stores, local-pair copies and old cursor
forms were not replayed.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 79 | 3305 | 372 / 396 |
| `restore_then_record_index` | 79 | 3405 | 368 / 396 |
| `restore_early_return` | 90 | 4655 | 372 / 396 |
| `early_restore_then_input_index` | 85 | 4710 | 368 / 396 |

### func_8003606C

Unchanged FUNCTIONAL; approximately 3 focused minutes. Four: a real outer goto over the two PL_WORK
array records, a byte offset over that real array, typed next-record cursors, and named
distance-limit/no-distance constants used by the loop. The original flags|1 guard is preserved. Best
score 73/3300, 560/552 B; fewest lines 60/3605, 548/552 B. Array cursor, genuine goto and
loop-constant rulings apply; no unused frame pad.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 78 | 3780 | 452 / 552 |
| `outer_goto_original_guard` | 75 | 5465 | 544 / 552 |
| `outer_goto_player_byte_offset` | 60 | 3605 | 548 / 552 |
| `outer_goto_offset_next_records` | 73 | 3300 | 560 / 552 |
| `outer_goto_offset_next_named_limits` | 73 | 3300 | 560 / 552 |

### Effect_draw_radial_lines

Unchanged FUNCTIONAL; approximately 10 focused minutes. Fourteen: real two-field arm subrecord at
three natural scopes; bounded u16 amplitude and unsigned wave height; live step/amplitude scope;
actual 32-byte allocated line packet; high-term-first packed coordinate; signed wave temporary;
selected combinations. Allocation size is independently present in game_8002D004.c. Best score
48/1330, 924/928 B; fewest lines 40/1910, 932/928 B; exact-size trial 47/1840, 928/928 B.
Multi-field records, bounded local widths and ordinary expressions apply. Primitive argument
registers, Y arithmetic and early-exit address setup still differ. No parameter narrowing or early
one-use address survives a call.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 72 | 3750 | 924 / 928 |
| `half_amp_step_function_scope` | 49 | 2020 | 928 / 928 |
| `half_amp_typed_line` | 55 | 2208 | 928 / 928 |
| `half_amp_high_first_pack` | 53 | 2028 | 928 / 928 |
| `half_amp_step_line_high` | 47 | 1840 | 928 / 928 |
| `half_amp_step_signed_wave` | 50 | 1510 | 924 / 928 |
| `half_amp_step_line_high_signed_wave` | 48 | 1330 | 924 / 928 |
| `half_amp_early_arms_step` | 40 | 1910 | 932 / 928 |
| `half_amp_early_arms_line_high` | 45 | 1786 | 932 / 928 |
| `arms_after_guard` | 73 | 3810 | 924 / 928 |
| `arms_after_base` | 73 | 3850 | 928 / 928 |
| `arms_after_loop` | 73 | 3850 | 928 / 928 |
| `late_arms_halfword_amplitude` | 55 | 2208 | 928 / 928 |
| `late_arms_unsigned_wave_height` | 73 | 3155 | 920 / 928 |
| `late_arms_halfword_amp_wave` | 56 | 1698 | 924 / 928 |

### func_800477A0

Unchanged FUNCTIONAL; approximately 4 focused minutes. Six exploratory matrix/store and
consumed-local forms: explicit eight-word matrix initialization, real diagonal stores in reverse
independent order, grey then scale, mode then angle, and independent operand reads. Best measured
54/2560, 1048/1064 B. Independent stores and consumed-local reuse are covered. The scratch
MATRIX/word union also overlaps word and halfword writes: it is not established as an approved
source layout and was discarded, not offered for promotion. No cast word access or extra ABI
argument was retained.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 72 | 3220 | 1064 / 1064 |
| `matrix_union_explicit_independent_stores` | 135 | 3690 | 1056 / 1064 |
| `matrix_union_grey_then_scale` | 54 | 2560 | 1048 / 1064 |
| `matrix_union_mode_then_angle` | 135 | 3690 | 1056 / 1064 |
| `matrix_union_both_consumed_reuses` | 54 | 2560 | 1048 / 1064 |
| `matrix_union_case1_read_order` | 135 | 3700 | 1056 / 1064 |
| `matrix_union_case1_and_scale` | 54 | 2570 | 1048 / 1064 |

### func_80061E0C

Unchanged FUNCTIONAL; approximately 30 focused minutes. Twenty-seven forms: actual C1 loaded integer
chain head; staged/header SDK operations; genuine sprite payload; true +0xC frame-count/+0x1C zenny
fields within the existing game-work prefix; P_TAG snapshots and length snapshots;
direct-memory/libgpu tag splices; real goto/for counters; deferred bound arithmetic after a
correctly timed snapshot; actual word cursor across the packet chain. Best score 45/2385, 544/540 B;
original-size/frame trial 46/2830, 540/540 B. Multi-field views, real cursors and libgpu C6
operations apply. The original whole-word tag load, header/prologue scheduling and loop register
allocation remain. The temporary tag union is not relied on as a new approved general view. No raw
PSX_LINK bypass or PS1_A/P operand-flip device.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 86 | 3626 | 552 / 540 |
| `loaded_integer_chain_head` | 86 | 3626 | 552 / 540 |
| `integer_head_staged_header` | 96 | 3466 | 568 / 540 |
| `integer_head_sprite_payload` | 86 | 3626 | 552 / 540 |
| `integer_head_staged_payload` | 96 | 3466 | 568 / 540 |
| `wholeword_saved_tag_next_link` | 63 | 3445 | 552 / 540 |
| `wholeword_chain_loop_i` | 63 | 3255 | 552 / 540 |
| `wholeword_chain_for_loop` | 63 | 3255 | 552 / 540 |
| `wholeword_chain_bound_arithmetic` | 63 | 3445 | 552 / 540 |
| `wholeword_chain_bound_and_loop_i` | 63 | 3255 | 552 / 540 |
| `saved_tag_direct_memory_tags` | 50 | 2890 | 544 / 540 |
| `saved_tag_fullword_header` | 46 | 2430 | 548 / 540 |
| `saved_length_direct_memory_tags` | 46 | 2830 | 540 / 540 |
| `saved_length_fullword_header` | 45 | 2385 | 544 / 540 |
| `saved_union_direct_memory_tags` | 50 | 2890 | 544 / 540 |
| `saved_union_fullword_header` | 46 | 2430 | 548 / 540 |
| `real_tag_objects` | 66 | 3151 | 552 / 540 |
| `real_tags_and_totals` | 55 | 3069 | 544 / 540 |
| `real_tags_totals_integer_head` | 55 | 3069 | 544 / 540 |
| `real_tags_totals_sdk_header` | 74 | 3779 | 572 / 540 |
| `real_tags_totals_staged_header` | 65 | 3059 | 560 / 540 |
| `real_tags_totals_fullword_header` | 51 | 2609 | 548 / 540 |
| `real_game_work_totals_fields` | 76 | 3544 | 544 / 540 |
| `totals_fields_word_cursor_header` | 73 | 3089 | 548 / 540 |
| `totals_fields_word_backed_header` | 73 | 3089 | 548 / 540 |
| `stored_word_cursor_and_chain` | 63 | 3445 | 552 / 540 |
| `stored_word_cursor_for_loop` | 63 | 3255 | 552 / 540 |
| `stored_word_cursor_bound_and_loop_i` | 63 | 3255 | 552 / 540 |

### func_80061C50

Unchanged FUNCTIONAL; approximately 2 focused minutes. Three: actual 40-byte cell-slot union,
original integer chain head, and consumed x local. The slot holds the existing 40-byte quad or
20-byte sprite with its real reserved stride; cursor tags use the preceding slot, not an
out-of-bounds inner array. Union and integer-head trials tie baseline 96/5235, 412/444 B; consumed-x
trial worsens it. No word/halfword overlap is required by these candidates. Packet-base folding
remains.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 96 | 5235 | 412 / 444 |
| `real_union_cell_slots` | 96 | 5235 | 412 / 444 |
| `cell_slots_loaded_integer_head` | 96 | 5235 | 412 / 444 |
| `cell_slots_consumed_x` | 99 | 5830 | 408 / 444 |

### func_80061A2C

Unchanged FUNCTIONAL; approximately 2 focused minutes. Three analogous cell-slot/head/consumed-x
forms at this routine's actual 40-byte stride. Baseline remains 111/7778, 528/548 B. This is a real
backing allocation and genuine packet cursor, not a fabricated frame view. Folded packet addresses
and frame/register allocation remain.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 111 | 7778 | 528 / 548 |
| `real_union_cell_slots` | 111 | 7778 | 528 / 548 |
| `cell_slots_loaded_integer_head` | 111 | 7778 | 528 / 548 |
| `cell_slots_consumed_x` | 113 | 8539 | 528 / 548 |

### func_8006430C

Unchanged FUNCTIONAL; approximately 3 focused minutes. Seven: explicit three flag results; flag
index consumed before third result or mode; actual 40-byte packet; real 16-byte four-field payload;
combinations. Original snapshots and flag-test call order remain. Multi-field pointers and
consumed-local reuse apply. Baseline 120/3188, 1056/1040 B remains best; payload forms reduce size
too far and alter allocation.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 120 | 3188 | 1056 / 1040 |
| `three_sequenced_flag_results` | 120 | 3188 | 1056 / 1040 |
| `flag_index_then_third_result` | 179 | 4793 | 1068 / 1040 |
| `consumed_flag_index_then_mode` | 167 | 4638 | 1068 / 1040 |
| `packet_and_three_results` | 120 | 3188 | 1056 / 1040 |
| `payload_and_three_results` | 141 | 4669 | 1020 / 1040 |
| `packet_third_result_reuse` | 179 | 4793 | 1068 / 1040 |
| `payload_and_mode_reuse` | 148 | 4848 | 1020 / 1040 |

### func_80047354

Unchanged FUNCTIONAL; approximately 3 focused minutes. Two: genuine whole 0x48 effect record with
real matrix and 4-byte-aligned position; alias-safe two-word position snapshots through memcpy for
overlapping child destinations; explicit first mode arms. No cast word accesses. Best fresh line
count 133/10346, 752/848 B is worse in score than baseline 153/9548, 768/848 B. Real records,
ordinary switch arms and defined overlap handling apply; matrix/case allocation and original frame
remain.

| Resumed scratch form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Isolated baseline | 153 | 9548 | 768 / 848 |
| `real_effect_record_aligned_position` | 160 | 11736 | 716 / 848 |
| `aligned_position_explicit_default` | 133 | 10346 | 752 / 848 |

## Exclusion recheck and refused-forms checklist

The nine untried entries retain the survey barriers. The two absolute/gp tiny
functions and mixed-ownership 37440 need a protected D1 change. 67D10 has an
empty original 0x30 frame with no qualifying sibling. 137D4 has prior typed
OT/index/sum trials and extensive prior search; no newly permitted form was
identified. 3450C/346AC cannot recover stale stack arguments using defined C
with the existing ABI. 34EB8 has an unused vector area and independently
allocated walkers; 346AC's original 0x38 frame does not cover its 0x90 frame.
35C90's original 0xA8 frame includes an unexplained 0x30; its old expanded
match used refused pads, while the pad-free expanded form has a 0x78 frame.
Producer/consumer relationships alone do not establish a shared frame slot.

Promotion gate applied: defined C and original ABI; real object extent and
array bounds; no unwritten stack reads, padding or invented layout; no cast
word access or overlapping word/halfword view device; no early plain read
across stores; no early one-use pointer across a call; no memmap game variable;
no const without a genuine loop; no narrowed parameter; no PS1 round-trip or
C6 bypass; exact normal linked match before make check and a separate [sym]
pass. There were no promotions, so no naming pass or fixture retirement.

## Complete survey, in closest-first order

Every row remains FUNCTIONAL at the base revision above. The figures are the
whole-unit NON_MATCHING survey, not the isolated controls above. Screened-only
rows have zero conversion minutes; their scoring/history time is shared.

| Function | Lines / score | C / expected bytes | Disposition / controlling prior evidence |
| --- | --- | --- | --- |
| `Frame_vsync_cb` | 7 / 340 | 36 / 40 | Untried: counter addressing needs a D1 change; no setting change authorized. mainfix1, retry12c, solsw59. |
| `func_800133D8` | 9 / 345 | 52 / 64 | Untried: absolute-store boundary at configured -G32; prior views already exhausted. mainfix1, mainretry3, retry12c, solsw59. |
| `func_80067D10` | 10 / 50 | 264 / 264 | Untried: unused pad has no established qualifying original sibling. Removing/resizing it is already logged. retry3a, retry10c, solsw53, retry14b; 11-03/11-04 single-sibling limits. |
| `func_800137D4` | 13 / 275 | 188 / 188 | Untried: OT base/index register swap and addition order. Typed rows, table base, integer head and tail-first forms already logged. mainninth1, solsw9/59, retry12c. No C6 bypass or pointer round trip. |
| `Save_image_seal` | 19 / 195 | 1828 / 1828 | Fresh miss above. Initial miss above; 11-02 local reuse. solsw53's refused placement form stays refused. |
| `func_80012BC4` | 29 / 1445 | 192 / 188 | Fresh miss above. Prior screen: TCB-base reload and gp allocation. Cursor, named status and kernel-table forms already logged. mainninth1, solsw9/59, retry12c. No hoisted plain read across stores (11-04). |
| `func_80060618` | 29 / 358 | 1256 / 1256 | Fresh miss above. Initial miss above; 11-02 local reuse. No one-iteration scheduling loop. |
| `func_80037440` | 44 / 2560 | 240 / 244 | Untried: mixed gp byte/word ownership of Actor_effect_counts_by_class; no D1 authorization. mainretry2, functd7, retry10c, solsw70. |
| `func_8003450C` | 51 / 2893 | 416 / 416 | Untried: defined third keep argument and zero policy represent original stack residue; a two-argument/unset-local form is not defined C. mainfix1, maintwentyfifth1, retry10c. |
| `func_8006227C` | 53 / 4005 | 248 / 236 | Fresh miss above. Prior screen: quotient/packet scheduling; goto and constant forms already logged. mainrule1, retry10d, solsw21/31. |
| `func_80062028` | 60 / 3495 | 252 / 240 | Fresh miss above. Prior screen: digit-loop constants and frame; structured/goto and hoisting forms exhausted. mainold1, retry10d, solsw21/31. |
| `func_80067E6C` | 76 / 3285 | 372 / 396 | Fresh miss above. Initial miss above; 11-01 real goto loops. No grouped read/store device. |
| `func_8003606C` | 78 / 3795 | 452 / 552 | Fresh miss above. Prior screen: cursor/strength reduction and original frame. Typed array and paired-cursor forms already logged. mainuntried1, mainretry4/5, solsw48/70. |
| `Effect_draw_radial_lines` | 79 / 3785 | 924 / 928 | Fresh miss above. Prior screen: radial record, index width, phase and arithmetic variants exhausted. maintwentieth1, mainretry5, solsw64. |
| `func_800477A0` | 88 / 3270 | 1064 / 1064 | Fresh miss above. Prior screen: matrix/call allocation; typed matrix and consumed selector-to-grey reuse already logged. mainbig5, solsw37/64. |
| `func_80061E0C` | 90 / 3661 | 552 / 540 | Fresh miss above. Prior screen: primitive/tag and entry-pointer allocation. Typed packet/cursor forms exhausted. mainrule1, solsw21/31. |
| `func_80061C50` | 96 / 5235 | 412 / 444 | Fresh miss above. Prior screen: folded packet addresses and register allocation. Prior typed packet forms did not match. mainsecond2, solsw21/31. |
| `func_80061A2C` | 111 / 7778 | 528 / 548 | Fresh miss above. Prior screen: packet-base folding and frame; typed packet/vertex/advance variants already logged. mainretry4, solsw21/31. |
| `func_8006430C` | 120 / 3188 | 1056 / 1040 | Fresh miss above. Prior screen: texture/size subrecord with distinct fields already ties; packet/entry/frame allocation remains. mainbig5, solsw53. |
| `func_80047354` | 153 / 9548 | 768 / 848 | Fresh miss above. Prior screen: mode snapshots, switch tails and matrix forms already logged. maintwentieth1, mainretry5, solsw64. |
| `func_80034EB8` | 173 / 7411 | 1420 / 1444 | Untried: unused SVECTOR area and independent walkers; no new single-sibling explanation. maintwentysecond1, mainbig5, solsw70. |
| `func_80035C90` | 226 / 18654 | 584 / 988 | Untried: expanded form/frame gap unsupported; typed cursor and frame investigations already logged. maintwelfth1, mainrule1, solsw48/70. |
| `func_800346AC` | 368 / 23259 | 2368 / 2060 | Untried: smaller stale-stack form reads an unset local. Defined keep argument remains; no ABI/UB workaround. mainbig5, maintwentyfifth1, retry10c. |

## Family, naming and follow-up

`tools/families.py --json` found one exact family containing an owned main
function: 40 B `main:Frame_vsync_cb`, with foreign copy `logo:Logo_vsync_cb`.
The foreign copy was untouched. No second member is inside this pool and no
promoted form exists to port.

No function finished in a new tier, so no naming pass, symbol/table proposal or
fixture retirement is due. `docs/naming-log.md` records this disposition under
`## m7-solsw98 r1`. No uncertain form is proposed as MATCHING and no new ruling
question is raised. The remaining blockers above are follow-up evidence, not
requests to reopen protected compiler settings or other lanes.

Final checks and the exact tested revision are in `.team/m7-solsw98-report.md`.
