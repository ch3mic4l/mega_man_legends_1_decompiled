# m7-mainname30 r1: main FUNCTIONAL -> MATCHING / FAKEMATCH promotions over 60 lines (decomp)

BASE `841666be20` (the Step 0 master merge). Pool (the brief, item 3): main's FUNCTIONAL rows measured over 60 differing lines, smallest
first. Figures: `tools/functriage.py --only <main's 144 FUNCTIONAL rows> --measure -j 6` at BASE (72 rows over 60 lines; lane4 has the
rows of 28 lines or fewer, swfix 29-60). The "before -> after" figures below are **in-place** figures: `tools/diff.py` lines with
the body written out of its `#ifdef NON_MATCHING` during the try. The two promotions' **linked** comparisons (`tools/diff.py FUNC`
on the committed tree, the edited-body ruling, `docs/lane-rules.md` "Edited bodies") are recorded in their rows after the
in-place figure (m7-mainname30fix r1).

## Rows

Measured tries (a form written and measured) first, then triage (read, not edited).

| function | disposition | figure before -> after | note |
|---|---|---|---|
| main `Map_clip_wall_right_bottom` (704 B) | FAKEMATCH(D7, edited body) | 62 lines -> sibling form (plain statements of MATCHING `Map_clip_wall_left_bottom`, edge locals reused for the far edges): 6 lines, 708 vs 704 B -> the one-use pointer to scratchpad 0xC0 formed before the right-edge clamp: MATCH | The 6 lines were the asm's `lui/ori` of 0xC0 before the clamp, the device its mirror `Map_clip_wall_left_bottom` already carries as FAKEMATCH(D7) (2026-11-18 edited-body ruling). The divisions stay `PS1_DIV` (plain `/` on PS1), so the functest's zero-extent trap rows still stop the PC build; functest PASS (385,947 checks), hand mutant (`edge_y` + 1) killed (6,280 failing checks). Linked: `tools/diff.py Map_clip_wall_right_bottom` at `dd3b9e1448` (decomp, m7-mainname30fix r1 Step 0 merge; the fix tip changes docs only): `diff: Map_clip_wall_right_bottom (main/collide_moji_hud): MATCH`, with `make check` exit 0 on the same tree. |
| main `Shadow_queue_actor_unclamped` (312 B) | kept FUNCTIONAL (45 min) | 63 lines (316 B) -> the MATCHING sibling `func_8002CA10`'s form (`[slot * 6]` arrays, count `+ 1` last): 46 lines, 304 B; with a byte offset `off = slot * 12` for the +0 and +2 stores: 27 lines, 312 B (score 731); `off` declared at the top, signed `off`/`slot`, a ternary height: 27 lines; `off` before the test, a `void *` parameter copy: 33 lines | the rest is register assignment: the target gives `off` s0, `actor` s1 and `slot` s2 across the probe call, this form gives `actor` s0 and `off` s2, and the recomputed `slot * 12` moves into the branch arms; a permuter candidate (above the brief's 1-4-line bar) |
| main `Map_clip_wall_right_top` (704 B) | FAKEMATCH(D7, edited body) | FUNCTIONAL body -> the mirror of MATCHING `Map_clip_wall_left_top` (one-use `point_x` to scratchpad 0xC0 set before the right-edge clamp, `edge_x`/`edge_y` reused for the far edges): MATCH | pc_functest PASS (364,694 checks); the hand mutant `edge_y = y0 + test_y_offset + 1` fails 2,746 of them. Linked: `tools/diff.py Map_clip_wall_right_top` at `dd3b9e1448` (decomp, m7-mainname30fix r1 Step 0 merge; the fix tip changes docs only): `diff: Map_clip_wall_right_top (main/collide_moji_hud): MATCH`, with `make check` exit 0 on the same tree. |
