# hard.md continued: m7-lastasm2

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

m7-lastasm2 r1 worked only on files no other lane changed: main `game_80037534.c`, `game_8005ECE0.c`, st03 `text_8010A5D0.c`,
`text_8010CD68.c` (the other pool files had changes on farmhits, lane3, lane4, lane6 or swfix). Every `INCLUDE_ASM` left in
those files was already FUNCTIONAL, so the lane retried the FUNCTIONAL ones. Results below; "plain" scores are the
`NON_MATCHING` body built as plain C (`tools/diff.py` without `--nonmatching`).

## Light_stage_models (`game_80037534.c`, FUNCTIONAL, closer)

- Old form (`u8 *item = (u8 *)hdr + 4 + (hdr[0] & 0xFF) * 4`, `item += 8`): 520 B against 524 B, score ~230.
- New form (committed): `u32 *list = hdr + 1 + (hdr[0] & 0xFF)`, `func_8003A918((u8 *)&list[j])` for `j += 2`. GCC's
  strength reduction gives the separate list cursor (`move s0,a0`) the target has. 524 B, 2 differing lines (score 10):
  the target loads `rec[k]` into `v0` and masks into `a0` (`lw v0` / `and a0,v0,s6`); cc1 loads straight into `a0`.
- No change: `s32 *rec`, `*(rec + k)`, the mask without parentheses or with operands swapped, a `u32 w = rec[k]` local.
- Farm permuter, 30 min on the new form (job `0xvl282l`, white-box, 236,190 iterations): nothing better than the start
  (permuter score 20).
- Functest `src/pc/functest/Light_stage_models.c` PASS on the new form.

## Unchanged FUNCTIONAL (retried, no allowed form closer)

- `Stage_choice_set` (`game_80037534.c`): 5 differing lines under every form tried; the target swaps the row and index registers.
- `func_80038370` (`game_80037534.c`): the target's frame has a gap that no sibling's frame covers (2026-11-02 ruling: a
  frame gap only via one sibling-shared slot), so the closer form stays out.
- `func_80039B80` (`game_80037534.c`): only a parked constant (refused device) gives the target's register order.
- `Camera_move_start_scene_hold` (`game_80037534.c`): the `li 0xff` constant's placement differs between
  target and cc1 (no allowed form reproduces it).
- `Stage_choice_increment` (`game_80037534.c`): only the negated-index form (a refused device) matches (report
  question: could it be allowed?).
- `func_8003AD14`, `Light_fixed_models`, `func_80039E50`, `func_8003A264`, `Camera_update_aim_pitch`, `func_80062118`, `func_80038894`
  (`game_80037534.c`) and `func_80060618` plus the bigger ones in `game_8005ECE0.c`: no closer allowed form in the time box.
- st03 `func_8010D3E4` and `func_8010D400` (`text_8010CD68.c`): the target shares one `nop` between the two functions;
  splitting it is a splat decision (report question), not a C form.
- st03 `func_8010AFC0`, `func_8010AB8C`, `func_8010AA28` (`text_8010A5D0.c`): no closer allowed form in the time box.
