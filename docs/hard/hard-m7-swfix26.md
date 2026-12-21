# m7-swfix26: the Hud_row_take overlay callers, main FUNCTIONAL -> MATCHING, and what stays FUNCTIONAL (swfix lane, r1)

Figures are in-place measurements unless marked otherwise. In place means the `#ifdef NON_MATCHING` guard dropped, the body swapped,
`ninja`, `tools/diff.py FUNC` against the linked ELF, then the source restored. The range base is the master merge `db40fe99`.

## Done this task (each in its commit, the figure at its definition)

The overlay callers of `Hud_row_take` (27 formlint findings, all byte-identical, one commit per unit; none has a functest):
st05 `func_80116380`, st06 `func_801188E4`, st0b `func_8011754C`, st19 `func_8010556C`, st1a `func_80119320` and `func_8011F27C`.
The PLAIN MATCHES were applied (casts that change no value, full-width locals, `obj->f03` read once into a local), and each NEEDED
reread has a comment with its figures.

MATCHING (was FUNCTIONAL); functests kept, their headers say MATCHING where one exists:
- `Music_start_area_sequence` (`game_80017618.c`), 18 lines before. Two facts:
  - the asm passes the table's halfword to `func_8001A008` without extending it, so the callee takes its command number as a `u16`.
    That is its own `[sym]` commit, in every declaration (`include/actorhelpers.h`, the overlay decls headers, the per-file
    declarations, the PC wraps). With the old `s16` prototype the best form is 5 lines;
  - the test is computed as a value (`found = table != 0 && (id = ...) != 0xFFFF`), and `id = 0` comes after the hook call.
    Figures: the u16 prototype with the old form, 10; `id = 0` before the hook, 13 (id in s0); no `id = 0` at all, 13. The form
    `found = 0; if (table) { id = ...; found = id != 0xFFFF; }` also matches.
- `func_8002DC84` (`game_8002D004.c`, 152 B), 18 lines before. `rec` walks from the sublist's head word to the pair
  (`&(rec + count)[pair * 2 + 1]`), and one temporary `w` holds the head word, then the pair's second word: one register each in the asm.
  Figures: a struct return (`Word4 func_8002DC84(...)`), 18; the index as `&tbl[...][pair * 2 + 1]` with separate locals, 18 (score
  515, the same instructions, registers only); the head word in a local `w0`, stored late, 16; one `w` with `tbl` and `rec` separate, 17;
  `rec = &rec[count + pair * 2 + 1]` (one index), 20; `rec` walking on, MATCH. Functest PASS (412 checks).

## Still FUNCTIONAL (figures)

- `func_80019C20` (`game_80017618.c`): FUNCTIONAL because of a `| PS1_KSEG0_BASE` that `PS1_P_LOW` can replace (36 lines with it;
  34 with a `||` chain setting `need = 1`). The stage request bytes `Stage_request_stage` / `Stage_request_entry` are declared as arrays
  (`s8 Stage_request_stage[]` in `include/stgreq_ids.h` and st05 `roamers_and_spawns.c`, read in about 45 overlay files), and cc1 keeps the address of
  an array in a saved register across the call (`s0`); a struct-field view does the same. With scalar probe declarations
  (`extern u8 Req_area_probe, Req_entry_probe`) and the table word reused (`PS1_P_LOW(u16, table = Music_area_sequence_tables[Game_stage])[D_800C1B61[0]]
  != id`) it is 12 lines (score 60): the probe symbols' names plus an a1/a2 swap of `id` and `need` that no declaration order or type
  moved. The lead needs scalar declarations of `Stage_request_stage` / `Stage_request_entry`, which touch other lanes' files: a question for the
  orchestrator (the report's question b).
- `func_8001E968` (`game_8001DDE4.c`, 384 B), 20 lines (score 108). The farm permuter (job `n9yf38ne`, from the 20-line form) reached
  score 0 after 89,893 iterations, but only with two nested `do { } while (0)` around the fill's first statements (the h4 read and the
  zero stores), a scheduling device under the 2026-10-23 ruling, so not applied. Honest forms tried, none better: `h4` as `u32`, 20;
  the halfword stored at +0x18 directly before the zero stores, 20; `h4` read before the +0x14 store, 29 (380 against 384 B);
  the zero stores chained (`a = b = 0`), 20.
- `func_8002D320` (`game_8002D004.c`, 228 B), 44 lines -> 29 (score 1,535, 232 against 228 B) with the loops as indexed `for` loops over
  the four list words (`PS1_P(s32, oaw)[i] = PS1_P(s32, iaw)[i] + arg2`, `i += 3`), not committed (still FUNCTIONAL). What is left: the
  order of the record address computations (the asm computes the target record and loads its count word before it shifts `arg1` for the
  source record). Computing `src` after the counts makes it worse (40 lines, 236 B).
- `func_8005B5D8` (`game_800485E4.c`): farm permuter job `na0dokn7` (30 min, 8 cores) was still queued on the busy farm when this was
  written; no result.
- Not tried: `func_800177CC` (next to hand-written asm), `Map_window_draw` (hand-written in the original), `Sound_calc_volume` (71 lines),
  `func_8002D50C` (238 lines, a big function for lane 6's size class).

## The extension scan

A scan of main's FUNCTIONALs for `u16`/`s16` parameters whose asm takes the register unextended (the `func_8001A008` case) found
truncations of the functions' own parameters, not of call arguments, in `func_8002D320`, `func_800221E0`, `func_8004E304`,
`func_80049470`, `func_80051BE4`, `func_80048EA4`, `Sound_calc_volume` and `func_8002D50C`. None was changed.

## Lessons

- **A callee's parameter width shows in its callers.** If a caller hands a halfword to a function without `sll`/`sra` (or `andi`), the
  callee's parameter is unsigned or full width: cc1 extends a narrow signed argument at each call (`func_8001A008`, `Music_start_area_sequence`).
- **One asm register, one source variable.** When a register holds two values in turn (the head word, then the pair's second word) or a
  pointer moves on (the sublist to the pair), the source reused one variable (`func_8002DC84`, 18 -> 0).
- **Arrays stay in saved registers, scalars are reloaded.** cc1 keeps the address of an aggregate extern across a call, but loads a
  scalar extern again with `lui`/`lbu` (`func_80019C20`).
