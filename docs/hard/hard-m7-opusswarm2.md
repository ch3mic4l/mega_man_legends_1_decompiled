# m7-opusswarm2: one-off Opus promotion swarm (16 FUNCTIONAL rows, 2 hits)

One wave of 8 Opus workers (user go 2026-12-05 15:4x), each in its own worktree, all from BASE `e9690ff2f5`, each with a
2.5 h box. Integrated by m7-osw2wrap1 on lane6: only the two hit branches were merged (`osw2-w7`, `osw2-w3`); `osw2-w1`
(3 commits + 3 reverts, tree equal to BASE) and the five branches without commits (w2, w4, w5, w6, w8) were not.
The brief listed 17 rows; the eight worker briefs name 16 (listed below), so 16 is the count.
Figures are `tools/diff.py` differing lines (linked; `--nonmatching` where the row says so), all measured in MJS jobs.

| Row | Function | Size | Start -> best | Outcome |
| --- | --- | --- | --- | --- |
| F097 | main `Start_strip_digits_draw` | 240 | 60 -> 52 | FUNCTIONAL |
| F098 | main `Start_pair_digits_draw` | 236 | 53 -> 52 | FUNCTIONAL |
| F099 | main `Fx_grid_draw` | 1040 | 120 -> MATCH | **MATCHING** a120348b66 |
| F101 | main `Camera_build_eye` | 368 | 63 -> MATCH with a refused read; best clean 27 | FUNCTIONAL |
| F104 | main `Effect_draw_queued_sprites` | 1172 | 75 (no forms, rule stop) | FUNCTIONAL |
| F109 | main `Model_block_draw` | 984 | 214 -> 209 | FUNCTIONAL |
| F116 | main `Nearobj_collide_pairs` | 416 | 51 -> MATCH with 4 unadmitted changes | FUNCTIONAL |
| F117 | main `Nearobj_pick_screen_centre` | 1444 | 173 -> 108 | FUNCTIONAL |
| F118 | main `Nearobj_pair_collide` | 2060 | not re-measured (rule stop) | FUNCTIONAL |
| F120 | main `Actor_pools_update_distances` | 552 | 58 -> MATCH | **FAKEMATCH(frame-pad, edited body)** 83cfe833d9 |
| F062 | main `StgFx_step_effect` | 592 | 43 -> 7 (2 with a refused alias) | FUNCTIONAL |
| F060 | main `Stage_idx_apply_choices` | 1068 | 50 -> 24 (with a pair read that needs a ruling) | FUNCTIONAL |
| F210 | st14 `St14_step_walk_and_turn` | 1076 | 4 -> 4 | FUNCTIONAL |
| F215 | st17 `St17_draw_sphere_quads` | 496 | 62 -> 27 | FUNCTIONAL |
| F217 | st19 `St19_step_aim_release_child` | 912 | 140 -> 61 | FUNCTIONAL |
| F247 | support `Support_draw_weapon_list` | 2920 | 574 (census) -> 415 | FUNCTIONAL |

MJS queue waits were 7-40 min per job (no job stuck); w1 reports they used about 1.5 h of its 2.5 h box.

## F097 main `Start_strip_digits_draw` (240 B), worker w1

60 (3495) -> 52 (1775; 236 vs 240 B, constants as user variables), 10 forms, 45 min. Levers: constants as user variables in the
draw block; a static inline draw helper; a one-word tag with a positive test; `continue` with the division duplicated; the
division in both if/else arms; a next-pointer copy; a skip-flag variable; cc1 `-da` loop dumps.
**Cause:** loop.c's movable threshold. The target hoists only 3 invariants (0x66666667 and the two flag masks) and keeps every
constant store inside the loop, which needs a loop of at least 49 insns; our forms reach 42-47, so cc1 hoists the constants too
(measured with `-da`). **Rule:** time box; no admitted form changes the loop's insn count (and user-variable constants are
[M1] parked constants anyway).
MJS: 261205-155127-3b9e82, 261205-161723-c9a9b5.

## F098 main `Start_pair_digits_draw` (236 B), worker w1

53 (4005) -> 52 (1775; 232 vs 236 B), 4 forms, 25 min. The same levers as F097 (shared loop shape).
**Cause:** the same loop.c threshold as F097 (sibling loop, the same 3 movables). **Rule:** time box.
**Carried:** the batch-3 forms (n recomputed in the loop condition: D1-D4, Q1-Q2) were prepared for both rows but never ran.
MJS: 261205-155127-3b9e82, 261205-161723-c9a9b5.

## F099 main `Fx_grid_draw` (1040 B, not 1096 B as the brief said), worker w7: MATCHING

120 (1056/1040 B) -> MATCH, 29 forms (3 did not compile), ~75 min. Commits a120348b66 (MATCHING), 9f584bc55b ([sym] naming
pass), 22bce36267 (formlint NEEDED comments); functest kept.
Steps: (1) cc1 `-da` dumps (`.lreg`/`.greg`) showed the allocation already equal to the target's; the only gap was a third
spilled pseudo between `rec` and `start`, which gets its slot in pseudo order. (2) `s32 cm = (s16)ent->cellmode; cell = cm &
0xFF; ... mode = cm >> 8` after the calls: combine folds cm's sign extension into mode's `sra 24` and cm keeps an untouched
spill slot (frame 0x48 -> 0x50; 62 -> 40 lines). (3) The per-entry locals at function scope, declared before `start` (cm at
0x18, start at 0x20 as in the target; 38). (4) The header with the tag length store first, then `catPrimLen(prim, prim + 10,
2)` (30). (5) The cell offsets named and added after the products (`x = cell % 6 * 0x2C; x_offset = ent->dx + 0x22; x +=
x_offset;`, the same for y): MATCH.
**Carried lever:** when the target frame has an untouched 8-byte slot between spilled pseudos, look for a sign-extended or
cast local that combine folds into a later shift and declare it before the later spilled variable: cc1 2.7.2 keeps its slot
in pseudo order.
MJS: t1 261205-155250-24221e, t2 261205-161821-14106c, t3 261205-170132-2cd64f, t4 261205-171526-bea4b6, t5
261205-172542-597172; finish 261205-173610-3ba816 (a120348b66), 261205-181016-6068fe (9f584bc55b), 261205-184626-b8c7d8
(22bce36267).

## F101 main `Camera_build_eye` (368 B), worker w1

63 (2503) -> MATCH (variant X2, `--nonmatching`) only with a refused read; the best lint-clean typed form is 27 (1045; 356 vs
368 B). 13 forms, 85 min. Commits 8ee7913464, 67e0384640, 99f80c0784 were reverted on the branch (877fc270a0, 6e86bce25b,
4edd26c972); BASE body kept, branch not merged.
Levers: `Camera_aim_scene_at_point` with 2 parameters (its asm never reads a2/a3; the a2 = +0xA8 word and a3 = obj are
leftovers): this alone gave the match. The camera object typed (`CameraEyeObj` through `PS1_P`); angle halves through
`PS1_GET_WORD_HI_S16`; `eye[3]` through `PS1_RESIDUE`; the actor as `StgMove` fields, `StgMotionArr fix.values[]`, an `s32 *`
word index.
**Cause:** it matches only with the actor read as `*(s32 *)(t + 0x1C/0x20/0x24)` through a `u8 *` (byte-offset cast reads).
Every typed view of the actor lets cc1 move its loads above the stores to Camera_motion_pos_x/Camera_motion_pos_y, leaving 3 load-delay nops
unfilled (356 B). **Rule:** [M39] (byte-offset cast read) and the time box.
**Carried:** to land as FAKEMATCH(ps1-split) it needs a split macro for a word at a byte offset (PS1 arm the cast read, PC arm
typed) or an [M39] exception; every other part of the typed form is proven (X2 at 99f80c0784, MJS 261205-174927-b741f6). The
PC `pc_functest` segfaulted when the actor was read through `PS1_P(StgMove, ...)` or `PS1_P(s32, ...)` of
`Scene_slot_actors[i]` (gdb: the `actor_words[7]` read, game_8001DDE4.c:348); BASE's `PS1_P(u8, ...)` form was not re-run;
not diagnosed. The three revert commits carry git's default message.
MJS: 261205-155127-3b9e82, 261205-161723-c9a9b5, 261205-170447-8eda7d, 261205-172911-312740, 261205-174927-b741f6.

## F104 main `Effect_draw_queued_sprites` (1172 B), worker w7

75 -> 75 (not rebuilt), 0 forms, ~10 min. Asm check: the line path's RTPT loads V2 with `lwc2 $4/$5` from sp+0x20/0x24;
nothing on that path or in the prologue stores there, only the sprite path writes the slot. So any byte-identical C leaves
`v[2]` unset on a first-entry line path.
**Cause:** a never-assigned local read. **Rule:** [P13]/[M1]; FAKEMATCH only through ps1-split ([P4]), whose body rules
fablepass5 measured at 40 findings; the user's FP5-Q5 answer (c), 2026-12-01, keeps this function FUNCTIONAL.
MJS: none.

## F109 main `Model_block_draw` (984 B), worker w3

214 (992/984 B) -> 209 (`--nonmatching`, 1016/984 B; score 14197 -> 11770); the earlier best 159 (astrafar3b) was not reached.
6 forms, ~30 min. Levers: per-loop polygon code hoisted; an OT word pointer; a do-while vertex loop with a base/cursor split;
one scratch base; pad words.
**Cause:** the original keeps the scratch base 0x1F800100 in t7 with the control fields at negative offsets, and the link mask
0xFFFFFF (s2) and tag constants (s0) live before the loops; cc1 rematerializes the scratch constants and splits the vertex
cursor into two givs. A register-held mask needs hand OT link math. **Rule:** C6 (OT link math only through the libgpu macros)
and the time box. Body unchanged from BASE.
**Carried:** a next try needs a register-held link mask that C6 allows (an addPrim-style macro variant).
MJS: shared with F120's t1-t3 jobs (261205-154853-1a8199, 261205-161438-86c747, 261205-165329-f39a98).

## F116 main `Nearobj_collide_pairs` (416 B), worker w2

51 (score 2893, `--nonmatching`, BASE) -> MATCH in a plain link (guard removed, `tools/diff.py Nearobj_collide_pairs`: MATCH;
the job's `make check` printed no failure, exit status not captured) with four changes the rules do not admit. 23 forms, 40 min.
Steps: (1) the PS1 call with the two index pointers only (no `keep`): 51 -> 32; (2) the VSync stamp `Draw_timer_last` stored and
first read through its numeric address (the target forms it by `lui/ori`, which only a constant gives): 24-26; (3)
`absolute_externs: [Nearobj_count]` for game_8003450C.c with a scalar `extern s32 Nearobj_count` (as Pool_player_in_use, OF6-Q1): 18;
(4) the word read typed `Nearobj_table[i].link`, the halfword read as the raw `*(u16 *)(Nearobj_pair_records + i * 12)`: 19 (score 578);
(5) the id mask as a named non-const local `u32 id_mask = 0xFF000000;` (s2 ahead of the loop, [M10]): MATCH. A `const` mask stays
at 19 (folds); the typed halfword `Nearobj_table[i].flags` gives 9.
**Cause and rules:** (2) is [M27]/C5 (a game variable through a constant address; toolgap1 lists F116 among the `lui/ori`
rows; Actor_draw_all, Model_draw_jointed_pools and Scene_draw_step form the same address that way); (3) is a D1 amendment
(user, [M8]..[M38]); (1) breaks the one shared prototype against the PC's three-argument `keep` contract ([M11]; [M43] (2)
not met: no named value in a2 at the call); (4) is `cast-read` ([P4]/[P5]); `PS1_GET_BYTES_HALF` would make it ps1-split,
but the file does not include `ps1ops.h` yet (the macro compiled as an implicit call, 69 lines).
**Carried:** with rulings on (1)-(3) and (4) through `PS1_GET_BYTES_HALF` it would land as FAKEMATCH(ps1-split), functest
kept (user questions in the m7-osw2wrap1 report).
MJS: 261205-154812-5c8078, 261205-161428-3e5828, 261205-163943-9d813a, 261205-170545-f17915, 261205-171825-bd57bf (plain-link MATCH).

## F117 main `Nearobj_pick_screen_centre` (1444 B), worker w2

173 (score 7271, 1420/1444 B, BASE) -> 108 (score 3361, 1416/1444 B), 24 forms, 60 min. Levers: (1) the player loop as a
byte-offset walker `off` beside an `s8 *flp` cursor on f174, exit `while (flp == &PW[0].f174)` (the target's s0/s1 pair):
150 -> 135; (2) the class test through `u16 *fp = &Nearobj_table[j].flags` (target s6 = &flags, s7 = s6 - 6): 110; (3) the
class mask chosen with the target's `beq` sense: 108; (4) best-first ABS compare: 163 -> 150 in the index form. No gain: an
index loop `for (i = 0; i < 1; i++)` (161-163, cc1 makes a pointer giv), u32/s32 class, a 2-D window table, a per-scan
`row = mode * 6` (124), a `NearRec *rec` pointer (150-161), s32 `off`, a typed f00 view.
**Cause:** the outer-loop set-up (the target hoists the inner-loop invariants before the walker init, as loop.c does for a
biv-eliminated `for (i...)` loop, but the index form gives a pointer giv) and the window row (the target keeps only `mode * 12`
and adds the symbol per access; cc1 hoists the address and `+8`). Even at 0 it needs the unused 0x20-byte frame block at
0x18-0x37 (no same-file sibling covers it: [P13]/[M7], FAKEMATCH(frame-pad) at best) and its `PS1_KUSEG_P` link read and raw
`*(SVECTOR *)&Nearobj_table[j]` copy reviewed. **Rule:** time box (108, 108 in the last two batches).
**Carried:** loop.c making the offset giv from an index loop; the window-row address shape.
MJS: 261205-161428-3e5828, 261205-163943-9d813a, 261205-170545-f17915 (108-line form), 261205-171825-bd57bf.

## F118 main `Nearobj_pair_collide` (2060 B), worker w2

BASE 363 (logged), not re-measured; best logged 159 (astrafar8). 0 forms, 15 min.
**Cause:** the target reads its own frame slots +8..+0xE (first_end) that only the merged branch writes, i.e. the value the
previous call at the same stack depth left (frame 0x38, slots never cleared). **Rule:** a never-assigned local read ([P13],
[M1]); [P5] never admits it by hand, and [P4]'s `PS1_RESIDUE` has a PC arm of 0 (include/ps1ops.h:206) while the PC contract
and functest prove the carried endpoint (astrafar8: retaining 52, clearing 37 in the two-call control). Its PC third
parameter `keep` has no PS1 counterpart ([M11], [M43] (2)): the same interface ruling as F116 comes first.
MJS: none.

## F120 main `Actor_pools_update_distances` (552 B), worker w3: FAKEMATCH

58 (520/552 B) -> MATCH (linked, in place), ~50 forms, ~120 min. FAKEMATCH(frame-pad, edited body) 83cfe833d9, functest kept.
Levers: frame `pad[2]` (0x10 frame); a second non-eliminable index biv; `k++` before `p++`; the player offset as a giv
(`&D_800B51B0[off]`); inline helpers (38-40); `i = 0` before the cursor (18); an index walk `&pool[i]` with `i++` before the
flags test and no `first` local: MATCH. Without the pad: 2 lines.
**Device:** the two unused pad words (the original's 0x10 frame: snapshot at sp+0, empty words at sp+8/sp+0xC); unused pad
locals refused 2026-11-01 / 11-07, admitted as class `frame-pad` ([P3]). No naming pass: [P1] (FAKEMATCH tier); the function
already has its name, a short comment and named locals.
History on `osw2-w3`: 4a661ca7e9 promote, 390b498622 marker on one line (devicelint D17), e091d27ec7 `&D_800B51B0[off]`
(extentlint alias false hit), cdf9ebeab1 back to BASE's FUNCTIONAL body, 83cfe833d9 re-promote in one commit
(`fakematch --check` compares against the first promotion commit and read e091d27ec7's token change as a post-promotion edit).
**Carried (tool):** `tools/extentlint.py` ~line 829: the alias regex's lazy `+ off` group runs on through `))->pos`, so
`at = ((PL_WORK *)(D_800B51B0 + k))->pos` is a false "StgPos view" hit; worked around with `&D_800B51B0[off]`.
MJS: t1 261205-154853-1a8199, t2 261205-161438-86c747, t3 261205-165329-f39a98, t4 261205-171328-6a311a, t5
261205-172342-ea5a14, t6 261205-173221-5d195b, t7 261205-174320-70b67a (MATCH); finish 261205-175330-c09baf,
261205-183236-ffa795, 261205-185622-a3c230, 261205-193645-12aacd (83cfe833d9 green).

## F062 main `StgFx_step_effect` (592 B), worker w5

43 (BASE, score 1335, 576/592 B) -> 7 (score 235, 592/592 B), `--nonmatching`; 2 (score 10) with a refused declaration; the
earlier best was 15 (opusform2). 66 forms, ~140 min. No permuter run.
Levers: (1) the inner switch ordered `case 1: default:`, `case 3:`, `case 2:` (case 2's body falls into the join): the exact
size, 30 -> 18; (2) `cc1 -da` (sched1, greg): the distance differences are register choices only; dx `px = D_800B51C4[0]; dx =
R->f38.x; dx = px - dx;`, dy `px = D_800B51C6[0]; px = px - R->f38.y; dy = px;`, dz plain: 18 -> 7; (3) 20 radius forms (best
ties the add as the target does but not the half, m9); (4) the D_800B5338 levers below.
**Causes:** (a) the first D_800B5338 update is two absolute accesses, the second goes through an address register. The scalar
plus `absolute_externs` (FP5-Q4, measured in the job only) makes both absolute (34 lines). So the target needs two spellings of
one word: a scalar in the first statement and an array or record view in the second. An asm-label alias `extern u32
D_800B5334x[2] __asm__("D_800B5334")`, read as `[1]` in the first update only, closes all five lines (2 left); refused (FM8-R
R1 / [P5]; D_800B5334 is a scalar of its own in st04/st0b/st1a). (b) 2 lines in the radius halving (`addu v1,v1,v0; sra
v0,v1,1`: cc1 ties the add to the sign bit or the half to the add). The dy form copies through `px` only to keep `$v1`, which a
review may class as [M14] or [M1]. **Rules:** FP5-Q4 open; two spellings of one word need their own ruling (SYMBOL_VIEW_BESIDE,
FP7-Q1 (iii) admits only `Map_draw_tiles`).
**Carried:** permuter seeds k0-h6 and m9 (product into `px`: only the half's register differs), if the rulings come.
MJS: 261205-154815-807ab7, 261205-161432-4eed55, 261205-165409-115f0f, 261205-171330-8bf68f, 261205-172446-dd4d18,
261205-173515-760c8b, 261205-174336-51b34b, 261205-175540-f3787e.

## F060 main `Stage_idx_apply_choices` (1068 B), worker w6

50 (1088 B) -> 24 (1068 B, score 160) with a pair read; 50 without. 14 forms, ~45 min. Levers: `PS1_GET_BYTE_PAIR_HALF` over
Stage_downtown_setup_request/75; an honest `IdxRecord .d` store (76, against the refused byte-offset cast store); register and declaration
orders; j/k swap; row/destination cursors; an idx pointer; a running record index.
**Cause:** the one `lhu` of the two request bytes comes only from a pair read over the two `u8` objects (Q34 / [M36] facts); no
separate-object form gives it; after that, a k/j/i register rotation. The committed body's byte-offset cast store is refused
for MATCHING; the honest `.d` store costs 26 lines. **Rule:** needs a ruling ([M36] admits the macro on the pair-macro terms;
whether it covers this read is the user's); time box.
MJS: 261205-161443-2f6116, 261205-165616-8232f7, 261205-171622-60b3a4.

## F210 st14 `St14_step_walk_and_turn` (1076 B), worker w4

4 (score 20) -> 4, `--nonmatching`, 7 forms, 35 min. Levers: variable lifetimes so the product and the sum become
function-scope pseudos (`sum` 8, `second` 60, `first`+`second` 4, `n` 4); case 9's word clear through
`PS1_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0)` (4, no codegen change); the function's return as `s32` (38, diagnostic).
Diagnostic: an int-returning private alias of the callee (`#define func_8002FEA4 func_8002FEA4_int`) differs only in the 6
`jal` symbol names, so the original's `mflo t1` register choice comes from `func_8002FEA4` calls that set `$v0`.
**Cause:** the match needs `func_8002FEA4` non-void, but its MATCHING definition (src/main/game_8002E3D0.c) returns nothing
(it ends in the void `func_80030150`). **Rule:** [M11] (shared prototype), [P5] `incompatible-call`. The in-job `-da` read
failed (harness bug, cpp/cc1 path).
MJS: 261205-155502-1d19d2, 261205-165402-9bca62, 261205-171323-6e8206 (261205-161712-10df5d failed on the worker's script bug,
resubmitted as 261205-165402-9bca62).

## F215 st17 `St17_draw_sphere_quads` (496 B), worker w4

62 (472/496 B) -> 27 (484/496 B, score 2140), `--nonmatching`, 29 forms, 70 min. Lever: a zero register through combine's
nonzero_bits: a parked zero `u8`/`s8`/`u16` set before the loop, with a `u8` counter and a `u8` colour, ORed into words 3 and 5
(the target's whole prologue: 0x48 frame, the angle pointer spilled to 0x18(sp), zero in a saved register, s6 radius); pos
words through `PS1_GET_HALF_PAIR_WORD`. Many placements of the zero and colour forms tried (before/after `c`, in the loop, a
parameter, set twice, two arms, `c >> 8`, a struct field, set at the loop end).
**Cause:** (1) combine folds `zero | const` to plain constants whenever the zero register is set once before its uses; the OR
survives only when it is set inside the loop after its use (37/39 lines), which reads it before it is set on the first
iteration. (2) With the zero kept, cc1 reassociates the colour and hoists `(c << 16) | 0x2E000000` where the target hoists
`c << 16` alone; a hoisted `hi` local keeps that (36) but breaks the zero. **Rule:** [P13]/[M1] (never-assigned read, parked
constant); it would need parked-constant FAKEMATCH plus ps1-split and is still not byte-identical.
**Carried:** any lever must give cc1 an unknown nonzero_bits for the zero and keep `c << 16` alone in `$fp`; the 27-line form
(`u8` zero/i/c) is the permuter seed.
MJS: 261205-155502-1d19d2, 261205-165402-9bca62, 261205-171323-6e8206, 261205-171947-eafc64.

## F217 st19 `St19_step_aim_release_child` (912 B), worker w6

140 (888 B) -> 61 (912 B, score 323), 31 forms, ~100 min. Levers: `pl` scoped to the spawn block with a constant player address
later; no rec copy (cast per use); child loads inline; `f180[side]` read directly, joint set after the active test; active as
if/else; the flag clear in both release arms; an own s32 pitch-step local; the delay test inverted; an s32 `base` in
`func_80031BEC`'s prototype (removes 2 sign extensions); declaration order; work via `&f2C8`.
**Cause:** the rec/work saved-register swap (s2/s3, global allocator priority, ~50 lines) and the relocation spelling
(D_800B5206 against D_800B51B0+0x56). **Rule:** time box; the prototype change is [M11] struct work (its own make-check commit,
not verified).
**Carried:** a permuter run on the i1delay form (61 lines).
MJS: 261205-154830-ab4a8d, 261205-161443-2f6116, 261205-165616-8232f7, 261205-171622-60b3a4, 261205-172819-85abf7,
261205-173852-46e8c8.

## F247 support `Support_draw_weapon_list` (2920 B), worker w8

574 committed (census); a fresh plain-C rewrite 508 (3000 B) -> 415 (score 12218, 2956 B, form U); best score 12058 / 422 lines
(form V). The earlier best 229 (astrafar8) used refused devices. 15 forms, ~125 min.
Levers kept: (1) fresh plain C without the sup_ld/PS1_ORDER helpers; (2) the gauge table as `u8 [][4]` indexed `[sel * 5 +
k][lv]` (the s2-relative addressing, -52 lines); (3) y expressions `col * 12 + 0x60 + y`, y2/y3 right after y0/y1; (4) a
`records` local set at the top and index loops `records[i]`, `[i + 13]`, `[i + 26]` (one combined giv, -36); (5) intensity
through `(s32)(u16 << 16) >> 21`; (6) a typed `{s16 x, y}` panel pointer per quad block. Neutral or worse: abs spellings,
MATRIX member address, a whole-block `SupScreen *` (525).
**Cause:** frame 0x98 against 0x40 (cc1 reserves ~0x58 B of unused slots), the primitive pointer in t7 not s0, the state-block
address the asm keeps in a register not reproduced by any member spelling, `f0A*2 - 0x97 - ...` reassociates. **Rule:** [P17]
time box; a near match would still need FAKEMATCH(ps1-split) for the two computed 0x2E/0x2C colour words ([P4];
`PS1_SET_BYTE_QUAD` is constant-only) and an honest SupWorkRec retype (MATRIX at +0x18 refuses the w28 store into padding, [M34]).
**Carried:** what makes cc1 put the panel-x address in a register in some blocks but not block 1, and the frame reservation.
MJS: 261205-154921-5e2be0 (harness error), 261205-161430-dd2ba4 (archive size check), 261205-164636-8e21d6,
261205-170938-ed661f, 261205-171840-982f74, 261205-173017-d096f8, 261205-173803-855397.

## Swarm-wide notes

- MJS: no job stuck; queue waits 7-40 min (w1: 261205-161723-c9a9b5 40 min, 261205-174927-b741f6 19 min; w7 t2 40 min).
- `tools/branchclash.py` is not runnable in an MJS checkout (no `master` ref; w3, exit 2).
- The worker reports' full best-form C bodies stay in the scratch reports (not committed).
