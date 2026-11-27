# m7-farmperm3 (farmhits lane, r1): what the farm permuter did not finish

Task: all 306 FUNCTIONAL functions measured, the ones within 30 differing lines run on the farm permuter, every HIT0 turned into plain C. The converted ones
are in the git log (`FUNCTIONAL -> MATCHING`, m7-farmperm3); this file keeps the ones that stay FUNCTIONAL and why.

## HIT0 that cannot be converted

- **`st13:St13_dispatch_player_area_trigger`** (96 B): the permuter reaches score 0 only through a test of a local that is never set on one path (`if (x) ...` with `x` unset).
  That is undefined behaviour (ruling of 2026-10-23: an unset-local form is FUNCTIONAL), so the function stays under `#ifdef NON_MATCHING`.
  A defined form of the same test has not been found.

## Near-misses worked by hand after the farm (not matched)

- **`main:func_800177CC`** (20 B, zeroes the words from `first` through `last`; swfix16 stopped here too). The target is `sw zero,0(a0); bne a1,a0,loop; addiu a0,a0,4`
  (the increment in the branch delay slot). `do { *p = 0; } while (p++ != end);` gives that shape plus one `move v0,a0` (2 differing lines, size 24 vs 20 B);
  `end != p++`, `p - 1 != end`, a pre-increment loop and a first store before the loop are 4 lines. The permuter's best (score 10, one line) holds `end` in a
  second local and a `do { } while (0)`, which is not an honest form.
- **`main:Frame_vsync_cb`** (the VSync callback, 40 B): the volatile count needs two `lui` loads (`%hi` per access) and the permuter's best (score 15) reaches
  it only by indexing the array with a local that holds 1 and adding that local: `Frame_vsync_count[new_var2] += new_var2`, a different expression. Known problem
  (see the "Frame_vsync_cb problem" in `docs/hard.md`); left FUNCTIONAL.
- **`main:Moji_draw_E5_short_list_text_request`**: 17 differing lines in the NON_MATCHING build (11 with the `new_var` alias of the permuter's best, 10 in the plain form): only the register of the
  draw pointer in the first branch (`v1` in the original, `a1` here). The farm's best (score 15) does not reach 0.
