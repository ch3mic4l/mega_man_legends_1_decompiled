# m7-closerows2: four close census rows, closed without an attempt (TAILPLAN-Q2 (a))

Task m7-closerows2 r1 (2026-12-17, lane `swfix`, BASE `ec6a021c45`). All four functions stay **FUNCTIONAL**; no body, functest
or census row is changed.

**Why no attempt.** The user's ruling TAILPLAN-Q2 (a) with adjustment 1 (2026-12-17 00:43, orchestrator note to this task) adds
a gate to the one-round plan: an attempt is spent on a function only when its row in `docs/hard/tail-census.md`, or a hard log
that row links, names a lever nobody has tried yet. The note arrived before any trial of this task had run, so each row was
checked against that gate first. None of the four passes it: every row is class CALL, and the only forms its evidence names are
the refused ones.

| Census row | Function | B | Lines | Result | What the row and its links cite |
|---|---|---|---|---|---|
| F087 | main `Moji_cmd_call_selected` (`collide_moji_hud.c`) | 112 | 11 | final: no untried lever (census row cites [hard-m7-calleetype1.md:7](hard-m7-calleetype1.md#m7-calleetype1--callee-prototypes-in-near-matches)) | The zero needs `func_8001DA8C` declared with a result; the callee is `void` and none of its 591 direct calls reads one ("Artifact. Keep `void`"). Refused: [P5] `incompatible-call`, [M11]. The best compatible form is 4 lines, 116 / 112 B ([hard-m7-retry22e.md:15](hard-m7-retry22e.md#m7-retry22e-r1-main-functional-retries-smallest-first-farmhits)), and it indexes `stack2` past its bound on the depths the fixture covers. |
| F213 | st17 `St17_cursor_effect_start` (`orbit_actor.c`) | 280 | 2 | final: no untried lever (census row cites [hard-m7-fablepass13.md:53](hard-m7-fablepass13.md#f213-st17_cursor_effect_start)) | The body is byte-identical only with a five-argument call of `Stg_particle_emitter_spawn_warmed`, whose sixth parameter the callee reads: outside [M43], refused by [M7] and [P5]. The committed six-argument body differs by that one outgoing store. |
| F229 | st1a `Stg_colour_fade_step` (`boss_and_shots.c`) | 436 | 8 | final: no untried lever (census row cites [hard-m7-calleetype1.md:8](hard-m7-calleetype1.md#m7-calleetype1--callee-prototypes-in-near-matches)) | The four `from * step` products go to `t2` in the target and `v0` here. Every zero declares a `void` callee (`func_800318D8` or `Fog_set_far_color_and_near`) with a result; `func_800318D8`'s `v0` is an unread bitmap residue in 209 direct calls. Refused: [P5], [M11]; IMPL-Q1 (user 2026-11-30) kept it refused. |
| F230 | st1a `Stg_colour_fade_step_alt` (`boss_and_shots.c`) | 436 | 8 | final: no untried lever (census row cites [hard-m7-promo1hits1.md:9](hard-m7-promo1hits1.md#m7-promo1hits1-r1-the-promo1-permuter-sweeps-five-score-0-hits)) | The same four pairs as F229 (identical asm). The zero declares `Fog_set_far_color_and_near` as `volatile unsigned int` and adds a one-use temporary: [P5] `incompatible-call`. |

## What was and was not run

- No form was compiled and no cc1 dump was taken: the brief's "first differing decision from cc1's own dumps" belongs to an
  attempt, and the gate above spends none. The figures in the table are the census's and the linked logs', not new measurements.
- A first trial batch (baselines and allocation dumps for the four functions) was prepared in scratch but refused at submit for
  want of a code snapshot, so it never ran. The only MJS job of the task before the note is the split snapshot producer
  `261217-003506-0222a3` (home, `tools/mjs/codesnap.py produce-split` at `87e98b6898`), which the trial batch would have needed.

## For a PS1-exact question

All four are byte-identical only through a call that does not agree with its callee's definition (a result taken from a `void`
function, or five arguments for a callee that reads six). Under the brief's rule such a form is logged for a PS1-exact
question and [P21] is not applied outside its ruled rows; the linked zeros above are the forms such a ruling would admit.
