# m7-retry29a r1: the codegen class's near-misses (swfix)

The 128 rows of the functriage2 census whose blocker class is `codegen`, `codegen:ptrorder`, `codegen:shape` or `codegen:registers`
(the brief counted 124 without the 4 `codegen:registers`), measured with `tools/diff.py FUNC --nonmatching --unit U` on the PS1 build
and ranked by score per asm byte (`.team/codegen1.tsv` in the swfix tree, untracked). No open branch (decomp, lane3, lane6) changes a
game file, so no row was skipped for that; the never-touch rows (`func_80017618`, `func_80017668`, `func_8002DEEC`, `func_8002DE5C`,
`func_8001FE38`, `func_800175D8`, `func_800175FC`, the st13/st14 `func_8010D984` / `func_8010D9F8` and the 248 B family) were not tried.

**1 MATCHING:** main `Hud_draw_life_gauge` (the HUD life gauge draw, 824 B). Its 28 differing lines (score 190) were 26 relocation and
offset lines plus one real difference, the `move s5,zero` of `blk = 0` in the wrong delay slot. Writing the zero in the switch's
`case 0: default:` arm, instead of a reset before the switch, builds the original (same behaviour: every state but 1-3 draws block 0).

**The class label is weak.** Counting only real differences (no `i` lines, no relocations), 5 rows build the asm as written:
`Hud_draw_life_gauge` (now MATCHING) and four whose FUNCTIONAL note names a refused form (st02 `func_80103704` third argument to a
two-parameter callee, st06 `func_80108F6C` D7, st1d `func_8010CDE4` raw offset for operand order, st00 `func_80112F70` MATRIX padding).
Three more MATCH as written for the same reason (st05 `func_8011ADB4` D16, st13 `func_80107640` D7 R2 past one call, st06
`func_8011146C` D6). Most other rows under 200 also carry a refused form in their note; they were looked at, not retried.

Score distribution of the 128 rows (score from `diff.py`; 0 = MATCH as written): 3 at 0, 14 within 50, 33 within 200, 61 within 1,000.

| function | unit | before | after | form tried | why it misses |
|---|---|---|---|---|---|
| `Hud_draw_life_gauge` | main/game_800485E4 | 28 (190) | MATCH | `blk = 0` in `case 0: default:` | MATCHING (commit 6f7587b66) |
| `func_80121770` | st05/text_8011A194 | 3 (110), 312/308 B | MATCH in the build | `probe[3] = 0;` removed | question 1 below: not committed |
| `func_8010A418` | st08/text_801077AC | 3 (110), 312/308 B | 2 (10) by name, `j` targets only | the same | question 1 (st08 copy of the above) |
| `func_80046008` | main/game_80043F34 | 2 (260) | 1 (200) | return type `u8` (the callee's results all fit: 0x10, 0xE0 masks, 0x80) | target has a dead `move v1,v0` where `u8` gives `andi v0,v0,0xff`; `u16`/`u32`/pointer/`long long` returns, a named result: no gain. Farm permuter k5rizklg (big-box, 8 cores, 600 s, 67k iterations) from the `u8` form: best permuter score 10 is a body returning 0 (not equivalent), discarded |
| `func_80117B0C` | st1a/text_80113460 | 2 (10) | 2 (10) | block-scoped copy of `rec` for the increment and the call | the target reads `f08` through `a0` after `move a0,s0`; the copy is propagated (and would be a device) |
| `func_8010CDB0` | st14/text_8010CB98 | 4 (20) | 4 (20) | named products, sum order, operand order | `mflo` into `t1` in the target, into `v0` here; named terms change nothing, reordered sums 8-60 lines |
| `func_80122FA0` | st1a/text_8011C870 | 8 (40) | 8 (40) | three operand / term orders of the four channels | the same `mflo t2` against `mflo v0` shape as st14 `func_8010CDB0` (worse: 12-25 lines) |
| `func_800177CC` | main/game_80017618 | 2 (105), 24/20 B | 2 (105) | `for (;;)` with break, test-then-`p++`, `end + 1` bound, `*p++` with `>=` | the target compares the old pointer with the increment in the delay slot; every C form copies `p` first (28 B) |
| `func_800177F8` | main/game_80017618 | 3 (210) | 3 (210) | named `const` -1 returned, `do`/`while (last != first++)` | register swap stays; the `do` forms grow 4 B |
| `func_8001782C` | main/game_80017618 | 7 (65) | 7 (65) | `&= (s & d) ^ -1` forms, index loop, counted-down loop, a third temp | the target allocates t0/t1/a3 and keeps v1 free; every form gives v0/v1 or grows |
| `Bearing_step_toward_angle` | main/game_80031618 | 9 (110) | 9 (110) | one difference local, three locals, without the `lim` local | 19-22 lines; the committed form stays closest (566k permuter iterations on record, farmhits26) |
| `func_801D8490` | support/text | 8 (250) | 8 (250) | index forms of the OT addresses, and `Main_ordering_tables` as `u32 [][0x1000]` | cse gives the same order for all; the 2-D type moves the registers but not the `+ 0x3FFC` |

The `mflo` shape (st14 `func_8010CDB0`, st1a `func_80122FA0`): a weighted sum `a * x + b * y` whose second product the target takes
into a fresh register (`t1`, `t2`) though the mult's input dies there. The target does reuse a dying input for `mflo` elsewhere in the
same units (st1a 6 of 69 mult/mflo pairs, st14 2 of 16), so it is not a compiler-wide rule; no C form found.

## Questions for the user

1. **An SVECTOR's fourth halfword left unwritten (st05 `func_80121770`, st08 `func_8010A418`; also main `func_8002466C` /
   `func_8002626C`, st06 `func_8011CEB4`, main `func_8002D50C`, `func_8003450C`, whose diffs hold the same extra zero store to a stack
   slot).** Without `probe[3] = 0;` st05 `func_80121770` builds the original byte for byte (MATCH in the linked build, the st08 copy
   only `j` targets in a scratch compile). The only reader of `probe[3]` is the callee `func_8004920C`, which snapshots the whole
   8-byte point into scratchpad 0xC0..0xC7; nothing in the C reads scratchpad 0xC6 back. Is the uncopied-but-unused halfword allowed
   (the original's `SVECTOR` pad, never set), or is it the refused never-assigned local read (main `func_8002626C` stays FUNCTIONAL
   for this)? Not committed; both stay FUNCTIONAL.
