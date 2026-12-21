# Astra batch 10 fix-round variants

Each patch applies independently to the indicated source at BASE `6731f4c28f`.

## Stg_scroll_vram_strips

### F186 strip packet cursor

Both draws reuse dm for the consumed packet. The cursor advances by one typed DR_MOVE. This form measures 36 differing lines at the original size of 1,228 bytes.

```diff
--- a/src/ovl/st0b/lake_encounter.c
+++ b/src/ovl/st0b/lake_encounter.c
@@ -1207,104 +1207,120 @@

     {
     s32 scroll = obj->state;
-    DR_MOVE *dm;
+    DR_MOVE *cursor, *dm;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
     u32 *ot;
     rc.x = 0x2D0;
-    dm = PS1_P(DR_MOVE, *prim_ptr);
+    cursor = PS1_P(DR_MOVE, *prim_ptr);
+    dm = cursor;
+    cursor = dm + 1;
     rc.w = 0x10;
-    *prim_ptr = PS1_A(dm) + sizeof(*dm);
+    *prim_ptr = PS1_A(cursor);
     rc.y = scroll + 0x140;
     rc.h = 0x40 - scroll;
     SetDrawMove(dm, &rc, 0x2D0, 0x100);
     ot = &PS1_P(StgDB88, D_80098934)->ot;
     addPrim(ot, dm);
     if (scroll != 0) {
-        DR_MOVE *dm2 = PS1_P(DR_MOVE, *prim_ptr);
+        cursor = PS1_P(DR_MOVE, *prim_ptr);
+        dm = cursor;
+        cursor = dm + 1;
         rc.y = 0x140;
         rc.h = scroll;
-        *prim_ptr = PS1_A(dm2) + sizeof(*dm2);
-        SetDrawMove(dm2, &rc, 0x2D0, 0x140 - scroll);
+        *prim_ptr = PS1_A(cursor);
+        SetDrawMove(dm, &rc, 0x2D0, 0x140 - scroll);
         ot = &PS1_P(StgDB88, D_80098934)->ot;
-        addPrim(ot, dm2);
+        addPrim(ot, dm);
     }
     if (scroll == 0) obj->state = 0x3E; else obj->state = obj->state - 2;
     }

     {
     s32 scroll = obj->f0B;
-    DR_MOVE *dm;
+    DR_MOVE *cursor, *dm;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
     u32 *ot;
     rc.x = 0x2C8;
-    dm = PS1_P(DR_MOVE, *prim_ptr);
+    cursor = PS1_P(DR_MOVE, *prim_ptr);
+    dm = cursor;
+    cursor = dm + 1;
     rc.w = 0x8;
-    *prim_ptr = PS1_A(dm) + sizeof(*dm);
+    *prim_ptr = PS1_A(cursor);
     rc.y = scroll + 0x120;
     rc.h = 0x20 - scroll;
     SetDrawMove(dm, &rc, 0x2C8, 0x100);
     ot = &PS1_P(StgDB88, D_80098934)->ot;
     addPrim(ot, dm);
     if (scroll != 0) {
-        DR_MOVE *dm2 = PS1_P(DR_MOVE, *prim_ptr);
+        cursor = PS1_P(DR_MOVE, *prim_ptr);
+        dm = cursor;
+        cursor = dm + 1;
         rc.y = 0x120;
         rc.h = scroll;
-        *prim_ptr = PS1_A(dm2) + sizeof(*dm2);
-        SetDrawMove(dm2, &rc, 0x2C8, 0x120 - scroll);
+        *prim_ptr = PS1_A(cursor);
+        SetDrawMove(dm, &rc, 0x2C8, 0x120 - scroll);
         ot = &PS1_P(StgDB88, D_80098934)->ot;
-        addPrim(ot, dm2);
+        addPrim(ot, dm);
     }
     if (scroll == 0) obj->f0B = 0x1F; else obj->f0B = obj->f0B - 1;
     }

     {
     s32 scroll = obj->f0C;
-    DR_MOVE *dm;
+    DR_MOVE *cursor, *dm;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
     u32 *ot;
     rc.x = 0x370;
-    dm = PS1_P(DR_MOVE, *prim_ptr);
+    cursor = PS1_P(DR_MOVE, *prim_ptr);
+    dm = cursor;
+    cursor = dm + 1;
     rc.w = 0x10;
-    *prim_ptr = PS1_A(dm) + sizeof(*dm);
+    *prim_ptr = PS1_A(cursor);
     rc.y = scroll + 0x140;
     rc.h = 0x40 - scroll;
     SetDrawMove(dm, &rc, 0x370, 0x100);
     ot = &PS1_P(StgDB88, D_80098934)->ot;
     addPrim(ot, dm);
     if (scroll != 0) {
-        DR_MOVE *dm2 = PS1_P(DR_MOVE, *prim_ptr);
+        cursor = PS1_P(DR_MOVE, *prim_ptr);
+        dm = cursor;
+        cursor = dm + 1;
         rc.y = 0x140;
         rc.h = scroll;
-        *prim_ptr = PS1_A(dm2) + sizeof(*dm2);
-        SetDrawMove(dm2, &rc, 0x370, 0x140 - scroll);
+        *prim_ptr = PS1_A(cursor);
+        SetDrawMove(dm, &rc, 0x370, 0x140 - scroll);
         ot = &PS1_P(StgDB88, D_80098934)->ot;
-        addPrim(ot, dm2);
+        addPrim(ot, dm);
     }
     if (scroll == 0) obj->f0C = 0x3E; else obj->f0C = obj->f0C - 2;
     }

     {
     s32 scroll = obj->f0D;
-    DR_MOVE *dm;
+    DR_MOVE *cursor, *dm;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
     u32 *ot;
     rc.x = 0x368;
-    dm = PS1_P(DR_MOVE, *prim_ptr);
+    cursor = PS1_P(DR_MOVE, *prim_ptr);
+    dm = cursor;
+    cursor = dm + 1;
     rc.w = 0x8;
-    *prim_ptr = PS1_A(dm) + sizeof(*dm);
+    *prim_ptr = PS1_A(cursor);
     rc.y = scroll + 0x160;
     rc.h = 0x20 - scroll;
     SetDrawMove(dm, &rc, 0x368, 0x140);
     ot = &PS1_P(StgDB88, D_80098934)->ot;
     addPrim(ot, dm);
     if (scroll != 0) {
-        DR_MOVE *dm2 = PS1_P(DR_MOVE, *prim_ptr);
+        cursor = PS1_P(DR_MOVE, *prim_ptr);
+        dm = cursor;
+        cursor = dm + 1;
         rc.y = 0x160;
         rc.h = scroll;
-        *prim_ptr = PS1_A(dm2) + sizeof(*dm2);
-        SetDrawMove(dm2, &rc, 0x368, 0x160 - scroll);
+        *prim_ptr = PS1_A(cursor);
+        SetDrawMove(dm, &rc, 0x368, 0x160 - scroll);
         ot = &PS1_P(StgDB88, D_80098934)->ot;
-        addPrim(ot, dm2);
+        addPrim(ot, dm);
     }
     if (scroll == 0) obj->f0D = 0x1F; else obj->f0D = obj->f0D - 1;
     }
```

## Stg_fx_sparks_update

### F194, F208 and F232 • reproduced 65-line form

The st0e patch gives 65 differing lines in the private link in each overlay. In st14 the original unused array may stay for the historical 65-line result. In st1a apply the same edits to Ent8, using b0 and b1 for f0 and f1, b3 for f3 and h6 for f6. Leave each local overlay table and the argument type unchanged.

```diff
--- a/src/ovl/st0e/switches_and_objects.c
+++ b/src/ovl/st0e/switches_and_objects.c
@@ -2622,25 +2622,30 @@
     for (i = 0; i < 4; i++) {
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
-            s32 yaw = ents[i].f0 << 7;
-            s32 radial, height, brightness;
+            s32 yaw = ents[i].f0;
+            s32 radial, height, radial2, height2;
+            s16 brightness;
             SVECTOR p0, p1;
             radial = (rsin(angle) * ents[i].f6) >> 12;
             height = (rcos(angle) * ents[i].f6) >> 12;
+            yaw <<= 7;
             p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
             p0.vy = owner->f38.y + height;
-            radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            radial2 = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
+            height2 = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
+            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial2) >> 12);
+            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial2) >> 12);
+            p1.vy = owner->f38.y + height2;
             brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
             {
                 /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
                  * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
+                StgSparkPt end, start;
+                p0.pad = 0;
+                p1.pad = 0;
+                __builtin_memcpy(&end, &p0, sizeof(end));
+                __builtin_memcpy(&start, &p1, sizeof(start));
                 Stg_fx_spark_line(end, start, brightness);
             }
             if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].f4 != 2)
```

### Spark family • lower permuter score at 65 lines

Copy the first four bytes of each vector into xy, assign z, and initialize the argument pad. No vector pad is read. This independent st0e farm seed scores 3428 at 65 differing lines in the private link.

```diff
--- a/src/ovl/st0e/switches_and_objects.c
+++ b/src/ovl/st0e/switches_and_objects.c
@@ -2622,25 +2622,32 @@
     for (i = 0; i < 4; i++) {
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
-            s32 yaw = ents[i].f0 << 7;
-            s32 radial, height, brightness;
+            s32 yaw = ents[i].f0;
+            s32 radial, height, radial2, height2;
+            s16 brightness;
             SVECTOR p0, p1;
             radial = (rsin(angle) * ents[i].f6) >> 12;
             height = (rcos(angle) * ents[i].f6) >> 12;
+            yaw <<= 7;
             p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
             p0.vy = owner->f38.y + height;
-            radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            radial2 = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
+            height2 = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
+            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial2) >> 12);
+            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial2) >> 12);
+            p1.vy = owner->f38.y + height2;
             brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
             {
                 /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
                  * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
+                StgSparkPt end, start;
+                __builtin_memcpy(&end.xy, &p0, sizeof(end.xy));
+                end.z = p0.vz;
+                end.pad = 0;
+                __builtin_memcpy(&start.xy, &p1, sizeof(start.xy));
+                start.z = p1.vz;
+                start.pad = 0;
                 Stg_fx_spark_line(end, start, brightness);
             }
             if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].f4 != 2)
```

### Spark family • st0e at 53 lines

Build each xy word in its final argument as the coordinates become available. The low half holds x and the high half holds y. Each by-value argument has a defined pad. The private normal link measures 856 / 864 bytes and 53 differing lines.

```diff
--- a/src/ovl/st0e/switches_and_objects.c
+++ b/src/ovl/st0e/switches_and_objects.c
@@ -2622,25 +2622,27 @@
     for (i = 0; i < 4; i++) {
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
-            s32 yaw = ents[i].f0 << 7;
-            s32 radial, height, brightness;
-            SVECTOR p0, p1;
+            s32 yaw = ents[i].f0;
+            s32 radial, height, radial2, height2;
+            s16 brightness;
+            StgSparkPt end, start;
             radial = (rsin(angle) * ents[i].f6) >> 12;
             height = (rcos(angle) * ents[i].f6) >> 12;
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
-            radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            yaw <<= 7;
+            end.xy = (u16)(owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12));
+            end.z = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            end.xy = end.xy | ((u32)(u16)(owner->f38.y + height) << 16);
+            radial2 = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
+            height2 = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
+            start.xy = (u16)(owner->f38.x + ((rsin(yaw) * (s16)radial2) >> 12));
+            start.z = owner->f38.z + ((rcos(yaw) * (s16)radial2) >> 12);
+            start.xy = start.xy | ((u32)(u16)(owner->f38.y + height2) << 16);
             brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
             {
                 /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
                  * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
+                end.pad = 0;
+                start.pad = 0;
                 Stg_fx_spark_line(end, start, brightness);
             }
             if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].f4 != 2)
```

### Spark family • st14 at 53 lines

Build each xy word in its final argument as the coordinates become available. The low half holds x and the high half holds y. Each by-value argument has a defined pad. The private normal link measures 856 / 864 bytes and 53 differing lines.

```diff
--- a/src/ovl/st14/text_801011D4.c
+++ b/src/ovl/st14/text_801011D4.c
@@ -2487,28 +2487,27 @@
     for (i = 0; i < 4; i++) {
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
-            s32 yaw = ents[i].f0 << 7;
-            s32 radial, height, brightness;
-            SVECTOR p0, p1;
-            /* The asm leaves sp+0x28..0x37 unused, covered by same-file
-             * Stg_door_open_on_flag_7B1_at_tile (11-07 rule); 8 bytes of locals give the 0x60 frame. */
-            s32 unused[2];
+            s32 yaw = ents[i].f0;
+            s32 radial, height, radial2, height2;
+            s16 brightness;
+            StgSparkPt end, start;
             radial = (rsin(angle) * ents[i].f6) >> 12;
             height = (rcos(angle) * ents[i].f6) >> 12;
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
-            radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            yaw <<= 7;
+            end.xy = (u16)(owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12));
+            end.z = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            end.xy = end.xy | ((u32)(u16)(owner->f38.y + height) << 16);
+            radial2 = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
+            height2 = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
+            start.xy = (u16)(owner->f38.x + ((rsin(yaw) * (s16)radial2) >> 12));
+            start.z = owner->f38.z + ((rcos(yaw) * (s16)radial2) >> 12);
+            start.xy = start.xy | ((u32)(u16)(owner->f38.y + height2) << 16);
             brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
             {
                 /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
                  * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
+                end.pad = 0;
+                start.pad = 0;
                 Stg_fx_spark_line(end, start, brightness);
             }
             if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].f4 != 2)
```

### Spark family • st1a at 53 lines

Build each xy word in its final argument as the coordinates become available. The low half holds x and the high half holds y. Each by-value argument has a defined pad. The private normal link measures 856 / 864 bytes and 53 differing lines.

```diff
--- a/src/ovl/st1a/text_80127AE4.c
+++ b/src/ovl/st1a/text_80127AE4.c
@@ -840,25 +840,27 @@
     for (i = 0; i < 4; i++) {
         if (ents[i].b2 == 0) {
             s32 angle = (s16)((u32)ents[i].b1 << 8);
-            s32 yaw = ents[i].b0 << 7;
-            s32 radial, height, brightness;
-            SVECTOR p0, p1;
+            s32 yaw = ents[i].b0;
+            s32 radial, height, radial2, height2;
+            s16 brightness;
+            StgSparkPt end, start;
             radial = (rsin(angle) * ents[i].h6) >> 12;
             height = (rcos(angle) * ents[i].h6) >> 12;
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
-            radial = (rsin(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
-            height = (rcos(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            yaw <<= 7;
+            end.xy = (u16)(owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12));
+            end.z = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            end.xy = end.xy | ((u32)(u16)(owner->f38.y + height) << 16);
+            radial2 = (rsin(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
+            height2 = (rcos(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
+            start.xy = (u16)(owner->f38.x + ((rsin(yaw) * (s16)radial2) >> 12));
+            start.z = owner->f38.z + ((rcos(yaw) * (s16)radial2) >> 12);
+            start.xy = start.xy | ((u32)(u16)(owner->f38.y + height2) << 16);
             brightness = ents[i].h6 >= 24 ? 16 : ents[i].h6 - 8;
             {
                 /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
                  * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
+                end.pad = 0;
+                start.pad = 0;
                 Stg_fx_spark_line(end, start, brightness);
             }
             if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].b4 != 2)
```
