# Astra batch 10 fix-round variants

Each patch applies independently to the indicated source at `6731f4c28f`.

## F186 strip packet cursor

Both draws reuse dm for the consumed packet. The cursor advances by one typed DR_MOVE. This form measures 36 differing lines at the original size of 1,228 bytes.

```diff
--- a/src/ovl/st0b/text_80116A88.c
+++ b/src/ovl/st0b/text_80116A88.c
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
