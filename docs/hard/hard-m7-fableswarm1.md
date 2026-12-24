# m7-fableswarm1: one-off Fable promotion swarm (19 FUNCTIONAL rows, 15 promoted)

One wave of 8 Fable 5.2 medium workers (user go 2026-12-05 20:5x), each in its own worktree `~/MML1-fsw1/wN` on branch `fsw1-wN`,
all from BASE `183d07f6a8`, each with a 2.5 h box. The rows were the largest and most-tried FUNCTIONAL rows of the census at master
`65e4041ccf`. Integrated by m7-fsw1wrap1 on lane `swfix`: the seven branches with commits were merged in the order w8, w7, w3, w5, w6,
w2, w4 (no conflict); `fsw1-w1` has no commit and was not merged. 17 rows came back byte-identical; the integration returned two of
them to FUNCTIONAL (F088 on a rule, F031 on a sanitizer failure), so 15 are promoted (11 MATCHING, 4 FAKEMATCH) and 4 stay
FUNCTIONAL (F031, F075, F083, F088).
Figures are `tools/diff.py` differing lines (linked; `--nonmatching` where the row says so), all measured in MJS jobs. Active minutes
are the workers' own figures and include queue waits where a row says so.

| Row | Function | Size | Start -> best | Forms | Outcome |
| --- | --- | --- | --- | --- | --- |
| F029 | main `Tile_draw` | 1740 | 28 -> MATCH | 9 | **FAKEMATCH(ps1-split, edited body)** c648ae8e44 |
| F030 | main `Tile_draw_subdivided` | 1848 | 29 -> MATCH | 9 | **FAKEMATCH(ps1-split, edited body)** c648ae8e44 |
| F031 | main `Tile_split_quad` | 1344 | 284 -> MATCH, but the sanitizer stops its functest | 282 + 3 | FUNCTIONAL (2f08fbe599 landed it MATCHING; 69c9c7d63c took it back, [P13]; F031-Q1) |
| F038 | main `Model_split_quad` | 1344 | 13 -> MATCH | 281 + 120 + 3 | **MATCHING** 48e5c64afd |
| F039 | main `Model_draw_entry_mode1` | 2072 | 161 -> MATCH | 13 + 3 | **FAKEMATCH(frame-pad, edited body)** 6a2e97af91 |
| F041 | main `Model_split_quad_copy` | 1344 | 13 -> MATCH | F038's | **MATCHING** 48e5c64afd |
| F051 | main `Mesh_draw_textured` | 1152 | 137 -> MATCH | 11 | **MATCHING** 8ed38a3b95 (parameter retyped in e04b30a75b) |
| F054 | main `Mesh_draw_sequential_colours` | 1744 | 279 -> MATCH | 24 | **MATCHING** e7127c818b |
| F075 | main `Map_part_collide` | 9532 | 1707 -> 778 | 82 | FUNCTIONAL (no commit) |
| F081 | main `Stage_trigger_test` | 2256 | 187 -> MATCH | 57 | **FAKEMATCH(F1, edited body)** 01ee6cc041 |
| F083 | main `Contact_test_object` | 1568 | 46 -> 43 | 106 | FUNCTIONAL (no commit) |
| F085 | main `Moji_run_windows` | 1980 | 53 -> MATCH | 69 | **MATCHING** 8d3c151a60 |
| F088 | main `Moji_cmd_CE_name_entry` | 1316 | 27 -> MATCH with a dummy read; 36 without | 50 | FUNCTIONAL (1c8956a39e landed it MATCHING; 89cf0cac35 returned it, [P13]; F088-Q1) |
| F129 | st00 `Stg_watch_update` | 1216 | 103 -> MATCH | 1 | **MATCHING** 50cd123ca6 |
| F172 | st09 `Stg_watch_update` | 1216 | 103 -> MATCH | 1 | **MATCHING** 50cd123ca6 |
| F199 | st13 `Stg_watch_update` | 1216 | 103 -> MATCH | 41 | **MATCHING** 50cd123ca6 |
| F206 | st14 `Stg_watch_update` | 1216 | 103 -> MATCH | 1 | **MATCHING** 50cd123ca6 |
| F231 | st1a `Stg_watch_update` | 1216 | 103 -> MATCH | 1 | **MATCHING** 50cd123ca6 |
| F240 | st1d `Stg_watch_update` | 1216 | 103 -> MATCH | 1 | **MATCHING** 50cd123ca6 |

MJS queue waits were 7 to 40 min per job; one job sat 40 min (w7, `261205-222235-098f83`), none was lost. One job failed in a plain
`make` on a segmentation fault of `tools/build_arc.py` (w2, `261205-205436-b37bef`); the same revision built clean in the next job.

## F029 main `Tile_draw` (1740 B) and F030 main `Tile_draw_subdivided` (1848 B), worker w5: FAKEMATCH

- Start -> best: 28 (1736 / 1740 B) and 29 (1844 / 1848 B) -> MATCH, both in one commit c648ae8e44. 9 forms each, 25 active
  minutes for the pair.
- Why the record cursor of BASE could not match: cc1's loop pass keeps the source's loop variable as the one register read plainly and
  turns the other `variable + K` addresses into one reduced register based on the last of them in the loop. The original has its
  variable on a face's first corner word (list + 4) and the reduced register one word back, on the flags, read last. With a
  `TileFace *` cursor the variable is the face and the reduced register is face + 12: one instruction less, 4 B short. Only a source
  variable that stands on the first corner word gives the original's pair.
- Levers (new): **A** the face list as `u32` words, the cursor on the first corner word, the flags at word -1: MATCH (landed).
  **B** `u32 *corner = face->corner` with a container-of step back to the `TileFace`: MATCH (holds a hand cast). **C** the cursor a
  PS1 address (`u32`) of the corner words with typed reads through `PS1_KUSEG_P`: MATCH (address arithmetic with the record's offset).
  Not matching: a `u32` address of the face itself (28 / 29), a first-corner pointer set at the loop top (28 / 29), the same pointer
  set before the loop and stepped (109 / 58).
- Form landed: A, `u32 *corner = PS1_KUSEG_P(u32, ...) + TILE_FACE_CORNER_WORD`, the flags read as
  `corner[TILE_FACE_FLAGS_WORD - TILE_FACE_CORNER_WORD]`, tagged `/* PS1-layout */`; the word numbers are in `include/tiledraw.h`.
  The marker and the split macros are m7-tilestudy1's. The integration kept form A: the list is a run of words on the disc, the
  cursor is no hand cast (C1's `PS1_KUSEG_P`), the tag is C7's, and the function is FAKEMATCH, not MATCHING. B and C are the
  alternatives if a review refuses it.
- This closes the last sentence of `docs/hard/hard-m7-tilestudy1fix1.md` ("a cursor over the list as plain words ... not tried").
- Next candidate with the same lever: F045 main `Mesh_draw_gouraud_tris` (63 lines on its record cursor; its asm steps the index word
  and the packet as two cursors of one stride). Not tried.
- MJS: `261205-205610-548db1` (forms), `261205-210912-e4e78d`, `261205-213143-b36767`, `261205-214846-ec9fd3` (finish).

## F031 main `Tile_split_quad` (1344 B), worker w7: byte-identical, returned to FUNCTIONAL (sanitizer)

- Start -> best: 284 -> MATCH (2f08fbe599; naming 4ba5853a0c, layout comment 60fa1fb1a3). 282 forms + 3 full-file, 35 active minutes.
- Lever (new): the target is the instruction twin of `Model_split_quad`, so that function's statements were transplanted at the tile
  offsets through a typed view `TileSplitWork` of the scratchpad block from 0x130 (`PS1_LAYOUT` 0xBC, in the C file, reached through
  `MEMMAP_PTR(SCRATCHPAD(0x130))` with no cast): 284 -> 13; then F038's two levers: 13 -> 0.
- The view follows `SplitWork` of `Model_split_quad` in the same file ([M33] [M34]: a typed view of an area with honest fields, more
  than two of them used).
- **Integration (69c9c7d63c): taken back.** `make pc-san-test` of the finish job (MJS `261206-011834-5ea1e8`) failed on this
  function alone: `runtime error: index 86 out of bounds for type 'u32 [10]'`. The body indexes the view's `sxy[10]` and `uv[9]`
  with the bytes of the index list; the functest's random scenes put a byte up to 0x5F there one time in eight (the asm reads
  inside the scratchpad for any byte), which is an index past an inner array bound in C ([P13]). The workers' finish jobs ran
  `make pc`, not the sanitizer build, so they did not see it. The function has its BASE FUNCTIONAL body again (a raw word pointer
  at 0x150, no bound); the byte-identical body is 2f08fbe599's, with the naming of 4ba5853a0c and the tag of 60fa1fb1a3.
- **F031-Q1** (for the user): the game's own list is the fixed table copied to scratchpad 0x1D0 (indices 0..8), and the twin
  `Model_split_quad`'s functest draws its indices from 0..8 only. (a) Narrow this functest's random index to 0..8 as the twin's
  and land the body again as MATCHING; (b) keep the test and the function FUNCTIONAL; (c) look for a byte-identical form that
  indexes without a bounded array (not tried).
- MJS: `261205-205356-ef6162`, `261205-211223-ae4263`, `261205-212741-5b41f4`.
- **F031-Q1 (a) result (m7-f031chk1, 2026-12-06): MATCHING again** (d19bfd58c7 reverts 69c9c7d63c; the functest's MJS cite fixed in
  6dd671b86a). Where the indexes come from: the quad list at scratchpad 0x1D0 (16 bytes) and the triangle list at 0x1E0 (12 bytes)
  are the first 28 bytes of the 32 that `Scene_draw_step` (0x800238B4) copies there from the start of the `.sdata` object
  `D_80097C90` (68 bytes, up to 0x80097CD4; the other 36 are not copied), with
  `func_800176DC` (`jal` at 0x80023944) just before it calls `Map_window_draw` or `Map_draw_tiles`; with only `VSync(1)` between.
  The quads are `0 4 5 6 / 4 1 6 7 / 5 6 2 8 / 6 7 8 3` and the triangles `0 1 4 / 1 3 7 / 3 2 8 / 2 0 5`: the largest index is 8.
  The table is never written: its only three references in main (`Scene_view_draw` 0x80023864, `Scene_draw_step` 0x80023938 and
  0x80023BAC) take its address for a copy (to 0x1D0 or 0x120). The tile draw has one entry: `Map_draw_tiles` and `Map_window_draw`
  are called only by `Scene_draw_step`, `Tile_split_quad` only by `Tile_draw_subdivided`, and that only by `Map_draw_queued_tiles`.
  The 14 functions reachable from the two map draws (Map_cell_cull, Map_draw_queued_tiles, Map_draw_tiles, Map_scan_columns,
  Map_scan_rows, Map_window_draw, Memory_clear_mask_bits, Tile_draw, Tile_draw_by_depth, Tile_draw_subdivided, Tile_split_quad,
  rcos, rsin, sin_1) make no `jalr` and no store to scratchpad 0x1D0..0x1EF. The only stores there in all of main are in the
  `Model_draw_*` mode 0/2/3 functions and `Actor_anim_decode_frames`, none of them reachable from the map draw. So the game feeds
  indexes 0..8 only, inside `TileSplitWork`'s `sxy[10]` and `uv[9]`; the functest's 0x5F bytes were a test artefact. Its random
  index rows now draw 0..8, as `Model_split_quad`'s do; the asm model keeps its own bound.
  Method: a linked-ELF scan (`main.elf` disassembly: call graph by `jal`, `lui`/`$gp` address tracking for stores and table
  references), MJS `261206-094513-ca4a61` (make check at BASE + the table bytes) and `261206-100839-351667` (the scan);
  `261206-100530-b4295d` and `261206-100737-4da0a0` were the script's first two tries (alias labels, then `LM` line labels, broke
  the function bounds) and are not evidence.

## F038 main `Model_split_quad` (1344 B) and F041 main `Model_split_quad_copy` (1344 B), worker w7: MATCHING

- Start -> best: 13 -> MATCH for both (48e5c64afd; the two functions are textually equal but for the name). 281 + 120 forms + 3
  full-file, 45 + 10 active minutes.
- Lever 1 (new): a cc1 `-da` `.lreg` dump showed the u/v register pair is set by local-alloc's quantity priority. The texture
  midpoints are stored in address order (AB u, v; AC; DB; DC; the centre last), each from the bytes it averages, through a byte
  pointer set by a statement (as a declaration initialiser: 32 lines).
- Lever 2 (new): the triangle loop's cursor step with a block-local address (`u32 tri = cursor; cursor = tri + 0x20; last = tri;`);
  the function-scope local used again gives 10 lines. This replaces the add-then-subtract spelling, so no ruling is needed.
- Plain C: no marker, no cast view, no raw address, no prototype change. The first finish job's extentlint had 30 hits on the `uv[N]`
  statements; 60fa1fb1a3 tags the texture byte run `/* PS1-layout */`.
- MJS: `261205-205356-ef6162`, `261205-205748-d60912`, `261205-211223-ae4263`, `261205-212220-2ba084`, `261205-212741-5b41f4`;
  finish `261205-213128-6143e2`, `261205-222235-098f83`.

## F039 main `Model_draw_entry_mode1` (2072 B), worker w3: FAKEMATCH

- Start -> best: 161 -> MATCH in the linked build (6a2e97af91; NEEDED comment cbf226671f). 13 `--nonmatching` forms + 3 linked, 35
  active minutes.
- Lever (new): the port of `Model_draw_entry_mode2`'s FAKEMATCH body of m7-fablepass9: the header words reused (`w1` face word ->
  clut word -> link mask, `w0` colour word -> tag), `gte_ldv3`, `gte_swc2_sxy3_at`, the frame pad `pad[2]`, the early skip as
  `continue` with a second copy of the step, `PS1_SLLV` / `PS1_SRAV`. The two `head == 1` guards of the FUNCTIONAL body became
  `PC_HOOK(model_chain_no_head, head)` sites (as plain tests they were PS1 code the asm does not have). Mode1's own parts are BASE's.
- Controls: `goto next` for the early skip 39, no pad 79, `head = PS1_A(slot)` 29.
- Class: frame-pad ([P3]), the device and marker of mode0 / mode2 (`pad[0..1]`, the two frame words `Model_split_quad` has live).
- **`--nonmatching` overcounts `j`-heavy rows:** the byte-exact form counted 13 lines there, all `j` targets of a scratch object
  whose earlier functions have other sizes. A row measured only with `--nonmatching` and full of `j` may be nearer than its figure:
  check it in the linked build.
- The integration added mode1 to the comments of `pc_hook_model_chain_no_head` (a29db71171).
- MJS: `261205-210451-b76244` (forms), `261205-211253-06d7a1` (linked MATCH x3); finish `261205-211756-a8e9f6`,
  `261205-215441-be4477`, `261205-222312-b5842a`.

## F051 main `Mesh_draw_textured` (1152 B), worker w3: MATCHING

- Start -> best: 137 -> MATCH (8ed38a3b95; naming bb83cc4caa). 11 forms (10 MATCH, 1 control at 2 lines), 30 active minutes.
- Lever (new): the matched sibling `Mesh_draw_colour_attributes`' form carried over whole: the tag length byte, the link mask and
  the scratchpad vertex buffer as locals set at their declarations; the head read in the asm's order (count, face list, colour word,
  vertex table, attribute word); ONE `MeshFace *` for the face (the BASE body's separate index pointer kept the second induction
  register apart); `gte_ldv3` / `gte_ldv0` one statement each; the cull leaves by `continue` of a `for`. Only the control with the
  attribute word read ahead of the vertex table differed.
- Integration (e04b30a75b): the swarm body kept a `u8 *mesh` parameter and read the head as `((MeshList *)mesh)->...`, a hand cast
  view. The parameter is now `MeshList *mesh`; `Model_draw_placed`'s two call lines pass `PS1_P(MeshList, ...)` and the functest
  declares the same prototype. Pointer types only, PS1 bytes unchanged.
- MJS: `261205-205509-cb6b7c` (forms), `261205-210451-b76244` (linked MATCH); finish as F039.

## F054 main `Mesh_draw_sequential_colours` (1744 B), worker w6: MATCHING

- Start -> best: 279 -> 14 -> MATCH (e7127c818b; naming f2c53d9fcb). 24 forms, 45 active minutes.
- Lever 1: the transplant of the MATCHING same-file sibling `Mesh_draw_indexed_colours` (typed `MeshList` / `MeshFace` /
  `MeshPacket`, the code word in a local, `shade` reused as the colour temp, the colour cursor stepped once at the loop end):
  279 -> 14 (a `u32 *` cursor 24 to 26, per-read increments 139).
- Lever 2 (new, general for the mesh-draw family), **the GTE one-statement-with-nops lever:** the last 14 lines were two loop
  pseudos trading registers. A cc1 `-da` read gave global-alloc's priority of the 0xFF0000 constant as 2463 against the colour
  cursor's 2462, decided by live length in insns. Each GTE command written as ONE statement with its nops (`gte_X_wait()`, one insn
  to cc1, where `gte_ld_wait(); gte_X();` is two) shortens the lives and flips the order: MATCH with at least 3 of the 4 in the quad
  loop. When only two loop pseudos trade registers, count the GTE asm statements before trying anything else.
- `include/gte.h` gains `gte_rtps_wait` and `gte_avsz4_wait` beside the three existing `gte_*_wait` macros. They are built from
  `gte_cmd_wait` with the command words of `gte_rtps` / `gte_avsz4`, so all three arms (PS1, PC, M2CTX / PERMUTER) come from that
  macro: the GTE portability rule holds.
- MJS: `261205-211102-b5b61f`, `261205-211717-ef51d7`, `261205-212814-aa268d` (MATCH); finish `261205-215059-1de732`,
  `261205-222407-c4b2b4`.

## F075 main `Map_part_collide` (9532 B asm; census 9876), worker w1: stays FUNCTIONAL

- Start -> best: 1707 -> **778** (form `all16-1`, 9536 / 9532 B, score 15020; earlier best 904, astrafar5). Cleanest structure:
  form `D5-LO`, 830 lines, 9452 B, score 10880, no spills. 82 forms in 10 batches, 115 active minutes. Nothing landed (the brief:
  never land a partial body); the tree of `fsw1-w1` is BASE.
- Levers, in the order found (figure = best lines once added):
  - [L1] the goto form in the asm's block order, `type = 4..7; goto wall_yz / wall_xy` (956);
  - [L2] a typed 8-byte point view of the scratchpad points 0xC0 / 0xF0 / 0xF8: offset-0 fields get the shared address register,
    other fields stay absolute (in L1);
  - [L3] top order: `lo` / `hi` first, then the box loads, the `base` / `yb` / `ya` copies last (941);
  - [L4] per-case block-scoped locals (881; function-level locals 953);
  - [L5] an `s32 pad[40]` frame (877);
  - [L6] diagonal cases: all four loads first into temps, then `lim`, the `ze` copy, `t`, the `xe` copy (865);
  - [L7] `s16 xe, ze` edge copies: the slope cases get the target's load and late copy (834);
  - [L8] `ret = 1` between the `y + 1` temp and its store (833); cases D / E arm 0 load the subtrahend first and set `flag` before
    `lim` (830);
  - [L9] `s16` load temps too: all 16 diagonal copies appear and the size is within 4 B (778), but 8 pseudos lose their register
    (frame 0x168).
- Batches (best of each): `261205-210447-38c816` 956; `261205-211931-fe9e89` 941; `261205-212533-859247` 877;
  `261205-213331-c9b371` 877; `261205-215127-885d7e` 862; `261205-220141-6b7331` 834; `261205-220629-899bc3` 833;
  `261205-221125-431db5` 830; `261205-221421-4f4925` 778; `261205-221854-392d46` 813. `261205-211432-9894ca` was a script error and
  `261205-220128-a35b0b` was cancelled while queued (3 variants did not compile).
- What the measurements say: the control structure is right. Outside the prologue, the 0x1C-0x1F tail and the 8 diagonal cases,
  every remaining line is register-only (591 lines).
  - Open 1, the type prologue. The target masks the type to a byte, copies it, then masks the original again to a halfword and
    switches on that; the copy is tested unmasked later. Ten spellings (`type &= 0xFF` with a `u32` or `u16` prototype, `(u8)type`,
    copies in both orders, a switch on `(u16)type`) give the byte mask with no copy, or the copy without the second mask. While the
    argument register does not hold the masked value across the box loads, seven locals land one register off. This one idiom
    probably carries most of the 591 register-only lines.
  - Open 2, the callee-saved count. The target uses four saved registers. Every `s32` form saves a fifth for `ret` and a sixth
    without using it; `all16-1` has `ret` in the fourth but still saves a fifth unused.
  - Open 3, the diagonal copies. With `s32` temps the copies fold away; with `s16` temps and copies (L9) they stay, but the temps
    lose their registers and are reloaded from their scratchpad home in another order.
  - Open 4: the 0x1C-0x1F tail is cross-jumped into the diagonal-wall tail in our build; the target keeps both copies.
  - Not a lever: function-level locals for everything (953), function-level diagonal temps (858, the tails merge), an explicit slope
    temp (865), the `xe` copy after the `if` (same code), four diagonal statement orders (same code).
- Rules for a landing form: L2's `MapWorkPoint` view over the scratchpad points follows the file's own `CLIP_WORK` (`MapClipWork`);
  the scalar scratchpad macros of the form should get names in `include/mapcoll.h`. The frame needs a pad, so
  FAKEMATCH(frame-pad, [P3]) at best.
- Next pass: start from the body below. First solve Open 1 with a `-da` dump of the first block (which pseudo is canonical after
  cse for the masked type), then Open 3 (which locals are `s16`), then recount the saved registers. The functest
  `src/pc/functest/Map_part_collide.c` was not run on any form. `D5-LO` differs from the body below in three places only: the
  per-case declaration is `... p1, p2; s16 xe, ze;` (no `e1` / `e2`), the diagonal cases use `p1` / `p2` where the body has `e1` /
  `e2`, and the type prologue is `sw = type & 0xFF; type &= 0xFF;` with `u16 sw` and `switch (sw)`.

<details>
<summary>Best body by diff lines: form all16-1 (778 lines, 9536 vs 9532 B), replaces the whole FUNCTIONAL block of Map_part_collide in src/main/collide_moji_hud.c</summary>

```c

/* the probe point and the two corners of the cut box in the collision workspace (include/mapcoll.h: MAPCOLL_SP_POINT, the box at 0xF0 and 0xF8) */
typedef struct {
    s16 x, y, z, pad;
} MapWorkPoint;
PS1_LAYOUT(MapWorkPoint, 8);

s32 Map_edge_move(s16 *pos, s16 *pos2, s32 flags);
s32 Map_wall_resolve_yz(s16 *pos, s16 *dst, s32 edge_sel);
s32 Map_wall_resolve_xy(s16 *pos, s16 *dst, s32 edge_sel);
s32 Map_wall_resolve_diagonal(s16 *pos, s32 mode);
s32 Map_wall_resolve_corner(s16 *pos, s32 mode);

#define SPAD16(off) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD16S(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD8S(off) (*(s8 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPADP(off) ((s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define W_POS ((MapWorkPoint *)MEMMAP_PTR(SCRATCHPAD(MAPCOLL_SP_POINT)))
#define W_MIN ((MapWorkPoint *)MEMMAP_PTR(SCRATCHPAD(0xF0)))
#define W_MAX ((MapWorkPoint *)MEMMAP_PTR(SCRATCHPAD(0xF8)))
#define W_ABS(x) ((x) < 0 ? -(x) : (x))
s32 Map_part_collide(s16 *box, u32 type, s32 res) {
    s32 x0, x1, z0, z1, ya, yb, lo, hi, base;
    s32 y = 0;
    s32 flag = 0;
    s32 ret = 0;
    s32 lim, r;
    s32 cy;
    s32 pad[40];
    type &= 0xFF;
    lo = box[4] - SPAD16S(0x12E);
    hi = box[5] - SPAD16S(0x12C);
    x0 = box[0];
    x1 = box[1];
    z0 = box[2];
    z1 = box[3];
    base = box[4];
    yb = box[5];
    ya = base;
    switch ((u16)type) {
    case 0x00:
    case 0x20:
    case 0x30:
    case 0x40:
    case 0x50:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        return lo < cy && cy < hi;
    }
    case 0x01:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            if (SPAD8S(0xF6) == 0 && cy - lo < 8 && SPAD8S(0xFF) == 0) {
                W_POS->y = lo;
                SPAD16(0xF6) = 0x100;
                goto clear;
            }
            r = Map_edge_move(&W_POS->x, SPADP(0xC8), 1);
            goto after;
        }
        break;
    }
    case 0x02:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            r = Map_edge_move(&W_POS->x, SPADP(0xC8), 0);
            goto after;
        }
        break;
    }
    case 0x03:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            if (SPAD16S(0xD2) >= 0 || SPAD8S(0xF6) == 0) {
                W_POS->y = lo;
                goto set_f6;
            }
            if (Map_edge_move(&W_POS->x, SPADP(0xC8), 3) != 0) {
                SPAD16(0x106) = 0;
                SPAD16(0x108) = 0;
                SPAD16(0x10A) = 0;
            }
        }
        break;
    }
    case 0x0F:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            W_POS->y = hi;
            goto clear;
        }
        break;
    }
    case 0x04:
    case 0x05:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
wall_yz:
            r = Map_wall_resolve_yz(&W_POS->x, SPADP(0xC8), type - 4);
            goto after_wall;
        }
        break;
    }
    case 0x06:
    case 0x07:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
wall_xy:
            r = Map_wall_resolve_xy(&W_POS->x, SPADP(0xC8), type - 6);
after_wall:
            if (r != 0) {
                if (SPAD16S(0xD2) >= 0) {
                    SPAD16(0xF6) = 0x100;
                }
                SPAD16(0x108) = 0;
            }
            SPAD16(0x106) = 0;
            SPAD16(0x10A) = 0;
        }
        break;
    }
    case 0x1C:
    case 0x1D:
    case 0x1E:
    case 0x1F:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            r = Map_wall_resolve_corner(&W_POS->x, type - 0x1C);
after:
            if (r != 0) {
                if (SPAD16S(0xD2) >= 0) {
set_f6:
                    SPAD16(0xF6) = 0x100;
                }
                goto clear;
            }
        }
        break;
    }
    case 0x21:
    case 0x22:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            p1 = (SPAD16S(0x126) + W_ABS(SPAD16S(0xD8))) * (x1 - x0);
            p2 = (W_ABS(SPAD16S(0xDC)) - SPAD16S(0x128)) * (z1 - z0);
            if (p2 < p1 && (SPAD8S(0xFF) & 1)) {
                type = 4;
                goto wall_yz;
            }
            if (p1 < p2 && (SPAD8S(0xFF) & 8)) {
                type = 6;
                goto wall_xy;
            }
            goto diag;
        }
        break;
    }
    case 0x31:
    case 0x32:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            p1 = (W_ABS(SPAD16S(0xD8)) - SPAD16S(0x124)) * (x1 - x0);
            p2 = (W_ABS(SPAD16S(0xDC)) - SPAD16S(0x128)) * (z1 - z0);
            if (p2 < p1 && (SPAD8S(0xFF) & 2)) {
                type = 4;
                goto wall_yz;
            }
            if (p1 < p2 && (SPAD8S(0xFF) & 8)) {
                type = 7;
                goto wall_xy;
            }
            goto diag;
        }
        break;
    }
    case 0x41:
    case 0x42:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            p1 = (SPAD16S(0x126) + W_ABS(SPAD16S(0xD8))) * (x1 - x0);
            p2 = (SPAD16S(0x12A) + W_ABS(SPAD16S(0xDC))) * (z1 - z0);
            if (p2 < p1 && (SPAD8S(0xFF) & 1)) {
                type = 5;
                goto wall_yz;
            }
            if (p1 < p2 && (SPAD8S(0xFF) & 4)) {
                type = 6;
                goto wall_xy;
            }
            goto diag;
        }
        break;
    }
    case 0x51:
    case 0x52:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            p1 = (SPAD16S(0x126) + W_ABS(SPAD16S(0xD8))) * (x1 - x0);
            p2 = (W_ABS(SPAD16S(0xDC)) - SPAD16S(0x128)) * (z1 - z0);
            if (p2 < p1 && (SPAD8S(0xFF) & 2)) {
                type = 5;
                goto wall_yz;
            }
            if (p1 < p2 && (SPAD8S(0xFF) & 4)) {
                type = 7;
                goto wall_xy;
            }
            goto diag;
        }
        break;
    }
    case 0x23:
    case 0x33:
    case 0x43:
    case 0x53:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        cy = W_POS->y;
        if (lo < cy && cy < hi) {
            ret = 1;
            W_MIN->y = lo;
            W_MAX->y = hi;
            if (SPAD16S(0xD2) < 0) {
                goto diag;
            }
            W_POS->y = lo;
            SPAD16(0xF6) = 0x100;
        }
        break;
    }
    case 0x08:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 8) && W_POS->y - lo < 0x20) {
            goto step;
        }
        base -= (yb - base) * (SPAD16S(0x12A) - SPAD16S(0x128)) / (z1 - z0);
        c = W_POS->z;
        y = base + (yb - base) * (z1 - c) / (z1 - z0);
        lim = c - W_MIN->z;
        xe = W_MIN->z;
        if (y < ya) {
            y = ya;
        }
        n = (z1 - z0) * (yb - W_POS->y) / (yb - base);
        if (n > 0) {
            W_MIN->z = xe + n;
        }
        flag = 0x20;
        goto finish;
    }
    case 0x09:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 4) && W_POS->y - lo < 0x20) {
            goto step;
        }
        base -= (yb - base) * (SPAD16S(0x12A) - SPAD16S(0x128)) / (z1 - z0);
        c = W_POS->z;
        y = base + (yb - base) * (c - z0) / (z1 - z0);
        lim = W_MAX->z - c;
        xe = W_MAX->z;
        if (y < ya) {
            y = ya;
        }
        n = (z1 - z0) * (yb - W_POS->y) / (yb - base);
        if (n > 0) {
            W_MAX->z = xe - n;
        }
        flag = 0x20;
        goto finish;
    }
    case 0x0A:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 1) && W_POS->y - lo < 0x20) {
            goto step;
        }
        base -= (yb - base) * (SPAD16S(0x126) - SPAD16S(0x124)) / (x1 - x0);
        c = W_POS->x;
        y = base + (yb - base) * (c - x0) / (x1 - x0);
        lim = W_MAX->x - c;
        xe = W_MAX->x;
        if (y < ya) {
            y = ya;
        }
        n = (x1 - x0) * (yb - W_POS->y) / (yb - base);
        if (n > 0) {
            W_MAX->x = xe - n;
        }
        flag = 0x10;
        goto finish;
    }
    case 0x0B:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 2) && W_POS->y - lo < 0x20) {
            goto step;
        }
        base -= (yb - base) * (SPAD16S(0x126) - SPAD16S(0x124)) / (x1 - x0);
        c = W_POS->x;
        y = base + (yb - base) * (x1 - c) / (x1 - x0);
        lim = c - W_MIN->x;
        xe = W_MIN->x;
        if (y < ya) {
            y = ya;
        }
        n = (x1 - x0) * (yb - W_POS->y) / (yb - base);
        if (n > 0) {
            W_MIN->x = xe + n;
        }
        flag = 0x10;
        goto finish;
    }
    case 0x0C:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        q = (yb - base) * (SPAD16S(0x12A) - SPAD16S(0x128)) / (z1 - z0);
        c = W_POS->z;
        base += base - yb - q;
        if (c < z0 + (z1 - z0) / 2) {
            y = base + (yb - base) * (z1 - c) / (z1 - z0);
            if (y < ya) {
                y = ya;
            }
            n = (z1 - z0) * (yb - W_POS->y) / (yb - base);
            if (n > 0) {
                W_MIN->z += n;
            }
            lim = c - W_MIN->z;
        } else {
            y = base + (yb - base) * (c - z0) / (z1 - z0);
            if (y < ya) {
                y = ya;
            }
            n = (z1 - z0) * (yb - W_POS->y) / (yb - base);
            if (n > 0) {
                W_MAX->z -= n;
            }
            lim = W_MAX->z - c;
        }
        flag = 0x20;
        goto finish;
    }
    case 0x0D:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        q = (yb - base) * (SPAD16S(0x126) - SPAD16S(0x124)) / (x1 - x0);
        base += base - yb - q;
        if (x0 + (x1 - x0) / 2 < W_POS->x) {
            y = base + (yb - base) * (W_POS->x - x0) / (x1 - x0);
            if (y < ya) {
                y = ya;
            }
            n = (x1 - x0) * (yb - W_POS->y) / (yb - base);
            if (n > 0) {
                W_MAX->x -= n;
            }
            cx = W_POS->x;
            lim = W_MAX->x - cx;
        } else {
            y = base + (yb - base) * (x1 - W_POS->x) / (x1 - x0);
            if (y < ya) {
                y = ya;
            }
            n = (x1 - x0) * (yb - W_POS->y) / (yb - base);
            if (n > 0) {
                W_MIN->x += n;
            }
            lim = W_POS->x - W_MIN->x;
        }
        flag = 0x10;
        goto finish;
    }
    case 0x0E:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        c = W_POS->z;
        w = x1 - x0;
        s = c - z0;
        d = z1 - z0;
        p1 = s * w / d;
        rr = z1 - c;
        p2 = rr * w / d;
        cx = W_POS->x;
        base += base - yb;
        lim = (cx < x0 + p1) << 1;
        if (cx < x0 + p2) {
            lim |= 1;
        }
        switch (lim) {
        case 0:
            q = (yb - base) * (cx - x0) / w;
            n = w * (yb - W_POS->y) / (yb - base);
            y = base + q;
            if (n > 0) {
                W_MAX->x -= n;
            }
            t = W_POS->z;
            n = W_MAX->x;
            flag = 0x10;
            lim = n - t;
            break;
        case 1:
            q = (yb - base) * rr / d;
            n = d * (yb - W_POS->y) / (yb - base);
            y = base + q;
            if (n > 0) {
                W_MIN->z += n;
            }
            lim = c - W_MIN->z;
            flag = 0x20;
            break;
        case 2:
            q = (yb - base) * s / d;
            n = d * (yb - W_POS->y) / (yb - base);
            y = base + q;
            if (n > 0) {
                W_MAX->z -= n;
            }
            lim = c + W_MAX->z;
            flag = 0x20;
            break;
        case 3:
            q = (yb - base) * (x1 - cx) / w;
            n = w * (yb - W_POS->y) / (yb - base);
            y = base + q;
            if (n > 0) {
                W_MIN->x += n;
            }
            lim = W_POS->x - W_MIN->x;
            flag = 0x10;
            break;
        }
        goto finish;
    }
    case 0x10:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        base += (yb - base) * (SPAD16S(0x12A) - SPAD16S(0x128)) / (z1 - z0);
        y = base + (yb - base) * (z1 - W_POS->z) / (z1 - z0);
        if (yb < y) {
            y = yb;
        }
        goto ramp_end;
    }
    case 0x11:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        base += (yb - base) * (SPAD16S(0x12A) - SPAD16S(0x128)) / (z1 - z0);
        y = base + (yb - base) * (W_POS->z - z0) / (z1 - z0);
        if (yb < y) {
            y = yb;
        }
        goto ramp_end;
    }
    case 0x12:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        base += (yb - base) * (SPAD16S(0x126) - SPAD16S(0x124)) / (x1 - x0);
        y = base + (yb - base) * (W_POS->x - x0) / (x1 - x0);
        if (yb < y) {
            y = yb;
        }
        goto ramp_end;
    }
    case 0x13:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        base += (yb - base) * (SPAD16S(0x126) - SPAD16S(0x124)) / (x1 - x0);
        y = base + (yb - base) * (x1 - W_POS->x) / (x1 - x0);
        if (yb < y) {
            y = yb;
        }
        goto ramp_end;
    }
    case 0x18:
    case 0x24:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 9) && W_POS->y - lo < 0x20) {
            goto step;
        }
        e1 = W_MAX->x;
        cx = W_POS->x;
        e2 = W_MIN->z;
        cz = W_POS->z;
        lim = e1 - cx;
        ze = e2;
        t = cz - e2;
        xe = e1;
        if (t < lim) {
            lim = t;
        }
        h = yb - base;
        y = base + h * ((cx - x0) + (z1 - cz)) / (x1 - x0);
        if ((u16)type == 0x18) {
            flag = 0x30;
            goto finish;
        }
        dy = yb - W_POS->y;
        n = (x1 - x0) * dy / h;
        if (n > 0) {
            W_MAX->x = xe - n;
        }
        n = (z1 - z0) * dy / h;
        if (n > 0) {
            W_MIN->z = ze + n;
        }
        flag = 0x30;
        goto finish;
    }
    case 0x25:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 6) && W_POS->y - lo < 0x20) {
            goto step;
        }
        e1 = W_MAX->x;
        cx = W_POS->x;
        e2 = W_MIN->z;
        cz = W_POS->z;
        lim = e1 - cx;
        ze = e2;
        t = cz - e2;
        xe = e1;
        if (t < lim) {
            lim = t;
        }
        h = yb - base;
        q = h * ((cx - x0) + (z1 - cz)) / (x1 - x0);
        dy = yb - W_POS->y;
        n = (x1 - x0) * dy / h;
        y = yb - q;
        if (n > 0) {
            W_MAX->x = xe - n;
        }
        n = (z1 - z0) * dy / h;
        if (n > 0) {
            W_MIN->z = ze + n;
        }
        flag = 0x30;
        goto finish;
    }
    case 0x19:
    case 0x34:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 10) && W_POS->y - lo < 0x20) {
            goto step;
        }
        cx = W_POS->x;
        e1 = W_MIN->x;
        e2 = W_MIN->z;
        cz = W_POS->z;
        lim = cx - e1;
        ze = e2;
        t = cz - e2;
        xe = e1;
        if (t < lim) {
            lim = t;
        }
        h = yb - base;
        y = base + h * ((x1 - cx) + (z1 - cz)) / (x1 - x0);
        if ((u16)type == 0x19) {
            flag = 0x30;
            goto finish;
        }
        dy = yb - W_POS->y;
        n = (x1 - x0) * dy / h;
        if (n > 0) {
            W_MIN->x = xe + n;
        }
        n = (z1 - z0) * dy / h;
        if (n > 0) {
            W_MIN->z = ze + n;
        }
        flag = 0x30;
        goto finish;
    }
    case 0x35:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 5) && W_POS->y - lo < 0x20) {
            goto step;
        }
        cx = W_POS->x;
        e1 = W_MIN->x;
        e2 = W_MIN->z;
        cz = W_POS->z;
        lim = cx - e1;
        ze = e2;
        t = cz - e2;
        xe = e1;
        if (t < lim) {
            lim = t;
        }
        h = yb - base;
        q = h * ((x1 - cx) + (z1 - cz)) / (x1 - x0);
        dy = yb - W_POS->y;
        n = (x1 - x0) * dy / h;
        y = yb - q;
        if (n > 0) {
            W_MIN->x = xe + n;
        }
        n = (z1 - z0) * dy / h;
        if (n > 0) {
            W_MIN->z = ze + n;
        }
        flag = 0x30;
        goto finish;
    }
    case 0x1A:
    case 0x44:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 5) && W_POS->y - lo < 0x20) {
            goto step;
        }
        e1 = W_MAX->x;
        cx = W_POS->x;
        e2 = W_MAX->z;
        cz = W_POS->z;
        lim = e1 - cx;
        ze = e2;
        t = e2 - cz;
        xe = e1;
        if (t < lim) {
            lim = t;
        }
        h = yb - base;
        y = base + h * ((cx - x0) + (cz - z0)) / (x1 - x0);
        if ((u16)type == 0x1A) {
            flag = 0x30;
            goto finish;
        }
        dy = yb - W_POS->y;
        n = (x1 - x0) * dy / h;
        if (n > 0) {
            W_MAX->x = xe - n;
        }
        n = (z1 - z0) * dy / h;
        if (n > 0) {
            W_MAX->z = ze - n;
        }
        flag = 0x30;
        goto finish;
    }
    case 0x45:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 10) && W_POS->y - lo < 0x20) {
            goto step;
        }
        e1 = W_MAX->x;
        cx = W_POS->x;
        e2 = W_MAX->z;
        cz = W_POS->z;
        lim = e1 - cx;
        ze = e2;
        t = e2 - cz;
        xe = e1;
        if (t < lim) {
            lim = t;
        }
        h = yb - base;
        q = h * ((cx - x0) + (cz - z0)) / (x1 - x0);
        dy = yb - W_POS->y;
        n = (x1 - x0) * dy / h;
        y = yb - q;
        if (n > 0) {
            W_MAX->x = xe - n;
        }
        n = (z1 - z0) * dy / h;
        if (n > 0) {
            W_MAX->z = ze - n;
        }
        flag = 0x30;
        goto finish;
    }
    case 0x1B:
    case 0x54:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 6) && W_POS->y - lo < 0x20) {
            goto step;
        }
        cx = W_POS->x;
        e1 = W_MIN->x;
        e2 = W_MAX->z;
        cz = W_POS->z;
        lim = cx - e1;
        ze = e2;
        t = e2 - cz;
        xe = e1;
        if (t < lim) {
            lim = t;
        }
        h = yb - base;
        y = base + h * ((x1 - cx) + (cz - z0)) / (x1 - x0);
        if ((u16)type == 0x1B) {
            flag = 0x30;
            goto finish;
        }
        dy = yb - W_POS->y;
        n = (x1 - x0) * dy / h;
        if (n > 0) {
            W_MIN->x = xe + n;
        }
        n = (z1 - z0) * dy / h;
        if (n > 0) {
            W_MAX->z = ze - n;
        }
        flag = 0x30;
        goto finish;
    }
    case 0x55:
    {
        s32 cy, q, n, c, cx, cz, t, h, dy, w, s, rr, d, p1, p2; s16 xe, ze; s16 e1, e2;
        if (SPAD8S(0xF6) == 0 && (SPAD8S(0xFF) & 9) && W_POS->y - lo < 0x20) {
            goto step;
        }
        cx = W_POS->x;
        e1 = W_MIN->x;
        e2 = W_MAX->z;
        cz = W_POS->z;
        lim = cx - e1;
        ze = e2;
        t = e2 - cz;
        xe = e1;
        if (t < lim) {
            lim = t;
        }
        h = yb - base;
        q = h * ((x1 - cx) + (cz - z0)) / (x1 - x0);
        dy = yb - W_POS->y;
        n = (x1 - x0) * dy / h;
        y = yb - q;
        if (n > 0) {
            W_MIN->x = xe + n;
        }
        n = (z1 - z0) * dy / h;
        if (n > 0) {
            W_MAX->z = ze - n;
        }
        flag = 0x30;
        goto finish;
    }
    }
    goto done;
step:
    cy = W_POS->y;
    if (lo < cy && cy < hi) {
        W_POS->y = lo;
        SPAD16(0x108) = 0;
        SPAD8S(0xFF) = 0x20;
        SPAD16(0x106) = SPAD16(0x112);
        SPAD16(0x10A) = SPAD16(0x116);
        ret = 1;
    }
    goto done;
diag:
    if (Map_wall_resolve_diagonal(&W_POS->x, (type >> 4) - 2) != 0) {
        if (SPAD16S(0xD2) >= 0) {
            SPAD16(0xF6) = 0x100;
        }
        goto clear;
    }
    goto done;
finish:
    y -= SPAD16S(0x12E);
    cy = W_POS->y;
    if (y < cy && cy < hi) {
        ret = 1;
        if (SPAD8S(0xF6) == 0 && cy - y < 0x20 && cy - lo < lim) {
            W_POS->y = y;
            SPAD16(0x108) = 0;
            goto done;
        }
        W_MIN->y = y;
        W_MAX->y = hi;
        if (Map_edge_move(&W_POS->x, SPADP(0xC8), flag | 0x43) != 0) {
            SPAD16(0x106) = 0;
            SPAD16(0x108) = 0;
            SPAD16(0x10A) = 0;
        }
        if (SPAD16S(0xD2) >= 0) {
            SPAD16(0xF6) = 0x100;
        }
    }
    goto done;
ramp_end:
    y -= SPAD16S(0x12C);
    cy = W_POS->y;
    if (lo < cy && cy < y) {
        {
            s32 y1 = y + 1;
            ret = 1;
            W_POS->y = y1;
        }
clear:
        SPAD16(0x106) = 0;
        SPAD16(0x108) = 0;
        SPAD16(0x10A) = 0;
    }
done:
    return ret;
}
#undef SPAD16
#undef SPAD16S
#undef SPAD8S
#undef SPADP
#undef W_POS
#undef W_MIN
#undef W_MAX
#undef W_ABS
```

</details>

## F081 main `Stage_trigger_test` (2256 B), worker w2: FAKEMATCH

- Start -> best: 187 (BASE body) -> 10 (the astrafar3b seed, score 55) -> MATCH (01ee6cc041; marker on one line 37541de196).
  57 results (45 new forms), about 150 active minutes, about 80 of them queue waits.
- Lever 1: a cc1 `-da` read of the 10-line form (`.lreg` / `.greg`). The rest was one global-alloc order: the hit's z (8 uses over
  27 insns, priority 8888) ahead of the entry cursor (13 over 45, 8666); the original has the cursor first.
- Lever 2 (new, general), **loop-depth weighting:** `cc1 -dl` and the `.lreg` lines "Register N used U times across L insns" give
  global-alloc's priority, floor(log2 U) * U / L, and flow weighs every use by its loop depth. A register-order rest between a loop
  cursor and loop-local values that survives every type and order form can be a loop-depth difference. One loop note more around
  case 3's `for` gives 12 / 27 = 13333 for z and 20 / 45 = 17777 for the cursor: `do { for ... } while (0);`,
  `while (1) { for ...; break; }` and `for (;;) { for ...; break; }` all MATCH; around the whole switch 252 lines.
- Not levers: the type of `q` (5 forms), the angle mask and cast (10), the hit locals' scope, order, width and assign site (12): the
  priorities never move, or the code grows.
- Minimality: each astrafar3b change taken back alone and together still matches. The landed body is BASE's with `u32 par`, the
  hit's x and z read in place and the one-statement `do { for (...) {...} } while (0);` around case 3's entry loop.
- Class F1 ([P3]: a one-statement `do { S; } while (0);`). Not MATCHING: no plain form was found that nests the loop one level
  deeper for an honest reason ([M1]). The 12-05 20:4x ruling "W2 keep FUNCTIONAL" is about opusswarm2's rows F116 / F118, not this row.
- MJS: `261205-205436-b37bef` (failed in `make`), `261205-210015-58c2b6`, `261205-210917-6db4eb`, `261205-211547-b85f6a`,
  `261205-212302-b11a39`, `261205-212802-e39dce`, `261205-213346-94b717`, `261205-215205-dd2dc9` (cancelled); finish
  `261205-222006-09e2be`, `261205-225416-79fa8d`, `261205-232856-06cc1f`.

## F083 main `Contact_test_object` (1568 B), worker w6: stays FUNCTIONAL

- Start -> best: 46 -> 43 (score 334 -> 281), not landed. 106 forms, 77 active minutes.
- Lever 1: the `u32` parameters converted at each use (`PS1_P(u8, obj)`, `PS1_P(u8, target)`) instead of two pointer locals: the
  prologue's three parameter copies come in the original's order, 43 lines, every one a stack offset.
- **Frame analysis:** our frame is 0xF0, the original's 0xF8. A cc1 `.combine` / `.greg` read shows our one unused slot is the hold
  block's dead pseudo (the mode byte loaded narrow, sign-extended for the test, kept for the byte store: combine splits it and
  leaves a bare `use`). The original has 16 unused bytes, so more such pseudos or an unused local.
- Looked for a second site, none found: `+=` and plain forms of the three release stores; an `s16` read-modify-write of +0x44 /
  +0x46 / +0x48; `s8 mode`; `(s8)` casts at each byte test; 12 spellings of the release's second arm in `u16` and `s16`; the scratch
  bytes saved or stored as `s8` or `u8`; the hold's store orders (51, 45); a used cast local on the direction byte (`s16` / `u16
  ang` 50, `s16 dir` 44, `s8` / `u8 dir` 43, `s16 turn` 51), on the class flag (`s16` 43, `s8` 44), on `new_height` (`s16` 43,
  `u16` 50) and on `move.vy` (43). Every form keeps the 0xF0 frame; `(s8)` on the scratch byte in the hold removes the existing
  slot (0xE8).
- Measured only: `u8 pad[8]` after `rot` 19 lines, before `rot` 30, first 94. A frame pad is not byte-identical either, so
  FAKEMATCH(frame-pad) is not open ([P1]: a near-match stays FUNCTIONAL).
- Best form (43 lines): the BASE body with the two pointer locals at its head deleted and `object_rec` / `target_rec` defined as
  `PS1_P(u8, obj)` / `PS1_P(u8, target)` instead (`PS1_A(object_rec)` then folds to `obj`). Worth landing as the FUNCTIONAL body
  only together with a frame result.
- Next pass: read the 19 lines of the pad form first (MJS `261205-224220-8b3c4f`, form P0); look for a second (and perhaps third)
  pseudo that combine leaves as a bare `use` (a narrow load, extended for a test, whose narrow register is used again before an
  aliasing store), or an unused local of the original between `rot` (0xB8) and the saved registers.
- MJS: `261205-205400-264ab2`, `261205-210034-112a2e`, `261205-211102-b5b61f`, `261205-211717-ef51d7`, `261205-212814-aa268d`,
  `261205-222407-c4b2b4`, `261205-224220-8b3c4f`.

## F085 main `Moji_run_windows` (1980 B), worker w4: MATCHING

- Start -> best: 53 (1976 B, score 1745) -> MATCH (8d3c151a60; naming ca67a8aed1; C5 literal fix 08c70dc8a2; formlint plain forms
  07a5ed2ac1). 69 forms, about 85 active minutes.
- Levers (new): (1) each DR_AREA taken as "read the next-primitive word into a `u32`, store word + `sizeof(DR_AREA)`, then make the
  pointer from the value read" (the old form `area = PS1_P(*next); *next = PS1_A(area + 1)` loads straight into the saved
  register); (2) the second block takes it after the four rect statements and straight on the scratchpad word, with a local of its
  own (one shared local: 44 lines); (3) the active test as a mask test `r->flags & (1u << 31)`; (4) `r = Moji_work;` before the
  status word is cleared; (5) with these the frame is 0x50 on its own and the sibling pad local `s32 unused[2]` is removed.
- Measured on the way: the hand post-increment `(*next += n) - n` gives the same code as (1) (not used: a cancelling pair); three
  separate `next` locals are hoisted out of the loop (80 lines).
- Plain C, no device. In `--nonmatching` mode a byte-identical body still shows 34 relocation-only lines here (17 for F088).
- Follow-up: other FUNCTIONAL primitive builders that take a primitive from scratchpad 0x70 with
  `p = PS1_P(T, *next); *next = PS1_A(p + 1);` and show a load into a temporary then a move to a saved register can try lever (1).
- MJS: `261205-211049-b60f2d`, `261205-212121-a1c4fc`, `261205-212748-e809e6`, `261205-214535-3678c3`, `261205-220236-f0dc99`,
  `261205-224748-488ba3`; finish `261205-235009-9d2059`.

## F088 main `Moji_cmd_CE_name_entry` (1316 B), worker w4: byte-identical, returned to FUNCTIONAL ([P13])

- Start -> best: 27 (1312 B, score 743) -> MATCH (1c8956a39e; naming d5fe6b8f59; D9 comment 9367bad747; formlint plain forms
  07a5ed2ac1, 5b8360c1c9). 50 forms, about 75 active minutes.
- Levers (new): (1) the position byte `slot->b71` read once ahead of the pad word into a local that is not used again, the arms
  working on the field (`slot->b71++`, `if (slot->b71 != 0) slot->b71--`): cse then shares the byte load and its sign shift across
  the blocks as the asm does (27 -> 20, both do-while devices gone); the local must be full width (`s8` / `u8`: frame +8, 1324 B);
  (2) `ret = 0` once after the set-up block instead of before it and again inside it (20 -> 18); (3) the record offset +4 at the
  store, not in the base (18 -> 17 = relocation-only lines). Not helping: the [M44] zero test, a cast view, a dead store into `i`.
- **Integration ruling (89cf0cac35):** lever (1) is a read whose value C never uses, while the original's arms do go on from that
  load. [M3] allows "a defined unused memory read": a load the original makes and nothing reads (the precedents: st04 / st05
  `unused_fix`, st1a `camera.y`). Here the original's load is live and the C statement exists only to make cse place it: a dummy
  read ([P13]) and a statement nothing in the logic explains ([M1]). The worker asked for this judgement. The function is
  FUNCTIONAL again; its body is the swarm's byte-identical one (the best form for a later pass), the functest is kept.
- **F088-Q1** (for the user): admit this read as [M3] (the row is MATCHING again by removing the guard), or keep it FUNCTIONAL.
  Without the read the best form is 36 lines.
- MJS: `261205-205352-17451f`, `261205-210331-e6e7a1`, `261205-211434-6c006a`, `261205-212529-f6392b`, `261205-213145-0a60c9`,
  `261205-215755-242213`; finish `261205-220729-596b54`, `261205-225330-e8e43f`, `261205-232233-0e7aa8`, `261205-235009-9d2059`.

## F129 st00, F172 st09, F199 st13, F206 st14, F231 st1a, F240 st1d `Stg_watch_update` (1216 B each), worker w8: MATCHING

- Start -> best: 103 -> MATCH for all six (50cd123ca6; naming 54dfb7affb; fix d1f8684e30). 41 forms on st13 (F199), then the st13
  form with each unit's own names (1 form each). About 150 active minutes, about half of them queue waits.
- The winning set (new): (1) two function-scope `u32` work locals that each hold two values in turn ([M14]): `work_a` the box x
  distance, then the bit number `code & 0x1F`; `work_b` the z distance, then `(cur ^ prev) & prev` (the asm keeps each pair in one
  register; separate locals 35 lines, the swapped pairing 24); (2) the plain constant `(1u << 31) >> work_a` (no `STG_EDGE` macro,
  no mask local: the loop pass then hoists the constant to the outer preheader); (3) the object as a block local of each arm
  (function scope: 32); (4) loop 2 as four full arms, which cc1 cross-jumps (switch-assigned cur / prev: 65 and worse); (5) a typed
  `StgWatchArea` view of the record's +0x14 area in place of the `u32 *` cast view; (6) `s8 key` read once per entry; (7) the
  cursor is the stored `u32` address with `ent` a block-local typed view per entry (an `ent++` cursor with `PS1_A(ent)` also
  matches but fails the functest's KSEG1 row on PC: the first finish job was red on it, d1f8684e30 fixed it).
- Not needed after all: the `goto notify`, the four tail carry temps, the `k` copy.
- From a cc1 `.sched` dump: sched1 keeps single-set pseudos in source order and lets sets of multi-set user variables sink, which
  is what (1) uses.
- Views, judged by the integration and kept: `StgWatchArea` (`include/ovl/stgwatch.h`, `PS1_LAYOUT` 12) is a typed sub-record of
  the record parameter with three distinct fields used, also across calls ([M4], [M34]); the asm holds its address in a register
  of its own from the top ([M37 R1]); it is tagged `/* PS1-layout */` (C7), as `StgArea308` is in st00 / st0e / st14 / st1a.
  `StgRec` types the area as `pos` and `f1C` for the other record kinds; per-kind record types are post-1.0 work, and the MATCHING
  siblings `Stg_watch_init` and `Stg_watch_spawn_list` address the same bytes through raw byte casts today. The two reused work
  locals stand on [M14] (a local reused for a second value once the first is fully used, neutral names, a comment).
- **Next candidate:** F191 st0e `Stg_watch_update` (not touched: another lane owned the file): the same asm under masking, so the
  same form should match it. `STG_EDGE` stays in the header for st0e's body and can go when F191 is promoted. `Stg_watch_init` and
  `Stg_watch_spawn_list` could use `StgWatchArea` in a later naming task.
- MJS: `261205-205834-241bd7`, `261205-211242-b6d076`, `261205-212048-6c237f` (cancelled after its results),
  `261205-214220-9423e1`, `261205-221316-0584eb`; finish `261205-215808-3bd4c9`, `261205-221609-f62639`, `261205-224857-8de283`,
  `261205-231622-45e643`, `261205-232120-6831d4`.

## Swarm-wide notes

- Carried levers, in one place: the GTE one-statement-with-nops lever (F054); loop-depth weighting of global-alloc priorities
  (F081); `--nonmatching` overcounts `j`-heavy rows (F039) and shows relocation-only lines on a byte-identical body (F085, F088);
  the corner-word cursor of the tile loops (F029 / F030); a matched sibling's or twin's form transplanted whole (F031, F039, F051,
  F054); cc1 `-da` dumps (`.lreg`, `.greg`, `.sched`, `.combine`) read in the job to see which pass decides the rest.
- Next candidates: **F045** main `Mesh_draw_gouraud_tris` (the corner-word cursor lever) and **F191** st0e `Stg_watch_update` (the
  st13 form). F075 and F083 have their next steps in their sections.
- For the next wave's brief: `tools/formlint.py --range` and a plain `tools/diff.py` need `make expected` after `make check` in the
  same job; `tools/extentlint.py --range` takes two arguments (`BASE HEAD`); `tools/fakematch.py --check --range` takes 15 to 20 min
  for the whole tree and is the long pole of a finish job; an MJS clone has no `master` ref, so `tools/branchclash.py` cannot run
  there.
- `fakematch --check --range 183d07f6a8` printed 43 findings in most worker jobs and 44 in two (w4, w5) at the same revisions; the
  workers did not find why the count differs by one. None named a swarm function.
