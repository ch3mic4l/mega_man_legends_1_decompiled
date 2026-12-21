# m7-fbovl1: st00 `St00_palette_anim_step` (F133) and st05 `St05_test_gate_crossed` (F153)

Levers of the two fburn prep notes (2026-12-07). BASE `436c308c8f` (the mml1-1.0 merge), lane `swfix`. Every figure is from an MJS
job: a trial job applies one form to the function in its own clone of the named revision, rebuilds and runs
`tools/diff.py FUNC --nonmatching --unit UNIT` (plain `tools/diff.py` for the linked rows). No trial code is on the branch.

## F133 `St00_palette_anim_step` (540 B): MATCHING through lever L2

Result: the table typed `u32 St00_palette_anim_baseline[3][2][8]` (three sets of two 8-word images, the shape
`St00_init_palette_anim` fills) and both reads written `T[k][0][i]` / `T[k][0][i + 1]` build byte-identical. No cast, no byte
arithmetic, no index past an inner bound. Lever L1 (flat `u32 [48]` with `k * 16` inline) does not match in any sub-variant.

| Commit | What | Evidence |
|---|---|---|
| `2534f850cc` | the retype, `St00_init_palette_anim` re-indexed (`T[k][0]`, `T[k][1]`) | `make check` byte-identical, `St00_init_palette_anim` linked MATCH: MJS 261208-045156-e7d557 (also 261208-043916-db4883) |
| `5b2336138a` | the promotion | `make check` byte-identical, linked `tools/diff.py St00_palette_anim_step --unit st00/sprite_palette_anim` MATCH: MJS 261208-045218-d238c6 |
| `bb440aa88d` | naming pass (comment, locals) | `make check` byte-identical, linked MATCH: MJS 261208-052050-b0ad9d |

The one local `i` holds the palette index first and then counts both inner loops; the original keeps all three in one register.
With the 3-D table and a separate local for the index (the body as it stood, `j` and `i`) the function is 21 differing lines,
score 135, linked and unlinked (MJS 261208-043916-db4883, trials `cur-j`, `cur-j-linked`); the comment at the local says so ([M14]).
`for (i = 0; i < 8; i += 2)` and the `i = 0; while (i < 8)` spelling both match; the `for` is kept.

### Trials on `cc150a114d`, MJS 261208-043544-86f5d3 (36 forms)

All on the one-local body of the earlier byte-identical patch; `T` is the table, `add` the index pair, the `-shl` rows write
`(k << 4)` for `k * 16`. `L1*` use the flat table, `L2*` the 3-D one. Two trials of this batch are a
**scope deviation (outside the brief's L1/L2 list; orchestrator accepted 2026-12-08 as measurement only; not a candidate form)**:
`ctl-fp3`, the refused byte-offset form, re-measured as the harness control, and `L2-col`, which indexes past an inner bound.
Neither device is in the landed code; their figures stay as measured. A refused form is not rerun, even as a control, unless the
brief allows it.

| Trial | Inner statements | Result |
|---|---|---|
| `ctl-fp3` | `u32 row;` `u32 *src;` `row = k * sizeof(T[0]);` `src = (u32 *)((u8 *)T + row);` `dst[i] = src[i] + add;` `dst[i + 1] = *(u32 *)((u8 *)T + (i + 1) * sizeof(u32) + row) + add;` | MATCH; scope deviation (outside the brief's L1/L2 list; orchestrator accepted 2026-12-08 as measurement only; not a candidate form) |
| `L1a` | `u32 *odd = T + 1;` `u32 *src = T + k * 16;` `dst[i] = *src + add;` `dst[i + 1] = odd[k * 16] + add;` `src += 2;` `odd += 2;` | 30 differing lines, size 536 vs 540 bytes (score 1185) |
| `L1a-inl` | `u32 *odd = T + 1;` `u32 *src = T + k * 16;` `dst[i] = *src + add; src += 2;` `dst[i + 1] = odd[k * 16] + add; odd += 2;` | 30 differing lines, size 536 vs 540 bytes (score 1185) |
| `L1a-srci` | `u32 *odd = T + 1;` `u32 *src = T + k * 16;` `dst[i] = src[i] + add;` `dst[i + 1] = odd[k * 16] + add; odd += 2;` | 32 differing lines (score 1640) |
| `L1b` | `u32 *odd = T + 1;` `u32 *src = T + k * 16;` `dst[i] = src[i] + add;` `dst[i + 1] = (odd + i)[k * 16] + add;` | 29 differing lines, size 544 vs 540 bytes (score 685) |
| `L1b-noodd` | `u32 *src = T + k * 16;` `dst[i] = src[i] + add;` `dst[i + 1] = (T + 1 + i)[k * 16] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445) |
| `L1b-noodd2` | `u32 *src = T + k * 16;` `dst[i] = src[i] + add;` `dst[i + 1] = (T + (i + 1))[k * 16] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445) |
| `L1b-addr` | `u32 *src = T + k * 16;` `dst[i] = src[i] + add;` `dst[i + 1] = (&T[i + 1])[k * 16] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445) |
| `L1b-star` | `u32 *odd = T + 1;` `u32 *src = T + k * 16;` `dst[i] = src[i] + add;` `dst[i + 1] = *(odd + i + k * 16) + add;` | 29 differing lines, size 544 vs 540 bytes (score 685) |
| `L1b-flat1st` | `u32 *odd = T + 1;` `dst[i] = T[k * 16 + i] + add;` `dst[i + 1] = (odd + i)[k * 16] + add;` | 25 differing lines (score 960) |
| `L1c-step` | `u32 *odd_col = T + 1;` `u32 *odd = odd_col;` `u32 *src = T + k * 16;` `dst[i] = *src + add; src += 2;` `dst[i + 1] = odd[k * 16] + add; odd += 2;` | 35 differing lines, size 532 vs 540 bytes (score 1320) |
| `L1c-idx` | `u32 *odd_col = T + 1;` `u32 *src = T + k * 16;` `dst[i] = src[i] + add;` `dst[i + 1] = (odd_col + i)[k * 16] + add;` | 33 differing lines, size 544 vs 540 bytes (score 1140) |
| `L1c-const` | `u32 *const odd_col = T + 1;` `u32 *src = T + k * 16;` `dst[i] = src[i] + add;` `dst[i + 1] = (odd_col + i)[k * 16] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445) |
| `L1b-for` | `u32 *odd = T + 1;` `u32 *src = T + k * 16;` `for (i = 0; i < 8; i += 2) {` `dst[i] = src[i] + add;` `dst[i + 1] = (odd + i)[k * 16] + add;` | 29 differing lines, size 544 vs 540 bytes (score 685) |
| `L1a-shl` | `u32 *odd = T + 1;` `u32 *src = T + (k << 4);` `dst[i] = *src + add;` `dst[i + 1] = odd[(k << 4)] + add;` `src += 2;` `odd += 2;` | 30 differing lines, size 536 vs 540 bytes (score 1185) |
| `L1a-inl-shl` | `u32 *odd = T + 1;` `u32 *src = T + (k << 4);` `dst[i] = *src + add; src += 2;` `dst[i + 1] = odd[(k << 4)] + add; odd += 2;` | 30 differing lines, size 536 vs 540 bytes (score 1185) |
| `L1a-srci-shl` | `u32 *odd = T + 1;` `u32 *src = T + (k << 4);` `dst[i] = src[i] + add;` `dst[i + 1] = odd[(k << 4)] + add; odd += 2;` | 32 differing lines (score 1640) |
| `L1b-shl` | `u32 *odd = T + 1;` `u32 *src = T + (k << 4);` `dst[i] = src[i] + add;` `dst[i + 1] = (odd + i)[(k << 4)] + add;` | 29 differing lines, size 544 vs 540 bytes (score 685) |
| `L1b-noodd-shl` | `u32 *src = T + (k << 4);` `dst[i] = src[i] + add;` `dst[i + 1] = (T + 1 + i)[(k << 4)] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445) |
| `L1b-noodd2-shl` | `u32 *src = T + (k << 4);` `dst[i] = src[i] + add;` `dst[i + 1] = (T + (i + 1))[(k << 4)] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445) |
| `L1b-addr-shl` | `u32 *src = T + (k << 4);` `dst[i] = src[i] + add;` `dst[i + 1] = (&T[i + 1])[(k << 4)] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445) |
| `L1b-star-shl` | `u32 *odd = T + 1;` `u32 *src = T + (k << 4);` `dst[i] = src[i] + add;` `dst[i + 1] = *(odd + i + (k << 4)) + add;` | 29 differing lines, size 544 vs 540 bytes (score 685) |
| `L1b-flat1st-shl` | `u32 *odd = T + 1;` `dst[i] = T[(k << 4) + i] + add;` `dst[i + 1] = (odd + i)[(k << 4)] + add;` | 25 differing lines (score 960) |
| `L1c-step-shl` | `u32 *odd_col = T + 1;` `u32 *odd = odd_col;` `u32 *src = T + (k << 4);` `dst[i] = *src + add; src += 2;` `dst[i + 1] = odd[(k << 4)] + add; odd += 2;` | 35 differing lines, size 532 vs 540 bytes (score 1320) |
| `L1c-idx-shl` | `u32 *odd_col = T + 1;` `u32 *src = T + (k << 4);` `dst[i] = src[i] + add;` `dst[i + 1] = (odd_col + i)[(k << 4)] + add;` | 33 differing lines, size 544 vs 540 bytes (score 1140) |
| `L1c-const-shl` | `u32 *const odd_col = T + 1;` `u32 *src = T + (k << 4);` `dst[i] = src[i] + add;` `dst[i + 1] = (odd_col + i)[(k << 4)] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445) |
| `L1b-for-shl` | `u32 *odd = T + 1;` `u32 *src = T + (k << 4);` `for (i = 0; i < 8; i += 2) {` `dst[i] = src[i] + add;` `dst[i + 1] = (odd + i)[(k << 4)] + add;` | 29 differing lines, size 544 vs 540 bytes (score 685) |
| `L2-direct` | `dst[i] = T[k][0][i] + add;` `dst[i + 1] = T[k][0][i + 1] + add;` | MATCH |
| `L2-src` | `u32 *src = T[k][0];` `dst[i] = src[i] + add;` `dst[i + 1] = T[k][0][i + 1] + add;` | 27 differing lines, size 548 vs 540 bytes (score 550) |
| `L2-srcstep` | `u32 *src = T[k][0];` `dst[i] = *src + add; src += 2;` `dst[i + 1] = T[k][0][i + 1] + add;` | 17 differing lines (score 760) |
| `L2-blk` | `u32 (*blk)[8] = T[k];` `dst[i] = (*blk)[i] + add;` `dst[i + 1] = T[k][0][i + 1] + add;` | 27 differing lines, size 548 vs 540 bytes (score 550) |
| `L2-blkboth` | `u32 (*blk)[8] = T[k];` `dst[i] = (*blk)[i] + add;` `dst[i + 1] = (*blk)[i + 1] + add;` | 36 differing lines, size 520 vs 540 bytes (score 915) |
| `L2-srcboth` | `u32 *src = T[k][0];` `dst[i] = src[i] + add;` `dst[i + 1] = src[i + 1] + add;` | 36 differing lines, size 520 vs 540 bytes (score 915) |
| `L2-col` | `u32 *src = T[k][0];` `dst[i] = src[i] + add;` `dst[i + 1] = (&T[0][0][i + 1])[k * 16] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445); scope deviation (outside the brief's L1/L2 list; orchestrator accepted 2026-12-08 as measurement only; not a candidate form) |
| `L2-rowptr` | `u32 *src = T[k][0];` `dst[i] = src[i] + add;` `dst[i + 1] = (&T[0])[k][0][i + 1] + add;` | 24 differing lines, size 544 vs 540 bytes (score 445) |
| `L2-for` | `for (i = 0; i < 8; i += 2) {` `dst[i] = T[k][0][i] + add;` `dst[i + 1] = T[k][0][i + 1] + add;` | MATCH |

Reading: on the flat table every spelling leaves either a second multiply of the row (544 B) or a merged row pointer (536, 532 B);
the 3-D table's extra array level is what keeps the set's offset as a separate addend. A row pointer of any kind (`L2-src`,
`L2-blk`, `L2-srcboth`) loses it again, so the two reads stay written out in full.

## F153 `St05_test_gate_crossed` (372 B): still FUNCTIONAL, 49 lines -> 8 lines (score 1485 -> 45)

Landed in `ef8a51719c` as a closer FUNCTIONAL form (trial `K/nomid-ab/xab/zab/b*a` below): the entry walked through a nested
details sub-record (the original's second cursor), `s32 i = 0` first, both distances `s16`, a midpoint local per arm, the arms in
the natural previous-then-current order, and the product written current * previous. 372/372 B, every instruction at its original
address; the 8 differing lines are register names only: the two distances swap their two registers in the X arm and the narrowing.
Best known form, not committed: 5 lines, score 25 (`N/castuse/X1/Z0/p-ab`, same as the permuter's best without its extra temp):
in the X arm only, `a = pl->pos2.x; a = xs - (u16)a;`, the distance local first holding its position sample. It is not a match and
reads worse, so the plainer 8-line form is the one in the tree.

All trials start from fablepass12's 8-line seed (`break/product/direct/current-x-first`, rebuilt here: 8 lines, score 70, MJS
261208-043634-6ceab3 trial `seed`). Names: `xab`/`xba` and `zab`/`zba` give the order of the two distance statements in the X and
Z arm (`a` = gate minus previous position, `b` = gate minus current position).

| Lever | What was run | Best | Verdict |
|---|---|---|---|
| L1 (Z arm: `b` first holds the gate's Z) | sweep a, `L1-*` | 8 / 70 (a `u16 gz` local: no change); in place in `b`: 55 lines, 368 B | no gain |
| L2 (`u16` samples as block locals) | sweep a, `L2/*` (16 orders) | 8 / 70 | no gain |
| L4 (narrowed named locals at the join) | sweep a, `L4/*`; sweep b | 18 / 320, 364 B (the frame goes) | worse |
| L3 (permuter from the 8-line seed) | preparation MJS 261208-045303-4e5310 (start score 70, linked 8 lines), search MJS 261208-052020-445311, 30 min, 8 cores | permuter score 25 | no hit; its idea (the sample held in `a`) is sweep f |
| beyond the note | sweeps c, e, f | 8 / 45 plain; 5 / 25 with the in-place sample | committed the plain one |

The seed for L3 was imported in MJS 261208-044340-39218f (`tools/permute.py`'s `prepare` on the seed form in the job's clone).

Key to the trial names (every form is the seed with only the named parts changed; `P` = the previous position `pl->pos2`, `C` = the
current position `pos`, `gz` = the gate's Z):
- sweep a: `seed-xab` the X arm previous-first; `L1-inplace` `b = details->z; a = (u16)b - P; b = (u16)b - C;`, `L1-minus-eq` the
  last as `b -= C`, `L1-nocast` `b = (u16)details->z` with no later casts, `L1-gz-u16` a block `u16 gz`, `L1-gz-then-b` `b = gz; b -= C`;
  `L2/<x loads>-<x order>/<z loads>-<z order>` block `u16 prev, cur` (and `gz`) loaded in the named order (`pc` previous then current,
  `zpc` gate, previous, current) and subtracted in the named order; `L4/<join>/<z arm>/<x order>` `s32 a, b` with
  `s16 before = a, after = b` (or `s32` holding `(s16)a`, `(s16)b`) declared at the test.
- sweep b, `J/<decl>/<x>/<z>/<narrowing>/<product>`: `s32 a, b` (function scope in either order, or loop scope), narrowed at the
  join by `a = (s16)a; b = (s16)b;` (`nab`), the reverse (`nba`) or `a << 16 >> 16` (`shab`), product `a * b` or `b * a`.
- sweep c, `K/<decl>/<x>/<z>/<test>`: declaration order and scope of the two `s16` (`ab`, `ba`, `loop-*`), one of them `s32`
  (`a16-b32`, `a32-b16`), the unused `mid` dropped (`nomid-ab`), `n` declared last (`n-last`); test `a * b`, `b * a` or the zero
  test first (`0first`).
- sweep e, `M/<types of a-b>/<x>/<z>/<test>`: `p` product then zero test, `z` zero test first, `split` two `if`s, `not` the negated
  `>= 0 && != 0`, `bang` `!a`, `gt` `0 > product`; `-ab`/`-ba` the product's operand order.
- sweep f, `N/<cast style>/<X form>/<Z form>/<test>`: `X1` `a = P; a = xs - a; b = xs - C;`, `X2` both samples first, `X3` `a = P;
  b = xs - C; a = xs - a;`, `X4` both samples, `b` reduced first, `X5`/`X6` only `b` holding its sample (before/after `a`), `X0`
  plain; `Z1` `a` holding its sample, `Z2`/`Z3` `b` holding the gate's Z with `a` holding its sample (two orders), `Z4` `b` holding
  the gate's Z, `Z5` both samples first, `Z6` each sample then its distance, `Z0` plain. `plainuse` stores the sample through a
  `(u16)` cast and uses it bare, `castuse` stores it bare and casts at the use.

### Sweep a (levers L1, L2, L4 as the note words them): 47 forms, MJS 261208-043634-6ceab3

| Result | Forms |
|---|---|
| 8 differing lines (score 70) | `seed`, `L1-gz-u16/xba`, `L1-gz-then-b/xba`, `L2/pc-ba/zpc-ab`, `L2/cp-ba/zpc-ab` |
| 11 differing lines (score 75) | `seed-xab`, `L1-gz-u16/xab`, `L1-gz-then-b/xab`, `L2/pc-ab/zpc-ab`, `L2/cp-ab/zpc-ab` |
| 10 differing lines (score 75) | `L2/pc-ab/zpc-ba`, `L2/cp-ab/zpc-ba` |
| 10 differing lines (score 90) | `L2/pc-ba/zpc-ba`, `L2/cp-ba/zpc-ba` |
| 12 differing lines (score 100) | `L2/pc-ab/pcz-ba`, `L2/cp-ab/pcz-ba` |
| 13 differing lines (score 110) | `L2/pc-ab/pcz-ab`, `L2/cp-ab/pcz-ab` |
| 11 differing lines (score 110) | `L2/pc-ba/pcz-ab`, `L2/cp-ba/pcz-ab` |
| 12 differing lines (score 115) | `L2/pc-ba/pcz-ba`, `L2/cp-ba/pcz-ba` |
| 18 differing lines, size 364 vs 372 bytes (score 320) | `L4/s16/seedz/xba`, `L4/s16/inplace-s/xba`, `L4/s16-ba/seedz/xba`, `L4/s16-ba/inplace-s/xba`, `L4/s32/seedz/xba`, `L4/s32/inplace-s/xba` |
| 21 differing lines, size 364 vs 372 bytes (score 325) | `L4/s16/seedz/xab`, `L4/s16/inplace-s/xab`, `L4/s16-ba/seedz/xab`, `L4/s16-ba/inplace-s/xab`, `L4/s32/seedz/xab`, `L4/s32/inplace-s/xab` |
| 55 differing lines, size 368 vs 372 bytes (score 495) | `L1-inplace/xba`, `L1-minus-eq/xba`, `L1-nocast/xba`, `L1-inplace/xab`, `L1-minus-eq/xab`, `L1-nocast/xab`, `L2L1/z-inplace` |
| 58 differing lines, size 360 vs 372 bytes (score 705) | `L4/s16/inplace/xba`, `L4/s16/inplace/xab`, `L4/s16-ba/inplace/xba`, `L4/s16-ba/inplace/xab`, `L4/s32/inplace/xba`, `L4/s32/inplace/xab` |

### Sweep b (s32 distances, narrowed in place at the join): 72 forms, MJS 261208-044212-abc68b

| Result | Forms |
|---|---|
| 22 differing lines, size 364 vs 372 bytes (score 320) | `J/fn-ab/xab/zab/nba/b*a`, `J/fn-ba/xab/zab/nba/b*a`, `J/loop/xab/zab/nba/b*a` |
| 22 differing lines, size 364 vs 372 bytes (score 325) | `J/fn-ab/xab/zab/nba/a*b`, `J/fn-ba/xab/zab/nba/a*b`, `J/loop/xab/zab/nba/a*b` |
| 22 differing lines, size 364 vs 372 bytes (score 330) | `J/fn-ab/xab/zab/nab/b*a`, `J/fn-ab/xab/zab/shab/b*a`, `J/fn-ba/xab/zab/nab/b*a`, `J/fn-ba/xab/zab/shab/b*a`, `J/loop/xab/zab/nab/b*a`, `J/loop/xab/zab/shab/b*a` |
| 20 differing lines, size 364 vs 372 bytes (score 330) | `J/fn-ab/xba/zab/nab/a*b`, `J/fn-ab/xba/zab/shab/a*b`, `J/fn-ba/xba/zab/nab/a*b`, `J/fn-ba/xba/zab/shab/a*b`, `J/loop/xba/zab/nab/a*b`, `J/loop/xba/zab/shab/a*b` |
| 22 differing lines, size 364 vs 372 bytes (score 335) | `J/fn-ab/xab/zab/nab/a*b`, `J/fn-ab/xab/zab/shab/a*b`, `J/fn-ba/xab/zab/nab/a*b`, `J/fn-ba/xab/zab/shab/a*b`, `J/loop/xab/zab/nab/a*b`, `J/loop/xab/zab/shab/a*b` |
| 23 differing lines, size 364 vs 372 bytes (score 335) | `J/fn-ab/xab/zba/nba/b*a`, `J/fn-ba/xab/zba/nba/b*a`, `J/loop/xab/zba/nba/b*a` |
| 20 differing lines, size 364 vs 372 bytes (score 335) | `J/fn-ab/xba/zab/nab/b*a`, `J/fn-ab/xba/zab/shab/b*a`, `J/fn-ba/xba/zab/nab/b*a`, `J/fn-ba/xba/zab/shab/b*a`, `J/loop/xba/zab/nab/b*a`, `J/loop/xba/zab/shab/b*a` |
| 23 differing lines, size 364 vs 372 bytes (score 340) | `J/fn-ab/xab/zba/nba/a*b`, `J/fn-ba/xab/zba/nba/a*b`, `J/loop/xab/zba/nba/a*b` |
| 20 differing lines, size 364 vs 372 bytes (score 340) | `J/fn-ab/xba/zab/nba/a*b`, `J/fn-ba/xba/zab/nba/a*b`, `J/loop/xba/zab/nba/a*b` |
| 23 differing lines, size 364 vs 372 bytes (score 345) | `J/fn-ab/xab/zba/nab/b*a`, `J/fn-ab/xab/zba/shab/b*a`, `J/fn-ba/xab/zba/nab/b*a`, `J/fn-ba/xab/zba/shab/b*a`, `J/loop/xab/zba/nab/b*a`, `J/loop/xab/zba/shab/b*a` |
| 20 differing lines, size 364 vs 372 bytes (score 345) | `J/fn-ab/xba/zab/nba/b*a`, `J/fn-ba/xba/zab/nba/b*a`, `J/loop/xba/zab/nba/b*a` |
| 23 differing lines, size 364 vs 372 bytes (score 350) | `J/fn-ab/xab/zba/nab/a*b`, `J/fn-ab/xab/zba/shab/a*b`, `J/fn-ba/xab/zba/nab/a*b`, `J/fn-ba/xab/zba/shab/a*b`, `J/loop/xab/zba/nab/a*b`, `J/loop/xab/zba/shab/a*b` |
| 23 differing lines, size 364 vs 372 bytes (score 355) | `J/fn-ab/xba/zba/nab/a*b`, `J/fn-ab/xba/zba/shab/a*b`, `J/fn-ba/xba/zba/nab/a*b`, `J/fn-ba/xba/zba/shab/a*b`, `J/loop/xba/zba/nab/a*b`, `J/loop/xba/zba/shab/a*b` |
| 23 differing lines, size 364 vs 372 bytes (score 360) | `J/fn-ab/xba/zba/nab/b*a`, `J/fn-ab/xba/zba/shab/b*a`, `J/fn-ba/xba/zba/nab/b*a`, `J/fn-ba/xba/zba/shab/b*a`, `J/loop/xba/zba/nab/b*a`, `J/loop/xba/zba/shab/b*a` |
| 23 differing lines, size 364 vs 372 bytes (score 365) | `J/fn-ab/xba/zba/nba/a*b`, `J/fn-ba/xba/zba/nba/a*b`, `J/loop/xba/zba/nba/a*b` |
| 23 differing lines, size 364 vs 372 bytes (score 370) | `J/fn-ab/xba/zba/nba/b*a`, `J/fn-ba/xba/zba/nba/b*a`, `J/loop/xba/zba/nba/b*a` |

### Sweep c (declaration order and scope, arm orders, product operand order): 96 forms, MJS 261208-052103-5b387b

| Result | Forms |
|---|---|
| 8 differing lines (score 45) | `K/ab/xab/zab/b*a`, `K/ba/xab/zab/b*a`, `K/loop-ab/xab/zab/b*a`, `K/loop-ba/xab/zab/b*a`, `K/nomid-ab/xab/zab/b*a`, `K/n-last/xab/zab/b*a` |
| 7 differing lines (score 55) | `K/ab/xab/zba/b*a`, `K/ba/xab/zba/b*a`, `K/loop-ab/xab/zba/b*a`, `K/loop-ba/xab/zba/b*a`, `K/nomid-ab/xab/zba/b*a`, `K/n-last/xab/zba/b*a` |
| 8 differing lines (score 70) | `K/ab/xba/zab/a*b`, `K/ab/xba/zab/b*a`, `K/ba/xba/zab/a*b`, `K/ba/xba/zab/b*a`, `K/loop-ab/xba/zab/a*b`, `K/loop-ab/xba/zab/b*a`, `K/loop-ba/xba/zab/a*b`, `K/loop-ba/xba/zab/b*a`, `K/nomid-ab/xba/zab/a*b`, `K/nomid-ab/xba/zab/b*a`, `K/n-last/xba/zab/a*b`, `K/n-last/xba/zab/b*a` |
| 11 differing lines (score 75) | `K/ab/xab/zab/a*b`, `K/ba/xab/zab/a*b`, `K/loop-ab/xab/zab/a*b`, `K/loop-ba/xab/zab/a*b`, `K/nomid-ab/xab/zab/a*b`, `K/n-last/xab/zab/a*b` |
| 10 differing lines (score 75) | `K/ab/xab/zba/a*b`, `K/ba/xab/zba/a*b`, `K/loop-ab/xab/zba/a*b`, `K/loop-ba/xab/zba/a*b`, `K/nomid-ab/xab/zba/a*b`, `K/n-last/xab/zba/a*b` |
| 9 differing lines (score 80) | `K/ab/xba/zba/b*a`, `K/ba/xba/zba/b*a`, `K/loop-ab/xba/zba/b*a`, `K/loop-ba/xba/zba/b*a`, `K/nomid-ab/xba/zba/b*a`, `K/n-last/xba/zba/b*a` |
| 10 differing lines (score 90) | `K/ab/xba/zba/a*b`, `K/ba/xba/zba/a*b`, `K/loop-ab/xba/zba/a*b`, `K/loop-ba/xba/zba/a*b`, `K/nomid-ab/xba/zba/a*b`, `K/n-last/xba/zba/a*b` |
| 32 differing lines (score 220) | `K/a32-b16/xab/zba/b*a` |
| 35 differing lines (score 225) | `K/a32-b16/xab/zab/b*a` |
| 34 differing lines (score 230) | `K/a16-b32/xba/zba/b*a` |
| 35 differing lines (score 235) | `K/a16-b32/xba/zab/a*b`, `K/a16-b32/xba/zab/b*a` |
| 35 differing lines (score 240) | `K/a16-b32/xab/zba/b*a`, `K/a16-b32/xba/zba/a*b`, `K/a32-b16/xab/zba/a*b` |
| 38 differing lines (score 245) | `K/a16-b32/xab/zab/b*a` |
| 37 differing lines (score 250) | `K/a32-b16/xba/zba/b*a` |
| 38 differing lines (score 255) | `K/a32-b16/xab/zab/a*b`, `K/a32-b16/xba/zab/a*b`, `K/a32-b16/xba/zab/b*a` |
| 38 differing lines (score 260) | `K/a16-b32/xab/zba/a*b`, `K/a32-b16/xba/zba/a*b` |
| 41 differing lines (score 275) | `K/a16-b32/xab/zab/a*b` |
| 14 differing lines, size 368 vs 372 bytes (score 370) | `K/ab/xab/zab/0first`, `K/ba/xab/zab/0first`, `K/loop-ab/xab/zab/0first`, `K/loop-ba/xab/zab/0first`, `K/nomid-ab/xab/zab/0first`, `K/n-last/xab/zab/0first` |
| 13 differing lines, size 368 vs 372 bytes (score 380) | `K/ab/xba/zab/0first`, `K/ba/xba/zab/0first`, `K/loop-ab/xba/zab/0first`, `K/loop-ba/xba/zab/0first`, `K/nomid-ab/xba/zab/0first`, `K/n-last/xba/zab/0first` |
| 15 differing lines, size 368 vs 372 bytes (score 385) | `K/ab/xab/zba/0first`, `K/ba/xab/zba/0first`, `K/loop-ab/xab/zba/0first`, `K/loop-ba/xab/zba/0first`, `K/nomid-ab/xab/zba/0first`, `K/n-last/xab/zba/0first` |
| 15 differing lines, size 368 vs 372 bytes (score 400) | `K/ab/xba/zba/0first`, `K/ba/xba/zba/0first`, `K/loop-ab/xba/zba/0first`, `K/loop-ba/xba/zba/0first`, `K/nomid-ab/xba/zba/0first`, `K/n-last/xba/zba/0first` |
| 40 differing lines, size 368 vs 372 bytes (score 545) | `K/a16-b32/xba/zab/0first` |
| 40 differing lines, size 368 vs 372 bytes (score 550) | `K/a16-b32/xba/zba/0first`, `K/a32-b16/xab/zba/0first` |
| 41 differing lines, size 368 vs 372 bytes (score 550) | `K/a32-b16/xab/zab/0first` |
| 43 differing lines, size 368 vs 372 bytes (score 565) | `K/a32-b16/xba/zab/0first` |
| 44 differing lines, size 368 vs 372 bytes (score 570) | `K/a16-b32/xab/zab/0first` |
| 43 differing lines, size 368 vs 372 bytes (score 570) | `K/a16-b32/xab/zba/0first`, `K/a32-b16/xba/zba/0first` |

### Sweep e (types of the two distances x ten spellings of the test): 240 forms, MJS 261208-055420-f7ebbd

| Result | Forms |
|---|---|
| 8 differing lines (score 45) | `M/16-16/xab/zab/p-ba`, `M/16-16/xab/zab/split-ba`, `M/16-16/xab/zab/not-ba`, `M/16-16/xab/zab/bang-ba`, `M/16-16/xab/zab/gt-ba`, `M/16-u16/xab/zab/p-ba`, `M/16-u16/xab/zab/split-ba`, `M/16-u16/xab/zab/not-ba`, `M/16-u16/xab/zab/bang-ba`, `M/16-u16/xab/zab/gt-ba` |
| 7 differing lines (score 55) | `M/16-16/xab/zba/p-ba`, `M/16-16/xab/zba/split-ba`, `M/16-16/xab/zba/not-ba`, `M/16-16/xab/zba/bang-ba`, `M/16-16/xab/zba/gt-ba`, `M/16-u16/xab/zba/p-ba`, `M/16-u16/xab/zba/split-ba`, `M/16-u16/xab/zba/not-ba`, `M/16-u16/xab/zba/bang-ba`, `M/16-u16/xab/zba/gt-ba` |
| 8 differing lines (score 70) | `M/16-16/xba/zab/p-ab`, `M/16-16/xba/zab/p-ba`, `M/16-16/xba/zab/split-ab`, `M/16-16/xba/zab/split-ba`, `M/16-16/xba/zab/not-ab`, `M/16-16/xba/zab/not-ba`, `M/16-16/xba/zab/bang-ba`, `M/16-16/xba/zab/gt-ba`, `M/16-u16/xba/zab/p-ab`, `M/16-u16/xba/zab/p-ba`, `M/16-u16/xba/zab/split-ab`, `M/16-u16/xba/zab/split-ba`, `M/16-u16/xba/zab/not-ab`, `M/16-u16/xba/zab/not-ba`, `M/16-u16/xba/zab/bang-ba`, `M/16-u16/xba/zab/gt-ba` |
| 11 differing lines (score 75) | `M/16-16/xab/zab/p-ab`, `M/16-16/xab/zab/split-ab`, `M/16-16/xab/zab/not-ab`, `M/16-u16/xab/zab/p-ab`, `M/16-u16/xab/zab/split-ab`, `M/16-u16/xab/zab/not-ab` |
| 10 differing lines (score 75) | `M/16-16/xab/zba/p-ab`, `M/16-16/xab/zba/split-ab`, `M/16-16/xab/zba/not-ab`, `M/16-u16/xab/zba/p-ab`, `M/16-u16/xab/zba/split-ab`, `M/16-u16/xab/zba/not-ab` |
| 9 differing lines (score 80) | `M/16-16/xba/zba/p-ba`, `M/16-16/xba/zba/split-ba`, `M/16-16/xba/zba/not-ba`, `M/16-16/xba/zba/bang-ba`, `M/16-16/xba/zba/gt-ba`, `M/16-u16/xba/zba/p-ba`, `M/16-u16/xba/zba/split-ba`, `M/16-u16/xba/zba/not-ba`, `M/16-u16/xba/zba/bang-ba`, `M/16-u16/xba/zba/gt-ba` |
| 10 differing lines (score 90) | `M/16-16/xba/zba/p-ab`, `M/16-16/xba/zba/split-ab`, `M/16-16/xba/zba/not-ab`, `M/16-u16/xba/zba/p-ab`, `M/16-u16/xba/zba/split-ab`, `M/16-u16/xba/zba/not-ab` |
| 32 differing lines (score 220) | `M/32-16/xab/zba/p-ba`, `M/32-16/xab/zba/split-ba`, `M/32-16/xab/zba/not-ba`, `M/32-16/xab/zba/bang-ba`, `M/32-16/xab/zba/gt-ba` |
| 35 differing lines (score 225) | `M/32-16/xab/zab/p-ba`, `M/32-16/xab/zab/split-ba`, `M/32-16/xab/zab/not-ba`, `M/32-16/xab/zab/bang-ba`, `M/32-16/xab/zab/gt-ba` |
| 34 differing lines (score 230) | `M/16-32/xba/zba/p-ba`, `M/16-32/xba/zba/split-ba`, `M/16-32/xba/zba/not-ba`, `M/16-32/xba/zba/bang-ba`, `M/16-32/xba/zba/gt-ba` |
| 35 differing lines (score 235) | `M/16-32/xba/zab/p-ab`, `M/16-32/xba/zab/p-ba`, `M/16-32/xba/zab/split-ab`, `M/16-32/xba/zab/split-ba`, `M/16-32/xba/zab/not-ab`, `M/16-32/xba/zab/not-ba`, `M/16-32/xba/zab/bang-ba`, `M/16-32/xba/zab/gt-ba` |
| 35 differing lines (score 240) | `M/32-16/xab/zba/p-ab`, `M/32-16/xab/zba/split-ab`, `M/32-16/xab/zba/not-ab`, `M/16-32/xab/zba/p-ba`, `M/16-32/xab/zba/split-ba`, `M/16-32/xab/zba/not-ba`, `M/16-32/xab/zba/bang-ba`, `M/16-32/xab/zba/gt-ba`, `M/16-32/xba/zba/p-ab`, `M/16-32/xba/zba/split-ab`, `M/16-32/xba/zba/not-ab` |
| 8 differing lines (score 240) | `M/u16-u16/xab/zab/p-ab`, `M/u16-u16/xab/zab/split-ab`, `M/u16-u16/xab/zab/not-ab`, `M/u16-16/xab/zab/p-ab`, `M/u16-16/xab/zab/split-ab`, `M/u16-16/xab/zab/not-ab` |
| 38 differing lines (score 245) | `M/16-32/xab/zab/p-ba`, `M/16-32/xab/zab/split-ba`, `M/16-32/xab/zab/not-ba`, `M/16-32/xab/zab/bang-ba`, `M/16-32/xab/zab/gt-ba` |
| 9 differing lines (score 245) | `M/u16-u16/xab/zab/p-ba`, `M/u16-u16/xab/zab/split-ba`, `M/u16-u16/xab/zab/not-ba`, `M/u16-u16/xab/zab/bang-ba`, `M/u16-u16/xab/zab/gt-ba`, `M/u16-16/xab/zab/p-ba`, `M/u16-16/xab/zab/split-ba`, `M/u16-16/xab/zab/not-ba`, `M/u16-16/xab/zab/bang-ba`, `M/u16-16/xab/zab/gt-ba` |
| 37 differing lines (score 250) | `M/32-16/xba/zba/p-ba`, `M/32-16/xba/zba/split-ba`, `M/32-16/xba/zba/not-ba`, `M/32-16/xba/zba/bang-ba`, `M/32-16/xba/zba/gt-ba` |
| 38 differing lines (score 255) | `M/32-16/xab/zab/p-ab`, `M/32-16/xab/zab/split-ab`, `M/32-16/xab/zab/not-ab`, `M/32-16/xba/zab/p-ab`, `M/32-16/xba/zab/p-ba`, `M/32-16/xba/zab/split-ab`, `M/32-16/xba/zab/split-ba`, `M/32-16/xba/zab/not-ab`, `M/32-16/xba/zab/not-ba`, `M/32-16/xba/zab/bang-ba`, `M/32-16/xba/zab/gt-ba` |
| 38 differing lines (score 260) | `M/32-16/xba/zba/p-ab`, `M/32-16/xba/zba/split-ab`, `M/32-16/xba/zba/not-ab`, `M/16-32/xab/zba/p-ab`, `M/16-32/xab/zba/split-ab`, `M/16-32/xab/zba/not-ab` |
| 10 differing lines (score 265) | `M/u16-u16/xab/zba/p-ba`, `M/u16-u16/xab/zba/split-ba`, `M/u16-u16/xab/zba/not-ba`, `M/u16-u16/xab/zba/bang-ba`, `M/u16-u16/xab/zba/gt-ba`, `M/u16-16/xab/zba/p-ba`, `M/u16-16/xab/zba/split-ba`, `M/u16-16/xab/zba/not-ba`, `M/u16-16/xab/zba/bang-ba`, `M/u16-16/xab/zba/gt-ba` |
| 8 differing lines (score 265) | `M/u16-u16/xba/zab/p-ab`, `M/u16-u16/xba/zab/split-ab`, `M/u16-u16/xba/zab/not-ab`, `M/u16-16/xba/zab/p-ab`, `M/u16-16/xba/zab/split-ab`, `M/u16-16/xba/zab/not-ab` |
| 9 differing lines (score 270) | `M/u16-u16/xba/zab/p-ba`, `M/u16-u16/xba/zab/split-ba`, `M/u16-u16/xba/zab/not-ba`, `M/u16-u16/xba/zab/bang-ba`, `M/u16-u16/xba/zab/gt-ba`, `M/u16-16/xba/zab/p-ba`, `M/u16-16/xba/zab/split-ba`, `M/u16-16/xba/zab/not-ba`, `M/u16-16/xba/zab/bang-ba`, `M/u16-16/xba/zab/gt-ba` |
| 41 differing lines (score 275) | `M/16-32/xab/zab/p-ab`, `M/16-32/xab/zab/split-ab`, `M/16-32/xab/zab/not-ab` |
| 12 differing lines (score 275) | `M/u16-u16/xab/zba/p-ab`, `M/u16-u16/xab/zba/split-ab`, `M/u16-u16/xab/zba/not-ab`, `M/u16-16/xab/zba/p-ab`, `M/u16-16/xab/zba/split-ab`, `M/u16-16/xab/zba/not-ab` |
| 12 differing lines (score 295) | `M/u16-u16/xba/zba/p-ab`, `M/u16-u16/xba/zba/p-ba`, `M/u16-u16/xba/zba/split-ab`, `M/u16-u16/xba/zba/split-ba`, `M/u16-u16/xba/zba/not-ab`, `M/u16-u16/xba/zba/not-ba`, `M/u16-u16/xba/zba/bang-ba`, `M/u16-u16/xba/zba/gt-ba`, `M/u16-16/xba/zba/p-ab`, `M/u16-16/xba/zba/p-ba`, `M/u16-16/xba/zba/split-ab`, `M/u16-16/xba/zba/split-ba`, `M/u16-16/xba/zba/not-ab`, `M/u16-16/xba/zba/not-ba`, `M/u16-16/xba/zba/bang-ba`, `M/u16-16/xba/zba/gt-ba` |
| 14 differing lines, size 368 vs 372 bytes (score 370) | `M/16-16/xab/zab/z-ab`, `M/16-u16/xab/zab/z-ab` |
| 15 differing lines, size 368 vs 372 bytes (score 380) | `M/16-16/xab/zab/z-ba`, `M/16-u16/xab/zab/z-ba` |
| 13 differing lines, size 368 vs 372 bytes (score 380) | `M/16-16/xba/zab/z-ab`, `M/16-u16/xba/zab/z-ab` |
| 15 differing lines, size 368 vs 372 bytes (score 385) | `M/16-16/xab/zba/z-ab`, `M/16-u16/xab/zba/z-ab` |
| 14 differing lines, size 368 vs 372 bytes (score 390) | `M/16-16/xba/zab/z-ba`, `M/16-u16/xba/zab/z-ba` |
| 16 differing lines, size 368 vs 372 bytes (score 395) | `M/16-16/xab/zba/z-ba`, `M/16-u16/xab/zba/z-ba` |
| 15 differing lines, size 368 vs 372 bytes (score 400) | `M/16-16/xba/zba/z-ab`, `M/16-u16/xba/zba/z-ab` |
| 16 differing lines, size 368 vs 372 bytes (score 410) | `M/16-16/xba/zba/z-ba`, `M/16-u16/xba/zba/z-ba` |
| 40 differing lines, size 368 vs 372 bytes (score 545) | `M/16-32/xba/zab/z-ab` |
| 41 differing lines, size 368 vs 372 bytes (score 550) | `M/32-16/xab/zab/z-ab` |
| 40 differing lines, size 368 vs 372 bytes (score 550) | `M/32-16/xab/zba/z-ab`, `M/16-32/xba/zba/z-ab` |
| 41 differing lines, size 368 vs 372 bytes (score 555) | `M/16-32/xba/zab/z-ba` |
| 42 differing lines, size 368 vs 372 bytes (score 560) | `M/32-16/xab/zab/z-ba` |
| 41 differing lines, size 368 vs 372 bytes (score 560) | `M/32-16/xab/zba/z-ba`, `M/16-32/xba/zba/z-ba` |
| 43 differing lines, size 368 vs 372 bytes (score 565) | `M/32-16/xba/zab/z-ab` |
| 43 differing lines, size 368 vs 372 bytes (score 570) | `M/32-16/xba/zba/z-ab`, `M/16-32/xab/zba/z-ab` |
| 44 differing lines, size 368 vs 372 bytes (score 570) | `M/16-32/xab/zab/z-ab` |
| 44 differing lines, size 368 vs 372 bytes (score 575) | `M/32-16/xba/zab/z-ba` |
| 44 differing lines, size 368 vs 372 bytes (score 580) | `M/32-16/xba/zba/z-ba`, `M/16-32/xab/zba/z-ba` |
| 45 differing lines, size 368 vs 372 bytes (score 580) | `M/16-32/xab/zab/z-ba` |
| 14 differing lines (score 715) | `M/u16-u16/xab/zab/z-ba`, `M/u16-16/xab/zab/z-ba` |
| 15 differing lines (score 730) | `M/u16-u16/xab/zba/z-ba`, `M/u16-16/xab/zba/z-ba` |
| 13 differing lines (score 730) | `M/u16-u16/xba/zab/z-ab`, `M/u16-16/xba/zab/z-ab` |
| 16 differing lines (score 755) | `M/u16-u16/xba/zba/z-ab`, `M/u16-16/xba/zba/z-ab` |
| 14 differing lines (score 855) | `M/u16-u16/xab/zab/z-ab`, `M/u16-16/xab/zab/z-ab` |
| 16 differing lines (score 875) | `M/u16-u16/xab/zba/z-ab`, `M/u16-16/xab/zba/z-ab` |
| 14 differing lines (score 875) | `M/u16-u16/xba/zab/z-ba`, `M/u16-16/xba/zab/z-ba` |
| 16 differing lines (score 895) | `M/u16-u16/xba/zba/z-ba`, `M/u16-16/xba/zba/z-ba` |

### Sweep f (a distance local that first holds its position sample): 192 forms, MJS 261208-061336-7daee6

| Result | Forms |
|---|---|
| 5 differing lines (score 25) | `N/plainuse/X1/Z0/p-ab`, `N/castuse/X1/Z0/p-ab` |
| 6 differing lines (score 35) | `N/plainuse/X1/Z0/p-ba`, `N/plainuse/X2/Z0/p-ab`, `N/plainuse/X2/Z0/p-ba`, `N/castuse/X1/Z0/p-ba`, `N/castuse/X2/Z0/p-ab`, `N/castuse/X2/Z0/p-ba` |
| 8 differing lines (score 45) | `N/plainuse/X0/Z0/p-ba` |
| 7 differing lines (score 45) | `N/plainuse/X5/Z0/p-ba`, `N/castuse/X5/Z0/p-ba` |
| 8 differing lines (score 50) | `N/plainuse/X6/Z0/p-ba`, `N/castuse/X6/Z0/p-ba` |
| 8 differing lines (score 70) | `N/plainuse/X3/Z0/p-ab`, `N/plainuse/X3/Z0/p-ba`, `N/plainuse/X4/Z0/p-ab`, `N/plainuse/X4/Z0/p-ba`, `N/castuse/X3/Z0/p-ab`, `N/castuse/X3/Z0/p-ba`, `N/castuse/X4/Z0/p-ab`, `N/castuse/X4/Z0/p-ba` |
| 10 differing lines (score 70) | `N/plainuse/X5/Z0/p-ab`, `N/castuse/X5/Z0/p-ab` |
| 11 differing lines (score 75) | `N/plainuse/X0/Z0/p-ab`, `N/plainuse/X6/Z0/p-ab`, `N/castuse/X6/Z0/p-ab` |
| 55 differing lines, size 368 vs 372 bytes (score 450) | `N/plainuse/X1/Z3/p-ab`, `N/castuse/X1/Z3/p-ab` |
| 54 differing lines, size 368 vs 372 bytes (score 455) | `N/plainuse/X1/Z5/p-ab`, `N/plainuse/X1/Z6/p-ab`, `N/castuse/X1/Z5/p-ab`, `N/castuse/X1/Z6/p-ab` |
| 54 differing lines, size 368 vs 372 bytes (score 465) | `N/plainuse/X5/Z1/p-ba`, `N/plainuse/X5/Z3/p-ba`, `N/plainuse/X5/Z5/p-ba`, `N/plainuse/X5/Z6/p-ba`, `N/castuse/X5/Z1/p-ba`, `N/castuse/X5/Z3/p-ba`, `N/castuse/X5/Z5/p-ba`, `N/castuse/X5/Z6/p-ba` |
| 55 differing lines, size 368 vs 372 bytes (score 470) | `N/plainuse/X1/Z1/p-ba`, `N/plainuse/X2/Z1/p-ba`, `N/castuse/X1/Z1/p-ba`, `N/castuse/X2/Z1/p-ba` |
| 54 differing lines, size 368 vs 372 bytes (score 470) | `N/plainuse/X5/Z2/p-ba`, `N/castuse/X5/Z2/p-ba` |
| 54 differing lines, size 368 vs 372 bytes (score 475) | `N/plainuse/X1/Z3/p-ba`, `N/plainuse/X1/Z5/p-ba`, `N/plainuse/X1/Z6/p-ba`, `N/plainuse/X4/Z3/p-ba`, `N/plainuse/X4/Z4/p-ba`, `N/plainuse/X4/Z5/p-ba`, `N/plainuse/X4/Z6/p-ba`, `N/plainuse/X5/Z4/p-ba`, `N/castuse/X1/Z3/p-ba`, `N/castuse/X1/Z5/p-ba`, `N/castuse/X1/Z6/p-ba`, `N/castuse/X4/Z3/p-ba`, `N/castuse/X4/Z4/p-ba`, `N/castuse/X4/Z5/p-ba`, `N/castuse/X4/Z6/p-ba`, `N/castuse/X5/Z4/p-ba` |
| 55 differing lines, size 368 vs 372 bytes (score 480) | `N/plainuse/X0/Z1/p-ba`, `N/plainuse/X1/Z4/p-ba`, `N/plainuse/X3/Z3/p-ab`, `N/castuse/X0/Z1/p-ba`, `N/castuse/X1/Z4/p-ba`, `N/castuse/X3/Z3/p-ab` |
| 54 differing lines, size 368 vs 372 bytes (score 480) | `N/plainuse/X1/Z2/p-ba`, `N/plainuse/X4/Z2/p-ba`, `N/castuse/X1/Z2/p-ba`, `N/castuse/X4/Z2/p-ba` |
| 54 differing lines, size 368 vs 372 bytes (score 485) | `N/plainuse/X0/Z3/p-ba`, `N/plainuse/X0/Z4/p-ba`, `N/plainuse/X0/Z5/p-ba`, `N/plainuse/X0/Z6/p-ba`, `N/plainuse/X2/Z3/p-ba`, `N/plainuse/X2/Z4/p-ba`, `N/plainuse/X2/Z5/p-ba`, `N/plainuse/X2/Z6/p-ba`, `N/plainuse/X3/Z3/p-ba`, `N/plainuse/X3/Z5/p-ab`, `N/plainuse/X3/Z5/p-ba`, `N/plainuse/X3/Z6/p-ab`, `N/plainuse/X3/Z6/p-ba`, `N/plainuse/X4/Z5/p-ab`, `N/plainuse/X4/Z6/p-ab`, `N/plainuse/X6/Z1/p-ba`, `N/plainuse/X6/Z3/p-ba`, `N/plainuse/X6/Z4/p-ba`, `N/plainuse/X6/Z5/p-ba`, `N/plainuse/X6/Z6/p-ba`, `N/castuse/X0/Z3/p-ba`, `N/castuse/X0/Z5/p-ba`, `N/castuse/X0/Z6/p-ba`, `N/castuse/X2/Z3/p-ba`, `N/castuse/X2/Z4/p-ba`, `N/castuse/X2/Z5/p-ba`, `N/castuse/X2/Z6/p-ba`, `N/castuse/X3/Z3/p-ba`, `N/castuse/X3/Z5/p-ab`, `N/castuse/X3/Z5/p-ba`, `N/castuse/X3/Z6/p-ab`, `N/castuse/X3/Z6/p-ba`, `N/castuse/X4/Z5/p-ab`, `N/castuse/X4/Z6/p-ab`, `N/castuse/X6/Z1/p-ba`, `N/castuse/X6/Z3/p-ba`, `N/castuse/X6/Z4/p-ba`, `N/castuse/X6/Z5/p-ba`, `N/castuse/X6/Z6/p-ba` |
| 55 differing lines, size 368 vs 372 bytes (score 485) | `N/plainuse/X1/Z4/p-ab`, `N/plainuse/X4/Z4/p-ab`, `N/plainuse/X5/Z4/p-ab`, `N/castuse/X1/Z4/p-ab`, `N/castuse/X4/Z4/p-ab`, `N/castuse/X5/Z4/p-ab` |
| 54 differing lines, size 368 vs 372 bytes (score 490) | `N/plainuse/X0/Z2/p-ba`, `N/plainuse/X2/Z2/p-ba`, `N/plainuse/X3/Z2/p-ba`, `N/plainuse/X6/Z2/p-ba`, `N/castuse/X0/Z2/p-ba`, `N/castuse/X2/Z2/p-ba`, `N/castuse/X3/Z2/p-ba`, `N/castuse/X6/Z2/p-ba` |
| 55 differing lines, size 368 vs 372 bytes (score 490) | `N/plainuse/X3/Z1/p-ba`, `N/plainuse/X4/Z1/p-ba`, `N/castuse/X3/Z1/p-ba`, `N/castuse/X4/Z1/p-ba` |
| 57 differing lines, size 368 vs 372 bytes (score 490) | `N/plainuse/X5/Z1/p-ab`, `N/plainuse/X5/Z3/p-ab`, `N/plainuse/X5/Z5/p-ab`, `N/plainuse/X5/Z6/p-ab`, `N/castuse/X5/Z1/p-ab`, `N/castuse/X5/Z3/p-ab`, `N/castuse/X5/Z5/p-ab`, `N/castuse/X5/Z6/p-ab` |
| 55 differing lines, size 368 vs 372 bytes (score 495) | `N/plainuse/X0/Z4/p-ab`, `N/plainuse/X2/Z4/p-ab`, `N/plainuse/X3/Z2/p-ab`, `N/plainuse/X3/Z4/p-ba`, `N/plainuse/X6/Z4/p-ab`, `N/castuse/X2/Z4/p-ab`, `N/castuse/X3/Z2/p-ab`, `N/castuse/X3/Z4/p-ba`, `N/castuse/X6/Z4/p-ab` |
| 57 differing lines, size 368 vs 372 bytes (score 495) | `N/plainuse/X5/Z2/p-ab`, `N/castuse/X5/Z2/p-ab` |
| 57 differing lines, size 368 vs 372 bytes (score 500) | `N/plainuse/X1/Z1/p-ab`, `N/plainuse/X4/Z1/p-ab`, `N/plainuse/X4/Z3/p-ab`, `N/castuse/X1/Z1/p-ab`, `N/castuse/X4/Z1/p-ab`, `N/castuse/X4/Z3/p-ab` |
| 55 differing lines, size 368 vs 372 bytes (score 500) | `N/plainuse/X3/Z1/p-ab`, `N/plainuse/X3/Z4/p-ab`, `N/castuse/X3/Z1/p-ab`, `N/castuse/X3/Z4/p-ab` |
| 57 differing lines, size 368 vs 372 bytes (score 505) | `N/plainuse/X1/Z2/p-ab`, `N/plainuse/X4/Z2/p-ab`, `N/castuse/X1/Z2/p-ab`, `N/castuse/X4/Z2/p-ab` |
| 57 differing lines, size 368 vs 372 bytes (score 510) | `N/plainuse/X0/Z1/p-ab`, `N/plainuse/X0/Z3/p-ab`, `N/plainuse/X0/Z5/p-ab`, `N/plainuse/X0/Z6/p-ab`, `N/plainuse/X2/Z1/p-ab`, `N/plainuse/X2/Z3/p-ab`, `N/plainuse/X2/Z5/p-ab`, `N/plainuse/X2/Z6/p-ab`, `N/plainuse/X6/Z1/p-ab`, `N/plainuse/X6/Z3/p-ab`, `N/plainuse/X6/Z5/p-ab`, `N/plainuse/X6/Z6/p-ab`, `N/castuse/X0/Z1/p-ab`, `N/castuse/X0/Z3/p-ab`, `N/castuse/X0/Z5/p-ab`, `N/castuse/X0/Z6/p-ab`, `N/castuse/X2/Z1/p-ab`, `N/castuse/X2/Z3/p-ab`, `N/castuse/X2/Z5/p-ab`, `N/castuse/X2/Z6/p-ab`, `N/castuse/X6/Z1/p-ab`, `N/castuse/X6/Z3/p-ab`, `N/castuse/X6/Z5/p-ab`, `N/castuse/X6/Z6/p-ab` |
| 57 differing lines, size 368 vs 372 bytes (score 515) | `N/plainuse/X0/Z2/p-ab`, `N/plainuse/X2/Z2/p-ab`, `N/plainuse/X6/Z2/p-ab`, `N/castuse/X0/Z2/p-ab`, `N/castuse/X2/Z2/p-ab`, `N/castuse/X6/Z2/p-ab` |

### Lever left

The residue is which register each distance takes. In the 5-line form (listing: MJS 261208-062447-fbeb2b) the previous-side distance
is right everywhere; the current-side distance is computed into a third register in both arms and only narrowed into the original's,
so the first narrowing goes through that register instead of running in place (5 lines, all register names). Not tried here: a permuter run seeded from the 5-line or the 8-line/45 form
(the run above started from the older 70 form); L5 of the note (a declared second cursor) needs a ruling and was out of scope.
