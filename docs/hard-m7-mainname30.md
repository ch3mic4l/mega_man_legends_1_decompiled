# m7-mainname30 r1: main FUNCTIONAL -> MATCHING / FAKEMATCH promotions over 60 lines (decomp)

BASE `841666be20` (the Step 0 master merge). Pool (the brief, item 3): main's FUNCTIONAL rows measured over 60 differing lines, smallest
first. Figures: `tools/functriage.py --only <main's 144 FUNCTIONAL rows> --measure -j 6` at BASE (72 rows over 60 lines; lane4 has the
rows of 28 lines or fewer, swfix 29-60). In-place figures below are `tools/diff.py` lines with the body written out of its
`#ifdef NON_MATCHING`.

## Rows

Measured tries (a form written and measured) first, then triage (read, not edited).

| function | disposition | figure before -> after | note |
|---|---|---|---|
| main `Map_clip_wall_right_bottom` (704 B) | FAKEMATCH(D7, edited body) | 62 lines -> sibling form (plain statements of MATCHING `Map_clip_wall_left_bottom`, edge locals reused for the far edges): 6 lines, 708 vs 704 B -> the one-use pointer to scratchpad 0xC0 formed before the right-edge clamp: MATCH | The 6 lines were the asm's `lui/ori` of 0xC0 before the clamp, the device its mirror `Map_clip_wall_left_bottom` already carries as FAKEMATCH(D7) (2026-11-18 edited-body ruling). The divisions stay `PS1_DIV` (plain `/` on PS1), so the functest's zero-extent trap rows still stop the PC build; functest PASS (385,947 checks), hand mutant (`edge_y` + 1) killed (6,280 failing checks). |
