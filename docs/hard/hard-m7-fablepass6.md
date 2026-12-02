# Fable pass 6 (m7-fablepass6): the FUNCTIONAL rows 101-128 lines off

BASE `97b09f9303` (the Step 0 merge of master). Coder: Claude Fable 5.2, 2026-12-02, 06:18 to about 09:00 (rows about 135 min; minutes per row from the commit and trial-file times). "Lines off" is the
`tools/diff.py --nonmatching` count of the body linked in its unit ("by name" during trials); the "before" figures are the census's.
Five functions promoted (two MATCHING: F110, F145; three FAKEMATCH with their functests kept: F093, and the family F184 + F190), seven
stopped (five of them the one family `Stg_watch_update`; one more, F033, is byte-identical behind its guard but cannot carry its marker:
question FP6-Q1), none skipped, none left unreached. No live claim of another task covered a row. No permuter was run (note below).
Partial gains are not committed: the FUNCTIONAL bodies of the stopped rows are unchanged, except F033's, which now holds the
byte-identical form behind `#ifdef NON_MATCHING` (the asm is still what the PS1 build links).

| Row | Function | Lines off before -> best | Minutes | What was tried | Result, and why it stops |
|---|---|---|---|---|---|
| F199, F231, F240, F129, F172 | `st13/text_80104F90`, `st1a/text_80124060`, `st1d/text_801108AC`, `st00/text_80111718`, `st09/text_801178B4`: `Stg_watch_update` | 101 -> 46 (experiment only, st13) | 25 | About 75 forms on the st13 copy: the four class arms as one loop and as four written-out arms, the pressed-edge test as one expression, as named steps in each order, with and without a byte local for the code, the looked-up object as a block local, a function local, a `u8 *` and a `u32` held until after the test, the code pointer and the record pointer in both declaration orders. First scheduling pass dump (`cc1 -dS`). | **Stopped.** Best 46 lines by name (30 of them real: the rest are the two callee-saved registers of the record pointer and the mask constant, swapped). In each of the four arms the target copies the lookup's result out of the return register at once and reads the code byte again before the two pad words; ours loads the pad words first and copies the result four instructions later. The copy is one pseudo set from the return register in both; no statement order, type or extra local moved it. The best trial also uses a comma-expression macro and a `goto`, which formlint would refuse, so a match in that form would not promote. The swapped register pair follows from the same block (one more reference to the mask). Next: a permuter run on one arm cut out as its own function. |
| F093 | `main/game_800485E4:Hud_step` | 104 -> 0 | 12 | The statements in the record's field order; the off-screen x as one local read by both arms. | **FAKEMATCH(parked-const)** (`f2356a1176`, marker `9cc8b96026`). Linked MATCH. The local that holds the off-screen x is a constant read in two statements (devicelint D4), hence the class; written in place it folds and the function no longer matches (figure in the marker). Functest kept. |
| F110 | `main/game_8002D004:Pool_reset_actor_pools` | 107 -> 0 | 8 | The kind byte set ahead of each record clear; a byte offset counted beside the slot index; the pools' pending words as unsized arrays. | **MATCHING** (`8841b87c5a`). Linked MATCH. The pending words declared `[]` in this file need one `config/xdecl_exceptions.yaml` entry (`8f31e73cf9`): as scalars cc1 addresses them absolutely and the body is off. |
| F033 | `main/game_800203A8:Scene_draw_step` | 107 -> 0 (kept FUNCTIONAL) | 10 | The third timing read through the timer word's fixed address (`DRAW_TIMER_LAST`, new in `include/memmap.h`), an offset counter over the slots, `PS1_RESIDUE` on the pad halfword. | **Stopped on the rule, not on codegen (question FP6-Q1).** The body links byte-identical. It was committed as FAKEMATCH(ps1-split) (`972beb0034`) and taken back to FUNCTIONAL nine minutes later in this task (`3164f2d52d`, wording `9a23a79d34`) when `tools/fakematch.py --check` refused it: a ps1-split body may not use the file's scratchpad word macro `SP_U32` nor view the slot as an `SVECTOR` through a cast. The exact body stays behind the guard, so the PC build already runs it; its functest passes on it. |
| F225 | `st1a/text_80117BCC:Stg_draw_radial_bands` | 108 -> 50 (experiment only) | 30 | About 90 hand forms, then sweeps: 120 + 300 orders of the nine packet stores, the tail written in both shade arms ([M15]: 756 B), a second halfword copy of the delta at four positions, 529 of the 729 choices of which copy (`s16` delta, `s32` wide, `s16` size) each of six use sites reads. Global-allocation dump. | **Stopped.** Best 50 lines by name (43 real), 672 B against 680. The target keeps a halfword copy of the band delta in a callee-saved register across the loop and spills the sub-index; ours spills the copy and keeps the sub-index. The allocator ranks the copy by references over live length: with four references over about 80 instructions it sits below the slot pointer and the band counter, and the target's order needs it between the blue and green bytes. No form gave it a fifth reference without adding an instruction. Next: permuter with the best trial as its base. |
| F145 | `st05/text_80113E6C:Stg_update_paired_actor` | 114 -> 0 | 21 | The pair table as a two-column byte array with one counter; the second loop's tests with `continue`; the top bit set through the signed byte; the partner's state store written in each shade arm ([M15]). | **MATCHING** (`ca9f35cb7e`; lint fixes `c8dfc759d5`, `65fe1d1fd2`). Linked MATCH. One shared copy of the partner's store after the `if` gives 1,392 B against 1,388: with the store in each arm the loop is long enough that cc1 stops reducing the index, and cross-jumping merges the two copies afterwards. The actor's own state pair is cleared through `STG_SET_BYTE_PAIR`; the four table records keep the translated halfword store (the macro refuses a base with a side effect, devicelint D16). |
| F184, F190 | `st0b/text_8010A110`, `st0d/text_80104C9C`: `Stg_draw_slot_pair_spiral` | 122, 128 -> 0 | 18 | The helper calls replaced by a direct fill of the two packets; the point copied as two words; the record as a typed view through the `void *` parameter; the five colour and texture constants as locals; nine store orders. | **FAKEMATCH(ps1-split, parked-const)** (`aafd6f95c9`, marker and lint fixes `6329ef4976`, `cc863c52f6`; promoted anew in one commit, `99d270e17e`, after one commit behind the guard, `09ce36037d`: the range check refuses a body edited after its promotion commit), both copies. Linked MATCH in both. The store order that matches is words 1, 3, 5, 7, 9, 2, 4, 6, 8. The step byte is copied to a local declared after the first angle: declaration order sets the spill slots, and the by-name diff showed the swap only as stack-offset lines. With the constants `const` or written in place the body is 560 B against 620. Functests kept (their header comments still describe the old helper form: carried). |

## Questions for the user

- **FP6-Q1** (F033 `Scene_draw_step`): the body behind the guard is byte-identical and differs from a ps1-split body only in two
  things the class refuses: the file's own `SP_U32` scratchpad macro and the slot viewed as an `SVECTOR`. Options: (a) register a
  scratchpad word macro and a typed slot view as split macros (a tooling task), then promote; (b) admit this body as
  FAKEMATCH(ps1-split) as it is; (c) leave it FUNCTIONAL. Recommendation: (a): the same two things will come up in the other
  scene-draw rows.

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
