# m7-retry25c r1: six census-listed FUNCTIONAL retries (lane4)

From the census batches lane4-1 and lane4-2 (functriage1), six functions. Two went MATCHING with a MATCHING family member's form:
st00 `func_8010A844` (st13 twin `func_801119CC`) and st1d `func_8011309C` (F162 sibling st00 `func_80106974`; its callee
`func_80113C18` now takes an `s16` last parameter, as the one caller passes it). st13 `func_801119CC` was already MATCHING on this
branch (m7-retry23c, in review). The three below stay FUNCTIONAL.

| Function | Figures (lines, built/expected B) | Form tried this round | Why it stays |
| --- | --- | --- | --- |
| main `func_800133D8` (`game.c`) | 9 lines, 52/64 B (the FUNCTIONAL C, `$gp` stores) | none new; m7-retry22e measured the matching form: `absolute_externs: [Boot_task_state, Title_task_rec]` plus a word view of `Title_task_rec` gives all 251 files byte-identical | Two missing pieces: (1) a D1 per-symbol `absolute_externs` entry for `Title_task_rec` (and its other two words `D_80098AAC`/`D_80098AB0`), a question for the user; (2) the first `sw $zero` covers `state`, `sub` and the two pad bytes of `TaskRec`: a constant word over four fields, the 11-10 four-field macro (m7-d16macros1, not yet in the tree), and two of the four "fields" are unnamed pad |
| st05 `Stg_init_actor_companion` | MATCH (FUNCTIONAL C); with the pair macros at the four covered sites still MATCH (measured, reverted) | `STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0)`, `STG_SET_HALF_PAIR` for `obj->f64/f66`, `sub->f4/f6`, `sub->f8/fA` | Three sites no ruling covers yet: `sw $zero, 8(comp)` over `f08`, `f09`, `state`, `f0B` (four-field macro, m7-d16macros1); `lw 0xC(obj)` / `sw 0xC(comp)`, one word copied over the four byte fields `f0C..f0F` (no pair or four-field macro copies a loaded word); the `lwl/lwr` copy of `f180[0]` (SVECTOR) into `comp->pos` (StgPos), a struct copy across two types |
| st0d `func_80102B14` | MATCH (FUNCTIONAL C) | none new (m7-rulretry1 re-ruled it 2026-11-10) | The loop writes the pad halfword of 20 eight-byte entries from +0x180, past `StgRec.f180[11]` over `f1D8..`: the `StgEnt18` view is used for one field only (11-10: FUNCTIONAL). An honest form needs a per-kind record type (post-1.0) or a `stgrec.h` change |
