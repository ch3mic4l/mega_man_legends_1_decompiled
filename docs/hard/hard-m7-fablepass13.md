# Fable pass 13 (m7-fablepass13): F213, F066, F006 and F056 at the floor

BASE `e2c70c4754` (the Step 0 merge of master into swfix). Coder: Claude Fable 5.2, 2026-12-05, 16:26 to about 18:00 for the
rows; the four rows were worked side by side in shared MJS batches. "Lines off" is the `tools/diff.py --nonmatching --by-name`
count of the body linked in its unit, measured in MJS on a committed revision with the form applied in the job's clone only.

**Result: no row is promoted, and all four have a known byte-identical form.** Each one stops on a rule, not on codegen: the form
that gives the original's instructions needs something only the user can allow. Three bodies are committed as better FUNCTIONAL
bodies; the fourth (F006) is written out below. The four questions are at the end.

| Row | Function | Lines off: first build -> committed (diagnostic best) | Forms | Result, and why it stops |
|---|---|---|---|---|
| F213 | `st17/orbit_actor:St17_cursor_effect_start` | 7 -> 4 by name, 2 in the linked build (0 with five arguments) | 86 + 3 | FUNCTIONAL (`ed1c34c12a`). The original passes five arguments; this overlay's callee reads its sixth, so [M43] does not apply. F213-Q1. |
| F066 | `main/effect_scale_radial:Effect_scale_start` | 70 -> 0 | 21 + 39 + 21 + 4 | FUNCTIONAL (`e2082baf6f`), byte-identical in its guard. Hand word stores over the MATRIX on a `u8 *` table handler, and `PS1_COPY_OVERLAP` outside its one admitted function. F066-Q1. |
| F006 | `main/game_states:Screen_curtain_draw` | 74 -> 74 (8, all names of the same address) | 25 + 36 + 72 + 12 + 2 | FUNCTIONAL, body unchanged. The match needs the gap read through a cast view of the Game_work record (the typed member is 36 lines off) and `D_80098934` declared as the scalar it is. F006-Q1. |
| F056 | `main/actor_anim:Math_steer_direction` | 96 -> 56 (51 as statics, all names of the same addresses) | 18 + 34 + 45 | FUNCTIONAL (`b85018ac52`). The match needs the seven scratch objects to be the file's own `.sbss` statics: a D1 structural cut. F056-Q1. |

MJS jobs: BASE `make check` + `make pc-check` `261205-162714-231da4` (exit 0); batch 1 `261205-162950-0ab165`; batch 2
`261205-171326-620107`; batch 3 `261205-172512-25ac43`; F006 variants `261205-174012-eda44c` and `261205-175032-967e47`; F066
typed-matrix variants `261205-174049-1a7892`. The committed code tip `b85018ac52` in the linked build (`261205-175841-73aa39`, `make check` exit 0): F213 2
lines (284 / 280 B), F066 MATCH, F056 56 lines (780 / 696 B), F006 74 lines (328 / 324 B); the four functests pass. No permuter search was started: the carried rule (a seed within about 10 lines)
was met only by forms whose remaining lines were not codegen (F213's argument store, F006's and F056's symbol names).

MJS gap: the code-only route (`tools/mjs/run.py --code-only`, job `261205-170942-ee7bd4`) cannot run `tools/diff.py`: every form
ended in "expected/... .c.o is out of date: run `make expected`" in the snapshot. The batch was resubmitted on the full-build
route (`261205-171326-620107`). Second gap: job `261205-173836-c1536a` could not create a folder under the task's run folder
("Permission denied", as m7-fablepass11 saw) and ended with exit 2 before any check ran; its checks ran in `261205-175841-73aa39`.

## Time per row

Added by the fix round m7-fablepass13fix1 (2026-12-05). No timer ran per row: the figures are rebuilt afterwards from the
submit and end times of the MJS jobs above and from the commit times, so they are estimates. The 93 minutes of form work
(16:27 to 18:00) are cut into four phases, each ending when a batch's results came back. About 15 minutes were shared and are
counted for no row: 6 at the start (the BASE check submit, the claim and archive commits), 4 on the code-only gap (17:09 to
17:13) and 5 on committing the three bodies and submitting the check jobs (17:36 to 18:00). The other 78 minutes are split
inside each phase by the number of forms of each row measured in that phase's batch, so no minute is counted twice. A phase
includes the wait for its batch (the next batch was written during it); idle waiting cannot be told apart afterwards, so each
figure is an upper bound of the active time.

| Row | Function | Active minutes (estimate, upper bound) | Forms measured |
|---|---|---|---|
| F213 | `St17_cursor_effect_start` | about 18 (phase 1: 18; phase 2: under 1) | 89 (86 + 3) |
| F066 | `Effect_scale_start` | about 16 (4 + 5 + 2 + 4) | 85 (21 + 39 + 21 + 4) |
| F006 | `Screen_curtain_draw` | about 32 (5 + 5 + 7 + 15) | 147 (25 + 36 + 72 + 12 + 2) |
| F056 | `Math_steer_direction` | about 13 (4 + 4 + 5) | 97 (18 + 34 + 45) |

Phases, with the minutes split: 1, 16:27 to 17:04 (31 after the shared 6; batch 1, 150 forms); 2, 17:04 to 17:22 (14 after the
shared 4; batch 2, 112 forms); 3, 17:22 to 17:36 (14; batch 3, 138 forms); 4, 17:36 to 18:00 (19 after the shared 5; the F006
and F066 variant jobs, 18 forms); each figure is rounded to a whole minute. Only F006 reaches 25 minutes; F213, F066 and F056 do not.

Per-row 25-min floor waived by the orchestrator (m7-fablepass13fix1, 2026-12-05): every row reached a byte-identical diagnostic form blocked only on a user ruling.

## F213 `St17_cursor_effect_start`

The committed body reaches the cursor block through one typed pointer set in its declaration
(`StgCursorFx *cursor = &((St17CursorRec *)obj)->cursor;`) and writes `cursor->f02`, `cursor->f04` and `cursor->fx[i]`; the two
raw `+0x4E2`/`+0x4E4` stores and the late pointer set of the old body are gone. That is 4 lines off at 284 against 280 bytes, and
the four lines are one instruction: the store of the sixth argument at `0x14(sp)`, which the original does not have.

With the call written with five arguments (a diagnostic, form `e_curtop_5arg`) the listing has 2 differing lines, both the name
`D_8011BCC9` against `D_8011BCC8 + 1`, the same address: the body is then byte-identical.

[M43] (an unused trailing parameter) asks that the callee never reads the argument register or slot. This overlay's
`Stg_particle_emitter_spawn_warmed` (`part_motion_particles.c`) does read its sixth parameter (`flag`, the 0x20 bit of byte +6 of the
record it returns), so condition 1 fails and the rule does not apply. A call with fewer arguments than the callee reads is [M7]'s
refused case, and [P5] refuses `unprototyped-args` and `incompatible-call`. The original call really leaves the flag to whatever
the stack holds (the functest already says so and does not look at that bit).

## F066 `Effect_scale_start`

Three changes took the body from 70 lines to none:

1. **Each arm of the mode dispatch makes its own `func_8002F9C4(rec, &entry)` call**: the 0x80 arm, the 0x20 arm, each of the
   cases 4, 5 and 6, and both arms of the ground-height test in the default case. The jump pass then cross-jumps the calls
   (two or more identical instructions) and leaves each arm its own `j` with the store of `entry` in the delay slot, which is the
   original's shape. With one shared call after the switch, the stores are merged too (19 lines, 816 against 848 bytes, in 21 of
   the 39 forms of batch 2, whatever the type of `entry`).
2. **The child position is one eight-byte structure assignment**, `*(SVECTOR *)(child + 0x38) = *(SVECTOR *)(rec + 0x38)`, with
   one `child` local for both spawns; the old body went through a stack temporary with two `memcpy` calls (868 bytes).
3. Smaller ones: the velocity pair through an `s16 *vel` local; the first switch with `case 0:` and `default:` on one arm; the
   position pointer `pos` set after the dispatch and used for both tail calls; `entry = Math_distance_3s16(pos, D_800B51C4)`
   (the original stores the result in the mode word and never reads it); the byte +0xC tested as `*(s8 *)(rec + 0xC)`.

Why it stays FUNCTIONAL:

- The matrix reset is eight word stores over the MATRIX at +0x18 (halfword members) and three halfword stores on its diagonal,
  written by hand. Through the registered macros on the typed record the match is lost: 44 lines, 856 against 848 bytes with
  `PS1_SET_MATRIX_ROT_WORDS(fx->mat, ...)` or with `PS1_SET_HALF_PAIR_WORD` pairs and `PS1_SET_MATRIX_PAD_WORD`, the translation
  and the diagonal as members (4 forms, `261205-174049-1a7892`). The handler is called through `ObjFn` and takes `u8 *rec`; a
  ps1-split body may not hold the conversion of that parameter to the record (the m7-fp7fixa1fix1 case).
- The functest hands out child records that overlap the parent, so the PC side needs an overlap-safe copy. The committed body
  uses `PS1_COPY_OVERLAP`, whose PS1 arm is the plain assignment; FP8-Q1 admits that macro for `func_80049C54` only.

## F006 `Screen_curtain_draw`

The original's source shape is the plain libgpu sequence for each bar, in this order: `setPolyF4`, `setXY4`, `setRGB0`,
`setSemiTrans`, `AddPrim(..., bar++)`, on a pointer whose element is 0x28 bytes (72 orders tried in batch 3; this one is the
best for both bars). Two more things are needed, and both are about declarations, not statements:

- **The gap is read as a member of a record, through a pointer.** The original loads the halfword at Game_work + 8 again for every use (four
  loads). cc1 does that when the read is a structure member (the packet stores may alias it); a scalar `extern u16
  Screen_curtain_gap` is loaded once per bar. A `volatile` scalar is not the same code either (48 lines).
- **`D_80098934` is a scalar.** The file declares `extern u32 D_80098934[];` and reads `[0]`; as an array its address is kept in
  a saved register (frame 0x30 against 0x28). Declared `extern u32 D_80098934;` (as `st0b/lake_encounter.c` already does) the
  load is the original's `lui`/`lw` before each `AddPrim`. The file's other two users (`Game_step_frame`, `Game_over_draw`) keep
  their instructions with the scalar declaration.

With both (the member through a diagnostic view of `D_800C1B10`) the listing has 8 differing lines, all the name
`Screen_curtain_gap` against `D_800C1B10 + 8`, the same address:

```c
typedef union { POLY_F4 f4; u8 size[0x28]; } CurtainBar; /* a flat quad in a 0x28-byte packet slot */

void Screen_curtain_draw(void) {
    CurtainBar *bar;

    bar = PS1_P(CurtainBar, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setPolyF4(&bar->f4);
    setXY4(&bar->f4, 0, 0, 0x140, 0, 0, 0x78 - GAP, 0x140, 0x78 - GAP);
    setRGB0(&bar->f4, 0, 0, 0);
    setSemiTrans(&bar->f4, 0);
    AddPrim(&PS1_P(BarDB, D_80098934)->ot1, bar++);
    setPolyF4(&bar->f4);
    setXY4(&bar->f4, 0, GAP + 0x77, 0x140, GAP + 0x77, 0, 0xF0, 0x140, 0xF0);
    setRGB0(&bar->f4, 0, 0, 0);
    setSemiTrans(&bar->f4, 0);
    AddPrim(&PS1_P(BarDB, D_80098934)->ot1, bar++);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(bar);
}
```

`GAP` in that measurement is `((struct { u8 pad[8]; u16 gap; } *)&D_800C1B10)->gap`: a cast view. With the scalar symbol and
the array declaration the same statements are worse than the committed body (75 lines against 74), so the body was left alone.

Why it stops: the honest form of the view does not give the same code. With `GameRec` +8 retyped as `u16 curtain_gap` and
`u16 padA` and the read written `D_800C1B10.curtain_gap` (job `261205-175032-967e47`), the body is 36 lines off: cc1 then keeps
the member's address in a saved register (frame 0x30), as it does for the array. `Game_init_state`, which clears that word with
one store, stays byte-identical through `PS1_SET_HALF_PAIR_WORD(game->curtain_gap, game->padA, 0)` and loses 3 lines with two
halfword stores. So the symbol-view class (FP7-Q1: the neighbour's declared type, no cast) does not reach this function: only
the cast view, or a one-member structure declared at `Screen_curtain_gap` (not tried, a codegen-only device), reads the
halfword afresh from its own `lui`. The scalar declaration of `D_80098934` is honest on its own and leaves the file's other
two users (`Game_step_frame`, `Game_over_draw`) with their instructions.

## F056 `Math_steer_direction`

The committed body has the original's statement order: one exit (`if (...) *out = *dir; else { ... }`), the two small vectors
filled in the order FC.vx, 604.vx, 604.vy, FC.vy, 604.vz, FC.vz, and one `VectorNormalS` call in each arm of the last choice
(`if (dot2 < dot1) VectorNormalS(&D_8009860C, ...); else VectorNormalS(&D_8009861C, ...);`).

With the seven scratch objects (`D_8009857C`, `D_800985FC`, `D_80098604`, `D_8009860C`, `D_8009861C`, `D_8009863C`,
`D_8009864C`) defined as `static` in the file (a diagnostic), that body gives 51 differing lines, every one a symbol name for
the same object (`D_80098580` against `.sbss + 4`, and so on) and none a register, an order or a size difference: the
instructions are the original's. The early-return shape gives 67 with register swaps, the conditional-expression choice 84.

As externs (what the file can honestly declare today) the member stores are not gp-relative with an offset: the committed body
is 56 lines off at 780 against 696 bytes (the old one 96), other extern forms 91 to 96; as non-static definitions 111 to 112. maspsx makes `sym+offset` gp-relative only for a symbol that is neither
`.comm` nor `.extern`, so the original file defined these objects itself, as statics.

Why it stops: the file would have to own that part of main's `.sbss` (0x8009857C to 0x8009865C, with the gaps the layout has
between the objects). That is a structural cut of the kind m7-sbss856c made (`config/splat.us.main.yaml`, `tools/shift.py`),
gate D1, outside this task's claim.

## Questions

- **F213-Q1.** `St17_cursor_effect_start` is byte-identical only with a five-argument call of a callee that reads six. (a) Keep
  it FUNCTIONAL for good (recommended: the rules already say so, and the PC build needs a defined sixth argument). (b) Admit a
  registered call macro (PS1 arm five arguments, PC arm a named sixth) as a FAKEMATCH class for this one call.
- **F066-Q1.** `Effect_scale_start` is byte-identical in its guard. (a) Admit it as FAKEMATCH with a registered macro for the
  eight-word matrix reset on a `u8 *` record (PS1 arm the word stores at the offset, PC arm the MATRIX members) and
  `PS1_COPY_OVERLAP` for its two child copies (recommended: both devices are already ruled for other functions). (b) Keep it
  FUNCTIONAL.
- **F006-Q1.** `Screen_curtain_draw` gives the original's instructions only when the gap is read through a cast view of
  `D_800C1B10` (and `D_80098934` is declared scalar); the typed member of `GameRec` is 36 lines off. (a) Keep it FUNCTIONAL
  (recommended: a cast view is refused everywhere else). (b) Admit a registered read macro for this halfword (PS1 arm the cast
  view, PC arm the symbol) as FAKEMATCH(ps1-split), with the scalar declaration of `D_80098934` in the file.
- **F056-Q1.** `Math_steer_direction` matches when `actor_anim.c` owns its seven scratch objects as statics. (a) Queue the
  `.sbss` cut for 0x8009857C to 0x8009865C as its own task, like m7-sbss856c (recommended). (b) Keep it FUNCTIONAL.
