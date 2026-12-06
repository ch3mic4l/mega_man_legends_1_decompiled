# m7-f045tri1 r1: main `Mesh_draw_gouraud_tris` (F045), the fsw1-W5 word-cursor lever

Unit `src/main/game_800203A8.c` (gcc 2.7.2-psx, `-O2 -G32`), 2026-12-06, lane swfix, BASE `733409bf93`. Figures are `tools/diff.py`
differing lines against the 436 B original, each from an MJS job on a committed revision (trial forms on scratch branches, deleted
afterwards; compared by name where the ELF was not relinked).

Result: **byte-identical, FAKEMATCH(ps1-split, edited body)**, commit `c555345478`. Start: 63 lines, 396 / 436 B (FUNCTIONAL on typed
records, MJS `261206-055824-d2d0bc`).

## What the asm wants

Three registers step one record (0x44 bytes): the index word's address (`t3`), the packet of the current buffer (`t1`) and the packet
plus 4 (`t0`, cc1's own strength reduction of the packet's second word). On entry the header's address moves from `a0` to `t1`, and both
header reads go through `t1`: the original's one variable held the header first and the packet after. m7-tilestudy1's matching body
(`64dca57917`) had that as `u32 *p = (u32 *)mesh` with pointers to scalar members stepped across records, which the review refused
(bound-overrun).

## Forms (MJS `261206-060232-e99feb`, `261206-062458-d77799`, `261206-064153-e0785a`, `261206-065056-e66c8c` to `261206-065128-871f0d`)

The list as words (`u32 *list = PS1_KUSEG_P(u32, ...)`, `corner_word = list + 16`, the packet cursor `list + buffer * 8`, both stepped
17 words), the scratchpad words through `PS1_GET_SCRATCH_WORD`:

| form | lines |
|---|---|
| `MeshHdr *mesh` read through its members, a separate packet cursor `p` (first index read `list[16]` or `*corner_word`) | 3 (432 B) |
| the same with a local copy `MeshHdr *hdr = mesh` | 3 |
| the same, `p` declared first | 3 |
| `u32 *p = &mesh->tris` for the list address, then `p` the packet cursor | 3 |
| no `list` local: `corner_word` from the header, `p = corner_word - 16 + buffer * 8` | 11 |
| `p` initialised at its declaration, before the vertex table is read | 43 |
| parameter `u32 *mesh` reused as the packet cursor (count `*(u8 *)mesh` or `mesh[0] & 0xFF`) | MATCH |
| parameter `u32 *mesh`, `u32 *p = mesh` then `p` the packet cursor | MATCH |
| parameter `void *mesh`, `u32 *p = mesh` then `p` the packet cursor (landed) | MATCH |

The three lines of the member forms are the missing `a0` to `t1` move and its two reads: cc1 makes the move only when one variable
holds the header's address and later the packet's.

Why `void *` and not `u32 *`: a `u32 *` parameter needs the call line of `Player_draw_mesh_parts` changed (`PS1_P(u32, CUR)`), bytes
unchanged. That body is FAKEMATCH(frame-pad, edited body), and `tools/fakematch.py --check --range` then judges it and reports its
old difference from the FUNCTIONAL body it replaced (`s32 v[3]` -> `s32 pad[4]`, promoted in `c150dee7c311`), an inherited finding
that a changed body makes count (MJS `261206-064153-e0785a`). With `void *` the caller is not touched. The `u32 *` form is otherwise
equal (MATCH, functests of the function, its caller and the quads pass, devicelint clean after the next point; MJS
`261206-062458-d77799`); it is the alternative if a review prefers the typed word parameter and the caller's finding is accepted.

The entry's store: `ot[...] = PS1_A(p) & addr_mask;` matches but devicelint D17 cannot classify an `&` after a parenthesis in a
ps1-split body. `addr_mask & PS1_A(p)` is 1 line off (the `and`'s operands swap). A named local `addr = PS1_A(p)` and
`addr & addr_mask` matches (in a block or at function scope) and is lint-clean; landed at function scope.

Dead ends: without the `addr_mask` local (`PS1_A(p) & PSX_TAG_ADDR_MASK`) 12 lines, 424 B; without `len` as well 14 lines, 424 B (the
asm holds both constants in registers from before the loop). formlint: the count's `& 0xFF` is NEEDED (1 line without it).

The GTE one-statement lever (fsw1-W6, `gte_*_wait`) was already in the body; nothing to add. No permuter run was needed.
