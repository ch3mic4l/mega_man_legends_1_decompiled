# Map probe and trigger bodies that are byte-identical except for one refused form (m7-mapcoll1fix1 r1)

Each patch applies independently to the indicated source at BASE `bfde7d991c`. The figures are differing lines from
`tools/diff.py FUNC --nonmatching --by-name` in MJS scratch jobs; every one of those lines is an address shift. The first three copy
the 8-byte point directly, which overlaps when a caller passes scratchpad 0xBC, so they need `PS1_COPY_OVERLAP` in place of the copy
line before they can be promoted (question MC-Q1, `hard-m7-mapcoll1.md`). The last one needs the one-argument call (MC-Q2).

## func_80048EA4

### direct point copy

Measured: 3 differing lines.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -404,10 +404,8 @@
     u16 org[3];  /* the cell record's position */
     s32 best = 0x7FFF;
     s32 n, prev, k, flip;
-    Bytes8 point;

-    point = *(Bytes8 *)pos; /* snapshot first: the test passes scratchpad 0xBC, which overlaps 0xC0 by four bytes */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *(Bytes8 *)pos;
     n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
     flip = (Pool_class_of_id(cls) == 0) << 15;
```

## Map_probe_ceiling

### direct point copy

Measured: 4 differing lines.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -593,10 +593,8 @@
     u16 org[3]; /* the cell record's position */
     s32 best = -0x7FFF;
     s32 k, flip;
-    Bytes8 point;

-    point = *(Bytes8 *)pos; /* snapshot first: the test passes scratchpad 0xBC, which overlaps 0xC0 by four bytes */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *(Bytes8 *)pos;
     k = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
     flip = (Pool_class_of_id(cls) == 0) << 15;
```

## Map_wall_probe

### direct point copy

Measured: 12 differing lines.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -708,10 +708,8 @@
     u16 org[3];  /* the cell record's position */
     s32 best = (dir & 2) ? 0x7FFF : -0x7FFF;
     s32 n, flip;
-    Bytes8 point;

-    point = *(Bytes8 *)pos; /* snapshot first: the test passes scratchpad 0xBC, which overlaps 0xC0 by four bytes */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *(Bytes8 *)pos;
     n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
     flip = (Pool_class_of_id(cls) == 0) << 15;
```

## Map_trigger_lookup

### one-argument box test

Measured: 7 differing lines.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3621,7 +3621,7 @@
             } else {
                 *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = pos;
             }
-            if (PS1_FN(BoxTestFn, Map_box_tests[(part->type & 0xF0) >> 4])(box, SCRATCHPAD(0xC0)) == 0) {
+            if (((s32 (*)(s16 *))Map_box_tests[(part->type & 0xF0) >> 4])(box) == 0) {
                 ent++;
                 continue;
             }
```

## Rulings MC-Q1 and MC-Q2 (user 2026-12-04) and the outcome (m7-mapcoll2 r1)

- **MC-Q1 = yes:** `PS1_COPY_OVERLAP` (FP8-Q1, first admitted for `func_80049C54`) may also copy the point of `func_80048EA4`,
  `Map_probe_ceiling`, `Map_wall_probe` and `Map_probe_trigger_part`; their functests pass the overlapping scratchpad 0xBC.
- **MC-Q2 = yes, narrow:** `Map_trigger_lookup` may make the box test's one-argument call through a split macro that passes the address
  on PC, as FAKEMATCH with a new class `incompatible-call`, opened for this one call only; its functest must prove the PC path.

| Function | Form | Result | Tier |
| --- | --- | --- | --- |
| `func_80048EA4` | the variant above, the copy through `PS1_COPY_OVERLAP`; the scratchpad word at 0x4C through `PS1_GET_SCRATCH_WORD` and `prev` through `PS1_RESIDUE` (devicelint D17 on a ps1-split body) | `tools/diff.py`: MATCH (in place) | FAKEMATCH(ps1-split, edited body) |
| `Map_probe_ceiling` | as above; the signed halfword at 0x12C through `PS1_GET_BYTES_S16` | MATCH | FAKEMATCH(ps1-split, edited body) |
| `Map_wall_probe` | as above; the halfwords at 0x124..0x12A through `PS1_GET_SCRATCH_HALF` | MATCH | FAKEMATCH(ps1-split, edited body) |
| `Map_probe_trigger_part` | the snapshot replaced by the direct copy through `PS1_COPY_OVERLAP` | `--nonmatching --by-name`: 54 -> 20 differing lines (score 115); register choice of the box cursor and the part pointer, as m7-retry31a found | FUNCTIONAL (kept) |
| `Map_trigger_lookup` | the box test through `PS1_CALL_STALE_ARG(BoxTestFn1, BoxTestFn, ...)`: PS1 one argument, PC the address 0x1F8000C0 | MATCH | FAKEMATCH(incompatible-call, edited body) |

Each getter's PS1 arm is the same access as the hand cast it replaced, so the PS1 bytes cannot change; `make check` proves it. The
functest of `Map_trigger_lookup` gained a spy row: the box-test table entry checks that its second argument is `SCRATCHPAD(0xC0)` and
that the probe there is the case's pos or mov. The lints hold the new class to that function and one use of the macro
(`tools/fakematch.py` `SCOPED`, `ONE_CALL`), and hold the macros to their functions (`SCOPED_SPLIT`).

formlint's two `PLAIN MATCHES` were applied (`Map_wall_probe`'s local `cell` and `Map_trigger_lookup`'s local `floor`, s16 -> s32,
byte-identical). `tools/fakematch.py --check --range` refuses a body edited after its promotion when it cannot prove the edit
(the getter rewrites, the `PS1_RESIDUE` line, the two local types), so each such function went behind its guard for one commit with
its final body and was promoted again unchanged in the next (`60660b8d3a`/`96e26fc171`, `a208d8f902`/`6e3d1f3f73`).
