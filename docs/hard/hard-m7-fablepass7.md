# Fable pass 7 (m7-fablepass7): the seven FUNCTIONAL rows 101-128 lines off that fablepass6 left

BASE `286091e21c` (the Step 0 merge of master). Coder: Claude Fable 5.2, 2026-12-02, 10:29 to about 12:10 for the rows (about 100 min;
minutes per row from the commit and trial-file times). "Lines off" is the `tools/diff.py --nonmatching` count of the body linked in its
unit ("by name" during trials); the "before" figures are the census's, with the by-name count of this task's first build where it differs.
No function is promoted (0 of 7): F063 was promoted at `0dd76e7556` and went back to FUNCTIONAL in the fix round m7-fablepass7fix1
("Fix round" below). Five are byte-identical behind their guards (linked comparison MATCH with the body outside
the guard) and stay FUNCTIONAL on a rule, not on codegen: F044 and F105 on question FP6-Q1 (fablepass6's), F027 and F162 on the new
question FP7-Q1, F063 on the forms of its inline end (question FP7FIX-Q1). Two stopped on codegen (F074 at 33 lines, F099 at 24). None skipped: no live claim of another task covered a row.
No permuter was run. The partial gains of the two stopped rows are not committed; their FUNCTIONAL bodies are unchanged and the forms
are written out below.

**Update 2026-12-03 (m7-fp7symview1; user ruling FP7-Q1 (b), 2026-12-02):** F027 and F162 left their guards as
FAKEMATCH(symbol-view), bodies unchanged (`0dda0ba5d8` and `97e2102597`): 2 of the 7 rows are now promoted. The class, its four
conditions and its one named exception are in `docs/lane-rules-promotion.md` ("FAKEMATCH and pads", bullet FP7-Q1), and
`tools/fakematch.py --check` holds each marker to them.

| Row | Function | Lines off before -> best | Minutes | What was tried | Result, and why it stops |
|---|---|---|---|---|---|
| F044 | `main/world_draw:Player_draw_prepare` | 112 (116 by name) -> 0 (kept FUNCTIONAL) | 10 | The candidate "player-colour-accumulate"; the big ordering table as `[buffer][slot]`; the depth kept in its GTE slot and read back with the file's GTE macro. | **Byte-identical behind the guard, stopped on the rule (FP6-Q1).** Linked MATCH (`02ad1110ab`; lint commits `44243c8b08`, `c8c7afcb8f`; one `config/xdecl_exceptions.yaml` entry for the two-dimensional table declaration, `108b96a726`). `tools/fakematch.py --check` refuses the marker: the body uses the file's scratchpad cast macros and `gte_mfc2_sz3q`, which a ps1-split body may not. Functests `Player_draw_prepare` and `Actor_draw_all` pass on the new body. |
| F063 | `main/stage_fx:Stage_fade_step` | 115 -> 0 | 32 (20 + 12 on a second visit) | First visit (66 lines, stopped): the candidate "scope" (a level variable per kind), the colour word in two steps, kind 2 and kind 6 level-first, kind 5 through the colour helper, the parameter reused as the rate pointer, a global-allocation dump. Second visit: one level variable for the whole function with kind 5's colour through the same helper (25), kinds 2 and 4 with their default level in an `else` branch (0). | **FUNCTIONAL again since m7-fp7fixa1fix1 (`779dec6a3e`):** it was FAKEMATCH(ps1-split) from m7-fp7fixa1's `aa729b7779` (FP7FIX-Q1 answered (a), below) until that task's review refused the typed parameter the promotion needed (an incompatible call through `ObjFn`, [P5]); the body keeps the two ruled access forms behind its guard. Before the promotion byte-identical behind the guard, stopped on the rule: promoted at `0dd76e7556` (functest header `4930546d0c`), back to FUNCTIONAL in the fix round (`3e58384f75`, header text restored; "Fix round" below): the review's cursor has a plain form (`5be2e0cd11`), the inline end `Stg_fx_matrix` has none. Linked MATCH with the body outside the guard (`5be2e0cd11`), `make check` 0, formlint clean. The target keeps the level in one register (a2) in every kind, kind 5 included (its nibble times 16 is the same grey level): with one function-wide variable the level conflicts with the rate pointer and the record everywhere and is allocated after them. Written per kind, cc1 gives it the rate pointer's register wherever that pointer is dead. A helper macro instead of the inline helper: 121-125 lines. Functest kept (12,321 checks). |
| F105 | `main/model_tables:Effect_draw_queued_squares` | 125 -> 0 (kept FUNCTIONAL) | 25 | The candidate "outer-corner-frame"; a typed record and the target's frame order (45); the colour as a word (43); the three corners loaded by one six-load statement, new `gte_ldv3` in `include/gte.h` (15); the queue entry indexed at each use instead of a pointer local (0). Typed scratchpad pointers in place of the casts: 55-60. | **Byte-identical behind the guard, stopped on the rule (FP6-Q1 class).** Linked MATCH (`02c6ddbf08`, shifts `c39d2f535e`). The marker is refused for four scratchpad hand casts and two `addPrimLen` (its tag macro holds a cast); without the casts the body is 55-60 lines off. Functest passes on the new body (3,907 checks). |
| F099 | `main/memcard_save:Fx_grid_draw` | 120 -> 24 (experiment only) | 22 | The candidate "tag-after-payload" (94 with the late mode); the mode from a word local `s32 cellmode = (s16)ent->cellmode` after the three flag tests (92); the position offsets named and added after the products, `x = cell % 6 * 0x2C; ox = ent->dx + 0x22; x += ox;` (60; every one-expression form re-associates, 91-95; offsets named before the products 109); the header as a length store, then `prim[1]`, `prim[2] = 0`, then `catPrimLen(prim, prim + 10, 2)` (32, with the tag first 24). For the frame: an unused 8-byte local at function and loop scope, `(void)&rec`, declaration orders, all locals at the top, more result locals, an index-based entry walk, the head as the primary variable, the buffer read before the loop. | **Stopped.** 24 lines, 1,040 = 1,040 B; every remaining line is the frame: 0x48 against 0x50. The target stores the record at 0x10(sp) and the list head at 0x20(sp) and never touches the 8 bytes between. Reload gives each spilled pseudo-register an 8-byte slot in pseudo order, after the declared locals, so a declared pad lands at 0x10 and pushes the record to 0x18 (2 lines off): the frame-pad class cannot place it. The untouched slot is most likely a third spilled pseudo whose store reload deleted; no form found that creates one. |
| F074 | `main/collide_moji_hud:Map_collide_move` | 116 (126 by name) -> 33 (experiment only) | 20 | The candidate "countdown-entry-and-spill-order" with the adjust block reading the corrections plainly (73); the height read and written through the cell block's position pointer (61); `cell` and `tile` at function scope and reused for the limit and the result (37); the dominant-axis test nested (35); the floor sum in its own local (33). On the rest: the counter and result declared elsewhere, as `u32`, `--cnt > 0`, a count-up counter (36-77), a temporary (38), the field types of all four records (20 combinations), the part walk as a label loop (129) and with two explicit pointers (79-93). | **Stopped.** 33 lines, 1,820 = 1,820 B; only the box walk's four call-saved registers differ (target: entry + 8 in s1, count s3, entry s4, box-test result s5; ours: count s1, entry + 8 s3, result s4, entry s5). Our allocation priorities are count > part > entry + 8 > result > entry; the target's order needs the count and the result last. The final code has the target's instructions, so the difference is in what the allocator saw before combine; a permuter sweep on the 33-line form is the next step. Even matched it stays FUNCTIONAL on FP6-Q1 (scratchpad cast macros). |
| F027 | `main/world_draw:Map_draw_tiles` | 106 (110 by name) -> 0 (kept FUNCTIONAL) | 8 | The second yaw read as `Camera_view_angles[1]` (74: the frame and s7 are right); the sine and cosine variables reused for the window centre and the skip half-width (68); the `term` variable reused for the tile (9); the table-word store written in each branch (0). No use: a ternary (22), a table pointer local (32), the word local as `u32` or `s16` (9, 11). | **Byte-identical behind the guard, stopped on the rule (FP7-Q1).** Linked MATCH (`3e9d8cf483`). The asm takes the yaw's address apart twice in one straight-line block; cc1 joins equal address expressions there and keeps the address in a call-saved register (one more saved register, 8 bytes more). Only a second expression for the same halfword stops that: here the camera angle record's second halfword, `Camera_view_angles[1]`, beside `Camera_view_yaw[0]`. That is one object through two extern declarations chosen for the code it gives. Functest passes on the new body (2,108 checks). **Resolved 2026-12-03 (m7-fp7symview1): FAKEMATCH(symbol-view)**, `0dda0ba5d8`, body unchanged; the marker reads `Camera_view_yaw read as Camera_view_angles[1] beside its own symbol`, the class's one named exception to "only through the view" (that task's question FP7SV-Q1). |
| F162 | `st08/area_spawns_and_score_scene:Stg_update_score_scene` | 112 (140 by name) -> 0 (kept FUNCTIONAL) | 13 | No `player` local, the player record named at each use (with state 7's flag test first: 67 by name, 28 without relocation names); the round counter as the last word of the first ranking row, `D_800C1C24[0].round`, and the phase byte through a pointer local (16); the round counter through a pointer in state 7 and the record passed to `St08_set_message_value_by_count` (4); state 8 with a message call in each branch (0 by name, 2 linked); the two plain-message cases as labels inside the flag test (linked 0). | **Byte-identical behind the guard, stopped on the rule (FP7-Q1).** Linked MATCH (`002f957fbe`). The asm computes the ranking table's address from the round counter's register (minus 12), which cc1 does only when both are offsets of one symbol: hence the `St08RankRow` view of `D_800C1C24` whose first row's last word is the word the file's other functions name `D_800C1C30`. Making the view the file's only declaration breaks `St08_set_message_value_by_count` (128 B against 116: it needs the scalar). Inside this function every access uses the view (`make pc-check` flags a function that mixes the two names). `St08_set_message_value_by_count` now takes the record its caller passes (unused; still MATCH). Functest passes on the new body (9,637 checks). **Resolved 2026-12-03 (m7-fp7symview1): FAKEMATCH(symbol-view, addr-across-call)**, `97e2102597`, body unchanged; the marker also names a device this row did not: the round counter's address (state 7) and the phase byte's (state 14) are held in pointer locals across calls (refused 2026-11-09, an allowed FAKEMATCH class). |

## Questions for the user

- **FP7-Q1** (F027 `Map_draw_tiles`, F162 `Stg_update_score_scene`): both bodies are byte-identical behind their guards and are plain C
  apart from one thing: a word that the unit also names by its own symbol is reached through a neighbouring symbol's typed view
  (`Camera_view_angles[1]` for the yaw `Camera_view_yaw`; `D_800C1C24[0].round` for the round counter `D_800C1C30`). Both views describe real layout
  (the camera angle record; the 16-byte ranking rows), and both symbols are real ones from the symbol table, not asm-label aliases
  (FM8-R R1's case). They are still chosen for the code they give, which the device list refuses ("an overlapping or fake record
  view used only for its address"). Options: (a) allow a typed view over a neighbouring real symbol as plain MATCHING when the view
  is the object's real layout and the function uses only the view for that word (F162 meets this; F027 would need its other three
  yaw reads changed, which breaks it); (b) allow it as a FAKEMATCH class of its own (say `symbol-view`), functest kept, the marker
  naming both symbols; (c) leave both FUNCTIONAL. Recommendation: (b): it keeps the device visible and promotes both rows, and the
  same pattern (an address derived from a neighbour's register, or two address expressions for one word) is likely in other
  FUNCTIONAL rows that differ by a saved register.
  **Answered (user 2026-12-02): (b).** Done in m7-fp7symview1 (2026-12-03): the class `symbol-view`, both rows promoted. "Plain C
  apart from one thing" was not right for F162: its two pointer locals are the addr-across-call device, now named in its marker.
- **FP6-Q1** (open from fablepass6) now also decides F044 `Player_draw_prepare` and F105 `Effect_draw_queued_squares`: both are
  byte-identical behind their guards and are refused only for the file's scratchpad cast macros and two header macros that hold a
  cast (`gte_mfc2_sz3q`, `addPrimLen`). F074 `Map_collide_move` would meet the same refusal once it matches.

- **FP7FIX-Q1** (F063 `Stage_fade_step`, from the fix round): the body is byte-identical behind its guard; what keeps it there is its
  inline end `Stg_fx_matrix`: three halfword stores through hand casts into fields declared as words (`*(u16 *)&fx->f28 = scale;`, f20,
  f18) and `(MATRIX *)((u8 *)fx + 0x18)` handed to `RotMatrixY`. Options: (a) the ps1-split FAKEMATCH class: the three stores through
  the registered `PS1_SET_WORD_HALF(word, 0, v)` (`include/ps1ops.h`, written for this form), plus an answer for the MATRIX view at the
  call, which a ps1-split body may not hold as a hand cast; (b) `StgInitRec` +0x18 retyped as a `MATRIX` member, the word stores of this
  function and of the MATCHING `StgFx_init_effect` through the pair and matrix-word macros (both then carry the padding word at +0x28,
  so `StgFx_init_effect` leaves plain MATCHING); (c) leave it FUNCTIONAL; (d) rule both forms plain for this record, as the
  MATCHING `StgFx_init_effect` already holds the store form (`*(s16 *)&fx->f28 = 0;`, f20, f18; in master since before the 2026-11-19
  ruling, reported by no lint): the guard then comes off in one commit. Recommendation: (a), in a task whose brief names the tier
  move; the fix round's brief allowed only plain MATCHING or FUNCTIONAL.
  **Answered (user 2026-12-03): (a).** Done in m7-fp7fixa1 (2026-12-04): F063 was FAKEMATCH(ps1-split) from `aa729b7779`, the guard off,
  until the fix round m7-fp7fixa1fix1 put it back behind its guard ("Back to FUNCTIONAL" at the end of this item). What m7-fp7fixa1 did:
  The three stores go through `PS1_SET_WORD_HALF`. The MATRIX at the call: `StgInitRec` declares no matrix member (eight `s32`
  words; a typed view over them is the view case that stays FUNCTIONAL, the retype was option (b)), so one new registered macro,
  `PS1_CALL_MATRIX_WORDS(fn, arg, w0, ..., w7)` (`include/ps1ops.h`, `3da99626d6`): PS1 the call with the first word's address,
  PC a MATRIX object filled from the eight words, the call on it and the words stored back. Two more things the lints asked
  for, both measured byte-identical (MJS jobs on a scratch branch, never merged; `tools/diff.py Stage_fade_step`: MATCH and the
  EXE's sha1 unchanged for every form below):
  - the macros inside the inline end `Stg_fx_matrix`: refused, "calls no ps1-split macro" (a marked function is judged by its
    own body). The end written in the body: MATCH in five arrangements of its two locals (function scope after `level`, before
    `rate`, in the other order, in a block with and without an initializer);
  - the view `StgInitRec *fx = (StgInitRec *)rec;` of the byte-pointer parameter: refused in a ps1-split body (D17, "hand
    pointer cast outside a registered split accessor"). The parameter typed `StgInitRec *fx`, as main's `Effect_scale_step_fade`
    takes its record: MATCH, `tools/fakematch.py --check` 0 findings, with or without a struct tag and also with a pointer copy.
  Kept: function-scope locals after `level`, the typed parameter, a struct tag for the functest's declaration, one
  STATIC_ASSERT of the eight word offsets. The two locals are plain `u32` (`da7f6d281e`): written `u8 turn` and `u16 scale` the body
  matches too, so `tools/formlint.py` asks for the plain type; the `(u16)` on the scale's read is needed (the original's `lhu`).
  That fix came one commit after the first promotion (`b1e7f19a5e`), and a promoted body may not change after its promotion
  commit (`tools/fakematch.py --check --range`): the function went back behind its guard for one commit (`fd093deac5`, the
  final body) and `aa729b7779` promotes it, so the promotion commit holds the body that was checked. `StgInitRec`'s members and `StgFx_init_effect` are unchanged. Functest passes on the
  PC arm (12,321 checks). Its dispatcher `StgFx_step_effect` still calls the table through `ObjFn` (`u8 *`), as
  `Effect_scale_draw_step` calls `Effect_scale_step_fade`.
  **Back to FUNCTIONAL (m7-fp7fixa1fix1, 2026-12-04, `779dec6a3e`; the m7-fp7fixa1 review's one finding, P2 rule).** The typed
  parameter is [P5]'s `incompatible-call`: `StgFx_step_effect` calls the handler through `ObjFn`, `void(u8 *)`, the PC
  resolver hands back the native function for that kind without adapting the call, and ruling FP7FIX-Q1 (a) covers the two
  access forms, not the handler's interface. `Effect_scale_step_fade`'s typed parameter is an inherited mismatch and
  authorizes no new one. So the function has its `void Stage_fade_step(u8 *rec)` interface and the conversion
  `StgInitRec *fx = (StgInitRec *)rec;` again, behind `#ifdef NON_MATCHING` with its `INCLUDE_ASM` arm; the struct tag
  is gone (only the typed declaration needed it), and the dispatcher, `ObjFn` and `StgInitRec`'s members are as they were.
  The statements are those of `aa729b7779`: the end in the body, the three stores through `PS1_SET_WORD_HALF`, the call
  through `PS1_CALL_MATRIX_WORDS`, which stays registered (the one STATIC_ASSERT of the eight offsets stays with it). The
  lints accept the two macros in a guarded body, as they do `PS1_COPY_OVERLAP` in `func_80049C54` (MJS 261204-143400-d1e03b: devicelint 0 findings, formlint 0 functions in the range (it reads no guarded body), extentlint 0 hits, xdeclcheck 0 new findings, tablecheck 44 units clean, the whole-tree `tools/fakematch.py --check` 0 findings).
  The functest calls the function through the `u8 *` prototype again, the dispatcher's call shape (PASS, 12,321 checks).
  In the same job the committed body, with its guard taken off in the job's own clone (never committed), builds
  byte-identical: `make check`, all 251 files. What still stands between this body and a promotion is one line, the
  conversion of the `u8 *` parameter, which a ps1-split body may not hold (D17); that is a question for a ruling, not a
  codegen problem, and it is not asked here.

## Notes for later passes

- **One variable per register.** Three of the five solved rows came from reading which values share a register in the target and
  giving them one variable: F063's level in every kind; F027's sine variable (then the centre column, then the skip half-width) and
  its `term` (then the tile, which is why cc1 prefers a2 for it: the copy into the callee's third argument); F074's `cell` and
  `tile`. A value that sits in a call-saved register without crossing a call is the sign: it shares a variable with one that does.
- **A default in an `else` branch, not before the `if`.** `level = 0x80; if (c) level = f(x);` lets cse know the value on the taken
  path (it then reuses the register, or drops a later equal assignment). The target's fresh `li` on that path means the source had
  `if (c) ... else level = 0x80;` (jump puts the constant back in front of the branch afterwards). F063 kinds 2 and 4.
- **Where cc1 shares an address.** A scalar extern is addressed anew at each use; an array element or a struct member has its
  address forced into a pseudo-register, and cse joins equal ones along a straight-line path, also across calls (then it costs a
  call-saved register). A pointer local shares everywhere. Two members of one symbol are related: the second address is the first
  register plus a constant. F162 needed all four: scalar reads, a pointer local for the phase byte, a member for the last use of the
  round counter, and the related address for the ranking table.
- **Cross-jumping hides duplicated tails.** A `move a0, zero` on both sides of a join (F162 state 8) or a jump into the middle of
  another arm's call sequence (state 7) means the source repeated the calls in each arm.
- **The allocator's order is priority order.** `floor(log2(refs)) * refs / live length`, higher first, each taking the lowest free
  register (a0 before a1 before a2 when v0 and v1 conflict). When the target's registers need another order, look for a variable
  with a wider scope before trying declaration orders; those change nothing here (F063, F074).
- The extra item of the orchestrator's 12-02 10:3x ruling (the two fakematch history findings on `Stg_draw_slot_pair_spiral`): the
  header rewording is done (`d824170b0e`); the two accepted-list entries could not be written. `tools/fakematch.py` never consults
  the accepted list for `marker_body_history` findings, and the list's schema needs each entry's commits to equal the history walk
  (only `99d270e17e` now) while the finding cites `6329ef4976`: no entry can satisfy both. It needs a change to
  `tools/fakematch.py`, which lane7's live claim (m7-fmperf2) holds.

## Fix round (m7-fablepass7fix1 r1, 2026-12-02)

BASE `c5644d0db0` (the Step 0 merge of master). The review's one finding (P2): F063's `s16 *fade_rates = (s16 *)((u8 *)fx + 0x44)`, a
byte-offset cursor over the scalars f44 and f46 ([M39], [M4]).

| Form of the rate pair | Result |
|---|---|
| direct members (`fx->f44`, `fx->f46`) | 108 differing lines, 1,224 of 1,296 bytes (score 5,075). cc1 folds +0x44 into the record register and keeps the new speed in a register across the store to the scale; the target reloads through the pointer. |
| a typed sub-record: `StgFxRate { s16 speed; s16 accel; }` as the real member `rate` at +0x44 (struct work `4a924d7669`; `StgFx_init_effect`, the only other user, follows with two stores and stays MATCH), then `StgFxRate *rate = &fx->rate;` (`5be2e0cd11`) | Linked MATCH, `make check` 0, formlint 0 variants, devicelint 0. 27 accesses of both members in every kind: [M4]. |

So the cursor has a plain form, and the finding as written is fixed in the body. The function still went back to FUNCTIONAL
(`3e58384f75`), on this round's own reading, which the review did not raise and no lint reports: its inline end `Stg_fx_matrix`
(part of the FUNCTIONAL body since m7-lane6big8, promoted with it) holds two more forms that plain C may not hold.

- `(MATRIX *)((u8 *)fx + 0x18)` handed to `RotMatrixY`: the same raw byte-offset view the review faulted at +0x44 ([M4]: it must
  first be a typed sub-record), with a cast at the pass.
- `*(u16 *)&fx->f28 = scale;` (then f20, f18): halfword stores through a hand cast into fields declared `s32`, the
  partial-field-store form ([P4]; written by hand it stays FUNCTIONAL, [P5]).

No plain form removes both. The area +0x18..+0x37 is a MATRIX (it is `RotMatrixY`'s argument), and the original writes it at two
widths: eight word stores (0x1000 or 0, +0x18 to +0x34), then the scale as three halfwords on the diagonal. Declared as words (as
now, and as the MATCHING `StgFx_init_effect` resets them), the halfword stores are partial. Declared as a `MATRIX`, the word stores
become pair stores: `PS1_SET_HALF_PAIR` is allowed for +0x18, +0x1C, +0x20 and +0x24, but the word at +0x28 covers `m[2][2]` and the
MATRIX padding ([M34] refuses that store in MATCHING), and `StgFx_init_effect`'s resets of f18..f2C would need the same macros.
`StgFx_init_effect` itself (MATCHING in master, from before the 2026-11-19 ps1-split ruling) clears the same three diagonal halfwords
through hand casts (`*(s16 *)&fx->f28 = 0;`): inherited, not demoted and not changed here ([C31]; this round only renamed its two
rate members). A new promotion is judged by the rulings in force, so F063 does not borrow that. The
guarded body keeps its text; `tools/diff.py Stage_fade_step --nonmatching` shows only the 29 unlinked relocation lines. The way up
is question FP7FIX-Q1 above (answered (a); promoted in m7-fp7fixa1, back to FUNCTIONAL in m7-fp7fixa1fix1 on the handler's
interface, see the question).
