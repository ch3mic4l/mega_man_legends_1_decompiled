# m7-handround1 r1: one hand round on three close census rows

Task m7-handround1 r1 (lane swfix, 2026-12-17, BASE `e710ce0829`; TAILPLAN-Q1, user 2026-12-16 22:01: ONE time-boxed
attempt per function, cc1's first differing decision recorded from its own dumps). Rows of `docs/hard/tail-census.md`:
F241 `Stg_spawn_pass_nodes` (st1d), F062 `StgFx_step_effect` (main), F134 `Stg_scene_phase_step` (st02). No asm, no bytes.

## Result

**No match on any of the three; all stay FUNCTIONAL with their bodies and functests unchanged** (no code commit in this
task: every trial was a preprocessor-selected form in a scratch revision, never merged). No own permuter run: none of
the forms came within the 4 lines the brief sets for a polish run, and perm-hard round 2 still ran `StgFx_step_effect`
and `Stg_scene_phase_step` when this round was read (02:3x).

| Row | Function | Body at BASE | Best trial of this round | First differing decision |
|---|---|---|---|---|
| F241 | `Stg_spawn_pass_nodes` | 5 real lines (30 by name with symbol-name lines), 1252 / 1248 B | none better (31 to 103 lines) | reorg (dbr): the group-1 `i = 1` cannot fill the head compare's slot |
| F062 | `StgFx_step_effect` | 7 lines, 592 / 592 B, score 235 | no new form built | expand: `memory_address()` puts the `D_800B5338` address in a register |
| F134 | `Stg_scene_phase_step` | 10 lines, 360 / 360 B, score 650 | ties at 10 / 650 (two forms) | sched: the accum load is placed after the first display store |

Figures are `tools/diff.py FUNC --nonmatching --by-name` in MJS (differing lines, built / expected bytes, score).

## Jobs (MJS)

| Job | Scratch revision | What |
|---|---|---|
| `261217-014608-759abb` | `b56f0810ae` | round 1: st1d grid, main base, st02 forms 0 to 8, and the cc1 `-da` dumps (project compiler and flags): st1d jump2 + dbr, main jump / cse / combine / lreg / greg, st02 sched. Its overlay diff counts were lost (the driver kept diff.py's "out of date" note line instead of the count line) |
| `261217-021444-714619` | `9bc574a9bf` | round 1b: the same forms with the driver fixed (counts and listings) |
| `261217-023456-6a56db` | `67190c7ec7` | round 2 (last): st02 forms 5 and 9 to 16 |

All three ran on the plain route: `--code-portable` has no code-only snapshot for a scratch revision.

## F241 `Stg_spawn_pass_nodes` (st1d)

Earlier: `hard-m7-hardhand4.md` (group-one initialization misses the head compare slot), `hard-m7-spawnpass1.md` (column
change regresses). Not repeated.

**First differing decision (jump2 and dbr dumps).** In the target the group-1 `i = 1` sits in the delay slot of the
group's head compare. In our build the set (insn 468) stays in the block after the compare and the slot is filled from
elsewhere. Reorg cannot take the set from the branch target: the register (s3) is live on the fall-through path,
because `mark_target_live_regs` scans linearly from group 0's else arm, where s3 is still read by the group-0 loop
test, so no REG_DEAD note can make the steal legal. The hardhand4 finding (the slot is missed even without the REG_DEAD
issue) is the same fact seen from the other side.

**Theory tested.** If the steal is impossible, the original must have had `i = 1` *before* the head compare in the
same block (a simple fill from above), which also suggests a row pointer walked from a constant start. Selector bits per
group g: 1 = `if (doneG == 0) { i = g; if (head == key || key == key) {`; 2 = an explicit `row = &list[g]` walked in
the `for` head (`i += 2, row += 2`); 4 = the row set before `match`; 8 = the order `row += 2, i += 2`.

| Form (group 0, group 1) | Lines | Bytes | Score |
|---|---|---|---|
| (0, 0) BASE body | 30 | 1252 | 300 |
| (0, 1) | 31 | 1252 | 640 |
| (1, 0) | 35 | 1256 | 810 |
| (1, 1) | 36 | 1256 | 1150 |
| (0, 11) | 82 | 1260 | 1488 |
| (0, 3) / (0, 15) | 83 | 1260 | 1503 / 1493 |
| (0, 7) | 84 | 1260 | 1508 |
| (0, 2) | 87 | 1264 | 1533 |
| (3, 0) | 92 | 1264 | 1698 |
| (3, 3), (2, 3), (3, 11), (11, 11) | 101 | 1268 | 1793 to 1798 |
| (2, 2), (1, 3), (7, 7) | 103 | 1264 to 1272 | 1958 to 2108 |

**Refuted.** `i = 1` before the compare keeps the size at +4 B and moves the set without filling the slot (the compare's
operands load between them, so the set is no longer adjacent to the branch); every row-pointer form is far worse (a new
induction register changes the whole allocation). The lever that is left is not a spelling of this block: the slot must be
free *and* s3 dead on the fall-through, which needs a different shape of group 0's exit. Not tried here (one attempt).

## F062 `StgFx_step_effect` (main)

Earlier: `hard-m7-stgfxshape1.md` (best form, halving forms ra to rm, two permuter runs), `hard-m7-opusswarm2.md`
(second alias refused). Not repeated.

**First differing decision, address (jump, cse, lreg dumps).** At expand, the first `D_800B5338` update gets two
address pseudos (150 for the store, 151 for the load), each `(set (reg) (symbol_ref D_800B5338))`: `memory_address()`
forces a constant address into a register for an array element or field reference. cse merges 151 into 150; with two
uses (load and store) the pseudo stays a register (lreg marks it REG_EQUIV, greg gives it a hard register), so the
update is done through a register. The target does this one update by symbol, load and store each with their own
address. cc1 only emits that when the reference is a scalar VAR_DECL, whose DECL_RTL is used without `memory_address()`.
The later updates of the same word in the function do go through a register in the target too, so the original had two
spellings of the word, one of them a scalar.

**Consequence.** A scalar spelling of a word this file already declares as a record is a second declaration of the same
address: an absolute extern (not allowed by the brief) or the second alias opusswarm2 refused. No form was built.
This is a **PS1-exact question**, not applied here ([P21] only on its ruled rows).

**First differing decision, halving (combine, lreg, greg dumps).** The signed halving of the 16-bit distance is, in
our build, load to v0, shift left 16 in v0, arithmetic shift right 16 into v1 (the variable), logical shift right 31
in v0, sum into v0, halve in v0, then the square. greg's insn 176 puts the sum in the shift temporary's register (v0);
the target keeps the sum in the variable's register (v1). Both pseudos die in that insn, so the choice is local-alloc's
tie between two equally good hard registers: a one-register difference of the kind the 2 permuter runs of stgfxshape1
and perm-hard round 2 search. No hand form beyond stgfxshape1's ra to rm was found to bias it.

## F134 `Stg_scene_phase_step` (st02)

Earlier: `hard-m7-hardhand6.md` (two large screens of update forms; the 17-line subtraction form; uninitialized pointer
seed fails [P5]). Not repeated: this round only tried to move the accum load.

**First differing decision (sched dump of the update block).** At the body's 10 lines every register is right; the
only difference is the order inside the update block. The target loads the phase accumulator between the first display
word's load and its add, and adds the phase step before the first display store. In our build the accum load (insn
117) has no dependence on the display store (different symbols), so the scheduler's backward pass is free to place it,
and by priority it lands after the second display word's load, with the phase add after that word's add. Nothing in
the dependence lists ties the load to the earlier position.

**Forms.** `display_y` is the pointer to the first display word, `accum` the phase accumulator, `step` the negative
display step, `d` and `a` extra temporaries.

| P | Form of the update block | Lines | Bytes | Score |
|---|---|---|---|---|
| 0 | BASE: both display updates, then `phase = accum + 0x15555` | 10 | 360 | 650 |
| 1, 2 | `phase = accum + 0x15555` before the display updates (after / before the pointer set) | 24 | 352 | 1175 |
| 4 | `d = *display_y; phase = accum + 0x15555; *display_y = d + step` | 24 | 352 | 1175 |
| 5 | `d = *display_y + step; phase = ...; *display_y = d` | 24 | 360 | 730 |
| 6, 8 | `d` read, `phase = accum`, `d += step`, `phase += 0x15555` / store first | 19 | 360 | 935 |
| 7 | `d` read, `phase = accum`, store, `phase += 0x15555`, second update | 30 | 360 | 985 |
| 9, 11 | `phase = accum` first (after / before the pointer set), `phase += 0x15555` last | 23 | 360 | 945 |
| 10 | `phase = accum`, first update, `phase += 0x15555`, second update | 30 | 360 | 985 |
| 12, 14 | `a = accum` first (after / before the pointer set), `phase = a + 0x15555` last | 10 | 360 | 650 |
| 13 | `a = accum`, first update, `phase = a + 0x15555`, second update | 24 | 360 | 730 |
| 15 | comma form: the accum read inside the first update's expression | 23 | 360 | 945 |
| 16 | diagnostic only (second display word through `display_y[14]`, a C7 form, never a candidate) | 30 | 360 | 990 |

**What the forms show.** With the phase sum first (1, 2, 4), cse sees `0x15555` before `-0x15555` and turns the display
adds into subtractions with one constant (352 B). A plain copy of the accum to a temporary (12, 14) is removed before
sched and gives the BASE output exactly: source order alone does not move the load. Splitting the add (6 to 11, 15) moves
the load but changes how the two constants and the phase register are set up (19 to 30 lines). No form of this round
moves the load while keeping the constants; a carry-temp FAKEMATCH would have been the class had one matched.

## Carried

- F062: the PS1-exact question above (a scalar spelling of the first `D_800B5338` update).
- F241: the group-0 exit shape (s3 dead on the fall-through of the group-1 head) is the open lever.
- F134: no lever left by hand beyond what perm-hard round 2 searches.
