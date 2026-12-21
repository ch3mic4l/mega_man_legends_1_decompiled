# Fable pass 6 (m7-fablepass6): the FUNCTIONAL rows 101-128 lines off

BASE `97b09f9303` (the Step 0 merge of master). Coder: Claude Fable 5.2, 2026-12-02, 06:18 to about 09:00 (rows about 135 min; minutes per row from the commit and trial-file times). "Lines off" is the
`tools/diff.py --nonmatching` count of the body linked in its unit ("by name" during trials); the "before" figures are the census's.
Five functions promoted (two MATCHING: F110, F145; three FAKEMATCH with their functests kept: F093, and the family F184 + F190), seven
stopped (five of them the one family `Stg_watch_update`; one more, F033, matched only in a trial form the rules refuse:
question FP6-Q1 and [M27], fix round below), none skipped, none left unreached. No live claim of another task covered a row. No permuter was run (note below).
Partial gains are not committed: the FUNCTIONAL bodies of the stopped rows are unchanged. F033's held the trial form behind
`#ifdef NON_MATCHING` from `3164f2d52d` until the fix round put back its text of `97b09f9303` (`2633f2c0b6`; the asm is what the
PS1 build links throughout).

| Row | Function | Lines off before -> best | Minutes | What was tried | Result, and why it stops |
|---|---|---|---|---|---|
| F199, F231, F240, F129, F172 | `st13/objects_and_actors`, `st1a/quad_actors_shutters`, `st1d/key_door`, `st00/text_80111718`, `st09/tile_triggers_and_shootables`: `Stg_watch_update` | 101 -> 46 (experiment only, st13) | 25 | About 75 forms on the st13 copy: the four class arms as one loop and as four written-out arms, the pressed-edge test as one expression, as named steps in each order, with and without a byte local for the code, the looked-up object as a block local, a function local, a `u8 *` and a `u32` held until after the test, the code pointer and the record pointer in both declaration orders. First scheduling pass dump (`cc1 -dS`). | **Stopped.** Best 46 lines by name (30 of them real: the rest are the two callee-saved registers of the record pointer and the mask constant, swapped). In each of the four arms the target copies the lookup's result out of the return register at once and reads the code byte again before the two pad words; ours loads the pad words first and copies the result four instructions later. The copy is one pseudo set from the return register in both; no statement order, type or extra local moved it. The best trial also uses a comma-expression macro and a `goto`, which formlint would refuse, so a match in that form would not promote. The swapped register pair follows from the same block (one more reference to the mask). Next: a permuter run on one arm cut out as its own function. |
| F093 | `main/game_800485E4:Hud_step` | 104 -> 0 | 12 | The statements in the record's field order; the off-screen x as one local read by both arms. | **FAKEMATCH(parked-const)** (`f2356a1176`, marker `9cc8b96026`). Linked MATCH. The local that holds the off-screen x is a constant read in two statements (devicelint D4), hence the class; written in place it folds and the function no longer matches (figure in the marker). Functest kept. |
| F110 | `main/game_8002D004:Pool_reset_actor_pools` | 107 -> 0 | 8 | The kind byte set ahead of each record clear; a byte offset counted beside the slot index; the pools' pending words as unsized arrays. | **MATCHING** (`8841b87c5a`). Linked MATCH. The pending words declared `[]` in this file need one `config/xdecl_exceptions.yaml` entry (`8f31e73cf9`): as scalars cc1 reaches them through `$gp` and the body is 648 B; as unsized arrays they keep the absolute addressing (`lui`/`sw`) of the target, 680 B (the figures of `config/xdecl_exceptions.yaml`). |
| F033 | `main/game_800203A8:Scene_draw_step` | 107 -> 0 (kept FUNCTIONAL) | 10 | The third timing read through the timer word's fixed address (`DRAW_TIMER_LAST`, new in `include/memmap.h`), an offset counter over the slots, `PS1_RESIDUE` on the pad halfword. | **Stopped on the rules, not on codegen (question FP6-Q1, and [M27]).** The trial body is byte-identical: it was committed as FAKEMATCH(ps1-split) (`972beb0034`, the PS1 build's own C in that commit, `make check` green) and taken back to FUNCTIONAL nine minutes later in this task (`3164f2d52d`, wording `9a23a79d34`) when `tools/fakematch.py --check` refused it: a ps1-split body may not use the file's scratchpad word macro `SP_U32` nor view the slot as an `SVECTOR` through a cast. A third refusal stands apart from the class (review P2 #2): the trial reaches the timer word `Draw_timer_last`, a game variable, through a `memmap.h` constant, which [M27] refuses, so admitting the two split accesses would still not allow this form. **Fix round:** the FUNCTIONAL body is back to its text of `97b09f9303` and `DRAW_TIMER_LAST` is gone from `include/memmap.h` (`2633f2c0b6`); the trial body can be read at `9a23a79d34` (`git show 9a23a79d34:src/main/game_800203A8.c`). What a promotion still needs: the third timing in a form that names the extern (the target forms the word's address as a `lui`/`ori` constant held in a register there, and uses the symbol for the first two timings), then the two split accesses of FP6-Q1. **m7-fp6split1 (2026-12-02), ruling FP6-Q1 = (a):** the two split accesses are registered (`PS1_GET_SCRATCH_WORD` / `PS1_SET_SCRATCH_WORD`, `PS1_GET_BYTES_SVECTOR`, `285eff5453`) and the FUNCTIONAL body uses them with the extern (`b3d4d2503a`): 107 -> 8 differing lines linked, all the third timing. **Still FUNCTIONAL:** no form that names the extern gives the numeric `lui`/`ori` (section "m7-fp6split1" below, question FP6S-Q1). **m7-fp6sa1 (2026-12-05), ruling FP6S-Q1 = (a):** FAKEMATCH(ps1-split) (`a334adaa9a`): the third timing's store and read through `PS1_DRAW_TIMER_LAST()`, no pointer local; linked MATCH, `make check` byte-identical (`docs/hard/hard-m7-fp6sa1.md`). |
| F225 | `st1a/foe_combat:Stg_draw_radial_bands` | 108 -> 50 (experiment only) | 30 | About 90 hand forms, then sweeps: 120 + 300 orders of the nine packet stores, the tail written in both shade arms ([M15]: 756 B), a second halfword copy of the delta at four positions, 529 of the 729 choices of which copy (`s16` delta, `s32` wide, `s16` size) each of six use sites reads. Global-allocation dump. | **Stopped.** Best 50 lines by name (43 real), 672 B against 680. The target keeps a halfword copy of the band delta in a callee-saved register across the loop and spills the sub-index; ours spills the copy and keeps the sub-index. The allocator ranks the copy by references over live length: with four references over about 80 instructions it sits below the slot pointer and the band counter, and the target's order needs it between the blue and green bytes. No form gave it a fifth reference without adding an instruction. Next: permuter with the best trial as its base. |
| F145 | `st05/leashed_route_actors:Stg_update_paired_actor` | 114 -> 0 | 21 | The pair table as a two-column byte array with one counter; the second loop's tests with `continue`; the top bit set through the signed byte; the partner's state store written in each shade arm ([M15]). | **MATCHING** (`ca9f35cb7e`; lint fixes `c8dfc759d5`, `65fe1d1fd2`). Linked MATCH. One shared copy of the partner's store after the `if` gives 1,392 B against 1,388: with the store in each arm the loop is long enough that cc1 stops reducing the index, and cross-jumping merges the two copies afterwards. The actor's own state pair is cleared through `STG_SET_BYTE_PAIR`; the four table records keep the translated halfword store (the macro refuses a base with a side effect, devicelint D16). |
| F184, F190 | `st0b/effects_and_shots`, `st0d/near_actors_and_awards`: `Stg_draw_slot_pair_spiral` | 122, 128 -> 0 | 18 | The helper calls replaced by a direct fill of the two packets; the point copied as two words; the record as a typed view through the `void *` parameter; the five colour and texture constants as locals; nine store orders. | **FAKEMATCH(ps1-split, parked-const, narrow-latch)** (`aafd6f95c9`, marker and lint fixes `6329ef4976`, `cc863c52f6`; promoted anew in one commit, `99d270e17e`, after one commit behind the guard, `09ce36037d`: the range check refuses a body edited after its promotion commit), both copies. Linked MATCH in both. The store order that matches is words 1, 3, 5, 7, 9, 2, 4, 6, 8. The step byte is copied to a local declared after the first angle: declaration order sets the spill slots, and the by-name diff showed the swap only as stack-offset lines. With the constants `const` or written in place the body is 560 B against 620. The third class was named in the fix round (review P2 #1; marker commit `46568ab96f`, comment only): `radius2 = radius` is a second signed halfword copy of the radius for the second point; the target moves it from one saved register to another and never loads or stores it at halfword width, and its source is 15 times the signed byte step, so -1920..1905 fits (P-Q1, user 2026-11-29). Evidence for the range: the retained functests of both copies run steps -128 and 127 among their fixed cases (both signs, with 0, 1 and -1) and are unchanged. Functests kept (their header comments name the tier since m7-fablepass7, `d824170b0e`; they list the two earlier classes and the fix round's brief leaves the functests unedited: carried). |

## Questions for the user

- **FP6-Q1** (F033 `Scene_draw_step`): the trial body (`9a23a79d34`; the FUNCTIONAL body is back to its earlier text since the fix
  round) is byte-identical and differs from a ps1-split body in two
  things the class refuses: the file's own `SP_U32` scratchpad macro and the slot viewed as an `SVECTOR`. Options: (a) register a
  scratchpad word macro and a typed slot view as split macros (a tooling task), then promote; (b) admit this body as
  FAKEMATCH(ps1-split) as it is; (c) leave it FUNCTIONAL. Recommendation: (a): the same two things will come up in the other
  scene-draw rows. **[M27] (review P2 #2):** none of the three options is enough for this row by itself. The trial also reads the timer
  word `Draw_timer_last` through a `memmap.h` constant, and [M27] refuses a game variable reached that way; (b) as written would admit
  that form too, so it is withdrawn for this row. A promotion needs a form of the third timing that names the extern, or a ruling
  on the constant, besides (a).
  **Ruled (a)** (user 2026-12-02 11:4x); done in m7-fp6split1 (below). The [M27] point stays open as FP6S-Q1.

## Fix round (m7-fablepass6fix1, 2026-12-02)

The review of this task (`.team/m7-fablepass6-r1-review.md`, CHANGES REQUESTED) had four findings.

1. **P2, the spiral pair's markers:** both markers now name `narrow-latch` beside `ps1-split, parked-const` (`46568ab96f`, comment
   only; row F184/F190 above).
2. **P2, F033:** the FUNCTIONAL body is back to its text of `97b09f9303` and the `memmap.h` entry is removed (`2633f2c0b6`; row
   F033 and FP6-Q1 above carry the [M27] point).
3. **P2 lint, the two history findings** (`Stg_draw_slot_pair_spiral`, st0b and st0d: "FAKEMATCH marker and body edited together
   after promotion in 6329ef497619"): **still open.** The ruled form, two exact entries in `config/lint_accepted.yaml`, cannot take
   effect: `tools/fakematch.py` prints this kind of finding (`marker_body_history`) without reading the accepted list or the
   baseline, and the list's history entries match only when the finding's cited commits lie on the function's causal walk
   (`tools/lint_accepted.py`, `Accepted.history`), which since the new promotion `99d270e17e` no longer holds `6329ef4976`. An entry
   written anyway would accept nothing, so none was added. The tool belongs to another lane's open task (lane7 m7-fmperf2fix1), so it
   was not changed here. The finding appears in any range check whose base lies below `6329ef4976`.
4. **P3, the pool row's addressing sentence:** corrected in row F110 (scalars through `$gp`, 648 B; unsized arrays absolute, 680 B).

## Notes for later passes

- **cc1 2.7.2 schedules at -O2.** Within a basic block, and again after reload, register-only instructions and independent stores
  move; callee-saved loads move across calls. The target's instruction order is therefore not the statement order, and a
  FUNCTIONAL body written to follow the asm line by line can be far off for that reason alone (F184/F190, F145).
- **Store-order sweeps are cheap.** One trial (splice, compile, by-name diff) takes under a second; all orders of a packet's stores
  can be tried before any device. F184/F190 matched on an order no reading of the asm suggests.
- **The by-name diff's `s` lines are real.** They mark stack-offset differences; a count that filters only `r`, `|`, `<`, `>` reports
  zero while two spill slots are swapped. Confirm every match with the linked `tools/diff.py FUNC --unit U`.
- **Spill slots follow declaration order** (pseudo numbers). A byte parameter copied to a local takes its slot where the local is
  declared, not where the parameter is.
- **A typed view through a `void *` parameter costs nothing**; a second pointer local set from a typed parameter costs a pseudo and
  changes the allocation.
- **[M15] as a size lever.** Writing the same statement at the end of both arms of an `if` lengthens the loop for the loop pass's
  threshold (index reduction, constant hoisting); cross-jumping removes the copy afterwards, so the size is the target's.
- **F225's allocation** is the whole gap: see its row. A register-pressure device (one more reference to the delta copy that emits
  no instruction) is what a permuter should look for.
- **Rule conflict:** [P17] sends permuter runs through MJS and `docs/mjs.md` names `tools/permute_farm.py` as the MJS client for
  them, but this task's dispatch prompt bars `tools/permute_farm.py` by name. No permuter was run in this task; F225 and the
  `Stg_watch_update` family want one once the prompt and the doc agree.

## m7-fp6split1 (2026-12-02): FP6-Q1 (a) carried out; F033 stays FUNCTIONAL on [M27]

**The macros** (`include/ps1ops.h`, registered in its `ps1-split macros:` list; `285eff5453`):

| Macro | PS1 arm | PC arm |
|---|---|---|
| `PS1_GET_SCRATCH_WORD(off)` | one `lw` through `MEMMAP_PTR(SCRATCHPAD(off))` | the word's four bytes, little-endian; `off` a word-aligned constant |
| `PS1_SET_SCRATCH_WORD(off, word)` | one `sw` at the same address | the four bytes written in the same order; `word` evaluated once |
| `PS1_GET_BYTES_SVECTOR(p)` | `*(SVECTOR *)(p)`: the 8-byte copy by `lwl`/`lwr` | `vx`, `vy`, `vz`, `pad` each from its two bytes (`ps1_get_bytes_svector_`, `include/psyq/libgte.h`) |

`tools/fakematch.py` needed no change: its registry takes all three (own two arms, arms that differ, no registered macro called),
and a ps1-split body that uses them passes `--check` where the hand-cast text of the same body gets three findings (control run
in this task: the `*(SVECTOR *)&` copy twice, the `*(u32 *)MEMMAP_PTR` store once).

**F033 `Scene_draw_step`, three linked forms** (the body outside the guard, `ninja`, `tools/diff.py Scene_draw_step`):

| Form of the third timing | Result |
|---|---|
| the extern as written, `Draw_timer_last[0] = VSync(1); ... Draw_timer_last[0]` (the committed body, `b3d4d2503a`) | 8 differing lines (score 480) |
| a pointer local set from the extern before the second block copy, `last = Draw_timer_last;` | 8 differing lines (score 480), the same code |
| the pointer local set from the word's numeric address (never committed) | MATCH |

The 8 lines are one thing. The target keeps the timer word's address in `$s0` across the two calls as a numeric constant: `lui
$s0, 0x800D` before the scratchpad word update and `ori $s0, $s0, 0x9BE4` in the first block copy's delay slot. cc1 splits a
numeric constant into those two instructions and schedules them apart; a symbol's address is one `la`, which the assembler
expands in place to `lui` / `addiu` with the high half rounded up (0x800E). cc1 does put the extern's address in `$s0` by
itself, so both extern forms give the same 8 lines. This is the stop [M27] was ruled on (user 2026-11-04, `func_80027678`,
now `Actor_draw_all`: the same word `Draw_timer_last`), so the promotion is not done and nothing is promoted in this task.

The body behind the guard is now the measured one (the macros, the offset counter over the slots, `PS1_RESIDUE` on the pad, the
extern for all three timings). Its functest passes unchanged (1396 checks), and three hand mutants at the macro sites fail it
(the slot view at +0xAE: 172 checks; the 0x7C word 0x2000001: 84; the 0x1C4 word read: 172).

**Question FP6S-Q1** (for the user; no rule text changed here). The timer word is a game variable the original addresses by
number in at least three functions. Options: (a) one more registered split macro for this word only, proposed rule text:
"[M27] exception (FP6S-Q1): the draw timer's last reading `Draw_timer_last` may be reached through the registered ps1-split macro
`PS1_DRAW_TIMER_LAST()` alone: PS1 arm the word at its fixed address through a `memmap.h` constant, as the original addresses
it; PC arm the extern `Draw_timer_last[0]`. Any other game variable through a fixed address stays refused." That would promote
`Scene_draw_step` (852 B, byte-identical as measured) and reopens `Actor_draw_all` (500 B, 2 lines left, the same address:
`docs/hard/hard-m7-fablepass3.md` F043) and `Model_draw_jointed_pools` (432 B, was `func_80028DE0`:
`docs/hard/hard-m7-farmhits26.md`; its other lines not re-measured here); (b) the three stay FUNCTIONAL.
No recommendation is forced by the measurements: (a) is the only byte-identical form, and it is the form [M27] names.

**Ruled (a)** (user 2026-12-03 09:3x, "go with A"); done in m7-fp6sa1: the rule text is under [M27] in `docs/lane-rules-promotion.md`, the macro
`PS1_DRAW_TIMER_LAST()` in `include/ps1ops.h` (constant `DRAW_TIMER_LAST`, `include/memmap.h`), and all three functions are
FAKEMATCH(ps1-split), byte-identical. Outcome, figures and the one further function that holds the address by number
(`Nearobj_collide_pairs`): `docs/hard/hard-m7-fp6sa1.md`.

**Follow-up candidates** (not promoted here). With every scratchpad word of the body through the new macros, marked ps1-split
and checked with `tools/fakematch.py --check`:

| Row | Size | Word sites replaced | Still refused |
|---|---|---|---|
| `src/main/game_800203A8.c:Player_draw_prepare` | 932 B | 4 (linked MATCH kept) | 13 findings: three scratchpad halfword reads (`*(u16 *)MEMMAP_PTR`), the three vertex reads `*(u16 *)(pl + 0x3A8..0x3AC)` (a byte-offset view: a typed member is asked, C7 / P-Q2), and the PC side of `gte_mfc2_sz3q` (`include/gte.h`) |
| `src/main/game_8002D004.c:Effect_draw_queued_squares` | 740 B | 3 (not linked here: outside the guard the file gives the PS1 build no declaration of `Fog_depth_factors`) | 3 findings: one scratchpad halfword read, and `addPrimLen` twice (the cast inside `PSX_TAG_WORD`, `include/psyq/libgpu.h`) |

So the new macros admit neither row alone. Both need a halfword twin of the scratchpad read (`PS1_GET_SCRATCH_HALF`, the same
shape and ruling); `Effect_draw_queued_squares` also needs `addPrimLen` accepted in a split body, `Player_draw_prepare` a typed
draw vertex in the player record and `gte_mfc2_sz3q`'s PC arm without its cast.
