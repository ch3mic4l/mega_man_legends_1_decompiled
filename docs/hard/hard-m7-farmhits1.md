# hard.md continued: m7-farmhits1

(Continues `docs/hard.md`, as `docs/hard/hard-m7-swfix12.md` does.)

## m7-farmhits1 (farmhits lane, r1): the farm's HIT functions

The farm (permuter on the compute farm) reported three HITs (score 0) whose sources are the permuter's raw output. A hit is a *form that compiles to the target*, not yet honest C: each of the
three needed something the house rules forbid. One became MATCHING (`st17 func_80102598`); two stay `INCLUDE_ASM`.

### st13 `func_80107D40` (`objects_and_actors.c`): no honest form

The hit matches only through a dead `if (off)` on an **uninitialised** local whose two arms store the same values in a different order. That is a scheduler trick, not a reading of the code: the
arms are indistinguishable at run time (the local is never set), so the C does not say what the original did. The plain forms tried (the same stores without the dead branch) stay at **6 differing lines (score 230), 100 B vs 96 B**. Left as `INCLUDE_ASM`.

*Update (m7-sweep68 r2, 2026-10-23): FUNCTIONAL now (`INCLUDE_ASM` for the PS1 build, the plain single call under `NON_MATCHING`, functest `src/pc/functest/st13_St13_dispatch_player_area_trigger.c`; r1 had made it MATCHING through the dead test, which the orchestrator rejected: an unset local read is undefined C and the PC build is `-O2`). The reading above still stands: the matching form is a scheduler form, not a reading of the original source. See `docs/hard/hard-m7-sweep68.md`.*

### st19 `func_80108D18` (`proximity_actor_shots.c`): the hit rewrote a prototype

The function walks a script of `u16` pairs (sound id, frames) at the address stored in the word `f374`/`f376`, calls `func_8001A050(id, &pos)` when the id is not 0 and steps the pointer (a
`0xFFFF` terminator jumps back by the next halfword times two). The hit's body is that, and it matches **only because the permuter declared `func_8001A050(volatile unsigned int, StgPos *)` in
the source** (twice): the target passes the `lhu` result in `a0` without `sll`/`sra`, i.e. it was called through a prototype whose first parameter is not `s16`. `include/stgqueue.h` (included by
the file) declares `s16 id`; with that, the honest C is **1 differing line** (`lh` instead of `lhu`; or 4 lines and 160 B vs 156 B with a `u16` local, which adds the extension). Changing the
file's prototype to `u16` is a "conflicting types" error against the header, and changing the header would change the callers that pass `s16` variables (st09, st11, st1a).
Left as `INCLUDE_ASM`. Next step, if it is wanted: decide whether `func_8001A050`'s parameter is really `s16` (the callee's first instructions say whether it extends the id) and, if it is not, fix the
one declaration in `stgqueue.h` with a `make check` over all overlays.

### What made st17 `func_80102598` match

The hit's `life = life;` self-assignment is a held `s16 life` local: the field is read once into it and the same value is written back, which keeps the load before the `step` update (an `s32` local
changes one line). It is commented at the line; the function carries the doc comment of its siblings `func_80102368` and `func_801064E4`.

### Item 2 (IMPROVED items): not run

The second farm run (st0b `func_8010C264`, st10 `func_801080E8`, st19 `func_8010B340`) waits for the permfarm fixes to be approved (no farm run before that). By hand, st10 `func_801080E8` stays at
**6 differing lines (score 30)**: after `move a0,s0` the target keeps using `a0` where the honest C uses `s0`. Tried: passing `&arg0->f00` as the argument, an if/else structure (worse, score 590) and
`pos.x` reads (score 45). Not converted; st0b `func_8010C264` and st19 `func_8010B340` were not attempted by hand.

## m7-farmhits2 (farmhits lane, r1)

### st19 `func_80108D18`: now MATCHING (the prototype of `func_8001A050` was the blocker)

`func_8001A050` (`src/main/game_80017618.c`) stores its first argument with one `sh a0,2(rec)` and never extends it, so the callee fixes no signedness: `s16 id` was only the type the first author gave it. Every
declaration of it (74: the header, the definition, the overlays' local ones, the functest wrapper) is now `s32 id`; `make check` stays byte-identical over all 251 files, so no caller needs the `s16` (a caller that
passed a computed value would have lost its `sll/sra` and failed). With `s32` the call passes the `lhu` result unextended, and the honest C of `func_80108D18` matches (the cursor word is read through a
`PS1-layout` view of the record; three reads of it, as the target has). Its caller `func_8010806C` now passes `arg0` (the prototype is no longer empty); still MATCH.
