# m7-solsw99 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`; branch `solsw99`.
`Actor_bone_pose_build` and `Dbg_menu_step_headgear` are promoted to plain C; other production bodies and all existing
fixtures are retained. No compiler setting, public prototype, shared type,
symbol, claim row or foreign source file was changed.
No permuter, farm test or local PC test ran.

## Measurement conditions

The complete pool census requested `tools/diff.py FUNC --nonmatching` after
`make expected`. Successful measurements use the current linked main ELF and
configured per-file compiler settings. `actor_anim.c`, `game_8001DD88.c`,
`game_8006259C.c` and `game_80063BA8.c` use -G32; the remaining assigned files
have existing -G0 overrides. All use their configured -O2 pipeline.

Inside the sandbox the legacy compiler emitted no assembly and MASPSX reported
missing `-G0` or `-G32` input files. Those setup failures are excluded from the
figures; the same commands succeeded outside the sandbox. No build setting was
changed to compensate.

Fresh handwritten probes live only in ignored `.team/m7-solsw99-probes/`
and `.team/m7-solsw99-resumed-probes/`.
They replace just the selected NON_MATCHING group in a temporary translation
unit, leaving other FUNCTIONAL bodies as assembly. `gprobe.compile_c` resolves
settings from the original source path; `diff.diff_function` compares the
result against the expected object with the fresh linked ELF and original
symbol resolver. Every trial has an isolated control. No by-name fallback,
generated search or ASM-versus-ASM score is credited as a C improvement.

## Initial miss, subsequently promoted: Dbg_menu_step_headgear

Prior: `hard-m7-statefam1.md`, `hard-m7-retry11a.md`,
`hard-m7-retry11b.md` and `hard-m7-solsw70.md`. Earlier parked hold constants,
dead counter assignments, constant scopes, row-count constants and reverse
row cursors were not repeated.

Fresh form: make a hold value other than 2 jump directly to the real row-print
tail, leaving the complete held-input processing block on the fallthrough
path. This is ordinary control flow; no empty block, early read, constant local
or reload barrier is introduced. The existing typed sub-record is unchanged.

| Isolated resolved form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| Unchanged control | 4 | 275 | 720 / 720 |
| Guard exit to row printing | 4 | 275 | 720 / 720 |

The hold-immediate placement still differs. Unchanged FUNCTIONAL; shared
`Dbg_menu_step` fixture retained. About 2 focused minutes including history
and original-assembly inspection; common setup excluded.

## Fresh miss: func_80062CF0

Prior: `hard-m7-lastasm1.md`, `hard-m7-retry10a.md`,
`hard-m7-statefam1.md` and `hard-m7-solsw32.md`. Their print-loop spellings,
comma-expression clear, row-expression variants and text-row-only cursor were
not repeated. The known exact form reads the flag word before an independent
clear with no intervening opaque call, which the 11-03 early-load ruling does
not permit.

Fresh forms walk the real `D_8008DBF4[][4]` rows through a typed pointer, then
walk both that flag table and `D_8008DBF8[][16]` through separate typed pointers.
Each pointer advances exactly once per row. The clear still precedes the flag
read, both call arguments remain native pointers/values, and no pointer moves
before an array's beginning. The 11-01 typed-array cursor ruling is the basis.

| Isolated resolved form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| Unchanged control | 5 | 265 | 872 / 872 |
| Flag-row cursor; indexed text row | 59 | 1262 | 884 / 872 |
| Flag-row and text-row cursors | 62 | 1492 | 884 / 872 |

Both fresh forms regress. Unchanged FUNCTIONAL; shared `Mode_menu_step`
fixture retained. About 2 focused minutes including history and original
assembly; common setup excluded.

## Fresh miss: Player_post_request

Prior: `hard-m7-mainseventh1.md`, `hard-m7-retry11b.md` and
`hard-m7-solsw21.md`, `hard-m7-solsw34.md`, `hard-m7-solsw48.md`,
`hard-m7-solsw60.md`. Defined request views and store-order trials were already
logged. The negative `D_800987B1[-1]` store that matched is outside its array
object and remains refused; it was not tried.

Fresh form: replace the branch choosing halfword 0 or 2 with the direct value
`flags & 2`. This preserves every store's order and the original full-width
parameter. Both branches' outputs equal that masked value for every input;
there is no cast word store, early read, aliasing declaration or frame local.

| Isolated resolved form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| Unchanged control | 5 | 125 | 100 / 104 |
| Direct masked halfword value | 16 | 1070 | 88 / 104 |

The simplified form loses the target branch shape and does not fix the active
byte's addressing. Unchanged FUNCTIONAL, existing fixture state retained.
About 1 focused minute, excluding common setup. This is an ordinary expression
simplification, not an extension of the mask-local exception.

## Complete pool disposition

**2 promoted / 8 fresh misses / 5 untried with a new source form.** The five
include four standalone functions and one inline helper with no independent
expected symbol. All fifteen entries were requested in the census; fourteen
received valid measurements. The helper's lookup error is not a zero score.
Every unchanged row retains the base source revision recorded above. Figures are
resolved whole-unit NON_MATCHING lines / score / built:original bytes.

| Entry | Initial measurement | Disposition / boundary and earlier evidence |
| --- | --- | --- |
| `Pose_slot` | No standalone function symbol | Untried helper. Static inline within `func_800329D4`'s FUNCTIONAL group, called twice by that non-pool function. No parent conversion or helper edit is authorized. |
| `Actor_bone_pose_build` | 0 / 0 / 512:512 | MATCHING: the resumed original-sibling audit below proves the whole sp+0x30..0x37 gap with func_800329D4. Earlier narrower pose audits missed that decoder; `hard-m7-mainsecond2.md`, `hard-m7-solsw33.md`, `hard-m7-retry12b.md`. |
| `func_80035508` | 0 / 0 / 232:232 | Untried: unused `sxy[1]` frame word; replacing it with a vector is the same padding device. `hard-m7-retry12b.md`, `hard-m7-solsw53.md`, `hard-m7-solsw59.md`. |
| `Dbg_menu_step_headgear` | 4 / 275 / 720:720 | MATCHING in the resumed pass below: ascending independent row-colour stores retain the hold immediate naturally; no parked constant. |
| `Player_post_request` | 5 / 125 / 100:104 | Fresh miss above. No negative subscript or new extern alias. |
| `func_80062CF0` | 5 / 265 / 872:872 | Fresh misses above. Early row read across a clear is not an opaque-call load. |
| `func_8001E4C4` | 6 / 38 / 140:140 | Fresh miss in the resumed pass below: second cursor/counter saved registers still swap. Earlier sentinel, loop, counter width, cursor, goto and complete update arms are logged in `hard-m7-retry12c.md`, `hard-m7-solsw29.md`, `hard-m7-solsw50.md`. |
| `Stage_choice_setup` | 13 / 710 / 764:764 | Fresh resumed miss below: real multi-field Game_work views avoid the scalar alias; complete clean views still miss. The exact request-only diagnostic retains the old backward/raw accesses and is not eligible. `hard-m7-retry10a.md`, `hard-m7-solsw27.md`, `hard-m7-solsw65.md`. No D1 or game-variable memmap workaround. |
| `func_8001DD88` | 15 / 1275 / 56:56 | Untried: absolute stream-byte access versus configured -G32 and required overlapping-stream order. `hard-m7-mainrule1.md`, `hard-m7-solsw64.md`. No compiler-setting change. |
| `func_80035724` | 17 / 1000 / 432:452 | Fresh resumed miss below: real effect fields, complete arms and consumed parameters still miss; no qualifying same-offset frame witness established. Earlier typed coordinates, complete arms, widths and hit-slot placements: `hard-m7-retry12b.md`, `hard-m7-solsw53.md`, `hard-m7-solsw59.md`. |
| `Title_menu_tabs_draw` | 25 / 1115 / 1360:1364 | Fresh resumed miss: best 5 / 35 / 1364:1364; the CLUT branch shape now matches, but palette-index registers still differ. Complete tab/plate-link arms were already measured. `hard-m7-maintwelfth1.md`, `hard-m7-solsw51.md`, `hard-m7-solsw69.md`. |
| `func_8001E968` | 26 / 143 / 384:384 | Fresh resumed miss below: isolated control and best stay 20 / 108 / 384:384. Real multi-field views, per-word aggregates, byte deserialization, consumed-value reuse and complete case bodies do not match. Earlier typed input, helpers, table-store order and direct returns: `hard-m7-retry12c.md`, `hard-m7-solsw10.md`, `hard-m7-solsw50.md`, `hard-m7-solsw68.md`. No empty reload boundary. |
| `func_80063C30` | 31 / 823 / 704:704 | Fresh resumed miss below: isolated control and best 12 / 728 / 704:704. Consumed active/phase/player-flag values and byte deserialization do not fix the separate initial byte load. Earlier defined views: exact negative array index remains UB. `hard-m7-mainseventh1.md`, `hard-m7-retry11b.md`, `hard-m7-solsw60.md`. |
| `func_8001E550` | 63 / 2503 / 364:368 | Untried: original fourth vector word is unwritten and consumed by callees. Keep the defined zero; `hard-m7-retry12c.md`, `hard-m7-solsw50.md`, `hard-m7-solsw68.md`. |
| `func_80033F04` | 98 / 3498 / 780:696 | Untried: gp-relative globals versus absolute member offsets. Single-member wrappers and pointer-order forms were already refused/exhausted; `hard-ptrorder.md`, `hard-m7-retry12b.md`, `hard-m7-solsw10.md`. |

`tools/families.py --json` found no normalized assembly family containing any
standalone pool entry. There are no copies to port or foreign family members
to list. Similar menu and pose routines are not exact assembly-family copies.

The bone and two-row menu promotions drop their NON_MATCHING wrappers. Existing fixtures are retained;
no fixture is removed or retired. Naming is a separate following commit. No new ruling-dependent form is proposed.
For future assignment, `Pose_slot` must be considered together with its actual
parent `func_800329D4`; this task deliberately does not broaden that ownership.


## Resumed conversion pass: func_8001E4C4

The orchestrator clarified at 21:10 PST on 2026-11-04 that the conversion cutoff
is 02:00 on November 5, with the report due at 02:30. The earlier documentation
commits are retained; this continuation revisits all candidates without a firm
semantic, ownership or compiler-setting exclusion, closest first.

Earlier history for this function: `hard-m7-mainsmall1.md`,
`hard-m7-maineighteenth1.md`, `hard-m7-swfix21.md`,
`hard-m7-mainretry3.md`, `hard-m7-solsw10.md`, `hard-m7-solsw29.md`,
`hard-m7-solsw50.md`. In particular, the empty one-shot increment wrapper and
self-assignment in a call argument remain refused and were not used.

The fresh termination variants omit pointless advancement of local cursors
once the eighth entry has finished, or handle the skip sentinel with a switch.
Additional bounded diagnostics measure one indexed table with one cursor, an
unsigned full-width counter interpreted as signed at the bound, and a real
load-and-exit condition. The word-loaded-byte diagnostic overlaps the previously
logged width investigation and is not credited as a new opening. No end pointer
beyond a possibly short sentinel-terminated input is formed in the source.

| Isolated resolved form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| Unchanged control | 6 | 38 | 140 / 140 |
| Return at eighth entry before cursor advancement | 19 | 851 | 152 / 140 |
| Switch on skip sentinel | 6 | 38 | 140 / 140 |
| Full-width loaded bytes, diagnostic | 11 | 308 | 140 / 140 |
| Complete skip/normal arms with terminal exit | 19 | 991 | 152 / 140 |
| Indexed first table, second-table cursor | 13 | 641 | 136 / 140 |
| First-table cursor, indexed second table | 14 | 641 | 136 / 140 |
| Unsigned counter, signed bound interpretation | 6 | 38 | 140 / 140 |
| Load in the real exit condition | 6 | 38 | 140 / 140 |

The ordinary control-flow, typed-array cursor and full-width counter forms do
not remove the saved-register swap. Best remains 6 / 38 / 140:140 B. The terminal
forms instead keep an additional bound register and alter the target loop.
No source or fixture change is retained. Approximately 9 focused minutes for
the resumed history, original assembly and eight measured alternatives.


## Promotion: Actor_bone_pose_build, newly proved original sibling

The earlier exclusion is superseded by a broader, semantically relevant sibling
audit. `func_800329D4` is the pose decoder immediately preceding this function
in main/actor_anim.c: Actor_anim_start and the animation tick call it before
Actor_pose_build, and its decoded scratchpad vectors are the rotations used by
the bone builder. It is selected for that producer/consumer relationship, not
merely for a large frame. Its original assembly is unchanged and was read only.

One original sibling alone covers the whole gap:

- `Actor_bone_pose_build`: original frame 0x78; the unused interval is sp+0x30..0x37,
  between the scale VECTOR at +0x20 and the position SVECTOR at +0x38.
- `func_800329D4`: original frame 0xC8. All twenty instructions referencing sp
  are the allocation/deallocation and nine register saves/restores. Saves start
  at +0xA0; no address of a stack local is formed and no other stack offset is
  accessed. Thus its complete +0x10..0x9F local interval is unused, including
  every byte of +0x30..0x37.
- Its only two calls both call func_80017684 with three register arguments;
  their destinations are scratchpad +0x164 and +0x1D0. No pointer into the
  sibling's unused local interval escapes. Even the argument home area is
  below the proved interval.

This is the 11-02 original-sibling rule, with the 11-03 requirement that one
sibling cover the complete same-offset gap. Both functions are in main, and
no union of sibling gaps or cross-overlay evidence is used. The same-offset
coverage rule does not require the total frame sizes to be equal. The earlier
Actor_joint_pose_build and func_80033D80 matrix frames remain non-witnesses.

The retained C also removes undefined signed shifts and signed overflow:
unsigned PS1_SLLV operands model low-word left shifts and the low five count
bits on PC; translation and weighted-point additions wrap through u32 before
signed interpretation. The matrix index shift is unsigned. Actor_pose_build's
call sites supply bone indices 0..14, the bounds of the fifteen matrices and
points in the actor record. Raw record runs carry the PS1-layout offsets.

The helpers' read contracts were inspected in src/pc/psyq/libgte.c:
ApplyMatrix reads the position's first three halfwords and writes three words;
MulMatrix reads only the nine rotation halfwords written by RotMatrix; and
ScaleMatrix reads the three initialized scale words. No uninitialized pad or
translation member of a local is consumed. The scratchpad MATRIX is existing
initialized arena storage, rather than an uninitialized local aggregate copy.

| Isolated resolved form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| Existing guarded body | 0 | 0 | 512 / 512 |
| Defined variable shifts | 0 | 0 | 512 / 512 |
| Defined low-word additions | 0 | 0 | 512 / 512 |
| Both defined forms | 0 | 0 | 512 / 512 |

The production form additionally uses an unsigned matrix-index shift and one
real s32 uniform_scale value for all three scale components. That last change
applies formlint's PLAIN MATCHES result without adding an early field read.
Normal relinked `tools/diff.py Actor_bone_pose_build`: MATCH, 512 B. The per-file PC
syntax/lint check passes. No standalone fixture exists to retire; the shared
Actor_pose_build assembly-model fixture is retained. No local PC test ran.

formlint now reports 0 PLAIN MATCHES and 0 NEEDED without a comment. Its one
NOT TESTED attempt tries to cache the `MATRIX.t` array as a new array local;
that generated assignment is not valid C and is not a retained-source finding.
The earlier setup attempt raced build.ninja regeneration, causing an unknown
expected target; make expected and a sequential rerun resolved that setup error.


## Resumed miss: Title_menu_tabs_draw

About 42 active minutes across 21:18..21:31 and 21:52..22:20 PST; the intervening
bone proof, promotion and naming pass are excluded. No menu source change is
retained. The existing assembly-derived Title_menu_tabs_draw fixture remains.

The best full-width ordinary-C form is **5 lines / score 35 / 1364:1364 B**, up
from the resolved 25 / 1115 / 1360:1364 control. It takes the plate packet through
p++ at AddPrim, supplies the fourth tab's display-buffer expression directly in
the call argument, and derives a real selected palette entry t+1 before the
existing default-first choice of GetClut calls. The compiler shares the call.
This preserves all packet writes and both reads of the mode byte around the
opaque GetClut call. No parameter is narrowed; signed multiplication stays
within the range implied by the signed-byte mode. Only base/selected palette
register assignments still differ; the complete target instruction extent and
branch shape are recovered. This is not MATCHING.

The probes cover real primitive cursors, actual palette choices, complete call
arms and joins, the 11-02 consumed-value reuse, and an honest Game_work prefix
with its real fields +0x18 and +0x5B (the documented record is 0x210 bytes).
The typed pointer uses both distinct fields across calls under the 10-26 rule;
inline and early forms tie the best, while a late pointer regresses. That view,
its new declaration and its possible cross-declaration exception work are not
retained. No exception or shared type was edited.

The following table records every measured alternative, not an automated
permutation search. Forms are handwritten. All figures are isolated resolved
comparisons against the same object and current linked ELF. Setup failures
(C89 declaration placement and a scratch rewrite selecting two conditionals)
were corrected before the corresponding successful measurements.

One readonly-entry diagnostic incorrectly moved the mode load above GetTPage;
it is explicitly excluded as a source-order violation. The corrected readonly
scope keeps the load after GetTPage and before GetClut. The three final s16
computed-value diagnostics were considered questions only; none matched and
none is retained or used as a new ruling. No register hint, fake alias, reload
barrier, parked numeric constant, compiler flag, or permuter was used.

| Explicit form | Lines | Score | Built / original B | Disposition |
| --- | ---: | ---: | ---: | --- |
| `explicit_scale_labels` | 21 | 945 | 1356 / 1364 | miss |
| `selected_unsigned_scale_call` | 16 | 1100 | 1364 / 1364 | miss |
| `nested_selected_scale` | 21 | 945 | 1356 / 1364 | miss |
| `distinct_clut_coordinate` | 20 | 930 | 1356 / 1364 | miss |
| `complete_default_link` | 25 | 1115 | 1360 / 1364 | miss |
| `default_link_plate_cursor` | 20 | 930 | 1356 / 1364 | miss |
| `complete_case1_link_plate_cursor` | 20 | 1130 | 1368 / 1364 | miss |
| `default_and_case1_link_plate_cursor` | 20 | 1130 | 1368 / 1364 | miss |
| `default_unsigned_scale_call` | 16 | 1100 | 1364 / 1364 | miss |
| `default_first_mixed_scale_calls` | 16 | 915 | 1364 / 1364 | miss |
| `conditional_call_results` | 16 | 1100 | 1364 / 1364 | miss |
| `conditional_call_results_unsigned_default` | 16 | 1100 | 1364 / 1364 | miss |
| `selection_reused_in_default_call` | 29 | 1173 | 1364 / 1364 | miss |
| `selection_reused_in_selected_call` | 29 | 1173 | 1364 / 1364 | miss |
| `coordinate_reused_in_each_call_arm` | 16 | 1100 | 1364 / 1364 | miss |
| `direct_fourth_db_and_cursor` | 17 | 475 | 1356 / 1364 | miss |
| `direct_fourth_db_old_cursor` | 17 | 475 | 1356 / 1364 | miss |
| `captured_fourth_slot` | 17 | 475 | 1356 / 1364 | miss |
| `selected_unsigned_direct_db` | 8 | 620 | 1364 / 1364 | miss |
| `selected_unsigned_captured_slot` | 8 | 620 | 1364 / 1364 | miss |
| `direct_both_tail_db` | 17 | 475 | 1356 / 1364 | miss |
| `selected_unsigned_direct_both_db` | 8 | 620 | 1364 / 1364 | miss |
| `scaled_selected_initializer` | 223 | 6217 | 1336 / 1364 | miss |
| `scaled_default_initializer` | 223 | 6262 | 1336 / 1364 | miss |
| `pixel_selected_bias` | 223 | 6187 | 1332 / 1364 | miss |
| `pixel_default_bias` | 223 | 6667 | 1328 / 1364 | miss |
| `unscaled_default_bias` | 223 | 6227 | 1328 / 1364 | miss |
| `default_first_direct_db` | 8 | 435 | 1364 / 1364 | miss |
| `default_first_conditional_calls` | 8 | 435 | 1364 / 1364 | miss |
| `two_pixel_choices` | 224 | 6767 | 1340 / 1364 | miss |
| `two_entry_choices_branch_calls` | 17 | 630 | 1360 / 1364 | miss |
| `pixel_choice_record` | 222 | 7191 | 1340 / 1364 | miss |
| `pixel_choice_array` | 223 | 7431 | 1344 / 1364 | miss |
| `entry_reused_default_arm` | 8 | 435 | 1364 / 1364 | miss |
| `entry_reused_selected_arm` | 8 | 435 | 1364 / 1364 | miss |
| `readonly_entry_branch_calls` | 25 | 1220 | 1352 / 1364 | excluded: wrong load order |
| `selected_entry_before_default_first_calls` | 5 | 35 | 1364 / 1364 | miss |
| `selected_entry_before_selected_first_calls` | 6 | 420 | 1364 / 1364 | miss |
| `selected_entry_conditional_call_results` | 5 | 35 | 1364 / 1364 | miss |
| `normal_entry_before_default_first_calls` | 6 | 230 | 1364 / 1364 | miss |
| `selected_entry_and_default_value_reuse` | 5 | 35 | 1364 / 1364 | miss |
| `selected_entry_adjacent_palette` | 5 | 35 | 1364 / 1364 | miss |
| `scoped_readonly_clut_entry` | 8 | 435 | 1364 / 1364 | miss |
| `selected_decl_before_base` | 5 | 35 | 1364 / 1364 | miss |
| `selected_index_function_scope` | 5 | 35 | 1364 / 1364 | miss |
| `base_index_function_scope` | 5 | 35 | 1364 / 1364 | miss |
| `both_indices_function_scope` | 5 | 35 | 1364 / 1364 | miss |
| `both_indices_function_scope_selected_first` | 5 | 35 | 1364 / 1364 | miss |
| `selected_index_first_local` | 5 | 35 | 1364 / 1364 | miss |
| `selected_entry_switch_default_first` | 5 | 35 | 1364 / 1364 | miss |
| `selected_entry_switch_selected_first` | 6 | 420 | 1364 / 1364 | miss |
| `typed_clut_result_join` | 5 | 35 | 1364 / 1364 | miss |
| `selected_entry_real_call_labels` | 5 | 35 | 1364 / 1364 | miss |
| `selected_entry_unsigned_base_shift` | 5 | 35 | 1364 / 1364 | miss |
| `readonly_palette_choices_original_load` | 5 | 35 | 1364 / 1364 | miss |
| `game_work_fields_inline` | 5 | 35 | 1364 / 1364 | miss |
| `game_work_typed_pointer_late` | 38 | 1655 | 1360 / 1364 | miss |
| `game_work_typed_pointer_early` | 5 | 35 | 1364 / 1364 | miss |
| `phase_snapshot_selected_first` | 5 | 35 | 1364 / 1364 | miss |
| `phase_snapshot_base_first` | 5 | 35 | 1364 / 1364 | miss |
| `phase_value_reused_for_palette_base` | 5 | 35 | 1364 / 1364 | miss |
| `phase_reuse_adjacent_palette_outputs` | 16 | 195 | 1360 / 1364 | miss |
| `full_word_unsigned_base` | 5 | 35 | 1364 / 1364 | miss |
| `full_word_unsigned_selected` | 5 | 35 | 1364 / 1364 | miss |
| `take_packet_from_cursor` | 122 | 1388 | 1364 / 1364 | miss |
| `packet_then_advance_before_link` | 60 | 1285 | 1364 / 1364 | miss |
| `packet_then_advance_after_link` | 60 | 505 | 1364 / 1364 | miss |
| `bounded_s16_palette_base_question` | 5 | 35 | 1364 / 1364 | diagnostic only; no ruling requested |
| `bounded_s16_selected_entry_question` | 5 | 35 | 1364 / 1364 | diagnostic only; no ruling requested |
| `bounded_s16_both_entries_question` | 7 | 620 | 1364 / 1364 | diagnostic only; no ruling requested |
| `fourth_cursor_postincrement` | 25 | 1115 | 1360 / 1364 | miss |
| `plate_cursor_postincrement` | 20 | 930 | 1356 / 1364 | miss |
| `both_tail_postincrements` | 20 | 930 | 1356 / 1364 | miss |
| `every_packet_postincrement` | 20 | 930 | 1356 / 1364 | miss |
| `selection_reused_for_coordinate` | 38 | 1188 | 1360 / 1364 | miss |
| `coordinate_reused_for_clut` | 25 | 1115 | 1360 / 1364 | miss |
| `selection_reuse_with_postincrements` | 33 | 1003 | 1356 / 1364 | miss |


## Resumed conversion pass: func_8001E968

About 37 focused minutes (22:23–23:00 PST). The isolated control is 20 lines,
score 108, 384/384 bytes; the census activated other NON_MATCHING groups and
reported 26/143. These contexts are kept distinct. The source and its existing
ASM-model fixture remain unchanged. No empty reload block, one-use early
address, register hint or compiler setting was used.

The fresh forms use the actual ObjHdr, StgPos and StgPos32 subrecords, then an
eight-byte serialized input and a real actor prefix whose asserted offsets
are +0x14, +0x1C, +0x38 and +0x54. Both source words remain separate operations:
no eight-byte snapshot is taken across a potentially overlapping store. The
+4 halfword remains read before the +0x54/+0x58 zero stores, matching the
fixture's input/actor overlap cases. Full typed forms remove the cast word
accesses. Per-word union assignments and memcpy through disjoint local word
and halfword objects are also measured. No shared type, declaration exception
or production view is retained.

Consumed class/kind/source values are reused only after their previous meaning
is finished (11-02); complete allocation arms and real forward dispatch labels
are ordinary control flow. Null guards retain the actual fill sequence. Raw
or partial-view diagnostics still have old cast word accesses and would not
qualify for promotion even if their score had reached zero. The best remains
the control: the original keeps the input in s0 and the result in s1, while
the compiler swaps them. Fully typed forms also change load/store scheduling
and result-pointer coalescing. None matches.

| Explicit form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| `real_object_header` | 20 | 108 | 384 / 384 |
| `real_rotation_and_fixed_subrecords` | 20 | 108 | 384 / 384 |
| `typed_actor_prefix_diagnostic` | 20 | 108 | 384 / 384 |
| `typed_extra_and_actor_prefix` | 64 | 4155 | 364 / 384 |
| `typed_extra_actor_and_result` | 64 | 4155 | 364 / 384 |
| `header_rotation_fixed_views` | 20 | 108 | 384 / 384 |
| `paired_extra_and_actor` | 64 | 4155 | 364 / 384 |
| `paired_source_initialized_first` | 66 | 4173 | 364 / 384 |
| `paired_actor_result_type` | 64 | 4155 | 364 / 384 |
| `paired_full_word_h4` | 64 | 4155 | 364 / 384 |
| `source_parameter_reused_as_table_value_diagnostic` | 20 | 108 | 384 / 384 |
| `class_parameter_reused_for_h4_diagnostic` | 21 | 118 | 384 / 384 |
| `kind_parameter_reused_for_h4_diagnostic` | 21 | 118 | 384 / 384 |
| `paired_source_reused_as_table_value` | 75 | 4655 | 376 / 384 |
| `paired_class_reused_for_h4` | 64 | 4155 | 364 / 384 |
| `paired_kind_reused_for_h4` | 64 | 4155 | 364 / 384 |
| `per_word_aggregate_copies` | 64 | 4155 | 364 / 384 |
| `aggregate_source_reused_as_table_value` | 75 | 4655 | 376 / 384 |
| `aggregate_class_reused_for_h4` | 64 | 4155 | 364 / 384 |
| `aggregate_kind_reused_for_h4` | 64 | 4155 | 364 / 384 |
| `case_result_clears_before_allocation_diagnostic` | 33 | 1127 | 380 / 384 |
| `case_result_clears_after_allocation_diagnostic` | 27 | 672 | 380 / 384 |
| `complete_class20_diagnostic` | 20 | 108 | 384 / 384 |
| `complete_class40_diagnostic` | 20 | 108 | 384 / 384 |
| `complete_class60_diagnostic` | 20 | 108 | 384 / 384 |
| `complete_all_classes_diagnostic` | 20 | 108 | 384 / 384 |
| `typed_complete_class20` | 65 | 3965 | 364 / 384 |
| `typed_complete_class40` | 65 | 3965 | 364 / 384 |
| `typed_complete_class60` | 65 | 3965 | 364 / 384 |
| `typed_complete_all_classes` | 67 | 3983 | 364 / 384 |
| `common_null_guard_diagnostic` | 38 | 1138 | 412 / 384 |
| `special_null_guard_diagnostic` | 36 | 1313 | 412 / 384 |
| `both_null_guards_diagnostic` | 38 | 1058 | 400 / 384 |
| `real_class_dispatch_labels_diagnostic` | 20 | 108 | 384 / 384 |
| `typed_common_null_guard` | 66 | 4835 | 380 / 384 |
| `typed_special_null_guard` | 64 | 5350 | 380 / 384 |
| `typed_both_null_guards` | 64 | 5448 | 380 / 384 |
| `typed_real_class_dispatch_labels` | 64 | 4155 | 364 / 384 |
| `serialized_word_local_copies` | 69 | 3100 | 380 / 384 |
| `serialized_word_and_halfword_local_copies` | 49 | 1825 | 412 / 384 |


## Resumed conversion pass: func_80063C30

About 6 focused minutes (23:00–23:06 PST). Isolated control: 12 differing lines,
score 728, 704/704 bytes; whole-unit census: 31/823. The differences are the
initial active-byte load and prologue. No negative index, scalar extern alias,
early address or barrier is introduced; source and fixture stay unchanged.

The 11-02 consumed-value forms use a neutral scalar first for the actual signed
active byte, then either the phase or actual player flag byte after the guard
consumes its old value. A 12-byte typed request uses its genuine active, flags,
phase and argument fields (10-26 multi-field rule), with asserted offsets.
Delaying record initialization until after the active guard, real switch and
signed guards, explicit phase byte views, and memcpy byte deserialization are
also measured. All retain call/store/read order. The compiler still shares
the active read's base with the saved request pointer. A memcpy local adds an
addressed stack byte and grows the frame, rather than fixing that boundary.
No new type or declaration is retained.

| Explicit form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| `consumed_active_then_phase` | 13 | 733 | 704 / 704 |
| `deferred_records_consumed_state` | 35 | 1452 | 708 / 704 |
| `typed_consumed_active_then_phase` | 13 | 733 | 704 / 704 |
| `typed_deferred_records_consumed_state` | 35 | 1452 | 708 / 704 |
| `consumed_state_explicit_phase_view` | 51 | 1717 | 716 / 704 |
| `typed_consumed_state_explicit_phase_view` | 51 | 1717 | 716 / 704 |
| `consumed_state_phase_update` | 50 | 1422 | 692 / 704 |
| `typed_consumed_state_phase_update` | 50 | 1422 | 692 / 704 |
| `consumed_active_then_player_flags` | 12 | 728 | 704 / 704 |
| `typed_consumed_active_then_player_flags` | 12 | 728 | 704 / 704 |
| `consumed_phase_switch_active_guard` | 13 | 733 | 704 / 704 |
| `consumed_flags_switch_active_guard` | 12 | 728 | 704 / 704 |
| `consumed_phase_signed_active_guard` | 13 | 733 | 704 / 704 |
| `consumed_flags_signed_active_guard` | 12 | 728 | 704 / 704 |
| `byte_deserialization_consumed_phase` | 16 | 718 | 704 / 704 |
| `byte_deserialization_consumed_flags` | 16 | 718 | 704 / 704 |


## Resumed promotion: Dbg_menu_step_headgear

The closest four-line miss was revisited after the initial guard-exit probe.
The successful form changes only the two colour stores' traversal from row 1
then row 0 to row 0 then row 1. Each iteration writes the constant 0x20 to a
distinct byte of D_8008DCF8; no read, call or volatile access occurs between
them. The loop index is reset before its next use. The 11-01 independent-store
order ruling explicitly covers this change. The compiler emits the original
descending machine loop and schedules the real hold-comparison immediate in
its delay slot: no local stores the constant 2 and no dead counter assignment
is introduced.

The isolated result is MATCH, 720/720 bytes; normal linked diff is also MATCH.
The refused-forms checklist is clear: no frame local, pointer view, early read,
address carry, integer round trip, altered ABI, alias declaration, width change
or undefined access was added. Existing bounds and conversions remain intact.
The shared Dbg_menu_step ASM-model fixture stays: it exercises this menu and
the other three cursor-menu steps, so it must not be retired. No local test or
farm test was run. No exact normalized assembly-family copies exist in this
pool; the three related menus outside this entry are not changed.

The additional probes below are handwritten loop/control-flow alternatives,
not a permuter search. The phase/hold/print-index scalar reuse uses only actual
values after the prior one is consumed (11-02); it does not improve the score.

| Explicit form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| `real_colour_postdecrement_count` | 32 | 960 | 728 / 720 |
| `real_colour_while_count` | 10 | 630 | 720 / 720 |
| `real_colour_do_count` | 10 | 630 | 720 / 720 |
| `ascending_independent_colour_stores` | 0 | 0 | 720 / 720 |
| `reverse_independent_selection_stores` | 37 | 925 | 716 / 720 |
| `consumed_phase_then_hold` | 4 | 275 | 720 / 720 |
| `consumed_phase_hold_then_print_index` | 4 | 275 | 720 / 720 |

Promotion validation: make check reports all 251 files byte-identical; normal
linked diff reports MATCH; the per-file PC check reports one file clean and
zero acknowledged lint sites. Formlint reports 7 variants, 0 PLAIN MATCHES and
0 NEEDED without a comment. Existing field-width/cast comments retain their
measured figures. About 10 focused minutes for this resumed pass and review.


## Extended closest-first retry: func_80062CF0

About 7 further focused minutes (23:12–23:19 PST), after the initial two cursor
probes. The best stays 5 lines, score 265, 872/872 bytes. Source and the existing
Mode_menu_step fixture stay unchanged. No row word is read before the clear.

A real 16-byte row (flag word plus twelve text bytes) supplies both distinct
fields for the 10-26 record-view rule. Indexed, counted, end-pointer and
whole-menu views were measured; merging both bases removes a saved register
and changes the target's print loop. Locals loaded after the clear are also
measured, including neutral phase/button/flag reuse only after the preceding
value is consumed (11-02). The original order is preserved. Ascending colour
stores use the same independent-store rule that promoted the two-row menu,
but do not fix this menu. Sharing the existing player pointer and a readonly
mask actually used by the selection loop tie the control. The non-const mask
is diagnostic only: the original does not hold one value continuously across
all the branch uses, so the 11-03 mask exception is not claimed for it.

One combined scratch rewrite initially failed its source-pattern assertion;
only that final form was corrected and measured separately. Failed setup is
not a score. No source view, mask, helper, declaration or exception is retained.

| Explicit form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| `real_combined_row_index` | 33 | 1385 | 864 / 872 |
| `real_combined_row_count_cursor` | 29 | 970 | 864 / 872 |
| `real_combined_row_end_cursor` | 22 | 1165 | 864 / 872 |
| `real_combined_row_local_index` | 33 | 1385 | 864 / 872 |
| `consumed_step_then_print_index` | 5 | 265 | 872 / 872 |
| `ascending_independent_colour_loop` | 5 | 265 | 872 / 872 |
| `descending_independent_selection_loop` | 40 | 925 | 868 / 872 |
| `post_clear_flag_local_in_body` | 5 | 265 | 872 / 872 |
| `post_clear_flag_local_at_entry` | 5 | 265 | 872 / 872 |
| `consumed_phase_then_post_clear_flag` | 38 | 1100 | 852 / 872 |
| `consumed_phase_buttons_post_clear_flag` | 42 | 1120 | 852 / 872 |
| `combined_rows_consumed_step_index` | 26 | 940 | 864 / 872 |
| `real_combined_rows_for_whole_menu` | 105 | 3410 | 824 / 872 |
| `real_player_pointer_shared_with_apply` | 5 | 265 | 872 / 872 |
| `readonly_loop_selection_mask` | 5 | 265 | 872 / 872 |
| `named_loop_selection_mask_diagnostic` | 15 | 955 | 872 / 872 |
| `whole_row_and_player_views` | 105 | 3410 | 824 / 872 |


## Resumed conversion pass: Stage_choice_setup

About 10 focused minutes (23:20–23:30 PST). A documented Game_work prefix
through +0x67 uses actual stage-window count words, timer words, stage byte,
request bytes and budget bytes. Offsets +0x28, +0x38, +0x50, +0x64 and +0x67
are asserted; the enclosing Game_work is 0x210 bytes (key-facts.md). This is a
multi-field view under 10-26, not the old single-byte scalar extern. Both
window callees were checked: they use only rec[0], so passing the addresses of
the real count words does not truncate a larger callee record.

The inline request5/request6 fields alone produce MATCH (764 bytes) without
a scalar alias or compiler change. That is a diagnostic, not a promotion:
the unchanged remainder still has backward Game_stage pointers and cast word
accesses. Complete views remove those, use IdxRecord.node and StgNode.key, and
make timer subtraction explicitly wrap through u32. The IDX window retains
the original 0x800 bound and first-null exit. Those clean forms change saved
base registers, arithmetic offsets and prologue placement. None matches.

The two timer-control views derive from the whole Game_work byte object and
use two real fields each. Stage 5's units-to-budget-byte distance is 0x2E;
stage 6's is 0x2B. An initial scratch definition incorrectly used 0x2E for both;
its two measurements are excluded entirely. The corrected distinct views have
separate size/offset assertions and are the only control-view scores below.
No field, declaration, fixture, source body or shared type is retained. No
scalar extern, game-variable memmap constant, cancellation, integer address
round trip or raw-score promotion is used; no new ruling is requested.

Best unchanged context remains 13/710, 764/764 bytes. The request-only exact
diagnostic is explicitly ineligible; it is a lead for an honest complete form,
not evidence that this function can be promoted as it stands.

| Explicit form | Lines | Score | Built / original B | Eligibility |
| --- | ---: | ---: | ---: | --- |
| `actual_game_timer_prefix_diagnostic` | 50 | 1813 | 736 / 764 | diagnostic: old accesses retained |
| `actual_game_prefix_original_stage_guard_diagnostic` | 50 | 1718 | 740 / 764 | diagnostic: old accesses retained |
| `real_idx_and_node_records_diagnostic` | 13 | 710 | 764 / 764 | diagnostic: old accesses retained |
| `actual_game_idx_and_node_views` | 55 | 1880 | 736 / 764 | complete view; miss |
| `actual_game_idx_node_original_stage_guard` | 55 | 1785 | 740 / 764 | complete view; miss |
| `inline_request_fields_only_diagnostic` | 0 | 0 | 764 / 764 | diagnostic: old accesses retained |
| `readonly_game_pointer_clean` | 84 | 2990 | 784 / 764 | complete view; miss |
| `inline_actual_game_fields` | 84 | 2990 | 784 / 764 | complete view; miss |
| `inline_game_fields_original_stage_guard` | 82 | 3605 | 776 / 764 | complete view; miss |
| `real_timer_control_views_corrected` | 64 | 2213 | 756 / 764 | complete view; miss |
| `inline_game_and_real_timer_controls_corrected` | 51 | 2165 | 752 / 764 | complete view; miss |


## Resumed conversion pass: func_80035724

About 17 focused minutes (23:31–23:48 PST). The unchanged isolated control is
17/1000, 432/452 bytes. Fifteen new alternatives remain misses; source and the
existing whole-RAM fixture stay unchanged. The 0x10-byte unused frame local
is removed from every unpadded form; all padded variants are diagnostic only.

The real effect prefix is bounded by the 0x10C-byte pool slot returned by
func_80031598. Its asserted position, fixed vector and angle offsets are +0x14,
+0x1C and +0x64, within the 0x68-byte prefix. ObjHdr is reused. Word stores use
real StgPos32 fields, and the lookup uses NearRec.link. Position subrecords
supply three distinct coordinate fields. Complete counter/fill arms are the
11-02 complete-arm form; consumed animation index, ignored hint and vector
parameters are actual data reuse, never numeric constants or ABI changes.

The fixture deliberately includes every signed byte index, including -128 and
127, and overlaps a counter with an input position. A PL_WORK-only slot-array
view would therefore assert an unsupported bound and is not used. The signed
byte-table lookup probes perform the offset in PS1 address space instead of
indexing before Weapon_hit_effect_types. This has the same functional reason as the signed
displacement reads in game_800485E4.c, but is kept question-only here: it must
be reviewed as genuine address translation, not the refused operand-order
round trip. No variant matches, so no ruling is relied upon for promotion.

Original frame audit: the direct producer func_80034EB8 writes outgoing
argument sp+0x10, so it does not cover the complete sp+0x10..0x1F interval.
func_8003450C has live indices at sp+0x10/+0x14 and saves at +0x18/+0x1C;
func_800346AC has a live position copy at +0x10..0x17. The old func_800598C8
citation is a message-window helper, not a qualifying hit-effect sibling.
The original forward-actor selector func_80035C90 does leave +0x10..0x37
unused (its first local is +0x38, and passed stack addresses are +0x58/+0x70),
but a direct producer/consumer relationship with this initializer has not
been established. It is a possible sibling question, not accepted pad proof.
No union of gaps, cross-overlay witness, callee home-area assumption or
frame-size-only witness is used.

A missing existing ObjHdr include in the scratch prefix was corrected before
any successful typed-form measurement. The source receives no new include,
view, helper, signature, field declaration or exception.

| Explicit form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| `real_effect_prefix_and_signed_address` | 32 | 1256 | 440 / 452 |
| `real_effect_and_position_views` | 63 | 3686 | 396 / 452 |
| `real_views_counter_switch` | 74 | 4711 | 424 / 452 |
| `real_effect_prefix_old_pad_diagnostic` | 19 | 1070 | 440 / 452 |
| `real_effect_positions_old_pad_diagnostic` | 50 | 3500 | 396 / 452 |
| `complete_counter_arms_real_effect` | 32 | 1256 | 440 / 452 |
| `complete_tail_arms_real_effect` | 32 | 1256 | 440 / 452 |
| `consumed_animation_then_hit_index` | 41 | 1581 | 440 / 452 |
| `consumed_ignored_hint_as_hit_index` | 32 | 1256 | 440 / 452 |
| `consumed_vector_as_real_hit_position` | 32 | 1256 | 440 / 452 |
| `complete_counter_arms_old_pad_diagnostic` | 19 | 1070 | 440 / 452 |
| `complete_tail_arms_old_pad_diagnostic` | 19 | 1070 | 440 / 452 |
| `consumed_index_old_pad_diagnostic` | 28 | 1395 | 440 / 452 |
| `consumed_hint_old_pad_diagnostic` | 19 | 1070 | 440 / 452 |
| `consumed_vector_old_pad_diagnostic` | 19 | 1070 | 440 / 452 |


## Final bounded menu check and conversion closure

The remaining three minutes of Title_menu_tabs_draw's 45-minute conversion allowance
were used for three explicit independent packet-store orders after the two-row
menu promotion demonstrated that opening. All preserve the GetTPage/GetClut
read and call order. The fourth packet's length/code fields and three colour
bytes are disjoint writes with no intervening read or call. No helper, search
generator or permuter is introduced. These are the final menu measurements;
total focused conversion time for that function is at most 45 minutes.

| Explicit form | Lines | Score | Built / original B |
| --- | ---: | ---: | ---: |
| `independent_fourth_header_order` | 9 | 55 | 1364 / 1364 |
| `independent_fourth_colour_order` | 7 | 45 | 1364 / 1364 |
| `independent_fourth_header_and_colour_order` | 11 | 65 | 1364 / 1364 |

Best remains 5/35, 1364/1364 bytes; source and fixture remain unchanged.

Conversion closes on November 4 before the clarified November 5 02:00 cutoff,
after all remaining candidates reach the recorded source/ruling boundary.
The five entries without a new source form are: the non-owned inline helper
Pose_slot; func_80035508's unproved local frame word (an outgoing argument
home area is not original unused-local proof); func_8001DD88's configured
-G32 cursor access and alias-sensitive ordering, without D1 approval;
func_8001E550's consumed but uninitialized original fourth vector word; and
func_80033F04's gp/absolute mismatch without an honest replacement for its
refused single-member wrappers. None receives a new compiler flag, private
scalar alias, fake extent, padding witness or undefined value.

Final result: **2 promoted / 8 fresh misses / 5 untried**. Only the two promoted
function bodies and the necessary ps1ops include changed under src/. Their
separate naming passes are complete. All earlier commits are kept, and every
checkpoint was preceded by green make check plus extentlint/xdeclcheck. The
menu comment's D10 wording finding was corrected in a new follow-up commit;
the ascending independent stores themselves remain unchanged. Final lints and
build checks are rerun after this documentation checkpoint; exact outputs and
the tested full SHA belong in .team/m7-solsw99-report.md.
