# m7-lane6big1 (lane 6, r1): main's big FUNCTIONAL functions

(Continues `docs/hard.md`.) Main's FUNCTIONAL (`#ifdef NON_MATCHING`) functions of 1,000 B and more, largest first; the figures are
`tools/diff.py FUNC --nonmatching` at master `0360a7cc` unless a row says otherwise.

| function | size | lines | state |
|---|---|---|---|
| `func_8004BDC8` | 9,532 B | 2,565 (C 2,140 B) | not attempted as a match: the FUNCTIONAL C is a rewrite, not a transcription. It splits the asm's one 86-entry `switch` into ten `static` helpers (`Bdc8_slope`, `Bdc8_diag`, `Bdc8_finish`, ...) that cc1 at `-O2` compiles as separate functions, and two `switch` statements on the type where the asm has one jump table. A matching form is a new decompilation of the whole function (about 2,400 instructions, each of the 86 cases written out), far over a 90-minute box. FUNCTIONAL stays (functest `func_8004BDC8.c`) |
| `func_8005ACA8` | 1,964 B | 80 -> 76 | **FUNCTIONAL fix**, not a match: the asm's second `GetTPage` takes `abr = 2` (`addiu a1,zero,2` at 0x8005B2A4, after the first `SetDrawMode`; nothing writes `a1` before the second `jal GetTPage` at 0x8005B3C0), so the second DR_MODE's code word is 0xE100005F; the C passed 0 (0xE100001F) and the functest's model had the same mistake. Both fixed; the test has a flawed model 24 for the old C and fails on it (`pc_functest --only func_8005ACA8`: 205 of 620,966 checks fail with the old C, PASS 648,586 with the fix). `yv` as `s16` (the asm's `lhu` for the last corner halfword): 76 lines (score 1,625, was 80 / 2,035). **The gap:** the asm reads `D_80098934` three times, each as an absolute `lui`/`lw` pair (0x8005B004, 0x8005B27C, 0x8005B3E8); cc1 at `-O2` loads the `[]` extern's address once into a saved register (`la s4,D_80098934`) and reads through it, which takes `s4`, pushes the two masks and the scratchpad pointer one register up and adds `s5` (frame 0x38 against 0x30). A probe (`extern unsigned D_X;` against `extern unsigned D_Y[];`, three reads around calls, the unit's cc1 flags) shows why: cc1 emits a separate `lw $4,D_X` per read only for a symbol it takes as small data (size <= `-G`), and the unit's maspsx then makes those reads `%gp_rel` (`lw $4,%gp_rel(D_X)($gp)`); the `[]` form is absolute but its address is shared. The original's form (separate absolute reads of a 4-byte scalar) is therefore not reachable in this pipeline at `-G32`: it is the maspsx extern question of `docs/compiler.md` ("Extern redeclaration"; the `.extern` behaviour of ASPSX is an assumption there), not a C form. A literal address (`*(u32 *)0x80098934`, probe only) is shared the same way (74 lines). `-fno-expensive-optimizations` (probe only, `docs/compiler.md`) does not help: 85 lines |
| `func_800158F0` (now `Game_play_state`) | 1,220 B | 39 -> MATCH | the FUNCTIONAL C made one `func_8002F420(0x1FE, arg)` call with a pointer local set in the two camera branches; the original has a call in each branch (`vec`, `NULL`) and cc1 merges their tails, which puts `li a0,0x1FE` in each branch as the asm has it. formlint's plain forms applied; the request byte's three reads keep their figure in a comment (one local: 35 lines, 1,224 B) |
| `func_800325D4` (now `Actor_pose_build`) | 1,024 B | 38 -> MATCH | two changes: the bone-table pointer read through the `[]` extern `Actor_bone_vector_table_address` (the literal `POSE_BONES_PTR` gave the same bytes but a numeric `%hi/%lo`, 2 lines in `diff.py`), and `a = POSE_VEC(0x120)` set after the root matrix copy (before it, cc1 materialises the address in `s5` ahead of `RotMatrix`'s argument setup: 35 lines; the store order of `rot` is vx, vy, vz as written). The other 30 lines of `diff.py --nonmatching` were `jal` and `j` offsets of the non-matching layout. Functest kept (PASS) |
| `Chase_step_toward_object` | 1,120 B | 70 -> 13 (1,116 B) | **MATCHING since m7-lane6gap1** (`29126b0a`: the vector extern declared `s32 [3]`, its real size; see `docs/hard/hard-m7-lane6gap1.md`). Before: FUNCTIONAL, improved: the state byte +7 as a `switch` (case 0 and default, then case 1: the asm tests 0, then 1), the timer byte stored after the third velocity halfword, the free path (`free_all` / `free_id`) written where the timer test falls through, and the flagged word reached through `PS1_KUSEG_P` (the asm uses the masked address as it is, no KSEG0 add). The 13 lines left all come from `Chase_object_probe_vector`'s address: the asm builds it with `lui`/`addiu` before each of the two `func_80049C54` calls, cc1 keeps it in `s2` across the first call (the `func_8005ACA8` CSE gap above; no form of one symbol avoids it). No permuter run: the gap is that structural one, not a scheduling choice. Functest PASS |
| `func_80033598` (now `Actor_joint_pose_build`) | 1,168 B | 45 -> MATCH | loop forms: the first joint loop takes `dst = &joint[i]` (cc1 strength-reduces it; a `dst++` pointer moved `i = 1` up to the prologue: 23 lines), the two scale loops index `joint[i]` and the byte triple `scl[i * 4 + 4..6]` (a stepped `dst` / `scl` gave other registers: 17 to 23 lines), the position loop computes `ent` before `pp`, the parent's halfwords at `rec + ((u32)par << 3)` (`par * 8` gives `addu` with swapped operands: 1 line), the scratchpad vector's three shifts in order 0, 1, 2 (the C had 0, 2, 1: 4 lines) and the scratchpad pointer set after the joint select. The shifts of the signed products go through `u32` (extentlint; same code). No functest |
| `func_80054E54` (now `Moji_cmd_97_choice_select`) | 1,200 B | 85 -> MATCH | (85 differing lines and 1,224 B at the base with the linked ELF, 80 by symbol name; `docs/hard-ptrorder.md` had 66 at m7-card-t8h. The steps below are by name; the end is the real build's MATCH and `make check`.) The sound choice is one test `(triangle && flag 0x8000) || (start && state 4)` with one call per sound (the if / else-if pair duplicated the cursor store and the call, with a 0x20 frame against 0x28: 80 -> 62 lines, 1,196 B). `D_80098A58 |= x | 0x40000000` (the written `D_80098A58 | 0x40000000 | x` reassociates to `x | 0x40000000` first: 52 -> 38 lines). The step past the list goes through a local (57 lines from 62). `next` is a `u8` (the `andi 0xff` before the 0xFF test: 56 from 57) and the target script is a local of its own (it had shared `sel`: 52 from 56). The second script read is `PS1_P(...)` inline (a shared `p` put it in `a1` for the 0xEA handlers too: 32 from 38). `sel` is an `s8` (32 -> 0). formlint's plain forms are applied; the three needed forms carry their figures (`sel` as s32: 29 lines; `next` as s32/u32: 4; the pad halfword cached: 40). Functest PASS |
| `func_8002F420` | 1,124 B | 94 -> 95 (1,124 B; score 1,543 -> 933) | FUNCTIONAL, improved in size and score, not in lines: the pools' in-use words `Pool_class20_in_use`, `Pool_class40_in_use`, `Pool_child_effect_in_use`, `Pool_class60_in_use`, `Pool_classC0_in_use`, `Pool_classE0_in_use` are `[]` externs in `game_8002D004.c` (the asm reads them by `lui`/`lw` in every unit, never `$gp`-relative; as scalars of a `-G32` file they were `%gp_rel` and the code 24 bytes short). The figures are `tools/diff.py --nonmatching` with the linked ELF: 40 of the 95 lines are relocation forms (`i` lines: the scratch object's `%lo(sym)` against the target's resolved offsets, 27 at the base), the register lines went from 51 to 49 and the `|` lines from 5 to 0. **Correction:** commit `907af323` and its first comment said 94 -> 71; 71 is the count by symbol name, taken while the ELF was stale (the intermediate figures below are by name too). The same declarations: `func_8002EE90` 152 -> 153 lines (score 1,998 -> 1,398; 1,280 B -> the asm's 1,304; 129 by name), `Pool_free_below_entry_area` 30 -> 9 by name, then MATCH (its row), `func_8002E7A8` 161 -> 161 (score 15,761 -> 15,251). What is left in `func_8002F420` is register choice: the asm keeps `v` in s4 and the loops over the 64 records of `Pool_class80_records` have an outer counter in s0 (the single loops' counter), the inner one in s1 and the record pointer in s2; the C's shared `rec`/`i`/`j` take s1/s0/s4 with `v` in s3. Measured by name: outer `i` / inner `j` 112 lines; the bank word as `Pool_class80_in_use[j]` 89; a record pointer of their own with either counter order 98 to 141; `tools/permute.sh` 40 min (about 110,000 iterations): best 505, only with changes of meaning (the bank word's load moved into the loop), not used. **xdeclcheck:** the `[]` declarations conflict with the scalar ones of `game_80031618.c` (and `pool_alloc.c`): 4 findings at the end of the round, all `Pool_classE0_in_use` (the tool reads only the last name of a multi-name `extern` line, so the other five words and `pool_alloc.c`'s line are not listed, though they conflict the same way). Measured: `pool_alloc.c` is a `-G0` unit whose four MATCHING allocators (`func_80031418`, `func_80031498`, `func_80031518`, `func_80031598`) need the scalars (with `[]`: 16 differing lines each, `make check` fails), while the `-G32` units need `[]`; so one declaration cannot serve both, the same split `game_800485E4.c` (`[]`) and `pool_alloc.c` (scalars) already have on master. Left for the orchestrator |
| `func_8002EE90` | 1,304 B | 152 -> 153 (1,304 B; score 1,998 -> 1,398) | FUNCTIONAL, the `[]` externs above give it the asm's size and a lower score, not fewer lines (129 by name). Not matchable at `-G32`: the player block's `Pool_player_in_use &= ~bit` reads and writes the word by `lui`/`lw` and `lui at`/`sw` at each live slot, where cc1 keeps the `[]` extern's address in `s3` across the loop (the `func_8005ACA8` CSE gap); the rest is the same register choice as `func_8002F420`. No time box spent beyond the measurement |
| `func_8002FBF4` (now `Pool_free_below_entry_area`) | 640 B (under the pick's 1,000 B; in the range because of the `[]` externs above) | 30 -> MATCH | the in-use words as `[]` externs (lui/lw as in the asm), the first loop without its `j = ENTRY_AREA_BELOW;` assignment (a device; the constant is hoisted to `s2` either way) and the loop over the 64 records with a record pointer of its own (`bank_rec`). Measured (by name, a stale ELF): with the device, 9 lines whether the pointer is shared or not; without it, a shared `rec` 49 lines, its own pointer MATCH; outer `j` / inner `i` 12 to 92. Functest PASS |

## m7-lane6big2 (r1)

The next of main's FUNCTIONAL functions of 1,000 B and more, closest first (`tools/diff.py FUNC --nonmatching` at `6d565c0b`, by symbol name;
the lane6big2 report has the pick table).

| function | size | lines | state |
|---|---|---|---|
| `func_8005E144` | 2,228 B | 270 -> 141 (2,240 -> 2,224 B; score 6,087 -> 1,020) | FUNCTIONAL, improved; the rest is register choice only. Changes, each measured in place: the primitive pointer word read through `MOJI_PRIM_PTR` at each use (a `spp` local pinned the scratchpad address in a saved register; with `case 0:` before `default:`, so the tile switch has the asm's 20-entry table from 0: 231 lines), the operands of the corner sums in the asm's order (208), the visited test as `(s8)(byte << n) < 0` and the tile read as one index expression (203), each `addPrim` through an `ot` local (179), the tail's byte 0 read inline (165), the position block with `scale` read once and the `>> 1` halves unsigned (165, score 1,775), and the display-buffer word through a pointer local `disp` (a permuter find: the `[]` extern read `*D_80098934` at each `addPrim` expanded as `(set reg (symbol_ref))` + `(mem reg)` and cse merged the gouraud block's two reads into one saved register; through `disp` the four sites' code is the asm's; 159, score 1,355). Tried and worse: the second `addPrim` inline (204), the display-buffer read after the last corner's store (score 3,910), a second local for the half scale (241), `*MOJI_PRIM_PTR += sizeof(POLY_FT4)` and a `u32 prim` word local in the cell loop (no change). Left: the prologue's temporaries (a0/a1 for 0x3800FFFF, `scale` in t0 against a1), the cell loop's primitive pointer (the asm loads it into v1 and copies it to t0: the 4 bytes the C lacks; no form of the load tried gives the copy), the tail's `move s0,a0`. Permuter: 25 min on the score-1,775 form (best 1,150 by its score: the `disp` local) and 18 min (20,100 iterations) on the score-1,355 form: best 815 by its score, the first `rsin` result stored in `idx` (the map index, dead from there; the rest of that output an empty `if (1) {}`); applied alone: 141 lines, score 1,020 (a local of its own for the sine: no change, 159). The other outputs change the meaning (the scale read moved into a `continue` branch, `scale` overwritten) or rename locals. |
| `func_80020BB4` | 1,700 B | 136 -> 120 (1,720 -> 1,712 B; score 3,836 -> 2,151) | **not matchable as honest C**: the original never writes the stack vector's `vy` (0x12(sp)), which `Map_cell_cull` reads with `lwc2` (its `SVECTOR *` argument), so the matching form reads an unset local (FUNCTIONAL by the 2026-10-23 ruling; the C writes 0). Improved: `D_8009886C` is a `[]` extern in the whole unit (the asm writes and reads it by `lui` in all four of its functions; it was `%gp_rel`), and the translation load is the new `gte_ctc2_tv` (`include/gte.h`, in `tests/test_gte_identity.py`: three `lw` into $12..$14, then the three `ctc2`, from offsets 0/4/8 of the vector, the original's order; `gte_ctc2_tr` is the matrix's 20/24/28 interleaved). The same two changes take the sibling `Map_window_draw` (360 B, the farm's range) from 26 lines and 364 B to 15 lines and 356 B (score 2,085 -> 345); the `[]` costs `func_8002196C` 68 -> 70 and `func_800221E0` 65 -> 66 lines (register choice; both FUNCTIONAL, under 1,000 B). Left in `func_80020BB4`: the frame (0x40 with s7 against 0x38 with s0..s6), `Camera_view_yaw`'s address held in s0/s2 (cse), the window's `left`/`top` in s1/s2 swapped. A GTE function: the permuter's form of `gte.h` is calls, so no permuter run. |
| `func_8006689C` (now `Card_load_slots`) | 1,220 B | 118 -> MATCH | (100 by symbol name with the ELF out of date.) Four changes, each measured in place: the flag byte +7 of `ScreenWork` as `s8` (the asm tests it with `lb`; only this function uses it; 99), the steps ending in `break` to one `return 1` at the end instead of a `return 1` in each (the asm shares the step++ tail of step 1 with step 2's and the sub-state 5 tail of steps 2 and 3, cross-jumped onto the copies that jump to the final `li v0,1`; 81, score 1,655), the chained stores of cases 3 and 4 as `slot[j] = rec[0x101 + j] = Save_slot_blank_time_glyphs[j]` (the record first, as the asm stores; 34), and `case 5` after `default` (the asm's block order: the sub-state 4 exit follows the default's loops; 21 lines, all of them addresses, then MATCH with the linked ELF). The `s16` locals carry their figures (formlint). |
| `func_8001EC0C` | 1,124 B | 110 -> MATCH | (109 by symbol name.) The scene record `D_800C4C48` through a pointer local `scene` declared before `obj` (the asm keeps it in s2, set up first: 86 lines), every read of the script through the object's word +0xC0 (the asm reloads the pointer after each store: case 0's frame test 88 / score 4,611, the vector loads 55, case 0x14's operand byte 22; the old `sc3` local and its `PS1_ORDER()` are gone), and `case 0` first (the asm's block order: 28). Then only address lines; MATCH with the linked ELF (the camera object's `extern` had lived in another function's NON_MATCHING block: declared again beside the function). Functest kept |
| `Actor_action_choose_by_facing` | 1,068 B | 129 -> MATCH | (`docs/hard-ptrorder.md` has the m7-userpath13 attempt.) The facings in the order 0, 1, 2, 3 (the asm's; the C had 3 before 2: 83 lines with the next change), facings 1 and 3 testing their button pair in full where the C had a local `m` (cse shares the loads, the asm's order of the ORs), and no gotos: each facing ends in `break` to the delay clamp after the switch and keeps its own run start (`+9 = 5`, `Actor_action_flags_reset`), which gcc's cross-jumping folds into facing 3's copy, as the asm has it (facing 0's stand tail jumps into it too); facing 2's 0x176 choice as an if / else of two stores (32 lines, all addresses, then MATCH). Functest kept |
| `func_8003DC5C` | 1,036 B | 130 -> MATCH | (`docs/hard-ptrorder.md`: FUNCTIONAL-first, no attempt before.) Phase 6 as a `switch` on the signed byte +0x112 with each facing's endings written out (`PHASE6_START` / `PHASE6_TURN` macros; gcc cross-jumps the copies into the asm's shared tails): the C's table lookups and `goto phase6_turn` gave 130; the switch 82; the +0x134 test inverted (miss path first) 64; facings 1..3 as one `&&` test (one start copy each) 59, 1,032 B; the mask as the left operand of the stick-table test 58; phase 3's step as `*(s16 *)(rec + 0x46) += 0x240` after the `-h` test reads the halfword inline (the local `h` made the asm's copy disappear or reload: 56, the asm's size and frame); the table index as a shift `(idx << 3)` (55, only jump-table names and addresses left). MATCH with the linked ELF and `make check` (two jump tables in .rodata). Functest kept |
| `func_8001AEF0` | 1,024 B | 101 -> 26 (1,036 -> 1,028 B; score 4,250 -> 270) | FUNCTIONAL, improved; functest `src/pc/functest/func_8001AEF0.c` since m7-lane6big3 (`745d561a`; the review's P2, see below). Changes, measured in place (the function is `-G0`): the reserved-voice bytes +0x18 / +0x19 `s8` and the reverb step / wait `u8` (lb / lbu as the asm), the libsnd prototypes with `s16` volumes and `u8` voices (`func_80070634(s16, s16, s16)`, `func_80070694(s16, s16, s16, s16)`, `SsSetSerialVol(s32, s16, s16)`, `SsSetReservedVoice(u8)`: the callers' sll/sra 16; the local prototypes removed, the PC stubs changed with them), the bit pairs of `D_80098788` through a `u8 bits` local, `mvol` / `svol` locals for the two volume calls, the voice loop through a `SepSlot *sl` with the sequence byte `sl->seq`, the reverb steps as a `switch`, and the effective reverb stored as `s->reverb` (the asm stores s0, the pointer it read through: `PS1_A(rev)` gives 23 lines and the asm's 1,024 B, not kept, since the host round trip is not an identity for every PS1 address (an overlay's, KSEG1) and the test `reverb != reverbCur` must settle). Left: the voice loop's pointers (the asm walks one pointer at +4 of the slot, the mode at -2 and the sequence at 0, and a second at +0; the C's indexed mode `D_80098AFA[i * 8]` takes its own pointer: `(&D_80098AFC[i * 8])[-2]` 38 lines, `sl->mode` 60, `D_80098AFC[i * 8]` for the sequence 23 lines but 1,032 B). Permuter 30 min at 8 jobs (14,169 iterations): best 25 by its score, all three outputs under the base duplicate a statement into both arms of a dead `if` (a device, not used); the one honest change (`fadeC * level4`) measured worse (25 lines, score 170) |
| `func_8002A6E8` | 1,152 B | 177 -> 137 (1,124 -> 1,128 B; score 7,458 -> 3,561) | FUNCTIONAL, improved. The asm reaches the GTE through memory for three values: the colour is a stack word loaded with `lwc2 $6` (and stored back with `swc2 $22` without arg2 bit 8), MAC0 and OTZ are stored with `swc2` to stack words and read back (the PsyQ memory forms); so `col`, `mac0` and `otz` are addressable locals used through `gte_lwc2` / `gte_swc2`, the back-face test is a direct `if (!(arg2 & 0x40))` with a `goto` past the face (no `draw` flag), `otz` is unsigned (`srl`), and the quad's fourth vertex is stored through a computed address (`&p[8]`, the asm's `addiu v0,a0,0x20`). Left: the frame and saved registers (0x20 with s0..s3 against 0x18), because cc1 does not hoist the tag constants (0x07000000, 0x09000000) and the link mask 0xFFFFFF out of the loops where the asm holds them in t8 / t9 from the function's entry; measured with them in locals (a device, not kept): 121 lines and the asm's size, the rest register choice. cc1's loop dump (`-dL`) of this form: the triangle loop has 82 real insns and the quad loop 99, and the constants' registers live one insn (`savings 1 not desirable`), so loop.c keeps them; the original's loops must have been shorter in RTL or set the constants earlier (the PsyQ multi-instruction GTE macros, one `asm` for several `lwc2`/`swc2`, would shorten them; measured with throwaway `asm` statements, not kept: the six `lwc2` and the three `swc2` of the screen points as one statement each (the forms of PsyQ's `gte_ldv3c` / `gte_stsxy3_ft3`; `include/gte.h` has neither): 81 lines, still 1,128 B, the loops at 71 and 87 real insns and the constants still not moved; folding the two-`nop` waits into the commands: no change). A GTE function: no permuter run |
| `func_800497CC` | 1,112 B | 172 -> 110 (1,096 -> 1,076 B; score 7,771 -> 3,937) | FUNCTIONAL, improved; each change measured in place: the probe point's copy as one 8-byte struct assignment (`Bytes8`, the file's copy unit, moved above the function; gcc's align-1 block move is the asm's `lwl`/`lwr` pair into registers and `swl`/`swr` straight to 0x1F8000C0: 133 lines, score 6,269; the old comment's worry, a `pos` overlapping 0xC0, cannot happen: the one caller, `func_8004976C`, passes a player record's +0x14 in main RAM), the in-range test as `continue` to the next box in a `for` over the box list (the asm jumps there; the C had an `in` flag: 118), the box list's address read through KUSEG (`PS1_KUSEG_P`: the asm masks it and adds no 0x80000000: 113), the cell walk as `while (n-- != 0)` indexing with `n` (the asm's rotated loop: 110), `arg3` as `u32` (the sibling `func_80048EA4`'s type; the asm passes it on unmasked: score 3,937). Measured, not kept: `Map_tile_by_index` returning `s32` (the asm takes its result unextended: 133 -> 131 on the struct-copy form, a type the unit's other callers and four functests share); a pointer local for 0x1F8000C0 (the asm holds it in s8 for the result tests of directions 1 and 3: 144); nested result tests (no change); the part loop on one pointer (110, 113, 114). Left: the s8 address, the extension, and the result tests' stores, which cc1 shares and the asm keeps apart. Permuter 30 min at 8 jobs (26,425 iterations) on the 110-line form (its base score 3,550): best 2,510 by an `inline` comparison helper `f(s16 a, s32 b) { return a < b; }` around six of the tests (a device; it also narrows `best` to `s16`), not used; an early output (3,310) changes `Map_tile_by_index`'s return type, measured above |

## m7-lane6big3 (r1)

Range base `5b03b98c`; figures are `tools/diff.py FUNC --nonmatching` on a fully built tree. Before the pick, the two P2s of the lane6big2 review:
`func_8003DC5C`'s facing offset as `(s32)((u32)*(s8 *)(rec + 0x112) << 3)` (`cbc55de3`, MATCH kept) and an equivalence test for `func_8001AEF0`
(`745d561a`, `3c2a5b8d`, `0184b2c9`: an asm model and a by-construction model, the thirteen library calls wrapped and logged in order, 18 hand
mutants of the production C rejected; `.team/m7-lane6big2-r2-report.md`).

| function | size | lines | state |
|---|---|---|---|
| `Map_tile_by_index` | 24 B | MATCH -> MATCH | return type `s16` -> `s32` (`b469dedd`): all eight callers in the asm use `v0` as the `lh` left it, and the `s16` return made cc1 sign-extend again in each C caller. Before -> after (lines / score): `func_800497CC` 110/3,937 -> 108/3,637, `func_80048EA4` 137/7,779 -> 136/7,484, `func_80049470` 127/5,720 -> 124/5,545, `func_8004AF28` 107/3,964 -> 102/3,634, `Map_cells_around_point` 52/3,657 -> 50/3,102, `func_8004B6AC` 290/12,778 -> 288/12,478, `func_80049C54` 179/8,225 -> 175/7,900, `func_800514FC` 244/14,685 -> 245/14,690. |
| `func_80049C54` | 1,036 B | 179 -> 29 (1,100 -> 1,036 B; score 8,225 -> 160) | FUNCTIONAL, improved (`9c548395`, tags `8e85f6db`, `08893de6`, `9ffe3e54`); functest kept (PASS). Changes, each measured in place: the two 8-byte copies as `Bytes8` struct assignments (every caller passes a main-RAM record, so they cannot overlap scratchpad 0xC0..0xCF); the x wrap test as builtin `abs` (`bgez; negu; slti`) and the z one as `m >= 0 ? m > 0x4000 : -m > 0x4000` (the asm's two-arm `bltz` form; `?:`/if-else abs is folded to ABS_EXPR); the cell walk `while (n-- != 0)` from the last cell; the floor height through a temp (`top = floor - 1`: fold otherwise reassociates `(x - 1) - y`); one `part` pointer for each box's parts (cc1 then picks part+4 like the asm); the part's flag halfword held in a `u16` local (dropping it: 62 lines); the record's list header read through `PS1_KUSEG_P` of the masked address, as the asm does, into the box-list pointer itself (a separate `lists` pointer: 32 lines / 185). Left: register allocation of the box walk (the asm holds the entry in `s4`, its +8 in `s1`, the part in `s2` and the flag halfword in `s5`; cc1 swaps each pair). Tried without gain: `param` as `u32` / `s32` (same), `s16` (56 lines), `param`, `part` or `ent` declared at function scope (same), `?:` for the list choice, the mask expression in both arms (50 lines). Farm permuter 20 min on 8 cores (`build/permute_farm.py`, job `lx4p1nzi`): best score 50 only with a `do { ... } while (0)` around the box loop, a scheduling device, not honest C. |
| `func_8005C2B8` | 1,128 B | 194 (9,172), not committed | **Experiment, not committed** (committed in m7-lane6big4, below) (no functest, and its seven callees, `Hud_life_gauge_dispatch` .. `Hud_draw_stage_health_bar`, are in its own unit: a test needs FUNCTEST_DOUBLES entries first). Reached 153 lines, 1,116 B against 1,128, score 2,820, with: `Hud_work` typed as the HUD block (`extern Hud`, six `HudRec`s of 0x24 bytes; `func_8005C258`, `Hud_row_take` and `func_8005D7C0` stay MATCH); `case 0: default:` (jump-table entry 0 is the default code, entry 2 the epilogue); the six visible-byte stores and the position stores written out in the asm's order in cases 0, 3 and 5; the slides as `if (Hud_slide_frames-- != 0)`; case 2 a plain `return`; the last loop `for (u32 i ...)` over `Hud_work.rows[i]`. Left: the countdowns (the asm reaches `D_800BBD94` / `D_800BBD96` by `%hi/%lo` for both the load and the store; cc1 shares one address register: as `[]` externs 158 lines, with `--` / `= x - 1` 177), constant reuse in cases 0 and 3 (the asm keeps 1 in `a0`, 0x120 / 0x170 / -0x48 in `v1` / `a0`), the slide's `8 - a` computed first, and the last loop's reads, which the asm makes through `%lo(Hud_row_words)(at)` with an index giv in `s0` and the argument pointer in `s1` (every struct-array, pointer and index form tried reduces both to one pointer: 147 to 175 lines). The order: a functest with doubles for the callees, then this form. |
| `func_8005EBD4` | 12 B | MATCH -> MATCH | return type `s16` -> `s32` (`519132b1`), the `Map_tile_by_index` case: the asm callers use `v0` as the `lh` left it. `func_800364B0` 158/8,828 -> 157/8,633, `func_80027F78` 178/8,636 -> 176/8,336. extentlint's rule 6 read the getter's `return D_800BBD96[0];` as a declaration of extent 0; fixed in `862d3695` (`[tools]`, with a test). |
| `func_800364B0` | 1,228 B | 157 -> 29 (1,212 -> 1,224 B; score 8,633 -> 1,210) | **MATCHING since m7-lane6gap1** (`29126b0a`: the vector extern declared `s32 [3]`, its real size; see `docs/hard/hard-m7-lane6gap1.md`). Before: FUNCTIONAL, improved (`8fc47514`); functest PASS. The states as a `switch` with `case 0: default:` (the asm's `==1`, `<2`, `==2` ladder; `if` chains and a `switch` without case 0: 52 lines); the out-of-range clear first, as the then-arm of an `if`/`else` around the switch, with the `clear:` label in it and one `return 0` at the end (state 0 `break`s to it; the clear at the end: 49 lines, the clear first without the `else`: 55 to 60, every `goto` written out: 54); the kind row's three bytes as the symbols the asm addresses (`Chase_initial_ticks_by_kind`, `Chase_reload_ticks_by_kind`, `Chase_activity_limit_by_kind`; one array: cc1 keeps the row address in `s3`, 74 -> 52). Left: cc1 keeps `Chase_player_probe_vector`'s address in `s2` across the two `func_80049C54` calls where the asm builds it at each call (as `u8 []` with a cast or `s32 []`: the same). Farm permuter 20 min on 8 cores (job `m44t0keg`): best permuter score 520 only with an unreachable assignment before `case 1:` and a split `>> 5 >> 5`, not honest C. |
| `Debug_draw_text` | 1,104 B | 207 -> 138 (1,036 -> 1,040 B; score 8,590 -> 4,065) | FUNCTIONAL, improved (`d2374ad9`, `f19060ab`); no functest (equivalence by hand, in the commit). A plain `switch (*p)` (jump table over 0..0x20, the glyph code its default) whose cases `break` to one shared `p++` (the old `switch (c <= 0x20 ? c : -1)` with `p++; continue` in each case: 207); the header read byte by byte through `p`, `x = *p++ \| ((u32)x << 8)`; the pad word +2 read only under bit 0 of +0; the bank test `>= 0x5F` first; the scratchpad primitive pointer named at each use and the ordering-table entry read once per `addPrim`. Left: `Debug_text_page_shown` and `Frame_skip_scene_draw` are `lui` per access (the `-G0` form) in a function that reaches `Debug_text_repeat_delay`, `Debug_text_colour_cycle` .. through `$gp`, so no `-G` of the file fits; as `[]` externs (with `D_80098A58`, `Debug_text_queue_end`) 128 lines / 4,210, but the other main files declare them as scalars (xdeclcheck), so the commit keeps scalars. |
| `func_80046B34` | 1,028 B | 192 -> 99 (1,004 -> 1,016 B; score 8,504 -> 3,457) | FUNCTIONAL, improved (`51618d13`); functest PASS. Each spray's `+0x30` velocity (the `rsin` product) right after the `+0x2E` store, where the asm calls `rsin` (in the store's delay slot) and stores the product last; written last, the call cannot move above the record stores. Tried without gain: the four spec bytes decoded at entry as the asm does (102 lines, score 3,381), the type-row pointer computed inside each loop (101, 3,456). Left: register allocation, and the type-row pointers, which the asm computes after each loop's guard and keeps on the stack. |

## m7-lane6big4 (r1)

Range base `cc9c4ab2` (after the merge of master); figures are `tools/diff.py FUNC --nonmatching` on a fully built tree, re-measured after the merge
(`func_8005E144` 165 / 1,140, `func_80020BB4` 130 / 2,376, `func_8001AEF0` 53 / 415, `func_8002A6E8` 137 / 3,561, `func_800497CC` 108 / 3,637).
Of lane6big2's five, only `func_800497CC` had a switch to which lane6big3's patterns apply: `func_8005E144` and `func_8001AEF0` already have the asm's
case shape and order, `func_80020BB4` and `func_8002A6E8` have no switch.

| function | size | lines | state |
|---|---|---|---|
| `func_8005C2B8` | 1,128 B | 194 -> 153 (1,116 B against 1,128; score 9,172 -> 2,825; 143 / 2,760 on the round's final tree, the count moving with relocations elsewhere) | FUNCTIONAL, improved and now committed: a functest first (`1fbe016b`: recording doubles for the seven callees through FUNCTEST_DOUBLES, an asm model; 20 of 20 hand mutants killed), then the lane6big3 experiment's form (`fbb5aa52`): `Hud_work` as the HUD block (`HudRec` records of 0x24 bytes, the byte +0xE named `own_pos`), `case 0: default:`, the position stores in the asm's order; 153 lines, score 9,172 -> 2,825. `e7ea3229`: the block as `extern Hud Hud_work[]` (extentlint: a scalar whose address is taken); `func_8005C258`, `Hud_row_take`, `func_8005D7C0` stay MATCH. Left: register allocation and the jump-table cases' tails. |
| `func_800497CC` | 1,112 B | 108 -> 88 (1,120 B against 1,112; score 3,637 -> 1,102) | FUNCTIONAL, improved (`3e134e3e`, tag `7ca213d4`); functest PASS (16,737 checks). Each change measured in place: case 0 / 2 as `if (X > box[0] && X < box[1]) { break; } continue;` (106 / 3,052); the result cases as `best < box[3] && Y > box[2]` and `best < box[1] && X > box[0]` (95 / 1,627); the first switch's tests as `X > box[0]` and `!(Y > box[2] && Y < box[3])` (91 / 1,492); `part` assigned after box[3] (88 / 1,102). Tried without change: a pointer local for scratchpad 0xC0, a separate block local, `q` as `u16 *`. |
| `func_80018BB8` | 1,624 B | 222 -> 162 (1,620 B; score 6,410 -> 2,410) | FUNCTIONAL, improved; a functest first (`cc0e182d`, `9d2ea3c0`: asm model on a shadow image, a synthetic quarter wave in ps1ram for the PC's `rsin`/`rcos`, 2,538 checks, 24 of 24 hand mutants killed), then the form (`c8584cf1`): the quads' set-up as the five words the asm stores (`func_80019210`'s form), the step byte `++` and the counter as plain stores and `--Fade_ctl_counter == 0`. Left: register choice, and sub-state 1's counter load, which cc1 schedules above the last link's ordering-table store (a struct store and a fixed scalar do not conflict for gcc 2's alias test; the asm keeps the load after it). Tried: the counter through `Fade_ctl.b4` (the asm's order, but the address held in a register: 166), as an array (167, and `func_80019210` 48 -> 70). |
| `func_80050400` | 1,032 B | 169 -> 22 (736 -> 1,016 B; score 11,225 -> 685) | FUNCTIONAL, improved (`9eb792c4`); functest PASS (90,100 checks), 6 of 6 hand mutants of the new C killed. The asm evaluates each distance and each `\|e[n]\|` anew at every use (296 B more than the old C): `ABS` and `MIN` macros, the nearer edge chosen as `ABS(S - c) < ABS(S' - c)` (cc1 folds `-(S - c)` to `c - S`, the asm's `subu`); the last choice as one condition with the x move first, `!(ABS(e0) > ABS(e2) \|\| ff & 3) \|\| ((ABS(e0) < ABS(e2) \|\| ff & 0xC) && ABS(e0) < ABS(e2))`, the asm's redundant `& 0xC` test kept. Left: the third test's branch layout (the asm keeps a test and a jump per sign of `e[2]`; cc1 shares one). Tried: the third test as `?:` (22), as three `if`s with the moves written out (32), nested `if`s (55); a 20-minute farm permuter run (`tools/permute_farm.py`, 16 cores) gave no result: on the busy farm the job had not ended after 3,000 s and was cancelled. |

## m7-lane6big5 (r1)

Range base `42bbbda9` (the merge of master at `c6681526`); figures are `tools/diff.py FUNC --nonmatching`. Before the pick, addendum 1 (the review's
P1 on `func_8005C2B8`): the HUD block's six records as one real array `Hud.rec[6]` (`26e2d7d4`; 140 / 2,745 -> 136 / 2,305, functest PASS, 3 hand
mutants killed). `func_80067174` (now `Card_slot_save_load`) was skipped: coder2's tree was running its functest.

| function | size | lines | state |
|---|---|---|---|
| `func_80053B40` | 1,980 B | 242 -> 87 (score 11,524 -> 2,664; 1,976 B) | FUNCTIONAL, improved; a functest first (`5984bea2`: an asm model on the whole RAM and scratchpad image plus the call log, 6 literal rows, 5,000 seeded cases, 21 path counts all over 20, 20 flawed models rejected, 8 of 8 hand mutants of the C killed), then the form (`3c56f7cf`): the active branch first and the inactive clear in its `else`; the window bit from the record's index `r - Moji_work` (no idx local); the `func_8001D878` test folded into the condition; one flat script loop (a glyph's countdown, else the handler, then the pause test); each SPRT field re-reading the text byte, as the asm does; the link macro reading the display buffer once per link into a local (3,772); then (`acd58a36`) the next-primitive word through a local `next` set at each site (set more than once in the loop, loop.c leaves it in place, so the address is built at each use as in the asm and the saved registers line up) and the two flag bits as two `|=` (2,789), and (`6cc4dd8f`) the first clip rectangle's address in a local ahead of the store (2,664). Spellings of the scratchpad word itself (an index, a byte offset, `s32`) gave the same code. Left: the scheduling around the two clip rectangles and the link (the asm reads the primitive's tag before the display buffer), and the original's frame is 8 bytes larger (0x50 against 0x48). |
| `func_8001FE38` | 1,348 B | 263 -> 243 (score 11,894 -> 9,310; 1,180 B) | FUNCTIONAL, improved (`af6dece8`, tag `1856b5f1`): the goto form as a while loop with two switches (the flag character, then the conversion), one `DBG_PUT` append macro. Functest PASS (200,692 checks). Left: the original addresses `Debug_text_queue_end`, `Debug_text_page` and `Debug_text_page_shown` absolutely (`lui`/`%lo`, `$at` stores), about two instructions per access and most of the 168-byte gap: a `-G0` block, a D1 decision gate (as `[]` externs: 11,545, cc1 holds the address in `s1`); the asm also keeps 0x10000000 in `s1` (frame 0x20 against 0x18). Tried: three other forms of the width loop (10,040, 9,368, 9,310). |
| `func_80029608` | 1,072 B | score 12,313 -> 4,417 (147 lines; 1,052 B) | FUNCTIONAL, improved (`015bdb99`, on `7078a5e7`: `gte_mtc2_sxy3` / `gte_mtc2_sz3` / `gte_mtc2_sz4` in `include/gte.h`, one asm statement each, the identity test extended): the GTE writes as one statement (locals loaded first gave 9,877), the colour word read once before each loop, the OT base read per primitive and the slot address used for both link halves, the primitive pointer at scratchpad 0x70 itself (4,587 -> 4,417). Functest PASS (9,145 checks). Left: register allocation (the asm keeps 0x7000000 / 0x9000000 and 0xFFFFFF in s-registers, saves s0..s5). Tried: the loop count's decrement among the GTE ops (3,952; a scheduling device, not kept), at the loop body's top (4,597). |
| `func_8006430C` | 1,040 B | 230 -> 112 (score 13,128 -> 3,148; 1,056 B) | FUNCTIONAL, improved (`69c7271c`): the texture store and the advance in each case that keeps the sprite; modes 9..12 one case with an inner switch, the count `n` kept across entries (initialised to 0, the asm's `s6`); the sprite tag one whole-word store, the draw-mode packet's `2 << 24` then `catPrim`; FxItemEntry's first halfword one `u16 cellmode` (the asm's one `lhu`, the end test the halfword's sign). Functest PASS (2,532 checks). Left: the frame (0x50 against 0x48) and register allocation. Tried: bitfields `cell:8` / `mode:8` (cc1 still loads bytes), the mode as `s32` (3,348) against `u32` (3,148). |
| `func_8004B6AC` | 1,820 B | 288 -> 235 (score 12,468 -> 8,233; 1,840 B) | FUNCTIONAL, improved (`561a562d`, on `0bb78333`: two functest rows with a tie on the dominant axis); functest PASS (21,584 checks; `func_8004B414`'s 13,661 too), 3 of 3 hand mutants killed (two of them, `>=` on a tie, only after `0bb78333`). The dominant-axis test as `ABS(dx) > ABS(dz) && ABS(dx) > ABS(dy)`, then `ABS(dz) > ABS(dy)`, with a `?:` macro (fold splits the right operand into the asm's two-arm `bltz` compare and makes the left an `abs`; locals: 10,498, the operands the other way round: 8,353); the box list header through `PS1_KUSEG_P` of the masked address (no KSEG0 OR, as the asm); the ceiling's `top - 1` through a temp (fold reassociates otherwise); the part pointer and type read after the four box words; the adjustment's x sum read first. Left: cc1 hoists the scratchpad addresses 0xC2 and 0xD2 out of the cell loop into stack slots (the asm builds them with `lui` at each use; frame 0x80 against 0x70), and keeps `flag ^ 0x8000` on the stack where the asm holds it in `s8`. Tried: the part test as `(flag & 0x8000) \|\| !(... & 0x8000)` (12,708), `flag ^ 0x8000` in a local (12,608). |

## m7-lane6big6 (r1)

Range base `d4183f60`; figures are `tools/diff.py FUNC --nonmatching` on a fully built tree. The score moves by about 10 with comment edits (offsets and
relocations), so each figure was measured again after its comment was written. Picks: lane6big5's left-over `func_80067174`, then the largest scores among
the main FUNCTIONALs no lane claims, skipping the files another lane edits today (`game_800203A8.c`: swfix; `game_8002D004.c`, `game_8001F23C.c`: swfix
commits in the last two days).

| function | size | lines | state |
|---|---|---|---|
| `func_80067174` | | | MATCHING (`3a3a7bcd`, `2552035e`), named `Card_slot_save_load` (`50defb62`, `c9270383`) |
| `func_80065E08` | 1,716 B | | MATCHING (`a3063148`), named `Save_image_check` (`fc513542`); `docs/pc-card.md` and `docs/claims.md` still use the old name |
| `Title_menu_tabs_draw` | 1,364 B | score 26,490 -> 2,550 | FUNCTIONAL, improved, with a new functest (`c0609178`, `df313ad3`); the farm permuter job never started inside its 3,000 s deadline (the queue) and was cancelled |
| `Save_image_seal` | 1,828 B | score 39,856 -> 210 | FUNCTIONAL, improved (`d48f17bf`): the six blocks written out; the farm permuter (20 min, 8 cores, 23,202 iterations) only tied |
| `func_80050C2C` | 2,256 B | score 28,936 -> 1,065 | FUNCTIONAL, improved (`27a2e9cc`): register allocation left; the farm permuter (20 min, 8 cores, 38,329 iterations) got 180 against its base 235 only inside a `do { } while (0)`, not kept |
| `func_8004A060` | 3,116 B | 456 -> 343 (2,600 -> 3,112 B; score 21,135 -> 2,170) | FUNCTIONAL, improved (`f363e7f8`): the four ramps written out (they shared one body); its functest now covers every shape |
| `func_80051F08` | 1,568 B | score 15,349 -> 929 | FUNCTIONAL, improved (`8527f403`): the axis tests written out; residue: the original's 0xF8-byte frame (in place) |
| `func_80052B04` | 1,620 B | 277 -> 79 (1,588 -> 1,620 B; score 14,073 -> 1,126) | FUNCTIONAL, improved (`b3801a7a`): the retry as a goto, the adjustment as plain sequential updates, `ABS` written out at each comparison; residue: cc1 keeps the addresses of 0xC4 and 0xC2 in registers, register swaps |
| `func_800514FC` | 1,140 B | 243 -> 47 (1,068 -> 1,144 B; score 14,680 -> 925) | FUNCTIONAL, improved (`30494d8f`): the identity matrix a word at a time, `func_8004B3C0`'s body written out, the probe copy in both arms. The box test's call: the original passes only a0 (a1 stays 0x1F8000C0 from the probe copy); an unprototyped one-argument call measures 355 but would hand the PC's box tests (they read their second argument) an undefined value, so it needs a `PC_HOOK` site first (a later task). The farm permuter (20 min, 8 cores, about 105,000 iterations) got 195 only by duplicating `ent += 0x10` into both arms of an `if`, a device, not kept |
| `func_8004F44C` | 1,136 B | 219 -> 92 (860 -> 1,136 B; score 14,099 -> 1,998) | FUNCTIONAL, improved (`aeec6e4a`): the cases in the asm's order, `ABS` written out; functest PASS (110,113 checks), a `>=` mutant killed. Residue: the e[] stores scheduled after the next test's load, the first x move's own tail where the asm jumps into the second's; volatile reads 9,786, e[] as one expression 1,953 at 1,148 B |
| `func_8004B6AC` | 1,820 B | 237 -> 168 (1,840 -> 1,824 B; score 8,243 -> 5,278) | FUNCTIONAL, improved (`3e019d65`): the passes and the cells as the asm's gotos, `flag ^ 0x8000` once per pass; functest PASS (21,584 checks), a pass-count mutant killed. Residue: cc1 keeps the addresses of 0xC2, 0xD2, 0xC4 in registers across the function (a for or do-while cell loop 5,965 at 1,844 B; the block-form adjustment 5,588) |
| `func_80053B40` | 1,980 B | 2,789 | not changed: the original's frame is 0x50 against our 0x48, with an 8-byte slot at 0x20 that no instruction uses: an unused `RECT` declared after `rect` gives the 0x50 frame and 67 lines, score 2,510 (measured, not kept: an unused local only for the frame); the rest is scheduling |

Skipped: `func_80034EB8` (hand-written GTE asm), the `game_800203A8.c` functions (swfix's file today), `func_800329D4` (its scratchpad symbols
block a C form), `func_80038894` and `func_8001BB4C` (no functest; one per function would not fit the round), `func_800346AC` (lane6big5's attempts
do not converge), `func_8004441C` (claimed by the decomp lane), `func_8004BDC8` (9,532 B, out of a round's reach).

## m7-lane6big7 (r1)

Range base `b60aafbd` (master merged, `make check` green); figures are `tools/diff.py FUNC --nonmatching` on a fully built tree. Picks: the largest scores among
main's FUNCTIONALs that no lane claims. `game_800203A8.c` is no longer skipped: swfix's last change there (`Map_draw_visible_models`, MATCHING) is in master, and this
range merges cleanly with master's tip.

| function | size | lines | state |
|---|---|---|---|
| `func_80025900` | 2,412 B | 597 -> 174 (score 45,990 -> 6,735; 2,600 -> 2,416 B) | FUNCTIONAL, improved (`d2c9bf7e`, `3798a7cd`, `3a397df2`, `3f07447f`); **bug fix**: the old C dropped a back face on flag bit 25, the asm tests bit 24 (`sll v0, s1, 7; bltz` after the 0x1C0 test); functest 9 -> 19 checks, the bit-25 test fails the new row |
| `func_80024F30` | 2,072 B | 543 -> 174 (score 41,424 -> 5,840; 2,292 -> 2,068 B) | FUNCTIONAL, improved (`2e150250`, `3f07447f`), with a new link-path functest (`src/pc/functest/func_80024F30.c`, 10 checks; four mutations fail it: the chained tag with the head's word, bit 25 for 24, bit 30 inverted, no PC guard) |
| `func_80023EA8` | 1,988 B | 470 -> 185 (score 34,859 -> 6,796; 2,016 -> 1,992 B) | FUNCTIONAL, improved (`5096015b`); functest PASS (24,310 checks), the near-threshold mutation fails 2 |
| `func_80014BCC` | 1,300 B | score 25,455 -> MATCH | MATCHING (`9e6271b2`), named `Motion_script_run` (`23179fb0`): the script address and index read again at every use, the loop on the opcode as s16, case 27 before case 26 (the asm's layout: 545 against 8,170 in value order), case 17's byte before the zero; `sub`'s first 0x14 bytes typed (`MotionSub`) |
| `func_8002EA50` | 1,088 B | 230 -> 92 (score 19,489 -> 5,700; 712 -> 964 B) | FUNCTIONAL, improved (`1c4eb4e2`), with a new functest (`b0cd7c3b`, 34 checks; two mutations fail it): the helpers `static inline`, each kind with its own fill, the selector and player bytes of the entry read as bytes; residue: the player's record (the asm's base 0x58 into Player_work's second record) |

The naming pass of the three (`df989c7e`) names their locals; the functions keep their numeric names. The three are one family (a model block's faces, POLY_FT4 from scratchpad 0x70 into the table at 0x3C) and now share one form: flag bits as sign tests of
shifts (`FL_BIT`, the asm's `sll; bltz`), the five stack words as separate scalars (func_80025900: 13,596 -> 9,776), the block from 0x100 as `QuadWork`
through one base (the asm's s0), the corner words through a pointer one past the flag word, the size test's skews computed first, the tag `9 << 24` in a local.
The corner and origin shifts go through `SHL` (a u32 shift: a negative corner byte shifted with `<<` is undefined); its `& 31` is left out (func_80023EA8
6,796 against 7,486 with it).

Residue, measured in func_80025900's drafts (in place there): the asm's LWC2 has no memory clobber where `include/gte.h`'s has one (6,191 -> 5,929 without it;
not taken: gte.h is shared), its SZ0..SZ3 stores use four address registers built first, and the 0xFFFFFF link mask sits in s6 (a mask local fails the PC's
C6 lint). The PC guard on a chained first face (`head < 2`) costs one word (head == 0: 6,440 at 2,412 B).

Skipped: `func_80021B14` and `func_8002235C` (their C is a forwarder to the shared `Tile_faces`, so `--nonmatching` compares 32 B against 1,740 / 1,848: the
score says nothing; a match needs the body written twice), `func_8002B644`, `func_8002C0C4`, `func_80029C18`, `Model_draw_placed`, `func_80022A94` (hand-written GTE
asm: no C form gets near), `func_80038894`, `func_8001BB4C`, `Model_draw_jointed`, `func_80023144` (no functest; one per function would not fit the time left), `func_8001FE38` (swfix edits
`game_8001F23C.c` today).

## m7-lane6big8 (r1)

Range base `dbef4bcd` (master merged, `make check` green); figures are `tools/diff.py FUNC --nonmatching` on a fully built tree. Picks: the largest scores among
main's FUNCTIONALs that no lane claims and that have a functest, after m7-lane6big7's skips.

| function | size | lines | state |
|---|---|---|---|
| `func_8004441C` | 1,296 B | 327 -> 105 (score 24,658 -> 1,300; 1,008 -> 1,308 B) | FUNCTIONAL, improved (`c77f1141`): the asm's case order (the default with `case 0` first, which gives the table its seven entries from 0; the shared end block inside kind 2, reached by `goto` from the default and kind 1), f44/f46 through one `s16 *` (the asm's a0 = rec + 0x44: f44 is read again after every store through it, f3E is not), the table limit and the level in one variable (the asm loads the limit into the level's a2), the scale matrix and the colour word `static inline`, the colour as `(l << 8) \| (0x02000000 \| l) \| (l << 16)` (a sweep of the 120 orders and groupings: this one keeps the asm's shared `or; sw` tail in kind 5), kinds 1 and default with the division in the then-arm and `level = 0x80` in the else, kind 4's level as a shift then a clamp. Functest PASS (12,321 checks) |
| `Actor_action_turn_in_place` | 984 B | 138 -> 58 (score 9,095 -> 670; 788 -> 992 B) | FUNCTIONAL, improved (`3a2fe98b`): phase 0 as the asm's two nested four-way switches (facing, then the facing it comes from), `pick = 0` at entry (the asm's s1, set before the jump table), the call skipped by `goto` for (d = 0, e = 0) and the out-of-range facings, the picks in the order whose copies the asm keeps (d = 1 case 3, d = 2 case 3, d = 3 case 2 first), phase 2's call as two calls (`!= 1` first), phases 0 and 2 updating the phase byte in place (`+= 2`; phases 3 and 5 keep the load-first form: in place they go 670 -> 895 / 1,170). Functest PASS (60,441 checks); two mutants (one pick, the d = 0 skip) fail 56 and 259 |
| `func_800514FC` | 1,140 B | 47 -> 43 (score 925 -> 895) | FUNCTIONAL, improved (`d6f0ecba`); Addendum 1's `VERSION_PC` site measured, not kept: see below; functest PASS (27,006 checks) |

**func_8004441C, residue.** The register choice: the asm keeps the f44 pointer in a0 and the level in a2 (rec in a1); the C allocates them the other way
round (every declaration order and the `(u8 *)rec + 0x44` view give the same). Kind 2's `beqz` delay slot: the asm fills it with `li a2,0x80`; with the
else-arm form the C leaves a nop, with `level = 0x80` before the test cc1 reuses that register for the `0x80 - f0A` (1,280 B, 2,005). `level` as s16/u16/u32
is worse (3,595 and up).

**Actor_action_turn_in_place, residue.** d = 3's pick 9 keeps its own copy (8 bytes) where the asm jumps to d = 1's; no order of d = 3's three cases changes it. Phases 3
and 5 load the phase byte into v1 where the asm uses v0.

**func_800514FC, Addendum 1.** The box-test call as `#ifdef VERSION_PC` (the typed two-argument call) / `#else` (an unprototyped one-argument call, a0 only):
925 -> 350, then with the cell's list as its own pointer (`list`, the asm's v1 temp before `ent`) 335 / 345 on a built tree. Not MATCHING: two residues
remain, (1) the identity's first word (`mw[0] = 0x1000`) is stored before `lh a0,0x56(s7)` where the asm stores it in RotMatrixY's delay slot (the
asm's `move a1,s0` comes first), (2) the record pointers swap s3/s4 and s1/s2 (`ent` / `part`, `ent + 8` / `cnt`). So the site stays out (the addendum's
rule) and only `list` is kept (925 -> 895).

## m7-lane6big9 (r1)

Range base `ce8b7846` (master merged, `make check` green); figures are `tools/diff.py FUNC --nonmatching` on a fully built tree. Item 1 is the
`include/gte.h` LWC2 form without the memory clobber (`gte_lwc2_m`, `200e7332`: the loaded word is the asm's `"m"` input, the PC side unchanged,
`tests/test_gte_identity.py` 8 passed); then the largest scores no lane claims, after m7-lane6big7/8's skips.

| function | size | lines | state |
|---|---|---|---|
| `func_80025900` | 2,412 B | score 6,735 -> 6,633 | FUNCTIONAL, improved (`e0a656bd`): the six RTPT loads through `gte_lwc2_m`; the RTPS-group loads (+120) and the DPCS load (+80) as `_m` cost more, all nine 6,833 |
| `func_80024F30` | 2,072 B | score 5,840 -> 5,598 | FUNCTIONAL, improved (`e0a656bd`), the same six loads |
| `func_80023EA8` | 1,988 B | score 6,796 -> 6,694 | FUNCTIONAL, improved (`e0a656bd`), the same six loads |
| `func_8001FE38` | 1,348 B | 243 -> 172 (score 9,310 -> 6,155; at -G0 5,798 -> 2,610) | FUNCTIONAL, improved (`6607c2fd`): each append a post-increment of the cursor, `%s`'s pointer not const, `%c` as a byte (`include/vararg.h` `VA_U8`), a number's argument read inside the call, the `$` test first, `flags` cleared before `VA_START`, the range tests as two compares; functest PASS (200,692 checks) |
| `func_80023144` | 1,320 B | 282 -> 180 (score 20,481 -> 4,715; 1,416 -> 1,316 B) | FUNCTIONAL, a new functest (`38c77ce7`, 2,416 checks; it found the step halfwords zero-extended, fixed there) and improved (`bdd7de64`) |

**func_8001FE38, residue.** Most of it is the -G0 form: the asm reaches the cursor `Debug_text_queue_end` and the two debug switches `Debug_text_page`/`Debug_text_page_shown`
by `lui` per access, and the function ends exactly where the approved -G0 unit `game_8002037C.c` starts (D1 amendment 2026-10-19), which stores the same
two switches. A -G0 block for it (a D1 decision gate: asked in the report) would take it to 2,610 / 104 lines. What -G0 leaves: the 0x10000000 the asm keeps
in s1 (cc1 hoists the 0xF7FFF00F mask instead), the width loop (the asm walks it in a register and stores fmt each pass) and the order of a number's two
argument registers. Measured and not kept: fmt as non-const (worse: 5,745 / 9,440), a copy of the digit pointer in the width loop, `while` forms, the
`$` test against `*fmt`, `flags |= 0xF` as its own statement.

**func_80023144, the test.** An asm model over a full copy of RAM, calling the same library callees (SquareRoot0, ratan2, rsin over a filled sine table);
the C must leave the whole RAM and the scratchpad cursor byte-identical (the VSync(1) value checked against the clock); three literal cases. Hand
mutations fail it: /24 as /23 (812 checks), the column wrap at `>` (754), no +0x18 copy (633), the angle edge at `<= 0x800` (2). It found a real bug:
`TitleRec` holds h20/h22 as u16 and the moving step added them zero-extended where the asm loads them signed (572 checks failed before the fix).

**func_80023144, residue.** The register choice (the asm's s-registers are one off from cc1's through the whole function), the loop constants (the asm
hoists 0x02000000, 0xFFFFFF and 0x04000000 to the record loop and keeps 0x00200020 and the colour code in t-registers at the row loop; cc1 hoists
0x00200020 to the record loop), the frame counter and scroll updates through an address register (the asm uses `lui` per access) and the draw's
first loads in another order. Measured and not kept: the DR_MODE's command word with its OR the other way round (4,855), the store orders that put
the command word before the link (6,300 and up), the record loop's end as `D_800BBCF8` (4,740), `0x00200020` as a local (6,487).

Skipped (as m7-lane6big7/8): `func_8002235C`, `func_80021B14` (Tile_faces forwarders), `func_8002B644`, `func_8002C0C4` (hand-written GTE), `func_800346AC`.
Next by score with no functest: `func_8003AD14` (15,922).

## m7-lane6big10 (r1)

Range base `d4ea76af` (master merged, `make check` green); figures are `tools/diff.py FUNC --nonmatching` on a fully built tree. Scope: main's
FUNCTIONAL functions of 1,000 B or more by hand, `func_8003AD14` first, then the next by score.

| function | size | lines | state |
|---|---|---|---|
| `func_8003AD14` | 1,068 B | score 15,922 -> 312 (57 lines; the old form 760 B) | FUNCTIONAL, a new functest (`02d66532`, 1,371 checks) and improved (`245826bf`) |
| `func_80038894` | 2,616 B | score 25,633 -> 2,200 (211 lines; 3,140 -> 2,628 B) | FUNCTIONAL, a new functest (`a94834b5`, 380,135 checks) and improved (`b96638ec`, `11131af6`); readable locals (`96e9f6a1`) |

**func_8003AD14, the forms.** The table as three nested loops over `[2][2][4]` and the walk as 0x800 records in blocks of 16 with one choice
word read per block (6,791 together); the record number written `i + j` at each use (a local of its own is strength-reduced: 4,972); the halfword
+6 through the literal `STAGE_IDX + 6` (the asm's hoisted 0x8015C006: 1,082 from 3,207); the walk reusing the table loops' `i` / `j` (NEEDED,
commented: fresh counters 547, the other pairs 337 to 397, `k` outer with `i = k + j` 982). **Residue:** register choice only (the walk's outer
counter in s5 against the asm's s3, the table loop's pointer and `k` swapped); every declaration order gives the same. Two farm permuter runs
(8 cores, 40 min each): from the 787 form the best (235) was the `i + j` rewrite already in the 312 form; from the 312 form the best (195) adds a
conditional store that changes what the function does, not used.

**func_80038894, the test.** An asm model of the scene camera's step over the whole RAM and scratchpad image, its calls recorded in order:
`func_8001E550` and `func_800392CC` through the generic hook (new kinds `FTG_1E550`, `FTG_392CC`), `func_80049C54` through its hook, and
`func_80037FB4` through its hook as a `FUNCTEST_DOUBLES` double now (the step calls it in its own object, where `--wrap` does not reach;
`Scene_view_draw`'s test keeps the same hook). 10 literal rows, 20,000 seeded cases (the mode and hold bytes off only 1/8 of the time, the yaw
edges 0x1FF / 0x200 and 0x60 / 0x61), 27 paths each run 100 times or more, 14 flawed models rejected. Hand mutants of the C: the blend limit
`> 0x5F` (72 checks fail), the distance clamp at `>= 0x302` (68), the shake step `-9` (4,011), the speed edge `> 0x48` (129); `>= 0x300`,
`CAMB(7) <= 0xA` and `t > 0x200` are equivalent mutants (the clamp and the countdown give the same values at the edge).

**func_80038894, the forms**, each measured (in the function's comment): the block through a pointer `cam` (the asm's s0) with the mode, state
and hold bytes read absolutely (6,002 from 25,633; 3,140 -> 2,612 B); the target object's address read again at each use
(5,202); +0x10 stored in each arm (4,592); the blend step as `+=` (4,255); state 3's press joining state 5's follow by a `goto` (3,770); the
tail's angle wrap through a temp (3,690); the blended vector's words through scalars stored after the six divisions (2,975); state 4's turn as
one shared add (2,830); the settle store as `-1` through the s8 (2,825); the settled copies +0x48 before +0x50 (2,805); the blend's second weight
written at each use (2,450); state 4's other arm testing the equal case first (2,365); the speed read into a temp and then copied (2,200).
Measured and not kept: state 4 without the wrap temps (2,960; in one arm 2,375), fresh scalars for the blended vector (2,460 to 2,811 in six
mappings), another local for the follow's yaw (2,821 for each of seven), `ABS()` for the speed (2,480), `-d` of the reloaded halfword (2,365).

**func_80038894, residue.** It can't be MATCHING: the blended aim passes a 4-word vector whose last word the asm never writes (an unset local,
FUNCTIONAL by the 2026-10-23 ruling, as `func_80020BB4`; the C stores 0 there so the native build reads no stray stack). Of the rest: the asm's
`Camera_yaw_distance` call loads a second argument (the block's +0x10) that the MATCHING one-parameter prototype can't give honestly (an old
two-parameter prototype in the original, most likely); register choice in the blend (t1 / t2 swapped) and in the tail's six divisions; the follow
keeps its yaw in a t-register where the asm uses v0. A farm permuter run (8 cores, 30 min) from the 2,200 form: the best (permuter score 1,460 from
2,295) wraps state 4's second arm in `do { } while (0)` and divides by a dead copy (`d = t1; d = ... / d`), two scheduling devices, not used.

**Not done.** `func_8001FE38`: no -G0 block cut (item 3: no addendum approved it). Skipped as the task says: `func_8002235C`, `func_80021B14`,
`func_8002B644`, `func_8002C0C4`, `func_800346AC`. Next by score with no lane on them: `Model_draw_jointed` (23,431), `func_8001BB4C` (21,838),
`func_8002466C` (14,544), `func_8002D50C` (14,298, has a functest); `func_8004BDC8` (246,191) and `func_800329D4` (50,242) stay out of reach by hand.

## m7-lane6big11 (r1)
Range base `a71d6a11` (the merge of master). Figures are `tools/diff.py --nonmatching` (differing lines, score, size).

**func_8001FE38 (FUNCTIONAL).** Cut into `src/main/game_8001FE38.c` at -G0 (D1 amendment 2026-10-25): the cursor and the debug switches
are reached by lui/%lo per access, which only -G0 gives. 172 lines, 6,155 at -G32 -> 132 lines, 2,750 at -G0 -> 88 lines, 835 (a number's
argument read as a `long` after %l, one shared call for the numbers, %u joining %d's tail, the width loop on a pointer of its own) -> 73
lines, 475, 1,344 B against 1,348 (the digit through a pointer to it, the lead of a farm permuter run, 8 cores, 2,400 s). The run's other
leads reuse the `VaList` as a temporary or add a `volatile`; not taken. Left: one register copy in the width loop and the offsets after it.
Two xdecl exceptions: `Frame_skip_scene_draw` and `Debug_text_page` are `[]` in the -G32 unit and scalars in the -G0 files.

**The original's inline GTE sequences.** The hand-written GTE functions of `game_800203A8.c` are the Psy-Q inline macros: each loads its
matrix, column or vector through `$12..$14` from a pointer rebuilt by lui/ori at every use. `include/gte.h` had the matrix ones
(`gte_ctc2_rt` / `_tr` / `_tv`); added `gte_mtc2_ircol` / `gte_mfc2_ircol` (IR1..3 from / to the halfwords at +0, +6, +12: a matrix column)
and `gte_mfc2_sz3q` (the word = SZ3 >> 2), with their identity test. A scratchpad pointer must be a `SPAD()` expression at each use: a
pointer local is kept in a saved register (5,047 for `Model_draw_jointed`).

**Model_draw_jointed (FUNCTIONAL, functest).** 297 lines, 23,431, 1,496 B -> 31 lines, 215, 1,656 B (the size equal). Left: the frame, 0x50
against 0x58, the screen word and the depth 8 bytes higher. An unused 8-byte local between the turned offset and the screen word makes it
byte-identical (measured, plain `tools/diff.py`: MATCH), but a local only for the frame is not a MATCHING form. The same empty 8 bytes are in
the frames of `Model_draw_jointed_st17` and `func_8002DEEC` (both still `INCLUDE_ASM`); `Stg_model_draw_colour_attributes`, `Stg_model_draw_indexed_colours` and `Stg_model_draw_sequential_colours` have
none. The functest (`src/pc/functest/Model_draw_jointed.c`): the asm as a model on the PC GTE, 31 literal rows, 3,000 random cases (RAM,
scratchpad, all 64 GTE registers at the end and at every call), 21 flawed models each rejected at least 3 times; `func_80029608` is a
FUNCTEST_DOUBLES entry now (a recording double that scrambles what the callee clobbers). Hand mutants of the C: 4 of 4 caught.

**func_8002A160 -> Model_draw_placed (MATCHING).** 24,606 -> 820 with the sequences above (the record's matrix and position copied as a
`MATRIX` and an `SVECTOR`) -> 0: the bit-7 fog word as one expression over the table byte. The scale byte's load matches before, between or
after the two copies. Renamed in a `[sym]` commit.

**Next.** The same sequences should reach `Model_draw_jointed_st17` and `func_8002DEEC` (`INCLUDE_ASM`, the frame question above),
`func_80034EB8` (14,978), `Shadow_draw_queued_quad` (9,445), `func_80035508` (3,030), `Stg_model_draw_sequential_colours` (21,388), `Stg_model_draw_colour_attributes` and `Stg_model_draw_indexed_colours`.
Not attempted: `func_8001BB4C` (21,838), `func_8002466C` (14,544), `func_8002D50C` (14,298).

## m7-lane6big12 r1 (2026-10-25): the jointed drawers and the inline-GTE family

Base: the merge of master d458a8a41. Figures are `tools/diff.py` (plain for MATCHING, `--nonmatching` for FUNCTIONAL).

| Function | Before | Now | Tier |
|---|---|---|---|
| `Model_draw_jointed` (was `func_80028F90`) | 31 lines, 215 | MATCH | MATCHING: `s32 tv[6]`, the frame slot the two siblings share (docs/compiler.md section 7) |
| `Model_draw_jointed_st17` (was `func_8002831C`) | `INCLUDE_ASM` | MATCH | MATCHING: Model_draw_jointed's body, func_800289A0, IR0 = the scratchpad address 0x1F8000EC |
| `func_8002DEEC` | `INCLUDE_ASM` (645) | 6 lines, 125, 1,248 B against 1,252 | FUNCTIONAL, functest (27 rows, 3,000 cases, 23 flawed models; hand mutant: 239 of 3,055 checks fail) |
| `Stg_model_draw_indexed_colours`, `Stg_model_draw_sequential_colours` | 220 lines, 21,388 each | MATCH | MATCHING (one family: the asm differs only in the callee); tests kept |
| `Stg_model_draw_colour_attributes` | `INCLUDE_ASM` | MATCH | MATCHING: the same step, `func_8002AEE4` takes two arguments (its asm reads only a0, a1) |
| `Shadow_draw_queued_quad` | 160 lines, 9,445 | MATCH | MATCHING: POLY_FT4, SVECTOR[4] corners, `gte_ldv0` of the record |
| `func_80035508` | 55 lines, 3,030 | byte-identical | FUNCTIONAL: only with a pad word (`s32 sxy[2]`) no sibling shares |
| `func_80034EB8` | 271 lines, 14,978 | 241 lines, 12,763, 1,352 B against 1,444 | FUNCTIONAL; its test passes (228 lines, 12,332 before its walkers were typed `PL_WORK *`) |

**The three jointed drawers.** One body: the record's position projected, the depth window, the on-screen bit, the near / middle / far
block list, then per joint the matrix turned by the world rotation (`JOINT_TURN`, `include/jointdraw.h`), the offset turned and stored
by `gte_swc2_mac` (one asm statement for the three MAC stores: three `gte_swc2` let cc1 hoist the address into a saved register in
`func_8002DEEC`) and the block handed on. The st17 twin and `func_8002DEEC` load IR0 with the scratchpad *address* 0x1F8000EC before a
joint's own colour (most likely a value-taking IR0 load handed the address).

**func_8002DEEC's last instruction.** The fog table byte is loaded as `lui $at; ori $at, 0x0DC0; addu $at, idx; lbu 0($at)`: the
`%lo` folded into an `ori` instead of the load's offset. Neither cc1 nor maspsx (2.56 and 2.21 tried) emits it; `func_8002DE5C` in the
same object has `lui/ori` pairs of the same kind (docs/hard/hard-m7-lane4d.md), so the object was most likely assembled by an older aspsx. A
per-file aspsx setting would be a D1 question, not taken here.

**The model draw steps.** `Stg_model_draw_indexed_colours` matched once the list address is stored in each depth branch (cc1's cross-jump makes the
original's single store) and `rec->lists` is read in each branch. `Stg_model_draw_sequential_colours` and `Stg_model_draw_colour_attributes` are the same body.

**Shadow_draw_queued_quad.** The depth goes through one stack word (SZ3 / 4, later AVSZ4's OTZ), the write pointer is bumped by
`*SPAD(0x70) = (w = *SPAD(0x70)) + 0x28` (16 lines -> the size), the OT slot is a local (the macro's argument is evaluated twice),
and `gte_ldv0(rec)` instead of two `gte_lwc2` gave `rec` and `a` their registers (fp and s7).

**gte_ldv0 (new).** V0 from two words through one register with *no* memory clobber, as the Psy-Q macro: with it, a table entry read
before the load is kept for the store after it (`func_80035508`'s object pointer). `gte_lwc2` has the clobber and forces a reread.

**func_80035508.** With `gte_ldv0` and the table reread at each use the code is byte-identical, but the frame has an empty word between
SXY2 (sp+0) and the depth (sp+8); no other function stores SXY2 and SZ3 / 4 this way, so the pad stays FUNCTIONAL (an SVECTOR for
SXY2 matches too: the same pad).

**Next.** `func_80034EB8`: its locals in the frame (the original keeps the kept vectors and both depths on the stack). Names for the
model draw steps (`Stg_model_draw_start*` proposed in their comments) and `Shadow_draw_queued_quad` in a naming pass. Not attempted:
`func_8001BB4C` (21,838), `func_8002466C` (14,544), `func_8002D50C` (14,298).

## m7-lane6big13 r1 (2026-10-25): the older-aspsx count, Shadow_draw_queued_quad back to FUNCTIONAL

Base: the merge of master c272ca1ab (5b32a8279).

**Shadow_draw_queued_quad (review P2).** Its four `SVECTOR` pads are never written and are read by the word loads (LWC2): an unset-local read, so not
MATCHING. With the pads set to 0 it is 984 B against 968 B (7 differing lines, score 433: the four stores); that form is FUNCTIONAL again
(its functest passes, 9,197 checks) and the PS1 build takes the asm.

**The older-aspsx count (for the user's decision).** Every function of `asm/us/main/nonmatchings` was searched for what aspsx 2.56, as maspsx
models it, does not emit:

| Trait | Sites | Functions |
|---|---|---|
| an `$at` expansion with the low half by `ori` (`lui $at; ori $at; addu $at, $at, idx; lbu 0($at)`) | 1 | `func_8002DEEC` (the only `ori $at, $at` in the game's C code; the other one is a LOGO library routine) |
| `li` of a small constant by `ori r, $zero, n` (n < 0x8000; maspsx: aspsx below 2.50, where 2.56 gives `addiu`) | 3 | `func_8002DE5C` (2), `func_8002DEEC` (1) |
| (the same, in hand-written code) | 3 | `func_80017618` (start-up: sets `$sp`; not cc1 output, not counted) |

So the number is **2 functions**, adjacent in `game_8002D004.c` (`func_8002DE5C` walks the records and calls `func_8002DEEC`); every other
function of that file has `addiu` for a small `li` (e.g. `func_8002FA38`, 14 sites) and the 2.56 `$at` form for symbols. Most likely the two
were one small original object assembled by an aspsx 2.3x/2.4x.

The `ori $at` load is the only memory access in the whole game with a *negative* numeric offset: cc1 writes `((u8 *)0x800C0DC0)[i]` as
`lbu $2,-2146693696($4)` (a symbol gives `lbu $2,D($4)`). Positive numeric offsets (the scratchpad, `func_80025900`) are expanded `lui $at;
addu $at, idx, $at; lbu %lo($at)`, which maspsx already does. **Probe** (scratch copy of maspsx, nothing committed): with the fog table read
as `((u8 *)0x800C0DC0)[(z / 128) & 0x1F]`, `--aspsx-version=2.34` (maspsx then expands `li` itself; the `$at` symbol form is 2.30+, as in the
file) and one added expansion (a load offset below -32768 as `li $at, n; addu $at, $at, base; op 0($at)`), `func_8002DEEC` is **word-identical**
(299 words, jump targets masked). With the expansion at 2.56: 2 words off (the `li` by `addiu`); without it: 13 (2.34) / 15 (2.56).
`func_8002DE5C` is not reached by the same setting: its `lui/ori` of the end address (a `li` / `la` of 0x800C4B00 by `ori`) comes with a
separate `addiu -0x560` scheduled after `sw $ra`, which cc1 folds into the constant for every form tried (docs/hard/hard-m7-lane4d.md); a
`la sym` as `lui/ori` expansion under 2.34 gives the pair but not the separate add.

**The decision.** (A) a per-block aspsx version for `func_8002DEEC` (2.34, a cut of `game_8002D004.c` like the `-G0` blocks) plus a maspsx
patch for the negative numeric offset (`tools/maspsx-patches/`, limited to aspsx below 2.50: no other site in the game has such an offset, so
nothing else moves), which makes it MATCHING; or (B) it stays FUNCTIONAL. `func_8002DE5C` stays asm either way for now.
**Decided 2026-12-03 (user, TG1-Q1 (b)): (A), for both functions** (m7-oldaspsx1).

**func_8002D50C (closer).** 75 differing lines, score 1,869, 1,176 B against 1,172 B (240 lines, 14,298 before): the inline GTE sequences
(`gte_ctc2_rt/tr`, `gte_lwc2`, `gte_swc2_mac`), the two branches each loading their own corner words, the tags by `addPrimLen` /
`addPrimsLen`. Not MATCHING: halves of `v` that the original leaves unset (set to 0 here, the functest's model; without them the test fails on
GTE registers 4 and 5), the record count read and cleared in the `-G0` form, and `&sxy` kept in `t9` across the loop by the original.

**func_80034EB8 (closer).** 167 differing lines, score 7,361, 1,420 B against 1,444 B (241 lines, 12,763 before). What moved it: the frame's
slots in the asm's order (screen point at 0x38, kept vectors at 0x40 / 0x48, current at 0x50, depths at 0x58 / 0x5C, and an unused 0x20 bytes
below), the screen point as two halfwords (read `lhu` for the unsigned window test and `lh` for the kept x), the two window tests as two
separate `if`s (the asm tests the depth gate again after the first), the player's record by index from `D_800B51B0`. Still off: cc1 derives
the record pointer from the flag walker (the original keeps a byte offset from 0 on `D_800B51B0` and `&f174` as a separate walker), the mode
table's row offset is hoisted out of both loops and spilled (the original computes it per record), and the near table's flags are read through
`Nearobj_table + 6` where the original holds `&Nearobj_table[0].flags` and `&Nearobj_table` in `s6` / `s7`. Its functest gained a five-record pick on
both sides (12 checks; the old and the new C pass, three hand mutants fail).

**Not reached in this round.** `func_8002466C` (no own functest: its only coverage is `func_80023EA8`'s, which runs the production function on
both sides, so it needs an asm-modelled test first) and `func_8001BB4C` (3,236 B, no functest; its matching history is in `docs/hard.md`).
Item 2 (the next FUNCTIONALs by score) was not started.

## m7-lane6big14 r1 (2026-10-25): functests first for the last two big ones, then the inline-GTE closers

Base: the merge 2c5e10c8e. Figures are `tools/diff.py --nonmatching` after a fresh `ninja` (an out-of-date `main.elf` makes the tool compare
by symbol name, which counts `Cd_chunk_work+4` against `D_800C5608` as different).

**func_8002466C.** Its own functest first (`src/pc/functest/func_8002466C.c`: a transcription of the asm as a model, four literal rows, 3,000
random scenes comparing memory, all 64 GTE registers and the return value; three hand mutants of the C fail it). Then 227 differing lines,
score 14,544 to **18 lines, score 265**: the scratchpad block through one base pointer (`SplitWork`), the corner and texture bytes by
absolute address, the first RTPT's three screen words by one three-operand store (`gte_swc2_sxy3`, new in `include/gte.h`, with its
`tests/test_gte_identity.py` row), whole-word tags (`catPrimLen`, new in `include/psyq/libgpu.h`), int counters, the write pointer read
into a temporary. Left: u1 / v1 in each other's registers, the triangle list pointer stepped at the end, the triangle pointer loaded
straight. Not MATCHING whatever the order: the stack vectors' pad halves are read by LWC2 and never stored (an unset-local read). A farm
permuter run (30 min, 8 cores, 96,002 iterations) found 19,195 against its base 20,390 under the PERMUTER define, all from GTE reorders that
change the meaning; nothing taken.

**func_8001BB4C.** Its own functest first (`src/pc/functest/func_8001BB4C.c`: an asm model on `ps1ram` offsets, the CD and sound calls
logged with their state, the whole 2 MB compared, four literal rows and 4,000 random scenes from every state, 4,043 checks; five hand
mutants fail it: the type-10 shift, the dropped `SsVabTransCompleted`, the sector index not reset, the case-9 copy target, the block count).
Then 470 lines, score 21,803 to **252 lines, score 3,640, 3,232 B against 3,236**, by putting the statement order of the 88-line byte-offset
form (`docs/hard.md`) on the typed names (details in the function's comment). Left: the record pointer and x in each other's registers
(the cascade `docs/hard.md` describes), type 1's shared `li 0x20`, the sequence table's index reloads.

**Item 2: func_8002D50C, func_80034EB8.** Neither is reachable without a device, so neither was touched. `func_8002D50C` (75 lines): the
original leaves halves of `v` unset that LWC2 reads (an unset-local read). `func_80034EB8` (167 lines): the original's frame has 0x20
bytes below the screen point that nothing reads or writes, which C gets only from a local kept to shape the frame.

**Item 3: the next main FUNCTIONALs with GTE code, by score.** Measured all 28; the near ones:

| Function | Before | After | Note |
|---|---|---|---|
| `func_80035508` | MATCH | | ruled FUNCTIONAL (its pad word, 2026-10-25) |
| `Map_window_draw` | 17 lines, 355 | | handwritten in the original (t4..t6, loop bounds); no C form |
| `Map_cell_cull` | 15 lines, 760 | **11 lines, 545** | the depth clamped before it is scaled, the reach in the depth's variable; left: cc1 shares the bitmap address's high half and hoists it into an earlier delay slot |
| `func_8002196C` | 73 lines, 5,953 | **23 lines, 815** | `gte_ctc2_tv` for both translations, the fog pointer in the load delay; not MATCHING (the vector's pad is read, never written); a 16-bit tile parameter gives the original's t0 but turns the caller's `andi` into `sll/sra` |
| `func_800221E0` | 69 lines, 5,023 | **11 lines, 255** | its queue drainer: the queue through a pointer (cc1 then strength-reduces it to the original's walker), `gte_swc2_mac`, `gte_ctc2_tv`, the fog pointer; not MATCHING (the same pad); also left: `D_80139F04`'s index added as `addu $at, idx, $at`, the expansion of a numeric address (`lw r, -0x7FEC60FC(idx)`), not of a symbol: the table may have been read by its address, which needs the negative-offset expansion of m7-lane6big13 |
| `func_800267AC` | 95 lines, 5,751 | **22 lines, 823** | the scratchpad through one pointer at 0x100, `gte_ldv0` + `gte_swc2_mac` (one address use each, so cc1 does not hoist the address into a saved register), the depth scaled in place in its stack word (the call reads it back), the packed word through a pointer into the record, the mode's callbacks through a pointer; same size; left: two saved registers swapped, the packed word's register |
| `func_80020BB4` | 128 lines, 2,361 | | not MATCHING: the vector's vy is never written and is read |
| `Scene_view_draw` | 61 lines, 3,004 | | handwritten in the original |
| `func_8002A6E8` | 137 lines, 3,561 | | the original sets 0x07000000 / 0x09000000 and 0xFFFFFF in t8 / t9 before the loops (above the first count test): a constant parked in a local |
| `func_8002786C` | 212 lines, 19,767 (832 B) | **37 lines, 471** (884 B) | the original is C over Psy-Q-style inline sequences: `gte_ctc2_rt` for the parent matrix, the product one column at a time by `gte_mtc2_ircol` / `gte_ld_wait` / `gte_mvmva` / `gte_mfc2_ircol`, `gte_ctc2_rt` + `gte_ctc2_tr` for the result; the scratchpad matrices and the buffer word named by address at each use (as pointers in locals cc1 parks them in saved registers), the row tables as `[3][5]` arrays, the row bytes signed, the else-if testing `== 0` first, `j = 0` in the `for`. Left: only the frame, 0x10 bytes larger in the original with 16 bytes below `v` that nothing touches; an unused `s32 pad[4]` before `v` makes it byte-identical (measured, not kept: a frame-shaping local) |

## m7-lane6big15 r1 (2026-10-25): the near ones from lane6big14, then main's FUNCTIONALs by score

Base: the merge 44a3f16a5. Figures are `tools/diff.py --nonmatching` after a fresh `ninja` (the same function measured with an out-of-date
`main.elf` gives other counts: `func_800221E0` 4 lines, `func_8001AEF0` 26, `func_8003AD14` 58).

**Addendum 1 (lane6big14 review P2).** `func_8002466C`'s zero stores of `sv[3]`, `sv[7]`, `sv[11]` are back (the asm never stores those halves,
so the form without them read uninitialised stack on the PC): 21 lines, score 565, 1,352 B against 1,344 (18 lines, 265 without them). The
other lane6big14 functions store their vector pads (`func_8002196C`, `func_800221E0`) or copy whole words (`func_800267AC`).

| Function | Before | After | Note |
|---|---|---|---|
| `Map_cell_cull` (was `func_80021834`) | 11 lines, 545 | **MATCH** | the bitmap bit set in each arm of the depth test, one statement per bitmap (`if (depth >= limit) far[...] \|= bit; else near[...] \|= bit;`): cc1 builds each bitmap's address in its own arm, cross-jumping merges the tails, reorg puts the shared `lui` in the branch's delay slot, as in the original. A ternary or an if/else that only picks the pointer gives 11 lines (cc1's jump pass turns it into a default plus a conditional override and hoists the `lui`) |
| `func_8002466C` | 18 lines, 265 | 21 lines, 565 | the pad stores restored (Addendum 1); not MATCHING (an unset-local read in the asm's form) |
| `func_800221E0` | 11 lines, 255 | | unchanged: the pad store (an unset-local read in the asm's form) and `D_80139F04`'s index added as `addu $at, idx, $at`, the expansion of a negative numeric offset, which needs the older-aspsx patch the user declined (m7-lane6big13) |
| `func_8002196C` | 23 lines, 815 | 23 lines, 810 | not reachable: the vector's pad (an unset-local read in the asm's form), `D_80139F04`'s negative numeric offset as in `func_800221E0`, and the queue count `D_8009886C` read and written by absolute `lui`/`lw` at each use where cc1 keeps the `[]` extern's address (the `-G32` extern gap) |
| `func_800267AC` | 22 lines, 823 | | the 24-bit mask and the group end in each other's saved registers (s6 / s5), the packed word in a0 for v1. Tried: the callback table indexed inline (48 lines), the group end declared at the top (no change), a `while` group loop (25), the packed word read twice (no change), three orders of the set-up locals (22 or 27). Farm permuter (40 min, 8 cores, 313,172 iterations): best 2,910 against its base 3,580, by storing the group end in `bits` (changes the meaning); nothing taken |
| `func_8001BB4C` | 252 lines, 3,640 | | no GTE code, so item 2's condition does not hold; `rec` and `x` declared in each other's place gives 227 lines but score 3,765 (not kept): the a2 / a3 swap of the record pointer and x stays |
| `func_8001AEF0` | 49 lines, 390 | | the voice loop: the asm walks the slot table with one pointer for the access number (Sound_player_slots) and one at the sequence byte (D_80098AFC, the mode at -2). Tried: the slots indexed `sl[i].acc / .mode / .seq` (one pointer, 36 lines by name), the sequence through D_80098AFC (26 by name, score 650), the access number by `Sound_player_slots[i * 4]` with the walker for mode and sequence (two pointers as in the asm, but the walker derived from the access pointer's register: 29 by name), all three by their own symbols (46). None kept |
| `func_8003AD14` | 47 lines, 262 | | the asm's record walk keeps its outer counter in the register of the table loop's k and its inner one in j's; here the outer one is the table loop's i. Every pairing of i / j / k (and new variables) for the walk's two counters, each with all six declaration orders, measured: (i, j) 47 is the best (k / j 59, fresh variables 71 to 86); the declaration order changes nothing. Farm permuter (40 min, 8 cores, 221,221 iterations): best 195 against its base 2,005, from an `if (j \|\| k)` around the second `func_8003B2D4` test with two identical arms (a device); nothing taken |
| `Chase_step_toward_object`, `func_800364B0` | 13 / 14 lines | | skipped: the `Chase_object_probe_vector` / `Chase_player_probe_vector` address rebuilt at each call is the `-G32` extern gap (`func_8005ACA8` above). Corrected by m7-lane6gap1: not a `-G32` gap but the unsized `[]`; with `s32 [3]` both match |
