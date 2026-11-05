# m7-solsw99 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`; branch `solsw99`.
`func_800331A0` is promoted to plain C; other production bodies and all existing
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

Fresh handwritten probes live only in ignored `.team/m7-solsw99-probes/`.
They replace just the selected NON_MATCHING group in a temporary translation
unit, leaving other FUNCTIONAL bodies as assembly. `gprobe.compile_c` resolves
settings from the original source path; `diff.diff_function` compares the
result against the expected object with the fresh linked ELF and original
symbol resolver. Every trial has an isolated control. No by-name fallback,
generated search or ASM-versus-ASM score is credited as a C improvement.

## Fresh miss: func_80063334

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

## Fresh miss: func_80063BC8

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

**1 promoted / 5 fresh misses / 9 untried with a new source form.** The nine
include eight standalone functions and one inline helper with no independent
expected symbol. All fifteen entries were requested in the census; fourteen
received valid measurements. The helper's lookup error is not a zero score.
Every unchanged row retains the base source revision recorded above. Figures are
resolved whole-unit NON_MATCHING lines / score / built:original bytes.

| Entry | Initial measurement | Disposition / boundary and earlier evidence |
| --- | --- | --- |
| `Pose_slot` | No standalone function symbol | Untried helper. Static inline within `func_800329D4`'s FUNCTIONAL group, called twice by that non-pool function. No parent conversion or helper edit is authorized. |
| `func_800331A0` | 0 / 0 / 512:512 | MATCHING: the resumed original-sibling audit below proves the whole sp+0x30..0x37 gap with func_800329D4. Earlier narrower pose audits missed that decoder; `hard-m7-mainsecond2.md`, `hard-m7-solsw33.md`, `hard-m7-retry12b.md`. |
| `func_80035508` | 0 / 0 / 232:232 | Untried: unused `sxy[1]` frame word; replacing it with a vector is the same padding device. `hard-m7-retry12b.md`, `hard-m7-solsw53.md`, `hard-m7-solsw59.md`. |
| `func_80063334` | 4 / 275 / 720:720 | Fresh miss above. Hold constant still placed after the load; parked dead-counter assignment remains refused. |
| `func_80063BC8` | 5 / 125 / 100:104 | Fresh miss above. No negative subscript or new extern alias. |
| `func_80062CF0` | 5 / 265 / 872:872 | Fresh misses above. Early row read across a clear is not an opaque-call load. |
| `func_8001E4C4` | 6 / 38 / 140:140 | Fresh miss in the resumed pass below: second cursor/counter saved registers still swap. Earlier sentinel, loop, counter width, cursor, goto and complete update arms are logged in `hard-m7-retry12c.md`, `hard-m7-solsw29.md`, `hard-m7-solsw50.md`. |
| `func_8003B5B4` | 13 / 710 / 764:764 | Untried: scalar byte extern would conflict with the canonical array object. `hard-m7-retry10a.md`, `hard-m7-solsw27.md`, `hard-m7-solsw65.md`. No D1 or game-variable memmap workaround. |
| `func_8001DD88` | 15 / 1275 / 56:56 | Untried: absolute stream-byte access versus configured -G32 and required overlapping-stream order. `hard-m7-mainrule1.md`, `hard-m7-solsw64.md`. No compiler-setting change. |
| `func_80035724` | 17 / 1000 / 432:452 | Untried: original frame pad and common-tail cross-jumping. Typed coordinates, complete arms, widths and hit-slot placements already logged; `hard-m7-retry12b.md`, `hard-m7-solsw53.md`, `hard-m7-solsw59.md`. |
| `func_8001456C` | 25 / 1115 / 1360:1364 | Fresh resumed retry: best current form 8 / 435 / 1364:1364; CLUT branch remains. Complete tab/plate-link arms were already measured. `hard-m7-maintwelfth1.md`, `hard-m7-solsw51.md`, `hard-m7-solsw69.md`. |
| `func_8001E968` | 26 / 143 / 384:384 | Untried: source/result register allocation. Typed input, helpers, table-store order and direct returns already measured; `hard-m7-retry12c.md`, `hard-m7-solsw10.md`, `hard-m7-solsw50.md`, `hard-m7-solsw68.md`. No empty reload boundary. |
| `func_80063C30` | 31 / 823 / 704:704 | Untried: active-byte load/base sharing and frame/register allocation. Defined views already measured; exact negative array index remains UB. `hard-m7-mainseventh1.md`, `hard-m7-retry11b.md`, `hard-m7-solsw60.md`. |
| `func_8001E550` | 63 / 2503 / 364:368 | Untried: original fourth vector word is unwritten and consumed by callees. Keep the defined zero; `hard-m7-retry12c.md`, `hard-m7-solsw50.md`, `hard-m7-solsw68.md`. |
| `func_80033F04` | 98 / 3498 / 780:696 | Untried: gp-relative globals versus absolute member offsets. Single-member wrappers and pointer-order forms were already refused/exhausted; `hard-ptrorder.md`, `hard-m7-retry12b.md`, `hard-m7-solsw10.md`. |

`tools/families.py --json` found no normalized assembly family containing any
standalone pool entry. There are no copies to port or foreign family members
to list. Similar menu and pose routines are not exact assembly-family copies.

The bone promotion drops its NON_MATCHING wrapper. Existing fixtures are retained;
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


## Promotion: func_800331A0, newly proved original sibling

The earlier exclusion is superseded by a broader, semantically relevant sibling
audit. `func_800329D4` is the pose decoder immediately preceding this function
in main/actor_anim.c: Actor_anim_start and the animation tick call it before
Actor_pose_build, and its decoded scratchpad vectors are the rotations used by
the bone builder. It is selected for that producer/consumer relationship, not
merely for a large frame. Its original assembly is unchanged and was read only.

One original sibling alone covers the whole gap:

- `func_800331A0`: original frame 0x78; the unused interval is sp+0x30..0x37,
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
Normal relinked `tools/diff.py func_800331A0`: MATCH, 512 B. The per-file PC
syntax/lint check passes. No standalone fixture exists to retire; the shared
Actor_pose_build assembly-model fixture is retained. No local PC test ran.

formlint now reports 0 PLAIN MATCHES and 0 NEEDED without a comment. Its one
NOT TESTED attempt tries to cache the `MATRIX.t` array as a new array local;
that generated assignment is not valid C and is not a retained-source finding.
The earlier setup attempt raced build.ninja regeneration, causing an unknown
expected target; make expected and a sequential rerun resolved that setup error.
