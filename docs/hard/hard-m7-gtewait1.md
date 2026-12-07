# m7-gtewait1 r1: the GTE one-statement lever on five FUNCTIONAL mesh / model draw functions (fsw1-W6)

Units `src/main/game_800203A8.c`, `game_8002D004.c`, `game_8003450C.c` (gcc 2.7.2-psx, `-O2 -G32`), 2026-12-06, lane swfix, BASE
`fbb1cb6118`. Figures are `tools/diff.py` differing lines against the original, each from an MJS job on a committed revision. Trial
forms ran on scratch branches (never merged), compared with `--nonmatching --by-name`; the two byte-identical forms were then built
by a normal link on the scratch revision `0106a9c280` (local branch `gtewait1-verify`, kept for the follow-up; not pushed, not merged).

**Nothing landed in a body.** Two functions are byte-identical, but only as FAKEMATCH forms, which this task's brief does not open
(it names MATCHING or FUNCTIONAL, and "no new devices"): questions GW-Q1 and GW-Q2 below. The other three do not react to the lever.

| function | BASE | best here | state |
|---|---|---|---|
| `Mesh_draw_gouraud_quads` (484 B) | 31 | **MATCH** (linked, `0106a9c280`) as ps1-split | FUNCTIONAL, body unchanged; GW-Q1 |
| `Model_draw_block_bounded` (1088 B) | 133 | **MATCH** (linked, `0106a9c280`) as ps1-split + frame-pad | FUNCTIONAL, body unchanged; GW-Q2 |
| `Effect_draw_queued_sprites` (1172 B) | 75 | 71 by name in all 32 subsets (no change) | FUNCTIONAL (FP5-Q5 (c) stands) |
| `Nearobj_pick_screen_centre` (1444 B) | 173 | 167 by name in all 4 subsets (no change) | FUNCTIONAL |
| `Model_draw_billboard` (1344 B) | 216 | 207 by name (210 with no pair joined) | FUNCTIONAL |

BASE counts: MJS `261206-084522-9ce8c3` (linked, `make check` green at `1b86325dc0`). A count "by name" is some lines under the
linked one for the same body (relocations compared by symbol): 167 against 173, 71 against 75, 210 against 216.

## The lever alone, on the committed bodies (MJS `261206-084812-230696`, 116 forms)

Every subset of each body's `gte_ld_wait(); gte_X();` pairs written as `gte_X_wait()`:

| function | pairs | result |
|---|---|---|
| `Mesh_draw_gouraud_quads` | rtpt, nclip, rtps, avsz4 | 31 in all 16 |
| `Model_draw_block_bounded` | rtpt, nclip, avsz3, nclip, avsz4 | 133 at best (the committed form), up to 141 |
| `Effect_draw_queued_sprites` | mvmva, rtps, rtpt, dpcs, rtpt | 71 in all 32 |
| `Nearobj_pick_screen_centre` | rtps, rtps | 167 in all 4 |
| `Model_draw_billboard` | mvmva x 3, rtpt, dpcs | 207 with the third mvmva joined (16 subsets), else 210 |

The trial used two scratch macros, `gte_dpcs_wait` and `gte_mvmva_wait`, built from `gte_cmd_wait` as `gte_rtps_wait` is. Neither
moved a count that matters, so `include/gte.h` is unchanged.

Reading: the lever orders loop pseudos and decides what the loop pass moves out. It is a finishing lever, worth nothing while the
body's structure is off. On a near-match it decides both ways: the two functions below needed some commands as ONE statement and
others as TWO.

## `Mesh_draw_gouraud_quads`: byte-identical in the word-cursor form of its sibling

The form of `Mesh_draw_gouraud_tris` (m7-f045tri1, `c555345478`) carried over: parameter `void *mesh`, `u32 *p = mesh` first the
header and then the packet cursor, the quad list as words (`list + 20` the index word, `list + buffer * 10` the packet, both
stepped 21 words), the count `(p[0] >> 8) & 0xFF` (one `lbu` at +1), the scratchpad words through `PS1_GET_SCRATCH_WORD`, the
fourth screen point stored through `&p[8]`, `addr = PS1_A(p)` before the entry's store.

| step | lines | MJS |
|---|---|---|
| the form, every GTE command one statement, third corner `(corners & 0xFF0000) >> 16` (as the triangles) | 6 (488 B), all 12 variants of count / result slots / fourth-vertex load | `261206-090027-1921ef`, `261206-090314-f9bd46` |
| third corner `(corners >> 16) & 0xFF` in the loop (the original's `srl 13; andi 0x7F8`) | 12 (484 B): the fog mask 0xFFF8FFFF moved out of the loop, which the original keeps inside | `261206-091232-c14b75` |
| the same with more statements in the loop | **MATCH** in 111 of 128 | `261206-091707-aad486` |

The last step is the lever read backwards: with too few statements in the loop cc1 moves the fog mask out. Statement counts
(three switches, each 16 subsets of rtpt / nclip / rtps / avsz4 split back into `gte_ld_wait(); gte_X();`):

| loop's vertex load | screen points | fourth vertex | MATCH |
|---|---|---|---|
| `gte_ldv3p` | `gte_swc2_sxy3_at` | two `gte_lwc2` | 11 of 16 (needs two or more commands split) |
| `gte_ldv3p` | `gte_swc2_sxy3_at` | `gte_ldv0` | 5 of 16 (three or more split) |
| `gte_ldv3p` | three `gte_swc2` | two `gte_lwc2` | 16 of 16 |
| `gte_ldv3p` | three `gte_swc2` | `gte_ldv0` | 15 of 16 (not with none split) |
| six `gte_lwc2` | either | either | 16 of 16 each |

Verified form (scratch `0106a9c280`): `gte_ldv3p`, three `gte_swc2` for the screen points, two `gte_lwc2` for the fourth vertex,
all four commands `gte_*_wait()`. MJS `261206-094347-e122e7`: `make check` green, `diff: Mesh_draw_gouraud_quads
(main/game_800203A8): MATCH`, `make pc-check` exit 0, functests PASS (the function 3135 checks, `Player_draw_mesh_parts` 2593,
`Mesh_draw_gouraud_tris` 3123), `devicelint --range: 0 finding(s)`, `fakematch --check: 0 finding(s)`. formlint: the two `& 0xFF`
masks of the corner indices are NEEDED (4 and 14 lines without them) and need their comments.

A landing also needs: the prototype in `include/meshdraw.h` (`void *mesh`), named word numbers beside the `MESH_TRI_*` enums
(the scratch form has literals), a `quads_entry` wrapper in the functest as `tris_entry`, the marker, the name row.

Dead ends: the typed-record body (BASE) with any subset of waits, 31; earlier logs (`hard-m7-opusform3.md` F046: 8 lines with the
parameter reused over typed records; `hard-m7-framesib4.md`: 19).

**GW-Q1.** Land it as `FAKEMATCH(ps1-split, edited body)`, the tier and form of `Mesh_draw_gouraud_tris`? This brief opens
MATCHING only, so the body is not committed.

`Mesh_draw_gouraud_quads`: promoted FAKEMATCH(ps1-split, edited body) in m7-gwpromo1 (GW-Q1/GW-Q2 (a), orchestrator 2026-12-06 on precedent).

## `Model_draw_block_bounded`: byte-identical as its sibling's body plus the bound and 16 unused frame bytes

The asm is `Model_draw_jointed_block`'s (FAKEMATCH(ps1-split), same file) with three differences: after each AVSZ the entry's byte
offset is tested (`sltiu ..., 0x2000`) and the primitive is left unlinked when it is 0x800 entries or more; the frame is 0x48
against 0x38 with five saved registers against six; the registers follow from those.

| step | lines | MJS |
|---|---|---|
| BASE body (hand cast views) | 133 | `261206-084522-9ce8c3` |
| the sibling's body whole, bound as `((u32)otz >> 1) < 0x800` at the slot | 49 (1080 B) | `261206-085310-b081da` |
| a `depth = (u32)otz >> 1` local, `slot = ... + depth`, `if (depth < 0x800)` | 35 (1088 B) | the same |
| the offset scaled first, `depth = ((u32)otz >> 1) * 4`, slot from `PS1_GET_SCRATCH_WORD(0x3C) + depth` | 23 (1072 B): the scaled test, but the OT word's address is no longer held in a register | the same |
| `depth` unscaled, the test `depth * 4 < 0x2000` (also `<< 2`, `* sizeof(u32)`: the same code) | 29 (1088 B): the head and record registers trade, the frame is short | `261206-091232-c14b75` |
| the same with 24 pad bytes in the quad loop's block and two commands split | 12, all of them the frame (0x50) | `261206-091707-aad486`, `261206-092914-40ea80` |
| the same with `s32 pad[4]` (16 bytes) | **MATCH** in 6 of 32 | `261206-093647-b4e06a` |

- The frame: the function is a leaf; the three depth words stand at sp+0, the NCLIP and AVSZ results at +0x10 / +0x14 in both
  loops, and +0x18 to +0x27 is never touched. cc1 gives an array its slot at its declaration and a scalar its slot at its first
  `&`, upwards, so only a block-scope aggregate of 16 bytes declared in the quad loop lands there. A pad at function scope
  (first, after the depth array, or after the result locals) moves the results to +0x28 (29 to 46 lines). Block-scope result
  locals per loop do not help (27 to 52 lines): the original uses the same two slots in both loops.
- The statement count decides the head / record register pair: MATCH needs the quad loop's NCLIP split with one of AVSZ4, AVSZ3
  or the triangle loop's NCLIP split too (subsets 00011, 00110, 01010 of rtpt / nclip / avsz3 / nclip / avsz4, with or without
  RTPT split); the other 26 give 17 lines. The sibling itself has its AVSZ4 as two statements.

Verified form (scratch `0106a9c280`): the sibling's body, `u32 depth`, the test `depth * 4 < 0x2000` around the link and the
texture stores, `s32 pad[4]` in the quad loop, the quad loop's NCLIP and AVSZ4 as two statements. MJS `261206-094347-e122e7`:
`make check` green, `diff: Model_draw_block_bounded (main/game_800203A8): MATCH`, functest PASS (9254 checks), devicelint and
fakematch 0 findings with the marker `FAKEMATCH(ps1-split, frame-pad, edited body)`, formlint 0 NEEDED without a comment.

The 16 bytes have no honest source: no same-file sibling's frame has them at those offsets ([M3], [M11]), so the pad is the
`frame-pad` class, as `Player_draw_mesh_parts`' `s32 pad[4]` in the same file.

**GW-Q2.** Land it as `FAKEMATCH(ps1-split, frame-pad, edited body)`? The pad is a new device, which this brief excludes, so
the body is not committed.

`Model_draw_block_bounded`: promoted FAKEMATCH(ps1-split, frame-pad, edited body) in m7-gwpromo1 (GW-Q1/GW-Q2 (a), orchestrator 2026-12-06 on precedent).

## `Model_draw_billboard`: the lever does nothing on the near-matches

The two 2-line forms of `hard-m7-astrafar3b.md` (F050; `uv-width-u16-both` and `typed-packet-narrow-at-adds`, from the log of MJS
`261203-050129-f48710`) applied to today's body: 5 lines by name in all 32 subsets each (MJS `261206-085316-9332c5`). The
interchanged Y / Z camera loads do not depend on the GTE statement count. Both forms hold hand casts and repeated stores, so
neither could land under this brief at 0 either.

## `Effect_draw_queued_sprites`, `Nearobj_pick_screen_centre`

- `Effect_draw_queued_sprites`: a byte-identical body exists since m7-fablepass5 (`6a3ff55350`, reverted); it reads a
  never-assigned local, and FP5-Q5 (c) (user 2026-12-01) keeps the function FUNCTIONAL. The lever does not change the committed
  body (71 in all 32). Not pursued.
- `Nearobj_pick_screen_centre`: 167 in all 4. The open causes are the outer loop's set-up and the window row
  (`hard-m7-opusswarm2.md` F117, best 108 there), far from where statement counts decide. Not pursued.

## For the next task on this family

- Count statements both ways. A constant the original keeps inside a loop means the loop needs MORE statements (split a
  `gte_*_wait()`, or three `gte_swc2` for `gte_swc2_sxy3_at`); a constant it moves out, or two pseudos trading, may need fewer.
  Sweep all subsets in one job: it is cheap (about 3 s a form).
- The third corner index is `(w >> 16) & 0xFF` in the quads and `(w & 0xFF0000) >> 16` in the triangles: the original differs.
- Where a sibling in the same file is already byte-identical, transplant its body whole first (133 to 49 here, 279 to 14 in F054).
