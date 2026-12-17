# m7-handround3 r1: one hand round on four close census rows

Task m7-handround3 r1 (lane swfix, 2026-12-17, BASE `81ab472175`; TAILPLAN-Q1, user 2026-12-16 22:01: ONE time-boxed
attempt per function, cc1's first differing decision recorded from its own dumps). Rows of `docs/hard/tail-census.md`:
F021 `Sound_mixer_step` (main), F117 `Nearobj_pick_screen_centre` (main), F060 `Stage_idx_apply_choices` (main),
F234 `Stg_place_owner_orbit_sprite` (st1a). No asm, no bytes.

## Result

**No legal match on any of the four; all stay FUNCTIONAL with their bodies and functests unchanged** (no code commit in
this task: every trial was a preprocessor-selected form in a scratch revision, never merged). No own permuter run: no
legal form came within the 4 lines the brief sets for a polish run, and perm-hard round 2 still ran `Sound_mixer_step`
(seeds 4 to 6), `Nearobj_pick_screen_centre` (seed 1 running, 2 to 6 pending) and `Stage_idx_apply_choices` (seeds 3 to
6 kept `running`) when its ledger was read at 05:1x; its finished seeds on these four rows hold no hit (best scores 110,
713 and 2478).

| Row | Function | Body at BASE | Best legal trial of this round | First differing decision |
|---|---|---|---|---|
| F021 | `Sound_mixer_step` | 26 lines, 1028 / 1024 B, score 270 | 23 lines, 1024 / 1024 B, score 160 (saved reverb word) | loop: one reduced address giv (the mode byte) where the target has two combined ones led by the sequence byte |
| F117 | `Nearobj_pick_screen_centre` | 40 lines, 1444 / 1444 B, score 390 | ties at 40 / 390 (three wrappers) | loop: the flag pointer and the offset are plain user variables, set in the first block ahead of the three hoisted invariants; in the target they are set after the hoists, as reduced givs of an eliminated counter |
| F060 | `Stage_idx_apply_choices` | 64 lines, 1088 / 1068 B, score 1072 | 56 lines, 1068 / 1068 B, score 320 | flow: the loop-depth weight of `k` (register priority in global alloc) |
| F234 | `Stg_place_owner_orbit_sprite` | 50 lines, 500 / 536 B, score 3918 | 16 lines, 536 / 536 B, score 655 (pair macro) | expand: the scene id read is a plain scalar MEM, not a MEM marked in-struct |

Figures are `tools/diff.py FUNC --nonmatching --by-name` in MJS against the expected object (differing lines, built /
expected bytes, score). A line that differs only in a symbol's name counts about 5 points, so "12 lines, score 60" is a
body whose only differences are names: no real difference. The census's `lines` column is the full-link count and stays
as it is.

Two exact forms were rebuilt as controls and are **not** legal, both known and already ruled:
F234 with the `SceneIdView` `u16` member (12 lines, score 60; [M34] refused, OF8-Q1 (c)), and F060 with the doubled
`do { } while (0)` around `k += 16` (32 lines, score 160; F060-Q1 (b)). Neither is applied.

## Jobs (MJS)

| Job | Scratch revision | What |
|---|---|---|
| `261217-033123-28ad75` | `808fcc3e22` | round 1: failed, exit 1 (an error in the scratch driver, mine; nothing measured) |
| `261217-034658-729340` | `0bd22f5f91` | round 1b: the four BASE bodies, orb forms 1 to 6, and the cc1 `-da` dumps (project compiler and flags) of snd 0, near 0, idx 0, orb 1 and orb 2 |
| `261217-041514-c1b7b0` | `f6b800c5ec` | round 2: snd forms 1 to 7, near forms 1 to 4, idx forms 1 to 6, orb forms 7 to 10 |
| `261217-044035-b7c531` | `15cf59c050` | round 3 (last): snd forms 8 to 14 and the dumps of snd 1, 8 and 12 |

All ran on the plain route: `--code-portable` has no code-only snapshot for a scratch revision.

## F021 `Sound_mixer_step` (main)

Earlier: `hard-m7-hardhand2.md` (saved word; the 11-line `number-swap-direct` form over an overlapping column symbol;
typed forms at +12 B; a hand-stepped pointer from +4 is out), `hard-m7-fnlmain7.md`, `-fnlmain8.md`, `-fnlmain10.md`,
permsweep4 (score 110). Not repeated except as controls.

**Target shape of the slot loop (from the listing).** Three callee-saved registers: the access cursor (the slot
record, stepped by 8), the counter `i`, and one pointer that leads with the **sequence** byte and reads the mode byte
two bytes before it. Set-up order: cursor, `i`, the `-1` constant, then that pointer; step order: pointer, `i`, cursor.
A pointer initialised after the user's variables and stepped just before the counter is loop.c's own reduced giv of
`i`, not a variable of the source.

**First differing decision (loop dump, forms 1, 8 and 12).** In our builds loop.c finds the mode read's address as a
giv of `i` (mult 8, add the symbol), combines its two uses and reduces it: one new pointer, led by the mode byte.
The sequence read never becomes a second giv:
- BASE and form 1 read it through the cursor (`sl->seq`), so there is nothing to reduce;
- with the sequence column indexed (`[i * 8]`, forms 8, 12, 13) cse shares the scaled index with the mode read, the
  column's address is hoisted as an invariant register ("biv discarded, never incremented") and the shared index is
  "not worth while" to reduce (0 against 50), so the read is base register plus index register: +8 to +20 B;
- the typed pair `Sound_player_slots[i].mode` / `.seq` (forms 2, 4, 5: hardhand2's result again) ends the same way.
The target needs both byte addresses recorded as address givs with the same multiplier, so that `combine_givs` derives
the mode one from the sequence one (constant difference 2). Global alloc then numbers the three loop registers
differently, which is the visible register rotation of the census row (REG).

| Form | Slot loop | Lines | Bytes | Score |
|---|---|---|---|---|
| 0 | BASE: mode column `[i * 8]`, `sl->seq` | 26 | 1028 | 270 |
| 1 | 0 + the requested reverb word saved in a local across the depth and volume calls | 23 | 1024 | 160 |
| 2, 5 | 1 + `Sound_player_slots[i].mode` / `.seq` | 19 | 1036 | 775 |
| 3 | 1 + a local `row = &Sound_player_slots[i]` | 38 | 1016 | 815 |
| 4 | 2 with the mode read once into a local | 19 | 1036 | 775 |
| 6 | 1 + indexed mode, `sl->seq` | 25 | 1028 | 635 |
| 7 | 1 + `sl->mode`, indexed sequence member | 26 | 1028 | 640 |
| 8, 13 | 1 + both bytes off the sequence column: `[i * 8 - 2]` and `[i * 8]` | 39 | 1044 | 919 |
| 9, 10 | 1 + `q = &sequence[i * 8]` (or `&slots[i].seq`) at the loop top, `q[-2]` and `q[0]` | 46 | 1016 | 1055 / 1065 |
| 11 | 1 + a separate byte offset counter stepped by 8 | 21 | 1036 | 780 |
| 12 | 1 + both column symbols indexed `[i * 8]` | 23 | 1032 | 540 |
| 14 | reference only: `q` hand-stepped from the sequence column | 31 | 1024 | 486 |

Form 14 is the pointer hardhand2 rules out (its last step forms an address past the 32-byte table): built only to see
the allocation. It gives the target's three loop registers and the exact size but still differs in the pointer's
set-up position (before `i`, as a user variable), in the mode read's register and in an 8-byte larger frame, so even
the refused pointer is not the original's source. Form 1 is hardhand2's "saved word only" class (13 lines, score 110 in
its count); the 3-line gain was not landed: it removes no census row and would cost a suite run and a review.

**Left.** A source that makes loop.c record the sequence read as its own address giv next to the mode's. None of
the 14 spellings here, the 340 comparisons of hardhand2 or the finished permuter seeds did.

## F117 `Nearobj_pick_screen_centre` (main)

Earlier: `hard-m7-nearobj1.md`, `hard-m7-nearobjshape1.md` (the four early s1 / s0 definitions ahead of s6 / s7 / s3;
the 0-real-difference form `16_for_u32_plarr`, a one-pass `for` over a `PL_WORK`-typed array symbol, needs the refused
`__asm__` alias extern or a retype of the shared `D_800B51B0`). Not repeated.

**First differing decision (loop dump of the BASE body; same finding as nearobjshape1).** The target sets the three
hoisted invariants before the flag pointer and the offset, which is the order loop.c gives to reduced givs of an
eliminated counter (inserted after the hoists), not to variables the source initialises. In our body both are user
variables set in the function's first block, so their set-up stays ahead of the hoists.

**Forms.** A one-pass `do { } while (0)` opened at four places and closed after the existing loop (1: before the flag
pointer's set; 2: before the mode test ahead of it; 3: before the offset's set; 4: around the existing loop only), to
put the sets inside a loop without the array symbol.

| Form | Lines | Bytes | Score |
|---|---|---|---|
| 0 BASE | 40 | 1444 | 390 |
| 1, 3, 4 | 40 | 1444 | 390 |
| 2 | 47 | 1444 | 735 |

**Refuted.** A one-pass wrapper leaves the sets where they are (three forms compile to the BASE body) or costs seven
lines. Only a real counter that loop.c can eliminate moves them, and that is the refused / shared-retype form.

## F060 `Stage_idx_apply_choices` (main)

Earlier: `hard-m7-f060fm1.md` (counter priorities; six trial zeros that need extra weighting and a halfword stride
device [P5]; the doubled `do { } while (0)` form, refused under F060-Q1 (b)). Not repeated except form 6 as a control.

**First differing decision (flow and greg dumps of the BASE body; same finding as f060fm1).** flow weights each
register's references by loop depth; `k`'s weight decides the order in which global alloc hands out the callee-saved
registers to the three counters. The target's order needs `k` one loop level deeper than any legal single loop gives.

| Form | What | Lines | Bytes | Score |
|---|---|---|---|---|
| 0 | BASE | 64 | 1088 | 1072 |
| 1 | pair read of the choice, group test first, `k` / `j` walk, record field addressed through the row | 56 | 1068 | 320 |
| 2, 5 | 1 with a one-pass wrapper around the whole `k` loop (5: and a single one around `k += 16`) | 62 | 1068 | 923 |
| 3 | 1 with the wrapper around the `j` loop | 60 | 1068 | 335 |
| 4 | 1 with a single wrapper around `k += 16` | 56 | 1068 | 320 |
| 6 | control: the doubled wrapper (refused) | 32 | 1068 | 160 |

**Refuted.** A single wrapper (form 4) is no loop level to flow: it compiles to form 1. Form 1 is the legal best at the
exact size (the class f060fm1 counts at 24 linked lines); it was not landed (no census row removed). The exact form stays the refused one: a
**PS1-exact question** if the user wants this row closed.

## F234 `Stg_place_owner_orbit_sprite` (st1a)

Earlier: `hard-m7-opusform8.md` (`SceneIdView` spans two scene bytes with one field used: [M34] refused, OF8-Q1 (c);
the pair macro on a `SceneRec *` at 25 linked lines). Not repeated except form 1 as a control.

**First differing decision (rtl dumps of forms 1 and 2).** The two bodies' first RTL differs in one flag: the `u16`
member read (form 1) is a MEM marked in-struct, the pair macro's `*(u16 *)&(lo)` (form 2) a plain scalar MEM. sched's
memory dependence treats the two differently against the three sprite field stores before it: with the scalar MEM the
id load stays above the stores (two lines early), and jump does not thread the first test's branch into the second
(the target's first test branches straight to the second compare with its constant in the delay slot; ours falls
through and reloads). Four real lines in all.

| Form | Scene id read | Lines | Bytes | Score |
|---|---|---|---|---|
| 0 | BASE | 50 | 500 | 3918 |
| 1 | control: `SceneIdView *`, `scene->id` (refused) | 12 | 536 | 60 |
| 4 | control: `u16 *scene`, `scene[4]` (a `u16` read of two byte fields: the same refused class) | 12 | 536 | 60 |
| 2, 7, 8, 9, 10 | pair macro over `scene->f08` / `f09`, over byte indexes, over `(&scene->f08)[0]` / `[1]`, over `scene[0].f08` | 16 | 536 | 655 |
| 6 | the member view as a cast at each use, no local | 16 | 536 | 275 |
| 3, 5 | pair macro / `u16` index straight off the symbol, no local | 18 | 536 | 675 |

**Refuted.** No legal spelling gives the in-struct MEM: the macro's PS1 arm is a scalar dereference whatever its
arguments are. Only a `u16` struct member or an indexed `u16` read of the two bytes does, which is OF8-Q1's class.
The 16-line pair-macro body at the exact size is the legal best (BASE is 36 B short); it was not landed (no census row
removed). The exact form is a **PS1-exact question** (form 1 would be the PS1 arm, the pair macro the PC arm).

## Not done

- No promotion, no FUNCTIONAL body change, no functest change.
- No own permuter run (see Result).
- The three better FUNCTIONAL bodies at the exact size (F021 form 1, F060 form 1, F234 form 2) are recorded here with
  their forms; landing them is a choice for the orchestrator (each needs its functest run and a review, and none closes
  a row).
