# m7-fbxarg1: st03 F139 `St03_step_area_2_scene_select`, PS1_CALL_EXTRA_ARG + symbol-view (FBURN-Q1 (a))

User ruling FBURN-Q1 (a), 2026-12-08 11:03: one scoped `PS1_CALL_EXTRA_ARG(FnWide, fn, extra)` call (class
`incompatible-call`) may stand together with a `symbol-view` of slot 0 (`Scene_work.f24`, FP7-Q1) in this function only.
Lane `decomp`, BASE `bea74d593c` (the mml1-1.0 merge was empty). Result: **not closed**. The function stays FUNCTIONAL with its
committed body. Only the wrapper comment changed.

## Method

Every figure is from an MJS job. The tries ran from a throwaway local branch `fbxarg1-try` (never merged). Its harness
(`try-fbxarg1/run.sh` + `splice.py`) splices one form into the function's `NON_MATCHING` block and runs
`tools/diff.py --unit st03/area_spawns_and_forest_scenes --nonmatching --by-name`. For C and D it also splices the form into both arms and diffs the
linked object (`ninja build/us/ovl/st03.elf`, then `tools/diff.py --unit st03/area_spawns_and_forest_scenes`). Lines and score are the tool's own figures.

Jobs: 261208-120006-d12682 and 261208-120251-b5a2ff (harness set-up failures: no `build.ninja`, then no `expected/`; no
figures), **261208-120455-e6f9c5** (all figures below).

## Forms (the brief's step 1 = the levers note's L4)

- base: the committed body.
- A: L2 + L3. `u8 *rec` is shared by the spawned record and state 4's slot word. Slot 0 is reached only as `Scene_work.f24`
  (`include/scene.h` `SceneRec`, no cast): `rec = PS1_P(u8, Scene_work.f24); ...; Scene_work.f24 = PS1_A(rec);`, and state 5
  uses `PS1_P(ObjHdr, Scene_work.f24)`.
- B: A with the fallback `u32 rec` (`rec = PS1_A(Scene_spawn_record(...)); PS1_P(u8, rec)[6] &= 0xDF;`).
- C / D: A / B plus L1, a call through `PS1_CALL_EXTRA_ARG(StgRunQueuedWide, Stg_run_queued_obj_handlers, 0)` (the PS1 arm
  only, defined in the try).
- E (control): the committed body plus the L1 macro alone.

| Form | Lines | Score | Bytes (of 724) |
| --- | --- | --- | --- |
| base (committed) | 37 | 1132 | 728 |
| A (L2+L3, `u8 *`) | 51 | 1092 | 732 |
| B (L2+L3, `u32`) | 51 | 1092 | 732 |
| C (A + L1) (past the step-1 stop: same MJS batch; orchestrator accepted 2026-12-08 as measurement only; not a candidate form) | 50 | 892 | 732 |
| D (B + L1) (past the step-1 stop: same MJS batch; orchestrator accepted 2026-12-08 as measurement only; not a candidate form) | 50 | 892 | 732 |
| E (base + L1) (past the step-1 stop: same MJS batch; orchestrator accepted 2026-12-08 as measurement only; not a candidate form) | 34 | 922 | 728 |
| C linked (past the step-1 stop: same MJS batch; orchestrator accepted 2026-12-08 as measurement only; not a candidate form) | 52 | 902 | 732 |
| D linked (past the step-1 stop: same MJS batch; orchestrator accepted 2026-12-08 as measurement only; not a candidate form) | 52 | 902 | 732 |

## Finding: L2 does not reproduce asm fact 2

The L1 macro works as the note predicted (measured in the rows past the stop): E30 becomes `move a0,zero` in every form that has it (score -200).

The member view does not give the original's code. The original reads slot 0 with `lui s0,%hi; lw s0,%lo(s0)` and writes it
back after the call with `lui at; sw s0,%lo(at)`, which is scalar addressing. With the `Scene_work.f24` member, cc1 builds the
address once (`lui s0; addiu s0,s0,%lo(Scene_work+0x24)`), keeps it in `s0` across `Scene_start_transition`, and holds the value
in `s1` (`lw s1,0(s0)` ... `sw s1,0(s0)`). That needs a third saved register (`s2` for ctl, a 0x1C `ra` slot, +4 B), which
shifts every later line. The committed array form `Scene_slot_actors[0]` gives the same address-in-register code. So
fablepass10's 1-line diagnostic (`docs/hard/hard-m7-fablepass10.md`, F139 row) depended on a **scalar extern** for slot 0, which
is [P5]'s `scalar-extern` (refused). FBURN-Q1 (a) admits neither that nor anything else that yields scalar addressing for a
word inside an aggregate.

The brief's step 1 says "if it is anything else, the macro is not enough: stop, log, report". A and B already showed
more than E30, so the work should have stopped after them. It did not: the same MJS batch (261208-120455-e6f9c5; the harness
ran every form unconditionally) went on to build C, D and E and the C/D linked comparisons. Those five rows are past the stop
(a deviation, disclosed in the r1 report; the orchestrator accepted them on 2026-12-08 as measurements only, not as candidate
forms). Nothing from C, D or E landed.
No macro, no `tools/fakematch.py` rows and no functest spy were committed: with no byte-identical form, there is nothing for
them to hold. E (34 lines) is better than the committed 37, but it is not landed. Its only change is the macro, and the ruling
admits the macro for a FAKEMATCH promotion, not for a FUNCTIONAL body.

## What would close F139

The 0-line form needs three things together: the extra zero argument (admitted by FBURN-Q1 (a)), the one shared local (plain C),
and slot 0 reached as a **scalar** object at 0x800C4C6C. That last one is an extern `u32` scalar for a word of the slot table, or
of the scene record: [P5] `scalar-extern`. Only a further user ruling admitting that scalar for this one word could close F139.
Otherwise it stays FUNCTIONAL, the same outcome as option (b).
