# Map probe and trigger bodies that are byte-identical except for one refused form (m7-mapcoll1fix1 r1)

Each patch applies independently to the indicated source at BASE `bfde7d991c`. The figures are differing lines from
`tools/diff.py FUNC --nonmatching --by-name` in MJS scratch jobs; every one of those lines is an address shift. The first three copy
the 8-byte point directly, which overlaps when a caller passes scratchpad 0xBC, so they need `PS1_COPY_OVERLAP` in place of the copy
line before they can be promoted (question MC-Q1, `hard-m7-mapcoll1.md`). The last one needs the one-argument call (MC-Q2).

## func_80048EA4

### direct point copy

Measured: 3 differing lines.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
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
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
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
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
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
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3621,7 +3621,7 @@
             } else {
                 *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = pos;
             }
-            if (PS1_FN(BoxTestFn, D_8008AA24[(part->type & 0xF0) >> 4])(box, SCRATCHPAD(0xC0)) == 0) {
+            if (((s32 (*)(s16 *))D_8008AA24[(part->type & 0xF0) >> 4])(box) == 0) {
                 ent++;
                 continue;
             }
```
