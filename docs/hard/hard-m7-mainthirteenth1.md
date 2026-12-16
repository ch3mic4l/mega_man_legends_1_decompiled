# Hard functions of m7-mainthirteenth1 (lane 3, r1, 2026-10-28)

Five least-tried main functions, smallest first, MATCHING only, no devices. Matched: `func_80068388`, `Actor_action_clear_obstruction` (see `docs/naming.md`, "m7-mainthirteenth1"). The rest below.

## func_80062CF0 (`game_8006259C.c`, ASM, 872 B)

Best device-free form: 13 differing lines, score 695, 872 B against the expected 872 B. Not committed (kept `INCLUDE_ASM`; over the 8-line near-miss bar, so no permuter run). The draft is a `switch` on the record's state byte: 0 (clear the selected bit of the 14 row flags, `prev` = `PL_WORK` +0x170, mark it), 2 (copy the row, clamp to 13), 1 (blank the 14 marks backwards, then pad edges move the cursor with an auto-repeat counter `D_80098700`, clamp 13/0, mark the row `0x3E`), then the 14-row print loop; 3 (mode byte `D_800B5320` and `D_800B5322` from `prev`, flag `D_800B55FF` when non-zero, `func_8001F5E4`, `Cd_wait_idle`).
What made progress: `D_800B5320` as `s8` (`startscr.h`; the unsigned form gave `andi 0xff` where the target has `sll 24`: 20 -> 14 lines); `sub->prev = (s8)sub->cur` before the counter reset (32 -> 15); the chain `D_800B5320[0] = D_800B5322[0] = sub->prev` in that order (the target stores 0x5322 first; 14 -> 13).
What still differs:
1. Print loop: the target loads the row flags (`lui/addu/lw a0`) before `sb zero` to `Debug_text_page`; cc1 puts the `sb` first (5 lines).
2. Case 3: cc1 CSEs the address of `D_800B5320` into `a1` (read, then store); the target uses a separate `lui` for each (8 lines). A swapped compare, testing `sub->prev` instead of reloading the byte, and a split chain all gave 14-20 lines.
The draft is saved outside the repo; a `-G0` cut would be a D1 decision (this function is in the -G32 file, outside the approved block), and nothing says it would gain.

## func_8002D50C (`game_8002D004.c`, FUNCTIONAL, 1172 B)

Kept FUNCTIONAL with its functest; no change. Figure from `tools/diff.py --nonmatching`: 75 differing lines, score 1,869, 1,176 B against 1,172 B (the same as lane 6's row, `docs/hard/hard-m7-lane6.md`). The blockers named there still hold and none has a device-free form: (1) the original's RTPT/LWC2 read halves of `v` it never writes (`v[1].pad`, all of `v[2]` for a line), so a MATCHING C would read a never-assigned local (UB, 2026-10-23 ruling); (2) the record count is read and cleared in the `-G0` form (`lui/lw`, `lui at/sw`), and a `-G0` cut is a D1 decision, not taken here; (3) `&sxy` stays in `t9` across the loop. Nothing new was found within a short re-check; the lane's time went to the unattempted `func_80026B04`.

## func_80026B04
- Kept `INCLUDE_ASM` (game_800203A8.c, 1,988 B). No draft written: its asm is identical to `func_80023EA8`'s (497 instructions each; the two normalized listings, relocations and labels stripped, have 0 differing lines), the colour-and-face entry draw of the model block that `Model_draw_sections_mode3` calls twice per half.
- `func_80023EA8` stays FUNCTIONAL at 185 differing lines (score 6,694, 1,980 B against 1,988) after the lane6big7/9 work. Its blockers (the unset `v` halves read by RTPT/LWC2, the SZ stores, the masks in registers, the PC guard on a chained first face) are exactly what a C body for this function would hit. Two m2c runs show the same GTE-only paths (`M2C_ERROR` for lwc2/rtpt/nclip/swc2/dpcs).
- A device-free MATCH here depends on `func_80023EA8` matching first; then the two are a family with identical asm and could go in one commit (user 2026-10-09). A new FUNCTIONAL copy would only duplicate the sibling's body (brief: no new FUNCTIONAL).
