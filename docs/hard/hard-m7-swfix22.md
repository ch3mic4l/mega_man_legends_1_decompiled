# m7-swfix22: main's FUNCTIONAL blocks that stay FUNCTIONAL (swfix lane, r1)

Figures are in-place measurements unless marked "scratch": in place means the `#ifdef NON_MATCHING` guard dropped, the body swapped,
`ninja`, `tools/diff.py FUNC` against the linked ELF, then the source restored. Scratch means `tools/diff.py FUNC --nonmatching`. A scratch
object has no linked ELF, so its line counts include relocation lines, and its scores compare only with other scratch scores.

Done this task (each in its commit, with the figure at its definition):
- `Moji_draw_DE_list_text_request` (MATCHING since m7-userpath42) no longer has its `do { entry = 0xFF; } while (0)` scheduling
  device (the 2026-10-23 ruling). Without the device, and with one shared call, it is 3 lines off: cc1 hoists `li a2,0xff` ahead of the
  table load.
- `Moji_draw_D6_text_request` (was `func_800564C8`) and `Moji_draw_E5_short_list_text_request` (was `func_800566CC`) went from FUNCTIONAL
  to MATCHING. They were 9 and 17 lines off in scratch.

The lesson, for any function that ends both arms of an `if` in the same call: **write the call in each arm and let cc1 merge them.**
cc1's cross-jumping merges the two `jal` tails into one, as the original has it. The constant argument stays in the arm, where the
original loads it, instead of being hoisted to the join. In the text-request family, the arm without a cached command pointer also
reads the draw word again for each byte (`PS1_P(u8, slot->draw)[1]`, `[2]`). This is the form of the sibling `switch` case above
`func_800564C8`'s definition. A cached `cmd` pointer puts the draw pointer and the signed byte in other registers.

The same form also matches **`Moji_draw_E3_scenario_text_request`** without its `do { entry = 0xFF; } while (0)`. That function is
MATCHING with the device today; it was measured here and not changed, because the do-while audit (mml-coder, m7-dwaudit2) owns that
site.

### `func_8001DA8C` (`game_80017618.c`, 580 B): matches only with the constant 0x80 in a local

A 15-min farm permuter run (job `mn3uwybd`) from the form below reached score 0. Reduced by hand, the matching body needs one change
against swfix21's 14-line form, measured in place:
- The match: `s32 mask;` declared last, then `flag = Sce_flag; flag += n >> 3; mask = 0x80; v = mask >> (n & 7); *flag |= v;`, with
  `n - 0x500` written inline in the two range tests (no `v = n - 0x500`).
- The permuter's other changes are not needed: a copy of `sum`, a stray `;`, and `Sce_flag_test` declared `volatile unsigned int`.
- Every form that writes 0x80 as a literal stays at **14 lines (score 425), 576 B against 580**, whatever the shape: `mask = 0x80 >> (n & 7)`,
  `bit = n & 7; mask = 0x80 >> bit`, `*flag |= 0x80 >> (n & 7)`, the `u32 v` form, `*flag = *flag | mask`.
- The best honest form found earlier this task, `v = 0x80 >> (n & 7); *flag |= v;` with `v` still reused for `n - 0x500`, is 14 lines but
  score 135.
- The loop counter `i` as the 0x80 holder (`i = 0x80; v = i >> (n & 7);`): 18 lines.

The match parks a constant in a local, which `docs/hard/hard-m7-lane6.md` (`func_8002FBF4`'s `j = ENTRY_AREA_BELOW`) and
`docs/hard/hard-m7-lane4b.md` count as devices. So the function stays FUNCTIONAL until that is ruled. m7-swfix21's `func_8001DCD0` matched
with the same shape (`s32 i = 0x80;`, the mask's constant in the loop counter), so the ruling decides both.

### `Moji_start_slot_message` (`game_800485E4.c`, 476 B): the swfix20 form, unchanged

swfix20's 11-line form needed `Frame_skip_scene_draw` declared `[]` in this file, which master now has. Applied in scratch: 19 lines (score 103).
What is left is only `slot` against the hoisted `0x40000`, which sit in `s2` and `s3` swapped against the original. Each tried in
scratch:
- `Moji_work + slot` for the record: 19.
- The early test split in two: 19.
- The record taken before the early return: 37.
- The bit store as `D_80098A58 = D_80098A58 | (0x08000000 >> slot) | (1u << 31)`: 30.
- A copy of `slot` in a second local: 14. A parameter copy is a device, so it was not kept.
- The two `Cd_enqueue_2` calls merged under one `||`: 36. This changes behaviour, so it was a probe only.

A farm permuter job (`mmhuhc6c`) was cancelled after 2,700 s in the queue and never ran.

### `func_8003EEC0` (`game_8003BE40.c`): 1 line, unchanged

The original puts `move a0,s0` in the delay slot of the call to `func_8003F224`, after setting `a1 = 2` in the slot of the branch before;
cc1 here does it the other way round. A farm permuter job (`mmk3i2yz`) was cancelled after 2,700 s in the queue and never ran.

### `Moji_cmd_EC_swap_answers` (`game_800485E4.c`): the `goto`s are needed

The function reaches two shared tails with `goto picked` and `goto start`. Written without them, each arm with its own tail for cc1 to
cross-jump, it gets worse (scratch, against 11 lines / score 65 with the 4-line store form):
- `goto picked` replaced: 17 (395).
- `goto start` replaced: 15 (515), 564 against 548 B.
- Both replaced: 22 (855); with the store form as well: 23 (865).

### `func_8001782C` (`game_80017618.c`, 52 B): 8 lines, register allocation only

The original keeps the `-1` in `v0`, `a & b` in a register of its own (`a3`) and the two words in `t0` / `t1`, never using `v1`.
- Without the `ones` local, cc1 folds `^ -1` into a `nor`: 44 against 52 B, for every form tried (`^ 0xFFFFFFFF`, `*dst ^= *src & *dst`,
  post-increments).
- With a third local `c` for `a & b`, every order of the three declarations and three statement orders (18 forms): 8 lines, scores 75 to
  280. None beats the committed form's 75.

### `Moji_cmd_87_wait_color` (`game_800485E4.c`): 20 lines (scratch, score 130), register numbering only

The flags word `| 0x10000000` lives in `a1` here and in `v1` in the original. Scratch scores:
- `cnt >= 1`, `&= ~0x1000000`, or `cnt = cnt - 1`: the same (130).
- A `flags` local carried through both paths: 31 lines (975).
- The decrement as an `else`: 625, 200 against 204 B.
- `^=` for the clear: 724.

A 15-min farm permuter run (job `mn42gcmq`) reached score 105 only with a reused temporary set to a constant (a device); no match.

### Looked at, not changed

- `Title_toggle_stage`: its gap is cc1's scheduler lifting the constant and the call address above the stores (swfix21's figures stand).
- `func_80042094`: the original keeps the buttons `+0x11C` in a saved register across the calls; earlier tasks reached 1 line.
- `func_80060618`: 1,256 B, with a `do { } while (0)` of its own and two 25-min permuter runs behind it.
- `func_80048A40` and `func_800176A4`: the original stores the four bytes as one word, or copies with a shorter loop; known
  structural blockers (`docs/hard.md`).
- `func_8005B85C` and `func_8005AB78`: window-frame functions ordered by `PS1_ORDER()`, not attempted in the time left.
- `Map_cell_cull`: a GTE function in lane 6's notes ("the farm's range").
