# m7-mainasm1 (lane 4, r1): main's remaining INCLUDE_ASM functions

(Continues `docs/hard.md`.) Range base `38287136d`. `tools/next.py --segment main -n 60` listed 52 functions; 51 are claimed in `docs/claims.md`, logged hard in some `docs/hard*.md` on master/decomp/lane3/lane6/swfix/farmhits/sw29, or already C on one of those branches. One was free.

| function | size | state |
|---|---|---|
| `func_8002626C` | 1,344 B (336 insns) | not matched, left `INCLUDE_ASM`. The twin of `func_80022A94` (FUNCTIONAL, hard-logged: no C form near). Two hand C drafts (the scratchpad through absolute `SW`/`SPAD` casts, then through one `u32 *` at 0x100 with `w[0x18+idx]`, `uvh[0x44+idx]`, `w[0xF]` link word, `gte_swc2(24, &nc, 0)` for the nclip sign): `tools/diff.py` 17,739 (1,476 B) and 17,394 (1,536 B), 273 differing lines, against 1,344 B. |

What the asm does that C does not reach: the twelve corner halfwords at 0x198..0x1B2 are loaded into registers before the first store (each its own `lui`), the six `swc2` destination addresses (0x170/0x174/0x17C/0x178/0x180) are built early in saved registers s0/s1/t9 (the devicelint "early address for a saved register" device, so no MATCHING form), the base 0x1F800100 sits in t7 for the whole function with the loops addressing `0x60(t7+idx*4)` (screen XY), `0x88(t7+idx*2)` (UV), `0x54/0x5C/0x50/0x3C(t7)`, the frame is 0x28 with s0/s1 saved, and the 0xFFFFFF mask is re-materialised inside the quad loop.

One farm permuter run (`tools/permute_farm.py func_8002626C --time 10m --cores 8`, `--where nfs`): 14,413 iterations, best permuter score 28,315 (its scale; the base scored about 29,285): no near-match. Next step if anyone retries: a FUNCTIONAL (PC-only) C with a functest, as for the twin, not a match attempt.
